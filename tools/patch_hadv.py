#!/usr/bin/env python3
# mkfnt.py 가 fntdef.inc 에 HADV(한글 진행폭)도 쓰도록 고친다 (한 번만 실행)
p = 'mkfnt.py'
s = open(p, encoding='utf-8').read()
old = '"ROWS\\tequ %d\\nGSZ\\tequ %d\\nLATOFS\\tequ %d\\nEUCOFS\\tequ %d\\nHANOFS\\tequ %d\\n" % (ROWS, 2 * ROWS, LATOFS, EUCOFS, HANOFS)'
new = '"ROWS\\tequ %d\\nGSZ\\tequ %d\\nLATOFS\\tequ %d\\nEUCOFS\\tequ %d\\nHANOFS\\tequ %d\\nHADV\\tequ %d\\n" % (ROWS, 2 * ROWS, LATOFS, EUCOFS, HANOFS, glyphs[0xAC00][0])'
if old in s:
    open(p, 'w', encoding='utf-8').write(s.replace(old, new))
    print('patched')
else:
    print('pattern not found')
