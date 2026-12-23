
; ================================================================ slot 6: archive browser (ZIP / LZH / ARJ) and extractor
; Enter on a .ZIP .LZH .LHA .PMA .ARJ file lists it; Enter on an item extracts it into the folder of the other panel (8.3 name).
; stored items are copied here; deflate / LZH / ARJ methods are decoded by the decoder slots (7, 8, 9) which come back through arc_back.
	include	"arcdef.inc"
VLEFT	equ	6
VY0	equ	17

; ---------------------------------------------------------------- open
k_arc:	call	cur_entry
	jp	c,kl0
	call	is_dir
	jp	nz,kl0
	ld	hl,(rent)
	call	s_ext
	ld	de,t_zip
	ld	b,1
	call	ar_cmp
	jr	z,ko_f
	ld	de,t_lzh
	ld	b,2
	call	ar_cmp
	jr	z,ko_f
	ld	de,t_lha
	ld	b,2
	call	ar_cmp
	jr	z,ko_f
	ld	de,t_pma
	ld	b,2
	call	ar_cmp
	jr	z,ko_f
	ld	de,t_lzs
	ld	b,2
	call	ar_cmp
	jr	z,ko_f
	ld	de,t_arj
	ld	b,3
	call	ar_cmp
	jr	z,ko_f
	ld	b,0
ko_f:	ld	a,b
	ld	(a_fmt),a
	call	cur_panel
	ld	hl,(rent)
	ld	de,a_path
	call	mkpath
	ld	de,a_path
	ld	a,1
	ld	c,F_OPEN
	call	BDOS
	or	a
	jr	z,ko_o
	ld	hl,a_msgopen
	jp	msg_end
ko_o:	ld	a,b
	ld	(a_h),a
	ld	hl,a_h
	ld	(hold_h),hl
	ld	hl,a_path
	ld	(hold_p),hl
	xor	a
	ld	(a_n),a
	ld	(a_sel),a
	ld	(a_top),a
	ld	(a_ok),a
	ld	(a_res),a
	ld	hl,a_mk
	ld	de,a_mk+1
	ld	bc,9
	ld	(hl),a
	ldir
	ld	hl,0
	ld	(a_msg),hl
	ld	hl,0
	ld	de,0
	ld	a,(a_h)
	ld	b,a
	ld	a,2
	ld	c,F_SEEK
	call	BDOS
	ld	(a_size),hl
	ld	(a_size+2),de
	ld	a,(a_fmt)
	or	a
	call	z,ar_sniff
	ld	a,(a_fmt)
	or	a
	jr	nz,ko_ok
	call	ar_close
	jp	k_link
ko_ok:	ld	a,(a_fmt)
	cp	1
	call	z,ar_zip
	ld	a,(a_fmt)
	cp	2
	call	z,ar_lzh
	ld	a,(a_fmt)
	cp	3
	call	z,ar_arj
	ld	a,(a_n)
	or	a
	jr	nz,ko_l
	call	ar_close
	ld	hl,a_msgbad
	jp	msg_end
ko_l:	ld	hl,(v_iy)
	ld	de,VY0
	or	a
	sbc	hl,de
	ld	b,0
ko_d:	ld	de,11
	or	a
	sbc	hl,de
	jr	c,ko_r
	inc	b
	jr	ko_d
ko_r:	ld	a,b
	cp	34
	jr	c,ko_s
	ld	a,34
ko_s:	ld	(a_rows),a
ar_dr0:	ld	a,(a_rows)
	ld	(ar_mln),a
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,(v_ht)
	ld	(fh8),hl
	ld	hl,0
	ld	de,0
	ld	bc,512
	call	rcxh
ar_dr:	call	ar_draw
ar_k:	ld	hl,ar_mlt
	call	dkeyl
	or	a
	jr	nz,ar_g
	ei
	halt
	jr	ar_k
ar_g:	cp	1Bh
	jp	z,ar_esc
	cp	0Dh
	jp	z,ar_x
	cp	1Fh
	jr	z,ar_dn
	cp	1Eh
	jr	z,ar_up
	cp	1Ch
	jr	z,ar_pd
	cp	1Dh
	jr	z,ar_pu
	cp	20h
	jr	z,ar_sp
	cp	01h
	jp	z,ar_all
	call	up_a
	cp	'A'
	jp	z,ar_all
	cp	0Bh
	jr	nz,ar_k
	xor	a
	ld	(a_sel),a
	jr	ar_adj
ar_sp:	ld	a,(a_sel)
	call	ar_tog
	call	ar_dn1
	jr	ar_adj
ar_dn:	ld	a,(a_sel)
	inc	a
	ld	hl,a_n
	cp	(hl)
	jr	nc,ar_k
	ld	(a_sel),a
	jr	ar_adj
ar_up:	ld	a,(a_sel)
	or	a
	jr	z,ar_k
	dec	a
	ld	(a_sel),a
	jr	ar_adj
ar_pd:	ld	a,(a_rows)
	dec	a
	ld	b,a
ap1:	push	bc
	call	ar_dn1
	pop	bc
	djnz	ap1
	jr	ar_adj
ar_pu:	ld	a,(a_rows)
	dec	a
	ld	b,a
