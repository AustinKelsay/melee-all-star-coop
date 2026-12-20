"""Explicit release checks and staged ZIP installs. Only configure a trusted release source."""
from contextlib import contextmanager
from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path, PureWindowsPath
import re
import shutil
import stat
import sys
import tempfile
from urllib.parse import urljoin, urlsplit
from urllib.request import Request, HTTPRedirectHandler, build_opener
from zipfile import ZipFile, BadZipFile

APP_VERSION = "4.1.0"
MAX_ARCHIVE = 1024**3


@dataclass(frozen=True)
class Release:
    version: str
    notes: str
    url: str
    sha256: str
    allow_loopback: bool = False


def _url(url, allow_loopback=False):
    parts = urlsplit(url)
    if not parts.hostname or (parts.scheme != 'https' and not (
            allow_loopback and parts.scheme == 'http' and parts.hostname in ('127.0.0.1', 'localhost', '::1'))):
        raise ValueError('Use HTTPS for releases or HTTP on localhost.')
    return url


class _Redirects(HTTPRedirectHandler):
    def __init__(self, allow_loopback=False):
        super().__init__()
        self.allow_loopback = allow_loopback

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return super().redirect_request(req, fp, code, msg, headers, _url(newurl, self.allow_loopback))


def _open(url, allow_loopback):
    try:
        return build_opener(_Redirects(allow_loopback)).open(Request(_url(url, allow_loopback), headers={
            'User-Agent': 'Last-Heart/'+APP_VERSION}), timeout=20)
    except OSError as exc:
        raise ValueError('Could not reach the release server. Check the URL and connection.') from exc


def _metadata(url, allow_loopback):
    with _open(url, allow_loopback) as response:
        body = response.read(2**20 + 1)
        if len(body) > 2**20:
            raise ValueError('Release metadata is too large.')
        return body.decode('utf-8-sig')


def _version(value):
    if not isinstance(value, str) or not re.fullmatch(r'v?\d{1,8}\.\d{1,8}\.\d{1,8}', value):
        raise ValueError('Expected a stable release version such as v4.1.0.')
    return tuple(map(int, value.removeprefix('v').split('.')))


def check(url: str) -> Release | None:
    _url(url, allow_loopback=True)
    allow_loopback = urlsplit(url).scheme == 'http'
    try:
        data = json.loads(_metadata(url, allow_loopback))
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
        return _url(urljoin(url, path), allow_loopback)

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
            for line in _metadata(download(sums), allow_loopback).splitlines():
                digest, *name = line.split(maxsplit=1)
                if name and name[0].removeprefix('*').removeprefix('./') == asset['name']:
                    checksum = digest
                    break
    if not re.fullmatch('[0-9a-fA-F]{64}', checksum):
        raise ValueError('No valid SHA-256 for this release ZIP. Ask the publisher for a checksum.')
    notes = ' '.join(str(data.get('body') or data.get('notes') or '').split())
    return Release(version.removeprefix('v'), notes[:240], download(asset), checksum.lower(), allow_loopback)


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
            if parts[0].casefold().startswith(('.lh-update-', '.lh-recovery-', '.update.lock')):
                raise ValueError('Reserved updater path in release ZIP.')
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
    required = ('tools/launcher/updater.py', 'tools/launcher/ui/index.html')
    if portable:
        required = ('App/host.exe', 'App/native.version', 'App/tools/launcher/__main__.py')
    if not all((stage/name).is_file() for name in required):
        raise ValueError('Incomplete release ZIP.')


@contextmanager
def _update_lock(root):
    # Lock the directory inode itself on Linux. A replaceable or unlinked
    # lock file would let another instance lock a different inode.
    if os.name == 'nt':
        import msvcrt
        fd = os.open(root/'.update.lock', os.O_CREAT | os.O_RDWR | os.O_TEMPORARY, 0o600)
    else:
        import fcntl
        fd = os.open(root, os.O_RDONLY | os.O_DIRECTORY)
    try:
        try:
            if os.name == 'nt':
                msvcrt.locking(fd, msvcrt.LK_NBLCK, 1)
            else:
                fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError as exc:
            raise ValueError('Another update is already in progress.') from exc
        yield
    finally:
        os.close(fd)


def _commit(stage, root):
    backup = Path(tempfile.mkdtemp(dir=root, prefix='.lh-recovery-'))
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
    except Exception as install_error:
        errors = []
        for dest, old in reversed(changes):
            try:
                if old:
                    # Reuse the vacant stage path for an atomic restore.
                    # Keep every original until the whole rollback succeeds.
                    restore = stage/dest.relative_to(root)
                    shutil.copy2(old, restore)
                    restore.replace(dest)
                else:
                    dest.unlink(missing_ok=True)
            except OSError as exc:
                errors.append(exc)
        for folder in reversed(created):
            try:
                folder.rmdir()
            except OSError as exc:
                errors.append(exc)
        if errors:
            raise ValueError(f'Could not fully restore the previous version. Check {backup}. '
                             f'{len(errors)} rollback errors. {errors[0]}') from install_error
        shutil.rmtree(backup)
        raise
    shutil.rmtree(backup)


def apply(release: Release, root: Path, progress=lambda stage, percent: None):
    root = root.resolve()
    portable = root.name == 'App' and (root/'host.exe').is_file()
    if portable:
        root = root.parent
    with _update_lock(root), tempfile.TemporaryDirectory(dir=root, prefix='.lh-update-') as tmp:
        archive = Path(tmp)/'release.zip'
        digest = hashlib.sha256()
        with _open(release.url, release.allow_loopback) as response, archive.open('wb') as out:
            try:
                size = max(0, int(response.headers.get('Content-Length') or 0))
            except ValueError:
                size = 0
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
            _commit(stage, root)
        except PermissionError as exc:
            raise ValueError('Files are locked or read-only. Close other instances or extract a fresh release.') from exc
