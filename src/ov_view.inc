
; ================================================================ slot 2: F1 help, F2 text viewer
; viewer: UTF-8 / EUC-KR auto detect, line scroll, page, find.  Reads the file in 4000-byte chunks into VBUF.
VLEFT	equ	6
VRIGHT	equ	504
VY0	equ	17
WV	equ	VBUF+VBSZ
wv_p	equ	WV		; buffer pointer
wv_e	equ	WV+2		; end of valid data
wv_n	equ	WV+4		; pointer after the decoded char
wv_x	equ	WV+6
wv_y	equ	WV+8
wv_dry	equ	WV+10
wv_eof	equ	WV+11
wv_enc	equ	WV+12		; 0 = EUC-KR, 1 = UTF-8
wv_h	equ	WV+13
wv_rows	equ	WV+14
wv_l1	equ	WV+15		; bytes of the first row
wv_pg	equ	WV+17		; bytes of the first rows-1 rows
wv_top	equ	WV+19		; 32 bit file offset of the first row
wv_size	equ	WV+23
wv_min	equ	WV+27		; 0, or 3 after a UTF-8 BOM
wv_len	equ	WV+28
wv_msg	equ	WV+30
wv_pl	equ	WV+31
wv_cnt	equ	WV+32
wv_t	equ	WV+34
wv_ok	equ	WV+38
wv_bad	equ	WV+40
wv_i	equ	WV+41
wv_cur	equ	WV+42
wv_un	equ	WV+44
wv_st	equ	WV+46
wv_nn	equ	WV+50
wv_ci	equ	WV+142
wv_cl	equ	WV+144
wv_w	equ	WV+145
wv_pat	equ	WV+52		; 26 bytes
wv_str	equ	WV+81		; 60 bytes
wv_sl	equ	WV+146		; length of the search bytes wv_sb
wv_dir	equ	WV+147		; 0 = first search (from the first row), 1 = next, 2 = previous
wv_q	equ	WV+148		; 2: previous : number of start positions
wv_hit	equ	WV+150		; 2: previous : the last match in the chunk
wv_sb	equ	WV+152		; 40: the text in the encoding of the file, ASCII upper case

; ---------------------------------------------------------------- F2
k_view:	call	cur_entry
	jp	c,kl0
	call	is_dir
	jp	nz,kl0
	call	cur_panel
	ld	hl,(rent)
	ld	de,specbuf
	call	mkpath
	ld	de,specbuf
	ld	a,1
	ld	c,F_OPEN
	call	BDOS
	or	a
	jr	z,vo_ok
	ld	hl,s_vfail
	jp	msg_end
vo_ok:	ld	a,b
	ld	(wv_h),a
	call	fk_hide
	xor	a
	ld	(wv_pl),a
	ld	(wv_pat),a
	ld	hl,0
	ld	de,0
	ld	a,(wv_h)
	ld	b,a
	ld	a,2
	ld	c,F_SEEK
	call	BDOS
	ld	(wv_size),hl
	ld	(wv_size+2),de
	ld	hl,0
	ld	(wv_top),hl
	ld	(wv_top+2),hl
	ld	(wv_l1),hl
	ld	(wv_pg),hl
	xor	a
	ld	(wv_min),a
	ld	(wv_msg),a
	ld	(wv_dry),a
	call	vw_ld
	call	vw_det
	ld	hl,(v_iy)
	ld	de,VY0
	or	a
	sbc	hl,de
	ld	b,0
vo_d:	ld	de,11
	or	a
	sbc	hl,de
	jr	c,vo_r
	inc	b
	jr	vo_d
vo_r:	ld	a,b
	cp	34
	jr	c,vo_s
	ld	a,34
vo_s:	ld	(wv_rows),a
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,(v_ht)
	ld	(fh8),hl
	ld	hl,0
	ld	de,0
	ld	bc,512
	call	rcxh
vk_dr:	call	vw_draw
vk_l:	call	dkey
	or	a
	jr	nz,vk_k
	ei
	halt
	jr	vk_l
