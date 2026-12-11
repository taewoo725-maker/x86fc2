# FAT16 파티션 이미지의 폴더 항목 원본 덤프: python3 dumpdir.py part.img "DIRNAME11 또는 ROOT"
import sys, struct, os
ALL = bool(os.environ.get("ALL"))
d = open(sys.argv[1], 'rb').read()
bps, spc, rsv, nf, nroot, tot16, _, spf = struct.unpack('<HBHBHHBH', d[11:11+14+...] if False else d[11:11] ) if False else (None,)*8
bps = struct.unpack('<H', d[11:13])[0]; spc = d[13]; rsv = struct.unpack('<H', d[14:16])[0]; nf = d[16]
nroot = struct.unpack('<H', d[17:19])[0]; spf = struct.unpack('<H', d[22:24])[0]
fat = rsv * bps; root = (rsv + nf * spf) * bps; data = root + nroot * 32
def clus(c): return data + (c - 2) * spc * bps
def fatn(c): return struct.unpack('<H', d[fat + 2*c: fat + 2*c + 2])[0]
def chain(c):
    out = []
    while 2 <= c < 0xFFF0: out.append(c); c = fatn(c)
    return out
def entries(raw):
    for i in range(0, len(raw), 32):
        e = raw[i:i+32]
        if e[0] == 0 and not ALL: break
        yield e
def show(e):
    if e[11] == 0x0F:
        s = e[1:11] + e[14:26] + e[28:32]
        print('  LFN seq=%02X chk=%02X %s' % (e[0], e[13], s.decode('utf-16le', 'replace').split('\x00')[0]))
    else:
        print('  %s %s attr=%02X cl=%d size=%d%s' % (e[0:8].decode('cp437', 'replace'), e[8:11].decode('cp437', 'replace'), e[11], struct.unpack('<H', e[26:28])[0], struct.unpack('<I', e[28:32])[0], ' (deleted)' if e[0] == 0xE5 else ''))
def dirraw(c):
    return b''.join(d[clus(x):clus(x)+spc*bps] for x in chain(c))
path = [p for p in sys.argv[2].split('/') if p and p != 'ROOT']
raw = d[root:data]
for p in path:
    nm = p.ljust(11).encode()
    for e in entries(raw):
        if e[11] != 0x0F and e[0:11] == nm:
            raw = dirraw(struct.unpack('<H', e[26:28])[0]); break
    else:
        print('not found', p); sys.exit(1)
for e in entries(raw): show(e)
