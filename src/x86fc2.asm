; X86FC2 M1 - V9968 two-panel file manager (screen layer test)
; build (WSL):  python3 mkfnt.py Galmuri9.bdf X86FC2.FNT 11 9 fntdef.inc ; python3 mkstr.py kstr.inc ; pasmo --bin x86fc2.asm X86FC2.COM
; font: Galmuri9 (SIL OFL 1.1, Lee Minseo)

BDOS	equ	5
F_STROUT	equ	09h
F_DIRIO	equ	06h
F_CURDRV	equ	19h
F_FFIRST	equ	40h
F_FNEXT	equ	41h
F_OPEN	equ	43h
F_CLOSE	equ	45h
F_READ	equ	48h
F_SEEK	equ	4Ah
F_GETCD	equ	59h
F_LOGIN	equ	18h
F_DEFER	equ	64h
F_DEFAB	equ	63h
F_CREATE	equ	44h
F_WRITE	equ	49h
F_DELETE	equ	4Dh
F_RENAME	equ	4Eh
F_SELD	equ	0Eh
F_CHDIR	equ	5Ah
F_GENV	equ	6Bh
F_SENV	equ	6Ch
F_MOVE	equ	4Fh
F_ATTR	equ	50h
F_HFTIME	equ	56h
MAXD	equ	8
F_TERM	equ	62h
F_EXPLAIN	equ	66h
PUTPNT	equ	0F3F8h
GETPNT	equ	0F3FAh
SRCH	equ	16h

	include	"fntdef.inc"

; palette numbers
C_BG	equ	0
C_PN	equ	1
C_HD	equ	2
C_LN	equ	3
C_TX	equ	4
C_T2	equ	5
C_DT	equ	6
C_AC	equ	7
C_CY	equ	8
C_MT	equ	9
C_VI	equ	10
C_CO	equ	11
C_DK	equ	13

PY	equ	3
PH	equ	181
PW	equ	249
PX0	equ	4
PX1	equ	259
NROW	equ	13
PITCH	equ	11		; row pitch in 212 lines
IPITCH	equ	13		; row pitch in 424 (interlace): two blank lines between rows
INROW	equ	28		; rows in 424
ROW0	equ	PY+27
MAXE	equ	188
ESZ	equ	20

; panel struct
PS_X	equ	0
PS_COUNT	equ	2
PS_CUR	equ	4
PS_TOP	equ	6
PS_ENT	equ	8
PS_PATH	equ	10
PS_ID	equ	12
PS_SZ	equ	13

	org	100h
start:	call	get_args
	ld	a,(0FCAFh)
	ld	(oldmode),a
	call	get_self
	call	v_detect
	jr	z,st_ok
	ld	de,s_nov
	call	prt
	jp	0
st_ok:	call	font_open
	jr	z,st_fo
	ld	de,s_nofnt
	call	prt
	jp	0
st_fo:	ld	a,0FFh
	ld	(ov_cur),a
	xor	a
	ld	(msgp),a
	ld	(msgp+1),a
	ld	(font_f),a
	ld	(cfn),a
	ld	(cfn+1),a
	ld	(ilace),a
	ld	(actp),a
	ld	(kinv),a
	ld	(smode),a
	ld	(kd_pr),a
	ld	(gp0),a
	ld	(gp1),a
	ld	de,disk_err
	ld	c,F_DEFER
	call	BDOS
	xor	a
	ld	hl,tags
	ld	de,tags+1
	ld	bc,TAGSZ-1
	ld	(hl),a
	ldir
	call	panels_init
	call	restore_state
	ld	a,(argsc)
	or	a
	jr	z,st_na
	dec	a
	ld	(ilace),a
st_na:	call	set_mode
	call	font_load
	call	scr_init
	call	panels_read
	call	draw_all
	ld	a,(rs_ret)
	or	a
	call	nz,kb_flush	; an Enter etc. typed while loading must not act
	call	key_loop
	call	ini_save
	call	scr_exit
	ld	de,0
	ld	c,F_DEFER
	call	BDOS
	ld	a,(fhd)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	ld	c,0
	jp	BDOS

; command line: /212 or /424 -> argsc = 1 / 2
get_args:
	xor	a
	ld	(argsc),a
	ld	a,(80h)
	or	a
	ret	z
	ld	b,a
	ld	hl,81h
ga1:	ld	a,(hl)
	inc	hl
	cp	'/'
	jr	nz,ga2
	ld	a,(hl)
	cp	'2'
	jr	z,ga3
	cp	'4'
	jr	nz,ga2
	inc	a
ga3:	sub	'1'
	ld	(argsc),a
	ret
ga2:	djnz	ga1
	ret

; startup: read X86FC2.INI (slot 1, entry 0) without any message when the OVL is missing
ini_load:
	ld	hl,OVBASE
	jr	il_0
ini_lists:
	ld	hl,OVBASE+6
il_0:	push	hl
	ld	a,1
	ld	(ov_id),a
	call	ov_load
	jr	z,il_1
	pop	hl
	ret
il_1:	ld	a,1
	ld	(ov_cur),a
	pop	hl
	jp	(hl)
ini_saved:
	call	ini_save
	jp	draw_all_k
ini_save:
	ld	b,1
	ld	a,1
	jp	ov_go

prt:	ld	c,F_STROUT		; DE = ASCIIZ, DOS wants '$'
	push	de
pr1:	ld	a,(de)
	inc	de
	or	a
	jr	nz,pr1
	dec	de
	ld	a,'$'
	ld	(de),a
	pop	de
	ld	c,F_STROUT
	jp	BDOS

; ---------------------------------------------------------------- V9968 detect
v_detect:
	di
	xor	a
	out	(9Ch),a
	ld	c,21
	xor	a
	call	vr
	ld	a,1
	out	(99h),a
	ld	a,8Fh
	out	(99h),a
	in	a,(99h)
	push	af
	xor	a
	out	(99h),a
	ld	a,8Fh
	out	(99h),a
	pop	af
	rrca
	and	1Fh
	cp	3
	jr	z,vd_ok
	push	af
	ld	c,21
	ld	a,1
	call	vr
	pop	af
	ei
	cp	3
	ret
vd_ok:	ei
	cp	3
	ret

; write A to VDP register C
vr:	out	(99h),a
	ld	a,c
	or	80h
	out	(99h),a
	ret

; ---------------------------------------------------------------- DOS calls on a file or folder that may be "in use"
; Nextor's in-use test looks only at the entry number inside the directory sector (0..15), so a call that changes entry N
; of any folder of a drive fails with .FOPEN while a file is open whose own entry number is also N (the font, the file
; being copied or unpacked). Only then: close our files, make the call again, open them again. A call whose target
; really is one of those files keeps the error.
dosx:	ld	(dx_a),a
	ld	(dx_bc),bc
	ld	(dx_de),de
	ld	(dx_hl),hl
	ld	(dx_ix),ix
	call	BDOS
	cp	0CAh
	ret	nz
	ld	a,(dx_bc)
	cp	F_HFTIME		; a handle call: there is no path to look at
	jr	z,dx_go
	ld	de,(dx_de)
	ld	ix,dx_fib1
	call	dx_find
	jr	nz,dx_go
	ld	de,fnpath
	call	dx_same
	jr	z,dx_no
	ld	de,(hold_p)
	ld	a,d
	or	e
	jr	z,dx_go
	call	dx_same
	jr	z,dx_no
dx_go:	ld	a,(fhd)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	ld	hl,(hold_p)
	ld	a,h
	or	l
	jr	z,dx_1
	ld	hl,(hold_h)
	ld	b,(hl)
	ld	c,F_CLOSE
	call	BDOS
dx_1:	ld	a,(dx_a)
	ld	bc,(dx_bc)
	ld	de,(dx_de)
	ld	hl,(dx_hl)
	ld	ix,(dx_ix)
	call	BDOS
	push	af
	push	bc
	push	de
	push	hl
	ld	de,fnpath
	call	dx_open
	ld	(fhd),a
	ld	de,(hold_p)
	ld	a,d
	or	e
	jr	z,dx_2
	call	dx_open
	ld	hl,(hold_h)
	ld	(hl),a
dx_2:	pop	hl
	pop	de
	pop	bc
	pop	af
	ret
dx_no:	ld	a,0CAh
	or	a
	ret
; DE = path : open for reading -> A = handle, 0FFh = failed
dx_open:
	ld	a,1
	ld	c,F_OPEN
	call	BDOS
	or	a
	ld	a,b
	ret	z
	ld	a,0FFh
	ret
; DE = path, IX = 64-byte FIB : Z = found
dx_find:
	ld	b,SRCH
	ld	c,F_FFIRST
	call	BDOS
	or	a
	ret
; DE = path of an open file : Z = it is the entry in dx_fib1 (same drive and first cluster)
dx_same:
	ld	ix,dx_fib2
	call	dx_find
	ret	nz
	ld	hl,(dx_fib2+19)
	ld	a,h
	or	l
	jr	z,dx_diff
	ld	de,(dx_fib1+19)
	sbc	hl,de
	ret	nz
	ld	a,(dx_fib1+25)
	ld	hl,dx_fib2+25
	cp	(hl)
	ret
dx_diff:
	inc	a
	ret

; ---------------------------------------------------------------- font
font_open:
	ld	hl,SELFPATH
	ld	de,specbuf
	ld	b,0
fo1:	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	or	a
	jr	z,fo2
	cp	'\'
	jr	z,fo3
	cp	':'
	jr	nz,fo1
fo3:	ld	a,e
	sub	specbuf & 0FFh
	ld	b,a
	jr	fo1
fo2:	ld	a,b
	or	a
	jr	z,fo5
	ld	e,a
	ld	d,0
	ld	hl,specbuf
	add	hl,de
	ex	de,hl
	ld	hl,fntname
fo4:	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	or	a
	jr	nz,fo4
	ld	de,specbuf
	call	fo_try
	ret	z
fo5:	ld	de,fntname
fo_try:	push	de
	ld	l,e
	ld	h,d
	ld	de,fnpath
	call	copy_z
	ld	hl,0
	ld	(hold_p),hl
	pop	de
	ld	a,1
	ld	c,F_OPEN
	call	BDOS
	or	a
	ret	nz
	ld	a,b
	ld	(fhd),a
	ld	de,gbuf			; header 'XF2',2
	ld	hl,4
	call	rd_file
	or	a
	ret	nz
	ld	hl,gbuf
	ld	de,fnthdr
	ld	b,4
fh1:	ld	a,(de)
	cp	(hl)
	ret	nz
	inc	hl
	inc	de
	djnz	fh1
	xor	a
	ret

; glyph file formats: Latin 10 bytes (col0 rows 0-9), Hangul 11 bytes (col0 rows 0-8, 9 bits of col1) -> gbuf as 2 cols x 11 rows
lat_unp:
	ld	hl,gbuf+10
	ld	de,gbuf+11
	ld	bc,11
	ld	(hl),0
	ldir
	ret
han_unp:
	ld	hl,gbuf+32
	ld	de,gbuf
	ld	bc,9
	ldir
	xor	a
	ld	(de),a
	inc	de
	ld	(de),a
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	ld	hl,gbuf+11
	ld	d,9
hu1:	srl	b
	rr	c
	sbc	a,a
	and	80h
	ld	(hl),a
	inc	hl
	dec	d
	jr	nz,hu1
	ld	(hl),d
	inc	hl
	ld	(hl),d
	ret
fnthdr:	db	'X','F','2',2

; own path (DOS2 shell puts it in PROGRAM) -> SELFPATH, default X86FC2.COM
get_self:
	ld	hl,envn_prog
	ld	de,SELFPATH
	ld	b,63
	ld	c,F_GENV
	call	BDOS
	ld	a,(SELFPATH)
	or	a
	ret	nz
	ld	hl,txt_self
	ld	de,SELFPATH
	ld	bc,10
	ldir
	ret

; B = handle from (fh); DE = buffer; HL = count
rd_file:
	ld	a,(fhd)
	ld	b,a
	ld	c,F_READ
	jp	BDOS

font_load:
	ld	de,latadv
	ld	hl,95
	call	rd_file
font_lat:
	xor	a
	ld	(cchk),a
	ld	de,SECBUF		; all 95 Latin glyphs in one read (SECBUF lower 1024 is free here)
	ld	hl,LGS*95
	call	rd_file
	ld	hl,SECBUF
	ld	(vdst),hl
fl1:	ld	hl,(vdst)		; Latin glyph i -> VRAM 20000h + i*32
	ld	de,gbuf
	ld	bc,LGS
	ldir
	ld	(vdst),hl
	call	lat_unp
	ld	a,(cchk)
	ld	l,a
	ld	h,0
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	di
	ld	c,2
	call	vwr
	call	gl_out
	ei
	ld	hl,cchk
	inc	(hl)
	ld	a,95
	cp	(hl)
	jr	nz,fl1
	ld	a,(font_f)
	or	a
	ret	nz
	ld	a,1
	ld	(font_f),a
	ld	hl,0A000h		; EUC table (4700 bytes) -> VRAM 2A000h, 1024 bytes at a time
	ld	(vdst),hl
	ld	a,5
	ld	(cchk),a
fe1:	ld	hl,1024
	ld	a,(cchk)
	cp	1
	jr	nz,fe2
	ld	hl,604
fe2:	push	hl
	ld	de,SECBUF
	call	rd_file
	ld	hl,(vdst)
	di
	ld	c,2
	call	vwr
	pop	bc
	push	bc
	ld	hl,SECBUF
fe3:	ld	a,(hl)
	out	(98h),a
	inc	hl
	dec	bc
	ld	a,b
	or	c
	jr	nz,fe3
	ei
	pop	de
	ld	hl,(vdst)
	add	hl,de
	ld	(vdst),hl
	ld	hl,cchk
	dec	(hl)
	jr	nz,fe1
	ret

; gbuf glyph (2 columns x 11 rows) -> VDP data port, 32 bytes; interlace: even/odd rows split
gl_out:	ld	a,(ilace)
	or	a
	jr	nz,go_il
	ld	hl,gbuf
	ld	b,GSZ
go1:	ld	a,(hl)
	out	(98h),a
	inc	hl
	djnz	go1
	ld	b,32-GSZ
	xor	a
go2:	out	(98h),a
	djnz	go2
	ret
go_il:	ld	hl,gbuf			; even rows: 6 per column
	call	go_ev
	ld	hl,gbuf+11
	call	go_ev
	ld	b,4
	xor	a
go3:	out	(98h),a
	djnz	go3
	ld	hl,gbuf+1		; odd rows: 5 per column
	call	go_od
	ld	hl,gbuf+12
	call	go_od
	ld	b,6
	xor	a
go4:	out	(98h),a
	djnz	go4
	ret
go_ev:	ld	b,6
	jr	go_l
go_od:	ld	b,5
go_l:	ld	a,(hl)
	out	(98h),a
	inc	hl
	inc	hl
	djnz	go_l
	ret

; VRAM read address: C = A17..A16, HL = A15..A0
vrd:	ld	a,h
	rlca
	rlca
	and	3
	ld	b,a
	ld	a,c
	add	a,a
	add	a,a
	or	b
	out	(99h),a
	ld	a,8Eh
	out	(99h),a
	ld	a,l
	out	(99h),a
	ld	a,h
	and	3Fh
	out	(99h),a
	ret

; VRAM write address: C = A17..A16, HL = A15..A0
vwr:	ld	a,h
	rlca
	rlca
	and	3
	ld	b,a
	ld	a,c
	add	a,a
	add	a,a
	or	b
	out	(99h),a
	ld	a,8Eh
	out	(99h),a
	ld	a,l
	out	(99h),a
	ld	a,h
	and	3Fh
	or	40h
	out	(99h),a
	ret

; ---------------------------------------------------------------- screen
scr_init:
	di
	ld	c,21
	xor	a
	call	vr
	ld	c,1
	ld	a,20h			; display off: VRAM still holds the DOS screen tables and the old panels
	call	vr
	ld	c,20
	ld	a,19h
	call	vr
	ld	c,0
	ld	a,0Ah
	call	vr
	ld	c,2
	ld	a,1Fh
	call	vr
	ld	c,7
	xor	a
	call	vr
	ld	c,12			; LFMM paints the glyph background with R#12 : must be 0 (transparent), other programs leave it set
	xor	a
	call	vr
	ld	c,13
	xor	a
	call	vr
	ld	c,8
	ld	a,0Ah
	call	vr
	ld	a,(ilace)
	call	vr9
	ld	c,14
	xor	a
	call	vr
	ld	hl,mx
	ld	de,mx+1
	ld	bc,12
	xor	a
	ld	(hl),a
	ldir
	ld	hl,mdlg
	ld	de,mdlg+1
	ld	bc,4
	xor	a
	ld	(hl),a
	ldir
	ld	hl,256
	ld	(mx),hl
	ld	hl,100
	ld	(my),hl
	call	set_pal
; clear the screen and say that the folders are being read (big folders take long), then display on
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,(v_ht)
	ld	(fh8),hl
	ld	hl,0
	ld	de,0
	ld	bc,512
	call	rcxh
	ld	a,C_TX
	ld	(tcol),a
	ld	hl,190
	ld	(tx),hl
	ld	hl,(v_ht)
	srl	h
	rr	l
	ld	(ty),hl
	ld	hl,s_wait
	call	puts
	di
	ld	c,1
	ld	a,60h
	call	vr
	ei
	ret