vk_k:	call	up_a			; letter keys in either case
	cp	1Bh
	jp	z,vk_x
	cp	'Q'
	jp	z,vk_x
	cp	1Fh
	jp	z,vk_dn
	cp	1Eh
	jp	z,vk_up
	cp	1Ch
	jp	z,vk_pd
	cp	20h
	jp	z,vk_pd
	cp	0Dh
	jp	z,vk_pd
	cp	1Dh
	jp	z,vk_pu
	cp	0Bh
	jp	z,vk_hm
	cp	'E'
	jp	z,vk_en
	cp	'U'
	jp	z,vk_u
	cp	'/'
	jr	z,vk_f
	cp	06h			; Ctrl+F
	jr	z,vk_f
	cp	15h			; F3
	ld	b,1
	jr	z,vk_s
	cp	'N'
	jr	z,vk_s
	inc	b
	cp	'P'
	jr	nz,vk_l
vk_s:	ld	a,(wv_pl)
	or	a
	jr	z,vk_f
	ld	a,b
	jr	vk_go
vk_f:	call	vw_inp
	jp	z,vk_dr
	xor	a
vk_go:	ld	(wv_dir),a
	call	vw_find
	jp	vk_dr
vk_dn:	ld	de,(wv_l1)
	call	vw_adv
	jp	vk_dr
vk_pd:	ld	de,(wv_pg)
	call	vw_adv
	jp	vk_dr
vk_up:	call	vw_up
	jp	vk_dr
vk_pu:	ld	a,(wv_rows)
	dec	a
	ld	b,a
vk_p1:	push	bc
	call	vw_up
	pop	bc
	djnz	vk_p1
	jp	vk_dr
vk_hm:	ld	a,(wv_min)
	ld	l,a
	ld	h,0
	ld	(wv_top),hl
	ld	hl,0
	ld	(wv_top+2),hl
	jp	vk_dr
vk_en:	ld	hl,(wv_size)
	ld	(wv_top),hl
	ld	hl,(wv_size+2)
	ld	(wv_top+2),hl
	ld	a,(wv_rows)
	ld	b,a
	jr	vk_p1
vk_u:	ld	a,(wv_enc)
	xor	1
	ld	(wv_enc),a
	jp	vk_dr
vk_x:	ld	a,(wv_h)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	call	fk_show
	jp	draw_all_k

; ---------------------------------------------------------------- file access
; read wv_cnt bytes at the 32 bit position DE:HL into VBUF -> wv_len, wv_e (4 zero bytes follow)
vw_rd:	ld	a,(wv_h)
	ld	b,a
	xor	a
	ld	c,F_SEEK
	call	BDOS
	ld	hl,0
	ld	(wv_len),hl
	ld	a,(wv_h)
	ld	b,a
	ld	de,VBUF
	ld	hl,(wv_cnt)
	ld	c,F_READ
	call	BDOS
	cp	0C7h
	jr	z,vr_ok
	or	a
	jr	z,vr_ok
	ld	hl,0
vr_ok:	ld	(wv_len),hl
	ld	de,VBUF
	add	hl,de
	ld	(wv_e),hl
	xor	a
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	ret

; load the chunk at wv_top, set wv_eof
vw_ld:	ld	hl,4000
	ld	(wv_cnt),hl
	ld	hl,(wv_top)
	ld	de,(wv_top+2)
	call	vw_rd
	ld	hl,(wv_top)
	ld	bc,(wv_len)
	add	hl,bc
	ex	de,hl
	ld	hl,(wv_top+2)
	jr	nc,vl_a
	inc	hl
vl_a:	ld	bc,(wv_size+2)
	or	a
	sbc	hl,bc
	jr	c,vl_no
	jr	nz,vl_y
	ld	hl,(wv_size)
	ex	de,hl
	or	a
	sbc	hl,de
	jr	c,vl_no
vl_y:	ld	a,1
	jr	vl_s