ap2:	ld	a,(a_sel)
	or	a
	jr	z,ar_adj
	dec	a
	ld	(a_sel),a
	djnz	ap2
	jr	ar_adj
ar_dn1:	ld	a,(a_sel)
	inc	a
	ld	hl,a_n
	cp	(hl)
	ret	nc
	ld	(a_sel),a
	ret
ar_adj:	ld	a,(a_sel)
	ld	hl,a_top
	cp	(hl)
	jr	nc,ajj1
	ld	(hl),a
	jp	ar_dr
ajj1:	sub	(hl)
	ld	b,a
	ld	a,(a_rows)
	dec	a
	cp	b
	jp	nc,ar_dr
	ld	a,(a_sel)
	ld	hl,a_rows
	sub	(hl)
	inc	a
	ld	(a_top),a
	jp	ar_dr

ar_esc:	call	kilbuf
	call	ar_close
	ld	a,(a_ok)
	or	a
	jp	z,draw_all_k
	call	reread
	jp	draw_all_k
ar_close:
	ld	hl,0
	ld	(hold_p),hl
	ld	a,(a_h)
	ld	b,a
	ld	c,F_CLOSE
	jp	BDOS

; HL = ext, DE = text (4 bytes) : Z = equal
ar_cmp:	push	hl
	ld	c,4
ac1:	ld	a,(de)
	cp	(hl)
	jr	nz,ac2
	inc	hl
	inc	de
	dec	c
	jr	nz,ac1
ac2:	pop	hl
	ret
t_zip:	db	"ZIP",0
t_lzh:	db	"LZH",0
t_lha:	db	"LHA",0
t_arj:	db	"ARJ",0
t_lzs:	db	"LZS",0
t_pma:	db	"PMA",0

; ---------------------------------------------------------------- marks
; A = item -> HL = byte, A = bit mask
ar_mp:	ld	c,a
	rrca
	rrca
	rrca
	and	1Fh
	ld	e,a
	ld	d,0
	ld	hl,a_mk
	add	hl,de
	ld	a,c
	and	7
	ld	b,a
	ld	a,1
	ret	z
mp1:	add	a,a
	djnz	mp1
	ret
ar_tog:	call	ar_mp
	xor	(hl)
	ld	(hl),a
	ret
ar_tst:	call	ar_mp
	and	(hl)
	ret
ar_all:	xor	a
	ld	(a_i),a
	ld	(a_tmp),a
ma1:	ld	a,(a_i)
	ld	hl,a_n
	cp	(hl)
	jr	nc,ma2
	call	ar_tst
	jr	nz,ma1n
	ld	a,1
	ld	(a_tmp),a
ma1n:	ld	hl,a_i
	inc	(hl)
	jr	ma1
ma2:	ld	a,(a_tmp)
	or	a
	jr	nz,ma3
	ld	hl,a_mk
	ld	de,a_mk+1
	ld	bc,9
	ld	(hl),0
	ldir
	jp	ar_dr
ma3:	xor	a
	ld	(a_i),a
ma4:	ld	a,(a_i)
	ld	hl,a_n
	cp	(hl)
	jp	nc,ar_dr
	call	ar_mp
	or	(hl)
	ld	(hl),a
	ld	hl,a_i
	inc	(hl)
	jr	ma4

; ---------------------------------------------------------------- extract the marked items (the cursor item when nothing is marked)
ar_x:	xor	a
	ld	(a_xm),a
	ld	hl,a_mk
	ld	b,10
ax0:	or	(hl)
	inc	hl
	djnz	ax0
	jr	nz,ax1
	ld	a,1
	ld	(a_xm),a
	ld	a,(a_sel)
	call	ar_tog
ax1:	xor	a
	ld	(a_ovm),a
	ld	(a_xi),a
	jp	ar_gpk
; back from the folder pull-down (slot 7): a_pkr = 1 when cancelled
ar_pkb:	ld	a,(a_pkr)
	or	a
	jr	z,ar_nx
	ld	a,(a_xm)
	or	a
	jp	z,ar_dr0
	ld	a,(a_sel)
	call	ar_tog
	jp	ar_dr0
; next marked item from a_xi
ar_nx:	ld	a,(a_xi)
	ld	hl,a_n
	cp	(hl)
	jr	nc,ax_dn
	call	ar_tst
	jr	nz,ax_go
	ld	hl,a_xi
	inc	(hl)
	jr	ar_nx
ax_dn:	ld	hl,a_msgok
	ld	(a_msg),hl
	jp	ar_dr0
ax_go:	call	escq
	jr	c,ax_ab
	ld	a,7
	call	snsmat
	and	4			; Esc (was 20h = the BS key)
	jr	nz,ax_g2
ax_ab:	ld	hl,s_abort		; aborted: back to the file list, with the notice
	ld	(msgp),hl
	jp	ar_esc
ax_g2:	ld	a,(a_xi)
	call	ar_rec
	ld	(a_cur),hl
	push	hl
	ld	de,36
	add	hl,de
	ld	de,a_ecrc
	ld	bc,4
	ldir
	pop	hl
	ld	de,53
	add	hl,de
	ld	a,(hl)
	ld	(a_cf),a
	ld	hl,(a_cur)
	ld	de,40
	add	hl,de
	ld	de,a_osz
	ld	bc,4
	ldir
	ld	de,a_csz
	ld	bc,4
	ldir
	ld	de,a_off
	ld	bc,4
	ldir
	ld	a,(hl)
	ld	(a_meth),a
	cp	11
	jr	z,ax_ns
	cp	3
	jr	nz,ax2
