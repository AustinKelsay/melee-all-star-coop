"""Build the private Teamwork or Doubles card from local captures."""
import argparse
from io import BytesIO
from subprocess import check_output

import pymupdf
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont

from classic_guide import FONTS, ROOT, W, H

GOLD, PAPER, SOFT = "#e8c879", "#f2ecdc", "#d6d4cb"


def build(doubles=False):
    deck = "Doubles" if doubles else "Teamwork"
    shots = ROOT / "dist/Playable-Sanctuary" / deck
    video = shots / ("Split-KOs.mp4" if doubles else "Teamwork-Highlights.mp4")
    output = ROOT / "dist" / f"{deck}-Challenges.pdf"
    seconds = round(float(check_output([
        "ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", video
    ], text=True)))
    spec = f"13-normal-33811-curated-competitive-off-shuffle-{deck.lower()}"
    preview = check_output([ROOT / "build/rehearse", "--challenges", spec], text=True)
    rows = [row.split(" | ") for row in preview.splitlines() if row.startswith("Fight ")]
    fights = [int(row[0].split()[1]) for row in rows]
    goals = [row[2:] for row in rows]
    if doubles:
        expected = [["One-Two", "Both CPUs out 10s apart or less"],
                    ["Split KOs", "Each teammate scores one KO"],
                    ["Tag Team", "Both deal damage to the CPUs"],
                    ["Full Credit", "Team gets credit for both KOs"]]
        heading = "DOUBLES CHALLENGES"
        intro = ("Win and meet the goal for +1 Heart.", "Your hits still count if you fall.")
        photo = "Second-Heart.png"
        caption = "Fight 5    /    One KO each earns the team its second bonus Heart."
        notes = [
            ("Get both opponents out within 10s", "of each other. Falls count too."),
            ("Score one enemy KO each.", "Watch the tally for P1 and P2."),
            ("Each of you deals damage.", "You can hit the same opponent."),
            ("Get credit for both enemy KOs.", "One teammate can take both."),
        ]
        footer = "DOUBLE ACT    /    Earn two Doubles Hearts in one Run. The host keeps the trophy. Hold Z at fighter select to see it."
    else:
        expected = [["Fast Friends", "Win within 60s with both alive"],
                    ["Cover Me", "Both survive, one +10% max"],
                    ["Double Guard", "Both survive, each +40% max"],
                    ["Stand Together", "Both players must survive"]]
        heading = "EARN A HEART TOGETHER"
        intro = ("Win with both players alive and meet", "the target for one shared Heart.")
        photo = "Guest-Sanctuary.png"
        caption = "Fast Friends in 7 seconds. Three Hearts became four."
        notes = [
            ("Win within 60s, including the countdown.", "Network waits don’t use up time."),
            ("At least one player gains 10% or less.", "Starting at 29%? Stay at 39% or less."),
            ("Each of you can gain at most 40%.", "Only new damage counts."),
            ("Finish with both players still standing.", "No extra time or damage limit."),
        ]
        footer = "Clean Sweep is optional. Both opt in before Ready, then survive every fight. You can earn Hearts either way."
    if goals != expected or fights != [1, 5, 7, 10]:
        raise ValueError(f"Review the card against the new {deck} rules and order")
    for name, font in [("title", "BarlowCondensed-ExtraBold"), ("heading", "BarlowCondensed-Bold"),
                       ("text", "Barlow-Medium"), ("bold", "Barlow-SemiBold"), ("mono", "JetBrainsMono-Medium")]:
        pdfmetrics.registerFont(TTFont(name, str(FONTS / (font + ".ttf"))))
    data = BytesIO()
    c = Canvas(data, pagesize=(W, H), pageCompression=1)
    c.setTitle(f"The Last Heart | {deck} goals")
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

    text(42, 39, "THE LAST HEART    /    CLASSIC    /    SEED 33811", 12, "mono", GOLD)
    text(583, 39, f"ATTACHED  /  {seconds}s PRACTICE CLIP  /  CPUs AT 300%", 11, "mono")
    text(40, 104, heading, 48, "title", PAPER, 488)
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
    text(589, 72, f"Choose {deck} under Goals.", 18, "bold", PAPER)
    text(589, 94, intro[0], 16)
    text(589, 114, intro[1], 16)

    c.drawImage(str(shots / photo), 42, H-134-288, 512, 288)
    text(42, 447, caption, 16, "bold", PAPER, 510)
    for i, ((name, _), lines) in enumerate(zip(goals, notes)):
        top = 134 + i*82
        rule(589, top, GOLD if not i else "#484946")
        text(589, top+25, f"{fights[i]:02}" if doubles else f"0{i+1}", 20, "title", GOLD)
        text(624, top+25, name.upper(), 22, "heading", PAPER)
        for n, line in enumerate(lines):
            text(624, top+46+18*n, line, 15.5)

    rule(42, 464)
    text(42, 486, footer, 15, "bold", GOLD)
    text(42, 518, "LINUX HOST", 11, "mono")
    text(135, 518, f"make native-classic SEED=33811 GOALS={deck.lower()}", 14, "mono", PAPER, 425)
    text(589, 518, "WINDOWS GUEST", 11, "mono")
    text(695, 518, "Drop your ISO onto Join.cmd", 15, "bold", PAPER)
    c.showPage()
    c.save()
    with pymupdf.open(stream=data.getvalue(), filetype="pdf") as pdf:
        pdf.embfile_add(video.name, video.read_bytes(), desc="Silent Practice highlights with 300% CPU starts")
        pdf.save(output, garbage=4, deflate=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--doubles", action="store_true", help="Build the Doubles card")
    build(parser.parse_args().doubles)