vl_no:	xor	a
vl_s:	ld	(wv_eof),a
	ret

; guess the encoding from the first chunk
vw_det:	ld	hl,0
	ld	(wv_ok),hl
	xor	a
	ld	(wv_bad),a
	ld	(wv_enc),a
	ld	hl,VBUF
	ld	bc,(wv_len)
vt_l:	ld	a,b
	or	c
	jr	z,vt_e
	ld	a,(hl)
	inc	hl
	dec	bc
	cp	80h
	jr	c,vt_l
	cp	0C2h
	jr	c,vt_b
	ld	d,1
	cp	0E0h
	jr	c,vt_c
	inc	d
	cp	0F0h
	jr	c,vt_c
	inc	d
	cp	0F5h
	jr	nc,vt_b
vt_c:	ld	a,b
	or	c
	jr	z,vt_e
	ld	a,(hl)
	and	0C0h
	cp	80h
	jr	nz,vt_b
	inc	hl
	dec	bc
	dec	d
	jr	nz,vt_c
	push	hl
	ld	hl,(wv_ok)
	inc	hl
	ld	(wv_ok),hl
	pop	hl
	jr	vt_l
vt_b:	ld	a,1
	ld	(wv_bad),a
	jr	vt_l
vt_e:	ld	a,(wv_bad)
	or	a
	ret	nz
	ld	hl,(wv_ok)
	ld	a,h
	or	l
	ret	z
	ld	a,1
	ld	(wv_enc),a
	ld	hl,(VBUF)
	ld	de,0BBEFh
	or	a
	sbc	hl,de
	ret	nz
	ld	a,(VBUF+2)
	cp	0BFh
	ret	nz
	ld	a,3
	ld	(wv_min),a
	ld	(wv_top),a
	ret

; wv_top += DE unless that reaches the end of the file
vw_adv:	ld	a,d
	or	e
	ret	z
	ld	hl,(wv_top)
	add	hl,de
	ld	(wv_t),hl
	ld	hl,(wv_top+2)
	jr	nc,va1
	inc	hl
va1:	ld	(wv_t+2),hl
	ld	de,(wv_size+2)
	or	a
	sbc	hl,de
	jr	c,va_ok
	ret	nz
	ld	hl,(wv_t)
	ld	de,(wv_size)
	or	a
	sbc	hl,de
	ret	nc
va_ok:	ld	hl,(wv_t)
	ld	(wv_top),hl
	ld	hl,(wv_t+2)
	ld	(wv_top+2),hl
	ret

; wv_top = start of the row above
vw_up:	ld	hl,(wv_top+2)
	ld	a,h
	or	l
	jr	nz,vu_k
	ld	hl,(wv_top)
	ld	a,(wv_min)
	ld	e,a
	ld	d,0
	or	a
	sbc	hl,de
	ret	c
	ret	z
	ld	hl,(wv_top)
	ld	de,1024
	or	a
	sbc	hl,de
	jr	c,vu_s
vu_k:	ld	hl,1024
	jr	vu_n
vu_s:	ld	hl,(wv_top)
vu_n:	ld	(wv_cnt),hl
	ex	de,hl
	ld	hl,(wv_top)
	or	a
	sbc	hl,de
	ld	(wv_t),hl
	ld	hl,(wv_top+2)
	jr	nc,vu_h
	dec	hl
vu_h:	ld	(wv_t+2),hl
	ld	hl,(wv_t)
	ld	de,(wv_t+2)
	call	vw_rd
	ld	bc,(wv_len)
	ld	a,b
	or	c
	ret	z
	ld	hl,(wv_e)
	dec	hl
	ld	a,(hl)
	cp	0Ah
	jr	nz,vu_f
	dec	hl
vu_f:	ld	de,VBUF
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	c,vu_none
	ld	a,(hl)
	cp	0Ah
	jr	z,vu_lf
	dec	hl
	jr	vu_f
vu_lf:	inc	hl
	jr	vu_L