ax_ns:	ld	hl,a_msgns
	ld	(a_msg),hl
	jp	ar_dr0
ax2:	ld	hl,a_dir
	ld	de,a_dst
	call	copy_z
	dec	de
	ld	a,(de)
	cp	'\'
	jr	z,ax4
	inc	de
	ld	a,'\'
	ld	(de),a
ax4:	inc	de
	ld	hl,(a_cur)
	call	copy_z
	ld	de,a_dst
	ld	a,1
	ld	c,F_OPEN
	call	BDOS
	or	a
	jr	nz,ax6
	ld	c,F_CLOSE
	call	BDOS
	ld	a,(a_ovm)
	or	a
	jr	nz,ax7
	ld	hl,a_ask
	ld	(a_msg),hl
	call	ar_draw
ax8:	call	dkey
	or	a
	jr	nz,ax9
	ei
	halt
	jr	ax8
ax9:	cp	1Bh
	jr	nz,axa
	jp	ax_ab
axa:	call	up_a
	cp	'N'
	jr	nz,axb
	ld	a,(a_xi)
	call	ar_tog
	ld	hl,a_xi
	inc	(hl)
	jp	ar_nx
axb:	cp	'A'
	jr	nz,axc
	ld	(a_ovm),a
	jr	ax7
axc:	cp	'Y'
	jr	nz,ax8
ax7:	ld	de,a_dst
	ld	c,F_DELETE
	call	dosx
ax6:	ld	de,a_dst
	xor	a
	ld	b,0
	ld	c,F_CREATE
	call	dosx
	or	a
	jr	z,ax5
	ld	hl,a_msgwr
	ld	(a_msg),hl
	jp	ar_dr0
ax5:	ld	a,b
	ld	(a_oh),a
	call	ar_cinit
	call	ar_dstart
	ld	a,(a_meth)
	or	a
	jp	z,ar_stored
	cp	1
	jp	z,ar_gdz
	cp	2
	jp	z,ar_gdl
	cp	12
	jp	z,ar_gd1
	cp	4
	jp	z,ar_gda
	cp	6
	jp	z,ar_gda
	jp	ar_gdp

; ZIP: a_off points at the local header -> skip it
ar_dstart:
	ld	a,(a_fmt)
	cp	1
	ret	nz
	ld	hl,(a_off)
	ld	de,(a_off+2)
	ld	bc,30
	call	ar_rd
	ld	hl,(VBUF+26)
	ld	de,(VBUF+28)
	add	hl,de
	ld	bc,30
	add	hl,bc
	ld	c,l
	ld	b,h
	ld	hl,(a_off)
	add	hl,bc
	ld	(a_off),hl
	ret	nc
	ld	hl,(a_off+2)
	inc	hl
	ld	(a_off+2),hl
	ret

; A = index -> HL = record
ar_rec:	ld	l,a
	ld	h,0
	add	hl,hl
	add	hl,hl
	ld	d,h
	ld	e,l
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	or	a
	sbc	hl,de
	ld	de,ATAB
	add	hl,de
	ret

; start value of the running CRC (CRC32 starts with FFFFFFFF, LZH CRC16 with 0)
ar_cinit:
	ld	a,(a_fmt)
	cp	2
	ld	a,0
	jr	z,ci1
	dec	a
ci1:	ld	hl,a_crc
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	ret
; compare the CRC of the written data with the one of the item : a_res = 4 when different
ar_cchk:
	ld	a,(a_cf)
	or	a
	ret	z
	ld	hl,a_crc
	ld	de,a_ecrc
	ld	b,4
	ld	a,(a_fmt)
	cp	2
	jr	nz,cc1
	ld	b,2
cc1:	ld	a,(a_fmt)
	cp	2
	ld	a,(hl)
	jr	z,cc2
	cpl
cc2:	ex	de,hl
	cp	(hl)
	ex	de,hl
	jr	nz,cc9
	inc	hl
	inc	de
	djnz	cc1
	ret
cc9:	ld	a,4
	ld	(a_res),a
	ret

; stored item: copy a_csz bytes
ar_stored:
	ld	hl,(a_off)
	ld	(a_pos),hl
	ld	hl,(a_off+2)
	ld	(a_pos+2),hl
as1:	ld	hl,(a_csz)
	ld	de,(a_csz+2)
	ld	a,h
	or	l
	or	d
	or	e
	jr	z,as9
	ld	bc,4000
	ld	a,d
	or	e
	jr	nz,as2
	push	hl
	or	a
	sbc	hl,bc
	pop	hl
	jr	nc,as2
	ld	c,l
	ld	b,h
