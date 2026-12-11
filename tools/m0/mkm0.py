#!/usr/bin/env python3
# X86FC2 M0 시험 자료 만들기: Galmuri11.bdf 로 글꼴(LFMM 용 세로 배열) + 화면 그리기 목록(m0data.inc)을 만든다.
#   사용: python3 mkm0.py <Galmuri11.bdf> <출력 m0data.inc> [ROWS=13]
#   글꼴 라이선스: Galmuri (SIL OFL 1.1, Lee Minseo)
import sys

BDF = sys.argv[1]
OUT = sys.argv[2]
ROWS = int(sys.argv[3]) if len(sys.argv) > 3 else 13
HS = int(sys.argv[4]) if len(sys.argv) > 4 else 0
IL = int(sys.argv[5]) if len(sys.argv) > 5 else 0      # 1 = 424 인터레이스 시험 무늬
BASE = 11                      # 기준선 위 줄 수 (글자 윗줄 = BASE - h - yo)
FONT_BANK = 8                  # R#14 = 8 → 논리 주소 0x20000 (위쪽 128KB)
FONT_BASE = 0x20000

# ---- BDF 읽기 -------------------------------------------------------------
glyphs = {}
cp = None
dw = 0
bbx = None
L = open(BDF, encoding='utf-8', errors='replace').read().split('\n')
i = 0
while i < len(L):
    l = L[i]
    if l.startswith('ENCODING'):
        cp = int(l.split()[1])
    elif l.startswith('DWIDTH'):
        dw = int(l.split()[1])
    elif l.startswith('BBX'):
        bbx = [int(v) for v in l.split()[1:5]]
    elif l.startswith('BITMAP'):
        rows = []
        i += 1
        while not L[i].startswith('ENDCHAR'):
            rows.append(L[i].strip())
            i += 1
        if cp is not None and cp not in glyphs:
            glyphs[cp] = (dw, bbx, rows)
        cp = None
    i += 1

# ---- 글꼴 블록 -------------------------------------------------------------
blob = bytearray()
gaddr = {}                     # 문자 → (논리 주소, nx 바이트 폭, xo, 진행폭)