vu_none:
	ld	hl,VBUF
	ld	a,(wv_enc)
	or	a
	jr	z,vu_L
vu_y:	ld	de,(wv_e)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	nc,vu_L
	ld	a,(hl)
	and	0C0h
	cp	80h
	jr	nz,vu_L
	inc	hl
	jr	vu_y
vu_L:	ld	(wv_p),hl
	ld	a,1
	ld	(wv_dry),a
	ld	(wv_eof),a
vu_s2:	ld	hl,(wv_p)
	ld	(wv_cur),hl
	call	vw_line
	ld	hl,(wv_p)
	ld	de,(wv_e)
	or	a
	sbc	hl,de
	jr	c,vu_s2
	xor	a
	ld	(wv_dry),a
	ld	hl,(wv_cur)
	ld	de,VBUF
	or	a
	sbc	hl,de
	ex	de,hl
	ld	hl,(wv_t)
	add	hl,de
	ld	(wv_top),hl
	ld	hl,(wv_t+2)
	jr	nc,vu_t
	inc	hl
vu_t:	ld	(wv_top+2),hl
	ld	a,h
	or	l
	ret	nz
	ld	a,(wv_min)
	ld	e,a
	ld	d,0
	ld	hl,(wv_top)
	or	a
	sbc	hl,de
	ret	nc
	ld	hl,(wv_min)
	ld	h,0
	ld	(wv_top),hl
	ret

; ---------------------------------------------------------------- one display row at wv_p (wv_dry = 1: only measure)
vw_line:
	ld	hl,VLEFT
	ld	(wv_x),hl
vn_c:	ld	hl,(wv_p)
	ld	de,(wv_e)
	or	a
	sbc	hl,de
	ret	nc
	ld	hl,(wv_p)
	ld	a,(hl)
	cp	0Ah
	jp	z,vn_lf
	cp	9
	jp	z,vn_tab
	cp	20h
	jp	c,vn_skip
	ld	hl,(wv_e)
	ld	de,(wv_p)
	or	a
	sbc	hl,de
	ld	de,4
	or	a
	sbc	hl,de
	jr	nc,vn_ok
	ld	a,(wv_eof)
	or	a
	ret	z
vn_ok:	ld	a,(wv_enc)
	or	a
	jr	nz,vn_u8
	ld	hl,(wv_p)
	call	getch
	ld	(wv_n),hl
	jr	vn_w
vn_u8:	call	vw_u8
vn_w:	ld	(wv_cl),a
	cp	2
	jr	z,vn_h
	ld	a,b
	ld	(wv_ci),a
	ld	l,b
	ld	h,0
	ld	de,latadv
	add	hl,de
	ld	a,(hl)
	jr	vn_w2
vn_h:	ld	(wv_ci),de
	ld	a,HADV
vn_w2:	ld	(wv_w),a
	ld	c,a
	ld	b,0
	ld	hl,(wv_x)
	add	hl,bc
	ld	de,VRIGHT
	or	a
	sbc	hl,de
	ret	nc
	ld	a,(wv_dry)
	or	a
	jr	nz,vn_adv
	ld	hl,(wv_x)
	ld	(tx),hl
	ld	hl,(wv_y)
	ld	(ty),hl
	ld	a,(wv_cl)
	cp	2
	jr	z,vn_dh
	ld	a,(wv_ci)
	call	put_lat
	jp	vn_adv
vn_dh:	ld	de,(wv_ci)
	call	put_han
vn_adv:	ld	a,(wv_w)
	ld	c,a
	ld	b,0
	ld	hl,(wv_x)
	add	hl,bc
	ld	(wv_x),hl
	ld	hl,(wv_n)
	ld	(wv_p),hl
	jp	vn_c
vn_lf:	ld	hl,(wv_p)
	inc	hl
	ld	(wv_p),hl
	ret
vn_skip:
	ld	hl,(wv_p)
	inc	hl
	ld	(wv_p),hl
	jp	vn_c
