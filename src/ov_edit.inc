
; ================================================================ slot 5: F3 text editor
; The whole file is held in memory as UTF-8 (LF line ends).  EUC-KR files are converted when opened and converted back
; on save (symbols and hanja outside the Hangul block are kept bit for bit through the private-use area U+E000..,
; stray bytes through U+F880..).  CRLF files are written back as CRLF, a UTF-8 BOM is kept.
; Keys: arrows, Home, Select (line end), Ctrl+P/Ctrl+N page, BS, Del, Enter, Tab, Ctrl+S save, Ctrl+F find, Esc leave.
VLEFT	equ	6
KANAST	equ	0FCACh
VRIGHT	equ	504
VY0	equ	17
EV	equ	VBUF+VBSZ
e_cp	equ	EV
e_top	equ	EV+2
e_end	equ	EV+4
e_lim	equ	EV+6
e_p	equ	EV+8
e_x	equ	EV+10
e_y	equ	EV+12
e_nxp	equ	EV+14
e_hs	equ	EV+16
e_rows	equ	EV+17
e_cr	equ	EV+18
e_or	equ	EV+19
e_full	equ	EV+20
e_dirty	equ	EV+21
e_enc	equ	EV+22
e_bom	equ	EV+23
e_crlf	equ	EV+24
e_gc	equ	EV+25
e_kgc	equ	EV+26
e_ccol	equ	EV+27
e_sk	equ	EV+28
e_ty	equ	EV+29
e_ci	equ	EV+30
e_cd	equ	EV+31
e_w	equ	EV+33
e_past	equ	EV+35
e_msg	equ	EV+36
e_h	equ	EV+38
e_sz	equ	EV+39
e_raw	equ	EV+41
e_o	equ	EV+43
e_lo	equ	EV+45
e_hi	equ	EV+47
e_tg	equ	EV+49
e_pl	equ	EV+51
e_i	equ	EV+52
e_bad	equ	EV+53
e_pat	equ	EV+54
e_str	equ	EV+80
e_tmp	equ	EV+120
e_saved	equ	EV+122
e_path	equ	EV+128
e_bm	equ	EV+208
e_cbn	equ	EV+210
e_bf	equ	EV+212
e_nup	equ	EV+213
e_sl	equ	EV+214
e_hin	equ	EV+215
CB	equ	VBUF+2048
hk_xon	equ	EV+216
hk_st	equ	EV+217
hk_cho	equ	EV+218
hk_jung	equ	EV+219
hk_jong	equ	EV+220
hk_c	equ	EV+221
e_up	equ	EV+224
e_ui	equ	EV+226
e_ur	equ	EV+228
UB	equ	VBUF
EB	equ	EV+230

e_blo	equ	EV+222
e_bhi	equ	EV+125
e_svx	equ	EV+123
e_sr	equ	EV+124

ed_main:
	call	ul_init
	ld	hl,(v_iy)
	ld	de,VY0
	or	a
	sbc	hl,de
	ld	b,0
ke_d:	ld	de,11
	or	a
	sbc	hl,de
	jr	c,ke_s
	inc	b
	jr	ke_d
ke_s:	ld	a,b
	cp	34
	jr	c,ke_t
	ld	a,34
ke_t:	ld	(e_rows),a
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,(v_ht)
	ld	(fh8),hl
	ld	hl,0
	ld	de,0
	ld	bc,512
	call	rcxh
	call	e_head
	ld	a,1
	ld	(e_full),a

; ---------------------------------------------------------------- main loop
el_top:	call	e_brng
	call	e_fix
	ld	a,(e_full)
	or	a
	jr	z,el_p
	call	e_paint
	xor	a
	ld	(e_full),a
	jr	el_f
el_p:	ld	a,(e_bf)
	or	a
	jr	z,el_q
	ld	a,(e_cr)
	ld	hl,e_or
	sub	(hl)
	inc	a
	cp	3
	jr	c,el_q
	ld	a,1
	ld	(e_full),a
	jr	el_top
el_q:	ld	a,(e_or)
	call	e_rowi
	ld	a,(e_cr)
	ld	hl,e_or
	cp	(hl)
	jr	z,el_f
	call	e_rowi
el_f:	ld	a,(e_cr)
	ld	(e_or),a
	call	e_foot
e_key:	ld	e,0FFh
	ld	c,F_DIRIO
	call	BDOS
	or	a
	jr	nz,ek0
	ld	a,(KANAST)
	or	a
	jr	nz,ek_tg
	jp	em_poll
ek_tg:	xor	a
	ld	(KANAST),a
	ld	(hk_st),a
	ld	a,(hk_xon)
	xor	1
	ld	(hk_xon),a
	call	hk_led
	jp	el_top
ek0:	ld	c,a
	cp	9
	jr	z,ek_tg
	ld	a,(hk_xon)
	or	a
	jr	z,ek0n
	ld	a,c
	cp	8
	jr	nz,ek0a
	ld	a,(hk_st)
	or	a
	jr	z,ek0n
	call	hk_cbs
	jp	el_top
ek0a:	call	hk_key
	jp	c,el_top
ek0n:	xor	a
	ld	(hk_st),a
	ld	a,c
	call	e_selk			; Shift + cursor keys select (COM)
ek1:	cp	1Bh
	jp	z,e_esc
	cp	13h
	jp	z,e_sv
	cp	1Dh
	jp	z,a_lt
	cp	1Ch
	jp	z,a_rt
	cp	1Eh
	jp	z,a_upk
	cp	1Fh
	jp	z,a_dnk
	cp	0Bh
	jp	z,a_home
	cp	18h
	jp	z,a_end
	cp	10h
	jp	z,a_pgu
	cp	0Eh
	jp	z,a_pgd
	cp	08h
	jp	z,a_bs
	cp	7Fh
	jp	z,a_del
	cp	06h
	jp	z,a_find
	cp	07h
	jp	z,a_goto
	cp	1Ah
	jp	z,a_undo
	cp	19h
	jp	z,a_yl
	cp	04h
	jp	z,a_dup
	cp	12h
	jp	z,a_rep
	cp	02h
	jp	z,a_bm
	cp	03h
	jp	z,a_cpy
	cp	17h
	jp	z,a_cut
	cp	16h
	jp	z,a_pst
	cp	0Dh
	jr	nz,ek2
	ld	a,0Ah
	jr	ek3