def glyph(ch):
    c = ord(ch)
    if c in gaddr:
        return gaddr[c]
    if c not in glyphs:
        gaddr[c] = None
        return None
    dwid, (w, h, xo, yo), rows = glyphs[c]
    nx = max(1, (w + xo + 7) // 8)
    cell = [[0] * nx for _ in range(ROWS)]
    top = BASE - h - yo
    for r, hx in enumerate(rows):
        y = top + r
        if not 0 <= y < ROWS or hx == '':
            continue
        bits = int(hx, 16)
        nb = len(hx) * 4
        for cx in range(w):
            if bits & (1 << (nb - 1 - cx)):
                x = xo + cx
                if 0 <= x < nx * 8:
                    cell[y][x >> 3] |= 0x80 >> (x & 7)
    addr = FONT_BASE + len(blob)
    for col in range(nx):             # 세로 배열: 열 하나씩, 열 안에서 위→아래
        for y in range(ROWS):
            blob.append(cell[y][col])
    gaddr[c] = (addr, nx, 0, dwid)
    return gaddr[c]


def adv(text):
    s = 0
    for ch in text:
        g = glyph(ch)
        s += g[3] if g else 0
    return s


recs = []                      # 그리기 목록


def rect(x, y, w, h, col):
    if w > 0 and h > 0:
        recs.append(bytes([1]) + x.to_bytes(2, 'little') + y.to_bytes(2, 'little') + w.to_bytes(2, 'little') + h.to_bytes(2, 'little') + bytes([col]))


def text(s, x, y, col, align='l'):
    if align == 'r':
        x -= adv(s)
    for ch in s:
        g = glyph(ch)
        if not g:
            continue
        addr, nx, _, a = g
        if ch != ' ':
            recs.append(bytes([2]) + (addr & 0xFFFF).to_bytes(2, 'little') + bytes([(addr >> 16) & 3]) + x.to_bytes(2, 'little') + y.to_bytes(2, 'little') + bytes([nx, col]))
        x += a


# ---- 화면 구성 (512 x 212) ---------------------------------------------------
W, H = 512, 212
PAL = ['12141C', '1A1D29', '242838', '2A2E40', 'E6E9F2', '7C849E', '6E7A99', 'FFB454', '5CCFE6', '7EE0A3', 'C3A6FF', 'FF8F7A', '232738', '12141C', '000000', '000000']
BG, PN, HD, LN, TX, T2, DT, AC, CY, MT, VI, CO, DLG, DK = range(14)

ent = [('..', '', '', ''), ('MEDIA', '', '11-21', 'd'), ('음악 모음', '', '11-20', 'd'), ('한글 폴더', '', '11-19', 'd'), ('SOUND', '', '11-18', 'd'),
       ('AUTOEXEC.BAT', '196', '11-20', 'p'), ('COMMAND3.COM', '28477', '10-24', 'p'), ('X86FC.COM', '29329', '12-09', 'p'), ('X86FC.INI', '3590', '12-09', 'f'),
       ('X86FC.OVL', '255248', '12-09', 'f'), ('01 Opening.vgz', '3925', '11-21', 'a'), ('알레스테 2.MID', '9428', '11-14', 'a'), ('README.TXT', '1779', '10-24', 'f'),
       ('시작 화면.SC7', '27136', '11-02', 'g'), ('Nextor 안내.TXT', '4533', '11-13', 'f')]
TAG = {'d': AC, 'p': MT, 'f': DT, 'a': VI, 'g': CO}

PITCH = ROWS
PY = 3
PH = H - PY - 28
NROW = (PH - 30) // PITCH


def panel(x, w, act, drv, path, cnt, sel):
    rect(x, PY, w, PH, AC if act else LN)
    rect(x + 1, PY + 1, w - 2, PH - 2, PN)
    if act:
        rect(x + 1, PY + 1, w - 2, 15, HD)
    rect(x + 4, PY + 2, adv(drv) + 8, 13, AC if act else LN)
    text(drv, x + 8, PY + 2, DK if act else T2)
    text(path, x + adv(drv) + 16, PY + 2, T2)
    text(cnt, x + w - 5, PY + 2, T2, 'r')
    rect(x + 1, PY + 16, w - 2, 13, PN)
    rect(x + 1, PY + 29, w - 2, 1, LN)
    text('이름', x + 11, PY + 16, T2)
    text('크기', x + w - 46, PY + 16, T2, 'r')
    text('날짜', x + w - 5, PY + 16, T2, 'r')
    for i in range(NROW):
        n, sz, dt, k = ent[i % len(ent)]
        y = PY + 30 + i * PITCH
        k_sel = (i == sel)
        if k_sel:
            rect(x + 1, y, w - 2, PITCH, AC if act else LN)
        fg = (DK if (k_sel and act) else (AC if k == 'd' else TX))
        if k:
            rect(x + 4, y + 2, 3, 8, DK if (k_sel and act) else TAG[k])
        text(n + ('/' if k == 'd' else ''), x + 11, y, fg)
        sf = DK if (k_sel and act) else T2
        text(sz, x + w - 46, y, sf, 'r')
        text(dt, x + w - 5, y, DK if (k_sel and act) else DT, 'r')


rect(0, 0, W, H, BG)
panel(4, 249, True, 'C:', '\\MYPRO', '23', 7)
panel(259, 249, False, 'H:', '\\MEDIA\\MUSIC', '41', 3)
iy = H - 26
text('X86FC.COM', 6, iy, TX)
text('29,329 바이트', 6 + adv('X86FC.COM') + 8, iy, T2)
text('38%', 506, iy, T2, 'r')
rect(440, iy + 4, 60, 4, LN)
rect(440, iy + 4, 23, 4, CY)
text('여유', 436, iy, T2, 'r')
kx = 4
labels = ['도움말', '보기', '편집', '화면', 'BASIC', '이름', '폴더', '정렬', '드라이브', '끝']
cw = 504 // 10
for k, lab in enumerate(labels):
    x0 = 4 + k * cw
    num = str(k + 1)
    rect(x0, H - 13, adv(num) + 4, 13, AC)
    text(num, x0 + 2, H - 13, DK)
    text(lab, x0 + adv(num) + 7, H - 13, TX)
if IL:      # 424 시험 무늬: 쪽0 = y 0..211, 쪽1 = y 256..467
    recs.clear()
    for pg in (0, 256):
        rect(0, pg, 256, 212, TX if pg == 0 else AC)
        rect(256, pg, 256, 212, CY if pg == 0 else BG)
        text('EVEN page0 짝수줄', 20, pg + 20, DK if pg == 0 else TX)
        text('ODD page1 홀수줄', 20, pg + 40, DK if pg == 0 else TX)
        for k in range(8):
            rect(300, pg + 60 + k * 12, 150, 1, DK if pg == 0 else MT)
recs.append(bytes([0]) * 10)

# ---- 출력 -------------------------------------------------------------------
def dbl(name, data, per=16):
    out = [name + ':']
    for i in range(0, len(data), per):
        out.append('\tdb ' + ','.join(str(b) for b in data[i:i + per]))
    return '\n'.join(out)


pal = bytearray()
for p in PAL:
    r, g, b = int(p[0:2], 16), int(p[2:4], 16), int(p[4:6], 16)
    pal += bytes([r >> 3, g >> 3, b >> 3])
allrec = b''.join(recs)
with open(OUT, 'w', encoding='ascii') as f:
    f.write('; generated by mkm0.py\nFONT_LEN\tequ %d\nREC_N\tequ %d\nROWS\tequ %d\nHS\tequ %d\nR9V\tequ %d\n' % (len(blob), len(recs), ROWS, HS, 0x8C if IL else 0x80))
    f.write(dbl('pal5', pal, 12) + '\n')
    f.write(dbl('recs', allrec, 10) + '\n')
    f.write(dbl('fontblob', bytes(blob), 22) + '\n')
sys.stderr.write('glyphs %d, font %d bytes, records %d (%d bytes), rows/panel %d\n' % (len([g for g in gaddr.values() if g]), len(blob), len(recs), len(allrec), NROW))
