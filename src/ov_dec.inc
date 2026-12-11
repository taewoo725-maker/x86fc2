; ================================================================ slot 7: decoders: LZH lh5 (dl_run), ARJ 1-3 (da_run), PMarc pm2 (dp_run)
	include	"arcdef.inc"
; ================================================================ slot 8: LZH -lh5- and ARJ methods 1..3 (same bit-stream scheme: blocks of
; a static Huffman code, MSB first, LZ77 with a window), 32 KB window in VRAM 38000h.
; Input: a_off (packed data position), a_csz (packed size), a_osz (unpacked size), output handle a_oh.
; Entries: dl_run (lh5: 14 distance codes, 4 bit header), da_run (ARJ: 17 distance codes, 5 bit header).
; The CRC is not checked.
	include	"lhdef.inc"

dl_run:	ld	a,14
	ld	(lh_np),a
	ld	a,4
	ld	(lh_pb),a
	jr	lh_go
da_run:	ld	a,(a_meth)
	cp	5
	jp	z,lh_e5
	ld	a,17
	ld	(lh_np),a
	ld	a,5
	ld	(lh_pb),a
lh_go:	ld	a,7Fh
	ld	(lh_wm),a
	xor	a
	ld	(a_res),a
	ld	(lh_bc),a
	ld	hl,0
	ld	(lh_wp),hl
	ld	(lh_fs),hl
	ld	(lh_pr),hl
	ld	(lh_ip),hl
	ld	(lh_ie),hl
	ld	(lh_bs),hl
	ld	hl,(a_off)
	ld	(lh_ipos),hl
	ld	hl,(a_off+2)
	ld	(lh_ipos+2),hl
	ld	hl,(a_csz)
	ld	(lh_rem),hl
	ld	hl,(a_csz+2)
	ld	(lh_rem+2),hl
	ld	hl,(a_osz)
	ld	(lh_orem),hl
	ld	hl,(a_osz+2)
	ld	(lh_orem+2),hl
	ld	a,(lh_np)
	or	a
	call	z,pm_ini
lh_main:
	ld	hl,(lh_orem)
	ld	de,(lh_orem+2)
	ld	a,h
	or	l
	or	d
	or	e
	jp	z,lh_done
	ld	a,(lh_np)
	or	a
	jp	z,pm_step
	ld	hl,(lh_bs)
	ld	a,h
	or	l
	jr	nz,lm1
; ---- new block: size, temp table, c table, p table
	ld	b,16
	call	lh_bits
	ld	(lh_bs),hl
	ld	hl,TL
	ld	de,19
	ld	b,5
	ld	c,3
	call	lh_rpt
	call	lh_rcl
	ld	hl,QT
	ld	a,(lh_np)
	ld	e,a
	ld	d,0
	ld	a,(lh_pb)
	ld	b,a
	ld	c,0FFh
	call	lh_rpt
lm1:	ld	hl,(lh_bs)
	dec	hl
	ld	(lh_bs),hl
	ld	hl,CT
	call	lh_dec
	ld	a,h
	or	a
	jr	nz,lm2
	ld	a,l
	call	lh_put
	call	lh_dorem
	jp	lh_main
lm2:	ld	de,253
	or	a
	sbc	hl,de
	ld	(lh_len),hl
	ld	hl,QT
	call	lh_dec
	ld	a,l
	or	a
	jr	z,lm4
	dec	a
	ld	b,a
	push	bc
	call	lh_bits
	pop	bc
	ld	de,1
	ld	a,b
	or	a
	jr	z,lm3
lm5:	sla	e
	rl	d
	djnz	lm5
lm3:	add	hl,de
lm4:	inc	hl
	ld	(lh_dst),hl
	call	lh_cpy
	jp	lh_main
lh_done:
	call	lh_flush
	xor	a
	ld	(a_res),a
	jp	ar_gback
lh_e3:	ld	a,3
	jr	lh_ex
lh_e4:	ld	a,4
	jr	lh_ex
lh_e5:	ld	a,5
lh_ex:	ld	(a_res),a
	jp	ar_gback

; ---------------------------------------------------------------- tables from the stream
; HL = table, DE = number of symbols, B = bits of the count, C = index after which a 2 bit zero run follows (FFh = none)
lh_rpt:	ld	(lh_tb),hl
	ld	(lh_nn),de
	ld	a,c
	ld	(lh_isp),a
	ld	a,b
	ld	(lh_nb),a
	call	lh_bits
	ld	a,l
	or	a
	jr	nz,rp1
	ld	a,(lh_nb)
	ld	b,a
	call	lh_bits
	jp	lh_const
rp1:	ld	(lh_n),a
	call	lh_zl
	xor	a
	ld	(lh_i),a
