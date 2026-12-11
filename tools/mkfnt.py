#!/usr/bin/env python3
# X86FC2.FNT 만들기 (Galmuri11.bdf → LFMM 용 세로 배열 글꼴 파일)
#   사용: python3 mkfnt.py <Galmuri11.bdf> <출력 X86FC2.FNT>
#   글꼴 라이선스: Galmuri (SIL OFL 1.1, Lee Minseo)
# 파일 배치 (모두 바이트 순서 그대로):
#   0        : 영문 진행폭 95바이트 (0x20~0x7E)
#   95       : 영문 글리프 95 x 26 바이트 (세로 배열: 2열 x 13줄)
#   2565     : EUC-KR 한글 2350자 → 완성형 순번(0~11171) 표, 2바이트(하위 먼저) x 2350
#   7265     : 한글 완성형 11172자 x 26바이트 (2열 x 13줄, 열마다 위→아래)
import sys

BDF, OUT = sys.argv[1], sys.argv[2]
ROWS = int(sys.argv[3]) if len(sys.argv) > 3 else 11
BASE = int(sys.argv[4]) if len(sys.argv) > 4 else 9
LATOFS = 95
EUCOFS = LATOFS + 95 * 2 * ROWS
HANOFS = EUCOFS + 4700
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
        if cp is not None and (0x20 <= cp < 0x7F or 0xAC00 <= cp <= 0xD7A3) and cp not in glyphs:
            glyphs[cp] = (dw, bbx, rows)
        cp = None
    i += 1


def cell(cp_, ncols):
    dwid, (w, h, xo, yo), rows = glyphs[cp_]
    c = [[0] * ncols for _ in range(ROWS)]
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
                if 0 <= x < ncols * 8:
                    c[y][x >> 3] |= 0x80 >> (x & 7)
    out = bytearray()
    for col in range(ncols):
        for y in range(ROWS):
            out.append(c[y][col])
    return out


out = bytearray()
adv = bytearray()
lat = bytearray()
for c in range(0x20, 0x7F):
    if c in glyphs:
        dwid, (w, h, xo, yo), _ = glyphs[c]
        if w + xo > 8:
            sys.stderr.write('warning: latin %r wider than 8 (%d)\n' % (chr(c), w + xo))
        adv.append(dwid)
        lat += cell(c, 2)
    else:
        adv.append(6)
        lat += bytearray(2 * ROWS)
assert len(adv) == 95 and len(lat) == 95 * 2 * ROWS
out += adv + lat
assert len(out) == EUCOFS
# EUC-KR 한글 2350자: 순번 n = (b1-0xB0)*94 + (b2-0xA1) → 완성형 순번 (n 이 칸 모양 그대로 2350칸 중 한글 칸은 0xB0~0xC8 행)
tab = bytearray()
for b1 in range(0xB0, 0xC9):
    for b2 in range(0xA1, 0xFF):
        v = ord(bytes([b1, b2]).decode('euc-kr')) - 0xAC00
        tab += bytes([v & 255, v >> 8])
assert len(tab) == 2350 * 2
out += tab
assert len(out) == HANOFS
miss = 0
for u in range(0xAC00, 0xD7A4):
    if u in glyphs:
        out += cell(u, 2)
    else:
        miss += 1
        out += bytearray(2 * ROWS)
open(OUT, 'wb').write(out)
sys.stderr.write('FNT %d bytes, hangul missing %d\n' % (len(out), miss))
inc = sys.argv[5] if len(sys.argv) > 5 else None
if inc:
    open(inc, "w").write("ROWS\tequ %d\nGSZ\tequ %d\nLATOFS\tequ %d\nEUCOFS\tequ %d\nHANOFS\tequ %d\nHADV\tequ %d\n" % (ROWS, 2 * ROWS, LATOFS, EUCOFS, HANOFS, glyphs[0xAC00][0]))
