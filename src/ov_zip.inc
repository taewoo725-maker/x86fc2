
; ================================================================ slot 11: ZIP deflate decoder (dz_run)
; Input: a_off (32 bit file position of the packed data), a_csz (packed size), output handle a_oh.
; The 32 KB VRAM ring at 38000h is the window; output is staged in 2 KB at W before it is written.
; Huffman tables are built and decoded the canonical way (count + symbol arrays), one bit at a time: small, not fast.
; The CRC is updated in dz_flush (crcu) and compared by ar_cchk.
	include	"arcdef.inc"
W	equ	AWRK
IB	equ	W+8192
TLIT	equ	IB+512
TDST	equ	TLIT+608
TCL	equ	TDST+96
LENS	equ	TCL+72
OFFS	equ	LENS+320
DV	equ	OFFS+32
dz_ip	equ	DV
dz_ie	equ	DV+2
dz_ipos	equ	DV+4
dz_rem	equ	DV+8
dz_bb	equ	DV+12
dz_bc	equ	DV+13
dz_wp	equ	DV+14
dz_fs	equ	DV+16
dz_pr	equ	DV+18
dz_tb	equ	DV+20
dz_cd	equ	DV+22
dz_fi	equ	DV+24
dz_ix	equ	DV+26
dz_ln	equ	DV+28
dz_len	equ	DV+29
dz_dst	equ	DV+31
dz_fin	equ	DV+33
dz_nl	equ	DV+34
dz_nd	equ	DV+36
dz_nc	equ	DV+38
dz_i	equ	DV+40
dz_prev	equ	DV+42
dz_n	equ	DV+43
dz_src	equ	DV+45

dz_run:	xor	a
	ld	(a_res),a
	ld	(dz_bc),a
	ld	hl,0
	ld	(dz_wp),hl
	ld	(dz_fs),hl
	ld	(dz_pr),hl
	ld	(dz_ip),hl
	ld	(dz_ie),hl
	ld	hl,(a_off)
	ld	(dz_ipos),hl
	ld	hl,(a_off+2)
	ld	(dz_ipos+2),hl
	ld	hl,(a_csz)
	ld	(dz_rem),hl
	ld	hl,(a_csz+2)
	ld	(dz_rem+2),hl
dz_blk:	call	dz_bit
	ld	(dz_fin),a
	ld	b,2
	call	dz_bits
	ld	a,l
	or	a
	jp	z,dz_sto
	cp	1
	jp	z,dz_fix
	cp	2
	jp	nz,dz_e4
; ---- dynamic block
	ld	b,5
	call	dz_bits
	ld	de,257
	add	hl,de
	ld	(dz_nl),hl
	ld	b,5
	call	dz_bits
	inc	hl
	ld	(dz_nd),hl
	ld	b,4
	call	dz_bits
	ld	de,4
	add	hl,de
	ld	(dz_nc),hl
	ld	hl,LENS
	ld	de,LENS+1
	ld	bc,18
	ld	(hl),0
	ldir
	ld	hl,0
	ld	(dz_i),hl
dd1:	ld	hl,(dz_i)
	ld	de,(dz_nc)
	or	a
	sbc	hl,de
	jr	nc,dd2
	ld	b,3
	call	dz_bits
	ld	a,l
	push	af
	ld	hl,(dz_i)
	ld	de,t_ord
	add	hl,de
	ld	e,(hl)
	ld	d,0
	ld	hl,LENS
	add	hl,de
	pop	af
	ld	(hl),a
	ld	hl,(dz_i)
	inc	hl
	ld	(dz_i),hl
	jr	dd1
dd2:	ld	hl,LENS
	ld	bc,19
	ld	de,TCL
	call	dz_cons
	ld	hl,0
	ld	(dz_i),hl
dl1:	ld	hl,(dz_nl)
	ld	de,(dz_nd)
	add	hl,de
	ld	de,(dz_i)
	or	a
	sbc	hl,de
	jp	z,dl9
	jp	c,dz_e4
	ld	hl,TCL
	call	dz_dec
	ld	a,l
	cp	16
	jr	nc,dl2
	ld	(dz_prev),a
	call	dl_put
	jr	dl1