rp2:	ld	a,(lh_i)
	ld	hl,lh_n
	cp	(hl)
	jr	nc,rp9
	ld	b,3
	call	lh_bits
	ld	a,l
	cp	7
	jr	nz,rp4
rp3:	push	af
	call	lh_bit
	ld	c,a
	pop	af
	bit	0,c
	jr	z,rp4
	inc	a
	jr	rp3
rp4:	ld	c,a
	ld	hl,LLENS
	ld	a,(lh_i)
	ld	e,a
	ld	d,0
	add	hl,de
	ld	(hl),c
	inc	a
	ld	(lh_i),a
	ld	hl,lh_isp
	cp	(hl)
	jr	nz,rp2
	ld	b,2
	call	lh_bits
	ld	a,(lh_i)
	add	a,l
	ld	(lh_i),a
	jr	rp2
rp9:	ld	hl,LLENS
	ld	bc,(lh_nn)
	ld	de,(lh_tb)
	jp	lh_cons
; the c table (up to 510 symbols), lengths are sent through the temp table TL
lh_rcl:	ld	b,9
	call	lh_bits
	ld	a,h
	or	l
	jr	nz,rc0
	ld	hl,CT
	ld	(lh_tb),hl
	ld	b,9
	call	lh_bits
	jp	lh_const
rc0:	ld	(lh_n),hl
	call	lh_zl
	ld	hl,0
	ld	(lh_i),hl
rc1:	ld	hl,(lh_i)
	ld	de,(lh_n)
	or	a
	sbc	hl,de
	jp	nc,rc9
	ld	hl,TL
	call	lh_dec
	ld	a,l
	cp	3
	jr	nc,rc5
	or	a
	jr	nz,rc2
	ld	hl,1
	jr	rc4
rc2:	cp	1
	jr	nz,rc3
	ld	b,4
	call	lh_bits
	ld	de,3
	add	hl,de
	jr	rc4
rc3:	ld	b,9
	call	lh_bits
	ld	de,20
	add	hl,de
rc4:	ld	de,(lh_i)
	add	hl,de
	ld	(lh_i),hl
	jr	rc1
rc5:	sub	2
	ld	c,a
	ld	hl,(lh_i)
	ld	de,LLENS
	add	hl,de
	ld	(hl),c
	ld	hl,(lh_i)
	inc	hl
	ld	(lh_i),hl
	jr	rc1
rc9:	ld	hl,LLENS
	ld	bc,510
	ld	de,CT
	jp	lh_cons
lh_zl:	ld	hl,LLENS
	ld	de,LLENS+1
	ld	bc,511
	ld	(hl),0
	ldir
	ret
; table (lh_tb) with only one symbol HL (code of 0 bits): count[0] = FFFFh
lh_const:
	ex	de,hl
	ld	hl,(lh_tb)
	ld	(hl),0FFh
	inc	hl
	ld	(hl),0FFh
	ld	bc,33
	add	hl,bc
	ld	(hl),e
	inc	hl
	ld	(hl),d
	ret

; ---------------------------------------------------------------- Huffman tables (17 count words, then the symbols)
; HL = lengths (bytes), BC = count, DE = table
lh_cons:
	ld	(lh_src),hl
	ld	(lh_n),bc
	ld	(lh_tb),de
	ex	de,hl
	ld	d,h
	ld	e,l
	inc	de
	ld	(hl),0
	ld	bc,33
	ldir
	ld	hl,(lh_src)
	ld	bc,(lh_n)
k1:	ld	a,b
	or	c
	jr	z,k2
	ld	a,(hl)
	inc	hl
	push	hl
	ld	e,a
	ld	d,0
	ld	hl,(lh_tb)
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
	jr	k1
k2:	ld	hl,LOFFS
	ld	de,LOFFS+1
	ld	bc,33
	ld	(hl),0
	ldir
	ld	ix,(lh_tb)
	inc	ix
	inc	ix
	ld	hl,LOFFS+2
	ld	b,15
k3:	ld	e,(hl)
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
	djnz	k3
	ld	hl,0
	ld	(lh_i),hl
k5:	ld	hl,(lh_i)
	ld	de,(lh_n)
	or	a
	sbc	hl,de
	ret	nc
	ld	hl,(lh_src)
	ld	de,(lh_i)
	add	hl,de
	ld	a,(hl)
	or	a
	jr	z,k6
	ld	e,a
	ld	d,0
	ld	hl,LOFFS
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
	ld	de,(lh_tb)
	add	hl,de
	ld	de,34
	add	hl,de
	ld	de,(lh_i)
	ld	(hl),e
	inc	hl
	ld	(hl),d
k6:	ld	hl,(lh_i)
	inc	hl
	ld	(lh_i),hl
	jr	k5
; HL = table -> HL = decoded symbol
lh_dec:	ld	(lh_tb),hl
	ld	a,(hl)
	inc	hl
	and	(hl)
	cp	0FFh
	jr	nz,dd0
	ld	hl,(lh_tb)
	ld	de,34
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ex	de,hl
	ret