ek2:	cp	20h
	jp	c,el_top
	cp	7Fh
	jp	nc,el_top
ek3:	push	af
	call	e_dsel
	pop	af
	call	e_ins
	jp	el_top

; a Shift selection is removed (typing replaces it, BS / Del delete it) : Z = it was removed
e_dsel:	ld	a,(e_bf)
	cp	2
	ret	nz
	call	e_blk
	jr	nc,eds1
	or	1			; empty or too big: nothing removed (NZ)
	ret
eds1:	ld	(e_cp),hl
	call	e_delw
	xor	a
	ld	(e_bf),a
	inc	a
	ld	(e_full),a
	xor	a
	ret

a_lt:	ld	hl,(e_cp)
	ld	de,EB
	or	a
	sbc	hl,de
	jp	z,el_top
	add	hl,de
	call	e_pv
	ld	(e_cp),hl
	jp	el_top
a_rt:	ld	hl,(e_cp)
	ld	de,(e_end)
	or	a
	sbc	hl,de
	jp	nc,el_top
	ld	hl,(e_cp)
	call	e_nx
	ld	(e_cp),hl
	jp	el_top
a_upk:	call	a_up
	jp	el_top
a_dnk:	call	a_dn
	jp	el_top
a_home:	ld	hl,(e_cp)
	call	e_ls
	ld	(e_cp),hl
	jp	el_top
a_end:	ld	hl,(e_cp)
	call	e_le
	ld	(e_cp),hl
	jp	el_top
a_pgu:	ld	a,(e_rows)
	dec	a
	ld	b,a
ap1:	push	bc
	call	a_up
	pop	bc
	djnz	ap1
	jp	el_top
a_pgd:	ld	a,(e_rows)
	dec	a
	ld	b,a
ap2:	push	bc
	call	a_dn
	pop	bc
	djnz	ap2
	jp	el_top
a_up:	ld	hl,(e_cp)
	call	e_ls
	ld	de,EB
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	ret	z
	dec	hl
	call	e_ls
	call	e_advg
	ld	(e_cp),hl
	ld	a,1
	ld	(e_kgc),a
	ret
a_dn:	ld	hl,(e_cp)
	call	e_le
	ld	de,(e_end)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	ret	nc
	inc	hl
	call	e_advg
	ld	(e_cp),hl
	ld	a,1
	ld	(e_kgc),a
	ret
a_bs:	call	e_dsel
	jp	z,el_top
	ld	hl,(e_cp)
	ld	de,EB
	or	a
	sbc	hl,de
	jp	z,el_top
	add	hl,de
	push	hl
	call	e_pv
	ld	(e_cp),hl
	pop	de
	ex	de,hl
	or	a
	sbc	hl,de
	ld	c,l
	ex	de,hl
	call	e_del
	jp	el_top
a_del:	call	e_dsel
	jp	z,el_top
	ld	hl,(e_cp)
	ld	de,(e_end)
	or	a
	sbc	hl,de
	jp	nc,el_top
	ld	hl,(e_cp)
	push	hl
	call	e_nx
	pop	de
	or	a
	sbc	hl,de
	ld	c,l
	ex	de,hl
	call	e_del
	jp	el_top


; ---------------------------------------------------------------- line / block commands
; Ctrl+Z undo, Shift+Ctrl+Z redo : the undo log lives in the COM (ul_key)
a_undo:	call	ul_key
	jp	el_top
; Ctrl+G : go to line
a_goto:	ld	hl,e_tgo
	call	e_inp
	jp	z,el_top
	ld	hl,e_pat
	ld	de,0
ag1:	ld	a,(hl)
	sub	'0'
	cp	10
	jr	nc,ag2
	push	hl
	ld	h,d
	ld	l,e
	add	hl,hl
	add	hl,hl
	add	hl,de
	add	hl,hl
	ld	e,a
	ld	d,0
	add	hl,de
	ex	de,hl
	pop	hl
	inc	hl
	jr	ag1
ag2:	xor	a
	ld	(e_pl),a
	ld	(e_pat),a
	ld	hl,EB
ag3:	dec	de
	ld	a,d
	or	e
	jr	z,ag4
	push	de
	call	e_le
	ld	de,(e_end)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	pop	de
	jr	nc,ag4
	inc	hl
	jr	ag3
ag4:	ld	(e_cp),hl
	ld	a,1
	ld	(e_kgc),a
	jp	el_top
; Ctrl+Y : delete the line
a_yl:	ld	hl,(e_cp)
	call	e_ls
	push	hl
	call	e_le
	ld	de,(e_end)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	nc,ay1
	inc	hl
ay1:	pop	de
	push	de
	or	a
	sbc	hl,de
	ld	b,h
	ld	c,l
	pop	hl
	ld	(e_cp),hl
	ld	a,b
	or	c
	jp	z,el_top
	call	e_delw
	ld	a,1
	ld	(e_full),a
	jp	el_top
; Ctrl+D : duplicate the line
a_dup:	ld	hl,(e_cp)
	call	e_ls
	push	hl
	call	e_le
	ld	(e_cp),hl
	pop	de
	push	de
	or	a
	sbc	hl,de
	push	hl
	ld	a,0Ah
	call	e_ins
	pop	bc
	pop	hl
	call	e_insb
	jp	el_top
; insert BC bytes from HL at the cursor
e_insb:	ld	(e_lo),hl
	ld	(e_hi),bc
	ld	hl,(e_end)
	add	hl,bc
	ld	de,(e_lim)
	or	a
	sbc	hl,de
	jr	c,ib1
	ld	hl,e_fulm
	ld	(e_msg),hl
	ret
ib1:	ld	hl,(e_lo)
	ld	de,(e_cp)
	ld	bc,(e_hi)
	call	ul_ins
	ld	hl,(e_end)
	ld	de,(e_cp)
	or	a
	sbc	hl,de
	push	hl
	ld	hl,(e_end)
	add	hl,bc
	dec	hl
	ex	de,hl
	ld	hl,(e_end)
	dec	hl
	pop	bc
	ld	a,b
	or	c
	jr	z,ib2
	lddr
ib2:	ld	hl,(e_lo)
	ld	de,(e_cp)
	ld	bc,(e_hi)
	ldir
	ld	bc,(e_hi)
	ld	hl,(e_cp)
	add	hl,bc
	ld	(e_cp),hl
	ld	hl,(e_end)
	add	hl,bc
	ld	(e_end),hl
	ld	a,1
	ld	(e_dirty),a
	ld	(e_full),a
	ret