dl2:	jr	nz,dl3
	ld	hl,(dz_i)
	ld	a,h
	or	l
	jp	z,dz_e4
	ld	b,2
	call	dz_bits
	ld	de,3
	add	hl,de
	ld	a,(dz_prev)
	jr	dl5
dl3:	cp	17
	jr	nz,dl4
	ld	b,3
	call	dz_bits
	ld	de,3
	add	hl,de
	xor	a
	jr	dl5
dl4:	ld	b,7
	call	dz_bits
	ld	de,11
	add	hl,de
	xor	a
dl5:	ld	(dz_prev),a
	ld	(dz_n),hl
dl6:	ld	a,(dz_prev)
	call	dl_put
	ld	hl,(dz_n)
	dec	hl
	ld	(dz_n),hl
	ld	a,h
	or	l
	jr	nz,dl6
	jr	dl1
dl9:	ld	hl,LENS
	ld	bc,(dz_nl)
	ld	de,TLIT
	call	dz_cons
	ld	hl,(dz_nl)
	ld	de,LENS
	add	hl,de
	ld	bc,(dz_nd)
	ld	de,TDST
	call	dz_cons
	jp	dz_codes
dl_put:	push	af
	ld	hl,(dz_i)
	ld	de,320
	or	a
	sbc	hl,de
	jp	nc,dz_e4
	ld	hl,(dz_i)
	ld	de,LENS
	add	hl,de
	pop	af
	ld	(hl),a
	ld	hl,(dz_i)
	inc	hl
	ld	(dz_i),hl
	ret
; ---- fixed block
dz_fix:	ld	hl,LENS
	ld	b,144
	ld	a,8
	call	dz_fill8
	ld	b,112
	ld	a,9
	call	dz_fill8
	ld	b,24
	ld	a,7
	call	dz_fill8
	ld	b,8
	ld	a,8
	call	dz_fill8
	ld	hl,LENS
	ld	bc,288
	ld	de,TLIT
	call	dz_cons
	ld	hl,LENS
	ld	b,30
	ld	a,5
	call	dz_fill8
	ld	hl,LENS
	ld	bc,30
	ld	de,TDST
	call	dz_cons
	jr	dz_codes
dz_fill8:
	ld	(hl),a
	inc	hl
	djnz	dz_fill8
	ret
; ---- stored block
dz_sto:	xor	a
	ld	(dz_bc),a
	call	dz_byte			; dz_byte uses HL: store LEN byte by byte
	ld	(dz_len),a
	call	dz_byte
	ld	(dz_len+1),a
	call	dz_byte
	call	dz_byte
ds1:	ld	hl,(dz_len)
	ld	a,h
	or	l
	jr	z,dz_nxt
	dec	hl
	ld	(dz_len),hl
	call	dz_byte
	call	dz_put
	jr	ds1
; ---- literal / length / distance codes
dz_codes:
dcl:	ld	hl,TLIT
	call	dz_dec
	ld	a,h
	or	a
	jr	nz,dcg
	ld	a,l
	call	dz_put
	jr	dcl
dcg:	ld	de,256
	or	a
	sbc	hl,de
	jr	z,dz_nxt
	dec	hl
	ld	a,h
	or	a
	jp	nz,dz_e4
	ld	a,l
	cp	29
	jp	nc,dz_e4
	ld	e,a
	ld	d,0
	ld	hl,t_lb
	add	hl,de
	add	hl,de
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	push	bc
	ld	hl,t_le
	add	hl,de
	ld	b,(hl)
	call	dz_bits
	pop	de
	add	hl,de
	ld	(dz_len),hl
	ld	hl,TDST
	call	dz_dec
	ld	a,l
	cp	30
	jp	nc,dz_e4
	ld	e,a
	ld	d,0
	ld	hl,t_db
	add	hl,de
	add	hl,de
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	push	bc
	ld	hl,t_de
	add	hl,de
	ld	b,(hl)
	call	dz_bits
	pop	de
	add	hl,de
	ld	(dz_dst),hl
	call	dz_cpy
	jr	dcl
dz_nxt:	ld	a,(dz_fin)
	or	a
	jp	z,dz_blk
	call	dz_flush
	xor	a
	ld	(a_res),a
	jp	ar_gback
dz_e3:	ld	a,3
	jr	dz_ex
dz_e4:	ld	a,4
	jr	dz_ex
dz_e5:	ld	a,5
dz_ex:	ld	(a_res),a
	jp	ar_gback