as2:	ld	hl,(a_pos)
	ld	de,(a_pos+2)
	call	ar_rd
	ld	a,h
	or	l
	jr	z,as8
	ld	(a_tmp),hl
	ld	c,l
	ld	b,h
	ld	hl,VBUF
	ld	de,a_crc
	ld	a,(a_fmt)
	call	crcu
	ld	a,(a_oh)
	ld	b,a
	ld	de,VBUF
	ld	hl,(a_tmp)
	ld	c,F_WRITE
	call	BDOS
	or	a
	jr	nz,as7
	ld	bc,(a_tmp)
	call	ar_adv
	ld	hl,(a_csz)
	or	a
	sbc	hl,bc
	ld	(a_csz),hl
	jr	nc,as1
	ld	hl,(a_csz+2)
	dec	hl
	ld	(a_csz+2),hl
	jr	as1
as9:	xor	a
	jr	as0
as8:	ld	a,4
	jr	as0
as7:	ld	a,3
as0:	ld	(a_res),a

; decoder slots jump here (through the body shim arc_back) when they are done: a_res = result code
arc_back:
ar_fin:	ld	a,(a_res)
	or	a
	call	z,ar_cchk
	ld	a,(a_res)
	or	a
	jr	nz,af0
	ld	a,(a_xi)
	call	ar_rec
	ld	de,56
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	ld	a,b
	or	c
	jr	z,af0
	ld	h,b
	ld	l,c
	push	de
	pop	ix
	ld	a,(a_oh)
	ld	b,a
	ld	a,1
	ld	c,F_HFTIME
	call	dosx
af0:	ld	a,(a_oh)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	ld	hl,a_msgok
	ld	a,(a_res)
	or	a
	jr	nz,af1
	ld	a,1
	ld	(a_ok),a
	ld	a,(a_xi)
	call	ar_tog
	ld	hl,a_xi
	inc	(hl)
	jp	ar_nx
af1:	ld	hl,a_msgwr
	cp	4
	jr	nz,af2
	ld	hl,a_msgbd
af2:	cp	5
	jr	nz,af3
	ld	hl,a_msgns
af3:	cp	6
	jr	nz,af4
	ld	hl,a_msgmem
af4:	cp	2
	jr	nz,af9
	ld	hl,a_msgab
af9:	ld	(a_msg),hl
	jp	ar_dr0

; no known extension: look at the first bytes (PK = zip, -lh at 2 = lzh, 60h EAh = arj)
ar_sniff:
	ld	hl,0
	ld	de,0
	ld	bc,8
	call	ar_rd
	ld	hl,VBUF
	ld	a,(hl)
	cp	'P'
	jr	nz,sn1
	inc	hl
	ld	a,(hl)
	cp	'K'
	ret	nz
	ld	a,1
	ld	(a_fmt),a
	ret
sn1:	cp	60h
	jr	nz,sn2
	inc	hl
	ld	a,(hl)
	cp	0EAh
	ret	nz
	ld	a,3
	ld	(a_fmt),a
	ret
sn2:	ld	a,(VBUF+2)
	cp	'-'
	ret	nz
	ld	a,(VBUF+3)
	cp	'l'
	ret	nz
	ld	a,2
	ld	(a_fmt),a
	ret

; ---------------------------------------------------------------- file access / table
; DE:HL = position, BC = count -> VBUF, HL = bytes read (VBUF is followed by 8 zero bytes)
ar_rd:	push	bc
	ld	a,(a_h)
	ld	b,a
	xor	a
	ld	c,F_SEEK
	call	BDOS
	pop	hl
	ld	a,(a_h)
	ld	b,a
	ld	de,VBUF
	ld	c,F_READ
	call	BDOS
	cp	0C7h
	jr	z,rd1
	or	a
	jr	z,rd1
	ld	hl,0
rd1:	push	hl
	ld	de,VBUF
	add	hl,de
	ld	b,8
	xor	a
rd2:	ld	(hl),a
	inc	hl
	djnz	rd2
	pop	hl
	ret
ar_posrd:
	ld	hl,(a_pos)
	ld	de,(a_pos+2)
	jr	ar_rd
; a_pos += BC
ar_adv:	ld	hl,(a_pos)
	add	hl,bc
	ld	(a_pos),hl
	ret	nc
	ld	hl,(a_pos+2)
	inc	hl
	ld	(a_pos+2),hl
	ret
; a_off = a_pos + BC
ar_off:	ld	hl,(a_pos)
	add	hl,bc
	ld	(a_off),hl
	ld	hl,(a_pos+2)
	jr	nc,ao1
	inc	hl
ao1:	ld	(a_off+2),hl
	ret
; a_pos = a_off + a_csz
ar_nextp:
	ld	hl,(a_off)
	ld	bc,(a_csz)
	add	hl,bc
	ld	(a_pos),hl
	ld	hl,(a_off+2)
	ld	bc,(a_csz+2)
	adc	hl,bc
	ld	(a_pos+2),hl
	ret
; HL = source, A = byte count -> a_nm (ASCIIZ, at most 99)
ar_nm:	ld	c,a
	ld	b,0
	cp	100
	jr	c,an1
	ld	bc,99
an1:	ld	de,a_nm
	ldir
	xor	a
	ld	(de),a
	ret

; add the item (a_nm, a_osz, a_csz, a_off, a_meth) to the table : carry = table full
ar_add:	ld	a,(a_n)
	cp	ARMAX
	ret	nc
	ld	hl,a_nm
	ld	(a_cur),hl
