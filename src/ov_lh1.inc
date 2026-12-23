; ================================================================ slot 12: LZH -lh1- (LHarc 1.x: adaptive Huffman). Own copy of the bit reader / output code (lhio.inc).
	include	"arcdef.inc"
	include	"lhdef.inc"
d1_run:	ld	a,1
	ld	(lh_np),a	; plain output hook: lh_cpy may copy in chunks
	xor	a
	ld	(a_res),a
	ld	(lh_bc),a
	ld	a,7Fh
	ld	(lh_wm),a
	ld	hl,0
	ld	(lh_wp),hl
	ld	(lh_fs),hl
	ld	(lh_pr),hl
	ld	(lh_ip),hl
	ld	(lh_ie),hl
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
	call	h1_ini
lh_main:
	ld	hl,(lh_orem)
	ld	de,(lh_orem+2)
	ld	a,h
	or	l
	or	d
	or	e
	jp	nz,h1_step
lh_done:
	call	lh_flush
	xor	a
	ld	(a_res),a
	jp	ar_gback
lh_eof:
lh_e4:	ld	a,4
	jr	lh_ex
lh_e3:	ld	a,3
lh_ex:	ld	(a_res),a
	jp	ar_gback
lh_out:	call	lh_put
	jp	lh_dorem
lz_out:	equ	lh_out
li_f:	out	(98h),a
	djnz	li_f
	ret
	include	"lhio.inc"
; ---------------------------------------------------------------- LZH -lh1- (LHarc 1.x: adaptive Huffman, 314 codes, 4 KB ring)
; tables (word arrays) after the decoder variables: freq[628], prnt[941], son[627]
T	equ	627
H1F	equ	LDV+128
H1P	equ	H1F+1256
H1S	equ	H1P+1882
hx_c	equ	LDV+80
hx_k	equ	LDV+82
hx_l	equ	LDV+84
hx_i	equ	LDV+86
hx_j	equ	LDV+88
h1_ini:	ld	hl,0F000h		; the last 4 KB of the window = spaces
	ld	c,3
	di
	call	vwr
	ld	e,16
hn1:	ld	b,0
	ld	a,20h
	call	li_f
	dec	e
	jr	nz,hn1
	ei
	ld	hl,1000h
	ld	(lh_pr),hl
	ld	hl,0
	ld	(hx_i),hl
hi1:	ld	hl,(hx_i)
	call	h_af
	ld	de,1
	call	h_w
	ld	hl,(hx_i)
	ld	de,T
	add	hl,de
	ex	de,hl
	ld	hl,(hx_i)
	call	h_as
	call	h_w
	ld	hl,(hx_i)
	ld	de,T
	add	hl,de
	ld	de,(hx_i)
	call	h_ap
	call	h_w
	ld	hl,(hx_i)
	inc	hl
	ld	(hx_i),hl
	ld	de,314
	or	a
	sbc	hl,de
	jr	c,hi1
	ld	hl,0
	ld	(hx_i),hl
	ld	hl,314
	ld	(hx_j),hl
hi2:	ld	hl,(hx_i)
	call	h_rf
	push	hl
	ld	hl,(hx_i)
	inc	hl
	call	h_rf
	pop	de
	add	hl,de
	ex	de,hl
	ld	hl,(hx_j)
	call	h_af
	call	h_w
	ld	de,(hx_i)
	ld	hl,(hx_j)
	call	h_as
	call	h_w
	ld	hl,(hx_i)
	ld	de,(hx_j)
	call	h_pw
	ld	hl,(hx_i)
	inc	hl
	inc	hl
	ld	(hx_i),hl
	ld	hl,(hx_j)
	inc	hl
	ld	(hx_j),hl
	ld	de,T
	or	a
	sbc	hl,de
	jr	c,hi2
	ld	hl,0FFFFh
	ld	(H1F+T*2),hl
	ld	hl,0
	ld	(H1P+626*2),hl
	ret
; HL = index -> HL = address in freq / prnt / son (DE is kept: the callers hold the value to store there)
h_af:	push	de
	ld	de,H1F
	jr	h_ad
h_ap:	push	de
	ld	de,H1P
	jr	h_ad
