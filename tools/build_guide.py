#!/usr/bin/env python3
"""Build The Last Heart Player Guide PDF (docs/guide/guide.html) with headless Chromium.

Mirrors the WaW Zombies guide workflow:
    python3 tools/build_guide.py              # check + build dist/The_Last_Heart_Player_Guide.pdf
    python3 tools/build_guide.py --check      # static checks only (assets, version), no Chromium
    python3 tools/build_guide.py --previews /tmp/guide-previews   # render PNG per page via pdftoppm
    python3 tools/build_guide.py --clean-only # force non-ISO tracked images even if .local/guide-shots exists

ImageMagick 7 (magick) is optional and reduces the size of screenshots in the PDF.
When local ISO-decoded captures exist in `.local/guide-shots/` (gitignored), local PDF builds
automatically use them for authentic Melee portraits & stock icons while keeping `docs/guide/img/`
100% free of copyrighted ISO assets.
"""

from __future__ import annotations

import argparse
import html.parser
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]
GUIDE_DIR = REPO_ROOT / "docs" / "guide"
GUIDE_HTML = GUIDE_DIR / "guide.html"
ISO_SHOTS_DIR = REPO_ROOT / ".local" / "guide-shots"
DEFAULT_OUT = REPO_ROOT / "dist" / "The_Last_Heart_Player_Guide.pdf"
CHROMIUM_NAMES = ("chromium", "chromium-browser", "google-chrome-stable", "google-chrome")


def current_build_stamp() -> str:
    sys.path.insert(0, str(REPO_ROOT / "tools"))
    try:
        from native.invite import version
        return version()
    except Exception:
        stamp = REPO_ROOT / ".local" / "host" / "native.version"
        if stamp.is_file():
            return stamp.read_text(encoding="utf-8").strip()
        return "dev"


class _RefCollector(html.parser.HTMLParser):
    def __init__(self) -> None:
        super().__init__()
        self.refs: list[str] = []

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        for name, value in attrs:
            if value and ((name == "src") or (tag == "link" and name == "href")):
                self.refs.append(value)
            if name == "style" and value:
                self.refs.extend(_css_urls(value))


def _css_urls(css: str) -> list[str]:
    return [m.strip("'\" ") for m in re.findall(r"url\(([^)]+)\)", css)]


def asset_refs(source: Path = GUIDE_HTML) -> list[tuple[Path, str]]:
    collector = _RefCollector()
    text = source.read_text(encoding="utf-8")
    collector.feed(text)
    refs = [(source, r) for r in collector.refs]
    refs += [(source, r) for block in re.findall(r"<style>(.*?)</style>", text, re.S) for r in _css_urls(block)]
    pending = [source.parent / r for _, r in refs if r.endswith(".css")]
    seen: set[Path] = set()
    while pending:
        css = pending.pop()
        if css in seen or not css.is_file():
            continue
        seen.add(css)
        for ref in _css_urls(css.read_text(encoding="utf-8")):
            refs.append((css, ref))
            if ref.endswith(".css"):
                pending.append(css.parent / ref)
    return [(src, ref) for src, ref in refs if not re.match(r"^(data:|#|https?:)", ref)]


def missing_assets(source: Path = GUIDE_HTML) -> list[str]:
    return [f"{src.relative_to(REPO_ROOT)} -> {ref}" for src, ref in asset_refs(source) if not (src.parent / ref).is_file()]


def find_chromium() -> str:
    env = os.environ.get("CHROMIUM")
    if env:
        return env
    for name in CHROMIUM_NAMES:
        path = shutil.which(name)
        if path:
            return path
    raise SystemExit("Chromium not found: install chromium or set $CHROMIUM")


def pdf_page_count(pdf: Path) -> int:
    return len(re.findall(rb"/Type\s*/Page(?![s\w])", pdf.read_bytes()))


def html_page_count(source: Path = GUIDE_HTML) -> int:
    return len(re.findall(r'<section class="page[ "]', source.read_text(encoding="utf-8")))


def render_previews(pdf: Path, out_dir: Path, dpi: int) -> None:
    if not shutil.which("pdftoppm"):
        raise SystemExit("--previews needs pdftoppm (poppler)")
    out_dir.mkdir(parents=True, exist_ok=True)
    for old in out_dir.glob("p-*.png"):
        old.unlink()
    subprocess.run(["pdftoppm", "-r", str(dpi), "-png", str(pdf), str(out_dir / "p")], check=True)


