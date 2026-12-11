; test program: prints a line, creates RAN.TXT in the current folder (first run: also stuffs one RETURN into the key buffer
; so that X86FC2 runs this program a second time after coming back), exits
	org	100h
	ld	de,msg
	ld	c,9
	call	5
	ld	de,fn
	ld	a,1
	ld	c,43h
	call	5
	or	a
	jr	nz,mk
	ld	c,45h
	call	5
	jr	fin
mk:	ld	de,fn
	xor	a
	ld	b,0
	ld	c,44h
	call	5
	or	a
	jr	nz,fin
	ld	de,msg
	ld	hl,5
	ld	c,49h
	call	5
	ld	c,45h
	call	5
	di
	ld	hl,0FBF0h
	ld	(hl),13
	ld	(0F3FAh),hl
	inc	hl
	ld	(0F3F8h),hl
	ei
fin:	ld	c,0
	jp	5
msg:	db	13,10,"HELLO$"
fn:	db	"RAN.TXT",0