; Ctrl+R : replace all from the cursor (ASCII text, case kept for the new text)
a_rep:	call	e_bpat
	jr	nz,ar0
	ld	hl,e_tfind
	call	e_inp
	jp	z,el_top
ar0:	ld	a,(e_pl)
	ld	(e_sl),a
	ld	hl,e_pat
	ld	de,UB
	ld	bc,26
	ldir
	xor	a
	ld	(e_pl),a
	ld	(e_pat),a
	inc	a
	ld	(e_nup),a
	ld	hl,e_trp
	call	e_inp
	push	af
	xor	a
	ld	(e_nup),a
	ld	(e_o),a
	pop	af
	jp	nz,ar1
	call	e_cbpat
	jp	z,el_top
ar1:	ld	hl,(e_cp)
	ld	de,UB
	ld	a,(e_sl)
	call	e_scan
	jp	c,ar9
	ld	(e_cp),hl
	ld	a,(e_o)
	or	a
	jp	m,ar2
	call	ar_q
	dec	a
	jp	z,ar1
	dec	a
	jp	z,ar9
ar2:	ld	a,(e_sl)
	ld	c,a
	ld	b,0
	call	e_delw
	ld	hl,e_pat
	ld	a,(e_pl)
	ld	c,a
	ld	b,0
	call	e_insb
	ld	hl,e_o
	set	0,(hl)
	jr	ar1
; one by one : mark the match, ask.  A = 0 replace (cursor at the match), 1 skip, 2 stop
ar_q:	ld	a,(e_sl)
	ld	c,a
	ld	b,0
	ld	hl,(e_cp)
	ld	(e_bm),hl
	add	hl,bc
	ld	(e_cp),hl
	ld	a,1
	ld	(e_bf),a
	ld	hl,e_rq
	ld	(e_msg),hl
	call	e_brng
	call	e_fix
	call	e_paint
	call	e_foot
aq_k:	call	dkey
	or	a
	jr	nz,aq_g
	ei
	halt
	jr	aq_k
aq_g:	call	up_a
	cp	'Y'
	jr	z,aq_y
	cp	'A'
	jr	z,aq_a
	cp	'N'
	jr	z,aq_n
	cp	1Bh
	jr	nz,aq_k
	ld	a,2
	jr	aq_x
aq_a:	ld	hl,e_o
	set	7,(hl)
aq_y:	ld	hl,(e_bm)
	ld	(e_cp),hl
	xor	a
	jr	aq_x
aq_n:	ld	a,1
aq_x:	ld	b,a
	xor	a
	ld	(e_bf),a
	inc	a
	ld	(e_full),a
	ld	a,b
	ret
ar9:	ld	hl,e_nf
	ld	a,(e_o)
	or	a
	jr	z,ar8
	ld	hl,e_rpd
ar8:	ld	(e_msg),hl
	ld	a,1
	ld	(e_full),a
	xor	a
	ld	(e_pl),a
	ld	(e_pat),a
	jp	el_top
; blocks : Ctrl+B mark, Ctrl+C copy, Ctrl+W cut, Ctrl+V paste (clipboard CB, 2047 bytes)
a_bm:	ld	hl,(e_cp)
	ld	(e_bm),hl
	ld	a,1
	ld	(e_bf),a
	ld	hl,e_bmk
	ld	(e_msg),hl
	jp	el_top
a_cpy:	call	e_blk
	jp	c,el_top
	call	e_tocb
	jp	el_top
a_cut:	call	e_blk
	jp	c,el_top
	push	hl
	push	bc
	call	e_tocb
	pop	bc
	pop	hl
	ld	(e_cp),hl
	call	e_delw
	ld	a,1
	ld	(e_full),a
	jp	el_top
a_pst:	ld	bc,(e_cbn)
	ld	a,b
	or	c
	jp	z,el_top
	ld	hl,CB
	call	e_insb
	jp	el_top
e_tocb:	ld	a,1
	ld	(e_full),a
	ld	(e_cbn),bc
	ld	de,CB
	ldir
	xor	a
	ld	(e_bf),a
	ld	hl,e_cpd
	ld	(e_msg),hl
	ret
; the marked block -> HL = start, BC = length ; carry = none / too big
e_blk:	ld	a,(e_bf)
	or	a
	jr	z,eb_no
	ld	hl,(e_bm)
	ld	de,(e_cp)
	or	a
	sbc	hl,de
	jr	nc,eb1
	ld	a,l
	cpl
	ld	l,a
	ld	a,h
	cpl
	ld	h,a
	inc	hl
	ld	b,h
	ld	c,l
	ld	hl,(e_bm)
	jr	eb2
eb1:	ld	b,h
	ld	c,l
	ld	hl,(e_cp)
eb2:	ld	a,b
	or	c
	jr	z,eb_no
	ld	a,b
	cp	8
	jr	nc,eb_big
	or	a
	ret
eb_no:	ld	de,e_nob
	jr	eb_m
eb_big:	ld	de,e_cbf
eb_m:	ld	(e_msg),de
	scf
	ret
; (e_lnum : line number of the cursor, lives in the COM next to e_selk)
; ---- Han/Eng lamp
bios:	ld	iy,(0FCC0h)
	call	001Ch
	ei
	ret
hk_led:	ld	a,15
	ld	ix,0096h
	call	bios
	and	7Fh
	ld	b,a
	ld	a,(hk_xon)
	or	a
	ld	a,b
	jr	nz,hl_s
	or	80h
hl_s:	ld	e,a
	ld	a,15
	ld	ix,0093h
	jp	bios
hk_off:	ld	a,(KANAST)
	ld	b,a
	ld	a,(hk_xon)
	or	b
	ret	z
	xor	a
	ld	(hk_xon),a
	ld	(KANAST),a
	jp	hk_led

; ---------------------------------------------------------------- edit primitives
; insert byte A at the cursor
e_ins:	ld	(e_tmp),a
	ld	hl,(e_end)
	ld	de,(e_lim)
	or	a
	sbc	hl,de
	jr	c,ei1
	ld	hl,e_fulm
	ld	(e_msg),hl
	ret
