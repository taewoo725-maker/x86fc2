# 마우스 화살표 패턴(스프라이트 모드 3, 4비트 16x16) 만들기: python3 gen_arrow.py > arrow.inc
# 흰 화살표(색 4) + 어두운 테두리(색 13), 색 0 = 투명. 끝점은 (1,1) 칸.
import sys
art = ["X", "XX", "XXX", "XXXX", "XXXXX", "XXXXXX", "XXXXXXX", "XXXXXXXX", "XXXXXXXXX", "XXXXXX", "XXX.XXX", "XX..XXX", "X....XXX", "......XXX", "......XX"]
F = set()
for r, s in enumerate(art):
    for c, ch in enumerate(s):
        if ch == 'X':
            F.add((r + 1, c + 1))
O = set()
for (r, c) in F:
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            p = (r + a, c + b)
            if p not in F and 0 <= p[0] < 16 and 0 <= p[1] < 16:
                O.add(p)
rows = []
for r in range(16):
    row = [4 if (r, c) in F else 13 if (r, c) in O else 0 for c in range(16)]
    rows.append([(row[2 * i] << 4) | row[2 * i + 1] for i in range(8)])
    print("\tdb\t" + ",".join("0%02Xh" % b for b in rows[-1]))
for r in range(16):
    print("".join(".#o"[0 if (r, c) not in F and (r, c) not in O else 1 if (r, c) in F else 2] for c in range(16)), file=sys.stderr)