h_as:	push	de
	ld	de,H1S
h_ad:	add	hl,hl
	add	hl,de
	pop	de
	ret
h_rf:	call	h_af
	jr	h_rd
h_rp:	call	h_ap
	jr	h_rd
h_rs:	call	h_as
h_rd:	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	ret
h_w:	ld	(hl),e
	inc	hl
	ld	(hl),d
	ret
; prnt[HL] = DE, and prnt[HL+1] = DE when HL < T
h_pw:	push	hl
	push	de
	call	h_ap
	call	h_w
	pop	de
	pop	hl
	push	hl
	ld	bc,T
	or	a
	sbc	hl,bc
	pop	hl
	ret	nc
	inc	hl
	call	h_ap
	jp	h_w
; one code from the tree -> HL
h_dc:	ld	hl,(H1S+626*2)
hd1:	ld	de,T
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	nc,hd2
	push	hl
	call	lh_bit
	pop	hl
	ld	e,a
	ld	d,0
	add	hl,de
	call	h_rs
	jr	hd1
hd2:	ld	de,T
	or	a
	sbc	hl,de
	ret
; count code HL in the tree (swap with the last node of equal weight, up to the root)
h_upd:	push	hl
	ld	hl,(H1F+626*2)
	ld	a,h
	cp	80h
	call	nc,h_rec
	pop	hl
	ld	de,T
	add	hl,de
	call	h_rp
hu1:	ld	(hx_c),hl
	call	h_af
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	de
	ld	(hl),d
	dec	hl
	ld	(hl),e
	ld	(hx_k),de
	ld	hl,(hx_c)
	inc	hl
	ld	(hx_l),hl
	call	h_rf
	ld	de,(hx_k)
	or	a
	sbc	hl,de
	jr	nc,hu3
hu2:	ld	hl,(hx_l)
	inc	hl
	ld	(hx_l),hl
	call	h_rf
	ld	de,(hx_k)
	or	a
	sbc	hl,de
	jr	c,hu2
	ld	hl,(hx_l)
	dec	hl
	ld	(hx_l),hl
	call	h_rf
	ex	de,hl
	ld	hl,(hx_c)
	call	h_af
	call	h_w
	ld	hl,(hx_l)
	call	h_af
	ld	de,(hx_k)
	call	h_w
	ld	hl,(hx_c)
	call	h_rs
	ld	(hx_i),hl
	ld	de,(hx_l)
	call	h_pw
	ld	hl,(hx_l)
	call	h_rs
	ld	(hx_j),hl
	ld	hl,(hx_l)
	call	h_as
	ld	de,(hx_i)
	call	h_w
	ld	hl,(hx_j)
	ld	de,(hx_c)
	call	h_pw
	ld	hl,(hx_c)
	call	h_as
	ld	de,(hx_j)
	call	h_w
	ld	hl,(hx_l)
	ld	(hx_c),hl
hu3:	ld	hl,(hx_c)
	call	h_rp
	ld	a,h
	or	l
	jp	nz,hu1
	ret
; rebuild the tree when the root weight reaches 8000h
h_rec:	ld	hl,0
	ld	(hx_i),hl
	ld	(hx_j),hl
hr1:	ld	hl,(hx_i)
	call	h_rs
	ld	de,T
	or	a
	sbc	hl,de
	jr	c,hr2
	ld	hl,(hx_i)
	call	h_rf
	inc	hl
	srl	h
	rr	l
	ex	de,hl
	ld	hl,(hx_j)
	call	h_af
	call	h_w
	ld	hl,(hx_i)
	call	h_rs
	ex	de,hl
	ld	hl,(hx_j)
	call	h_as
	call	h_w
	ld	hl,(hx_j)
	inc	hl
	ld	(hx_j),hl
hr2:	ld	hl,(hx_i)
	inc	hl
	ld	(hx_i),hl
	ld	de,T
	or	a
	sbc	hl,de
	jr	c,hr1
	ld	hl,0
	ld	(hx_i),hl
	ld	hl,314
	ld	(hx_j),hl