ei1:	ld	hl,e_tmp
	ld	de,(e_cp)
	ld	bc,1
	call	ul_ins
	ld	hl,(e_end)
	ld	de,(e_cp)
	or	a
	sbc	hl,de
	ld	b,h
	ld	c,l
	ld	hl,(e_end)
	ld	d,h
	ld	e,l
	dec	hl
	ld	a,b
	or	c
	jr	z,ei2
	lddr
ei2:	ld	hl,(e_cp)
	ld	a,(e_tmp)
	ld	(hl),a
	inc	hl
	ld	(e_cp),hl
	ld	hl,(e_end)
	inc	hl
	ld	(e_end),hl
	ld	a,1
	ld	(e_dirty),a
	ld	a,(e_tmp)
	cp	0Ah
	ret	nz
	ld	(e_full),a
	ret

; delete C bytes at HL
e_del:	ld	a,(hl)
	cp	0Ah
	jr	nz,ed1
	ld	a,1
	ld	(e_full),a
ed1:	ld	b,0
e_delw:	push	hl
	push	bc
	call	ul_del
	pop	bc
	pop	hl
e_delc:	ld	d,h
	ld	e,l
	add	hl,bc
	push	hl
	ld	hl,(e_end)
	or	a
	sbc	hl,bc
	ld	(e_end),hl
	or	a
	sbc	hl,de
	ld	b,h
	ld	c,l
	pop	hl
	ld	a,b
	or	c
	jr	z,ed2
	ldir
ed2:	ld	a,1
	ld	(e_dirty),a
	ret

; ---------------------------------------------------------------- text navigation
e_ls:	push	de
	ld	de,EB
els1:	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	z,els9
	dec	hl
	ld	a,(hl)
	cp	0Ah
	jr	nz,els1
	inc	hl
els9:	pop	de
	ret
e_le:	ld	de,(e_end)
ele1:	push	hl
	or	a
	sbc	hl,de
	pop	hl
	ret	nc
	ld	a,(hl)
	cp	0Ah
	ret	z
	inc	hl
	jr	ele1
e_nx:	ld	a,(hl)
	inc	hl
	cp	0C0h
	ret	c
	inc	hl
	cp	0E0h
	ret	c
	inc	hl
	cp	0F0h
	ret	c
	inc	hl
	ret
e_pv:	dec	hl
epv1:	ld	a,(hl)
	and	0C0h
	cp	80h
	ret	nz
	dec	hl
	jr	epv1
; HL = line start -> HL advanced by (e_gc) characters (not past the line)
e_advg:	ld	a,(e_gc)
	ld	b,a
ea1:	ld	a,b
	or	a
	ret	z
	ld	de,(e_end)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	ret	nc
	ld	a,(hl)
	cp	0Ah
	ret	z
	call	e_nx
	dec	b
	jr	ea1

; ---------------------------------------------------------------- character decoding
; HL = text pointer -> HL next, A = 1 (B = latin index) / 2 (DE = Hangul index) / 3 = line end
e_dec:	ld	a,(hl)
	cp	0Ah
	jr	z,dn
	cp	80h
	jr	c,da
	cp	0E0h
	jr	c,dsk
	cp	0F0h
	jr	nc,d4
	call	e_cp3
	push	hl
	ld	hl,-0AC00h
	add	hl,de
	jr	nc,dq2
	ld	bc,11172
	push	hl
	or	a
	sbc	hl,bc
	pop	hl
	jr	nc,dq2
	ex	de,hl
	pop	hl
	ld	a,2
	ret
dq2:	pop	hl
	jr	dq
dsk:	inc	hl
	cp	0C0h
	jr	c,dq
	inc	hl
	jr	dq
d4:	inc	hl
	inc	hl
	inc	hl
	inc	hl
dq:	ld	b,'?'-20h
	ld	a,1
	ret
da:	inc	hl
	sub	20h
	jr	nc,da2
	xor	a
	jr	dl
da2:	cp	95
	jr	nc,dq
dl:	ld	b,a
	ld	a,1
	ret
dn:	inc	hl
	ld	a,3
	ret
; HL at an E0..EF lead -> DE = code point, HL after the 3 bytes
e_cp3:	ld	a,(hl)
	inc	hl
	and	0Fh
	rlca
	rlca
	rlca
	rlca
	ld	d,a
	ld	a,(hl)
	inc	hl
	and	3Fh
	ld	c,a
	rrca
	rrca
	and	0Fh
	or	d
	ld	d,a
	ld	a,c
	rrca
	rrca
	and	0C0h
	ld	e,a
	ld	a,(hl)
	inc	hl
	and	3Fh
	or	e
	ld	e,a
	ret
; A = type (1/2), B = latin index -> A = advance
e_wid:	cp	2
	ld	a,HADV
	ret	z
	ld	l,b
	ld	h,0
	ld	de,latadv
	add	hl,de
	ld	a,(hl)
	ret

; ---------------------------------------------------------------- cursor position / scrolling
e_cx:	ld	hl,(e_cp)
	call	e_ls
	ld	(e_p),hl
	ld	a,(e_hs)
	ld	(e_sk),a
	ld	hl,VLEFT
	ld	(e_x),hl
ecx1:	ld	hl,(e_p)
	ld	de,(e_cp)
	or	a
	sbc	hl,de
	ret	nc
	ld	hl,(e_p)
	call	e_dec
	ld	(e_p),hl
	call	e_wid
	ld	c,a
	ld	a,(e_sk)
	or	a
	jr	z,ecx2
	dec	a
	ld	(e_sk),a
	jr	ecx1
ecx2:	ld	b,0
	ld	hl,(e_x)
	add	hl,bc
	ld	(e_x),hl
	jr	ecx1
; advance of the character under the cursor
e_cw:	ld	hl,(e_cp)
	ld	de,(e_end)
	or	a
	sbc	hl,de
	jr	nc,ecw5
	ld	hl,(e_cp)
	ld	a,(hl)
	cp	0Ah
	jr	z,ecw5
	call	e_dec
	jp	e_wid
ecw5:	ld	a,5
	ret

e_fix:	ld	hl,(e_cp)
	ld	de,(e_top)
	or	a
	sbc	hl,de
	jr	nc,ef1
	ld	hl,(e_cp)
	call	e_ls
	ld	(e_top),hl
	ld	a,1
	ld	(e_full),a
ef1:	ld	hl,(e_top)
	ld	bc,0