aa1:	ld	a,(hl)
	or	a
	jr	z,aa3
	inc	hl
	cp	'/'
	jr	z,aa2
	cp	'\'
	jr	z,aa2
	cp	0FFh
	jr	nz,aa1
aa2:	ld	(a_cur),hl
	jr	aa1
aa3:	ld	hl,(a_cur)
	ld	a,(hl)
	or	a
	ret	z
	ld	a,(a_n)
	call	ar_rec
	ld	(a_ext),hl
	ex	de,hl
	ld	hl,(a_cur)
	call	ar_dos
	ld	hl,(a_ext)
	ld	de,12
	add	hl,de
	ex	de,hl
	ld	hl,(a_cur)
	ld	b,23
aa4:	ld	a,(hl)
	or	a
	jr	z,aa5
	ld	(de),a
	inc	hl
	inc	de
	djnz	aa4
aa5:	xor	a
	ld	(de),a
	ld	hl,(a_ext)
	ld	de,40
	add	hl,de
	ex	de,hl
	ld	hl,a_osz
	ld	bc,4
	ldir
	ld	hl,a_csz
	ld	bc,4
	ldir
	ld	hl,a_off
	ld	bc,4
	ldir
	ld	a,(a_meth)
	ld	(de),a
	inc	de
	inc	de
	inc	de
	inc	de
	ld	hl,a_tm
	ld	bc,4
	ldir
	ld	hl,(a_ext)
	ld	de,36
	add	hl,de
	ex	de,hl
	ld	hl,a_ecrc
	ld	bc,4
	ldir
	ld	hl,(a_ext)
	ld	de,53
	add	hl,de
	ld	a,(a_cf)
	ld	(hl),a
	ld	hl,a_n
	inc	(hl)
	or	a
	ret

; HL = file name, DE = dest (12 bytes) -> 8.3 name
ar_dos:	ld	(a_nx),de
	ld	de,0
	ld	(a_dot),de
	push	hl
ad0:	ld	a,(hl)
	or	a
	jr	z,ad1
	inc	hl
	cp	'.'
	jr	nz,ad0
	ld	(a_dot),hl
	jr	ad0
ad1:	pop	hl
	ld	b,8
	ld	c,0
ad2:	ld	a,(hl)
	or	a
	jr	z,ad5
	ld	de,(a_dot)
	ld	a,d
	or	e
	jr	z,ad4
	push	hl
	inc	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	z,ad5
ad4:	call	ar_ch
	call	ar_put
	inc	c
	djnz	ad2
ad5:	ld	a,c
	or	a
	jr	nz,ad6
	ld	a,'_'
	call	ar_put
ad6:	ld	hl,(a_dot)
	ld	a,h
	or	l
	jr	z,ad9
	ld	a,'.'
	call	ar_put
	ld	b,3
ad7:	ld	a,(hl)
	or	a
	jr	z,ad9
	call	ar_ch
	call	ar_put
	djnz	ad7
ad9:	xor	a
ar_put:	push	hl
	ld	hl,(a_nx)
	ld	(hl),a
	inc	hl
	ld	(a_nx),hl
	pop	hl
	ret
; next name character -> A (a valid 8.3 character), HL advanced
ar_ch:	ld	a,(hl)
	inc	hl
	cp	80h
	jr	c,ach1
	inc	hl
	ld	a,'_'
	ret
ach1:	cp	21h
	jr	c,ach2
	cp	'a'
	jr	c,ach3
	cp	'z'+1
	jr	nc,ach3
	sub	20h
ach3:	push	hl
	ld	hl,t_bad
	ld	b,16
ach4:	cp	(hl)
	jr	z,ach5
	inc	hl
	djnz	ach4
	pop	hl
	ret
ach5:	pop	hl
ach2:	ld	a,'_'
	ret
t_bad:	db	22h,'*','+',',','.','/',':',';','<','=','>','?','[',5Ch,']','|'

; ---------------------------------------------------------------- ZIP : central directory
ar_zip:	ld	bc,1100
	ld	hl,(a_size)
	ld	de,(a_size+2)
	or	a
	sbc	hl,bc
	jr	nc,az1
	ld	a,d
	or	e
	jr	z,az0
	dec	de
	jr	az1
az0:	ld	hl,0
	ld	de,0
	ld	bc,(a_size)
az1:	call	ar_rd
	ld	bc,22
	or	a
	sbc	hl,bc
	ret	c
	ld	de,VBUF
	add	hl,de
az2:	ld	de,t_eocd
	call	ar_cmp
	jr	z,az4
	dec	hl
	push	hl
	ld	de,VBUF
	or	a
	sbc	hl,de
	pop	hl
	jr	nc,az2
	ret
az4:	ld	de,10
	add	hl,de
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	ld	(a_cnt),bc
	ld	de,5
	add	hl,de
	ld	de,a_pos
	ld	bc,4
	ldir