vn_tab:	ld	hl,(wv_p)
	inc	hl
	ld	(wv_p),hl
	ld	hl,(wv_x)
	ld	de,VLEFT+24
vn_t1:	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	c,vn_t2
	push	hl
	ld	hl,24
	add	hl,de
	ex	de,hl
	pop	hl
	jr	vn_t1
vn_t2:	ld	(wv_x),de
	jp	vn_c

; UTF-8 char at (wv_p) -> like getch: A = 1 (B = latin index) / 2 (DE = Hangul index), (wv_n) = next byte
vw_u8:	ld	hl,(wv_p)
	ld	a,(hl)
	inc	hl
	cp	80h
	jr	c,vd_a
	cp	0C0h
	jr	c,vd_q
	cp	0E0h
	jr	c,vd_2
	cp	0F0h
	jr	c,vd_3
	inc	hl
	inc	hl
vd_2:	inc	hl
	jr	vd_q
vd_3:	ex	de,hl
	and	0Fh
	ld	l,a
	ld	h,0
	call	vd_s6
	ld	a,(de)
	inc	de
	and	3Fh
	or	l
	ld	l,a
	call	vd_s6
	ld	a,(de)
	inc	de
	and	3Fh
	or	l
	ld	l,a
	ex	de,hl
	ld	(wv_n),hl
	ld	hl,-0AC00h
	add	hl,de
	jr	nc,vd_q2
	push	hl
	ld	de,11172
	or	a
	sbc	hl,de
	pop	de
	jr	nc,vd_q2
	ld	a,2
	ret
vd_s6:	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ret
vd_a:	ld	(wv_n),hl
	sub	20h
	cp	95
	jr	c,vd_l
	jr	vd_q2
vd_q:	ld	(wv_n),hl
vd_q2:	ld	a,'?'-20h
vd_l:	ld	b,a
	ld	a,1
	ret

; ---------------------------------------------------------------- draw the whole screen
vw_draw:
	call	vw_ld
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
	ld	hl,(tx)
	ld	de,12
	add	hl,de
	ld	(tx),hl
	ld	a,C_T2
	ld	(tcol),a
	ld	hl,t_euc
	ld	a,(wv_enc)
	or	a
	jr	z,vd_t
	ld	hl,t_u8
vd_t:	call	puts
	ld	a,C_TX
	ld	(tcol),a
	ld	hl,VBUF
	ld	(wv_p),hl
	ld	hl,0
	ld	(wv_l1),hl
	ld	(wv_pg),hl
	xor	a
	ld	(wv_dry),a
	ld	(wv_i),a
	ld	hl,VY0
	ld	(wv_y),hl
vr_l:	ld	a,C_BG
	ld	(fcol),a
	ld	hl,0
	ld	de,(wv_y)
	ld	bc,512
	ld	a,11
	call	rcx
	ld	a,(wv_i)
	cp	1
	jr	nz,vr_n1
	ld	hl,(wv_p)
	ld	de,VBUF
	or	a
	sbc	hl,de
	ld	(wv_l1),hl
vr_n1:	ld	b,a
	ld	a,(wv_rows)
	dec	a
	cp	b
	jr	nz,vr_n2
	ld	hl,(wv_p)
	ld	de,VBUF
	or	a
	sbc	hl,de
	ld	(wv_pg),hl
vr_n2:	call	vw_line
	ld	hl,(wv_y)
	ld	de,11
	add	hl,de
	ld	(wv_y),hl
	ld	a,(wv_i)
	inc	a
	ld	(wv_i),a
	ld	hl,wv_rows
	cp	(hl)
	jr	c,vr_l
	call	vw_foot
	ld	hl,150
	ld	(tx),hl
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,t_vh
	ld	a,(wv_msg)
	or	a
	jr	z,vf_h
	ld	hl,t_nf
	xor	a
	ld	(wv_msg),a
vf_h:	jp	puts