; palette 0..15 ; the extended palette mode (R#20 bit 4) is already on
set_pal:	di
	ld	c,16
	xor	a
	call	vr
	ld	hl,pal5
	ld	b,48
sp1:	ld	a,(hl)
	out	(9Ah),a
	inc	hl
	djnz	sp1
	ei
	ret

scr_exit:
	di
	ld	a,(0FFE8h)
	ld	c,9
	call	vr
	ld	c,20
	xor	a
	call	vr
	ld	c,21
	ld	a,1
	call	vr
	ld	c,16
	xor	a
	call	vr
	ld	hl,defpal
	ld	b,32
sx1:	ld	a,(hl)
	out	(9Ah),a
	inc	hl
	djnz	sx1
	ei
	ld	a,(oldmode)
	ld	iy,(0FCC0h)
	ld	ix,005Fh
	call	001Ch
	ei
	ret

; IX = panel, DE = rn : the name under the cursor (so the re-read finds it again)
kd_cur:	xor	a
	ld	(de),a
	push	de
	call	ixl_cnt
	ld	a,h
	or	l
	jr	z,kc1
	call	ixe_cur
	call	ent_ptr
	pop	de
	jp	copy_z
kc1:	pop	de
	ret

defpal:	db	00h,0,00h,0,11h,5,33h,6,17h,1,27h,3,51h,1,27h,6
	db	71h,1,73h,3,61h,6,64h,6,11h,4,65h,2,55h,5,77h,7

; ---------------------------------------------------------------- VDP commands
wce:	ld	a,2
	out	(99h),a
	ld	a,8Fh
	out	(99h),a
wc1:	in	a,(99h)
	rra
	jr	c,wc1
	xor	a
	out	(99h),a
	ld	a,8Fh
	out	(99h),a
	ret

; rectangle from vars fx fy fw fh fcol (interlace: even lines -> page 0, odd lines -> page 1 at y+256)
rectv:	ld	a,(ilace)
	or	a
	jr	z,rectv1
	ld	hl,(fy)
	ld	de,(fh8)
	add	hl,de
	ld	(rl_end),hl
	ld	hl,(fy)
	ld	(rl_y0),hl
	inc	hl
	res	0,l			; first even line
	ld	de,0
	call	rl_one
	ld	hl,(rl_y0)
	set	0,l			; first odd line
	ld	de,256
rl_one:	push	de
	ld	(rl_f),hl
	ld	de,(rl_end)
	ex	de,hl
	or	a
	sbc	hl,de			; end - first
	pop	de
	ret	z
	ret	c
	inc	hl
	srl	h
	rr	l
	ld	(fh8),hl
	ld	hl,(rl_f)
	srl	h
	rr	l
	add	hl,de
	ld	(fy),hl
rectv1:	di
	call	wce
	ld	a,36
	out	(99h),a
	ld	a,91h
	out	(99h),a
	ld	hl,(fx)
	ld	a,l
	out	(9Bh),a
	ld	a,h
	out	(9Bh),a
	ld	hl,(fy)
	ld	a,l
	out	(9Bh),a
	ld	a,h
	out	(9Bh),a
	ld	hl,(fw)
	ld	a,l
	out	(9Bh),a
	ld	a,h
	out	(9Bh),a
	ld	hl,(fh8)
	ld	a,l
	out	(9Bh),a
	ld	a,h
	out	(9Bh),a
	ld	a,(fcol)
	out	(9Bh),a
	xor	a
	out	(9Bh),a
	ld	a,80h
	out	(9Bh),a
	ei
	ret

; HL=x DE=y BC=w A=h, colour already in (fcol)
rcx:	ld	(fx),hl
	ld	(fy),de
	ld	(fw),bc
	ld	l,a
	ld	h,0
	ld	(fh8),hl
	jp	rectv
rcxh:	ld	(fx),hl
	ld	(fy),de
	ld	(fw),bc
	jp	rectv

; inline rectangle: call ri / dw x,y,w,h / db col
ri:	pop	hl
	ld	de,fx
	ld	bc,9
	ldir
	push	hl
	jp	rectv

; glyph via LFMM: DE = src A15..0, C = src A17..16, B = nx
; interlace: the cache slot holds the even rows at +0 (6 rows) and the odd rows at +16 (5 rows)
gl_draw:
	ld	a,(ilace)
	or	a
	jr	nz,gl_il
	ld	hl,(ty)
	ld	(cy),hl
	ld	a,ROWS
	ld	(cny),a
	jr	gl_cmd
gl_il:	push	bc
	push	de
	ld	hl,(ty)
	ld	a,l
	and	1
	ld	(cpln),a
	srl	h
	rr	l
	call	gl_pl
	ld	(cy),hl
	ld	a,6
	ld	(cny),a
	call	gl_cmd
	pop	de
	pop	bc
	ld	hl,16
	add	hl,de
	ex	de,hl
	jr	nc,gl_i2
	inc	c
gl_i2:	ld	hl,(ty)
	inc	hl
	srl	h
	rr	l
	ld	a,(cpln)
	xor	1
	ld	(cpln),a
	call	gl_pl
	ld	(cy),hl
	ld	a,5
	ld	(cny),a
gl_cmd:	di
	push	bc
	push	de
	call	wce
	ld	a,32
	out	(99h),a
	ld	a,91h
	out	(99h),a
	pop	de
	pop	bc
	ld	a,e
	out	(9Bh),a
	ld	a,d
	out	(9Bh),a
	ld	a,c
	out	(9Bh),a
	xor	a
	out	(9Bh),a
	ld	hl,(tx)
	ld	a,l
	out	(9Bh),a
	ld	a,h
	out	(9Bh),a
	ld	hl,(cy)
	ld	a,l
	out	(9Bh),a
	ld	a,h
	out	(9Bh),a
	ld	a,b
	out	(9Bh),a
	xor	a
	out	(9Bh),a
	ld	a,(cny)
	out	(9Bh),a
	xor	a
	out	(9Bh),a
	ld	a,(tcol)
	out	(9Bh),a
	xor	a
	out	(9Bh),a
	ld	a,18h
	out	(9Bh),a
	ei
	ret

; HL = line, (cpln) = plane : plane 1 -> +256
gl_pl:	ld	a,(cpln)
	or	a
	ret	z
	inc	h
	ret

; ---------------------------------------------------------------- text
; getch: HL = string. A=0 end; A=1 latin (B = idx 0..94); A=2 hangul (DE = idx). HL advanced
getch:	ld	a,(hl)
	or	a
	ret	z
	inc	hl
	cp	80h
	jr	nc,gc_hi
	sub	20h
	jr	c,gc_q
	cp	95
	jr	c,gc_l
gc_q:	ld	a,'?'-20h
gc_l:	ld	b,a
	ld	a,1
	ret
gc_hi:	sub	0B0h
	jr	c,gc_q
	cp	25
	jr	nc,gc_q
	ld	b,a
	ld	a,(hl)
	sub	0A1h
	jr	c,gc_q
	cp	94
	jr	nc,gc_q
	inc	hl
	push	hl
	ld	l,a
	ld	h,0
	ld	de,94
	inc	b
	dec	b
	jr	z,gc_m
gc_ml:	add	hl,de
	djnz	gc_ml
gc_m:	add	hl,hl
	ld	de,0A000h
	add	hl,de
	di
	ld	c,2
	call	vrd
	in	a,(98h)
	ld	e,a
	in	a,(98h)
	ld	d,a
	ei
	pop	hl
	ld	a,2
	ret

; draw string HL at (tx,ty) colour tcol
puts:	call	getch
	or	a
	ret	z
	cp	2
	jr	z,pu_h
	push	hl
	ld	a,b
	call	put_lat
	pop	hl
	jr	puts
pu_h:	push	hl
	call	put_han
	pop	hl
	jr	puts

; A = latin idx
put_lat:
	ld	e,a
	ld	d,0
	ld	hl,latadv
	add	hl,de
	ld	a,(hl)
	push	af
	ld	a,e
	or	a
	jr	z,pl_sp
	ld	l,e
	ld	h,0
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ex	de,hl
	ld	c,2
	ld	b,2
	call	gl_draw
pl_sp:	pop	af
	ld	e,a
	ld	d,0
	ld	hl,(tx)
	add	hl,de
	ld	(tx),hl
	ret

; DE = hangul idx
put_han:
	ld	(g_idx),de
	ld	a,d
	and	3
	ld	h,a
	ld	l,e
	ld	(g_slot),hl
	add	hl,hl
	ld	bc,tags
	add	hl,bc
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	inc	de
	ld	a,c
	cp	e
	jr	nz,ph_miss
	ld	a,b
	cp	d
	jr	z,ph_hit
ph_miss:
	call	han_load
ph_hit:	ld	hl,(g_slot)
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	de,1000h
	add	hl,de
	ld	c,2
	jr	nc,ph_b
	inc	c
ph_b:	ex	de,hl
	ld	b,2
	call	gl_draw
	ld	hl,(tx)
	ld	de,HADV
	add	hl,de
	ld	(tx),hl
	ret

; load glyph (g_idx) from file into VRAM cache slot (g_slot)
han_load:
	push	ix
	push	iy
	ld	hl,0
	xor	a
	ld	c,HGS
	ld	de,(g_idx)
hl1:	add	hl,de
	adc	a,0
	dec	c
	jr	nz,hl1
	ld	de,HANOFS
	add	hl,de
	adc	a,0
	ld	e,a
	ld	d,0
	ld	a,(fhd)
	ld	b,a
	xor	a
	ld	c,F_SEEK
	call	BDOS
	ld	de,gbuf+32
	ld	hl,HGS
	call	rd_file
	call	han_unp
	di
	ld	hl,(g_slot)
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	de,1000h
	add	hl,de
	ld	c,2
	jr	nc,hl2
	inc	c
hl2:	call	vwr
	call	gl_out
	ei
	ld	hl,(g_slot)
	add	hl,hl
	ld	de,tags
	add	hl,de
	ld	de,(g_idx)
	inc	de
	ld	(hl),e
	inc	hl
	ld	(hl),d
	pop	iy
	pop	ix
	ret

; text width of HL string -> DE
tw:	push	hl
	ld	hl,0
	ld	(twv),hl
	pop	hl
tw1:	call	getch
	or	a
	jr	z,tw9
	cp	2
	jr	z,tw_h
	push	hl
	ld	e,b
	ld	d,0
	ld	hl,latadv
	add	hl,de
	ld	a,(hl)
	ld	e,a
	ld	d,0
	ld	hl,(twv)
	add	hl,de
	ld	(twv),hl
	pop	hl
	jr	tw1
tw_h:	push	hl
	ld	hl,(twv)
	ld	de,HADV
	add	hl,de
	ld	(twv),hl
	pop	hl
	jr	tw1
tw9:	ld	de,(twv)
	ret

; right aligned: HL = string, DE = right edge x ; (ty,tcol set)
putr:	push	hl
	push	de
	call	tw
	pop	hl
	or	a
	sbc	hl,de
	ld	(tx),hl
	pop	hl
	jp	puts

; ---------------------------------------------------------------- numbers
; DEHL / 10 -> DEHL, A = remainder
div10:	xor	a
	ld	b,32
d10:	add	hl,hl
	rl	e
	rl	d
	rla
	cp	10
	jr	c,d10n
	sub	10
	inc	l
d10n:	djnz	d10
	ret

; DEHL -> decimal ASCIIZ in sbuf
fmt32:	ld	c,0
f32l:	push	bc
	call	div10
	pop	bc
	add	a,'0'
	push	af
	inc	c
	ld	a,d
	or	e
	or	h
	or	l
	jr	nz,f32l
	ld	hl,sbuf
f32o:	pop	af
	ld	(hl),a
	inc	hl
	dec	c
	jr	nz,f32o
	ld	(hl),0
	ret

; A (0..99) -> two chars at (HL++)
put2:	ld	b,'0'
p2l:	cp	10
	jr	c,p2d
	sub	10
	inc	b
	jr	p2l
p2d:	ld	(hl),b
	inc	hl
	add	a,'0'
	ld	(hl),a
	inc	hl
	ret

; HL = FAT date word -> "MM-DD" in sbuf
fmt_date:
	ld	a,l
	and	1Fh
	ld	c,a
	ld	a,l
	rlca
	rlca
	rlca
	and	7
	ld	b,a
	ld	a,h
	and	1
	rlca
	rlca
	rlca
	or	b
	ld	hl,sbuf
	call	put2
	ld	(hl),'-'
	inc	hl
	ld	a,c
	call	put2
	ld	(hl),0
	ret

; ---------------------------------------------------------------- directory
panels_init:
	ld	hl,pan0
	ld	de,pan0+1
	ld	bc,2*PS_SZ-1
	ld	(hl),0
	ldir
	ld	c,F_CURDRV
	call	BDOS
	add	a,'A'
	ld	(path0),a
	ld	a,':'
	ld	(path0+1),a
	ld	a,'\'
	ld	(path0+2),a
	ld	de,cdbuf
	ld	b,0
	ld	c,F_GETCD
	call	BDOS
	ld	hl,cdbuf
	ld	de,path0+3
pi1:	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	or	a
	jr	nz,pi1
	ld	hl,path0
	ld	de,path1
	ld	bc,68
	ldir
	ld	ix,pan0
	ld	hl,PX0
	ld	(ix+PS_X),l
	ld	(ix+PS_X+1),h
	ld	hl,ent0
	ld	(ix+PS_ENT),l
	ld	(ix+PS_ENT+1),h
	ld	hl,path0
	ld	(ix+PS_PATH),l
	ld	(ix+PS_PATH+1),h
	ld	(ix+PS_ID),0
	ld	ix,pan1
	ld	hl,PX1
	ld	(ix+PS_X),l
	ld	(ix+PS_X+1),h
	ld	hl,ent1
	ld	(ix+PS_ENT),l
	ld	(ix+PS_ENT+1),h
	ld	hl,path1
	ld	(ix+PS_PATH),l
	ld	(ix+PS_PATH+1),h
	ld	(ix+PS_ID),1
	ret

; read both panels, put the cursor on the restored names (rn0/rn1)
panels_read:
	call	read_both
	ld	ix,pan0
	ld	hl,rn0
	call	rs_find
	ld	ix,pan1
	ld	hl,rn1
rs_find:
	ld	a,(hl)
	or	a
	ret	z
	ld	de,inb
	ld	bc,13
	ldir
	jp	find_cur

; both panels; when they show the same folder it is read once and copied.  Ends with IX = pan1
read_both:
	ld	ix,pan0
	call	readdir
	ld	ix,pan0
	call	ixl_path
	push	hl
	ld	ix,pan1
	call	ixl_path
	pop	de
rb_cmp:	ld	a,(de)
	cp	(hl)
	jp	nz,readdir
	inc	hl
	inc	de
	or	a
	jr	nz,rb_cmp
	call	gp_save			; IX = pan1
	ld	hl,(pan0+PS_COUNT)
	ld	(pan1+PS_COUNT),hl
	ld	a,h
	or	l
	ret	z
	ld	d,h			; count -> bytes of entries (x20) and of long names (x64)
	ld	e,l
	add	hl,hl
	add	hl,hl
	add	hl,de
	add	hl,hl
	add	hl,hl
	ld	b,h
	ld	c,l
	ld	de,(pan1+PS_ENT)
	ld	hl,(pan0+PS_ENT)
	ldir
	ld	hl,(pan0+PS_COUNT)
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ex	de,hl			; DE = bytes left
	ld	hl,0			; HL = offset from 30000h
rb_lp:	ld	bc,1024
	ld	a,d
	cp	4
	jr	nc,rb_n
	ld	b,d
	ld	c,e
rb_n:	push	de
	push	hl
	push	bc
	di
	ld	c,3
	call	vrd
	pop	bc
	push	bc
	ld	hl,SECBUF
rb_r:	in	a,(98h)
	ld	(hl),a
	inc	hl
	dec	bc
	ld	a,b
	or	c
	jr	nz,rb_r
	pop	bc
	pop	hl
	push	hl
	push	bc
	ld	de,MAXE*64		; panel 1 names start here
	add	hl,de
	ld	c,3
	call	vwr
	pop	bc
	push	bc
	ld	hl,SECBUF
rb_w:	ld	a,(hl)
	out	(98h),a
	inc	hl
	dec	bc
	ld	a,b
	or	c
	jr	nz,rb_w
	ei
	pop	bc
	pop	hl
	add	hl,bc
	ex	de,hl
	pop	hl
	or	a
	sbc	hl,bc
	ex	de,hl
	ld	a,d
	or	e
	jr	nz,rb_lp
	ret

; IX = panel : read directory (dirs first, then files) in one pass.  A folder that cannot be read (drive not
; ready, folder gone): DOS message on the info line, back to the last folder that could be read, else the root
readdir:
	xor	a
	ld	(rd_er),a
	call	rd_once
	jr	z,rd_good
	ld	(rd_er),a
	call	gp_ptr
	ld	a,(hl)
	or	a
	jr	z,rd_rt
	push	hl
	call	ixl_path
	ex	de,hl
	pop	hl
	ld	bc,68
	ldir
	call	rd_once
	jr	z,rd_good
rd_rt:	call	ixl_path
	inc	hl
	inc	hl
	inc	hl
	ld	(hl),0
	call	rd_once
	jr	z,rd_good
	ld	(ix+PS_COUNT),0		; still unreadable: empty list, no sector reads
	ld	(ix+PS_COUNT+1),0
	jr	rd_msgo
rd_good:
	call	gp_save
	ld	hl,(dcnt)
	ld	(ix+PS_COUNT),l
	ld	(ix+PS_COUNT+1),h
	call	lfn_scan
	call	sort_all
rd_msgo:
	ld	a,(rd_er)
	or	a
	ret	z
	ld	b,a
	push	ix
	ld	de,rd_msg
	ld	c,F_EXPLAIN
	call	BDOS
	pop	ix
	ld	hl,rd_msg
	ld	(msgp),hl
	ret

; IX = panel -> HL = the path this panel last read without error
gp_ptr:	ld	hl,gp0
	ld	a,(ix+PS_ID)
	or	a
	ret	z
	ld	hl,gp1
	ret
gp_save:
	call	gp_ptr
	ex	de,hl
	call	ixl_path
	ld	bc,68
	ldir
	ret

; one try. A = 0 (Z) ok, else the DOS error. A disk error aborts (disk_err) and DOS calls rd_ab
rd_once:
	ld	hl,txt_star
	ld	de,specbuf
	call	mkpath
	ld	hl,0
	ld	(dcnt),hl
	ld	l,(ix+PS_ENT)
	ld	h,(ix+PS_ENT+1)
	ld	(dbase),hl
	ld	hl,0
	ld	(dn),hl
	xor	a
	ld	(kd_er),a
	push	ix
	ld	(kd_sp),sp
	ld	de,rd_ab
	ld	c,F_DEFAB
	call	BDOS
	ld	a,1
	ld	(kd_pr),a
	call	rd_pass
ro_end:	push	af
	call	kd_end
	pop	af
	pop	ix
	or	a
	ret
rd_ab:	ld	sp,(kd_sp)		; A = abort code (Ctrl+STOP etc. when no disk error was seen)
	ld	b,a
	ld	a,(kd_er)
	or	a
	jr	nz,ro_end
	ld	a,b
	jr	ro_end

rd_pass:
	ld	de,specbuf
	ld	b,SRCH
	ld	c,F_FFIRST
	call	bdos_fib
	jr	nz,rdp_e
rp1:	call	dr_add
	ld	c,F_FNEXT
	call	bdos_fib
	jr	z,rp1
rdp_e:	cp	0D7h			; .NOFIL = normal end
	ret	nz
	xor	a
	ret

bdos_fib:
	push	ix
	ld	ix,FIB
	call	BDOS
	pop	ix
	or	a
	ret

; folders are kept in front of the files (both in directory order); when the list is full a folder pushes out the last file
dr_add:	ld	a,(FIB+14)
	ld	b,a
	and	08h
	ret	nz
	ld	a,b
	and	10h
	jr	z,da_file
	ld	hl,FIB+1
	ld	a,(hl)
	cp	'.'
	jr	nz,da_dir
	inc	hl
	ld	a,(hl)
	or	a
	ret	z
da_dir:	ld	hl,(dn)
	ld	de,MAXE
	or	a
	sbc	hl,de
	ret	nc
	ld	hl,(dcnt)
	or	a
	sbc	hl,de
	jr	c,da_d1
	ld	hl,MAXE-1
	ld	(dcnt),hl
da_d1:	ld	hl,(dcnt)		; move the files up one place
	ld	de,(dn)
	or	a
	sbc	hl,de
	jr	z,da_d2
	call	x20
	ld	b,h
	ld	c,l
	ld	hl,(dcnt)
	call	dr_ptr
	push	hl
	ld	de,ESZ-1
	add	hl,de
	ex	de,hl
	pop	hl
	dec	hl
	lddr
da_d2:	ld	hl,(dn)
	call	dr_put
	ld	hl,(dn)
	inc	hl
	ld	(dn),hl
	jr	da_cnt
da_file:
	ld	hl,(dcnt)
	ld	de,MAXE
	or	a
	sbc	hl,de
	ret	nc
	ld	hl,(dcnt)
	call	dr_put
da_cnt:	ld	hl,(dcnt)
	inc	hl
	ld	(dcnt),hl
	ret
; HL = n -> HL = n * 20
x20:	ld	d,h
	ld	e,l
	add	hl,hl
	add	hl,hl
	add	hl,de
	add	hl,hl
	add	hl,hl
	ret
; HL = index -> HL = entry address in the list being read
dr_ptr:	call	x20
	ld	de,(dbase)
	add	hl,de
	ret
; write the FIB as entry HL
dr_put:	call	dr_ptr
	ex	de,hl
	ld	hl,FIB+1
	ld	bc,13
	ldir
	ld	a,(FIB+14)
	ld	(de),a
	inc	de
	ld	hl,FIB+17
	ldi
	ldi
	ld	hl,FIB+21
	ld	bc,4
	ldir
	ret

; IX panel -> HL = pointer of entry number DE
ent_ptr:
	ld	h,d
	ld	l,e
	add	hl,hl
	add	hl,hl
	add	hl,de
	add	hl,hl
	add	hl,hl
	ld	e,(ix+PS_ENT)
	ld	d,(ix+PS_ENT+1)
	add	hl,de
	ret

; ---------------------------------------------------------------- drawing
draw_all:
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,(v_ht)
	ld	(fh8),hl
	ld	hl,0
	ld	de,0
	ld	bc,512
	call	rcxh
	ld	ix,pan0
	call	draw_panel
	ld	ix,pan1
	call	draw_panel
	call	draw_info
	jp	draw_keys

; IX = panel
draw_panel:
	ld	a,(ix+PS_ID)
	ld	b,a
	ld	a,(actp)
	cp	b
	ld	a,C_LN
	jr	nz,dp1
	ld	a,C_AC
dp1:	ld	(fcol),a
	ld	hl,(v_ph)
	ld	(fh8),hl
	call	ixl_x
	ld	de,PY
	ld	bc,PW
	call	rcxh
	ld	a,C_PN
	ld	(fcol),a
	ld	hl,(v_ph)
	dec	hl
	dec	hl
	ld	(fh8),hl
	call	ixl_x
	inc	hl
	ld	de,PY+1
	ld	bc,PW-2
	call	rcxh
	ld	a,(ix+PS_ID)
	ld	b,a
	ld	a,(actp)
	cp	b
	jr	nz,dp2
	ld	a,C_HD
	ld	(fcol),a
	call	ixl_x
	inc	hl
	ld	de,PY+1
	ld	bc,PW-2
	ld	a,13
	call	rcx
dp2:	; drive chip
	call	ixl_path
	ld	de,sbuf
	ld	a,(hl)
	ld	(de),a
	inc	de
	ld	a,':'
	ld	(de),a
	inc	de
	xor	a
	ld	(de),a
	ld	a,(ix+PS_ID)
	ld	b,a
	ld	a,(actp)
	cp	b
	ld	a,C_LN
	jr	nz,dp3
	ld	a,C_AC
dp3:	ld	(fcol),a
	ld	hl,sbuf
	call	tw
	push	de
	call	ixl_x
	ld	bc,4
	add	hl,bc
	ld	de,PY+2
	pop	bc
	push	bc
	push	hl
	ld	hl,8
	add	hl,bc
	ld	b,h
	ld	c,l
	pop	hl
	ld	a,11
	call	rcx
	pop	bc
	push	bc
	call	ixl_x
	ld	de,8
	add	hl,de
	ld	(tx),hl
	ld	hl,PY+2
	ld	(ty),hl
	ld	a,(ix+PS_ID)
	ld	b,a
	ld	a,(actp)
	cp	b
	ld	a,C_T2
	jr	nz,dp4
	ld	a,C_DK
dp4:	ld	(tcol),a
	ld	hl,sbuf
	call	puts
	pop	bc
	call	ixl_x
	ld	de,16
	add	hl,de
	add	hl,bc
	ld	(tx),hl
	ld	a,C_T2
	ld	(tcol),a
	call	ixl_path
	push	ix
	call	puts
	pop	ix
	; count at right
	call	ixl_cnt
	ld	e,0
	ld	d,0
	call	fmt32
	call	ixl_x
	ld	de,PW-5
	add	hl,de
	ex	de,hl
	ld	hl,sbuf
	push	ix
	call	putr
	pop	ix
	; column header (sorted column in accent colour)
	ld	a,(smode)
	cp	2
	ld	a,C_AC
	jr	c,hh1
	ld	a,C_T2
hh1:	ld	(tcol),a
	ld	hl,PY+14
	ld	(ty),hl
	call	ixl_x
	ld	de,11
	add	hl,de
	ld	(tx),hl
	ld	hl,s_name
	push	ix
	call	puts
	pop	ix
	ld	a,(smode)
	cp	2
	ld	a,C_AC
	jr	z,hh2
	ld	a,C_T2
hh2:	ld	(tcol),a
	call	ixl_x
	ld	de,PW-46
	add	hl,de
	ex	de,hl
	ld	hl,s_size
	push	ix
	call	putr
	pop	ix
	ld	a,(smode)
	cp	3
	ld	a,C_AC
	jr	z,hh3
	ld	a,C_T2
hh3:	ld	(tcol),a
	call	ixl_x
	ld	de,PW-5
	add	hl,de
	ex	de,hl
	ld	hl,s_date
	push	ix
	call	putr
	pop	ix
	ld	a,C_LN
	ld	(fcol),a
	call	ixl_x
	inc	hl
	ld	de,PY+26
	ld	bc,PW-2
	ld	a,1
	call	rcx
	; rows
	xor	a
dpr:	push	af
	call	draw_row
	pop	af
	inc	a
	ld	hl,v_nrow
	cp	(hl)
	jr	nz,dpr
	ret

; IX = panel, A = row (0..NROW-1)
draw_row:
	ld	(rowi),a
	; y = ROW0 + row * pitch
	ld	b,a
	call	pitch
	ld	e,a
	ld	d,0
	ld	hl,ROW0
	inc	b
	jr	dr_y1
dr_y0:	add	hl,de
dr_y1:	djnz	dr_y0
	ld	(ry),hl
	; entry index
	ld	a,(rowi)
	ld	e,a
	ld	d,0
	ld	l,(ix+PS_TOP)
	ld	h,(ix+PS_TOP+1)
	add	hl,de
	ld	(ridx),hl
	; selected? active?
	xor	a
	ld	(rsel),a
	call	ixe_cur
	or	a
	sbc	hl,de
	jr	nz,dr_ns
	ld	a,1
	ld	(rsel),a
dr_ns:	ld	a,(ix+PS_ID)
	ld	b,a
	ld	a,(actp)
	cp	b
	ld	a,0
	jr	nz,dr_na
	inc	a
dr_na:	ld	(ract),a
	; background
	ld	a,C_PN
	ld	b,a
	ld	a,(rsel)
	or	a
	jr	z,dr_bg
	ld	a,(ract)
	or	a
	ld	b,C_LN
	jr	z,dr_bg
	ld	b,C_AC
dr_bg:	ld	a,b
	ld	(fcol),a
	call	ixl_x
	inc	hl
	ld	de,(ry)
	ld	bc,PW-2
	call	pitch
	call	rcx
	call	dr_mark			; selected file: cyan bar
	call	pitch			; glyphs are 11 lines: centre them in the row
	sub	PITCH
	rra
	and	7
	ld	hl,ry
	add	a,(hl)
	ld	(hl),a
	jr	nc,dr_y2
	inc	hl
	inc	(hl)
dr_y2:
	; entry
	call	ixl_cnt
	ld	de,(ridx)
	or	a
	sbc	hl,de
	ret	z
	ret	c
	ld	de,(ridx)
	call	ent_ptr
	ld	(rent),hl
	; colours
	ld	a,(rsel)
	ld	b,a
	ld	a,(ract)
	and	b
	ld	(rdk),a
	ld	hl,(rent)
	ld	de,13
	add	hl,de
	bit	6,(hl)
	jr	z,dr_c0
	ld	a,1			; selected: every text of the row is dark
	ld	(rdk),a
dr_c0:	ld	hl,(rent)
	ld	de,13
	add	hl,de
	ld	a,(hl)
	and	10h
	ld	(risd),a
	ld	a,C_TX
	jr	z,dr_c1
	ld	a,C_AC
dr_c1:	ld	b,a
	ld	a,(rdk)
	or	a
	jr	z,dr_c2
	ld	b,C_DK
dr_c2:	ld	a,b
	ld	(rfg),a
	cp	C_TX			; a plain file (not a folder, not under the cursor): colour by its type
	jr	nz,dr_c4
	ld	hl,(rent)
	call	ext_col
	ld	(rfg),a
dr_c4:
	; tag
	ld	a,(risd)
	or	a
	ld	b,C_AC
	jr	nz,dr_t1
	ld	hl,(rent)
	call	ext_kind
	ld	b,C_DT
	or	a
	jr	z,dr_t1
	ld	b,C_MT
dr_t1:	ld	a,(rdk)
	or	a
	jr	z,dr_t2
	ld	b,C_DK
dr_t2:	ld	a,b
	ld	(fcol),a
	call	ixl_x
	ld	de,4
	add	hl,de
	ld	de,(ry)
	inc	de
	inc	de
	ld	bc,3
	ld	a,7
	call	rcx
	; name
	ld	a,(rfg)
	ld	(tcol),a
	call	ixl_x
	ld	de,11
	add	hl,de
	ld	(tx),hl
	ld	hl,(ry)
	ld	(ty),hl
	call	ixl_x
	ld	de,PW-92
	add	hl,de
	ld	(clipx),hl
	ld	hl,(rent)
	push	ix
	call	put_name
	ld	a,(risd)
	or	a
	jr	z,dr_nd
	ld	hl,txt_sl
	call	puts
dr_nd:	pop	ix
	; size
	ld	a,(risd)
	or	a
	jr	nz,dr_dt
	ld	a,(rdk)
	or	a
	ld	a,C_T2
	jr	z,dr_s1
	ld	a,C_DK
dr_s1:	ld	(tcol),a
	ld	hl,(rent)
	ld	de,16
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	push	de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	pop	hl
	call	fmt32
	call	ixl_x
	ld	de,PW-46
	add	hl,de
	ex	de,hl
	ld	hl,sbuf
	push	ix
	call	putr
	pop	ix
dr_dt:	; date
	ld	a,(rdk)
	or	a
	ld	a,C_DT
	jr	z,dr_d1
	ld	a,C_DK
dr_d1:	ld	(tcol),a
	ld	hl,(rent)
	ld	de,14
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ex	de,hl
	ld	a,h
	or	l
	jr	z,dr_end
	call	fmt_date
	call	ixl_x
	ld	de,PW-5
	add	hl,de
	ex	de,hl
	ld	hl,sbuf
	push	ix
	call	putr
	pop	ix
dr_end:	ret

; bar behind a selected file of row (ridx); (ry) is still the top of the row.  On the cursor row it is inset so
; that the cursor colour frames it
dr_mark:
	call	ixl_cnt
	ld	de,(ridx)
	or	a
	sbc	hl,de
	ret	z
	ret	c
	call	ent_ptr
	ld	de,13
	add	hl,de
	bit	6,(hl)
	ret	z
	ld	a,C_CY
	ld	(fcol),a
	call	ixl_x
	ld	a,(rsel)
	or	a
	jr	nz,dm_c
	inc	hl
	ld	de,(ry)
	ld	bc,PW-2
	call	pitch
	jp	rcx
dm_c:	ld	de,8
	add	hl,de
	ld	de,(ry)
	inc	de
	ld	bc,PW-15
	call	pitch
	sub	2
	jp	rcx

; HL = entry (8.3 name) : A = colour of the name (C_TX when the type is not in the table)
ext_col:
	ld	b,13
ec1:	ld	a,(hl)
	or	a
	jr	z,ec_no
	inc	hl
	cp	'.'
	jr	z,ec2
	djnz	ec1
ec_no:	ld	a,C_TX
	ret
ec2:	ex	de,hl			; DE = extension
	ld	hl,ec_tab
ec3:	ld	a,(hl)			; colour, then the extensions of that colour (3 bytes each, space padded)
	or	a
	jr	z,ec_no
	ld	c,a
	inc	hl
ec4:	ld	a,(hl)
	or	a
	jr	z,ec7
	push	de
	ld	b,3
ec5:	ld	a,(de)
	or	a
	jr	nz,ec6
	ld	a,' '			; the name has a shorter extension: compare with the padding
	dec	de
ec6:	cp	(hl)
	jr	nz,ec8
	inc	hl
	inc	de
	djnz	ec5
	pop	de
	ld	a,c
	ret
ec8:	inc	hl			; skip the rest of this extension
	djnz	ec8
	pop	de
	jr	ec4
ec7:	inc	hl
	jr	ec3
ec_tab:	db	C_CY,"COMBAT",0			; programs
	db	C_MT,"VGMVGZMIDMP3WAVMBMKSSMWM",0	; music
	db	C_CO,"ZIPLZHLZSARJPMAPCKGZ ",0	; archives
	db	C_VI,"SC5SC7SC8SR5SR7SR8SCCS12BMPPNGJPGGIFGE5PIC",0	; pictures
	db	C_AC,"ROMDSKCASMX1MX2",0	; images of cartridges and disks
	db	0

; HL = entry : A = 1 if extension is COM/BAT
ext_kind:
	ld	b,13
ek1:	ld	a,(hl)
	or	a
	jr	z,ek_no
	cp	'.'
	jr	z,ek2
	inc	hl
	djnz	ek1
ek_no:	xor	a
	ret
ek2:	inc	hl
	ld	a,(hl)
	cp	'C'
	jr	nz,ek3
	inc	hl
	ld	a,(hl)
	cp	'O'
	jr	nz,ek_no
	inc	hl
	ld	a,(hl)
	cp	'M'
	jr	nz,ek_no
	ld	a,1
	ret
ek3:	cp	'B'
	jr	nz,ek_no
	inc	hl
	ld	a,(hl)
	cp	'A'
	jr	nz,ek_no
	inc	hl
	ld	a,(hl)
	cp	'T'
	jr	nz,ek_no
	ld	a,1
	ret

; info line: message (once) or name of cursor entry in active panel
draw_info:
	ld	hl,(msgp)
	ld	a,h
	or	l
	jr	z,draw_info0
	ld	de,0
	ld	(msgp),de
	push	hl
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,0
	ld	de,(v_iy)
	ld	bc,512
	ld	a,12
	call	rcx
	ld	a,C_CO
	ld	(tcol),a
	ld	hl,6
	ld	(tx),hl
	ld	hl,(v_iy)
	inc	hl
	ld	(ty),hl
	pop	hl
	jp	puts
draw_info0:
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,0
	ld	de,(v_iy)
	ld	bc,512
	ld	a,12
	call	rcx
	ld	ix,pan0
	ld	a,(actp)
	or	a
	jr	z,di1
	ld	ix,pan1
di1:	call	sel_scan
	ld	hl,(scnt)
	ld	a,h
	or	l
	jp	nz,di_sel
	call	ixl_cnt
	call	ixe_cur
	or	a
	sbc	hl,de
	ret	z
	ret	c
	ld	(ridx),de
	call	ent_ptr
	ld	(rent),hl
	ld	a,C_TX
	ld	(tcol),a
	ld	hl,6
	ld	(tx),hl
	ld	hl,(v_iy)
	inc	hl
	ld	(ty),hl
	ld	hl,420
	ld	(clipx),hl
	ld	hl,(rent)
	call	put_name
	ld	hl,(rent)
	ld	de,13
	add	hl,de
	ld	a,(hl)
	and	10h
	ret	nz
	ld	hl,(rent)
	ld	de,16
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	push	de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	pop	hl
	call	fmt32
	ld	hl,(tx)
	ld	de,8
	add	hl,de
	ld	(tx),hl
	ld	a,C_T2
	ld	(tcol),a
	ld	hl,sbuf
	call	puts
	ld	hl,s_bytes
	ld	de,(tx)
	inc	de
	inc	de
	inc	de
	ld	(tx),de
	jp	puts

; function key bar
draw_keys:
	ld	hl,4
	ld	(kx),hl
	ld	hl,ktab
	ld	(kp),hl
	ld	a,1
	ld	(kn),a
dk1:	; remember the key's x for the mouse
	ld	a,(kn)
	add	a,a
	ld	e,a
	ld	d,0
	ld	hl,kxt-2
	add	hl,de
	ld	de,(kx)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	ld	a,(kn)
	cp	10
	jr	nz,dk_1
	ld	hl,sbuf
	ld	(hl),'1'
	inc	hl
	ld	(hl),'0'
	inc	hl
	ld	(hl),0
	jr	dk_2
dk_1:	add	a,'0'
	ld	hl,sbuf
	ld	(hl),a
	inc	hl
	ld	(hl),0
dk_2:	ld	hl,sbuf
	call	tw
	push	de
	ld	a,(kinv)
	ld	b,a
	ld	a,(kn)
	cp	b
	ld	a,C_AC
	jr	nz,dk_nc
	ld	a,C_TX
dk_nc:	ld	(fcol),a
	ld	hl,(kx)
	ld	de,(v_ky)
	pop	bc
	push	bc
	inc	bc
	inc	bc
	inc	bc
	inc	bc
	ld	a,11
	call	rcx
	ld	hl,(kx)
	inc	hl
	inc	hl
	ld	(tx),hl
	ld	hl,(v_ky)
	ld	(ty),hl
	ld	a,C_DK
	ld	(tcol),a
	ld	hl,sbuf
	call	puts
	pop	bc
	ld	hl,(kx)
	add	hl,bc
	ld	bc,7
	add	hl,bc
	ld	(tx),hl
	ld	a,C_TX
	ld	(tcol),a
	ld	hl,(kp)
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	(kp),hl
	ex	de,hl
	call	puts
	ld	hl,(tx)
	ld	de,13
	add	hl,de
	ld	(kx),hl
	ld	a,(kn)
	inc	a
	ld	(kn),a
	cp	11
	jp	nz,dk1
	ret

ktab:	dw	k1,k2,k3,k4,k5,k6,k7,k8,k9,k10

; ---------------------------------------------------------------- keys
key_loop:
kl0:	xor	a
	ld	(escup),a
	call	fk_scan
	or	a
	jr	z,kl_d
kl_fn:	cp	10
	ret	z
	cp	11
	jp	z,k_assoc
	cp	8
	jp	z,k_sort
	cp	9
	jp	z,k_drv
	cp	7
	jp	z,k_mkdir
	cp	6
	jp	z,k_ren
	cp	5
	jp	z,k_bas
	cp	4
	jp	z,k_scr
	cp	3
	jp	z,k_edit
	cp	2
	jp	z,k_view
	cp	1
	jp	z,k_help
kl_d:	call	escq		; Esc waiting behind other keys: they are all thrown away
	jp	c,kl0
	ld	e,0FFh
	ld	c,F_DIRIO
	call	BDOS
	or	a
	jr	nz,kl_k
	call	mouse
	or	a
	jr	z,kl_w
	cp	0E0h
	jr	c,kl_k
	sub	0E0h
	jp	kl_fn
kl_w:	ei
	halt
	jp	kl0
kl_k:	cp	1Bh		; Esc on the file list: nothing but an empty key buffer
	jp	z,k_esc
	cp	09h
	jp	z,k_tab
	cp	1Eh
	jp	z,k_up
	cp	1Fh
	jp	z,k_down
	cp	0Dh
	jp	z,k_enter
	cp	12h
	jp	z,k_copy
	cp	7Fh
	jp	z,k_del
	cp	20h
	jp	z,k_space
	cp	01h
	jp	z,k_all
	cp	06h
	jp	z,k_find
	cp	02h
	jp	z,k_qdir
	cp	07h
	jp	z,k_menu
	cp	04h
	jp	z,k_drv
	cp	17h
	jp	z,k_tree
	cp	18h
	jp	z,k_move
	cp	08h
	jp	z,k_bs
	cp	'/'
	jr	nz,kl_nv
	ld	b,2
	jp	ovo
kl_nv:	ld	(navk),a
	jp	k_nav
k_esc:	call	esc_fl
	jp	kl0

up_a:	cp	'a'
	ret	c
	cp	'z'+1
	ret	nc
	and	0DFh
	ret

; ---------------------------------------------------------------- mouse (BIOS GTPAD / GTTRIG, port 1 or 2)
; A pointer sprite (VRAM F000h.., sprite mode 2) shows after the first move.
; Left click = cursor, 2nd click = Enter, right click = select (Space), click on the key bar = F key.
gtpad:	ld	iy,(0FCC0h)
	ld	ix,00DBh
	jp	001Ch
gttrig:	ld	iy,(0FCC0h)
	ld	ix,00D8h
	jp	001Ch

; B = 12 (port 1) / 16 (port 2): carry = no mouse, else mdx, mdy = raw offsets
mrd:	push	bc
	ld	a,b
	call	gtpad
	pop	bc
	inc	a
	scf
	ret	nz
	push	bc
	ld	a,b
	inc	a
	call	gtpad
	pop	bc
	ld	(mdx),a
	push	bc
	ld	a,b
	add	a,2
	call	gtpad
	pop	bc
	ld	(mdy),a
	or	a
	ret

; key wait for dialogs: A = key or 0 (mouse clicks become Enter / Esc, the pointer keeps moving)
; HL = list table (see mlt) : like dkey, a left click on a list row moves the cursor there (a click on the cursor row = Enter)
;   table: dw y of row 0, db pitch, db rows shown, dw cursor var, dw top var (0 none), dw count var (0 none), db 1 = word variables
dkeyl:	ld	(mlt),hl
	call	dkey
	push	af
	ld	hl,0
	ld	(mlt),hl
	pop	af
	ret
dkey:	call	esc_flag	; A = key (0 = none), flags by A
	ret	nz
	call	escq
	jr	nc,dk9
	or	a
	ret
dk9:	ld	a,(mqn)
	or	a
	jr	z,dk0
	dec	a
	ld	(mqn),a
	ld	a,(mqk)
	ret
dk0:	ld	e,0FFh
	ld	c,F_DIRIO
	call	BDOS
	cp	1Bh
	call	z,esc_fl	; keys typed after Esc go too
	or	a
	ret	nz
	ld	a,1
	ld	(mdlg),a
	call	mouse
	push	af
	xor	a
	ld	(mdlg),a
	pop	af
	ret

; A -> HL sign-extended
sx16:	ld	l,a
	rlca
	sbc	a,a
	ld	h,a
	ret

; returns A = 0 nothing / key code / 0E0h+n = function key n
mouse:	ld	hl,mdb
	ld	a,(hl)
	or	a
	jr	z,mm_0
	dec	(hl)
mm_0:	xor	a
	ld	(mmv),a
	ld	a,(mport)
	or	a
	ld	b,a
	jr	nz,mm_r
	ld	b,12
	call	mrd
	jr	nc,mm_p
	ld	b,16
mm_r:	call	mrd
	jr	nc,mm_p
	xor	a
	ret
mm_p:	ld	a,(mdx)
	ld	hl,mdy
	or	(hl)
	jr	z,mm_b
	ld	a,1
	ld	(mmv),a
	ld	a,b
	ld	(mport),a
	ld	a,(mdx)
	call	sx16
	add	hl,hl
	ld	de,(mx)
	add	hl,de
	bit	7,h
	jr	z,mm_x1
	ld	hl,0
mm_x1:	ld	a,h
	cp	2
	jr	c,mm_x2
	ld	hl,511
mm_x2:	ld	(mx),hl
	ld	a,(mdy)
	call	sx16
	ld	a,(ilace)
	or	a
	jr	z,mm_y0
	add	hl,hl
mm_y0:	ld	de,(my)
	add	hl,de
	bit	7,h
	jr	z,mm_y1
	ld	hl,0
mm_y1:	ld	de,(v_ht)
	dec	de
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	c,mm_y2
	ex	de,hl
mm_y2:	ld	(my),hl
	ld	a,(mshow)
	or	a
	call	z,spr_on
	call	spr_pos
mm_b:	ld	a,(mport)
	or	a
	ret	z
	cp	16
	ld	a,1
	jr	nz,mb1
	inc	a
mb1:	push	af
	call	gttrig
	inc	a
	ld	b,0
	jr	nz,mb2
	set	0,b
mb2:	pop	af
	add	a,2
	push	bc
	call	gttrig
	pop	bc
	inc	a
	jr	nz,mb3
	set	1,b
mb3:	ld	a,(mbt)
	ld	c,a
	ld	a,b
	ld	(mbt),a
	ld	a,(mdlg)
	cp	3
	jr	nz,mb4
	xor	a			; editor: 1 = left pressed, 2 = left held and moved
	bit	0,b
	ret	z
	inc	a
	bit	0,c
	jr	z,mb5
	ld	a,(mmv)
	or	a
	ret	z
	ld	a,2
mb5:	ret
mb4:	ld	a,c
	cpl
	and	b
	ret	z
	ld	c,a
	ld	a,(mdlg)
	or	a
	jp	z,mclick
	bit	0,c			; dialogs: right = Esc, left = Enter or a list row
	jp	nz,mdl
	ld	a,1Bh
	ret
mdl:	ld	ix,(mlt)
	ld	a,ixh
	or	ixl
	jp	z,mden
	ld	hl,(my)
	ld	e,(ix+0)
	ld	d,(ix+1)
	or	a
	sbc	hl,de
	jp	c,mden
	ld	e,(ix+2)
	ld	d,0
	ld	b,0
mdl1:	or	a
	sbc	hl,de
	jr	c,mdl2
	inc	b
	jr	mdl1
mdl2:	ld	a,b
	cp	(ix+3)
	jp	nc,mden
	ld	(mlrw),a
	ld	l,(ix+6)
	ld	h,(ix+7)
	call	mlrd
	ld	(mltp),hl
	ld	l,(ix+8)
	ld	h,(ix+9)
	ld	a,h
	or	l
	jr	z,mdl5
	call	mlrd
	ex	de,hl
	ld	hl,(mltp)
	ld	a,(mlrw)
	ld	c,a
	ld	b,0
	add	hl,bc
	or	a
	sbc	hl,de
	jp	nc,mden
mdl5:	ld	l,(ix+4)
	ld	h,(ix+5)
	call	mlrd
	ld	de,(mltp)
	or	a
	sbc	hl,de
	ld	a,(mlrw)
	ld	e,a
	ld	d,0
	or	a
	sbc	hl,de
	ld	a,h
	or	l
	jp	z,mden
	bit	7,h
	jr	nz,mdl3
	ld	a,1Eh
	ld	c,l
	jr	mdl4
mdl3:	ld	a,l
	cpl
	inc	a
	ld	c,a
	ld	a,1Fh
mdl4:	ld	(mqk),a
	ld	a,c
	dec	a
	ld	(mqn),a
	ld	a,(mqk)
	ret
mden:	ld	a,0Dh
	ret
; HL = address of a list variable (0 = none -> 0) -> HL = its value (byte, or word when (ix+10) is set)
mlrd:	ld	a,h
	or	l
	ret	z
	ld	e,(hl)
	ld	d,0
	ld	a,(ix+10)
	or	a
	jr	z,mlr1
	inc	hl
	ld	d,(hl)
mlr1:	ex	de,hl
	ret
; C = newly pressed buttons (bit0 left, bit1 right)
mclick:	ld	a,c
	ld	(mbits),a
	ld	hl,(v_ky)
	dec	hl
	ld	de,(my)
	or	a
	sbc	hl,de
	jr	nc,mc_p
	bit	0,c
	jr	z,mc_n
	ld	b,10
	ld	hl,kxt+18
mkb1:	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	dec	hl
	push	hl
	ld	hl,(mx)
	or	a
	sbc	hl,de
	pop	hl
	jr	nc,mkb2
	dec	hl
	dec	hl
	djnz	mkb1
mc_n:	xor	a
	ret
mkb2:	ld	a,b
	add	a,0E0h
	ret
mc_p:	ld	hl,(my)
	ld	de,ROW0
	or	a
	sbc	hl,de
	jr	c,mc_n
	ld	c,0
mr1:	call	pitch
	ld	e,a
	ld	d,0
	or	a
	sbc	hl,de
	jr	c,mr2
	inc	c
	jr	mr1
mr2:	ld	a,(v_nrow)
	cp	c
	jr	c,mc_n
	jr	z,mc_n
	ld	a,c
	ld	(mrow),a
	ld	a,(mx+1)
	and	1
	ld	(mpan),a
	ld	ix,pan0
	or	a
	jr	z,mc_i
	ld	ix,pan1
mc_i:	ld	l,(ix+PS_TOP)
	ld	h,(ix+PS_TOP+1)
	ld	a,(mrow)
	ld	e,a
	ld	d,0
	add	hl,de
	ld	e,(ix+PS_COUNT)
	ld	d,(ix+PS_COUNT+1)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	nc,mc_n
	ld	a,(actp)
	ld	b,a
	ld	a,(mpan)
	cp	b
	jr	z,mc_s
	ld	(actp),a
	ld	(ix+PS_CUR),l
	ld	(ix+PS_CUR+1),h
	ld	ix,pan0
	call	draw_panel
	ld	ix,pan1
	call	draw_panel
	call	draw_info
	jr	mc_z
mc_s:	ld	e,(ix+PS_CUR)
	ld	d,(ix+PS_CUR+1)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	nz,mc_m
	ld	a,(mbits)
	bit	1,a
	jr	nz,mc_r
	ld	a,(mdb)
	or	a
	jr	z,mc_z
	xor	a
	ld	(mdb),a
	ld	a,0Dh
	ret
mc_m:	ld	(ix+PS_CUR),l
	ld	(ix+PS_CUR+1),h
	ld	c,(ix+PS_TOP)
	ld	b,(ix+PS_TOP+1)
	ex	de,hl
	or	a
	sbc	hl,bc
	ld	a,l
	call	draw_row
	ld	a,(mrow)
	call	draw_row
	call	draw_info
mc_z:	ld	a,(mbits)
	bit	1,a
	jr	nz,mc_r
	ld	a,24
	ld	(mdb),a
	xor	a
	ret
mc_r:	ld	a,20h
	ret

; pointer = one sprite-mode-3 sprite (16x16, 4 bpp): pattern F000h (rows 128 B apart), table F800h (SAT), free VRAM below the font area
; mgx = 8 so one pattern pixel = one screen pixel
spr_on:	ld	a,1
	ld	(mshow),a
	di
	ld	de,sprpat
	ld	hl,0F000h
	ld	b,16
so0:	push	bc
	push	hl
	ld	c,0
	call	vwr
	ld	b,8
so1:	ld	a,(de)
	out	(98h),a
	inc	de
	djnz	so1
	pop	hl
	ld	bc,128
	add	hl,bc
	pop	bc
	djnz	so0
	ld	a,0F0h
	ld	c,5
	call	vr
	ld	a,1Eh
	ld	c,6
	call	vr
	ld	a,1
	ld	c,11
	call	vr
	ld	a,08h
	ld	c,8
	call	vr
	ei
	ret

spr_pos:	ld	hl,(mx)
	srl	h
	rr	l
	ld	a,l
	ld	(mxs),a
	ld	hl,(my)
	ld	a,(ilace)
	or	a
	jr	z,spp1
	srl	h
	rr	l
spp1:	dec	hl
	ld	e,l
	ld	a,h
	and	3
	ld	d,a
	di
	ld	c,0
	ld	hl,0F800h
	call	vwr
	ld	a,e
	out	(98h),a
	ld	a,d
	out	(98h),a
	ld	a,16
	out	(98h),a
	xor	a
	out	(98h),a
	ld	a,(mxs)
	out	(98h),a
	xor	a
	out	(98h),a
	ld	a,8
	out	(98h),a
	xor	a
	out	(98h),a
	ld	a,216
	out	(98h),a
	ei
	ret

; CRC update for the archive extractor: HL = data, BC = length, DE = state (4 bytes, 2 for CRC16), A = 2 -> CRC16 (LZH), else CRC32
crcu:	push	ix
	push	de
	pop	ix
	cp	2
	jr	z,cr16
cr32:	ld	a,b
	or	c
	jp	z,crend
	ld	a,(hl)
	inc	hl
	dec	bc
	xor	(ix+0)
	ld	(ix+0),a
	call	c32n
	call	c32n
	jr	cr32
c32n:	push	hl
	ld	a,(ix+0)
	and	15
	add	a,a
	add	a,a
	ld	e,a
	ld	d,0
	ld	hl,t_c32
	add	hl,de
	ld	d,4
c32s:	srl	(ix+3)
	rr	(ix+2)
	rr	(ix+1)
	rr	(ix+0)
	dec	d
	jr	nz,c32s
	ld	a,(hl)
	xor	(ix+0)
	ld	(ix+0),a
	inc	hl
	ld	a,(hl)
	xor	(ix+1)
	ld	(ix+1),a
	inc	hl
	ld	a,(hl)
	xor	(ix+2)
	ld	(ix+2),a
	inc	hl
	ld	a,(hl)
	xor	(ix+3)
	ld	(ix+3),a
	pop	hl
	ret
cr16:	ld	a,b
	or	c
	jp	z,crend
	ld	a,(hl)
	inc	hl
	dec	bc
	xor	(ix+0)
	ld	(ix+0),a
	call	c16n
	call	c16n
	jr	cr16
c16n:	push	hl
	ld	a,(ix+0)
	and	15
	add	a,a
	ld	e,a
	ld	d,0
	ld	hl,t_c16
	add	hl,de
	ld	d,4
c16s:	srl	(ix+1)
	rr	(ix+0)
	dec	d
	jr	nz,c16s
	ld	a,(hl)
	xor	(ix+0)
	ld	(ix+0),a
	inc	hl
	ld	a,(hl)
	xor	(ix+1)
	ld	(ix+1),a
	pop	hl
	ret
crend:	pop	ix
	ret
t_c32:	db	0,0,0,0,100,16,183,29,200,32,110,59,172,48,217,38,144,65,220,118,244,81,107,107,88,97,178,77,60,113,5,80,32,131,184,237,68,147,15,240,232,163,214,214,140,179,97,203,176,194,100,155,212,210,211,134,120,226,10,160,28,242,189,189
t_c16:	db	0,0,1,204,1,216,0,20,1,240,0,60,0,40,1,228,1,160,0,108,0,120,1,180,0,80,1,156,1,136,0,68
; Hangul automaton tables (shared by the editor and the name input)
hk_map:	db	6,91h,14,11,3,5,18,88h,82h,84h,80h,94h,92h
	db	8Dh,81h,85h,7,0,2,9,86h,17,12,16,8Ch,15
hk_mapS:
	db	6,91h,14,11,4,5,18,88h,82h,84h,80h,94h,92h
	db	8Dh,83h,87h,8,1,2,10,86h,17,13,16,8Ch,15
hk_c2j:	db	1,2,4,7,0FFh,8,16,17,0FFh,19,20,21,22,0FFh,23,24,25,26,27
hk_j2c:	db	0FFh,0,1,0FFh,2,0FFh,0FFh,3,5,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,6,7,0FFh,9,10,11,12,14,15,16,17,18
hk_cj:	db	1,9,3, 4,12,5, 4,18,6, 8,0,9, 8,6,10, 8,7,11, 8,9,12, 8,16,13, 8,17,14, 8,18,15, 17,9,18
hk_cv:	db	8,0,9, 8,1,10, 8,20,11, 13,4,14, 13,5,15, 13,20,16, 18,20,19

sprpat:
	db	0DDh,0D0h,000h,000h,000h,000h,000h,000h
	db	0D4h,0DDh,000h,000h,000h,000h,000h,000h
	db	0D4h,04Dh,0D0h,000h,000h,000h,000h,000h
	db	0D4h,044h,0DDh,000h,000h,000h,000h,000h
	db	0D4h,044h,04Dh,0D0h,000h,000h,000h,000h
	db	0D4h,044h,044h,0DDh,000h,000h,000h,000h
	db	0D4h,044h,044h,04Dh,0D0h,000h,000h,000h
	db	0D4h,044h,044h,044h,0DDh,000h,000h,000h
	db	0D4h,044h,044h,044h,04Dh,0D0h,000h,000h
	db	0D4h,044h,044h,044h,044h,0D0h,000h,000h
	db	0D4h,044h,044h,04Dh,0DDh,0D0h,000h,000h
	db	0D4h,044h,0D4h,044h,0D0h,000h,000h,000h
	db	0D4h,04Dh,0D4h,044h,0DDh,000h,000h,000h
	db	0D4h,0DDh,0DDh,044h,04Dh,0D0h,000h,000h
	db	0DDh,0D0h,00Dh,0D4h,044h,0D0h,000h,000h
	db	000h,000h,000h,0D4h,04Dh,0D0h,000h,000h

; ---- Esc.  One Esc = back to the file list, whatever was typed before it.
; C, A = 1Bh : an Esc was waiting in the BIOS key buffer (everything has been thrown away).  BC DE HL kept
escq:	push	hl
	ld	hl,(GETPNT)
eq1:	ld	a,(PUTPNT)
	cp	l
	jr	z,eq9		; the buffer is 40 bytes of one page: the low byte is enough
	ld	a,(hl)
	cp	1Bh
	jr	z,eq2
	inc	hl
	ld	a,l
	cp	0FC18h and 0FFh
	jr	nz,eq1
	ld	hl,0FBF0h
	jr	eq1
eq9:	pop	hl
	or	a
	ret
eq2:	pop	hl
; empty the BIOS and DOS key buffers and the queued mouse moves -> C, A = 1Bh.  BC DE HL kept
esc_fl:	push	bc
	push	de
	push	hl
	call	kilbuf
	ei
	ld	b,40		; DOS may hold one typed-ahead character of its own
ef1:	push	bc
	ld	e,0FFh
	ld	c,F_DIRIO
	call	BDOS
	pop	bc
	or	a
	jr	z,ef2
	djnz	ef1
ef2:	xor	a
	ld	(mqn),a
	pop	hl
	pop	de
	pop	bc
	ld	a,1Bh
	scf
	ret
; an inner screen was left by Esc: the screens above it read Esc too, down to the file list
esc_up:	ld	a,1
	ld	(escup),a
	ret
; NZ, A = 1Bh : that is in progress
esc_flag:
	ld	a,(escup)
	or	a
	ret	z
	ld	a,1Bh
	ret
; editor: Esc acts here; drop what follows it and stop at its own question
esc_new:
	call	esc_fl
	xor	a
	ld	(escup),a
	ret
; after a program: wait (3 s at most) until no key is held, then empty the key buffers
kb_flush:
	ld	b,180
kf1:	push	bc
	ld	d,0		; matrix row
kf2:	push	de
	ld	a,d
	call	snsmat
	pop	de
	ld	e,a
	ld	a,d
	cp	6		; row 6: Shift Ctrl Graph Caps Code do not count
	ld	a,e
	jr	nz,kf3
	or	1Fh
kf3:	inc	a
	jr	nz,kf4		; something is down
	inc	d
	ld	a,d
	cp	9
	jr	c,kf2
	pop	bc
	jr	kf5
kf4:	pop	bc
	ei
	halt
	djnz	kf1
kf5:	ei
	halt
	jp	esc_fl

; BIOS (main ROM) call helpers
snsmat:	ld	iy,(0FCC0h)
	ld	ix,0141h
	jp	001Ch
kilbuf:	ld	iy,(0FCC0h)
	ld	ix,0156h
	jp	001Ch

; Hangul automaton helpers (moved out of slot 5)
ex_fab:	ld	a,(hl)
	cp	b
	jr	nz,ex_fabn
	inc	hl
	ld	a,(hl)
	dec	hl
	cp	c
	ret	z
ex_fabn:
	inc	hl
	inc	hl
	inc	hl
	dec	e
	jr	nz,ex_fab
	or	1
	ret
ex_fr:	inc	hl
	inc	hl
	ld	a,(hl)
	dec	hl
	dec	hl
	cp	b
	ret	z
	inc	hl
	inc	hl
	inc	hl
	dec	e
	jr	nz,ex_fr
	or	1
	ret
; state -> HL = syllable U+AC00 + ((initial * 21 + medial) * 28 + final)
ex_calc:
	ld	a,(x_jung)
	cp	0FFh
	jr	nz,ex_kc1
	ld	a,18
ex_kc1:
	ld	e,a
	ld	d,0
	ld	a,(x_cho)
	ld	c,a
	ld	b,0
	ld	h,b
	ld	l,c
	add	hl,hl
	add	hl,hl
	add	hl,bc
	add	hl,hl
	add	hl,hl
	add	hl,bc
	add	hl,de
	add	hl,hl
	add	hl,hl
	ld	d,h
	ld	e,l
	add	hl,hl
	add	hl,hl
	add	hl,hl
	or	a
	sbc	hl,de
	ld	a,(x_jong)
	ld	e,a
	ld	d,0
	add	hl,de
	ld	de,0AC00h
	add	hl,de
	ret
; HL = code point, DE = dest : 3 byte UTF-8
ex_w3:	ld	a,h
	rrca
	rrca
	rrca
	rrca
	and	0Fh
	or	0E0h
	ld	(de),a
	inc	de
	add	hl,hl
	add	hl,hl
	ld	a,h
	and	3Fh
	or	80h
	ld	(de),a
	inc	de
	ld	a,l
	srl	a
	srl	a
	and	3Fh
	or	80h
	ld	(de),a
	ret

; ---- menu line input Hangul (X86FC2 M35): the same automaton, writing EUC-KR into the line at (x_buf), its length at (x_lenp), max x_max
x_kana	equ	0FCACh
hx_key:	ld	c,a
	and	0DFh
	sub	'A'
	cp	26
	jp	nc,hx_no
	ld	b,a
	ld	a,c
	cp	'a'
	ld	hl,hk_map
	jr	nc,hx_l1
	ld	hl,hk_mapS
hx_l1:	ld	e,b
	ld	d,0
	add	hl,de
	ld	b,(hl)
	ld	a,b
	bit	7,a
	jr	nz,hx_vow
	ld	(x_c),a
	ld	a,(x_st)
	cp	2
	jr	z,hxz_hc2
	cp	3
	jr	nz,hx_new
	ld	a,(x_jong)
	ld	b,a
	ld	a,(x_c)
	ld	c,a
	ld	hl,hk_cj
	ld	e,11
	call	ex_fab
	jr	nz,hx_new
	inc	hl
	inc	hl
	ld	a,(hl)
	ld	(x_jong),a
	jp	hx_put
hxz_hc2:	ld	a,(x_c)
	ld	e,a
	ld	d,0
	ld	hl,hk_c2j
	add	hl,de
	ld	a,(hl)
	cp	0FFh
	jr	z,hx_new
	ld	(x_jong),a
	ld	a,3
	ld	(x_st),a
	jp	hx_put
hx_new:	ld	a,(x_c)
	ld	(x_cho),a
	ld	a,0FFh
	ld	(x_jung),a
	xor	a
	ld	(x_jong),a
	inc	a
	ld	(x_st),a
	jp	hx_app
hx_vow:	and	7Fh
	ld	(x_c),a
	ld	a,(x_st)
	or	a
	jr	z,hxz_hv_ie
	cp	1
	jr	z,hxz_hv1
	cp	2
	jr	z,hxz_hv2
	ld	a,(x_jong)
	ld	b,a
	ld	hl,hk_cj
	ld	e,11
	call	ex_fr
	jr	nz,hxz_hv3s
	ld	a,(hl)
	ld	(x_jong),a
	inc	hl
	ld	c,(hl)
	jr	hxz_hv3g
hxz_hv3s:
	ld	a,(x_jong)
	ld	e,a
	ld	d,0
	ld	hl,hk_j2c
	add	hl,de
	ld	c,(hl)
	xor	a
	ld	(x_jong),a
hxz_hv3g:
	push	bc
	call	hx_put
	pop	bc
	ld	a,c
	ld	(x_cho),a
	jr	hxz_hv_n2
hxz_hv2:	ld	a,(x_jung)
	ld	b,a
	ld	a,(x_c)
	ld	c,a
	ld	hl,hk_cv
	ld	e,7
	call	ex_fab
	jr	nz,hxz_hv_ie
	inc	hl
	inc	hl
	ld	a,(hl)
	ld	(x_jung),a
	jp	hx_put
hxz_hv1:	ld	a,(x_c)
	ld	(x_jung),a
	ld	a,2
	ld	(x_st),a
	jp	hx_put
hxz_hv_ie:
	ld	a,11
	ld	(x_cho),a
hxz_hv_n2:
	ld	a,(x_c)
	ld	(x_jung),a
	xor	a
	ld	(x_jong),a
	ld	a,2
	ld	(x_st),a
	jp	hx_app
hx_no:	xor	a
	ld	(x_st),a
	or	a
	ret
; BS while composing: final -> medial -> initial -> the char
hx_cbs:	ld	a,(x_st)
	cp	3
	jr	z,hxz_hb3
	cp	2
	jr	z,hxz_hb2
	xor	a
	ld	(x_st),a
	ld	hl,(x_lenp)
	ld	a,(hl)
	sub	2
	ld	(hl),a
	ld	e,a
	ld	d,0
	ld	hl,(x_buf)
	add	hl,de
	ld	(hl),0
	scf
	ret
hxz_hb3:	ld	a,(x_jong)
	ld	b,a
	ld	hl,hk_cj
	ld	e,11
	call	ex_fr
	jr	nz,hxz_hb3n
	ld	a,(hl)
	ld	(x_jong),a
	jp	hx_put
hxz_hb3n:
	xor	a
	ld	(x_jong),a
	ld	a,2
	ld	(x_st),a
	jp	hx_put
hxz_hb2:	ld	a,(x_jung)
	ld	b,a
	ld	hl,hk_cv
	ld	e,7
	call	ex_fr
	jr	nz,hxz_hb2n
	ld	a,(hl)
	ld	(x_jung),a
	jp	hx_put
hxz_hb2n:
	ld	a,0FFh
	ld	(x_jung),a
	ld	a,1
	ld	(x_st),a
	jp	hx_put
hx_app:	ld	hl,(x_lenp)
	ld	a,(hl)
	add	a,2
	ld	b,a
	ld	a,(x_max)
	cp	b
	jr	nc,hxa_ok
	xor	a
	ld	(x_st),a
	scf
	ret
hxa_ok:	ld	(hl),b
	ld	e,b
	ld	d,0
	ld	hl,(x_buf)
	add	hl,de
	ld	(hl),0
hx_put:	call	ex_calc
	ex	de,hl
	call	hx_euc
	ld	hl,(x_lenp)
	ld	a,(hl)
	sub	2
	ld	e,a
	ld	d,0
	ld	hl,(x_buf)
	add	hl,de
	ld	(hl),b
	inc	hl
	ld	(hl),c
	scf
	ret
; DE = Hangul syllable -> B, C = its EUC-KR bytes ('?','?' when KS X 1001 has none)
hx_euc:	ld	hl,-0AC00h
	add	hl,de
	ld	(x_tg),hl
	ld	hl,0
	ld	(x_lo),hl
	ld	hl,2349
	ld	(x_hi),hl
hxe1:	ld	hl,(x_hi)
	ld	de,(x_lo)
	or	a
	sbc	hl,de
	jr	c,hxe_q
	ld	hl,(x_lo)
	ld	de,(x_hi)
	add	hl,de
	srl	h
	rr	l
	ld	(x_mid),hl
	add	hl,hl
	ld	de,0A000h
	add	hl,de
	di
	ld	c,2
	call	vrd
	in	a,(98h)
	ld	e,a
	in	a,(98h)
	ld	d,a
	ei
	ld	hl,(x_tg)
	or	a
	sbc	hl,de
	jr	z,hxe9
	jr	c,hxe2
	ld	hl,(x_mid)
	inc	hl
	ld	(x_lo),hl
	jr	hxe1
hxe2:	ld	hl,(x_mid)
	ld	a,h
	or	l
	jr	z,hxe_q
	dec	hl
	ld	(x_hi),hl
	jr	hxe1
hxe_q:	ld	bc,'?'*256+'?'
	ret
hxe9:	ld	hl,(x_mid)
	ld	de,94
	ld	b,0
hxe3:	or	a
	sbc	hl,de
	jr	c,hxe4
	inc	b
	jr	hxe3
hxe4:	add	hl,de
	ld	a,l
	add	a,0A1h
	ld	c,a
	ld	a,b
	add	a,0B0h
	ld	b,a
	ret
hx_bios:	ld	iy,(0FCC0h)
	call	001Ch
	ei
	ret
hx_led:	ld	a,15
	ld	ix,0096h
	call	hx_bios
	and	7Fh
	ld	b,a
	ld	a,(x_xon)
	or	a
	ld	a,b
	jr	nz,hxl_s
	or	80h
hxl_s:	ld	e,a
	ld	a,15
	ld	ix,0093h
	jp	hx_bios
hx_off:	ld	a,(x_kana)
	ld	b,a
	ld	a,(x_xon)
	or	b
	ret	z
	xor	a
	ld	(x_xon),a
	ld	(x_kana),a
	jp	hx_led

; ---- editor (slot 5) : Shift + cursor keys select text.  The editor variables live at VBUF+VBSZ (= ov_edit.inc EV)
ES	equ	VBUF+VBSZ
es_full	equ	ES+20
es_bm	equ	ES+208
es_bf	equ	ES+212
; A = key just read : on a cursor-moving key start the selection (Shift held, mark = cursor, es_bf = 2) or drop a Shift
; selection (no Shift) ; A is kept
e_selk:	push	af
	push	bc
	push	hl
	ld	hl,es_ktab
	ld	bc,8
	cpir
	jr	nz,es_x
	push	ix
	ld	a,6
	call	snsmat
	pop	ix
	and	1			; 0 = Shift is down
	ld	a,(es_bf)
	jr	z,es_s
	cp	2
	jr	nz,es_x
	xor	a
	ld	(es_bf),a
	inc	a
	ld	(es_full),a
	jr	es_x
es_s:	or	a
	jr	nz,es_x
	ld	hl,(ES)
	ld	(es_bm),hl
	ld	a,2
	ld	(es_bf),a
es_x:	pop	hl
	pop	bc
	pop	af
	ret
es_ktab: db	1Ch,1Dh,1Eh,1Fh,0Bh,18h,10h,0Eh
; ---- the viewer and the editor read the keyboard with BDOS, so an F key would type its string into them.
; While they run the ten strings are empty and F3 is the one code 15h (find next).
FNKSTR	equ	0F87Fh
fk_hide:
	ld	hl,FNKSTR
	ld	de,fksv
	ld	bc,160
	ldir
	ld	hl,FNKSTR
	ld	de,FNKSTR+1
	ld	bc,159
	ld	(hl),0
	ldir
	ld	a,15h
	ld	(FNKSTR+32),a
	ret
fk_show:
	ld	hl,fksv
	ld	de,FNKSTR
	ld	bc,160
	ldir
	jp	kilbuf
; highlight range of the marked block of the editor -> e_blo, e_bhi (none: FFFFh)
es_blo	equ	ES+222
es_bhi	equ	ES+125
e_brng:	ld	hl,0FFFFh
	ld	(es_blo),hl
	ld	(es_bhi),hl
	ld	a,(es_bf)
	or	a
	ret	z
	ld	hl,(es_bm)
	ld	de,(ES)
	or	a
	sbc	hl,de
	jr	c,eg1
	ld	(es_blo),de
	ld	hl,(es_bm)
	ld	(es_bhi),hl
	ret
eg1:	ld	hl,(es_bm)
	ld	(es_blo),hl
	ld	(es_bhi),de
	ret
; ---- editor undo / redo.  The log lives in VRAM 38000h..3FFFFh (page 3, offsets 0..7FFFh here), a stack of records
;   L(2) pos(2) rl(2) il(2) R(rl) I(il) L(2)   undo = remove I at pos, put R back ; redo = the other way round
;   ul_top = end of the undo part, ul_end = end of the redo part.  A new change drops the redo part.
es_end	equ	ES+4
es_lim	equ	ES+6
es_kgc	equ	ES+26
es_dirty equ	ES+21
es_msg	equ	ES+36
UB	equ	VBUF			; staging for the text of a record (2 KB, the clipboard follows)
ul_top	equ	ulv
ul_end	equ	ulv+2
ul_hL	equ	ulv+4
ul_hp	equ	ulv+6
ul_hr	equ	ulv+8
ul_hi	equ	ulv+10
ul_p	equ	ulv+12
ul_n	equ	ulv+14
ul_dp	equ	ulv+16
ul_k	equ	ulv+18
ul_s	equ	ulv+20
ul_init:
	ld	hl,0
	ld	(ul_top),hl
	ld	(ul_end),hl
	ret
; log write : HL = log offset, DE = source, BC = count
ul_wr:	ld	a,b
	or	c
	ret	z
	push	bc
	push	de
	set	7,h
	ld	c,3
	di
	call	vwr
	pop	hl
	pop	bc
uw1:	ld	a,(hl)
	out	(98h),a
	inc	hl
	dec	bc
	ld	a,b
	or	c
	jr	nz,uw1
	ei
	ret
; log read : HL = log offset, DE = destination, BC = count
ul_rd:	ld	a,b
	or	c
	ret	z
	push	bc
	push	de
	set	7,h
	ld	c,3
	di
	call	vrd
	pop	de
	pop	bc
ur1:	in	a,(98h)
	ld	(de),a
	inc	de
	dec	bc
	ld	a,b
	or	c
	jr	nz,ur1
	ei
	ret
; header of the record starting at HL -> ul_hL..ul_hi
ul_rh:	ld	de,ul_hL
	ld	bc,8
	jr	ul_rd
; a change is about to be made : insertion of BC bytes at DE (the bytes are at HL) / removal of BC bytes at HL
ul_ins:	push	af
	push	bc
	push	de
	push	hl
	ld	(ul_p),de
	ld	(ul_dp),hl
	ld	(ul_n),bc
	xor	a
	jr	ul_go
ul_del:	push	af
	push	bc
	push	de
	push	hl
	ld	(ul_p),hl
	ld	(ul_dp),hl
	ld	(ul_n),bc
	ld	a,1
ul_go:	ld	(ul_k),a
	call	ul_rec
	pop	hl
	pop	de
	pop	bc
	pop	af
	ret
ul_rec:	ld	hl,(ul_n)
	ld	a,h
	or	l
	ret	z
	ld	de,2041
	or	a
	sbc	hl,de
	jp	nc,ul_init		; too big to keep : forget the history
	ld	hl,(ul_top)
	ld	a,h
	or	l
	jp	z,ur_new
	ld	de,(ul_end)
	or	a
	sbc	hl,de
	jp	nz,ur_new		; a redo part exists : start a new record
	ld	hl,(ul_top)
	dec	hl
	dec	hl
	ld	de,ul_hL
	ld	bc,2
	call	ul_rd
	ld	hl,(ul_top)
	ld	de,(ul_hL)
	or	a
	sbc	hl,de
	ld	(ul_s),hl
	call	ul_rh
	ld	hl,(ul_hL)		; keep a record below 138 bytes
	ld	de,(ul_n)
	add	hl,de
	ld	de,139
	or	a
	sbc	hl,de
	jp	nc,ur_new
	ld	hl,(ul_top)
	ld	de,(ul_n)
	add	hl,de
	jp	c,ur_new
	ld	de,8001h
	or	a
	sbc	hl,de
	jp	nc,ur_new
	ld	a,(ul_k)
	or	a
	jr	nz,ur_dk
	ld	hl,(ul_hr)		; insertion : the last record is an insertion, directly in front of this one
	ld	a,h
	or	l
	jp	nz,ur_new
	ld	hl,(ul_hp)
	ld	de,(ul_hi)
	add	hl,de
	ld	de,(ul_p)
	or	a
	sbc	hl,de
	jp	nz,ur_new
	ld	hl,(ul_hi)
	ld	de,(ul_n)
	add	hl,de
	ld	(ul_hi),hl
	jr	ur_ap
ur_dk:	ld	hl,(ul_hi)		; removal : the last record removed text at the same place
	ld	a,h
	or	l
	jp	nz,ur_new
	ld	hl,(ul_hp)
	ld	de,(ul_p)
	or	a
	sbc	hl,de
	jp	nz,ur_new
	ld	hl,(ul_hr)
	ld	de,(ul_n)
	add	hl,de
	ld	(ul_hr),hl
ur_ap:	ld	hl,(ul_top)		; append the bytes in place of the trailer
	dec	hl
	dec	hl
	ld	de,(ul_dp)
	ld	bc,(ul_n)
	call	ul_wr
	ld	hl,(ul_hL)
	ld	de,(ul_n)
	add	hl,de
	ld	(ul_hL),hl
	ld	hl,(ul_top)
	ld	de,(ul_n)
	add	hl,de
	ld	(ul_top),hl
	ld	(ul_end),hl
	dec	hl
	dec	hl
	ld	de,ul_hL
	ld	bc,2
	call	ul_wr
	ld	hl,(ul_s)
	ld	de,ul_hL
	ld	bc,8
	jp	ul_wr
ur_new:	ld	hl,(ul_n)
	ld	de,10
	add	hl,de
	ld	(ul_hL),hl
	ld	de,(ul_top)
	add	hl,de
	ld	de,8001h
	or	a
	sbc	hl,de
	jr	c,ur_n1
	call	ul_init			; log full : start again
ur_n1:	ld	hl,(ul_p)
	ld	(ul_hp),hl
	ld	hl,0
	ld	(ul_hr),hl
	ld	(ul_hi),hl
	ld	hl,(ul_n)
	ld	a,(ul_k)
	or	a
	jr	z,ur_n2
	ld	(ul_hr),hl
	jr	ur_n3
ur_n2:	ld	(ul_hi),hl
ur_n3:	ld	hl,(ul_top)
	ld	de,ul_hL
	ld	bc,8
	call	ul_wr
	ld	hl,(ul_top)
	ld	de,8
	add	hl,de
	ld	de,(ul_dp)
	ld	bc,(ul_n)
	call	ul_wr
	ld	hl,(ul_top)
	ld	de,(ul_n)
	add	hl,de
	ld	de,8
	add	hl,de
	ld	de,ul_hL
	ld	bc,2
	call	ul_wr
	ld	hl,(ul_top)
	ld	de,(ul_hL)
	add	hl,de
	ld	(ul_top),hl
	ld	(ul_end),hl
	ret
; Ctrl+Z = undo, Shift+Ctrl+Z = redo
ul_key:	push	ix
	ld	a,6
	call	snsmat
	pop	ix
	and	1
	jr	z,ul_redo
ul_undo:
	ld	hl,(ul_top)
	ld	a,h
	or	l
	ld	hl,e_nou
	jp	z,ul_msg
	ld	hl,(ul_top)
	dec	hl
	dec	hl
	ld	de,ul_hL
	ld	bc,2
	call	ul_rd
	ld	hl,(ul_top)
	ld	de,(ul_hL)
	or	a
	sbc	hl,de
	ld	(ul_s),hl
	call	ul_rh
	ld	hl,(ul_hi)		; the text now in place of the insertion goes into the log (a redo needs it)
	ld	a,h
	or	l
	jr	z,uu1
	ld	hl,(ul_s)
	ld	de,8
	add	hl,de
	ld	de,(ul_hr)
	add	hl,de
	ld	de,(ul_hp)
	ld	bc,(ul_hi)
	call	ul_wr
uu1:	ld	hl,(ul_s)
	ld	de,8
	add	hl,de
	ld	(ul_dp),hl		; insert the removed text
	ld	hl,(ul_hi)
	ld	(ul_n),hl		; remove this many
	ld	hl,(ul_hr)
	call	ul_apply
	ret	c
	ld	hl,(ul_s)
	ld	(ul_top),hl
	ret
ul_redo:
	ld	hl,(ul_top)
	ld	de,(ul_end)
	or	a
	sbc	hl,de
	ld	hl,e_nor
	jp	z,ul_msg
	ld	hl,(ul_top)
	call	ul_rh
	ld	hl,(ul_top)
	ld	de,8
	add	hl,de
	ld	de,(ul_hr)
	add	hl,de
	ld	(ul_dp),hl
	ld	hl,(ul_hr)
	ld	(ul_n),hl
	ld	hl,(ul_hi)
	call	ul_apply
	ret	c
	ld	hl,(ul_top)
	ld	de,(ul_hL)
	add	hl,de
	ld	(ul_top),hl
	ret
ul_msg:	ld	(es_msg),hl
	ret
; HL = bytes to insert (log text at ul_dp), ul_n = bytes to remove at ul_hp : C = no room
ul_apply:
	ld	(ul_k),hl
	ld	hl,(es_end)
	ld	de,(ul_n)
	or	a
	sbc	hl,de
	ld	de,(ul_k)
	add	hl,de
	ld	de,(es_lim)
	or	a
	sbc	hl,de
	jr	c,ua_ok
	ld	hl,e_ulf
	call	ul_msg
	scf
	ret
ua_ok:	ld	hl,(ul_dp)
	ld	de,UB
	ld	bc,(ul_k)
	call	ul_rd
	ld	hl,(ul_hp)
	ld	de,(ul_n)
	add	hl,de			; HL = text after the removed part
	push	hl
	ld	de,(es_end)
	ex	de,hl
	or	a
	sbc	hl,de			; HL = bytes of the tail
	ld	b,h
	ld	c,l
	ld	hl,(ul_hp)
	ld	de,(ul_k)
	add	hl,de
	ex	de,hl			; DE = where the tail goes
	pop	hl			; HL = where it is now
	ld	a,b
	or	c
	jr	z,ua_t
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	z,ua_t
	jr	c,ua_up
	ldir
	jr	ua_t
ua_up:	add	hl,bc			; moving up : copy from the back
	dec	hl
	ex	de,hl
	add	hl,bc
	dec	hl
	ex	de,hl
	lddr
ua_t:	ld	hl,UB
	ld	de,(ul_hp)
	ld	bc,(ul_k)
	ld	a,b
	or	c
	jr	z,ua_e
	ldir
ua_e:	ld	hl,(es_end)
	ld	de,(ul_n)
	or	a
	sbc	hl,de
	ld	de,(ul_k)
	add	hl,de
	ld	(es_end),hl
	ld	hl,(ul_hp)
	ld	de,(ul_k)
	add	hl,de
	ld	(ES),hl
	xor	a
	ld	(es_bf),a
	ld	(es_kgc),a
	inc	a
	ld	(es_full),a
	ld	(es_dirty),a
	or	a
	ret
; line number (1 based) of the cursor -> HL  (EB = ES+230 = start of the text)
e_lnum:	ld	hl,ES+230
	ld	de,(ES)
	ld	bc,1
eln1:	or	a
	push	hl
	sbc	hl,de
	pop	hl
	jr	nc,eln2
	ld	a,(hl)
	inc	hl
	cp	0Ah
	jr	nz,eln1
	inc	bc
	jr	eln1
eln2:	ld	h,b
	ld	l,c
	ret

; function keys via keyboard matrix (BDOS cannot see F1-F10). Shift+F1..F5 = F6..F10.
; returns A = F number held (0 = none); on change redraws the key bar and flushes the key buffer
fk_scan:
	ld	a,6
	call	snsmat
	ld	b,a
	push	bc
	ld	a,7
	call	snsmat
	pop	bc
	ld	c,a
	ld	d,0
	bit	5,b
	jr	nz,f1
	ld	d,1
f1:	bit	6,b
	jr	nz,f2
	ld	d,2
f2:	bit	7,b
	jr	nz,f3
	ld	d,3
f3:	bit	0,c
	jr	nz,f4
	ld	d,4
f4:	bit	1,c
	jr	nz,f5
	ld	d,5
f5:	ld	a,d
	or	a
	jr	z,f6
	bit	0,b
	jr	nz,f5c
	add	a,5
	jr	f6
f5c:	cp	3
	jr	nz,f6
	bit	1,b
	jr	nz,f6
	ld	a,11
f6:	ld	hl,kinv
	cp	(hl)
	jr	nz,f7
	xor	a
	ret
f7:	ld	(hl),a
	push	af
	call	draw_keys
	call	kilbuf
	ei
	halt
	call	kilbuf
	pop	af
	ret

cur_panel:
	ld	ix,pan0
	ld	a,(actp)
	or	a
	ret	z
	ld	ix,pan1
	ret

k_tab:	ld	a,(actp)
	xor	1
	ld	(actp),a
	ld	ix,pan0
	call	draw_panel
	ld	ix,pan1
	call	draw_panel
	call	draw_info
	jp	kl0

; Z = Ctrl is held (keyboard row 6, bit 1)
ctl_dn:	ld	a,6
	call	snsmat
	and	2
	ret
; Ctrl+Up / Ctrl+Down = one page (slot 4 nav, codes F1h / F2h)
k_pgu:	ld	a,0F1h
	jr	k_pgs
k_pgd:	ld	a,0F2h
k_pgs:	ld	(navk),a
	jp	k_nav
k_up:	call	ctl_dn
	jr	z,k_pgu
	call	cur_panel
	call	ixl_cur
	ld	a,h
	or	l
	jp	z,kl0
	ld	(oldcur),hl
	dec	hl
	jr	mv_set

k_down:	call	ctl_dn
	jr	z,k_pgd
	call	cur_panel
	call	ixl_cur
	ld	(oldcur),hl
	inc	hl
	ld	e,(ix+PS_COUNT)
	ld	d,(ix+PS_COUNT+1)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jp	nc,kl0
mv_set:	ld	(ix+PS_CUR),l
	ld	(ix+PS_CUR+1),h
	call	ixe_top
	push	hl
	or	a
	sbc	hl,de
	jr	c,mv_sc1
	ld	a,(v_nrow)
	ld	c,a
	ld	b,0
	or	a
	sbc	hl,bc
	jr	nc,mv_sc2
	pop	hl
	; no scroll: redraw two rows
	ld	hl,(oldcur)
	call	ixe_top
	or	a
	sbc	hl,de
	ld	a,l
	call	draw_row
	call	ixl_cur
	call	ixe_top
	or	a
	sbc	hl,de
	ld	a,l
	call	draw_row
	call	draw_info
	jp	kl0
mv_sc1:	pop	hl
	ld	(ix+PS_TOP),l
	ld	(ix+PS_TOP+1),h
	jr	mv_all
mv_sc2:	pop	hl
	ld	a,(v_nrow)
	dec	a
	ld	c,a
	ld	b,0
	or	a
	sbc	hl,bc
	ld	(ix+PS_TOP),l
	ld	(ix+PS_TOP+1),h
mv_all:	xor	a
mva1:	push	af
	call	draw_row
	pop	af
	inc	a
	ld	hl,v_nrow
	cp	(hl)
	jr	nz,mva1
	call	draw_info
	jp	kl0

k_enter:
	call	ctl_dn
	jp	z,k_cmdi
	call	cur_entry
	jp	c,kl0
	ld	hl,(rent)
	ld	de,13
	add	hl,de
	ld	a,(hl)
	and	10h
	jp	z,ke_file
	ld	hl,(rent)
	ld	a,(hl)
	cp	'.'
	jr	nz,ke_in
	inc	hl
	ld	a,(hl)
	cp	'.'
	jr	nz,ke_in
	; strip last component
ke_up:	call	ixl_path
	ld	d,h
	ld	e,l
	ld	bc,0
ks1:	ld	a,(hl)
	or	a
	jr	z,ks3
	cp	'\'
	jr	nz,ks2
	ld	d,h
	ld	e,l
ks2:	inc	hl
	jr	ks1
ks3:	push	de			; remember the folder we are leaving: the cursor goes on it
	ld	h,d
	ld	l,e
	inc	hl
	ld	de,inb
	ld	bc,13
	ldir
	pop	de
	call	ixl_path
	inc	hl
	inc	hl
	or	a
	sbc	hl,de
	jr	nz,ks4
	inc	de
ks4:	xor	a
	ld	(de),a
	call	readdir			; up: cursor on the folder we came from
	call	find_cur
	jr	ke_dr
ke_in:	call	ixl_path
ki1:	ld	a,(hl)
	or	a
	jr	z,ki2
	inc	hl
	jr	ki1
ki2:	dec	hl
	ld	a,(hl)
	inc	hl
	cp	'\'
	jr	z,ki3
	ld	(hl),'\'
	inc	hl
ki3:	ex	de,hl
	ld	hl,(rent)
ki4:	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	or	a
	jr	nz,ki4
ke_rd:	call	readdir
	xor	a
	ld	(ix+PS_CUR),a
	ld	(ix+PS_CUR+1),a
	ld	(ix+PS_TOP),a
	ld	(ix+PS_TOP+1),a
ke_dr:	call	draw_panel
	call	draw_info
	jp	kl0

; BS: parent folder (nothing at the root)
k_bs:	call	cur_panel
	call	ixl_path
	inc	hl
	inc	hl
	inc	hl
	ld	a,(hl)
	or	a
	jp	z,kl0
	jp	ke_up

; ---------------------------------------------------------------- long names (VFAT)
; long names live in VRAM 30000h (64 bytes per entry, UCS-2, max 31 chars); entry attr bit7 = has long name
F_SETDTA	equ	1Ah
F_RDABS	equ	2Fh
F_RDDRV	equ	73h
LFNSZ	equ	78

; DE = entry index, IX = panel -> C=3, HL = VRAM addr
lf_vaddr:
	ld	a,(ix+PS_ID)
	or	a
	ld	hl,0
	jr	z,lv1
	ld	hl,MAXE
lv1:	add	hl,de
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	c,3
	ret

; HL = entry : draw its name (long name if present). index in (ridx), IX = panel
put_name:
	ld	de,13
	push	hl
	add	hl,de
	bit	7,(hl)
	pop	hl
	jp	z,puts
	ld	de,(ridx)
	call	lf_vaddr
	di
	call	vrd
	ld	hl,ubuf
	ld	b,64
pn1:	in	a,(98h)
	ld	(hl),a
	inc	hl
	djnz	pn1
	ei
	ld	hl,ubuf
; HL = UCS-2 string
putu:	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,d
	or	e
	ret	z
	push	hl
	ld	hl,(tx)
	ld	bc,(clipx)
	or	a
	sbc	hl,bc
	pop	hl
	ret	nc
	push	hl
	ld	a,d
	or	a
	jr	nz,pu_big
	ld	a,e
	sub	20h
	jr	c,pu_q
	cp	95
	jr	c,pu_l
pu_q:	ld	a,'?'-20h
pu_l:	call	put_lat
	pop	hl
	jr	putu
pu_big:	ld	hl,-0AC00h
	add	hl,de
	jr	nc,pu_q
	push	hl
	ld	de,11172
	or	a
	sbc	hl,de
	pop	de
	jr	nc,pu_q
	call	put_han
	pop	hl
	jr	putu

; IX = panel : read long names of the folder and attach to entries (keeps IX)
lfn_scan:
	ld	a,(ix+PS_COUNT)
	or	(ix+PS_COUNT+1)
	ret	z
	push	ix
	call	lfn_scan2
	pop	ix
	ret

lfn_scan2:
	ld	(lf_panel),ix
	ld	hl,lf_proc
	ld	(lf_hook),hl
	xor	a
	ld	(lf_done),a
	ld	(lf_valid),a
	ld	hl,0
	ld	(lf_dseen),hl
	call	ixl_path
; HL = folder path : call (lf_hook) for every directory sector read into SECBUF (the hook sets lf_done to stop)
lf_walk:
	ld	(lf_pathp),hl
	ld	a,(hl)
	sub	'A'
	ld	(lf_drv),a
	call	lf_geom
	ret	nz
	ld	hl,(lf_pathp)
	push	hl
	inc	hl
	inc	hl
	inc	hl
	ld	a,(hl)
	pop	hl
	or	a
	jp	z,lw_root
	ld	de,specbuf
lw_cp:	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	or	a
	jr	nz,lw_cp
	ld	de,specbuf
	ld	b,SRCH
	ld	c,F_FFIRST
	call	bdos_fib
	ret	nz
	ld	hl,(FIB+19)
	ld	(lf_cl),hl
lw_cl:	ld	a,(lf_fat16)
	or	a
	ld	de,0FF0h
	jr	z,lw_lm
	ld	de,0FFF0h
lw_lm:	ld	hl,(lf_cl)
	or	a
	sbc	hl,de
	ret	nc
	ld	hl,(lf_cl)
	ld	de,2
	or	a
	sbc	hl,de
	ret	c
	ld	de,0
	ld	a,(lf_shift)
	or	a
	jr	z,lw_ns
lw_sl:	add	hl,hl
	rl	e
	rl	d
	dec	a
	jr	nz,lw_sl
lw_ns:	push	de
	ld	de,(lf_data)
	add	hl,de
	pop	de
	jr	nc,lw_nc
	inc	de
lw_nc:	ld	(lf_s),hl
	ld	(lf_sh),de
	ld	a,(lf_spc)
	ld	(lf_n8),a
lw_sc:	ld	a,(lf_n8)
	call	lw_nb
	ld	hl,(lf_s)
	call	rd_secn
	ret	nz
	call	lf_cb
	ld	a,(lf_done)
	or	a
	ret	nz
	ld	a,(lf_nsec)
	ld	e,a
	ld	d,0
	ld	hl,(lf_s)
	add	hl,de
	ld	(lf_s),hl
	jr	nc,lw_ni
	ld	hl,(lf_sh)
	inc	hl
	ld	(lf_sh),hl
lw_ni:	ld	a,(lf_n8)
	ld	hl,lf_nsec
	sub	(hl)
	ld	(lf_n8),a
	jr	nz,lw_sc
	ld	hl,(lf_cl)
	call	fat_next
	ret	c
	ld	(lf_cl),hl
	jp	lw_cl
lw_root:
	ld	hl,0
	ld	(lf_sh),hl
	ld	hl,(lf_root)
	ld	(lf_s),hl
	ld	hl,(lf_rsecs)
	ld	(lf_n),hl
lw_rl:	ld	hl,(lf_n)
	ld	a,h
	or	l
	ret	z
	ld	a,h
	or	a
	ld	a,l
	jr	z,lw_r1
	ld	a,255
lw_r1:	call	lw_nb
	ld	hl,(lf_s)
	call	rd_secn
	ret	nz
	call	lf_cb
	ld	a,(lf_done)
	or	a
	ret	nz
	ld	a,(lf_nsec)
	ld	e,a
	ld	d,0
	ld	hl,(lf_s)
	add	hl,de
	ld	(lf_s),hl
	ld	hl,(lf_n)
	or	a
	sbc	hl,de
	ld	(lf_n),hl
	jr	lw_rl

; A = sectors left -> B = sectors to read now (2 for the long-name scan hook, else 1), saved in lf_nsec
lw_nb:	ld	b,1
	ld	hl,(lf_hook)
	ld	de,lf_proc
	or	a
	sbc	hl,de
	jr	nz,lw_nb1
	cp	2
	jr	c,lw_nb1
	inc	b
lw_nb1:	ld	a,b
	ld	(lf_nsec),a
	ret

; read B sectors from HL (hi word in lf_sh) into SECBUF
rd_sec:	ld	b,1
rd_secn:
	ld	(ra_s),hl
	ld	a,b
	ld	(ra_n),a
	push	ix
	ld	de,SECBUF
	ld	c,F_SETDTA
	call	BDOS
	ld	a,(lf_nx)
	or	a
	jr	z,ra_old
	ld	hl,(lf_sh)
	ld	de,(ra_s)
	ld	a,(ra_n)
	ld	b,a
	ld	a,(lf_drv)
	ld	c,F_RDDRV
	call	BDOS
	pop	ix
	or	a
	ret
ra_old:	ld	de,(ra_s)
	ld	a,(ra_n)
	ld	h,a
	ld	a,(lf_drv)
	ld	l,a
	ld	c,F_RDABS
	call	BDOS
	pop	ix
	or	a
	ret

; boot sector -> geometry. Z = ok
lf_geom:
	ld	a,1
	ld	(lf_nx),a
	ld	hl,0
	ld	(lf_sh),hl
	call	rd_sec
	jr	z,lg_nm
	xor	a
	ld	(lf_nx),a
	ld	hl,0
	call	rd_sec
	ret	nz
lg_nm:	ld	a,(SECBUF+0Bh)
	or	a
	ret	nz
	ld	a,(SECBUF+0Ch)
	cp	2
	ret	nz
	ld	a,(SECBUF+0Dh)
	or	a
	jp	z,lg_f
	ld	(lf_spc),a
	ld	b,0
lgs:	srl	a
	jr	z,lgs2
	inc	b
	jr	lgs
lgs2:	ld	a,b
	ld	(lf_shift),a
	ld	hl,(SECBUF+0Eh)
	ld	(lf_fat),hl
	ld	de,(SECBUF+16h)
	ld	a,d
	or	e
	jp	z,lg_f
	ld	a,(SECBUF+10h)
	or	a
	jp	z,lg_f
	ld	b,a
lgf:	add	hl,de
	djnz	lgf
	ld	(lf_root),hl
	ld	hl,(SECBUF+11h)
	srl	h
	rr	l
	srl	h
	rr	l
	srl	h
	rr	l
	srl	h
	rr	l
	ld	(lf_rsecs),hl
	ld	de,(lf_root)
	add	hl,de
	ld	(lf_data),hl
	ld	hl,(SECBUF+13h)
	ld	de,0
	ld	a,h
	or	l
	jr	nz,lg_t
	ld	hl,(SECBUF+20h)
	ld	de,(SECBUF+22h)
lg_t:	ld	bc,(lf_data)
	or	a
	sbc	hl,bc
	jr	nc,lg_t2
	dec	de
lg_t2:	ld	a,(lf_shift)
	or	a
	jr	z,lg_t4
lg_t3:	srl	d
	rr	e
	rr	h
	rr	l
	dec	a
	jr	nz,lg_t3
lg_t4:	ld	a,d
	or	e
	jr	z,lg_t5
	ld	hl,0FFF0h
lg_t5:	ld	de,4085
	or	a
	sbc	hl,de
	ld	a,0
	jr	c,lg_t6
	inc	a
lg_t6:	ld	(lf_fat16),a
	xor	a
	ret
lg_f:	or	1
	ret

; HL = cluster -> HL = next cluster (carry = read error)
fat_next:
	ld	(fn_cl),hl
	ld	a,(lf_fat16)
	or	a
	jr	nz,fn_16
	ld	d,h
	ld	e,l
	srl	d
	rr	e
	add	hl,de
	ld	a,h
	srl	a
	ld	e,a
	ld	d,0
	jr	fn_s
fn_16:	ld	e,h
	ld	d,0
	ld	h,0
	add	hl,hl
fn_s:	ld	(fn_off),hl
	ld	hl,(lf_fat)
	add	hl,de
	ld	de,0
	ld	(lf_sh),de
	ld	b,2
	call	rd_secn
	scf
	ret	nz
	ld	hl,(fn_off)
	ld	a,h
	and	1
	ld	h,a
	ld	de,SECBUF
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ld	a,(lf_fat16)
	or	a
	jr	nz,fn_x
	ld	a,(fn_cl)
	and	1
	jr	z,fn_ev
	srl	d
	rr	e
	srl	d
	rr	e
	srl	d
	rr	e
	srl	d
	rr	e
	jr	fn_x
fn_ev:	ld	a,d
	and	0Fh
	ld	d,a
fn_x:	ex	de,hl
	or	a
	ret

lf_cb:	ld	hl,(lf_hook)
	jp	(hl)

; 16 directory entries in SECBUF
lf_proc:
	ld	hl,SECBUF
	ld	a,(lf_nsec)
	add	a,a
	add	a,a
	add	a,a
	add	a,a
	ld	b,a
lp1:	push	bc
	push	hl
	call	lf_entry
	pop	hl
	pop	bc
	ld	a,(lf_done)
	or	a
	ret	nz
	ld	de,32
	add	hl,de
	djnz	lp1
	ret

; HL = 32-byte entry
lf_entry:
	ld	a,(hl)
	or	a
	jr	nz,le1
	ld	a,1
	ld	(lf_done),a
	ret
le1:	cp	0E5h
	jr	z,le_inv
	push	hl
	ld	de,11
	add	hl,de
	ld	a,(hl)
	pop	hl
	cp	0Fh
	jr	z,lf_piece
	and	08h
	jr	nz,le_inv
	push	hl			; count the folders passed (for the early stop in lf_attach)
	ld	de,11
	add	hl,de
	bit	4,(hl)
	pop	hl
	jr	z,le_nd
	inc	hl
	ld	a,(hl)
	dec	hl
	cp	' '
	jr	nz,le_cd
	ld	a,(hl)
	cp	'.'
	jr	z,le_nd			; "." is not listed
le_cd:	push	hl
	ld	hl,(lf_dseen)
	inc	hl
	ld	(lf_dseen),hl
	pop	hl
le_nd:	ld	a,(lf_valid)
	or	a
	ret	z
	ld	a,(lf_exp)
	cp	1
	jr	nz,le_inv
	push	hl
	ld	b,11
	xor	a
ls1:	rrca
	add	a,(hl)
	inc	hl
	djnz	ls1
	pop	hl
	ld	b,a
	ld	a,(lf_chk)
	cp	b
	jr	nz,le_inv
	call	lf_attach
le_inv:	xor	a
	ld	(lf_valid),a
	ret

; HL = long-name piece entry
lf_piece:
	ld	a,(hl)
	ld	c,a
	and	3Fh
	jr	z,le_inv
	cp	21
	jr	nc,le_inv
	ld	(lf_seq),a
	bit	6,c
	jr	z,lpm
	ld	(lf_exp),a
	push	hl
	ld	de,13
	add	hl,de
	ld	a,(hl)
	ld	(lf_chk),a
	ld	hl,lfnbuf
	ld	de,lfnbuf+1
	ld	bc,LFNSZ+1
	ld	(hl),0
	ldir
	pop	hl
	ld	a,1
	ld	(lf_valid),a
	jr	lp_st
lpm:	ld	a,(lf_valid)
	or	a
	ret	z
	ld	a,(lf_exp)
	dec	a
	ld	b,a
	ld	a,(lf_seq)
	cp	b
	jr	nz,le_inv
	push	hl
	ld	de,13
	add	hl,de
	ld	a,(lf_chk)
	cp	(hl)
	pop	hl
	jr	nz,le_inv
lp_st:	ld	a,(lf_seq)
	ld	(lf_exp),a
	cp	4
	ret	nc
	push	hl
	pop	ix
	dec	a
	ld	hl,lfnbuf
	ld	de,26
	or	a
	jr	z,lp_d0
lp_da:	add	hl,de
	dec	a
	jr	nz,lp_da
lp_d0:	ex	de,hl
	ld	hl,lfn_off
	ld	a,13
	ld	(lf_cnt),a
lp_l:	ld	c,(hl)
	inc	hl
	push	hl
	push	ix
	pop	hl
	ld	b,0
	add	hl,bc
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	ld	a,b
	and	c
	inc	a
	jr	nz,lp_s
	ld	b,a
	ld	c,a
lp_s:	ld	a,c
	ld	(de),a
	inc	de
	ld	a,b
	ld	(de),a
	inc	de
	pop	hl
	ld	a,(lf_cnt)
	dec	a
	ld	(lf_cnt),a
	jr	nz,lp_l
	ret

lfn_off:	db	1,3,5,7,9,14,16,18,20,22,24,28,30

; HL = raw 8.3 entry : find the panel entry of that name, attach lfnbuf
lf_attach:
	ld	de,sbuf
	ld	b,8
la1:	ld	a,(hl)
	cp	' '
	jr	z,la2
	ld	(de),a
	inc	de
	inc	hl
	djnz	la1
la2:	ld	c,b
	ld	b,0
	add	hl,bc
	ld	a,(hl)
	cp	' '
	jr	z,la5
	ld	a,'.'
	ld	(de),a
	inc	de
	ld	b,3
la4:	ld	a,(hl)
	cp	' '
	jr	z,la5
	ld	(de),a
	inc	de
	inc	hl
	djnz	la4
la5:	xor	a
	ld	(de),a
	ld	ix,(lf_panel)
	ld	l,(ix+PS_ENT)
	ld	h,(ix+PS_ENT+1)
	call	ixc_cnt
	ld	de,0
	ld	(lf_idx),de
la_l:	ld	a,b
	or	c
	jp	z,la_none
	push	bc
	push	hl
	ld	de,sbuf
	ld	b,13
la_c:	ld	a,(de)
	cp	(hl)
	jr	nz,la_n
	or	a
	jr	z,la_m
	inc	de
	inc	hl
	djnz	la_c
la_m:	pop	hl
	pop	bc
	ld	de,13
	add	hl,de
	set	7,(hl)
	ld	de,(lf_idx)
	call	lf_vaddr
	di
	call	vwr
	ld	hl,lfnbuf
	ld	b,62
la_w:	ld	a,(hl)
	out	(98h),a
	inc	hl
	djnz	la_w
	xor	a
	out	(98h),a
	out	(98h),a
	ei
	ret
la_n:	pop	hl
	ld	de,ESZ
	add	hl,de
	ld	de,(lf_idx)
	inc	de
	ld	(lf_idx),de
	pop	bc
	dec	bc
	jr	la_l
; not in the list: if the list is full and every listed folder is behind us, nothing further is listed
la_none:
	ld	a,(sbuf)		; 05h stands for E5h: the compare can miss it, so never stop on it
	cp	05h
	ret	z
	ld	l,(ix+PS_COUNT)
	ld	h,(ix+PS_COUNT+1)
	ld	de,MAXE
	or	a
	sbc	hl,de
	ret	nz
	ld	hl,(lf_dseen)
	ld	de,(dn)
	or	a
	sbc	hl,de
	ret	c
	ld	a,1
	ld	(lf_done),a
	ret

; ---------------------------------------------------------------- sort / drive
disk_err:
	ld	(kd_er),a
	ld	a,(kd_pr)		; probing a drive (F9) or reading a folder: "abort" so that kd_ab / rd_ab can recover; else "fail"
	or	a
	ld	a,3
	ret	z
	ld	a,1
	ret

; F8: cycle sort mode (name, ext, size, date) and re-read both panels
k_sort:	ld	a,(smode)
	inc	a
	and	3
	ld	(smode),a
	call	read_both
	xor	a
	ld	hl,pan0+PS_CUR
	ld	b,4
ks_z:	ld	(hl),a
	inc	hl
	djnz	ks_z
	ld	hl,pan1+PS_CUR
	ld	b,4
ks_z2:	ld	(hl),a
	inc	hl
	djnz	ks_z2
	call	draw_all
	call	ini_save
	jp	kl0

; F9 / Ctrl+D: drive pull-down (slot 1, entry 4)
k_drv:	ld	b,4
	ld	a,1
	jp	ov_go
kd_end:	xor	a
	ld	(kd_pr),a
	ld	de,0
	ld	c,F_DEFAB
	jp	BDOS

; F7: make folder (8.3 names, typed in a small dialog)
; IX = panel : put the cursor on entry named (inb); 0 if absent
find_cur:
	ld	l,(ix+PS_ENT)
	ld	h,(ix+PS_ENT+1)
	call	ixc_cnt
	ld	de,0
ml1:	ld	a,b
	or	c
	jr	z,ml_end
	push	bc
	push	de
	push	hl
	ld	de,inb
ml2:	ld	a,(de)
	cp	(hl)
	jr	nz,ml_n
	or	a
	jr	z,ml_f
	inc	hl
	inc	de
	jr	ml2
ml_n:	pop	hl
	ld	de,ESZ
	add	hl,de
	pop	de
	inc	de
	pop	bc
	dec	bc
	jr	ml1
ml_f:	pop	hl
	pop	de
	pop	bc
	jr	ml_set
ml_end:	ld	de,0
ml_set:	ld	(ix+PS_CUR),e
	ld	(ix+PS_CUR+1),d
	ld	h,d
	ld	l,e
	ld	bc,6
	or	a
	sbc	hl,bc
	jr	nc,ml_t
	ld	hl,0
ml_t:	ld	(ix+PS_TOP),l
	ld	(ix+PS_TOP+1),h
	ret

; Entries are sorted by the name on screen: the long name (UCS-2, so Hangul is in ga-na-da order) when there is one,
; else the 8.3 name (EUC-KR Hangul is turned into the same code); ASCII case is ignored.  A list of entry numbers is
; sorted (binary insertion, stable), then entries and long names are moved once.  SECBUF is free here (lfn_scan done).
SORD	equ	SECBUF		; 188 bytes: entry numbers in sorted order
SAI	equ	SECBUF+188	; 2: entry number being compared (high byte 0)
SKEY	equ	SECBUF+192	; 64: upper-case name of the entry being inserted
SNAM	equ	SECBUF+256	; 64: long names on the move
SNAM2	equ	SECBUF+320
s_x	equ	s_n+1
s_mid	equ	s_i+1
sort_all:
	ld	a,(dcnt)
	or	a
	ret	z
	ld	b,a
	ld	hl,SORD
	xor	a
sa_i:	ld	(hl),a
	inc	hl
	inc	a
	djnz	sa_i
	ld	a,(dn)
	or	a
	jr	z,sa_f
	ld	c,a			; B = first folder, C = count (".." stays on top)
	ld	b,0
	ld	hl,(dbase)
	ld	a,(hl)
	cp	'.'
	jr	nz,sa_d
	inc	b
	dec	c
sa_d:	ld	a,(smode)
	cp	3
	jr	z,sa_d2
	xor	a
sa_d2:	ld	(s_mode),a
	call	sort_rng
sa_f:	ld	a,(smode)
	ld	(s_mode),a
	ld	a,(dn)
	ld	b,a
	ld	a,(dcnt)
	sub	b
	ld	c,a
	call	sort_rng
	jp	sort_mv

; sort SORD[B .. B+C-1]
sort_rng:
	ld	a,c
	cp	2
	ret	c
	ld	(s_n),a
	ld	e,b
	ld	d,0
	ld	hl,SORD
	add	hl,de
	ld	(s_base),hl
	ld	a,1
	ld	(s_i),a
sr_i:	ld	a,(s_i)
	ld	hl,s_n
	cp	(hl)
	ret	nc
	call	sr_ptr
	ld	a,(hl)
	ld	(s_x),a
	call	mk_key
	xor	a
	ld	(s_j),a			; lo
	ld	a,(s_i)
	ld	(s_pj),a		; hi
sr_b:	ld	a,(s_pj)
	ld	hl,s_j
	sub	(hl)
	jr	z,sr_ins
	srl	a
	add	a,(hl)
	ld	(s_mid),a
	call	sr_ptr
	ld	a,(hl)
	call	s_gt
	ld	a,(s_mid)
	jr	nc,sr_lo
	ld	(s_pj),a
	jr	sr_b
sr_lo:	inc	a
	ld	(s_j),a
	jr	sr_b
sr_ins:	ld	a,(s_i)
	ld	hl,s_j
	sub	(hl)
	jr	z,sr_put
	ld	c,a
	ld	b,0
	ld	a,(s_i)
	call	sr_ptr
	ld	d,h
	ld	e,l
	dec	hl
	lddr
sr_put:	ld	a,(s_j)
	call	sr_ptr
	ld	a,(s_x)
	ld	(hl),a
	ld	hl,s_i
	inc	(hl)
	jr	sr_i
sr_ptr:	ld	e,a			; A = position -> HL = s_base + A
	ld	d,0
	ld	hl,(s_base)
	add	hl,de
	ret

; A = entry number -> stmp = copy of the entry, SKEY = its name
mk_key:	ld	l,a
	ld	h,0
	push	hl
	call	dr_ptr
	ld	de,stmp
	ld	bc,ESZ
	ldir
	pop	de
	ld	a,(stmp+13)
	rla
	jr	nc,mk_s
	call	lf_vaddr
	di
	call	vrd
	ld	hl,SKEY
	ld	b,31
mk_l:	in	a,(98h)
	ld	e,a
	in	a,(98h)
	ld	d,a
	call	up16
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	djnz	mk_l
	ld	(hl),b
	inc	hl
	ld	(hl),b
	ei
	ret
mk_s:	ld	hl,stmp
	ld	bc,SKEY
mk_s1:	call	s_char
	ld	a,e
	ld	(bc),a
	inc	bc
	ld	a,d
	ld	(bc),a
	inc	bc
	or	e
	jr	nz,mk_s1
	ret

up16:	ld	a,d			; DE = UCS-2 char -> upper case
	or	a
	ret	nz
	ld	a,e
	call	up_a
	ld	e,a
	ret

; HL = 8.3 name -> DE = next char as upper-case UCS-2 (0 = end), HL advanced
s_char:	push	bc
	ld	de,0
	call	getch
	or	a
	jr	z,sc_r
	cp	2
	jr	z,sc_h
	ld	a,b
	add	a,20h
	call	up_a
	ld	e,a
	ld	d,0
	jr	sc_r
sc_h:	ld	a,d
	add	a,0ACh
	ld	d,a
sc_r:	pop	bc
	ret

; DE = char of the listed name, HL -> key char : Z = same, go on ; NZ = decided (carry = key comes first)
cmpc:	inc	hl
	ld	a,(hl)
	cp	d
	ret	nz
	dec	hl
	ld	a,(hl)
	cp	e
	ret	nz
	inc	hl
	inc	hl
	ld	a,d
	or	e
	jr	z,cm_e
	xor	a
	ret
cm_e:	or	1
	ret

; move entries and long names into the order of SORD (one cycle of the permutation at a time)
sort_mv:
	xor	a
sm_l:	ld	(s_i),a
	ld	hl,dcnt
	cp	(hl)
	ret	nc
	ld	e,a
	ld	d,0
	ld	hl,SORD
	add	hl,de
	cp	(hl)
	jr	z,sm_nx
	ld	(s_j),a
	call	en_ptr
	ld	de,stmp
	ld	bc,ESZ
	ldir
	ld	a,(s_i)
	ld	de,SNAM
	call	nm_rd
sm_c:	ld	a,(s_j)
	ld	e,a
	ld	d,0
	ld	hl,SORD
	add	hl,de
	ld	b,(hl)			; k = where entry j comes from
	ld	(hl),a
	ld	a,(s_i)
	cp	b
	jr	z,sm_e
	ld	a,b
	ld	(s_mid),a
	call	en_ptr
	push	hl
	ld	a,(s_j)
	call	en_ptr
	ex	de,hl
	pop	hl
	ld	bc,ESZ
	ldir
	ld	a,(s_mid)
	ld	de,SNAM2
	call	nm_rd
	ld	a,(s_j)
	ld	de,SNAM2
	call	nm_wr
	ld	a,(s_mid)
	ld	(s_j),a
	jr	sm_c
sm_e:	ld	a,(s_j)
	call	en_ptr
	ex	de,hl
	ld	hl,stmp
	ld	bc,ESZ
	ldir
	ld	a,(s_j)
	ld	de,SNAM
	call	nm_wr
sm_nx:	ld	a,(s_i)
	inc	a
	jp	sm_l
en_ptr:	ld	l,a			; A = entry number -> HL = entry
	ld	h,0
	jp	dr_ptr
; A = entry number, DE = 64 byte buffer : long name VRAM <-> buffer
nm_rd:	push	de
	ld	e,a
	ld	d,0
	call	lf_vaddr
	di
	call	vrd
	pop	hl
	ld	b,64
nr_l:	in	a,(98h)
	ld	(hl),a
	inc	hl
	djnz	nr_l
	ei
	ret
nm_wr:	push	de
	ld	e,a
	ld	d,0
	call	lf_vaddr
	di
	call	vwr
	pop	hl
	ld	b,64
nw_l:	ld	a,(hl)
	out	(98h),a
	inc	hl
	djnz	nw_l
	ei
	ret

; A = entry number, stmp = the entry being inserted : carry = entry A comes after it
s_gt:	ld	l,a
	ld	h,0
	ld	(SAI),hl
	call	dr_ptr
	ld	(s_a),hl
	ld	hl,stmp
	ld	(s_b),hl
	ld	a,(s_mode)
	cp	2
	jr	z,sg_size
	cp	3
	jr	z,sg_date
	cp	1
	jr	nz,sg_name
	ld	hl,(s_a)
	call	s_ext
	push	hl
	ld	hl,(s_b)
	call	s_ext
	ex	de,hl
	pop	hl
	call	s_str
	ret	nz
sg_name:
	ld	hl,(s_a)
	ld	de,13
	add	hl,de
	bit	7,(hl)
	jr	z,gn_s
	ld	de,(SAI)
	call	lf_vaddr
	di
	call	vrd
	ld	hl,SKEY
gn_l:	in	a,(98h)
	ld	e,a
	in	a,(98h)
	ld	d,a
	call	up16
	call	cmpc
	jr	z,gn_l
	ei
	ret
gn_s:	ld	hl,(s_a)
	ld	bc,SKEY
gn_s1:	call	s_char
	push	hl
	ld	h,b
	ld	l,c
	call	cmpc
	ld	b,h
	ld	c,l
	pop	hl
	jr	z,gn_s1
	ret
s_str:	ld	a,(de)
	cp	(hl)
	ret	nz
	or	a
	ret	z
	inc	hl
	inc	de
	jr	s_str
sg_size:
	ld	c,19
	ld	b,4
	jr	sg_cmp
sg_date:
	ld	c,15
	ld	b,2
sg_cmp:	ld	e,c
	ld	d,0
	ld	hl,(s_b)
	add	hl,de
	push	hl
	ld	hl,(s_a)
	add	hl,de
	ex	de,hl
	pop	hl
sd1:	ld	a,(de)
	cp	(hl)
	ret	nz
	dec	hl
	dec	de
	djnz	sd1
	jr	sg_name

; HL = entry -> HL = extension string (empty if none)
s_ext:	ld	b,13
se1:	ld	a,(hl)
	or	a
	ret	z
	inc	hl
	cp	'.'
	ret	z
	djnz	se1
	ret


; ---------------------------------------------------------------- dialogs
; dialog frame (96,70,320x58), HL = title (amber)
box_frame:
	push	hl
	ld	a,C_AC
	ld	(fcol),a
	ld	hl,96
	ld	de,70
	ld	bc,320
	ld	a,58
	call	rcx
	ld	a,C_PN
	ld	(fcol),a
	ld	hl,97
	ld	de,71
	ld	bc,318
	ld	a,56
	call	rcx
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,106
	ld	(tx),hl
	ld	hl,74
	ld	(ty),hl
	pop	hl
	jp	puts

; HL = message : Z = yes (Y or Enter), NZ = no (any other key). The "Enter 확인" notice (s_okh) closes on Enter/Esc only
confirm:
	ld	de,s_hint
confirm_h:
	ld	(hintp),de
	call	cf_draw
cf_l:	call	dkey
	or	a
	jr	nz,cf_k
	ei
	halt
	jr	cf_l
cf_k:	cp	0Dh
	ret	z
	cp	1Bh
	jr	z,cf_es
	ld	b,a
	ld	a,(hintp)
	cp	s_okh and 0FFh
	jr	z,cf_l
	ld	a,b
	and	0DFh
	cp	'Y'
	ret	z
cf_no:	or	1
	ret
cf_es:	call	esc_up
	jr	cf_no
cf_draw:
	call	box_frame
	ld	hl,(cfn)
	ld	a,h
	or	l
	jr	z,cf_nn
	ld	a,C_TX
	ld	(tcol),a
	ld	de,106
	ld	(tx),de
	ld	de,87
	ld	(ty),de
	call	puts
cf_nn:	ld	hl,0
	ld	(cfn),hl
	ld	a,C_T2
	ld	(tcol),a
	ld	hl,106
	ld	(tx),hl
	ld	hl,100
	ld	(ty),hl
	ld	hl,(hintp)
	jp	puts

; ---------------------------------------------------------------- strings, paths
; HL -> DE (no NUL copied), DE ends at the NUL position
copy_z:	ld	a,(hl)
	or	a
	jr	z,cz_e
	ld	(de),a
	inc	hl
	inc	de
	jr	copy_z
cz_e:	ld	(de),a
	ret

; same, '%' doubled (batch files)
cpz_dbl:
	ld	a,(hl)
	or	a
	jr	z,cz_e
	inc	hl
	cp	'%'
	jr	nz,cd_c
	ld	(de),a
	inc	de
cd_c:	ld	(de),a
	inc	de
	jr	cpz_dbl

crlf:	ld	a,13
	ld	(de),a
	inc	de
	ld	a,10
	ld	(de),a
	inc	de
	ret

; IX = panel, HL = name, DE = dest : dest = panel path + '\' + name
mkpath:	push	hl
	call	ixl_path
mp1:	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	or	a
	jr	nz,mp1
	dec	de
	dec	de
	ld	a,(de)
	inc	de
	cp	'\'
	jr	z,mp2
	ld	a,'\'
	ld	(de),a
	inc	de
mp2:	pop	hl
mp3:	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	or	a
	jr	nz,mp3
	ret

; as mkpath, name = cursor entry (HL = entry)
mkpath_n:
	jr	mkpath

; HL = decimal of HL to (DE++)
put_dec16:
	push	de
	ld	de,0
	call	fmt32
	pop	de
	ld	hl,sbuf
	jp	copy_z

; ---------------------------------------------------------------- run a program (Enter on COM/BAT)
ke_file:
	ld	hl,(rent)
	call	ext_kind
	or	a
	jp	z,k_open
; (rent) = entry in the active panel (IX)
run_prog:
	ld	hl,(rent)
	ld	de,PROGBUF
	call	mkpath
	xor	a
	ld	(rg_dir),a
	ld	hl,(rent)
	call	s_ext
	ld	a,(hl)
	cp	'B'
	jr	z,rg_sh
	ld	de,PROGBUF
	ld	b,SRCH
	ld	c,F_FFIRST
	call	bdos_fib
	jr	nz,rg_sh
	ld	hl,(FIB+23)
	ld	a,h
	or	l
	jr	nz,rg_big
	ld	hl,(FIB+21)
	ld	de,28000
	or	a
	sbc	hl,de
	jr	c,rg_sh
rg_big:	ld	a,1
	ld	(rg_dir),a
rg_shp:	ld	a,1
	jr	rg_s2
rg_sh:	xor	a
rg_s2:	ld	(rg_pz),a
	ld	de,CPBUF
	ld	a,(rg_dir)
	or	a
	jr	nz,rg_nsh
	ld	hl,txt_shl
	call	copy_z
rg_nsh:	ld	hl,PROGBUF
	call	cpz_dbl
; DE = end of the first batch line. A: write the batch, save the state, leave
rg_go:	push	de
	call	bat_cur
	xor	3
	ld	(txt_runbat+3),a
	ld	(ENVBUF),a
	xor	a
	ld	(ENVBUF+1),a
	ld	hl,envn_xb
	ld	de,ENVBUF
	ld	c,F_SENV
	call	BDOS
	pop	de
	call	crlf
	ld	a,(rg_pz)
	or	a
	jr	z,rg_np
	ld	hl,txt_pause
	call	copy_z
	call	crlf
rg_np:	ld	hl,SELFPATH
	call	copy_z
	call	crlf
	ld	hl,-CPBUF
	add	hl,de
	ld	(rg_len),hl
	ld	hl,txt_runbat
	call	run_path
	ld	de,BATBUF
	xor	a
	ld	b,0
	ld	c,F_CREATE
	call	dosx
	or	a
	jp	nz,rg_bad
	ld	a,b
	ld	(hdl),a
	ld	hl,(rg_len)
	ld	de,CPBUF
	ld	c,F_WRITE
	call	BDOS
	ld	a,(hdl)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	call	ini_save
	; state: "ab|path0|name0|path1|name1|"
	ld	de,ENVBUF
	ld	a,(actp)
	add	a,'0'
	ld	(de),a
	inc	de
	ld	a,(ilace)
	add	a,a
	add	a,a
	ld	hl,smode
	or	(hl)
	add	a,'0'
	ld	(de),a
	inc	de
	ld	a,'|'
	ld	(de),a
	inc	de
	ld	ix,pan0
	call	ss_panel
	ld	ix,pan1
	call	ss_panel
	xor	a
	ld	(de),a
	ld	hl,envn_x2
	ld	de,ENVBUF
	ld	c,F_SENV
	call	BDOS
	; current drive / folder = active panel
	call	cur_panel
	call	ixl_path
	ld	a,(hl)
	and	0DFh
	sub	'A'
	ld	e,a
	ld	c,F_SELD
	call	BDOS
	call	cur_panel
	ld	e,(ix+PS_PATH)
	ld	d,(ix+PS_PATH+1)
	ld	c,F_CHDIR
	call	BDOS
	call	scr_exit
	ld	de,0
	ld	c,F_DEFER
	call	BDOS
	di
	ld	de,0FBF0h
	ld	(GETPNT),de
	ld	a,1Bh
	ld	(de),a
	inc	de
	ld	hl,BATBUF
rg_k:	ld	a,(hl)
	or	a
	jr	z,rg_ke
	ld	(de),a
	inc	hl
	inc	de
	jr	rg_k
rg_ke:	ld	a,13
	ld	(de),a
	inc	de
	ld	(PUTPNT),de
	ei
	ld	b,0
	ld	c,F_TERM
	jp	BDOS
rg_bad:	ld	hl,s_notmp
	ld	(msgp),hl
	jp	draw_all_k

draw_all_k:
	call	draw_all
	jp	kl0

; IX = panel, DE = dest : "path|cursor name|"
ss_panel:
	call	ixl_path
	call	copy_z
	ld	a,'|'
	ld	(de),a
	inc	de
	call	ixl_cnt
	ld	a,h
	or	l
	jr	z,ssp_e
	push	de
	call	ixe_cur
	call	ent_ptr
	pop	de
	call	copy_z
ssp_e:	ld	a,'|'
	ld	(de),a
	inc	de
	ret

; A = digit of the batch that is running now (env X2_B, default '2')
bat_cur:
	ld	hl,envn_xb
	ld	de,ENVBUF+240
	ld	b,4
	ld	c,F_GENV
	call	BDOS
	ld	a,(ENVBUF+240)
	cp	'1'
	ret	z
	ld	a,'2'
	ret

; HL = file name -> BATBUF = folder of X86FC2.COM + name (<= 37 chars, else root of that drive)
run_path:
	push	hl
	ld	hl,SELFPATH
	ld	de,BATBUF
	call	copy_z
	ld	hl,BATBUF
	ld	d,h
	ld	e,l
rp_l:	ld	a,(hl)
	inc	hl
	or	a
	jr	z,rp_e
	cp	'\'
	jr	nz,rp_l
	ld	d,h
	ld	e,l
	jr	rp_l
rp_e:	pop	hl
	push	hl
	ld	b,0
rp_n:	ld	a,(hl)
	or	a
	jr	z,rp_nl
	inc	hl
	inc	b
	jr	rp_n
rp_nl:	ld	hl,-BATBUF
	add	hl,de
	ld	a,l
	add	a,b
	cp	38
	jr	c,rp_ok
	ld	a,(BATBUF+1)
	cp	':'
	jr	nz,rp_ok
	ld	de,BATBUF+3
	ld	a,'\'
	ld	(BATBUF+2),a
rp_ok:	pop	hl
	call	copy_z
	ret

; run state: env X2 = "ab|path0|name0|path1|name1|" (set when a program was started)
restore_state:
	xor	a
	ld	(rs_ret),a
	ld	(rn0),a
	ld	(rn1),a
	ld	hl,envn_x2
	ld	de,ENVBUF
	ld	b,255
	ld	c,F_GENV
	call	BDOS
	ld	a,(ENVBUF)
	or	a
	jr	nz,rs_have
	call	ini_load
	ld	a,'1'			; fresh start: no stale batch files
	call	del_bat
	ld	a,'2'
	jp	del_bat
rs_have:
	ld	a,1
	ld	(rs_ret),a
	call	ini_lists
	ld	a,(ENVBUF)
	sub	'0'
	and	1
	ld	(actp),a
	ld	a,(ENVBUF+1)
	sub	'0'
	ld	b,a
	and	3
	ld	(smode),a
	ld	a,b
	rrca
	rrca
	and	1
	ld	(ilace),a
	ld	hl,ENVBUF+3
	ld	de,path0
	call	rs_fld
	ld	de,rn0
	call	rs_fld
	ld	de,path1
	call	rs_fld
	ld	de,rn1
	call	rs_fld
	ld	hl,envn_x2		; one-shot
	ld	de,rs_empty
	ld	c,F_SENV
	call	BDOS
	call	bat_cur			; delete the batch of the previous run (the running one stays)
	xor	3
	call	del_bat
	ld	hl,envn_xt		; BASIC start program of F5
	ld	de,ENVBUF
	ld	b,100
	ld	c,F_GENV
	call	BDOS
	ld	a,(ENVBUF)
	or	a
	jr	z,rs_nt
	ld	de,ENVBUF
	ld	c,F_DELETE
	call	dosx
	ld	hl,envn_xt
	ld	de,rs_empty
	ld	c,F_SENV
	call	BDOS
rs_nt:	ld	a,(0FF43h)		; leftover H.GONE hook of F5 -> RETs
	cp	0C3h
	ret	nz
	ld	a,(0FF45h)
	cp	HB>>8
	ret	nz
	ld	hl,0FF43h
	ld	b,5
rs_nh:	ld	(hl),0C9h
	inc	hl
	djnz	rs_nh
	ret
rs_empty:	db	0

; HL -> DE until '|' or NUL (HL after it), NUL-terminated
rs_fld:	ld	a,(hl)
	or	a
	jr	z,rf2
	inc	hl
	cp	'|'
	jr	z,rf2
	ld	(de),a
	inc	de
	jr	rs_fld
rf2:	xor	a
	ld	(de),a
	ret

; A = digit : delete that batch file
del_bat:
	ld	(txt_runbat+3),a
	ld	hl,txt_runbat
	call	run_path
	ld	de,BATBUF
	ld	c,F_DELETE
	jp	dosx

; ---------------------------------------------------------------- F6 rename
; ---------------------------------------------------------------- F5 BASIC
k_bas:	ld	hl,s_f5q
	call	confirm
	jr	z,kb1
kb0:	jp	draw_all_k
kb1:	ld	hl,txt_basname		; BAS file = folder of X86FC2.COM + name -> PROGBUF
	call	run_path
	ld	hl,BATBUF
	ld	de,PROGBUF
	call	copy_z
	ld	hl,SELFPATH		; command typed when coming back (30 chars + RETURN)
	ld	de,hk_txt
	ld	b,30
fb_sp:	ld	a,(hl)
	or	a
	jr	z,fb_sq
	ld	(de),a
	inc	hl
	inc	de
	djnz	fb_sp
fb_sq:	ld	a,13
	ld	(de),a
	inc	de
	xor	a
	ld	(de),a
	ld	de,CPBUF
	ld	hl,bas_t1
	call	copy_z
	ld	hl,hk_e-hk_s-1
	call	put_dec16
	ld	hl,bas_t2
	call	copy_z
	ld	hl,hk_s
	ld	(bd_p),hl
	ld	a,hk_e-hk_s
	ld	(bd_left),a
	ld	hl,100
	ld	(bd_no),hl
fb_dl:	ld	a,(bd_left)
	or	a
	jr	z,fb_dd
	ld	hl,(bd_no)
	call	put_dec16
	ld	hl,bas_t3
	call	copy_z
	ld	a,16
	ld	(bd_cnt),a
fb_nb:	ld	hl,(bd_p)
	ld	a,(hl)
	inc	hl
	ld	(bd_p),hl
	ld	l,a
	ld	h,0
	call	put_dec16
	ld	a,(bd_left)
	dec	a
	ld	(bd_left),a
	jr	z,fb_el
	ld	hl,bd_cnt
	dec	(hl)
	jr	z,fb_el
	ld	a,','
	ld	(de),a
	inc	de
	jr	fb_nb
fb_el:	call	crlf
	ld	hl,(bd_no)
	ld	bc,10
	add	hl,bc
	ld	(bd_no),hl
	jr	fb_dl
fb_dd:	ld	a,26
	ld	(de),a
	inc	de
	ld	hl,-CPBUF
	add	hl,de
	ld	(bd_len),hl
	ld	de,PROGBUF
	xor	a
	ld	b,0
	ld	c,F_CREATE
	call	dosx
	or	a
	jr	nz,fb_bad
	ld	a,b
	ld	(hdl),a
	ld	hl,(bd_len)
	ld	de,CPBUF
	ld	c,F_WRITE
	call	BDOS
	ld	a,(hdl)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	ld	hl,envn_xt		; BAS path -> deleted when we come back
	ld	de,PROGBUF
	ld	c,F_SENV
	call	BDOS
	ld	de,CPBUF		; batch: BASIC <file> / PAUSE / X86FC2
	ld	hl,txt_basic1
	call	copy_z
	ld	hl,PROGBUF
	call	copy_z
	ld	a,1
	ld	(rg_pz),a
	jp	rg_go
fb_bad:	ld	hl,s_notmp
	ld	(msgp),hl
	jp	draw_all_k

HB	equ	0B000h

; ---- runs at B000h in BASIC: H.GONE hook, returns to X86FC2 after CALL SYSTEM (from X86FC 0.12.64)
hk_s:           push    af
                push    bc
                push    de
                push    hl
                call    HB+(hk_chk-hk_s)
                jr      nz,hk_out
hk_fire:        push    hl
                ld      hl,0FF43h
                ld      b,5
                ld      a,0C9h
hk_r:           ld      (hl),a
                inc     hl
                djnz    hk_r
                pop     hl


                ld      a,(hl)
                or      a
                jr      nz,hk_kb
                push    hl
                ld      de,-0F41Fh
                add     hl,de
                ld      a,h
                or      a
                jr      nz,hk_nb
                ld      a,l
                cp      0C0h
                jr      nc,hk_nb
                pop     hl
                ld      (hl),'('
                inc     hl
                ld      (hl),'"'
                inc     hl
                ld      de,HB+(hk_txt-hk_s)
hk_cp:          ld      a,(de)
                cp      13
                jr      z,hk_ce
                ld      (hl),a
                inc     hl
                inc     de
                jr      hk_cp
hk_ce:          ld      (hl),'"'
                inc     hl
                ld      (hl),')'
                inc     hl
                ld      (hl),0
                jr      hk_out
hk_nb:          pop     hl
hk_kb:          ld      hl,HB+(hk_txt-hk_s)
hk_k:           ld      a,(hl)
                or      a
                jr      z,hk_out
                push    hl
                ld      de,(0F3F8h)
                ld      (de),a
                inc     de
                ld      hl,0FBF0h+40
                or      a
                sbc     hl,de
                jr      nz,hk_nw
                ld      de,0FBF0h
hk_nw:          ld      (0F3F8h),de
                pop     hl
                inc     hl
                jr      hk_k
hk_out:         pop     hl
                pop     de
                pop     bc
                pop     af
                ret
hk_chk:         ld      a,(hl)
                cp      0CAh
                jr      z,hc1
                cp      '_'
                ret     nz
hc1:            inc     hl
hc2:            ld      a,(hl)
                cp      ' '
                jr      nz,hc3
                inc     hl
                jr      hc2
hc3:            ld      de,HB+(hk_sys-hk_s)
hc4:            ld      a,(de)
                or      a
                ret     z
                ld      c,a
                ld      a,(hl)
                and     0DFh
                cp      c
                ret     nz
                inc     hl
                inc     de
                jr      hc4
hk_sys:         db      "SYSTEM",0
hk_txt:	db	"x86fc2",13,0
                ds	28
hk_e:
bas_t1:	db	"10 CLEAR 200,&HB000:DEFINT A-Z:FOR I=0 TO ",0
bas_t2:	db	":READ A:POKE &HB000+I,A:NEXT",13,10
	db	"20 POKE &HFF44,0:POKE &HFF45,&HB0:POKE &HFF43,&HC3:NEW",13,10,0
bas_t3:	db	" DATA ",0
txt_basname:	db	"X2B.BAS",0
txt_basic1:	db	"BASIC ",0
txt_runbat:	db	"X2R1.BAT",0
txt_pause:	db	"PAUSE",0
txt_shl:	db	"%SHELL% ",0
txt_self:	db	"X86FC2.COM",0
envn_prog:	db	"PROGRAM",0
envn_x2:	db	"X86FC2",0
envn_xb:	db	"X86FC2_B",0
envn_xt:	db	"X86FC2_T",0


; ---------------------------------------------------------------- screen mode (F4)
; ilace = 0: 512x212 / 1: 512x424 interlaced (even lines page 0, odd lines page 1 = y+256)
; v_nrow rows per panel, v_ph panel height, v_ht screen height, v_iy info line y, v_ky key bar y
set_mode:
	ld	a,(ilace)
	or	a
	ld	a,13
	ld	hl,181
	ld	de,212
	jr	z,sm1
	ld	a,INROW
	ld	hl,394
	ld	de,424
sm1:	ld	(v_nrow),a
	ld	(v_ph),hl
	ld	(v_ht),de
	ld	bc,PY+2
	add	hl,bc
	ld	(v_iy),hl
	ld	bc,14
	add	hl,bc
	ld	(v_ky),hl
	ret

; A = row pitch of the current mode (other registers kept)
pitch:	ld	a,(ilace)
	or	a
	ld	a,PITCH
	ret	z
	ld	a,IPITCH
	ret

; R#9 = 80h (+ IL, EO when A = 1)
vr9:	or	a
	ld	a,80h
	jr	z,v9a
	ld	a,8Ch
v9a:	ld	c,9
	jp	vr

; F4: toggle 512x212 <-> 512x424 interlace
k_scr:	ld	a,(ilace)
	xor	1
	ld	(ilace),a
	call	set_mode
	di
	ld	a,(ilace)
	call	vr9
	ei
	ld	hl,tags			; glyph caches hold the other layout: drop them, reload the Latin glyphs
	ld	de,tags+1
	ld	bc,TAGSZ-1
	xor	a
	ld	(hl),a
	ldir
	ld	a,(fhd)
	ld	b,a
	xor	a
	ld	de,0
	ld	hl,LATOFS
	ld	c,F_SEEK
	call	BDOS
	call	font_lat
	ld	ix,pan0
	call	fix_top
	ld	ix,pan1
	call	fix_top
	call	draw_all
	ld	hl,(my)			; keep the mouse pointer at the same place
	ld	a,(ilace)
	or	a
	jr	z,ks_h
	add	hl,hl
	jr	ks_m
ks_h:	srl	h
	rr	l
ks_m:	ld	(my),hl
	ld	a,(mshow)
	or	a
	call	nz,spr_pos
	call	ini_save
	jp	kl0

; IX = panel : keep the cursor inside the visible rows
fix_top:
	call	ixl_cur
	call	ixe_top
	or	a
	sbc	hl,de
	jr	nc,ft1
	call	ixl_cur
	jr	ft3
ft1:	ld	a,(v_nrow)
	ld	c,a
	ld	b,0
	or	a
	sbc	hl,bc
	ret	c
	call	ixl_cur
	or	a
	sbc	hl,bc
	inc	hl
ft3:	ld	(ix+PS_TOP),l
	ld	(ix+PS_TOP+1),h
	ret


; ---------------------------------------------------------------- M3: copy (INS) / delete (DEL), one file
; IX = active panel, (rent) = cursor entry; carry = no entry
cur_entry:
	call	cur_panel
	call	ixl_cnt
	call	ixe_cur
	or	a
	sbc	hl,de
	jr	z,ce_no
	ret	c
	call	ent_ptr
	ld	(rent),hl
	or	a
	ret
ce_no:	scf
	ret

; NZ = cursor entry is a folder
is_dir:	ld	hl,(rent)
	ld	de,13
	add	hl,de
	ld	a,(hl)
	and	10h
	ret

oth_panel:
	ld	ix,pan1
	ld	a,(actp)
	or	a
	ret	z
	ld	ix,pan0
	ret

k_nodir:
	ld	hl,s_nodir
msg_end:
	ld	(msgp),hl
	jp	draw_all_k

; IX = panel : cursor into range, view follows
clamp_cur:
	call	ixl_cnt
	call	ixe_cur
	or	a
	sbc	hl,de
	jr	nc,cc1
	call	ixl_cnt
	ld	a,h
	or	l
	jr	z,cc1
	dec	hl
	ld	(ix+PS_CUR),l
	ld	(ix+PS_CUR+1),h
cc1:	jp	fix_top

reread:	ld	ix,pan0
	call	readdir
	ld	ix,pan1
	jp	readdir

; ---------------------------------------------------------------- selection (attr bit 6 of an entry)
; Space: toggle the cursor entry and move down
k_space:
	call	cur_entry
	jp	c,kl0
	call	is_dotdot
	jp	z,k_down
	ld	hl,(rent)
	ld	de,13
	add	hl,de
	ld	a,(hl)
	xor	40h
	ld	(hl),a
	call	ixl_cur
	call	ixe_top
	or	a
	sbc	hl,de
	ld	a,l
	call	draw_row
	call	draw_info
	jp	k_down

; Z = cursor entry is ".."
is_dotdot:
	ld	hl,(rent)
	ld	a,(hl)
	cp	'.'
	ret	nz
	inc	hl
	ld	a,(hl)
	cp	'.'
	ret	nz
	inc	hl
	ld	a,(hl)
	or	a
	ret

; Ctrl+A: select all (".." excluded); again = clear
k_all:	call	cur_panel
	xor	a
	call	sa_run
	or	a
	ld	a,2
	jr	z,ka_1
	ld	a,1
ka_1:	call	sa_run
	call	draw_panel
	call	draw_info
	jp	kl0

; IX = panel, A = mode (0 test: A=1 if some entry is unselected, 1 select all, 2 clear all)
sa_run:	ld	(sa_m),a
	xor	a
	ld	(sa_r),a
	ld	l,(ix+PS_ENT)
	ld	h,(ix+PS_ENT+1)
	call	ixc_cnt
sa_l:	ld	a,b
	or	c
	jr	z,sa_e
	ld	a,(hl)
	cp	'.'
	jr	nz,sa_o
	inc	hl
	ld	a,(hl)
	dec	hl
	cp	'.'
	jr	z,sa_n
sa_o:	push	hl
	ld	de,13
	add	hl,de
	ld	a,(sa_m)
	or	a
	jr	z,sa_c
	cp	1
	jr	z,sa_s
	res	6,(hl)
	jr	sa_p
sa_s:	set	6,(hl)
	jr	sa_p
sa_c:	bit	6,(hl)
	jr	nz,sa_p
	ld	a,1
	ld	(sa_r),a
sa_p:	pop	hl
sa_n:	ld	de,ESZ
	add	hl,de
	dec	bc
	jr	sa_l
sa_e:	ld	a,(sa_r)
	ret

; IX = panel : (scnt) = number selected, (ssz) = total bytes of selected files
sel_scan:
	ld	hl,0
	ld	(scnt),hl
	ld	(ssz),hl
	ld	(ssz+2),hl
	ld	l,(ix+PS_ENT)
	ld	h,(ix+PS_ENT+1)
	call	ixc_cnt
ss_l:	ld	a,b
	or	c
	ret	z
	push	hl
	push	bc
	ld	de,13
	add	hl,de
	bit	6,(hl)
	jr	z,ss_n
	ld	de,(scnt)
	inc	de
	ld	(scnt),de
	bit	4,(hl)
	jr	nz,ss_n
	ld	de,3
	add	hl,de
	ld	de,ssz
	or	a
	ld	b,4
ss_a:	ld	a,(de)
	adc	a,(hl)
	ld	(de),a
	inc	de
	inc	hl
	djnz	ss_a
ss_n:	pop	bc
	pop	hl
	ld	de,ESZ
	add	hl,de
	dec	bc
	jr	ss_l

; info line: "N개 선택  S 바이트"
di_sel:	ld	hl,(scnt)
	ld	de,specbuf
	call	put_dec16
	ld	hl,s_selc
	call	copy_z
	ld	a,' '
	ld	(de),a
	inc	de
	ld	(de),a
	inc	de
	push	de
	ld	hl,(ssz)
	ld	de,(ssz+2)
	call	fmt32
	pop	de
	ld	hl,sbuf
	call	copy_z
	ld	a,' '
	ld	(de),a
	inc	de
	ld	hl,s_bytes
	call	copy_z
	ld	a,C_CY
	ld	(tcol),a
	ld	hl,6
	ld	(tx),hl
	ld	hl,(v_iy)
	inc	hl
	ld	(ty),hl
	ld	hl,420
	ld	(clipx),hl
	ld	hl,specbuf
	jp	puts

k_copy:	ld	b,0
	jr	ovf
k_del:	ld	b,1
	jr	ovf
k_move:	ld	b,2
ovf:	ld	a,0
	jp	ov_go
nm_f0:	ld	b,3
	jr	ovf
k_mkdir:	ld	b,0
	jr	ovn
k_ren:	ld	b,4
	jr	ovf
nm_f6:	ld	b,1
	jr	ovn
nm_f9:	ld	b,2
ovn:	ld	a,8
	jp	ov_go
k_view:	ld	b,0
	jr	ovv
k_help:	ld	b,1
ovv:	ld	a,2
	jp	ov_go
k_edit:	ld	b,0
	ld	a,10
	jp	ov_go
op_edit:	jr	k_edit
ed_gsv:	ld	b,1
	ld	a,10
	jp	ov_go
ed_gmain:	call	fk_hide
	ld	b,0
	ld	a,5
	jp	ov_go
ed_gback:	ld	b,1
	ld	a,5
	jp	ov_go
op_view:	ld	b,0
	ld	a,2
	jp	ov_go
ar_go:	ld	b,0
	ld	a,6
	jp	ov_go
k_open:	ld	b,0
	jr	ovo
k_assoc:	ld	b,1
	jr	ovo
k_cmdi:	ld	b,4
	jr	ovo
k_link:	ld	b,3
ovo:	ld	a,9
	jp	ov_go
k_arc:	ld	b,0
	jr	ova
ar_gback:	ld	b,1
ova:	ld	a,6
	jp	ov_go
ar_gdz:	ld	b,0
	ld	a,11
	jp	ov_go
ar_gd1:	ld	b,0
	ld	a,12
	jp	ov_go
ar_gdl:	ld	b,0
	ld	a,7
	jp	ov_go
ar_gda:	ld	b,1
	ld	a,7
	jp	ov_go
ar_gdp:	ld	b,2
	ld	a,7
	jp	ov_go
ar_gpk:	ld	b,3
	ld	a,1
	jp	ov_go
ar_gpb:	ld	b,2
	ld	a,6
	jp	ov_go
mn_gpick:
	ld	b,5
	ld	a,9
	jp	ov_go
mn_gback:
	ld	b,3
	ld	a,4
	jp	ov_go
k_qdir:	ld	b,0
	jr	ovq
k_nav:	ld	b,2
	jr	ovq
k_menu:	ld	b,1
ovq:	ld	a,4
	jp	ov_go
k_find:	ld	b,0
	jr	ovt
k_tree:	ld	b,1
ovt:	ld	a,3
	jp	ov_go


; ---------------------------------------------------------------- overlay loader
; X86FC2.OVL = slots of OVSZ bytes loaded into the window OVBASE. A = slot, B = entry (jp table at OVBASE, 3 bytes each)
ov_go:	push	bc
	ld	hl,ov_cur
	cp	(hl)
	jr	z,og_run
	ld	(ov_id),a
	call	ov_load
	jr	z,og_ok
	pop	bc
	ld	hl,s_novl
	jp	msg_end
og_ok:	ld	a,(ov_id)
	ld	(ov_cur),a
og_run:	pop	bc
	ld	l,b
	ld	h,0
	ld	e,l
	ld	d,h
	add	hl,hl
	add	hl,de
	ld	de,OVBASE
	add	hl,de
	jp	(hl)
; slot ov_id of X86FC2.OVL (same folder as the COM) -> OVBASE ; Z = ok
ov_load:
	ld	hl,SELFPATH
	ld	de,specbuf
	call	copy_z
	dec	de
	dec	de
	dec	de
	ld	a,'O'
	ld	(de),a
	inc	de
	ld	a,'V'
	ld	(de),a
	inc	de
	ld	a,'L'
	ld	(de),a
	ld	de,specbuf
	ld	a,1
	ld	c,F_OPEN
	call	BDOS
	or	a
	ret	nz
	ld	a,b
	ld	(hdl),a
	ld	a,(ov_id)
	add	a,a
	ld	l,a
	ld	h,0
	ld	de,ovtab
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	ld	h,b
	ld	l,c
	or	a
	sbc	hl,de
	push	hl
	ex	de,hl
	ld	de,0
	ld	a,(hdl)
	ld	b,a
	xor	a
	ld	c,F_SEEK
	call	BDOS
	ld	a,(hdl)
	ld	b,a
	ld	de,OVBASE
	pop	hl
	ld	c,F_READ
	call	BDOS
	ld	(ov_rc),a
	ld	a,(hdl)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	ld	a,(ov_rc)
	cp	0C7h
	ret	z
	or	a
	ret

; IX panel field loaders
ixl_x:	ld	l,(ix+PS_X)
	ld	h,(ix+PS_X+1)
	ret
ixl_path:	ld	l,(ix+PS_PATH)
	ld	h,(ix+PS_PATH+1)
	ret
ixl_cnt:	ld	l,(ix+PS_COUNT)
	ld	h,(ix+PS_COUNT+1)
	ret
ixc_cnt:	ld	c,(ix+PS_COUNT)
	ld	b,(ix+PS_COUNT+1)
	ret
ixl_cur:	ld	l,(ix+PS_CUR)
	ld	h,(ix+PS_CUR+1)
	ret
ixe_cur:	ld	e,(ix+PS_CUR)
	ld	d,(ix+PS_CUR+1)
	ret
ixe_top:	ld	e,(ix+PS_TOP)
	ld	d,(ix+PS_TOP+1)
	ret

; ---------------------------------------------------------------- data
fntname:	db	'X86FC2.FNT',0
; OVL slot start offsets (14 words, filled in by tools/mkovl.py: slot n = ovtab[n] .. ovtab[n+1])
ovtab:	ds	28
txt_star:	db	'*.*',0
txt_sl:	db	'/',0
	include	"kstr.inc"
	include	"ovs_edit.inc"

	; ---- uninitialised area (not in file)
bss	equ	$
oldmode	equ	bss
fhd	equ	bss+1
actp	equ	bss+2
g_idx	equ	bss+3
g_slot	equ	bss+5
twv	equ	bss+7
tx	equ	bss+9
ty	equ	bss+11
tcol	equ	bss+13
fx	equ	bss+14
fy	equ	bss+16
fw	equ	bss+18
fh8	equ	bss+20
fcol	equ	bss+22
dcnt	equ	bss+23
dbase	equ	bss+25
dpass	equ	bss+27
rowi	equ	bss+28
ry	equ	bss+29
ridx	equ	bss+31
rsel	equ	bss+33
ract	equ	bss+34
rent	equ	bss+35
rdk	equ	bss+37
risd	equ	bss+38
rfg	equ	bss+39
oldcur	equ	bss+40
kx	equ	bss+42
kp	equ	bss+44
kn	equ	bss+46
sbuf	equ	bss+48
path0	equ	bss+80
path1	equ	bss+148
specbuf	equ	bss+216
cdbuf	equ	bss+300
FIB	equ	bss+380
pan0	equ	bss+450
pan1	equ	pan0+PS_SZ
vdst	equ	bss+484
cchk	equ	bss+486
ccnt	equ	bss+487
latadv	equ	bss+490
TAGSZ	equ	2048
tags	equ	bss+600
gbuf	equ	tags+TAGSZ
ent0	equ	gbuf+128
ent1	equ	ent0+MAXE*ESZ
SECBUF	equ	ent1+MAXE*ESZ
lfnbuf	equ	SECBUF+2048
ubuf	equ	lfnbuf+80
lfv	equ	ubuf+64
clipx	equ	lfv
lf_panel	equ	lfv+2
lf_drv	equ	lfv+4
lf_nx	equ	lfv+5
lf_spc	equ	lfv+6
lf_shift	equ	lfv+7
lf_fat	equ	lfv+8
lf_root	equ	lfv+10
lf_rsecs	equ	lfv+12
lf_data	equ	lfv+14
lf_fat16	equ	lfv+16
lf_cl	equ	lfv+17
lf_s	equ	lfv+19
lf_sh	equ	lfv+21
lf_n8	equ	lfv+23
lf_n	equ	lfv+24
lf_done	equ	lfv+26
lf_valid	equ	lfv+27
lf_exp	equ	lfv+28
lf_chk	equ	lfv+29
lf_seq	equ	lfv+30
lf_cnt	equ	lfv+31
lf_idx	equ	lfv+32
ra_s	equ	lfv+34
ra_n	equ	lfv+36
fn_cl	equ	lfv+37
fn_off	equ	lfv+39
kinv	equ	lfv+41
lf_dseen equ	lfv+42
lf_nsec	equ	lfv+44
kd_sp	equ	lfv+45
kd_pr	equ	lfv+47
nv	equ	lfv+48
smode	equ	nv
dn	equ	nv+1
s_base	equ	nv+3
s_n	equ	nv+5
s_i	equ	nv+7
s_j	equ	nv+9
s_pj	equ	nv+11
s_a	equ	nv+13
s_b	equ	nv+15
s_mode	equ	nv+17
vecw	equ	nv+18
kdrv	equ	nv+20
stmp	equ	nv+21
inb	equ	nv+41
inl	equ	nv+57
mkm	equ	nv+58
nv2	equ	nv+60
SELFPATH	equ	nv2
msgp	equ	nv2+64
dlgt	equ	nv2+66
dlgm	equ	nv2+68
rg_dir	equ	nv2+69
rg_pz	equ	nv2+70
rg_len	equ	nv2+71
hdl	equ	nv2+73
bd_p	equ	nv2+74
bd_no	equ	nv2+76
bd_len	equ	nv2+78
bd_left	equ	nv2+80
bd_cnt	equ	nv2+81
ilace	equ	nv2+82
font_f	equ	nv2+83
v_nrow	equ	nv2+84
v_ph	equ	nv2+85
v_ht	equ	nv2+87
v_iy	equ	nv2+89
v_ky	equ	nv2+91
rl_end	equ	nv2+93
rl_f	equ	nv2+95
cy	equ	nv2+97
cny	equ	nv2+99
cpln	equ	nv2+100
rl_y0	equ	nv2+101
cfn	equ	nv2+103
hs	equ	nv2+105
hd	equ	nv2+106
cp_tot	equ	nv2+107
cp_acc	equ	nv2+109
cp_bar	equ	nv2+111
cp_n	equ	nv2+112
cp_fin	equ	nv2+114
dstbuf	equ	nv2+115
fv	equ	nv2+200
fop	equ	fv
ovm	equ	fv+1
fabt	equ	fv+2
fskp	equ	fv+3
fsame	equ	fv+4
fdepth	equ	fv+5
fattr	equ	fv+6
fex	equ	fv+7
fsp	equ	fv+8
fdp	equ	fv+10
fidx	equ	fv+12
fent	equ	fv+14
fszp	equ	fv+16
fnmp	equ	fv+18
ftitle	equ	fv+20
hintp	equ	fv+22
scnt	equ	fv+24
ssz	equ	fv+26
sa_m	equ	fv+30
sa_r	equ	fv+31
spath	equ	fv+32
dpath	equ	spath+80
fibt	equ	dpath+80
fibd	equ	fibt+64
lfr	equ	fibd+64
lfr2	equ	lfr+256
pbuf	equ	lfr2+256
lv2	equ	pbuf+80
lf_hook	equ	lv2
lf_pathp	equ	lv2+2
lfn_n	equ	lv2+4
lfn_n2	equ	lv2+5
lfn_al	equ	lv2+6
fnew	equ	lv2+7
hk_cs	equ	lv2+8
hk_csh	equ	lv2+10
hk_cn	equ	lv2+12
lc_blk	equ	lv2+13
lc_fs	equ	lc_blk
lc_fsh	equ	lc_blk+2
lc_k	equ	lc_blk+4
hk_ps	equ	lc_blk+5
hk_psh	equ	lc_blk+7
hk_pv	equ	lc_blk+9
sk_blk	equ	lv2+23
dk_blk	equ	lv2+33
dk_n	equ	lv2+43
lc_found	equ	lv2+44
lc_tgt	equ	lv2+45
lc_ent	equ	lv2+47
lc_buf	equ	lv2+79
lc_n	equ	lv2+81
lc_pv	equ	lv2+82
lc_j	equ	lv2+83
lc_fl	equ	lv2+84
in_sum	equ	lv2+85
in_need	equ	lv2+86
in_placed	equ	lv2+87
in_ps	equ	lv2+88
in_psh	equ	lv2+90
rn_len	equ	lv2+92
rn_st	equ	lv2+93
cn_c	equ	lv2+94
ga_n	equ	lv2+95
lk_n	equ	lv2+96
lk_blk	equ	lv2+97
lk_fs	equ	lk_blk
lk_fsh	equ	lk_blk+2
lk_k	equ	lk_blk+4
lk_ps	equ	lk_blk+5
lk_psh	equ	lk_blk+7
lk_pv	equ	lk_blk+9
n11a	equ	lv2+107
nbuf	equ	lv2+120
ini_v	equ	lv2+136
argsc	equ	lv2+139
ini_lq	equ	lv2+140
ini_dirty	equ	lv2+141
ini_ls	equ	lv2+142
ini_pf	equ	lv2+144
ini_sz	equ	lv2+146
ini_dg	equ	lv2+147
qdl	equ	lv2+148
ov_cur	equ	qdl+612
ov_id	equ	ov_cur+1
ov_rc	equ	ov_cur+2
navk	equ	ov_cur+3
tpl	equ	ov_cur+4
tpt	equ	ov_cur+5
tpb	equ	ov_cur+7
rs_ret	equ	ov_cur+10	; 1 = started again after running a program
escup	equ	ov_cur+11	; 1 = Esc: every screen between here and the file list closes
hist	equ	ov_cur+22
mx	equ	hist+432
my	equ	mx+2
mport	equ	mx+4
mshow	equ	mx+5
mbt	equ	mx+6
mdb	equ	mx+7
mdx	equ	mx+8
mdy	equ	mx+9
mrow	equ	mx+10
mpan	equ	mx+11
mbits	equ	mx+12
kxt	equ	mx+13
mxs	equ	mx+33
mdlg	equ	mx+34
mlt	equ	mx+35		; list table of the dialog (0 = none)
mqn	equ	mx+37		; queued cursor moves
mqk	equ	mx+38		; their key (1Eh / 1Fh)
mlrw	equ	mx+39
mltp	equ	mx+40
mmv	equ	mx+42		; the pointer moved during this poll
gp0	equ	mx+43		; folder each panel last read without error (68 bytes each)
gp1	equ	gp0+68
kd_er	equ	gp1+68		; last disk error code
rd_er	equ	kd_er+1
rd_msg	equ	rd_er+1		; 64 bytes: DOS error text
ulv	equ	rd_msg+64	; 24 bytes: editor undo log variables
fksv	equ	ulv+24		; 160 bytes: the F key strings while the viewer / editor run
hold_p	equ	fksv+160	; dosx: path of the second open file (0 = none) and where its handle is kept
hold_h	equ	hold_p+2
dx_a	equ	hold_h+2
dx_bc	equ	dx_a+1
dx_de	equ	dx_bc+2
dx_hl	equ	dx_de+2
dx_ix	equ	dx_hl+2
fnpath	equ	dx_ix+2		; 80: how the font was opened
dx_fib1	equ	fnpath+80	; 64
dx_fib2	equ	dx_fib1+64	; 64
OVBASE	equ	dx_fib2+64
OVSZ	equ	4096
VBUF	equ	OVBASE+OVSZ
VBSZ	equ	4096
; Hangul automaton variables shared with slot 5 (hk_cho.. = EV+218..). Must stay BELOW VBUF / VBSZ: pasmo takes the
; value of a forward equ chain as 0, which broke Hangul typing in the editor (M35, fixed M37).
x_cho	equ	VBUF+VBSZ+218
x_jung	equ	VBUF+VBSZ+219
x_jong	equ	VBUF+VBSZ+220
x_xon	equ	VBUF+VBSZ+216
x_st	equ	VBUF+VBSZ+217
x_c	equ	VBUF+VBSZ+221
x_lo	equ	VBUF+VBSZ+100
x_hi	equ	VBUF+VBSZ+102
x_mid	equ	VBUF+VBSZ+104
x_tg	equ	VBUF+VBSZ+106
x_buf	equ	VBUF+VBSZ+108
x_lenp	equ	VBUF+VBSZ+110
x_max	equ	VBUF+VBSZ+112
; SECBUF (2048): lower 1024 = sector/batch/BASIC text; upper half = run buffers (idle during copy) / copy buffer
CPBUF	equ	SECBUF
CPBIG	equ	VBUF+VBSZ+448	; file-copy buffer = AV area after the 448-byte variables (idle during a file copy). May pass B000h: HB is only used inside BASIC
CPSZ	equ	8192
ENVBUF	equ	SECBUF+1024
PROGBUF	equ	ENVBUF+244
BATBUF	equ	PROGBUF+80
rn0	equ	BATBUF+40
rn1	equ	rn0+14
errbuf	equ	rn1+14