az5:	ld	hl,(a_cnt)
	ld	a,h
	or	l
	ret	z
	dec	hl
	ld	(a_cnt),hl
	ld	bc,46+120
	call	ar_posrd
	ld	a,h
	or	l
	ret	z
	ld	hl,VBUF
	ld	de,t_cd
	call	ar_cmp
	ret	nz
	ld	hl,VBUF+20
	ld	de,a_csz
	ld	bc,4
	ldir
	ld	hl,VBUF+24
	ld	de,a_osz
	ld	bc,4
	ldir
	ld	hl,VBUF+16
	ld	de,a_ecrc
	ld	bc,4
	ldir
	ld	a,1
	ld	(a_cf),a
	ld	hl,VBUF+42
	ld	de,a_off
	ld	bc,4
	ldir
	ld	hl,VBUF+12
	ld	de,a_tm
	ld	bc,4
	ldir
	ld	a,11
	ld	hl,(VBUF+10)
	ld	de,(VBUF+8)
	bit	0,e
	jr	nz,az6
	ld	a,h
	or	a
	ld	a,11
	jr	nz,az6
	ld	a,l
	or	a
	jr	z,az6
	cp	8
	ld	a,11
	jr	nz,az6
	ld	a,1
az6:	ld	(a_meth),a
	ld	a,(VBUF+28)
	ld	hl,VBUF+46
	call	ar_nm
	ld	hl,(VBUF+28)
	ld	de,(VBUF+30)
	add	hl,de
	ld	de,(VBUF+32)
	add	hl,de
	ld	bc,46
	add	hl,bc
	ld	b,h
	ld	c,l
	call	ar_adv
	call	ar_add
	jp	az5
t_eocd:	db	50h,4Bh,5,6
t_cd:	db	50h,4Bh,1,2

; ---------------------------------------------------------------- LZH : sequential headers (levels 0, 1, 2)
ar_lzh:	ld	hl,0
	ld	(a_pos),hl
	ld	(a_pos+2),hl
al1:	ld	bc,200
	call	ar_posrd
	ld	a,h
	or	l
	ret	z
	ld	a,(VBUF)
	or	a
	ret	z
	ld	a,(VBUF+2)
	cp	'-'
	ret	nz
	ld	a,(VBUF+6)
	cp	'-'
	ret	nz
	xor	a
	ld	(a_tmp+1),a
	ld	a,11
	ld	(a_meth),a
	ld	a,(VBUF+3)
	cp	'l'
	jr	nz,alp
	ld	a,(VBUF+4)
	cp	'h'
	jr	nz,alz
	ld	a,(VBUF+5)
	ld	c,3
	cp	'0'
	jr	nz,al3
	ld	c,0
al3:	cp	'4'
	jr	z,al3b
	cp	'5'
	jr	nz,al3c
al3b:	ld	c,2
al3c:	cp	'6'
	jr	z,al3d
	cp	'7'
	jr	nz,al4
al3d:	ld	c,6
al4:	cp	'1'
	jr	nz,al4b
	ld	c,12
al4b:	cp	'd'
	jr	nz,al5
	ld	a,1
	ld	(a_tmp+1),a
al5:	ld	a,c
	ld	(a_meth),a
	jr	al2
alz:	cp	'z'			; LArc -lz4- stored, -lz5-, -lzs-
	jr	nz,al2
	ld	a,(VBUF+5)
	ld	c,0
	cp	'4'
	jr	z,al5
	ld	c,9
	cp	'5'
	jr	z,al5
	inc	c
	cp	's'
	jr	z,al5
	jr	al2
alp:	cp	'p'			; PMarc -pm0- = stored
	jr	nz,al2
	ld	a,(VBUF+4)
	cp	'm'
	jr	nz,al2
	ld	a,(VBUF+5)
	ld	c,0
	cp	'0'
	jr	z,al5
	ld	c,7
	cp	'2'
	jr	z,al5
	inc	c
	cp	'1'
	jr	z,al5
	jr	al2
al2:	ld	hl,VBUF+15
	ld	de,a_tm
	ld	bc,4
	ldir
	ld	a,(VBUF+20)
	cp	2
	jr	nz,al2b
	xor	a
	ld	(a_tm+2),a
	ld	(a_tm+3),a
	ld	hl,VBUF+21
	ld	a,(VBUF+20)
	cp	2
	jr	z,alc
	ld	e,(hl)
	ld	d,0
	inc	hl
	add	hl,de
alc:	ld	a,(hl)
	ld	(a_ecrc),a
	inc	hl
	ld	a,(hl)
	ld	(a_ecrc+1),a
	xor	a
	ld	(a_ecrc+2),a
	ld	(a_ecrc+3),a
	inc	a
	ld	(a_cf),a
al2b:	ld	hl,VBUF+7
	ld	de,a_csz
	ld	bc,4
	ldir
	ld	hl,VBUF+11
	ld	de,a_osz
	ld	bc,4
	ldir
	xor	a
	ld	(a_nm),a
	ld	a,(VBUF+20)
	cp	2
	jr	z,al_2
; level 0 / 1 : name, then (level 1) extended headers
	ld	a,(VBUF+21)
	ld	hl,VBUF+22
	call	ar_nm
	ld	hl,VBUF+22			; CRC16 follows the name
	ld	a,(VBUF+21)
	ld	e,a
	ld	d,0
	add	hl,de
	ld	a,(hl)
	ld	(a_ecrc),a
	inc	hl
	ld	a,(hl)
	ld	(a_ecrc+1),a
	xor	a
	ld	(a_ecrc+2),a
	ld	(a_ecrc+3),a
	inc	a
	ld	(a_cf),a
	ld	a,(VBUF)
	ld	l,a
	ld	h,0
	inc	hl
	inc	hl
	ld	c,l
	ld	b,h
	call	ar_off
	ld	a,(VBUF+20)
	or	a
	jp	z,al_e
	ld	a,(VBUF)
	ld	l,a
	ld	h,0
	ld	de,VBUF
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ex	de,hl
	jr	al_x
