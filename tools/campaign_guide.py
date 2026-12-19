"""Build a private one-page GameCube guide with two real campaign menus."""
import argparse
from pathlib import Path

import pymupdf
from reportlab.lib.colors import HexColor
from reportlab.lib.utils import ImageReader
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen.canvas import Canvas

from classic_guide import FONTS, ROOT

W, H = 1280, 903
INK, CARD, TEXT, QUIET = "#0d1025", "#1b2040", "#fffbf2", "#cccfe8"
MINT, GOLD, PINK = "#6eeade", "#ffd06d", "#ff9abd"


def build(fork, forge, output):
    for name, font in (("display", "BarlowCondensed-ExtraBold"), ("body", "Barlow-Medium"),
                       ("bold", "Barlow-Bold")):
        pdfmetrics.registerFont(TTFont(name, str(FONTS / (font + ".ttf"))))
    c = Canvas(str(output), pagesize=(W, H), pageCompression=1)
    c.setTitle("The Last Heart | Choose your campaign")
    c.setAuthor("The Last Heart")

    def text(x, y, copy, size=19, color=TEXT, font="body", width=None):
        if pdfmetrics.stringWidth(copy, font, size) > (width or W-48-x):
            raise ValueError(f"Guide text exceeds column width: {copy}")
        c.setFillColor(HexColor(color))
        c.setFont(font, size)
        c.drawString(x, H-y, copy)

    def box(x, y, w, h, color, radius=0):
        c.setFillColor(HexColor(color))
        c.roundRect(x, H-y-h, w, h, radius, stroke=0, fill=1)

    def key(x, y, button, label, width):
        span = 69 if button == "RIGHT" else 33
        box(x, y-23, span, 32, GOLD, 9)
        text(x+10, y, button, 17, INK, "bold", span-17)
        text(x+span+13, y, label, 20, TEXT, "bold", width-span-16)

    def panel(x, title, taps, color, capture, lines):
        box(x-10, 224, 596, 511, CARD, 14)
        text(x+10, 270, title, 40, color, "display", 330)
        text(x+410, 264, taps, 17, color, "bold", 155)
        picture = ImageReader(str(capture))
        if picture.getSize() != (1152, 648):
            raise ValueError("Use a full 1152 by 648 campaign window capture")
        c.drawImage(picture, x, H-609, 576, 324)
        for i, line in enumerate(lines):
            text(x+10, 644+29*i, line, 19, TEXT if i == 0 else QUIET,
                 "bold" if i == 0 else "body", 560)

    box(0, 0, W, H, INK)
    for x, color in ((0, GOLD), (428, MINT), (854, PINK)):
        box(x, 0, 428 if x == 0 else 426, 6, color)
    text(49, 43, "THE LAST HEART     /     GAMECUBE CONTROLS", 17, GOLD, "bold")
    text(48, 99, "Choose your campaign", 57, TEXT, "display")
    text(648, 66, "Open The Last Heart and highlight Solo + CPU or Couch co-op.", 20, TEXT, "bold")
    text(648, 96, "Classic is the default. All three campaigns save career progress.", 19, QUIET)
    box(38, 123, 1204, 75, CARD, 14)
    key(65, 167, "Z", "Change campaign", 300)
    key(365, 167, "RIGHT", "×2   Boss Duo", 236)
    key(601, 167, "Y", "Try the Melee roster", 326)
    key(941, 167, "A", "Launch", 268)
    panel(48, "Adventure", "PRESS Z ONCE", MINT, fork, (
        "Before fight four, choose between the Cache and Captain.",
        "The Cache gives you one Heart now. Beat the two-stock",
        "Captain for one Heart, plus another if both players survive.",
    ))
    panel(656, "Roguelike", "PRESS Z TWICE", PINK, forge, (
        "Go right before fight four to reach the Star Forge.",
        "Pick Coin Charm for saving or Rescue Bell for comebacks.",
        "Beat the Captain for two extra coins even if you miss the goal.",
    ))
    text(48, 778, "At a fork", 21, GOLD, "bold")
    text(195, 778, "Move left or right, then press A. On the couch, press B to change your pick while your partner decides.")
    text(48, 813, "In Sanctuary", 21, GOLD, "bold")
    text(195, 813, "Tap A under a Heart. Your partner can agree from anywhere. B undoes your vote. P1 runs right to leave.")
    text(48, 848, "Guide", 21, GOLD, "bold")
    text(195, 848, "Hold Z to browse. Let go of all controls to resume. A reminder shows who still needs to let go.")
    text(48, 882, "To change campaigns, clear all picks and release B. P1 can then hold B to return to the menu. Examples show keyboard prompts.",
         15, QUIET)
    c.showPage()
    c.save()
    with pymupdf.open(output) as doc:
        page = doc[0]
        if len(doc) != 1 or len(page.get_images()) != 2:
            raise ValueError("Expected two campaign menus on one page")
        for *bounds, word, _, _, _ in page.get_text("words"):
            if not page.rect.contains(pymupdf.Rect(bounds)):
                raise ValueError(f"Clipped text: {word}")
    print("Checked both menus and text bounds", output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fork", type=Path, help="Boss Duo Adventure, Cache or Captain before fight four")
    parser.add_argument("forge", type=Path, help="Boss Duo Roguelike, Star Forge before fight four")
    parser.add_argument("--output", type=Path, default=ROOT / "dist/Campaigns.pdf")
    args = parser.parse_args()
    build(args.fork, args.forge, args.output)