hr3:	ld	hl,(hx_i)
	call	h_rf
	push	hl
	ld	hl,(hx_i)
	inc	hl
	call	h_rf
	pop	de
	add	hl,de
	ld	(hx_k),hl
	ex	de,hl
	ld	hl,(hx_j)
	call	h_af
	call	h_w
	ld	hl,(hx_j)
	dec	hl
hr4:	ld	(hx_l),hl
	call	h_rf
	ld	de,(hx_k)
	ex	de,hl
	or	a
	sbc	hl,de
	jr	nc,hr5
	ld	hl,(hx_l)
	dec	hl
	jr	hr4
hr5:	ld	hl,(hx_l)
	inc	hl
	ld	(hx_l),hl
	ld	hl,(hx_j)
	ld	de,(hx_l)
	or	a
	sbc	hl,de
	add	hl,hl
	push	hl
	ld	hl,(hx_j)
	call	h_af
	ld	d,h
	ld	e,l
	inc	de
	dec	hl
	pop	bc
	ld	a,b
	or	c
	jr	z,hr6
	lddr
hr6:	ld	hl,(hx_l)
	call	h_af
	ld	de,(hx_k)
	call	h_w
	ld	hl,(hx_j)
	ld	de,(hx_l)
	or	a
	sbc	hl,de
	add	hl,hl
	push	hl
	ld	hl,(hx_j)
	call	h_as
	ld	d,h
	ld	e,l
	inc	de
	dec	hl
	pop	bc
	ld	a,b
	or	c
	jr	z,hr7
	lddr
hr7:	ld	hl,(hx_l)
	call	h_as
	ld	de,(hx_i)
	call	h_w
	ld	hl,(hx_i)
	inc	hl
	inc	hl
	ld	(hx_i),hl
	ld	hl,(hx_j)
	inc	hl
	ld	(hx_j),hl
	ld	de,T
	or	a
	sbc	hl,de
	jp	c,hr3
	ld	hl,0
	ld	(hx_i),hl
hr8:	ld	hl,(hx_i)
	call	h_rs
	ld	de,(hx_i)
	call	h_pw
	ld	hl,(hx_i)
	inc	hl
	ld	(hx_i),hl
	ld	de,T
	or	a
	sbc	hl,de
	jr	c,hr8
	ret
; one command: code < 256 = literal, else a copy of (code - 253) bytes
h1_step:
	call	h_dc
	push	hl
	call	h_upd
	pop	hl
	ld	a,h
	or	a
	jr	nz,h1c
	ld	a,l
	call	lz_out
	jp	lh_main
h1c:	ld	a,l
	add	a,3
	ld	l,a
	ld	h,0
	ld	(lh_len),hl
	call	h1_off
	inc	hl
	ld	(lh_dst),hl
	call	lh_cpy
	jp	lh_main
; distance: 3..8 bit prefix code (counts 1,3,8,12,24,16, canonical) for the upper 6 bits, then 6 raw bits -> HL
h1_off:	ld	b,3
	call	lh_bits
	ld	(hx_c),hl
	ld	hl,0
	ld	(hx_k),hl
	ld	(hx_l),hl
	ld	hl,h1_cnt
	ld	(hx_i),hl
ho1:	ld	hl,(hx_i)
	ld	a,(hl)
	inc	hl
	ld	(hx_i),hl
	ld	c,a
	ld	b,0
	ld	hl,(hx_c)
	ld	de,(hx_k)
	or	a
	sbc	hl,de
	push	hl
	or	a
	sbc	hl,bc
	pop	hl
	jr	c,ho2
	ld	hl,(hx_l)
	add	hl,bc
	ld	(hx_l),hl
	ld	hl,(hx_k)
	add	hl,bc
	add	hl,hl
	ld	(hx_k),hl
	call	lh_bit
	ld	hl,(hx_c)
	add	hl,hl
	ld	e,a
	ld	d,0
	add	hl,de
	ld	(hx_c),hl
	jr	ho1
ho2:	ld	de,(hx_l)
	add	hl,de
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	push	hl
	ld	b,6
	call	lh_bits
	pop	de
	add	hl,de
	ret
h1_cnt:	db	1,3,8,12,24,16

