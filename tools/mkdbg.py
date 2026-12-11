import sys
# debug build helper: x86fc2.asm + test keys (j/k/q) + hex dump of debug vars after exit
# usage: python3 mkdbg.py [first_var] [count]    (default: kfs, 4 bytes)
s = open("x86fc2.asm", encoding="utf-8").read()
old = "kl_k:\tcp\t1Bh\n\tret\tz\n"
new = old + "\tcp\t'q'\n\tret\tz\n\tcp\t'j'\n\tjp\tz,k_down\n\tcp\t'k'\n\tjp\tz,k_up\n"
s = s.replace(old, new, 1)
# record every F key seen (bit mask in kfs, 2 bytes after kinv)
s = s.replace("\tld\t(hl),a\n\tpush\taf\n\tcall\tdraw_keys\n",
              "\tld\t(hl),a\n\tpush\taf\n\tcall\tdbgf\n\tcall\tdraw_keys\n", 1)
s = s.replace("\tld\t(kinv),a\n", "\tld\t(kinv),a\n\tld\t(kinv+1),a\n\tld\t(kinv+2),a\n", 1)
s = s.replace("\tcall\tscr_exit\n", "\tcall\tscr_exit\n\tcall\tdbgp\n", 1)
var = sys.argv[1] if len(sys.argv) > 1 else "kfs"
cnt = sys.argv[2] if len(sys.argv) > 2 else "4"
dbg = """
kfs	equ	kinv+1
dbgf:	ld	hl,kfs
	ld	a,(kinv)
	or	a
	ret	z
	cp	9
	jr	c,df1
	inc	hl
	sub	8
df1:	ld	b,a
	ld	a,1
df2:	dec	b
	jr	z,df3
	add	a,a
	jr	df2
df3:	or	(hl)
	ld	(hl),a
	ret
dbgp:	ld	hl,%s
	ld	b,%s
dp_l:	ld	a,(hl)
	push	hl
	push	bc
	call	phex
	pop	bc
	pop	hl
	inc	hl
	djnz	dp_l
	ret
phex:	push	af
	rrca
	rrca
	rrca
	rrca
	call	pnib
	pop	af
	call	pnib
	ld	e,' '
	ld	c,2
	jp	BDOS
pnib:	and	0Fh
	add	a,'0'
	cp	'9'+1
	jr	c,pn_o
	add	a,7
pn_o:	ld	e,a
	ld	c,2
	jp	BDOS
""" % (var, cnt)
s = s.replace("; ---------------------------------------------------------------- data\n", dbg + "; ---------------------------------------------------------------- data\n", 1)
open("dbg2.asm", "w", encoding="utf-8").write(s)
