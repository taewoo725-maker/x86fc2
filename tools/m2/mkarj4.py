#!/usr/bin/env python3
# ARJ 방식 4 시험 자료 만들기: mkarj4.py <원본 파일> <출력 .arj>
#  방식 4 부호화(unarj decode_f 의 역): 글자 = 비트 0 + 8 비트, 일치 = 길이(앞 1 연속 + 폭 비트) + 거리(폭 9..13)
import sys, struct, zlib
src = open(sys.argv[1], 'rb').read()
class W:
    def __init__(s): s.b = []
    def bits(s, v, n):
        for i in range(n - 1, -1, -1): s.b.append((v >> i) & 1)
    def bytes(s):
        b = s.b + [0] * (-len(s.b) % 8)
        return bytes(int(''.join(map(str, b[i:i+8])), 2) for i in range(0, len(b), 8))
def put_len(w, chr_):   # chr_ >= 0, width 0..7
    wd = 0
    while wd < 7 and chr_ + 1 >= (1 << (wd + 1)): wd += 1
    w.bits((1 << wd) - 1, wd) if wd else None
    if wd < 7: w.bits(0, 1)
    if wd: w.bits(chr_ - ((1 << wd) - 1), wd)
def put_ptr(w, pos):
    wd = 9
    while wd < 13 and pos >= (1 << (wd + 1)) - 512: wd += 1
    if wd > 9: w.bits((1 << (wd - 9)) - 1, wd - 9)
    if wd < 13: w.bits(0, 1)
    w.bits(pos - ((1 << wd) - 512), wd)
w = W(); i = 0; n = len(src)
while i < n:
    best = 0; bp = 0
    for p in range(max(0, i - 15000), i):
        l = 0
        while i + l < n and l < 256 and src[p + l] == src[i + l]: l += 1
        if l > best: best, bp = l, p
    if best >= 3:
        put_len(w, best - 2); put_ptr(w, i - bp - 1); i += best
    else:
        put_len(w, 0); w.bits(src[i], 8); i += 1
data = w.bytes()
name = b'GPL-2\0'
hdr = bytes([34, 11, 1, 0, 0, 4, 0, 0]) + struct.pack('<IIII', 0x2B6C0000, len(data), n, zlib.crc32(src) & 0xFFFFFFFF) + struct.pack('<HHH', 0, 0, 0)
hdr = bytes([30]) + hdr[1:30]
body = hdr + name + b'\0'
loc = b'\x60\xEA' + struct.pack('<H', len(body)) + body + struct.pack('<I', zlib.crc32(body) & 0xFFFFFFFF) + b'\0\0' + data
tpl = open('/root/re878/msxemu/tests/data/arc/bla.arj', 'rb').read()
# main header = everything of the template before its first local header
sz = struct.unpack('<H', tpl[2:4])[0]
main_end = 4 + sz + 4 + 2
main = tpl[:main_end]
end = b'\x60\xEA\0\0'
open(sys.argv[2], 'wb').write(main + loc + end)
print(len(src), '->', len(data), 'bytes of method 4 data')