dd0:	ld	hl,0
	ld	(lh_cd),hl
	ld	(lh_fi),hl
	ld	(lh_ix),hl
	ld	a,1
	ld	(lh_ln),a
ldd1:	call	lh_bit
	ld	hl,(lh_cd)
	or	l
	ld	l,a
	ld	(lh_cd),hl
	ld	a,(lh_ln)
	ld	e,a
	ld	d,0
	ld	hl,(lh_tb)
	add	hl,de
	add	hl,de
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	ld	hl,(lh_cd)
	ld	de,(lh_fi)
	or	a
	sbc	hl,de
	push	hl
	or	a
	sbc	hl,bc
	pop	hl
	jr	c,ddf
	ld	hl,(lh_ix)
	add	hl,bc
	ld	(lh_ix),hl
	ld	hl,(lh_fi)
	add	hl,bc
	add	hl,hl
	ld	(lh_fi),hl
	ld	hl,(lh_cd)
	add	hl,hl
	ld	(lh_cd),hl
	ld	a,(lh_ln)
	inc	a
	ld	(lh_ln),a
	cp	17
	jr	c,ldd1
	jp	lh_e4
ddf:	ld	de,(lh_ix)
	add	hl,de
	add	hl,hl
	ld	de,(lh_tb)
	add	hl,de
	ld	de,34
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ex	de,hl
	ret

	include	"lhio.inc"

; ---------------------------------------------------------------- PMarc -pm2- (entry dp_run; lh_np = 0 marks it): 8 KB ring in the window,
; byte history list (prev / next tables), two small Huffman trees rebuilt every 1 / 2 / 4 KB (same MSB first bit reader as lh5).
PMP	equ	(CT+255) and 0FF00h	; prev[256], next[256] at PMN (page aligned), code tree (65), offset tree (17)
PMN	equ	PMP+256
PMT	equ	PMN+256
PMO	equ	PMT+65
pm_hd	equ	LDV+51
pm_rm	equ	LDV+52
pm_st	equ	LDV+54
pm_ot	equ	LDV+55
pm_tb	equ	LDV+56
pm_tl	equ	LDV+58
pm_nn	equ	LDV+59
pm_nx	equ	LDV+60
pm_al	equ	LDV+61
pm_cl	equ	LDV+62
pm_mn	equ	LDV+63
pm_lb	equ	LDV+64
pm_i	equ	LDV+65
pm_p	equ	LDV+66
pm_cd	equ	LDV+68
dp_run:	ld	a,(a_meth)
	cp	5
	jr	nz,dq1
	ld	a,11
dq1:	sub	7
	ld	(pm_md),a
	xor	a
	ld	(lh_np),a
	jp	lh_go
pm_ini:	ld	a,(pm_md)
	cp	2
	jr	c,pi_0
	cp	4
	ret	z
	jp	lz_ini
pi_0:	or	a
	jr	nz,pi_h
	ld	hl,0E000h		; the last 8 KB of the window = spaces
	ld	c,3
	di
	call	vwr
	ld	bc,2000h
pi1:	ld	a,20h
	out	(98h),a
	dec	bc
	ld	a,b
	or	c
	jr	nz,pi1
	ei
	ld	hl,2000h
	ld	(lh_pr),hl
pi_h:	ld	h,PMP/256
	ld	d,PMN/256
	xor	a
pi2:	ld	l,a
	ld	e,a
	inc	a
	ld	(hl),a			; prev[i] = i + 1
	dec	a
	dec	a
	ld	(de),a			; next[i] = i - 1
	inc	a
	inc	a
	jr	nz,pi2
	ld	hl,pm_fx
	ld	b,5
pi3:	ld	a,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	push	hl
	ld	h,PMP/256
	ld	l,a
	ld	(hl),c			; prev[i] = v
	ld	h,PMN/256
	ld	l,c
	ld	(hl),a			; next[v] = i
	pop	hl
	djnz	pi3
	ld	a,20h
	ld	(pm_hd),a
	ld	a,(pm_md)
	or	a
	jp	nz,p1_hd
	ld	hl,PMT
	ld	de,PMT+1
	ld	bc,81
	ld	(hl),80h
	ldir
	xor	a
	ld	(pm_st),a
	call	lh_bit			; the first bit is dropped
	jp	pm_rb
pm_fx:	db	7Fh,00h,1Fh,0A0h,0DFh,80h,9Fh,0E0h,0FFh,20h
; ---- one symbol
pm_step:
	ld	a,(pm_md)
	or	a
	jr	z,ps_2
	dec	a
	jp	z,p1_step
	dec	a
	jp	z,lz5_step
	dec	a
	jp	z,lzs_step
	jp	a4_step