; footer line: clear, "<K>K/<K>K" at the left
vw_foot:
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,0
	ld	de,(v_iy)
	ld	bc,512
	ld	a,12
	call	rcx
	ld	de,wv_str
	ld	hl,wv_top
	call	vw_k
	ld	a,'/'
	ld	(de),a
	inc	de
	ld	hl,wv_size
	call	vw_k
	xor	a
	ld	(de),a
	ld	a,C_T2
	ld	(tcol),a
	ld	hl,VLEFT
	ld	(tx),hl
	ld	hl,(v_iy)
	ld	(ty),hl
	ld	hl,wv_str
	jp	puts

; HL -> 32 bit value, DE = dest : "<value in K>K", DE advances
vw_k:	push	de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	ld	a,d
	rrca
	rrca
	and	3Fh
	ld	h,b
	ld	l,c
	call	vd_s6
	ld	e,a
	ld	d,0
	add	hl,de
	pop	de
	ld	a,h
	or	l
	jr	nz,vk_nz
	ld	a,'0'
	ld	(de),a
	inc	de
	jr	vk_kk
vk_nz:	call	put_dec16
vk_kk:	ld	a,'K'
	ld	(de),a
	inc	de
	ret

; ---------------------------------------------------------------- find
; wv_dir 0: from the first row on, 1: from the second row on, 2: the last match before the first row.
; found -> wv_top = row of the hit, else wv_msg = 1
vw_find:
	call	vw_conv
	ld	a,(wv_dir)
	cp	2
	jp	z,vq_back
	ld	hl,(wv_top)
	ld	de,0
	or	a
	jr	z,vq_0
	ld	de,(wv_l1)
vq_0:	add	hl,de
	ld	(wv_st),hl
	ld	hl,(wv_top+2)
	jr	nc,vq_a
	inc	hl
vq_a:	ld	(wv_st+2),hl
vq_l:	ld	hl,(wv_size+2)
	ld	de,(wv_st+2)
	or	a
	sbc	hl,de
	jr	c,vq_nf
	jr	nz,vq_rd
	ld	hl,(wv_size)
	ld	de,(wv_st)
	or	a
	sbc	hl,de
	jr	z,vq_nf
	jr	c,vq_nf
vq_rd:	call	vq_read
	jr	c,vq_nf
	ld	(wv_nn),hl
	ld	b,h
	ld	c,l
	ld	hl,VBUF
vq_p:	call	vq_cmp
	jr	z,vq_hit
	inc	hl
	dec	bc
	ld	a,b
	or	c
	jr	nz,vq_p
	ld	hl,(wv_len)
	ld	de,4000
	or	a
	sbc	hl,de
	jr	c,vq_nf
	ld	hl,(wv_st)
	ld	de,(wv_nn)
	add	hl,de
	ld	(wv_st),hl
	ld	hl,(wv_st+2)
	jr	nc,vq_b
	inc	hl
vq_b:	ld	(wv_st+2),hl
	jp	vq_l
vq_nf:	ld	a,1
	ld	(wv_msg),a
	ret
; wv_top = 1 + the hit (for a wide first character its last byte), then the row holding that byte
vq_hit:	ld	de,VBUF
	or	a
	sbc	hl,de
	ex	de,hl
	ld	hl,(wv_st)
	add	hl,de
	ld	bc,0
	jr	nc,vq_h1
	inc	bc
vq_h1:	ld	a,(wv_sb)
	cp	80h
	ld	de,1
	jr	c,vq_h2
	inc	de
	ld	a,(wv_enc)
	or	a
	jr	z,vq_h2
	inc	de
vq_h2:	add	hl,de
	ld	(wv_top),hl
	ld	hl,(wv_st+2)
	adc	hl,bc
	ld	(wv_top+2),hl
	jp	vw_up

; backwards: chunks ending at Q (= first row, then the start of the chunk before), match starts below Q
vq_back:
	ld	hl,(wv_top)
	ld	(wv_st),hl
	ld	hl,(wv_top+2)
	ld	(wv_st+2),hl