ef2:	ld	de,(e_cp)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	nc,ef4
	ld	a,(hl)
	inc	hl
	cp	0Ah
	jr	nz,ef2
	inc	bc
	jr	ef2
ef4:	ld	a,(e_rows)
	ld	e,a
	ld	d,0
	ld	h,b
	ld	l,c
	or	a
	sbc	hl,de
	jr	c,ef5
	ld	hl,(e_top)
	call	e_le
	inc	hl
	ld	(e_top),hl
	dec	bc
	ld	a,1
	ld	(e_full),a
	jr	ef4
ef5:	ld	a,c
	ld	(e_cr),a
	ld	hl,(e_cp)
	call	e_ls
	ld	(e_p),hl
	ld	b,0
ef6:	ld	hl,(e_p)
	ld	de,(e_cp)
	or	a
	sbc	hl,de
	jr	nc,ef7
	ld	hl,(e_p)
	call	e_nx
	ld	(e_p),hl
	inc	b
	jr	ef6
ef7:	ld	a,b
	ld	(e_ccol),a
	ld	a,(e_kgc)
	or	a
	jr	nz,ef8
	ld	a,b
	ld	(e_gc),a
ef8:	xor	a
	ld	(e_kgc),a
	ld	a,(e_hs)
	ld	c,a
	ld	a,b
	cp	c
	jr	nc,ef9
	and	0F8h
	ld	(e_hs),a
	ld	a,1
	ld	(e_full),a
ef9:	call	e_cx
	call	e_cw
	ld	c,a
	ld	b,0
	ld	hl,(e_x)
	add	hl,bc
	ld	de,VRIGHT
	or	a
	sbc	hl,de
	ret	c
	ld	a,(e_hs)
	add	a,8
	ld	(e_hs),a
	ld	a,1
	ld	(e_full),a
	jr	ef9

; ---------------------------------------------------------------- drawing
; HL = line start, (e_y) = row y -> HL = next line start, (e_past) = 1 after the last line
e_row:	ld	(e_p),hl
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,0
	ld	de,(e_y)
	ld	bc,512
	ld	a,11
	call	rcx
	ld	hl,VLEFT
	ld	(e_x),hl
	ld	a,(e_hs)
	ld	(e_sk),a
er_l:	ld	hl,(e_p)
	ld	de,(e_end)
	or	a
	sbc	hl,de
	jp	nc,er_end
	ld	hl,(e_p)
	call	e_dec
	ld	(e_nxp),hl
	ld	(e_ty),a
	cp	3
	jp	z,er_nl
	ld	a,b
	ld	(e_ci),a
	ld	(e_cd),de
	ld	a,(e_ty)
	call	e_wid
	ld	(e_w),a
	ld	a,(e_sk)
	or	a
	jp	z,er_d
	dec	a
	ld	(e_sk),a
	jp	er_nx
er_d:	ld	a,(e_w)
	ld	c,a
	ld	b,0
	ld	hl,(e_x)
	add	hl,bc
	ld	de,VRIGHT
	or	a
	sbc	hl,de
	jp	nc,er_clip
	ld	a,C_TX
	ld	(tcol),a
	ld	hl,(e_p)
	ld	de,(e_blo)
	or	a
	sbc	hl,de
	jr	c,er_cu
	ld	hl,(e_p)
	ld	de,(e_bhi)
	or	a
	sbc	hl,de
	jr	nc,er_cu
	ld	a,C_CY
	ld	(fcol),a
	ld	a,(e_w)
	ld	c,a
	ld	b,0
	ld	hl,(e_x)
	ld	de,(e_y)
	ld	a,11
	call	rcx
	ld	a,C_DK
	ld	(tcol),a
er_cu:	ld	hl,(e_p)
	ld	de,(e_cp)
	or	a
	sbc	hl,de
	jr	nz,er_t
	ld	a,C_AC
	ld	(fcol),a
	ld	a,(e_w)
	ld	c,a
	ld	b,0
	ld	hl,(e_x)
	ld	de,(e_y)
	ld	a,11
	call	rcx
	ld	a,C_DK
	ld	(tcol),a
er_t:	ld	hl,(e_x)
	ld	(tx),hl
	ld	hl,(e_y)
	ld	(ty),hl
	ld	a,(e_ty)
	cp	2
	jr	z,er_h
	ld	a,(e_ci)
	call	put_lat
	jr	er_ax
er_h:	ld	de,(e_cd)
	call	put_han
er_ax:	ld	a,(e_w)
	ld	c,a
	ld	b,0
	ld	hl,(e_x)
	add	hl,bc
	ld	(e_x),hl
er_nx:	ld	hl,(e_nxp)
	ld	(e_p),hl
	jp	er_l
er_clip:
	ld	hl,(e_p)
	call	e_le
	ld	(e_p),hl
	jp	er_l
er_nl:	call	e_eolc
	ld	hl,(e_nxp)
	ret
er_end:	call	e_eolc
	ld	a,1
	ld	(e_past),a
	ld	hl,(e_end)
	ret
; cursor block at the end of a line
e_eolc:	ld	hl,(e_p)
	ld	de,(e_cp)
	or	a
	sbc	hl,de
	ret	nz
	ld	a,C_AC
	ld	(fcol),a
	ld	hl,(e_x)
	ld	de,(e_y)
	ld	bc,5
	ld	a,11
	jp	rcx

e_paint:
	ld	hl,VY0
	ld	(e_y),hl
	xor	a
	ld	(e_past),a
	ld	(e_i),a
	ld	hl,(e_top)
epn1:	ld	a,(e_past)
	or	a
	jr	nz,epn2
	call	e_row
	jr	epn3
epn2:	push	hl
	call	e_blank
	pop	hl
epn3:	push	hl
	ld	hl,(e_y)
	ld	de,11
	add	hl,de
	ld	(e_y),hl
	pop	hl
	ld	a,(e_i)
	inc	a
	ld	(e_i),a
	ld	de,e_rows
	ex	de,hl
	cp	(hl)
	ex	de,hl
	jr	c,epn1
	ret
e_blank:
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,0
	ld	de,(e_y)
	ld	bc,512
	ld	a,11
	jp	rcx

; A = row index : redraw that row
e_rowi:	ld	(e_i),a
	ld	c,a
	ld	hl,VY0
	ld	de,11
eri1:	ld	a,c
	or	a
	jr	z,eri2
	add	hl,de
	dec	c
	jr	eri1