ps_2:
	ld	hl,PMT
	call	pm_rd
	cp	8
	jr	nc,ps_cp
	ld	e,a
	ld	d,0
	ld	hl,pm_hb
	add	hl,de
	ld	b,(hl)
	push	de
	call	lh_bits
	pop	de
	ld	a,l
	ld	hl,pm_ho
	add	hl,de
	add	a,(hl)
	call	pm_fh
	call	lh_out
	jp	lh_main
ps_cp:	sub	8
	ld	(pm_cd),a
	cp	15
	jr	nc,pc1
	add	a,2
	ld	l,a
	ld	h,0
	jr	pc3
pc1:	sub	15
	cp	6
	jp	nc,lh_e4
	ld	e,a
	ld	d,0
	ld	hl,pm_cb
	add	hl,de
	ld	b,(hl)
	push	de
	call	lh_bits
	pop	de
	ld	bc,pm_co
	ex	de,hl
	add	hl,bc
	ld	c,(hl)
	ld	b,0
	ex	de,hl
	add	hl,bc
	ld	bc,17
	add	hl,bc
pc3:	ld	(lh_len),hl
	ld	a,(pm_cd)
	ld	hl,0
	ld	b,6
	or	a
	jr	z,pc5
	cp	20
	jr	nc,pc7
	ld	hl,PMO
	call	pm_rd
	ld	hl,0
	ld	b,6
	or	a
	jr	z,pc5
	add	a,5
	ld	b,a
	ld	hl,1
pc4:	add	hl,hl
	dec	a
	jr	nz,pc4
pc5:	push	hl
	call	lh_bits
	pop	de
	add	hl,de
pc7:	inc	hl
	ld	(lh_dst),hl
	call	lh_cpy
	jp	lh_main
pm_hb:	db	3,3,4,5,5,5,6,6
pm_ho:	db	0,8,16,32,64,96,128,192
pm_cb:	db	3,3,5,6,7,0
pm_co:	db	0,8,16,48,112,239
pm_rt:	db	4,4,8,16
; ---- output hook (A = byte), used for every byte of the window
lh_out:	push	af
	call	lh_put
	call	lh_dorem
	pop	bc
	ld	a,(lh_np)
	or	a
	ret	nz
	call	pm_oz
	ret	z
	ld	a,b
	call	pm_uh
	ld	a,(pm_md)
	or	a
	ret	nz
	ld	hl,(pm_rm)
	dec	hl
	ld	(pm_rm),hl
	ld	a,h
	or	l
	ret	nz
; ---- tree rebuild after 1 / 1 / 2 / 4 KB, then every 4 KB
pm_rb:	ld	a,(pm_st)
	cp	3
	jr	nc,rb4
	or	a
	jr	nz,rb1
	call	pm_rct
rb1:	ld	a,(pm_st)
	add	a,5
	ld	b,a
	call	pm_rot
	jr	rb7
rb4:	call	lh_bit
	or	a
	jr	z,rb5
	call	pm_rct
	ld	b,8
	call	pm_rot
	jr	rb7
rb5:	ld	a,(pm_st)
	cp	3
	jr	nz,rb7
	ld	b,8
	call	pm_rot
rb7:	ld	a,(pm_st)
	cp	4
	jr	z,rb8
	inc	a
	ld	(pm_st),a
rb8:	dec	a
	ld	e,a
	ld	d,0
	ld	hl,pm_rt
	add	hl,de
	ld	a,(hl)
	ld	h,a
	ld	l,0
	ld	(pm_rm),hl
	ret
; code tree : 5 bit count, 3 bit minimum length, 3 bit width, lengths
pm_rct:	ld	b,5
	call	lh_bits
	ld	a,l
	cp	30
	jp	nc,lh_e4
	ld	(pm_nn),a
	ld	b,3
	call	lh_bits
	ld	a,l
	ld	(pm_mn),a
	ld	a,(pm_nn)
	cp	10
	jr	c,qc1
	cp	29
	jr	nz,qc2
	ld	a,(pm_mn)
	or	a
	jr	z,qc1
qc2:	ld	a,1
	jr	qc3
qc1:	xor	a
qc3:	ld	(pm_ot),a
	ld	a,(pm_mn)
	or	a
	jr	nz,qc4
	ld	a,(pm_nn)
	dec	a
	or	80h
	ld	(PMT),a
	ret
qc4:	ld	b,3
	call	lh_bits
	ld	a,l
	ld	(pm_lb),a
	call	pm_rl
	ld	hl,PMT
	ld	a,65
	jr	pm_bt
; offset tree : B lengths of 3 bits (only when the code tree asked for it)
pm_rot:	ld	a,(pm_ot)
	or	a
	ret	z
	ld	a,b
	ld	(pm_nn),a
	ld	a,3
	ld	(pm_lb),a
	ld	a,1
	ld	(pm_mn),a
	call	pm_rl
	ld	hl,LLENS
	ld	a,(pm_nn)
	ld	b,a
	ld	c,0
	ld	d,0
	ld	e,0