; ---------------------------------------------------------------- output: VRAM window 38000h (32 KB ring) + RAM staging buffer W (2 KB)
dz_put:	ld	hl,(dz_fs)
	ld	de,W
	add	hl,de
	ld	(hl),a
	push	af
	ld	hl,(dz_wp)
	ld	de,8000h
	add	hl,de
	ld	c,3
	di
	call	vwr
	pop	af
	out	(98h),a
	ei
	ld	hl,(dz_wp)
	inc	hl
	ld	a,h
	and	7Fh
	ld	h,a
	ld	(dz_wp),hl
	ld	hl,(dz_pr)
	ld	a,h
	cp	80h
	jr	nc,dp1
	inc	hl
	ld	(dz_pr),hl
dp1:	ld	hl,(dz_fs)
	inc	hl
	ld	(dz_fs),hl
	ld	a,h
	cp	8
	ret	c
dz_flush:
	ld	hl,(dz_fs)
	ld	a,h
	or	l
	ret	z
	ld	c,l
	ld	b,h
	ld	hl,W
	ld	de,a_crc
	ld	a,(a_fmt)
	call	crcu
	ld	hl,(dz_fs)
	ld	de,W
	ld	a,(a_oh)
	ld	b,a
	ld	c,F_WRITE
	call	BDOS
	or	a
	jp	nz,dz_e3
	ld	hl,0
	ld	(dz_fs),hl
	ret
; copy (dz_len) bytes from distance (dz_dst) back
dz_cpy:	ld	hl,(dz_dst)
	ld	a,h
	or	l
	jp	z,dz_e4
	ld	hl,(dz_pr)
	ld	de,(dz_dst)
	or	a
	sbc	hl,de
	jp	c,dz_e4
dc1:	ld	hl,(dz_wp)
	ld	de,(dz_dst)
	or	a
	sbc	hl,de
	ld	a,h
	and	7Fh
	or	80h
	ld	h,a
	ld	c,3
	di
	call	vrd
	in	a,(98h)
	ei
	call	dz_put
	ld	hl,(dz_len)
	dec	hl
	ld	(dz_len),hl
	ld	a,h
	or	l
	jr	nz,dc1
	ret

; ---------------------------------------------------------------- input
dz_bit:	ld	a,(dz_bc)
	or	a
	jr	nz,dbt1
	call	dz_byte
	ld	(dz_bb),a
	ld	a,8
dbt1:	dec	a
	ld	(dz_bc),a
	ld	a,(dz_bb)
	ld	c,a
	rrca
	and	7Fh
	ld	(dz_bb),a
	ld	a,c
	and	1
	ret
; B bits -> HL (LSB first)
dz_bits:
	ld	hl,0
	ld	de,1
	ld	a,b
	or	a
	ret	z
dbs1:	push	bc
	push	hl
	push	de
	call	dz_bit
	pop	de
	pop	hl
	pop	bc
	or	a
	jr	z,dbs2
	add	hl,de
dbs2:	sla	e
	rl	d
	djnz	dbs1
	ret
dz_byte:
	ld	hl,(dz_ip)
	ld	de,(dz_ie)
	or	a
	sbc	hl,de
	jr	c,dby1
	call	dz_fill
dby1:	ld	hl,(dz_ip)
	ld	a,(hl)
	inc	hl
	ld	(dz_ip),hl
	ret
dz_fill:
	ld	hl,(dz_rem)
	ld	de,(dz_rem+2)
	ld	a,h
	or	l
	or	d
	or	e
	jp	z,dz_e4
	ld	bc,512
	ld	a,d
	or	e
	jr	nz,df1
	push	hl
	or	a
	sbc	hl,bc
	pop	hl
	jr	nc,df1
	ld	b,h
	ld	c,l
df1:	push	bc
	ld	hl,(dz_ipos)
	ld	de,(dz_ipos+2)
	ld	a,(a_h)
	ld	b,a
	xor	a
	ld	c,F_SEEK
	call	BDOS
	pop	hl
	push	hl
	ld	a,(a_h)
	ld	b,a
	ld	de,IB
	ld	c,F_READ
	call	BDOS
	pop	bc
	ld	hl,(dz_ipos)
	add	hl,bc
	ld	(dz_ipos),hl
	jr	nc,df2
	ld	hl,(dz_ipos+2)
	inc	hl
	ld	(dz_ipos+2),hl
