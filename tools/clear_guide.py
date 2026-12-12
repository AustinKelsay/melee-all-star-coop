"""Build the local Classic quick reference from two private rehearsals."""
from io import BytesIO
from subprocess import check_output

import pymupdf
from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.utils import ImageReader

from classic_guide import FONTS, ROOT, W, H
from teamwork_guide import GOLD, PAPER, SOFT


def build(attach=True):
    media = ROOT / "dist/Playable-Sanctuary/First-Clear"
    video = media / "First-Clear.mp4"
    seconds = round(float(check_output([
        "ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", video
    ], text=True)))
    for face, name in (("title", "BarlowCondensed-ExtraBold"), ("body", "Barlow-Medium"),
                       ("bold", "Barlow-SemiBold"), ("keys", "JetBrainsMono-Medium")):
        pdfmetrics.registerFont(TTFont(face, str(FONTS / (name + ".ttf"))))
    data = BytesIO()
    c = Canvas(data, pagesize=(W, H), pageCompression=1)
    c.setTitle("The Last Heart   /   Rest to Victory")
    c.setAuthor("The Last Heart")
    c.linearGradient(0, 0, W, H, [HexColor(v) for v in ("#14181c", "#22272b", "#171a1e")], extend=True)

    def text(x, y, copy, size=16, face="body", color=SOFT, width=426):
        if pdfmetrics.stringWidth(copy, face, size) > min(width, W-36-x):
            raise ValueError(f"Text is too wide for the card — {copy}")
        c.setFillColor(HexColor(color))
        c.setFont(face, size)
        c.drawString(x, H-y, copy)

    def line(x, y, width, color="#505456"):
        c.setStrokeColor(HexColor(color))
        c.line(x, H-y, x+width, H-y)

    text(36, 28, "THE LAST HEART    /    CLASSIC", 12, "keys", GOLD)
    text(36, 81, "REST TO VICTORY", 57, "title", PAPER)
    source = "ATTACHED" if attach else video.name
    text(497, 48, f"{source}   /   {seconds}s   /   BOSS DUO", 13, "keys", GOLD)
    text(497, 72, "Silent Solo Practice clip. Rivals start each fight at 300%.", 15)
    for x, label, photo in (
        (36, "01    SANCTUARY    /    LINUX + WINDOWS ON WINE", "Agreed-Heal"),
        (497, "02    FINAL FIGHT    /    SOLO + CPU", "Last-Two"),
    ):
        text(x, 110, label, 12, "keys", GOLD)
        image = ImageReader(str(media / (photo + ".png")))
        w, h = image.getSize()
        if 9*w != 16*h:
            raise ValueError(f"Expected a widescreen capture for {photo}")
        c.drawImage(image, x, H-362, 240*16/9, 240)

    text(36, 386, "Both picked P1. One Heart takes 37% down to 0%.", 16, "bold", PAPER)
    text(36, 408, "P1 runs right to exit. Skip both Hearts to save them.", 15)
    text(497, 386, "Boss Duo gives each rival two stocks. You get one each.", 16, "bold", PAPER)
    text(497, 408, "On try four, P2 survived at 191% and the team won.", 15)
    line(36, 429, 888)
    for x, heading, keys, action, detail in (
        (36, "HEAL", "A   /   KEY F", "Press A under a Heart to pick it.", "Your partner can agree anywhere."),
        (335, "TEAM STATS", "Z + X   /   KEYS Q + H", "Hold Z and tap X in the room.", "Release and center the stick to move."),
        (634, "RESULTS", "Z   /   KEY Q", "Hold to review. Release to vote.", "Both press A to confirm. Solo taps once."),
    ):
        text(x, 455, heading, 13, "keys", GOLD, 110)
        text(x+114, 455, keys, 12, "keys", PAPER, 170)
        text(x, 483, action, 15, "bold", PAPER, 287)
        text(x, 506, detail, 15, "body", SOFT, 287)
    c.showPage()
    c.save()
    with pymupdf.open(stream=data.getvalue(), filetype="pdf") as pdf:
        if attach:
            pdf.embfile_add(video.name, video.read_bytes(), desc="Silent Solo Practice clear with 300% rival starts")
        filename = "Rest-to-Victory.pdf" if attach else "Rest-to-Victory-Lite.pdf"
        pdf.save(ROOT / "dist" / filename, garbage=4, deflate=True)


if __name__ == "__main__":
    build()
    build(attach=False)
