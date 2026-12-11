# 마우스 디버그 시험 빌드: python3 mkmdbg.py <본체 asm> <출력 asm>  (idle 루프에서 VRAM 속성표·패턴 값을 막대로 그림)
import sys
s = open(sys.argv[1], encoding='utf-8').read()
old = "\tcall\tmouse\n\tor\ta\n\tjr\tz,kl_w\n"
assert old in s
s = s.replace(old, "\tcall\tmouse\n\tpush\taf\n\tcall\tdbgbars\n\tpop\taf\n\tor\ta\n\tjr\tz,kl_w\n", 1)
dbg = '''
dbgbars:
	or	a
	jr	z,dbgz
	ld	(lra),a
dbgz:	ld	hl,60
	ld	(dby),hl
	ld	a,C_PN
	ld	(fcol),a
	ld	hl,100
	ld	de,70
	ld	bc,300
	ld	a,80
	call	rcx
	ld	a,C_AC
	ld	(fcol),a
	ld	hl,0F800h
	call	dbg1
	ld	hl,0F804h
	call	dbg1
	ld	hl,0F806h
	call	dbg1
	ld	hl,0F080h
	call	dbg1
	ld	hl,0F081h
	call	dbg1
	ld	a,(mdb)
	add	a,a
	add	a,a
	call	dbg2
	ld	a,(lra)
	call	dbg2
	ld	a,(mbt)
	add	a,a
	add	a,a
	add	a,a
	add	a,a
	jr	dbg2
dbg1:	di
	ld	c,0
	call	vrd
	in	a,(98h)
	ei
dbg2:	ld	c,a
	ld	b,0
	ld	hl,(dby)
	ld	de,10
	add	hl,de
	ld	(dby),hl
	ex	de,hl
	ld	a,8
	ld	hl,100
	call	rcx
	ret
dby:	dw	140
lra:	db	0
'''
s = s.replace("; BIOS (main ROM) call helpers", dbg + "\n; BIOS (main ROM) call helpers", 1)
open(sys.argv[2], 'w', encoding='utf-8').write(s)