vb_l:	ld	hl,(wv_st)
	ld	de,(wv_st+2)
	ld	a,h
	or	l
	or	d
	or	e
	jp	z,vq_nf
	ld	a,(wv_sl)		; S = Q - (4000 - (len - 1)), not below 0
	dec	a
	ld	e,a
	ld	d,0
	ld	hl,4000
	or	a
	sbc	hl,de
	ld	b,h
	ld	c,l
	ld	hl,(wv_st)
	sbc	hl,bc
	ld	de,(wv_st+2)
	jr	nc,vb_s
	ld	a,d
	or	e
	jr	nz,vb_d
	ld	bc,(wv_st)		; less than a chunk before Q
	ld	hl,0
	jr	vb_s
vb_d:	dec	de
vb_s:	ld	(wv_q),bc		; Q - S
	ld	(wv_st),hl
	ld	(wv_st+2),de
	call	vq_read
	jp	c,vq_nf
	ld	de,(wv_q)		; start positions = min(n - len + 1, Q - S)
	sbc	hl,de
	jr	nc,vb_m
	add	hl,de
	ex	de,hl
vb_m:	ld	b,d
	ld	c,e
	ld	hl,0
	ld	(wv_hit),hl
	ld	hl,VBUF
vb_p:	call	vq_cmp
	jr	nz,vb_x
	ld	(wv_hit),hl
vb_x:	inc	hl
	dec	bc
	ld	a,b
	or	c
	jr	nz,vb_p
	ld	hl,(wv_hit)
	ld	a,h
	or	l
	jp	nz,vq_hit
	jr	vb_l

; read 4000 bytes at wv_st -> HL = number of start positions, carry = the text does not fit
vq_read:
	ld	hl,4000
	ld	(wv_cnt),hl
	ld	hl,(wv_st)
	ld	de,(wv_st+2)
	call	vw_rd
	ld	hl,(wv_len)
	ld	a,(wv_sl)
	ld	e,a
	ld	d,0
	or	a
	sbc	hl,de
	ret	c
	inc	hl
	or	a
	ret
; HL = position : Z = the text is here (HL, BC kept)
vq_cmp:	push	bc
	push	hl
	ld	a,(wv_sl)
	ld	b,a
	ld	de,wv_sb
vq_c:	ld	a,(hl)
	call	up_a
	ld	c,a
	ld	a,(de)
	cp	c
	jr	nz,vq_x
	inc	hl
	inc	de
	djnz	vq_c
vq_x:	pop	hl
	pop	bc
	ret

; wv_pat (ASCII / EUC-KR) -> wv_sb / wv_sl in the encoding shown now, ASCII upper case
vw_conv:
	ld	hl,wv_pat
	ld	de,wv_sb
vc_l:	ld	a,(hl)
	or	a
	jr	z,vc_e
	cp	80h
	jr	nc,vc_h
	call	up_a
	jr	vc_1
vc_h:	ld	a,(wv_enc)
	or	a
	jr	nz,vc_u
	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	ld	a,(hl)
vc_1:	ld	(de),a
	inc	hl
	inc	de
	jr	vc_l
vc_u:	push	de
	call	getch			; A = 2 : DE = syllable - AC00h
	pop	bc
	push	hl
	cp	2
	jr	nz,vc_q
	ld	hl,0AC00h
	add	hl,de
	ld	a,h			; UTF-8 : E0+(U>>12), 80+((U>>6)&3F), 80+(U&3F)
	rrca
	rrca
	rrca
	rrca
	and	0Fh
	or	0E0h
	ld	(bc),a
	inc	bc
	ld	a,l
	rlca
	rlca
	and	3
	ld	e,a
	ld	a,h
	and	0Fh
	add	a,a
	add	a,a
	or	e
	or	80h
	ld	(bc),a
	inc	bc
	ld	a,l
	and	3Fh
	or	80h
	jr	vc_p
vc_q:	ld	a,'?'
vc_p:	ld	(bc),a
	inc	bc
	pop	hl
	ld	e,c
	ld	d,b
	jr	vc_l
