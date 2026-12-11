#!/usr/bin/env python3
# X86FC2.FNT 형식 1(26... 22바이트 글리프) → 형식 2(압축) 변환 + 되돌려 비교 검증 + 상수 파일(fntdef.inc) 쓰기
#   사용: python3 fnt1to2.py <v1.FNT> <v2.FNT> [fntdef.inc]      (mkfnt.py 로 만든 형식 1 이 입력)
# 형식 2:
#   0   : 'X','F','2',2 (머리: 상표 + 버전)
#   4   : 영문 진행폭 95
#   99  : 영문 글리프 95 x 10바이트 (왼쪽 열 한 줄에 1바이트, 위쪽 10줄; 오른쪽 열·아래 1줄은 항상 비어 있음)
#   1049: EUC-KR 2350자 → 완성형 순번 표 (2바이트 x 2350)
#   5749: 한글 완성형 11172자 x 11바이트 (왼쪽 열 9줄 9바이트 + 오른쪽 열의 맨 왼쪽 점 9개를 비트로: 줄 r = 비트 r (바이트 9 의 비트0.., 바이트 10 의 비트0))
# 불러올 때 코드가 22바이트(2열 x 11줄) 모양으로 되돌림 → 글꼴 캐시·그리기는 형식 1 과 똑같음.
import sys

ROWS = 11
V1_LAT, V1_EUC = 95, 95 + 95 * 22
V1_HAN = V1_EUC + 4700
HDR = b'XF2\x02'
LATOFS = 4 + 95
EUCOFS = LATOFS + 95 * 10
HANOFS = EUCOFS + 4700


def pack(d):
    assert len(d) == V1_HAN + 11172 * 22, 'not a format-1 FNT'
    out = bytearray(HDR) + d[:95]
    for i in range(95):
        g = d[V1_LAT + i * 22:V1_LAT + (i + 1) * 22]
        assert not any(g[11:]) and g[10] == 0, 'latin glyph %d uses col1/row10' % i
        out += g[:10]
    out += d[V1_EUC:V1_HAN]
    for i in range(11172):
        g = d[V1_HAN + i * 22:V1_HAN + (i + 1) * 22]
        c0, c1 = g[:11], g[11:]
        assert c0[9] == 0 and c0[10] == 0, 'hangul %d uses rows 9/10' % i
        assert all(b in (0, 0x80) for b in c1) and c1[9] == 0 and c1[10] == 0, 'hangul %d col1' % i
        bits = 0
        for r in range(9):
            if c1[r]:
                bits |= 1 << r
        out += c0[:9] + bytes([bits & 255, bits >> 8])
    assert len(out) == HANOFS + 11172 * 11
    return bytes(out)


def unpack(v):
    assert v[:4] == HDR
    out = bytearray(v[4:99])
    for i in range(95):
        out += v[LATOFS + i * 10:LATOFS + (i + 1) * 10] + bytes(12)
    out += v[EUCOFS:HANOFS]
    for i in range(11172):
        g = v[HANOFS + i * 11:HANOFS + (i + 1) * 11]
        bits = g[9] | (g[10] << 8)
        out += g[:9] + bytes(2) + bytes((0x80 if bits >> r & 1 else 0) for r in range(9)) + bytes(2)
    return bytes(out)


if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read()
    v = pack(d)
    assert unpack(v) == d, 'round trip mismatch'
    open(sys.argv[2], 'wb').write(v)
    print('v1 %d -> v2 %d bytes (round trip OK)' % (len(d), len(v)))
    if len(sys.argv) > 3:
        hadv = 10
        open(sys.argv[3], 'w').write('ROWS\tequ %d\nGSZ\tequ 22\nLGS\tequ 10\nHGS\tequ 11\nLATOFS\tequ %d\nHANOFS\tequ %d\nHADV\tequ %d\n' % (ROWS, LATOFS, HANOFS, hadv))