eri2:	ld	(e_y),hl
	ld	a,(e_i)
	ld	c,a
	ld	hl,(e_top)
eri3:	ld	a,c
	or	a
	jr	z,eri5
	call	e_le
	ld	de,(e_end)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	c,eri4
	jp	e_blank
eri4:	inc	hl
	dec	c
	jr	eri3
eri5:	jp	e_row

; ---------------------------------------------------------------- header / footer
e_head:	ld	a,C_HD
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
	ld	hl,e_teuc
	ld	a,(e_enc)
	or	a
	jr	z,eh1
	ld	hl,e_tu8
eh1:	jp	puts

e_foot:	ld	a,C_BG
	ld	(fcol),a
	ld	hl,0
	ld	de,(v_iy)
	ld	bc,512
	ld	a,12
	call	rcx
	ld	de,e_str
	ld	hl,t_ln
	call	copy_z
	push	de
	call	e_lnum
	pop	de
	call	e_num
	ld	a,' '
	ld	(de),a
	inc	de
	ld	hl,t_col
	call	copy_z
	ld	a,(e_ccol)
	inc	a
	ld	l,a
	ld	h,0
	call	e_num
	ld	a,' '
	ld	(de),a
	inc	de
	ld	hl,(e_end)
	ld	bc,-EB
	add	hl,bc
	ld	a,h
	rrca
	rrca
	and	3Fh
	ld	l,a
	ld	h,0
	call	e_num
	ld	a,'K'
	ld	(de),a
	inc	de
	xor	a
	ld	(de),a
	ld	a,C_T2
	ld	(tcol),a
	ld	hl,VLEFT
	ld	(tx),hl
	ld	hl,(v_iy)
	ld	(ty),hl
	ld	hl,e_str
	call	puts
	ld	a,(e_dirty)
	or	a
	jr	z,ef_nd
	ld	hl,118
	ld	(tx),hl
	ld	a,C_VI
	ld	(tcol),a
	ld	hl,e_mod
	call	puts
ef_nd:	ld	hl,160
	ld	(tx),hl
	ld	hl,e_en
	ld	a,(hk_xon)
	or	a
	jr	z,ef_h
	ld	hl,e_hn
ef_h:	call	puts
	ld	hl,180
	ld	(tx),hl
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,(e_msg)
	ld	a,h
	or	l
	jr	nz,ef_m
	ld	hl,e_hint
ef_m:	push	hl
	ld	hl,0
	ld	(e_msg),hl
	pop	hl
	jp	puts

; HL = number -> (DE++), 0 is written as "0"
e_num:	ld	a,h
	or	l
	jr	nz,en1
	ld	a,'0'
	ld	(de),a
	inc	de
	ret
en1:	jp	put_dec16

; ---------------------------------------------------------------- find
; ---------------------------------------------------------------- mouse in the text : click = cursor, drag = block
em_poll:
	ld	a,3
	ld	(mdlg),a
	call	mouse
	ld	c,a
	xor	a
	ld	(mdlg),a
	ld	a,c
	or	a
	jr	nz,em_ev
	ei
	halt
	jp	e_key
em_ev:	push	af
	call	em_pos
	pop	af
	cp	1
	jr	nz,em_dr
	ld	(e_cp),hl
	ld	(e_bm),hl
	ld	a,(e_bf)
	ld	(e_full),a
	xor	a
	ld	(e_bf),a
	jr	em_x
em_dr:	ld	(e_cp),hl
	ld	a,1
	ld	(e_bf),a
em_x:	xor	a
	ld	(e_kgc),a
	ld	(hk_st),a
	jp	el_top
; the pointer position -> HL = text position
em_pos:	ld	hl,(my)
	ld	de,VY0
	or	a
	sbc	hl,de
	jr	nc,ep_a
	ld	hl,0
ep_a:	ld	b,0
	ld	de,11
ep_b:	or	a
	sbc	hl,de
	jr	c,ep_c
	inc	b
	jr	ep_b
ep_c:	ld	a,(e_rows)
	dec	a
	cp	b
	jr	nc,ep_d
	ld	b,a
ep_d:	ld	hl,(e_top)
ep_1:	ld	a,b
	or	a
	jr	z,ep_2
	call	e_le
	ld	de,(e_end)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	nc,ep_e
	inc	hl
	dec	b
	jr	ep_1
ep_e:	ld	hl,(e_end)
	ret
ep_2:	ld	a,(e_hs)
	ld	(e_sk),a
	ld	de,VLEFT
	ld	(e_x),de
ep_3:	ld	(e_p),hl
	ld	de,(e_end)
	or	a
	sbc	hl,de
	jr	nc,ep_r
	ld	hl,(e_p)
	call	e_dec
	ld	(e_nxp),hl
	cp	3
	jr	z,ep_r
	call	e_wid
	ld	(e_w),a
	ld	a,(e_sk)
	or	a
	jr	z,ep_4
	dec	a
	ld	(e_sk),a
	jr	ep_5
ep_4:	ld	a,(e_w)
	ld	c,a
	ld	b,0
	ld	hl,(e_x)
	add	hl,bc
	ld	(e_x),hl
	ld	de,(mx)
	or	a
	sbc	hl,de
	jr	nc,ep_r
ep_5:	ld	hl,(e_nxp)
	jr	ep_3
ep_r:	ld	hl,(e_p)
	ret
; highlight range of the marked block -> e_blo, e_bhi (none: FFFFh)
e_brng:	ld	hl,0FFFFh
	ld	(e_blo),hl
	ld	(e_bhi),hl
	ld	a,(e_bf)
	or	a
	ret	z
	ld	hl,(e_bm)
	ld	de,(e_cp)
	or	a
	sbc	hl,de
	jr	c,eg1
	ld	(e_blo),de
	ld	hl,(e_bm)
	ld	(e_bhi),hl
	ret
eg1:	ld	hl,(e_bm)
	ld	(e_blo),hl
	ld	(e_bhi),de
	ret
; the marked block (1..24 bytes) -> search text e_pat / e_pl, mark cleared : NZ = taken
e_bpat:	ld	a,(e_bf)
	or	a
	ret	z
	call	e_blk
	jr	c,ep0
	ld	a,b
	or	a
	jr	nz,ep0
	ld	a,c
	cp	25
	jr	nc,ep0
	ld	(e_pl),a
	ld	b,a
	ld	de,e_pat