al_2:	ld	hl,(VBUF)
	ld	c,l
	ld	b,h
	call	ar_off
	ld	hl,(VBUF+24)
al_x:	ld	(a_ext),hl
	ld	hl,0
	ld	(a_tmp+2),hl
	ld	a,(VBUF+20)
	ld	(a_tmp),a
; extension chain : length in (a_ext), at file position = a_pos + 26 (level 2) or a_off (level 1)
	ld	a,(VBUF+20)
	cp	2
	jr	nz,al_c1
	ld	bc,26
	ld	hl,(a_pos)
	add	hl,bc
	ex	de,hl
	ld	hl,(a_pos+2)
	jr	nc,al_c0
	inc	hl
	jr	al_c0
al_c1:	ld	de,(a_off)
	ld	hl,(a_off+2)
al_c0:	ld	(a_dot),de
	ld	(a_nx),hl
al_ch:	ld	hl,(a_ext)
	ld	a,h
	or	l
	jr	z,al_ce
	ld	bc,4000
	or	a
	sbc	hl,bc
	jr	nc,al_ce
	ld	bc,(a_ext)
	ld	hl,(a_dot)
	ld	de,(a_nx)
	call	ar_rd
	ld	a,(VBUF)
	cp	1
	jr	nz,al_n
	ld	hl,(a_ext)
	ld	bc,3
	or	a
	sbc	hl,bc
	ld	a,l
	ld	hl,VBUF+1
	call	ar_nm
al_n:	ld	hl,(a_ext)
	ld	de,VBUF
	add	hl,de
	dec	hl
	dec	hl
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ld	hl,(a_tmp+2)
	ld	bc,(a_ext)
	add	hl,bc
	ld	(a_tmp+2),hl
	ld	hl,(a_dot)
	add	hl,bc
	ld	(a_dot),hl
	jr	nc,al_n2
	ld	hl,(a_nx)
	inc	hl
	ld	(a_nx),hl
al_n2:	ld	(a_ext),de
	jr	al_ch
al_ce:	ld	a,(a_tmp)
	cp	2
	jr	z,al_e
; level 1: the packed size includes the extension headers; data follows them
	ld	hl,(a_csz)
	ld	bc,(a_tmp+2)
	or	a
	sbc	hl,bc
	ld	(a_csz),hl
	ld	hl,(a_dot)
	ld	(a_off),hl
	ld	hl,(a_nx)
	ld	(a_off+2),hl
al_e:	ld	a,(a_tmp+1)
	or	a
	jr	nz,al_s
	call	ar_add
	ret	c
al_s:	call	ar_nextp
	jp	al1

; ---------------------------------------------------------------- ARJ : sequential headers
ar_arj:	ld	hl,0
	ld	(a_pos),hl
	ld	(a_pos+2),hl
aj1:	ld	bc,300
	call	ar_posrd
	ld	a,h
	or	l
	ret	z
	ld	a,(VBUF)
	cp	60h
	ret	nz
	ld	a,(VBUF+1)
	cp	0EAh
	ret	nz
	ld	hl,(VBUF+2)
	ld	a,h
	or	l
	ret	z
	ld	bc,280
	or	a
	sbc	hl,bc
	ret	nc
	ld	a,(VBUF+10)
	ld	(a_tmp+1),a
	ld	hl,VBUF+16
	ld	de,a_csz
	ld	bc,4
	ldir
	ld	hl,VBUF+20
	ld	de,a_osz
	ld	bc,4
	ldir
	ld	hl,VBUF+24
	ld	de,a_ecrc
	ld	bc,4
	ldir
	ld	a,1
	ld	(a_cf),a
	ld	a,(a_tmp+1)
	cp	2
	jr	nz,aj0
	ld	hl,0
	ld	(a_csz),hl
	ld	(a_csz+2),hl
aj0:	ld	hl,VBUF+12
	ld	de,a_tm
	ld	bc,4
	ldir
	ld	a,(VBUF+9)
	ld	c,11
	or	a
	jr	nz,aj2
	ld	c,0
aj2:	cp	1
	jr	c,aj3
	cp	4
	jr	nc,aj3
	ld	c,4
aj3:	cp	4
	jr	nz,aj4
	ld	c,5
aj4:	ld	a,c
	ld	(a_meth),a
	ld	a,(VBUF+4)
	ld	l,a
	ld	h,0
	ld	de,VBUF+4
	add	hl,de
	ld	a,100
	ld	(a_nm),a
	push	hl
	ld	b,0
aj5:	ld	a,(hl)
	or	a
	jr	z,aj6
	inc	hl
	inc	b
	jr	aj5
aj6:	pop	hl
	ld	a,b
	call	ar_nm