vc_e:	ld	hl,-wv_sb
	add	hl,de
	ld	a,l
	ld	(wv_sl),a
	ret

; read a search text in the footer line (Tab or the Han/Eng key: Hangul, two-set): Z = nothing entered
vw_inp:	xor	a
	ld	(wv_pl),a
	ld	(wv_pat),a
	ld	(x_xon),a
	ld	(x_st),a
	ld	hl,wv_pat
	ld	(x_buf),hl
	ld	hl,wv_pl
	ld	(x_lenp),hl
	ld	a,24
	ld	(x_max),a
vi_d:	ld	a,C_BG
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
	ld	hl,t_find
	call	puts
	ld	a,C_TX
	ld	(tcol),a
	ld	hl,wv_pat
	call	puts
	ld	hl,460
	ld	(tx),hl
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,e_me
	ld	a,(x_xon)
	or	a
	jr	z,vi_m
	ld	hl,e_mh
vi_m:	call	puts
vi_k:	call	dkey
	or	a
	jr	nz,vi_g
	ld	a,(x_kana)
	or	a
	jr	nz,vi_tg
	ei
	halt
	jr	vi_k
vi_tg:	xor	a
	ld	(x_kana),a
	ld	(x_st),a
	ld	a,(x_xon)
	xor	1
	ld	(x_xon),a
	call	hx_led
	jr	vi_d
vi_g:	cp	9
	jr	z,vi_tg
	cp	0Dh
	jr	z,vi_ok
	cp	1Bh
	jr	z,vi_no
	cp	8
	jr	z,vi_bs
	cp	20h
	jr	c,vi_k
	cp	7Fh
	jr	nc,vi_k
	ld	c,a
	ld	a,(x_xon)
	or	a
	jr	z,vi_as
	ld	a,c
	push	bc
	call	hx_key
	pop	bc
	jp	c,vi_d
vi_as:	ld	a,(wv_pl)
	cp	24
	jr	nc,vi_k
	ld	e,a
	ld	d,0
	ld	hl,wv_pat
	add	hl,de
	ld	(hl),c
	inc	hl
	ld	(hl),0
	inc	a
	ld	(wv_pl),a
	jp	vi_d
vi_bs:	ld	a,(x_st)
	or	a
	jr	z,vi_b1
	call	hx_cbs
	jp	vi_d
vi_b1:	ld	a,(wv_pl)
	or	a
	jp	z,vi_k
	dec	a
	ld	e,a
	ld	d,0
	ld	hl,wv_pat
	add	hl,de
	bit	7,(hl)			; a Hangul syllable is two bytes
	jr	z,vi_b2
	dec	a
	dec	hl
vi_b2:	ld	(hl),0
	ld	(wv_pl),a
	jp	vi_d
vi_no:	call	esc_up
	xor	a
	ld	(wv_pl),a
	ld	(wv_pat),a
vi_ok:	call	hx_off
	ld	a,(wv_pl)
	or	a
	ret

; ---------------------------------------------------------------- F1 help
k_help:	ld	a,C_BG
	ld	(fcol),a
	ld	hl,(v_ht)
	ld	(fh8),hl
	ld	hl,0
	ld	de,0
	ld	bc,512
	call	rcxh
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,10
	ld	(tx),hl
	ld	hl,4
	ld	(ty),hl
	ld	hl,t_h0
	call	puts
	ld	a,C_TX
	ld	(tcol),a
	ld	de,22
	inc	hl
kh_l:	ld	a,(hl)
	or	a
	jr	z,kh_w
	push	de
	ld	(ty),de
	ld	de,10
	ld	(tx),de
	call	puts
	inc	hl
	pop	de
	push	hl
	ld	hl,13
	add	hl,de
	ex	de,hl
	pop	hl
	jr	kh_l
kh_w:	call	dkey
	or	a
	jr	nz,kh_x
	ei
	halt
	jr	kh_w
kh_x:	call	kilbuf
	jp	draw_all_k

	include	"ovs_view.inc"
