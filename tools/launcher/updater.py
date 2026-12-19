"""Explicit release checks and staged ZIP installs. Only configure a trusted release source."""
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path, PureWindowsPath
import re
import shutil
import stat
import sys
import tempfile
from urllib.parse import urljoin, urlsplit
from urllib.request import Request, HTTPRedirectHandler, build_opener
from zipfile import ZipFile, BadZipFile

APP_VERSION = "3.8.0"
MAX_ARCHIVE = 1024**3


@dataclass(frozen=True)
class Release:
    version: str
    notes: str
    url: str
    sha256: str


def _url(url):
    parts = urlsplit(url)
    if not parts.hostname or (parts.scheme != 'https' and not (
            parts.scheme == 'http' and parts.hostname in ('127.0.0.1', 'localhost', '::1'))):
        raise ValueError('Use HTTPS for releases or HTTP on localhost.')
    return url


class _Redirects(HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return super().redirect_request(req, fp, code, msg, headers, _url(newurl))


def _open(url):
    try:
        return build_opener(_Redirects).open(Request(_url(url), headers={
            'User-Agent': 'Last-Heart/'+APP_VERSION}), timeout=20)
    except OSError as exc:
        raise ValueError('Could not reach the release server. Check the URL and connection.') from exc


def _metadata(url):
    with _open(url) as response:
        body = response.read(2**20 + 1)
        if len(body) > 2**20:
            raise ValueError('Release metadata is too large.')
        return body.decode('utf-8-sig')


def _version(value):
    if not isinstance(value, str) or not re.fullmatch(r'v?\d{1,8}\.\d{1,8}\.\d{1,8}', value):
        raise ValueError('Expected a stable release version such as v3.9.0.')
    return tuple(map(int, value.removeprefix('v').split('.')))


def check(url: str) -> Release | None:
    try:
        data = json.loads(_metadata(url))
    except json.JSONDecodeError as exc:
        raise ValueError('Expected a JSON release manifest or GitHub Releases API URL.') from exc
    if not isinstance(data, dict):
        raise ValueError('Invalid release manifest.')
    version = data.get('tag_name') or data.get('version')
    if _version(version) <= _version(APP_VERSION):
        return None
    assets = data.get('assets')
    if not isinstance(assets, list) or not all(isinstance(a, dict) and isinstance(a.get('name'), str) for a in assets):
        raise ValueError('Missing release assets.')

    def download(asset):
        path = asset.get('browser_download_url') or asset.get('url')
        if not isinstance(path, str) or not path:
            raise ValueError('Missing release download URL.')
        return _url(urljoin(url, path))

    platform = 'windows' if sys.platform == 'win32' else 'linux'
    zips = [a for a in assets if a['name'].lower().endswith('.zip')]
    matches = [a for a in zips if platform in a['name'].lower()
               or (platform == 'windows' and 'win64' in a['name'].lower())]
    if not matches:
        matches = [a for a in zips if not re.search(r'windows|linux|macos|win64|darwin', a['name'], re.I)]
    if len(matches) != 1:
        raise ValueError(f'Expected one {platform.title()} release ZIP.')
    asset, = matches
    checksum = str(asset.get('sha256') or asset.get('digest') or '').removeprefix('sha256:')
    if not checksum:
        sums = next((a for a in assets if a['name'] == 'SHA256SUMS'), None)
        if sums:
            for line in _metadata(download(sums)).splitlines():
                digest, *name = line.split(maxsplit=1)
                if name and name[0].removeprefix('*').removeprefix('./') == asset['name']:
                    checksum = digest
                    break
    if not re.fullmatch('[0-9a-fA-F]{64}', checksum):
        raise ValueError('No valid SHA-256 for this release ZIP. Ask the publisher for a checksum.')
    notes = ' '.join(str(data.get('body') or data.get('notes') or '').split())
    return Release(version.removeprefix('v'), notes[:240], download(asset), checksum.lower())


def _stage(archive, stage, portable):
    seen = set()
    with ZipFile(archive) as package:
        entries = package.infolist()
        if len(entries) > 30000 or sum(e.file_size for e in entries) > 3*MAX_ARCHIVE:
            raise ValueError('Release ZIP exceeds installation limits.')
        for entry in entries:
            name = entry.orig_filename
            parts = name.removesuffix('/').split('/')
            kind = stat.S_IFMT(entry.external_attr >> 16)
            if (kind not in (0, stat.S_IFREG, stat.S_IFDIR) or '\\' in name or ':' in name or '\0' in name
                    or any(not p or p.endswith(('.', ' ')) or PureWindowsPath(p).is_reserved() for p in parts)):
                raise ValueError('Unsafe path in release ZIP.')
            if entry.is_dir():
                continue
            # The Windows kit's compatibility stamp is application metadata.
            # Relocate it so even an entire kit never writes into user data.
            if portable and name == 'App/.local/host/native.version':
                parts = ['App', 'native.version']
            if any(p.casefold() in ('.local', '.git') for p in parts):
                continue
            key = '/'.join(parts).casefold()
            if key in seen:
                raise ValueError('Duplicate path in release ZIP.')
            seen.add(key)
            target = stage.joinpath(*parts)
            target.parent.mkdir(parents=True, exist_ok=True)
            with package.open(entry) as source, target.open('xb') as output:
                shutil.copyfileobj(source, output)
            if entry.external_attr >> 16 & 0o111:
                target.chmod(0o755)
    if not seen or (portable and not {'app/host.exe', 'app/native.version', 'app/tools/launcher/__main__.py'} <= seen):
        raise ValueError('Incomplete release ZIP.')


def _commit(stage, root, backup):
    changes = []
    created = []
    try:
        for source in sorted(stage.rglob('*')):
            rel = source.relative_to(stage)
            dest = root/rel
            # Resolve on Windows too, including junctions and short aliases of .local.
            if dest.is_symlink() or dest.resolve() != dest:
                raise ValueError('Release destination contains a link or alias.')
            if source.is_dir():
                if not dest.is_dir():
                    dest.mkdir()
                    created.append(dest)
                continue
            old = None
            if dest.exists():
                if not dest.is_file():
                    raise ValueError('Release destination is not a file.')
                # Embedded Windows Python and loaded DLLs may be locked.
                if dest.stat().st_size == source.stat().st_size:
                    with source.open('rb') as new, dest.open('rb') as current:
                        if hashlib.file_digest(new, 'sha256').digest() == hashlib.file_digest(current, 'sha256').digest():
                            continue
                old = backup/rel
                old.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(dest, old)
            source.replace(dest)
            changes.append((dest, old))
    except Exception:
        try:
            for dest, old in reversed(changes):
                if old:
                    old.replace(dest)
                else:
                    dest.unlink(missing_ok=True)
            for folder in reversed(created):
                folder.rmdir()
        except OSError as exc:
            # Never let temporary-directory cleanup erase a failed rollback.
            recovery = root/(backup.parent.name+'-recovery')
            if backup.exists():
                backup.rename(recovery)
            raise ValueError(f'Could not fully restore the previous version. Check {recovery}.') from exc
        raise


def apply(release: Release, root: Path, progress=lambda stage, percent: None):
    root = root.resolve()
    portable = root.name == 'App' and (root/'host.exe').is_file()
    if portable:
        root = root.parent
    with tempfile.TemporaryDirectory(dir=root, prefix='.lh-update-') as tmp:
        archive = Path(tmp)/'release.zip'
        digest = hashlib.sha256()
        with _open(release.url) as response, archive.open('wb') as out:
            size = int(response.headers.get('Content-Length') or 0)
            previous = -1
            while block := response.read(256*1024):
                if out.tell()+len(block) > MAX_ARCHIVE:
                    raise ValueError('Release archive is too large.')
                digest.update(block)
                out.write(block)
                percent = min(85, 85*out.tell()//size) if size else 0
                if percent != previous:
                    progress('Downloading', percent)
                    previous = percent
        if digest.hexdigest() != release.sha256:
            raise ValueError('SHA-256 mismatch. Download discarded.')
        progress('Verifying files', 90)
        stage = Path(tmp)/'stage'
        try:
            _stage(archive, stage, portable)
        except BadZipFile as exc:
            raise ValueError('Damaged release ZIP.') from exc
        progress('Installing', 95)
        try:
            _commit(stage, root, Path(tmp)/'backup')
        except PermissionError as exc:
            raise ValueError('Files are locked or read-only. Close other instances or extract a fresh release.') from exc