; data start: after header, its CRC and the extended headers
	ld	hl,(VBUF+2)
	ld	bc,8
	add	hl,bc
	ld	c,l
	ld	b,h
	call	ar_off
	ld	hl,(a_off)
	ld	(a_dot),hl
	ld	hl,(a_off+2)
	ld	(a_nx),hl
aj7:	ld	hl,(a_dot)
	ld	de,(a_nx)
	ld	bc,2
	call	ar_rd
	ld	hl,(VBUF)
	ld	a,h
	or	l
	jr	z,aj8
	ld	bc,6
	add	hl,bc
	ex	de,hl
	ld	hl,(a_dot)
	add	hl,de
	ld	(a_dot),hl
	jr	nc,aj7
	ld	hl,(a_nx)
	inc	hl
	ld	(a_nx),hl
	jr	aj7
aj8:	ld	hl,(a_dot)
	ld	bc,2
	add	hl,bc
	ld	(a_off),hl
	ld	hl,(a_nx)
	jr	nc,aj9
	inc	hl
aj9:	ld	(a_off+2),hl
	ld	a,(a_tmp+1)
	cp	2
	jr	z,aj10
	cp	3
	jr	z,aj10
	cp	4
	jr	nc,aj10
	call	ar_add
	ret	c
aj10:	call	ar_nextp
	jp	aj1

; ---------------------------------------------------------------- list screen
ar_draw:
	ld	a,C_HD
	ld	(fcol),a
	ld	hl,0
	ld	de,2
	ld	bc,512
	ld	a,12
	call	rcx
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,VLEFT
	ld	(tx),hl
	ld	hl,3
	ld	(ty),hl
	ld	hl,(rent)
	call	puts
	ld	a,(a_top)
	ld	(a_i),a
	ld	hl,VY0
	ld	(a_y),hl
	ld	a,(a_rows)
	ld	(a_ln),a
adl:	call	ar_row
	ld	hl,(a_y)
	ld	de,11
	add	hl,de
	ld	(a_y),hl
	ld	hl,a_i
	inc	(hl)
	ld	hl,a_ln
	dec	(hl)
	jr	nz,adl
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,0
	ld	de,(v_iy)
	ld	bc,512
	ld	a,12
	call	rcx
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,VLEFT
	ld	(tx),hl
	ld	hl,(v_iy)
	ld	(ty),hl
	ld	hl,(a_msg)
	ld	a,h
	or	l
	jr	nz,adm
	ld	hl,a_hint
adm:	push	hl
	ld	hl,0
	ld	(a_msg),hl
	pop	hl
	jp	puts

ar_row:	ld	a,(a_i)
	ld	hl,a_sel
	cp	(hl)
	ld	a,C_BG
	ld	b,C_TX
	ld	c,C_T2
	jr	nz,rw1
	ld	a,C_AC
	ld	b,C_DK
	ld	c,C_DK
rw1:	ld	(fcol),a
	ld	a,b
	ld	(tcol),a
	ld	a,c
	ld	(a_tmp),a
	ld	hl,0
	ld	de,(a_y)
	ld	bc,512
	ld	a,11
	call	rcx
	ld	a,(a_i)
	ld	hl,a_n
	ld	hl,a_n
	cp	(hl)
	ret	nc
	call	ar_tst
	jr	z,rw2
	ld	hl,0
	ld	(tx),hl
	ld	hl,(a_y)
	ld	(ty),hl
	ld	hl,a_star
	call	puts
rw2:	ld	a,(a_i)
	call	ar_rec
	ld	(a_cur),hl
	ld	hl,(a_y)
	ld	(ty),hl
	ld	hl,VLEFT
	ld	(tx),hl
	ld	hl,(a_cur)
	ld	de,12
	add	hl,de
	call	puts
	ld	a,(a_tmp)
	ld	(tcol),a
	ld	hl,250
	ld	(tx),hl
	ld	hl,(a_cur)
	ld	de,40
	add	hl,de
	call	ar_pn
	ld	hl,340
	ld	(tx),hl
	ld	hl,(a_cur)
	ld	de,44
	add	hl,de
	call	ar_pn
	ld	hl,440
	ld	(tx),hl
	ld	hl,(a_cur)
	ld	de,52
	add	hl,de
	ld	l,(hl)
	ld	h,0
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	de,t_mt
	add	hl,de
	jp	puts
; HL -> 32 bit value : draw it as decimal
ar_pn:	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	inc	hl
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ld	h,b
	ld	l,c
	call	fmt32
	ld	hl,sbuf
	jp	puts
t_mt:	db	"Store",0,0,0
	db	"Defl",0,0,0,0
	db	"lh5",0,0,0,0,0
	db	"lh?",0,0,0,0,0
	db	"ARJ1-3",0,0
	db	"ARJ4",0,0,0,0
	db	"lh6/7",0,0,0
	db	"pm2",0,0,0,0,0
	db	"pm1",0,0,0,0,0
	db	"lz5",0,0,0,0,0
	db	"lzs",0,0,0,0,0
	db	"?",0,0,0,0,0,0,0
	db	"lh1",0,0,0,0,0
a_star:	db	"*",0
	include	"ovs_arc.inc"
ar_mlt:	dw	17
	db	11
ar_mln:	db	0
	dw	a_sel,a_top,a_n
	db	0