ro1:	ld	a,(hl)
	inc	hl
	or	a
	jr	z,ro2
	inc	c
	ld	d,e
ro2:	inc	e
	djnz	ro1
	ld	a,c
	cp	1
	jr	nz,ro3
	ld	a,d
	or	80h
	ld	(PMO),a
	ret
ro3:	ld	hl,PMO
	ld	a,17
	jr	pm_bt
; (pm_nn) lengths of (pm_lb) bits : 0 = unused, else (pm_mn) + value - 1  -> LLENS
pm_rl:	ld	hl,LLENS
	ld	(pm_p),hl
	ld	a,(pm_nn)
	ld	(pm_i),a
rl1:	ld	a,(pm_i)
	or	a
	ret	z
	dec	a
	ld	(pm_i),a
	ld	a,(pm_lb)
	ld	b,a
	call	lh_bits
	ld	a,l
	or	a
	jr	z,rl2
	ld	hl,pm_mn
	add	a,(hl)
	dec	a
rl2:	ld	hl,(pm_p)
	ld	(hl),a
	inc	hl
	ld	(pm_p),hl
	jr	rl1
; build a tree : HL = tree, A = its size, (pm_nn) lengths in LLENS
pm_bt:	ld	(pm_tb),hl
	ld	(pm_tl),a
	xor	a
	ld	(pm_nx),a
	ld	(pm_cl),a
	inc	a
	ld	(pm_al),a
bt1:	ld	a,(pm_al)
	ld	c,a
	ld	a,(pm_nx)
	ld	b,a
	ld	a,c
	sub	b
	add	a,a
	add	a,c
	ld	hl,pm_tl
	cp	(hl)
	jr	z,bt2
	jr	nc,bt4
bt2:	ld	a,(pm_nx)
	cp	c
	jr	nc,bt4
	ld	e,a
	ld	d,0
	ld	hl,(pm_tb)
	add	hl,de
	ld	a,(pm_al)
	ld	(hl),a
	add	a,2
	ld	(pm_al),a
	ld	hl,pm_nx
	inc	(hl)
	jr	bt2
bt4:	ld	hl,pm_cl
	inc	(hl)
	ld	e,(hl)
	ld	hl,LLENS
	ld	a,(pm_nn)
	ld	b,a
	ld	c,0
	ld	d,0
bt5:	ld	a,(hl)
	inc	hl
	cp	e
	jr	z,bt7
	jr	c,bt6
	ld	d,1
bt6:	inc	c
	djnz	bt5
	ld	a,d
	or	a
	jr	nz,bt1
	ret
bt7:	push	hl
	ld	a,(pm_nx)
	ld	hl,pm_al
	cp	(hl)
	jr	nc,bt8
	ld	hl,pm_nx
	inc	(hl)
	jr	bt9
bt8:	xor	a
bt9:	ld	hl,(pm_tb)
	add	a,l
	ld	l,a
	jr	nc,bta
	inc	h
bta:	ld	a,c
	or	80h
	ld	(hl),a
	pop	hl
	jr	bt6
; read a code from the tree at HL -> A
pm_rd:	ld	(pm_tb),hl
	ld	a,(hl)
pr1:	bit	7,a
	jr	nz,pr9
	push	af
	call	lh_bit
	pop	bc
	add	a,b
	ld	hl,(pm_tb)
	ld	e,a
	ld	d,0
	add	hl,de
	ld	a,(hl)
	jr	pr1
pr9:	and	7Fh
	ret
; A = distance in the byte history -> A = the byte
pm_fh:	ld	b,a
	ld	a,(pm_hd)
	ld	e,a
	ld	h,PMP/256
	ld	a,b
	cp	128
	jr	c,fh1
	neg
	ld	b,a
	ld	h,PMN/256
fh1:	ld	a,b
	or	a
	jr	z,fh9
fh2:	ld	l,e
	ld	e,(hl)
	djnz	fh2
fh9:	ld	a,e
	ret
; A = byte -> move it to the head of the history list
pm_uh:	ld	c,a
	ld	a,(pm_hd)
	cp	c
	ret	z
	ld	e,a
	ld	h,PMN/256
	ld	l,c
	ld	d,(hl)
	ld	h,PMP/256
	ld	b,(hl)
	ld	l,d
	ld	(hl),b
	ld	h,PMN/256
	ld	l,b
	ld	(hl),d
	ld	l,e
	ld	a,(hl)
	ld	l,c
	ld	(hl),a
	ld	d,a
	ld	h,PMP/256
	ld	(hl),e
	ld	l,d
	ld	(hl),c
	ld	h,PMN/256
	ld	l,e
	ld	(hl),c
	ld	a,c
	ld	(pm_hd),a
	ret

