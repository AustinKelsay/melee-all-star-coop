"""Build the private Teamwork card from the paired Sanctuary capture and clips."""
from io import BytesIO
from subprocess import check_output

import pymupdf
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont

from classic_guide import FONTS, ROOT, W, H

SHOTS = ROOT / "dist/Playable-Sanctuary/Teamwork"
VIDEO = SHOTS / "Teamwork-Highlights.mp4"
OUTPUT = ROOT / "dist/Teamwork-Challenges.pdf"
GOLD, PAPER, SOFT = "#e8c879", "#f2ecdc", "#d6d4cb"


def build():
    # Use the same seeded preview as the host. Fail loudly if the filmed
    # opener or the plain-language limits below have gone out of date.
    spec = "13-normal-33811-curated-competitive-off-shuffle-teamwork"
    preview = check_output([ROOT / "build/rehearse", "--challenges", spec], text=True)
    goals = [row.split(" | ")[2:] for row in preview.splitlines() if row.startswith("Fight ")]
    if goals != [["Fast Friends", "Win within 60s with both alive"],
                 ["Cover Me", "Both survive, one +10% max"],
                 ["Double Guard", "Both survive, each +40% max"],
                 ["Stand Together", "Both players must survive"]]:
        raise ValueError("Review the card against the new Teamwork rules and order")
    for name, font in [("title", "BarlowCondensed-ExtraBold"), ("heading", "BarlowCondensed-Bold"),
                       ("text", "Barlow-Medium"), ("bold", "Barlow-SemiBold"), ("mono", "JetBrainsMono-Medium")]:
        pdfmetrics.registerFont(TTFont(name, str(FONTS / (font + ".ttf"))))
    data = BytesIO()
    c = Canvas(data, pagesize=(W, H), pageCompression=1)
    c.setTitle("The Last Heart | Teamwork goals")
    c.setAuthor("The Last Heart")
    c.linearGradient(0, 0, W, H, [HexColor(h) for h in ("#16191c","#202529","#171a1e")], extend=True)

    def text(x, y, s, size=16, face="text", color=SOFT, width=None):
        if pdfmetrics.stringWidth(s, face, size) > (width or W-41-x):
            raise ValueError(f"Card text is too wide: {s}")
        c.setFillColor(HexColor(color))
        c.setFont(face, size)
        c.drawString(x, H-y, s)

    def rule(x, y, color="#484946"):
        c.setStrokeColor(HexColor(color))
        c.line(x, H-y, 918, H-y)

    text(42, 39, "THE LAST HEART    /    CLASSIC", 12, "mono", GOLD)
    text(670, 39, "PDF ATTACHMENT    /    41s HIGHLIGHTS", 11, "mono")
    text(40, 104, "EARN A HEART TOGETHER", 48, "title", PAPER, 488)
    # Original faceted Heart from the Classic field card.
    for sign in (-1, 1):
        points = [(536+sign*x, H-84-y) for x,y in
                  [(0,-10),(11,-18),(22,-9),(22,1),(11,-3),(0,3),(0,21)]]
        for a,b,d,color in [(0,1,4,"#ff9999"),(1,2,4,"#ff5778"),(0,4,5,"#ff6883"),
                            (2,3,4,"#f33360"),(3,6,4,"#b21853"),(4,6,5,"#f22c5e")]:
            path = c.beginPath()
            path.moveTo(*points[a])
            path.lineTo(*points[b])
            path.lineTo(*points[d])
            path.close()
            c.setFillColor(HexColor(color))
            c.drawPath(path, fill=1, stroke=0)
    text(589, 72, "Choose Teamwork under Goals.", 18, "bold", PAPER)
    text(589, 94, "Win with both players alive and meet", 16)
    text(589, 114, "the target for one shared Heart.", 16)

    c.drawImage(str(SHOTS / "Guest-Sanctuary.png"), 42, H-134-288, 512, 288)
    text(42, 447, "Fast Friends in 7 seconds. Three Hearts became four.", 16, "bold", PAPER, 510)
    notes = [
        ("Win within 60s, including the countdown.", "Network waits don’t use up time."),
        ("At least one player gains 10% or less.", "Starting at 29%? Stay at 39% or less."),
        ("Each of you can gain at most 40%.", "Only new damage counts."),
        ("Finish with both players still standing.", "No extra time or damage limit."),
    ]
    for i, ((name, _), lines) in enumerate(zip(goals, notes)):
        top = 134 + i*82
        rule(589, top, GOLD if not i else "#484946")
        text(589, top+25, f"0{i+1}", 20, "title", GOLD)
        text(624, top+25, name.upper(), 22, "heading", PAPER)
        for n, line in enumerate(lines):
            text(624, top+46+18*n, line, 15.5)

    rule(42, 464)
    text(42, 486, "Clean Sweep is optional. Both opt in before Ready, then survive every fight. You can earn Hearts either way.", 15, "bold", GOLD)
    text(42, 518, "LINUX HOST", 11, "mono")
    text(135, 518, "make native-classic SEED=33811 GOALS=teamwork", 14, "mono", PAPER, 425)
    text(589, 518, "WINDOWS GUEST", 11, "mono")
    text(695, 518, "Drop your ISO onto Join.cmd", 15, "bold", PAPER)
    c.showPage()
    c.save()
    with pymupdf.open(stream=data.getvalue(), filetype="pdf") as pdf:
        pdf.embfile_add(VIDEO.name, VIDEO.read_bytes(), desc="Silent Practice highlights with 300% CPU starts")
        pdf.save(OUTPUT, garbage=4, deflate=True)


if __name__ == "__main__":
    build()