ep1:	ld	a,(hl)
	call	up_a
	ld	(de),a
	inc	hl
	inc	de
	djnz	ep1
	xor	a
	ld	(de),a
	ld	(e_bf),a
	inc	a
	ld	(e_full),a
	ret
ep0:	xor	a
	ret
; the clipboard (1..24 bytes) -> e_pat / e_pl : NZ = taken
e_cbpat:
	ld	bc,(e_cbn)
	ld	a,b
	or	a
	jr	nz,ep0
	ld	a,c
	or	a
	jr	z,ep0
	cp	25
	jr	nc,ep0
	ld	(e_pl),a
	ld	hl,CB
	ld	de,e_pat
	ldir
	xor	a
	ld	(de),a
	inc	a
	ret
a_find:	call	e_bpat
	jr	nz,af_g
	ld	hl,e_tfind
	call	e_inp
	jp	z,el_top
af_g:	ld	hl,(e_cp)
	inc	hl
	ld	de,e_pat
	ld	a,(e_pl)
	call	e_scan
	jr	c,af_nf
	ld	(e_cp),hl
	jp	el_top
af_nf:	ld	hl,e_nf
	ld	(e_msg),hl
	jp	el_top
; HL = start, DE = upper case pattern, A = its length -> NC: HL = match, C: not found
e_scan:	ld	(e_tmp),a
es_l:	ld	a,(e_tmp)
	ld	c,a
	ld	b,0
	push	hl
	add	hl,bc
	push	de
	ld	de,(e_end)
	or	a
	sbc	hl,de
	pop	de
	pop	hl
	jr	z,es_c
	ccf
	ret	c
es_c:	push	hl
	push	de
	ld	a,(e_tmp)
	ld	b,a
es_k:	ld	a,(hl)
	call	up_a
	ld	c,a
	ld	a,(de)
	cp	c
	jr	nz,es_x
	inc	hl
	inc	de
	djnz	es_k
	pop	de
	pop	hl
	or	a
	ret
es_x:	pop	de
	pop	hl
	inc	hl
	jr	es_l

; footer line input of the search text : Z = empty
e_inp:	ld	(e_tmp),hl
	ld	a,1
	ld	(e_hin),a
	xor	a
	ld	(hk_st),a
ei_d:	ld	a,C_BG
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
	ld	hl,(e_tmp)
	call	puts
	ld	a,C_TX
	ld	(tcol),a
	call	e_pps
	ld	hl,460
	ld	(tx),hl
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,e_me
	ld	a,(hk_xon)
	or	a
	jr	z,ei_m
	ld	hl,e_mh
ei_m:	call	puts
ei_k:	call	dkey
	or	a
	jr	nz,ei_g
	ld	a,(KANAST)
	or	a
	jr	z,ei_w
	jr	ei_tg
ei_w:	ei
	halt
	jr	ei_k
ei_tg:	xor	a
	ld	(KANAST),a
	ld	(hk_st),a
	ld	a,(hk_xon)
	xor	1
	ld	(hk_xon),a
	call	hk_led
	jp	ei_d
ei_g:	ld	c,a
	cp	9
	jr	z,ei_tg
ei_g1:	ld	a,(hk_xon)
	or	a
	jr	z,ei_n
	ld	a,c
	cp	8
	jr	nz,ei_h
	ld	a,(hk_st)
	or	a
	jr	z,ei_n
	call	hk_cbs
	jp	ei_d
ei_h:	ld	a,(e_pl)
	cp	22
	jr	nc,ei_n
	ld	a,c
	call	hk_key
	jp	c,ei_d
ei_n:	xor	a
	ld	(hk_st),a
	ld	a,c
	cp	0Dh
	jr	z,ei_ok
	cp	1Bh
	jr	z,ei_no
	cp	8
	jr	z,ei_bs
	cp	20h
	jr	c,ei_k
	cp	7Fh
	jr	nc,ei_k
	ld	b,a
	ld	a,(e_pl)
	cp	24
	jr	nc,ei_k
	ld	e,a
	ld	d,0
	ld	hl,e_pat
	add	hl,de
	ld	a,(e_nup)
	or	a
	ld	a,b
	call	z,up_a
	ld	(hl),a
	inc	hl
	ld	(hl),0
	ld	a,e
	inc	a
	ld	(e_pl),a
	jp	ei_d
ei_bs:	ld	a,(e_pl)
	or	a
	jp	z,ei_k
ei_b1:	dec	a
	ld	e,a
	ld	d,0
	ld	hl,e_pat
	add	hl,de
	ld	c,(hl)
	ld	(hl),0
	ld	a,c
	and	0C0h
	cp	80h
	ld	a,e
	jr	nz,ei_b2
	or	a
	jr	nz,ei_b1
ei_b2:	ld	(e_pl),a
	jp	ei_d
ei_no:	xor	a
	ld	(e_pl),a
	ld	(e_pat),a
ei_ok:	xor	a
	ld	(e_hin),a
	ld	(hk_st),a
	ld	a,(e_pl)
	or	a
	ret
; the pattern (UTF-8) at (tx),(ty)
e_pps:	ld	hl,e_pat
eps1:	ld	a,(hl)
	or	a
	ret	z
	call	e_dec
	push	hl
	cp	2
	jr	z,eps2
	ld	a,b
	call	put_lat
	jr	eps3
eps2:	call	put_han
eps3:	pop	hl
	jr	eps1

; ---------------------------------------------------------------- leave / save
e_esc:	ld	a,(e_dirty)
	or	a
	jr	z,e_exit
	ld	hl,e_ask
	ld	(e_msg),hl
	call	e_foot
ea_k:	call	dkey
	or	a
	jr	nz,ea_g
	ei
	halt
	jr	ea_k
ea_g:	call	up_a
	cp	'N'
	jr	z,e_exit
	cp	'Y'
	jr	z,ea_y
	cp	1Bh
	jp	z,el_top
	jr	ea_k
ea_y:	ld	a,1
	ld	(e_svx),a
	jp	ed_gsv
e_exit:
	call	hk_off
	call	kilbuf
	ld	a,(e_saved)
	or	a
	jp	z,draw_all_k
	call	reread
	jp	draw_all_k

e_sv:	xor	a
	ld	(e_svx),a
	jp	ed_gsv