def optimize_images(stage: Path, html: str) -> str:
    """Use smaller JPEGs for opaque captures only, after applying local overrides."""
    magick = shutil.which("magick")
    if not magick:
        return html
    for src in sorted((stage / "img").iterdir()):
        if not (src.name == "cover-hero.jpg" or src.match("launcher-*.png") or src.match("screen-*.png")):
            continue
        ref = f'src="img/{src.name}"'
        if ref not in html:
            continue
        dest = src.with_suffix(".print.jpg")
        try:
            info = subprocess.run([magick, "identify", "-format", "%[opaque]", src],
                                  capture_output=True, text=True, check=True, timeout=15)
            if info.stdout.strip().lower() != "true":
                continue
            # Keep full chroma resolution on small colored HUD and launcher text.
            subprocess.run([magick, src, "-resize", "1400x>", "-strip", "-sampling-factor",
                            "4:4:4", "-quality", "90", dest], capture_output=True, check=True, timeout=30)
            if 0 < dest.stat().st_size < src.stat().st_size:
                html = html.replace(ref, f'src="img/{dest.name}"')
        except (OSError, subprocess.SubprocessError):
            continue  # Chromium can print the original if ImageMagick fails.
    return html


def build_pdf(out_pdf: Path, chromium: str, *, use_iso_shots: bool) -> None:
    out_pdf.parent.mkdir(parents=True, exist_ok=True)
    stamp = current_build_stamp()
    short_stamp = stamp[:12]
    with tempfile.TemporaryDirectory(prefix="lh-guide-") as tmp:
        stage = Path(tmp) / "guide"
        shutil.copytree(GUIDE_DIR, stage)
        if use_iso_shots and ISO_SHOTS_DIR.is_dir():
            for shot in ISO_SHOTS_DIR.glob("*.png"):
                dst = stage / "img" / shot.name
                if dst.exists():
                    shutil.copy2(shot, dst)
        html_path = stage / "guide.html"
        html = html_path.read_text(encoding="utf-8")
        html = html.replace("__BUILD_STAMP__", short_stamp)
        html_path.write_text(optimize_images(stage, html), encoding="utf-8")

        # Chromium rasterizes each diagonal card gradient at full page size.
        # Vertical gradients keep the same color stops without that overhead.
        for css in stage.glob("*.css"):
            text = css.read_text(encoding="utf-8")
            text = re.sub(r"linear-gradient\((?:155|160)deg,", "linear-gradient(180deg,", text)
            css.write_text(text, encoding="utf-8")

        profile = Path(tmp) / "chromium-profile"
        cmd = [
            chromium, "--headless", "--disable-gpu", "--no-sandbox", "--no-first-run",
            f"--user-data-dir={profile}", "--allow-file-access-from-files",
            "--no-pdf-header-footer", "--run-all-compositor-stages-before-draw",
            "--virtual-time-budget=10000", f"--print-to-pdf={out_pdf}", html_path.as_uri(),
        ]
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=180)
    if result.returncode != 0 or not out_pdf.is_file():
        sys.stderr.write(result.stderr[-4000:])
        raise SystemExit(f"Chromium failed to print {GUIDE_HTML}")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check", action="store_true", help="static checks only; do not build")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT, help=f"output PDF (default {DEFAULT_OUT})")
    parser.add_argument("--previews", type=Path, help="also render one PNG per page into this directory")
    parser.add_argument("--preview-dpi", type=int, default=110)
    parser.add_argument("--clean-only", action="store_true", help="ignore .local/guide-shots even when present")
    args = parser.parse_args(argv)

    missing = missing_assets(GUIDE_HTML)
    for m in missing:
        print(f"guide: missing asset: {m}", file=sys.stderr)
    if missing:
        return 1
    expected = html_page_count(GUIDE_HTML)
    if args.check:
        print(f"guide: ok ({GUIDE_HTML.name}, {expected} pages, {len(asset_refs(GUIDE_HTML))} asset refs)")
        return 0

    use_iso = (not args.clean_only) and ISO_SHOTS_DIR.is_dir()
    build_pdf(args.out.resolve(), find_chromium(), use_iso_shots=use_iso)
    pages = pdf_page_count(args.out)
    if pages != expected:
        print(f"guide: PDF has {pages} pages but {GUIDE_HTML.name} has {expected} sections (layout overflow?)", file=sys.stderr)
        return 1
    if args.previews:
        render_previews(args.out, args.previews, args.preview_dpi)
    mode = "with local ISO portraits/icons" if use_iso else "clean vector fallback"
    print(f"guide: wrote {args.out} ({pages} pages, {args.out.stat().st_size / 1e6:.2f} MB, {mode})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
