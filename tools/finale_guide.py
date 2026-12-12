"""Generate the private finale card with its standalone Practice recording."""
from io import BytesIO
from subprocess import check_output

import pymupdf
from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen.canvas import Canvas

from classic_guide import FONTS, ROOT, W, H
from teamwork_guide import GOLD, PAPER, SOFT


def build():
    media = ROOT / "dist/Playable-Sanctuary/Boss-Duo"
    video = media / "Boss-Duo.mp4"
    output = ROOT / "dist/Classic-Finales.pdf"
    seconds = round(float(check_output([
        "ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", video
    ], text=True)))
    for mode, rule in [("elite", ""), ("encore", "Encore | Peach has 2 stocks | "),
                       ("boss", "Boss Duo | Both rivals have 2 stocks | ")]:
        spec = f"7-easy-33811-curated-progressive-off-themed-classic-{mode}"
        last = check_output([ROOT/"build/rehearse", "--route", spec], text=True).splitlines()[-1]
        if last != f"Fight 7 | Final Destination | CPU level 6 | {rule}Peach + Marth":
            raise ValueError(f"Review the {mode} preview and screenshots before rebuilding")
    for face, name in [("title", "BarlowCondensed-ExtraBold"), ("text", "Barlow-Medium"),
                       ("bold", "Barlow-SemiBold"), ("mono", "JetBrainsMono-Medium")]:
        pdfmetrics.registerFont(TTFont(face, str(FONTS / (name+".ttf"))))
    data = BytesIO()
    c = Canvas(data, pagesize=(W,H), pageCompression=1)
    c.setTitle("The Last Heart   /   Classic finales")
    c.setAuthor("The Last Heart")
    c.linearGradient(0,0,W,H,[HexColor(t) for t in ("#171a1e","#202529","#16191c")],extend=True)

    def text(x, y, message, size=16, face="text", color=SOFT, width=None):
        if pdfmetrics.stringWidth(message,face,size) > (width or W-36-x):
            raise ValueError(f"Line too wide for the guide — {message}")
        c.setFillColor(HexColor(color))
        c.setFont(face,size)
        c.drawString(x,H-y,message)

    def line(x, y, width, color="#525455"):
        c.setStrokeColor(HexColor(color))
        c.line(x,H-y,x+width,H-y)

    text(36,31,"THE LAST HEART    /    CLASSIC",12,"mono",GOLD)
    text(36,84,"CHOOSE YOUR FINALE",55,"title",PAPER,426)
    text(497,51,f"ATTACHED   /   {seconds}s   /   BOSS DUO",13,"mono",GOLD)
    text(497,76,"Silent Practice clip. Rivals start at 300%.",16)
    for x, photo, caption in [
        (36,"Guest-Last-Rest","WINDOWS GUEST ON WINE    /    FINAL PORTAL"),
        (497,"Sunrise-Trophies","TROPHY ROOM    /    TEST PROFILE"),
    ]:
        text(x,118,caption,12,"mono",GOLD)
        c.drawImage(str(media/(photo+".png")),x,H-131-240,426.67,240)

    for i,(label,stocks) in enumerate([("ELITE","1 + 1"),("ENCORE","2 + 1"),("BOSS DUO","2 + 2")]):
        x = 36+145*i
        line(x,386,136,GOLD if i==2 else "#525455")
        text(x,408,label,16,"title",PAPER,74)
        text(x+78,408,stocks,16,"mono",GOLD,58)
    text(36,433,"Rival stocks change. You keep one each.",16,"bold",PAPER,426)
    text(497,404,"Teamwork unlocks Aurora. First clear unlocks Sunrise.",16,"bold",PAPER,426)
    text(497,431,"At fighter select, hold Z and tap X. Host progress only.",15,"text",SOFT,426)
    line(36,451,888)
    text(36,478,"SOLO + CPU",12,"mono",GOLD)
    text(36,501,"make solo LENGTH=7 FINALE=boss",14,"mono",PAPER,426)
    text(36,523,"Or choose Finale in Run settings before Ready.",14)
    text(497,478,"LINUX HOST    /    WINDOWS GUEST",12,"mono",GOLD)
    text(497,501,"make native-classic LENGTH=7 FINALE=boss",14,"mono",PAPER)
    text(497,523,"Guest drops their ISO onto Join.cmd.",14)
    c.showPage()
    c.save()
    with pymupdf.open(stream=data.getvalue(), filetype="pdf") as pdf:
        pdf.embfile_add(video.name, video.read_bytes(), desc="Silent Practice highlights with 300% CPU starts")
        pdf.save(output, garbage=4, deflate=True)


if __name__=="__main__":
    build()