; back from the save (slot 10): e_sr = 0 ok; e_svx = 1 : leave after a good save
ed_ret:	ld	a,(e_sr)
	or	a
	jp	nz,el_top
	ld	a,(e_svx)
	or	a
	jp	z,el_top
	jp	e_exit

; ---------------------------------------------------------------- Hangul automaton (dubeolsik)
; the char being composed is the last word of nm_u; state hk_st: 0 none, 1 initial only, 2 initial+medial, 3 +final
; A = key (a letter) : C = handled (redraw), NC = not handled
hk_key:	ld	c,a
	and	0DFh
	sub	'A'
	cp	26
	jp	nc,hk_no
	ld	b,a
	ld	a,c
	cp	'a'
	ld	hl,hk_map
	jr	nc,hk_l1
	ld	hl,hk_mapS
hk_l1:	ld	e,b
	ld	d,0
	add	hl,de
	ld	b,(hl)
	ld	a,b
	bit	7,a
	jr	nz,hk_vow
	ld	(hk_c),a
	ld	a,(hk_st)
	cp	2
	jr	z,hz_hc2
	cp	3
	jr	nz,hk_new
	ld	a,(hk_jong)
	ld	b,a
	ld	a,(hk_c)
	ld	c,a
	ld	hl,hk_cj
	ld	e,11
	call	ex_fab
	jr	nz,hk_new
	inc	hl
	inc	hl
	ld	a,(hl)
	ld	(hk_jong),a
	jp	hk_put
hz_hc2:	ld	a,(hk_c)
	ld	e,a
	ld	d,0
	ld	hl,hk_c2j
	add	hl,de
	ld	a,(hl)
	cp	0FFh
	jr	z,hk_new
	ld	(hk_jong),a
	ld	a,3
	ld	(hk_st),a
	jp	hk_put
hk_new:	ld	a,(hk_c)
	ld	(hk_cho),a
	ld	a,0FFh
	ld	(hk_jung),a
	xor	a
	ld	(hk_jong),a
	inc	a
	ld	(hk_st),a
	jp	hk_app
hk_vow:	and	7Fh
	ld	(hk_c),a
	ld	a,(hk_st)
	or	a
	jr	z,hz_hv_ie
	cp	1
	jr	z,hz_hv1
	cp	2
	jr	z,hz_hv2
	ld	a,(hk_jong)
	ld	b,a
	ld	hl,hk_cj
	ld	e,11
	call	ex_fr
	jr	nz,hz_hv3s
	ld	a,(hl)
	ld	(hk_jong),a
	inc	hl
	ld	c,(hl)
	jr	hz_hv3g
hz_hv3s:
	ld	a,(hk_jong)
	ld	e,a
	ld	d,0
	ld	hl,hk_j2c
	add	hl,de
	ld	c,(hl)
	xor	a
	ld	(hk_jong),a
hz_hv3g:
	push	bc
	call	hk_put
	pop	bc
	ld	a,c
	ld	(hk_cho),a
	jr	hz_hv_n2
hz_hv2:	ld	a,(hk_jung)
	ld	b,a
	ld	a,(hk_c)
	ld	c,a
	ld	hl,hk_cv
	ld	e,7
	call	ex_fab
	jr	nz,hz_hv_ie
	inc	hl
	inc	hl
	ld	a,(hl)
	ld	(hk_jung),a
	jp	hk_put
hz_hv1:	ld	a,(hk_c)
	ld	(hk_jung),a
	ld	a,2
	ld	(hk_st),a
	jp	hk_put
hz_hv_ie:
	ld	a,11
	ld	(hk_cho),a
hz_hv_n2:
	ld	a,(hk_c)
	ld	(hk_jung),a
	xor	a
	ld	(hk_jong),a
	ld	a,2
	ld	(hk_st),a
	jp	hk_app
hk_no:	xor	a
	ld	(hk_st),a
	or	a
	ret
; BS while composing: final -> medial -> initial -> the char
hk_cbs:	ld	a,(hk_st)
	cp	3
	jr	z,hz_hb3
	cp	2
	jr	z,hz_hb2
	xor	a
	ld	(hk_st),a
	ld	a,(e_hin)
	or	a
	jp	z,a_bs
	ld	a,(e_pl)
	sub	3
	ld	(e_pl),a
	ld	e,a
	ld	d,0
	ld	hl,e_pat
	add	hl,de
	ld	(hl),0
	ret
hz_hb3:	ld	a,(hk_jong)
	ld	b,a
	ld	hl,hk_cj
	ld	e,11
	call	ex_fr
	jr	nz,hz_hb3n
	ld	a,(hl)
	ld	(hk_jong),a
	jp	hk_put
hz_hb3n:
	xor	a
	ld	(hk_jong),a
	ld	a,2
	ld	(hk_st),a
	jp	hk_put
hz_hb2:	ld	a,(hk_jung)
	ld	b,a
	ld	hl,hk_cv
	ld	e,7
	call	ex_fr
	jr	nz,hz_hb2n
	ld	a,(hl)
	ld	(hk_jung),a
	jp	hk_put
hz_hb2n:
	ld	a,0FFh
	ld	(hk_jung),a
	ld	a,1
	ld	(hk_st),a
	jp	hk_put
; table search: HL = table (3-byte items), E = count : Z found, HL = item start
; hk_fab: first two bytes = B, C    hk_fr: third byte = B
hk_app:	ld	a,(e_hin)
	or	a
	jr	z,hka_t
	ld	a,(e_pl)
	add	a,3
	ld	(e_pl),a
	ld	e,a
	ld	d,0
	ld	hl,e_pat
	add	hl,de
	ld	(hl),0
	jr	hk_put
hka_t:	ld	a,0E0h
	call	e_ins
	ld	a,80h
	call	e_ins
	call	e_ins
hk_put:	call	ex_calc
	ld	a,(e_hin)
	or	a
	jr	z,hkp_t
	ld	a,(e_pl)
	sub	3
	ld	e,a
	ld	d,0
	ld	bc,e_pat
	ex	de,hl
	add	hl,bc
	ex	de,hl
	call	ex_w3
	scf
	ret
hkp_t:	ld	de,(e_cp)
	dec	de
	dec	de
	dec	de
	call	ex_w3
	ld	a,1
	ld	(e_dirty),a
	scf
	ret

t_col:	db	"Col ",0
t_ln:	db	"Ln ",0
