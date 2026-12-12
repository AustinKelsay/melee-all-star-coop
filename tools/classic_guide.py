"""Build the private three-page Classic field guide from the local showcase stills."""
from pathlib import Path

from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen.canvas import Canvas

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / 'dist/Classic-Showcase'
FONTS = ROOT / '.local/arena/MeleeUnlocked-1.0.70/ui_sources/redesigned/fonts'
W, H = 960, 540
WHITE, DIM, GOLD, MINT = '#fff9f0', '#c9c6dd', '#ffce72', '#74ebdf'


def build():
    for name, source in [('title', 'BarlowCondensed-ExtraBold'), ('body', 'Barlow-Medium'),
                         ('bold', 'Barlow-Bold'), ('code', 'JetBrainsMono-Medium')]:
        pdfmetrics.registerFont(TTFont(name, str(FONTS / (source + '.ttf'))))
    c = Canvas(str(PACK/'Play-Classic.pdf'), pagesize=(W, H), pageCompression=1)
    c.setTitle('The Last Heart | Play Classic')
    c.setAuthor('The Last Heart')

    def text(x, y, copy, size=16, color=WHITE, face='body', width=None):
        if pdfmetrics.stringWidth(copy, face, size) > (width or W-38-x)+.2:
            raise ValueError(f'Text exceeds column width: {copy}')
        c.setFillColor(HexColor(color))
        c.setFont(face, size)
        c.drawString(x, H-y, copy)

    def line(x, y, x2):
        c.setLineWidth(.7)
        c.setStrokeColor(HexColor('#514565'))
        c.line(x, H-y, x2, H-y)

    def shot(n, x, y, w):
        if isinstance(n, str):
            image = PACK.parent/'Playable-Sanctuary'/'Rollback'/n
        else:
            image, = (PACK/'Screenshots').glob(f'{n:02}-*.png')
        h = 9*w/16
        c.drawImage(str(image), x, H-y-h, w, h)
        c.setStrokeColor(HexColor('#554b74'))
        c.rect(x, H-y-h, w, h)

    def page(n, section, title):
        c.bookmarkPage(str(n))
        c.addOutlineEntry(title, str(n))
        c.linearGradient(0, 0, W, H, [HexColor('#101025'), HexColor('#25203d')], extend=True)
        text(40, 37, 'THE LAST HEART    /    CLASSIC', 12, GOLD, 'code')
        text(889, 37, f'0{n}/03', 11, DIM, 'code')
        line(40, 52, 920)
        text(39, 113, title, 54, WHITE, 'title')
        text(40, 510, section, 12, MINT, 'code')
        text(791, 510, 'FIELD GUIDE   /   01', 10, DIM, 'code')

    def entry(y, heading, *rows):
        text(40, y, heading, 20, GOLD, 'bold')
        for i, row in enumerate(rows):
            text(40, y+25+21*i, row, 15, DIM, width=322)

    page(1, '01    /    CHOOSE A TEAM', 'Bring a friend or a CPU')
    shot(2, 372, 142, 548)
    entry(164, 'Solo + CPU', 'Run make solo on the prepared Linux host.',
          'Press Y to pick a partner and CPU level.')
    entry(267, 'Shared screen', 'Run make classic with two pads connected.',
          'P1 can press Y before either player readies.')
    entry(370, 'Pick your fighters', 'Move left or right. Press A to ready up.',
          'On keyboard, P1 uses A/D and F.',
          'P2 uses the arrow keys and J.')
    text(372, 474, 'Use the same team for the full Run. Damage carries between fights.', 15, DIM)
    c.showPage()

    page(2, '02    /    RUN SETTINGS', 'Choose the rules together')
    shot(1, 372, 142, 548)
    entry(164, 'Local play', 'Press Y. Move up or down to a setting,',
          'then left or right to change it. A applies.',
          'Try 7 fights on Easy for unlimited continues.')
    entry(291, 'Online host', 'Run make native-classic on Linux.',
          'Set rules at launch. Send HOST privately.',
          'Paste your friend’s JOIN reply.')
    entry(406, 'Windows guest', 'Extract the matching ZIP. Close Dolphin.',
          'Drop your NTSC 1.02 ISO onto Join.cmd.',
          'Paste HOST and send JOIN back privately.')
    text(372, 474, 'Host example', 14, GOLD, 'bold')
    text(472, 474, 'make native-classic LENGTH=7 DIFFICULTY=easy', 13, WHITE, 'code')
    c.showPage()

    page(3, '03    /    THE SANCTUARY', 'Save a Heart or heal now?')
    shot('offer.png', 40, 141, 428)
    shot('team.png', 492, 141, 428)
    text(40, 413, 'Choose a Heart', 20, GOLD, 'bold')
    text(492, 413, 'Take the portal', 20, GOLD, 'bold')
    for j, row in enumerate(['Press A in a ring to heal P1 or P2. Your friend can',
                             'press A anywhere to agree. B undoes your choice.',
                             'Leave both on Save to keep all your Hearts.']):
        text(40, 438+20*j, row, 15, DIM, width=428)
    for j, row in enumerate(['Hold Z for defeated teams. Move the stick to see',
                             'the route. Once you agree, P1 runs right onto the',
                             'portal. A split vote reloads the room at no cost.']):
        text(492, 438+20*j, row, 15, DIM, width=428)
    c.showPage()
    c.save()


if __name__ == '__main__':
    build()
