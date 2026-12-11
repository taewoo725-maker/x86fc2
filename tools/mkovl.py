#!/usr/bin/env python3
# X86FC2.OVL 만들기: python3 mkovl.py <본체 asm> <출력 OVL> [작업 폴더]
#  본체를 pasmo -d 로 조립해 레이블 표(ovsym.inc)를 만들고, ovl.cfg 의 칸마다 OVBASE 에 조립해 OVSZ 바이트 칸으로 이어 붙인다.
#  ovl.cfg 줄: <칸 번호> <모듈 파일> <진입 레이블,...>   (모듈은 src 폴더 안, 본체와 같은 폴더에서 조립)
import re, subprocess, sys, os
body, outp = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
src = os.path.dirname(os.path.abspath(__file__)) + '/../src'
work = sys.argv[3] if len(sys.argv) > 3 else '/tmp/x2ovl'
os.makedirs(work, exist_ok=True)
# 본체가 쓰는 .inc(kstr, fntdef)는 본체 옆에 있어야 하므로, 본체 폴더에서 조립
bd = os.path.dirname(body)
r = subprocess.run(['pasmo', '-d', os.path.basename(body), work + '/body.com'], cwd=bd, capture_output=True, text=True, errors='replace')
if r.returncode != 0:
    print('본체 조립 실패:', (r.stdout + r.stderr)[:600]); sys.exit(1)
dump = r.stdout + r.stderr
cfg = []
for ln in open(src + '/ovl.cfg', encoding='utf-8'):
    ln = ln.strip()
    if ln and not ln.startswith('#'):
        n, mod, ents = ln.split()
        cfg.append((int(n), mod, ents.split(',')))
local = set()
def scan(fn, seen):
    # 모듈 파일과 그 안에서 include 한 파일의 레이블을 모두 모은다
    if fn in seen: return
    seen.add(fn)
    for l in open(src + '/' + fn, encoding='utf-8'):
        m = re.match(r'^([A-Za-z_][A-Za-z0-9_]*)(:|\s+equ\s)', l, re.I)
        if m: local.add(m.group(1))
        m = re.match(r'^\s+include\s+"([^"]+)"', l, re.I)
        if m and os.path.exists(src + '/' + m.group(1)): scan(m.group(1), seen)
for n, mod, ents in cfg:
    scan(mod, set())
syms = []
for l in dump.split('\n'):
    m = re.match(r'^([A-Za-z_][A-Za-z0-9_]*)\s+EQU\s+([0-9A-F]+)\s*$', l)
    if m: syms.append((m.group(1), int(m.group(2), 16))); continue
    m = re.match(r'^([0-9A-F]+):\s+label\s+([A-Za-z_][A-Za-z0-9_]*)\s*$', l)
    if m: syms.append((m.group(2), int(m.group(1), 16)))
d = dict(syms)
ovsz, ovb = d['OVSZ'], d['OVBASE']
with open(work + '/ovsym.inc', 'w', newline='\n') as f:
    for n, v in sorted(set(syms)):
        if n in local: continue
        f.write('%s equ 0%04Xh\n' % (n, v))
out = bytearray()
offs = []
for n, mod, ents in sorted(cfg):
    a = work + '/ov%d.asm' % n
    with open(a, 'w', newline='\n') as f:
        f.write('\tinclude "ovsym.inc"\n\torg\tOVBASE\n')
        for en in ents: f.write('\tjp\t%s\n' % en)
        f.write('\tinclude "%s/%s"\n' % (src, mod))
    r = subprocess.run(['pasmo', '-I', src, a, work + '/ov%d.bin' % n], cwd=work, capture_output=True, text=True, errors='replace')
    if r.returncode != 0:
        print('칸 %d 조립 실패:' % n, (r.stdout + r.stderr)[:800]); sys.exit(1)
    b = open(work + '/ov%d.bin' % n, 'rb').read()
    print('칸 %d (%s): %d 바이트 / %d' % (n, mod, len(b), ovsz))
    if len(b) > ovsz: print('  칸을 넘음 (OVSZ)'); sys.exit(1)
    offs.append(len(out))
    out += b
    if os.environ.get("OVPAD"): out += bytes(ovsz - len(b))
offs.append(len(out))
open(outp, 'wb').write(out)
# 본체 COM 의 ovtab(칸 시작 오프셋 표)을 채운다 (같은 이름의 .COM)
comp = os.path.splitext(outp)[0] + '.COM'
if 'ovtab' in d and os.path.exists(comp):
    c = bytearray(open(comp, 'rb').read())
    o = d['ovtab'] - 0x100
    assert len(offs) * 2 <= 28 and o + 28 <= len(c)
    for i, v in enumerate(offs): c[o + 2 * i] = v & 255; c[o + 2 * i + 1] = v >> 8
    open(comp, 'wb').write(c)
else:
    print('경고: ovtab 를 채우지 못함 (COM 없음)')
print('OVL %d 바이트, OVBASE %04Xh..%04Xh, 본체 끝 BSS %04Xh' % (len(out), ovb, ovb + ovsz, d.get('bss', 0)))