; ---------------------------------------------------------------- PMarc -pm1- (dp_run with pm_md = 1): command bit: 0 = copy, 1 = block of bytes (+ copy)
pm_md	equ	LDV+70
pm_bd	equ	LDV+71
pm_x	equ	LDV+73
pm_y	equ	LDV+74
pm_rg	equ	LDV+75
pm_ct	equ	LDV+76
p1_step:
	call	lh_bit
	or	a
	jr	nz,p1_blk
	call	p1_cmd
	jp	lh_main
p1_blk:	call	p1_bc
	ld	(pm_y),a
	ld	(pm_x),a
pb1:	call	pm_oz
	jp	z,lh_main
	call	p1_ix
	ld	bc,P1B
	call	p1_t3
	call	p1_vl
	ld	a,l
	call	pm_fh
	call	lh_out
	ld	hl,pm_x
	dec	(hl)
	jr	nz,pb1
	ld	a,(pm_y)
	cp	216
	jp	z,lh_main
	call	p1_cmd
	jp	lh_main
; copy command
p1_cmd:	call	p1_rt
	ld	(pm_rg),a
	cp	2
	ld	a,2
	jr	c,pc_1
	call	p1_cc
pc_1:	ld	(pm_ct),a
	ld	ix,P1R
	ld	b,9
	ld	hl,(lh_pr)
	ld	a,(pm_rg)
	ld	c,a
rd1:	ld	a,c
	cp	(ix+0)
	jr	nz,rd3
	ld	a,h
	cp	(ix+1)
	jr	c,rd2
	jr	nz,rd3
	ld	a,l
	cp	(ix+2)
	jr	nc,rd3
rd2:	ld	a,(ix+3)
	ld	(pm_rg),a
	jr	rd9
rd3:	ld	de,4
	add	ix,de
	djnz	rd1
rd9:	ld	a,(pm_rg)
	ld	bc,P1C
	call	p1_t3
	call	p1_vl
	inc	hl
	ld	(lh_dst),hl
	ld	a,(pm_ct)
	ld	l,a
	ld	h,0
	ld	(lh_len),hl
	jp	lh_cpy
; HL = BC + 3 * A
p1_t3:	ld	e,a
	ld	d,0
	ld	h,d
	ld	l,e
	add	hl,hl
	add	hl,de
	add	hl,bc
	ret
; HL -> (offset word, bits) : HL = offset + that many bits
p1_vl:	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	b,(hl)
	push	de
	call	lh_bits
	pop	de
	add	hl,de
	ret
; B bits + C -> A
p1_rv:	push	bc
	call	lh_bits
	pop	bc
	ld	a,l
	add	a,c
	ret
; one bit once the output has reached DE bytes, else C
p1_ba:	ld	hl,(lh_pr)
	or	a
	sbc	hl,de
	ld	a,c
	ret	c
	jp	lh_bit
; kind of copy 0..5
p1_rt:	call	lh_bit
	or	a
	jr	nz,rt1
	ld	de,576
	ld	c,0
	call	p1_ba
	or	a
	ld	a,4
	ret	nz
	ld	de,64
	ld	c,0
	jp	p1_ba
rt1:	ld	de,64
	ld	c,1
	call	p1_ba
	or	a
	ld	a,3
	ret	z
	ld	de,2624
	ld	c,1
	call	p1_ba
	or	a
	ld	a,2
	ret	nz
	ld	a,5
	ret
; number of bytes of a copy -> A
p1_cc:	ld	b,2
	call	lh_bits
	ld	a,l
	cp	3
	jr	nc,cc1
	add	a,3
	ret
cc1:	ld	b,3
	call	lh_bits
	ld	a,l
	cp	5
	jr	nc,cc2
	add	a,6
	ret
cc2:	ld	bc,020Bh
	jp	z,p1_rv
	cp	6
	ld	bc,030Fh
	jp	z,p1_rv
	ld	b,6
	call	lh_bits
	ld	a,l
	cp	62
	jr	nc,cc3
	add	a,23
	ret
cc3:	ld	bc,0555h
	jp	z,p1_rv
	ld	bc,0775h
	jp	p1_rv
; length of a block of bytes -> A
p1_bc:	ld	b,2
	call	lh_bits
	ld	a,l
	cp	3
	jr	nc,bc1
	inc	a
	ret
bc1:	ld	b,3
	call	lh_bits
	ld	a,l
	cp	7
	jr	nc,bc2
	add	a,4
	ret
bc2:	ld	b,4
	call	lh_bits
	ld	a,l
	cp	14
	jr	nc,bc3
	add	a,11
	ret
bc3:	ld	bc,0619h
	jp	z,p1_rv
	ld	bc,0759h
	jp	p1_rv