df2:	ld	hl,(dz_rem)
	or	a
	sbc	hl,bc
	ld	(dz_rem),hl
	jr	nc,df3
	ld	hl,(dz_rem+2)
	dec	hl
	ld	(dz_rem+2),hl
df3:	ld	hl,IB
	ld	(dz_ip),hl
	add	hl,bc
	ld	(dz_ie),hl
	ret

; ---------------------------------------------------------------- Huffman tables
; HL = lengths (bytes), BC = count, DE = table (16 counts, then the symbols)
dz_cons:
	ld	(dz_src),hl
	ld	(dz_n),bc
	ld	(dz_tb),de
	ex	de,hl
	ld	d,h
	ld	e,l
	inc	de
	ld	(hl),0
	ld	bc,31
	ldir
	ld	hl,(dz_src)
	ld	bc,(dz_n)
dk1:	ld	a,b
	or	c
	jr	z,dk2
	ld	a,(hl)
	inc	hl
	push	hl
	ld	e,a
	ld	d,0
	ld	hl,(dz_tb)
	add	hl,de
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	de
	ld	(hl),d
	dec	hl
	ld	(hl),e
	pop	hl
	dec	bc
	jr	dk1
dk2:	ld	hl,OFFS
	xor	a
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	ld	ix,(dz_tb)
	inc	ix
	inc	ix
	ld	hl,OFFS+2
	ld	b,14
dk3:	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	push	hl
	ld	l,(ix+0)
	ld	h,(ix+1)
	add	hl,de
	ex	de,hl
	pop	hl
	inc	hl
	ld	(hl),e
	inc	hl
	ld	(hl),d
	dec	hl
	inc	ix
	inc	ix
	djnz	dk3
	ld	hl,0
	ld	(dz_i),hl
dk5:	ld	hl,(dz_i)
	ld	de,(dz_n)
	or	a
	sbc	hl,de
	ret	nc
	ld	hl,(dz_src)
	ld	de,(dz_i)
	add	hl,de
	ld	a,(hl)
	or	a
	jr	z,dk6
	ld	e,a
	ld	d,0
	ld	hl,OFFS
	add	hl,de
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	push	de
	inc	de
	ld	(hl),d
	dec	hl
	ld	(hl),e
	pop	hl
	add	hl,hl
	ld	de,(dz_tb)
	add	hl,de
	ld	de,32
	add	hl,de
	ld	de,(dz_i)
	ld	(hl),e
	inc	hl
	ld	(hl),d
dk6:	ld	hl,(dz_i)
	inc	hl
	ld	(dz_i),hl
	jr	dk5
; HL = table -> HL = decoded symbol
dz_dec:	ld	(dz_tb),hl
	ld	hl,0
	ld	(dz_cd),hl
	ld	(dz_fi),hl
	ld	(dz_ix),hl
	ld	a,1
	ld	(dz_ln),a
dd_1:	call	dz_bit
	ld	hl,(dz_cd)
	or	l
	ld	l,a
	ld	(dz_cd),hl
	ld	a,(dz_ln)
	ld	e,a
	ld	d,0
	ld	hl,(dz_tb)
	add	hl,de
	add	hl,de
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	ld	hl,(dz_cd)
	ld	de,(dz_fi)
	or	a
	sbc	hl,de
	push	hl
	or	a
	sbc	hl,bc
	pop	hl
	jr	c,dd_f
	ld	hl,(dz_ix)
	add	hl,bc
	ld	(dz_ix),hl
	ld	hl,(dz_fi)
	add	hl,bc
	add	hl,hl
	ld	(dz_fi),hl
	ld	hl,(dz_cd)
	add	hl,hl
	ld	(dz_cd),hl
	ld	a,(dz_ln)
	inc	a
	ld	(dz_ln),a
	cp	16
	jr	c,dd_1
	jp	dz_e4
dd_f:	ld	de,(dz_ix)
	add	hl,de
	add	hl,hl
	ld	de,(dz_tb)
	add	hl,de
	ld	de,32
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ex	de,hl
	ret

t_ord:	db	16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15
t_lb:	dw	3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258
t_le:	db	0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0
t_db:	dw	1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577
t_de:	db	0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13