; index into the byte table, walked down the small tree chosen by the 5 bit header -> A
p1_ix:	ld	hl,(pm_bd)
	ld	a,(hl)
	or	a
	ret	z
pl1:	ld	(pm_tb),hl
	call	lh_bit
	ld	hl,(pm_tb)
	ld	b,(hl)
	or	a
	ld	a,b
	jr	nz,pl2
	rrca
	rrca
	rrca
	rrca
pl2:	and	0Fh
	cp	10
	jr	nc,pl3
	ld	e,a
	ld	d,0
	add	hl,de
	jr	pl1
pl3:	sub	10
	ret
; the 5 bit header
p1_hd:	ld	b,5
	call	lh_bits
	ld	e,l
	ld	d,0
	ld	h,d
	add	hl,hl
	add	hl,hl
	add	hl,de
	ld	de,P1T
	add	hl,de
	ld	(pm_bd),hl
	ret
; Z = the output is complete
pm_oz:	ld	hl,(lh_orem)
	ld	de,(lh_orem+2)
	ld	a,h
	or	l
	or	d
	or	e
	ret
; the input beyond the packed data reads as zeros (pm1 depends on it); the other decoders stop
lh_eof:	ld	a,(lh_np)
	or	a
	jp	nz,lh_e4
	ld	a,(pm_md)
	or	a
	jp	z,lh_e4
	ld	hl,LIB
	ld	(lh_ip),hl
	ld	de,LIB+1
	ld	bc,511
	ld	(hl),0
	ldir
	ld	hl,LIB+512
	ld	(lh_ie),hl
	ret
P1B:	dw	0
	db	4
	dw	16
	db	4
	dw	32
	db	5
	dw	64
	db	6
	dw	128
	db	6
	dw	192
	db	6
P1C:	dw	0
	db	6
	dw	64
	db	8
	dw	0
	db	6
	dw	64
	db	9
	dw	576
	db	11
	dw	2624
	db	13
	dw	64
	db	8
	dw	576
	db	8
	dw	576
	db	9
	dw	576
	db	10
	dw	2624
	db	8
	dw	2624
	db	9
	dw	2624
	db	10
	dw	2624
	db	11
	dw	2624
	db	12
P1R:	db	3,01h,40h,6
	db	4,03h,40h,7
	db	4,04h,40h,8
	db	4,06h,40h,9
	db	5,0Bh,40h,10
	db	5,0Ch,40h,11
	db	5,0Eh,40h,12
	db	5,12h,40h,13
	db	5,1Ah,40h,14
P1T:
	db	012h,02dh,0efh,01ch,0abh
	db	012h,023h,0deh,0abh,0cfh
	db	012h,02ch,0d2h,0abh,0efh
	db	012h,0a2h,0d2h,0bch,0efh
	db	012h,0a2h,0c2h,0bdh,0efh
	db	012h,0a2h,0cdh,0b1h,0efh
	db	012h,0abh,012h,0cdh,0efh
	db	012h,0abh,01dh,0c1h,0efh
	db	012h,0abh,0c1h,0d1h,0efh
	db	0a1h,012h,02ch,0deh,0bfh
	db	0a1h,01dh,01ch,0b1h,0efh
	db	0a1h,012h,02dh,0efh,0bch
	db	0a1h,012h,0b2h,0deh,0cfh
	db	0a1h,012h,0bch,0d1h,0efh
	db	0a1h,01ch,0b1h,0d1h,0efh
	db	0a1h,0b1h,012h,0cdh,0efh
	db	0a1h,0b1h,0c1h,0d1h,0efh
	db	012h,01ch,0deh,0abh,000h
	db	012h,0a2h,0cdh,0beh,000h
	db	012h,0abh,0c1h,0deh,000h
	db	0a1h,01dh,01ch,0beh,000h
	db	0a1h,012h,0bch,0deh,000h
	db	0a1h,01ch,0b1h,0deh,000h
	db	0a1h,0b1h,0c1h,0deh,000h
	db	01dh,01ch,0abh,000h,000h
	db	01ch,0a1h,0bdh,000h,000h
	db	012h,0abh,0cdh,000h,000h
	db	0a1h,01ch,0bdh,000h,000h
	db	0a1h,0b1h,0cdh,000h,000h
	db	0a1h,0bch,000h,000h,000h
	db	0abh,000h,000h,000h,000h
	db	000h,000h,000h,000h,000h

; ---------------------------------------------------------------- LArc -lz5- / -lzs- (absolute ring positions, ring = VRAM window start) and ARJ method 4
; lz_ini: A = pm_md (2 = lz5: 4 KB ring with the fixed start contents, 3 = lzs: 2 KB of spaces)
lz_ini:	ld	hl,8000h
	ld	c,3
	di
	call	vwr
	ld	a,(pm_md)
	cp	3
	jr	z,li_s
	ld	e,0
li1:	ld	b,13
	ld	a,e
	call	li_f
	inc	e
	jr	nz,li1
li2:	ld	a,e
	out	(98h),a
	inc	e
	jr	nz,li2
li3:	ld	a,e
	cpl
	out	(98h),a
	inc	e
	jr	nz,li3
	ld	b,128
	xor	a
	call	li_f
	ld	b,110
	ld	a,20h
	call	li_f
	ld	b,18
	xor	a
	call	li_f
	ld	hl,4096-18
	ld	a,0Fh
	jr	li_e
li_s:	ld	e,8
li4:	ld	b,0
	ld	a,20h
	call	li_f
	dec	e
	jr	nz,li4
	ld	hl,2048-17
	ld	a,07h
li_e:	ld	(lh_wp),hl
	ld	(lh_wm),a
	ei
	ret
li_f:	out	(98h),a
	djnz	li_f
	ret
; A = byte -> output
lz_out:	call	lh_put
	jp	lh_dorem
; copy (lh_len) bytes from the absolute ring position (lh_dst)
lz_cpy:	call	pm_oz
	ret	z
	ld	hl,(lh_dst)
	ld	a,(lh_wm)
	and	h
	ld	h,a
	ld	(lh_dst),hl
	ld	de,8000h
	add	hl,de
	ld	c,3
	di
	call	vrd
	in	a,(98h)
	ei
	call	lz_out
	ld	hl,(lh_dst)
	inc	hl
	ld	(lh_dst),hl
	ld	hl,(lh_len)
	dec	hl
	ld	(lh_len),hl
	ld	a,h
	or	l
	jr	nz,lz_cpy
	ret
; -lz5- : a flag byte (bit 0 first, 1 = literal) and eight commands
lz5_step:
	call	lh_byte
	ld	(pm_x),a
	ld	a,8
	ld	(pm_y),a
z5:	call	pm_oz
	jp	z,lh_main
	ld	a,(pm_x)
	rra
	ld	(pm_x),a
	jr	nc,z5c
	call	lh_byte
	call	lz_out
	jr	z5n
z5c:	call	lh_byte
	ld	(lh_dst),a
	call	lh_byte
	ld	b,a
	and	0Fh
	add	a,3
	ld	l,a
	ld	h,0
	ld	(lh_len),hl
	ld	a,b
	rrca
	rrca
	rrca
	rrca
	and	0Fh
	ld	(lh_dst+1),a
	call	lz_cpy
z5n:	ld	hl,pm_y
	dec	(hl)
	jr	nz,z5
	jp	lh_main
; -lzs- : 1 bit + 8 bit literal, or 0 + 11 bit position + 4 bit length
lzs_step:
	call	lh_bit
	or	a
	jr	z,zs1
	ld	b,8
	call	lh_bits
	ld	a,l
	call	lz_out
	jp	lh_main
zs1:	ld	b,11
	call	lh_bits
	ld	(lh_dst),hl
	ld	b,4
	call	lh_bits
	ld	a,l
	add	a,2
	ld	l,a
	ld	h,0
	ld	(lh_len),hl
	call	lz_cpy
	jp	lh_main
; ARJ method 4 : length (unary prefix, 0 = literal byte) then distance
a4_step:
	ld	bc,0007h
	call	a4_u
	ld	a,h
	or	l
	jr	nz,a4c
	ld	b,8
	call	lh_bits
	ld	a,l
	call	lz_out
	jp	lh_main
a4c:	inc	hl
	inc	hl
	ld	(lh_len),hl
	ld	bc,090Dh
	call	a4_u
	inc	hl
	ld	(lh_dst),hl
	call	lh_cpy
	jp	lh_main
; B = first width, C = last width + 1 : unary prefix of ones (each adds the next power), then width bits
a4_u:	ld	a,b
	ld	(pm_i),a
	ld	a,c
	ld	(pm_y),a
	ld	hl,0
	ld	(pm_p),hl
	ld	hl,1
	ld	a,b
	or	a
	jr	z,u0
u1:	add	hl,hl
	dec	a
	jr	nz,u1
u0:	ld	(pm_tb),hl
u2:	ld	a,(pm_i)
	ld	hl,pm_y
	cp	(hl)
	jr	nc,u4
	call	lh_bit
	or	a
	jr	z,u4
	ld	hl,(pm_p)
	ld	de,(pm_tb)
	add	hl,de
	ld	(pm_p),hl
	ld	hl,(pm_tb)
	add	hl,hl
	ld	(pm_tb),hl
	ld	hl,pm_i
	inc	(hl)
	jr	u2
u4:	ld	a,(pm_i)
	ld	b,a
	call	lh_bits
	ld	de,(pm_p)
	add	hl,de
	ret
