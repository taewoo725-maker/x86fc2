; ================================================================ slot 10: editor file I/O (open, detect, convert, save)
; k_edit opens and converts the file, then continues in slot 5 (ed_main).  ed_sv saves and returns to slot 5 (ed_ret).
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
hk_xon	equ	EV+216
hk_st	equ	EV+217
hk_cho	equ	EV+218
hk_jung	equ	EV+219
hk_jong	equ	EV+220
hk_c	equ	EV+221
e_up	equ	EV+224
e_ui	equ	EV+226
e_ur	equ	EV+228
EB	equ	EV+230
e_bm	equ	EV+208
e_cbn	equ	EV+210
e_bf	equ	EV+212
e_nup	equ	EV+213
e_svx	equ	EV+123
e_sr	equ	EV+124

; ---------------------------------------------------------------- F3
k_edit:	xor	a
	ld	(e_nup),a
	ld	(e_bf),a
	ld	(e_cbn),a
	ld	(e_cbn+1),a
	ld	(e_ui),a
	ld	(e_ui+1),a
	ld	(e_ur),a
	ld	(e_ur+1),a
	ld	(hk_xon),a
	ld	(hk_st),a
	ld	(KANAST),a
	call	cur_entry
	jp	c,kl0
	call	is_dir
	jp	nz,kl0
	call	cur_panel
	ld	hl,(rent)
	ld	de,e_path
	call	mkpath
	ld	de,e_path
	ld	a,1
	ld	c,F_OPEN
	call	BDOS
	or	a
	jr	z,ke_o
	ld	hl,e_vf
	jp	msg_end
ke_o:	ld	a,b
	ld	(e_h),a
	ld	hl,0
	add	hl,sp
	ld	de,-1280
	add	hl,de
	ld	(e_lim),hl
	ld	hl,0
	ld	de,0
	ld	a,(e_h)
	ld	b,a
	ld	a,2
	ld	c,F_SEEK
	call	BDOS
	ld	a,d
	or	e
	jr	nz,ke_big
	ld	(e_sz),hl
	ld	hl,(e_lim)
	ld	de,EB+64
	or	a
	sbc	hl,de
	ld	de,(e_sz)
	or	a
	sbc	hl,de
	jr	c,ke_big
	ld	hl,(e_lim)
	ld	de,(e_sz)
	or	a
	sbc	hl,de
	ld	(e_raw),hl
	ld	hl,0
	ld	de,0
	ld	a,(e_h)
	ld	b,a
	xor	a
	ld	c,F_SEEK
	call	BDOS
	ld	hl,(e_sz)
	ld	a,h
	or	l
	jr	z,ke_r
	ld	a,(e_h)
	ld	b,a
	ld	de,(e_raw)
	ld	c,F_READ
	call	BDOS
	cp	0C7h
	jr	z,ke_r
	or	a
	jr	z,ke_r
	call	ke_cl
	ld	hl,e_vf
	jp	msg_end
ke_big:	call	ke_cl
	ld	hl,e_big
	jp	msg_end
ke_cl:	ld	a,(e_h)
	ld	b,a
	ld	c,F_CLOSE
	jp	BDOS
ke_r:	call	ke_cl
	call	e_det
	ld	a,(e_enc)
	or	a
	jr	nz,ke_c
	ld	hl,(e_sz)
	ld	d,h
	ld	e,l
	srl	h
	rr	l
	add	hl,de
	add	hl,de
	ld	de,(e_lim)
	push	hl
	ld	hl,EB+64
	ex	de,hl
	or	a
	sbc	hl,de
	pop	de
	or	a
	sbc	hl,de
	jr	nc,ke_c
	ld	hl,e_bigk
	jp	msg_end
ke_c:	call	e_conv
	ld	hl,EB
	ld	(e_cp),hl
	ld	(e_top),hl
	xor	a
	ld	(e_hs),a
	ld	(e_dirty),a
	ld	(e_gc),a
	ld	(e_kgc),a
	ld	(e_saved),a
	ld	(e_pl),a
	ld	(e_pat),a
	ld	(e_or),a
	ld	(EV+212),a		; e_bf : no block
	ld	(EV+213),a		; e_nup
	ld	(EV+215),a		; e_hin : the Hangul automaton writes into the text, not the search line
	ld	(EV+216),a		; hk_xon : English
	ld	(EV+217),a		; hk_st
	ld	hl,0
	ld	(e_msg),hl
	jp	ed_gmain

ed_sv:	xor	a
	ld	(e_ui),a
	ld	(e_ui+1),a
	ld	(e_ur),a
	ld	(e_ur+1),a
	call	e_save
	ld	(e_sr),a
	jp	ed_gback

; write the text back : NZ = failed (message set)
e_save:	ld	de,e_path
	xor	a
	ld	b,0
	ld	c,F_CREATE
	call	dosx
	or	a
	jp	nz,es_fail
	ld	a,b
	ld	(e_h),a
	ld	hl,EB
	ld	de,VBUF
	ld	a,(e_bom)
	or	a
	jr	z,es_f
	ld	a,0EFh
	ld	(de),a
	inc	de
	ld	a,0BBh
	ld	(de),a
	inc	de
	ld	a,0BFh
	ld	(de),a
	inc	de
es_f:	push	de
	ld	de,(e_end)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	pop	de
	jr	nc,es_fin
	ld	a,d
	cp	high(VBUF+2040)
	jr	c,es_ok
	jr	nz,es_fl
	ld	a,e
	cp	low(VBUF+2040)
	jr	c,es_ok
es_fl:	call	es_wr
	jr	nz,es_fail
	ld	de,VBUF
es_ok:	ld	a,(hl)
	inc	hl
	cp	0Ah
	jr	nz,es_n
	ld	a,(e_crlf)
	or	a
	ld	a,0Ah
	jr	z,es_p
	ld	a,0Dh
	ld	(de),a
	inc	de
	ld	a,0Ah
	jr	es_p
es_n:	cp	80h
	jr	c,es_p
	ld	c,a
	ld	a,(e_enc)
	or	a
	ld	a,c
	jr	nz,es_p
	cp	0E0h
	jr	c,es_q
	cp	0F0h
	jr	nc,es_q
	dec	hl
	ld	(e_o),de
	call	e_cp3
	push	hl
	call	e_map
	ld	de,(e_o)
	pop	hl
	jr	es_f
es_q:	ld	a,'?'
es_p:	ld	(de),a
	inc	de
	jr	es_f
es_fin:	call	es_wr
	jr	nz,es_fail
	ld	a,(e_h)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	xor	a
	ld	(e_dirty),a
	inc	a
	ld	(e_saved),a
	ld	hl,e_okm
	ld	(e_msg),hl
	xor	a
	ret
es_fail:
	ld	hl,e_sf
	ld	(e_msg),hl
	or	1
	ret
; write VBUF..DE : NZ = error
es_wr:	push	hl
	ld	hl,-VBUF
	add	hl,de
	ld	a,h
	or	l
	jr	z,sw_ok
	ld	a,(e_h)
	ld	b,a
	ld	de,VBUF
	ld	c,F_WRITE
	call	BDOS
	pop	hl
	or	a
	ret
sw_ok:	pop	hl
	xor	a
	ret

; DE = code point -> bytes to (e_o) in EUC-KR
e_map:	ld	a,d
	cp	0F8h
	jr	nz,em1
	ld	a,e
	cp	80h
	jr	c,em1
	jp	e_pb
em1:	push	de
	ld	hl,-0AC00h
	add	hl,de
	jr	nc,em_u
	ld	bc,11172
	push	hl
	or	a
	sbc	hl,bc
	pop	hl
	jr	nc,em_u
	ld	(e_tg),hl
	pop	de
	call	e_bs
	jr	c,em_q
	call	e_d94
	ld	d,l
	ld	a,c
	add	a,0B0h
	call	e_pb
	ld	a,d
	add	a,0A1h
	jp	e_pb
em_u:	pop	de
	ld	hl,-0E000h
	add	hl,de
	jr	nc,em_q
	ld	bc,8836
	push	hl
	or	a
	sbc	hl,bc
	pop	hl
	jr	nc,em_q
	call	e_d94
	ld	d,l
	ld	a,c
	add	a,0A1h
	call	e_pb
	ld	a,d
	add	a,0A1h
	jp	e_pb
em_q:	ld	a,'?'
e_pb:	ld	hl,(e_o)
	ld	(hl),a
	inc	hl
	ld	(e_o),hl
	ret
; HL / 94 -> C = quotient, L = remainder
e_d94:	ld	de,94
	ld	c,0
ed9:	or	a
	sbc	hl,de
	jr	c,ed9e
	inc	c
	jr	ed9
ed9e:	add	hl,de
	ret
; binary search of (e_tg) in the VRAM table of Hangul indices : carry = not found, else HL = slot number
e_bs:	ld	hl,0
	ld	(e_lo),hl
	ld	hl,2349
	ld	(e_hi),hl
ebs1:	ld	hl,(e_hi)
	ld	de,(e_lo)
	or	a
	sbc	hl,de
	ret	c
	ld	hl,(e_lo)
	ld	de,(e_hi)
	add	hl,de
	srl	h
	rr	l
	ld	(e_tmp),hl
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
	ld	hl,(e_tg)
	or	a
	sbc	hl,de
	jr	z,ebs9
	jr	c,ebs2
	ld	hl,(e_tmp)
	inc	hl
	ld	(e_lo),hl
	jr	ebs1
ebs2:	ld	hl,(e_tmp)
	ld	a,h
	or	l
	jr	nz,ebs3
	scf
	ret
ebs3:	dec	hl
	ld	(e_hi),hl
	jr	ebs1
ebs9:	ld	hl,(e_tmp)
	or	a
	ret

; ---------------------------------------------------------------- load: detect, convert
; the raw file is at (e_raw), (e_sz) bytes
e_det:	ld	hl,(e_raw)
	ld	bc,(e_sz)
	ld	a,1
	ld	(e_enc),a
	xor	a
	ld	(e_bom),a
	ld	(e_crlf),a
edt1:	ld	a,b
	or	c
	jr	z,edt9
	ld	a,(hl)
	inc	hl
	dec	bc
	cp	80h
	jr	c,edt1
	cp	0C2h
	jr	c,edtb
	ld	d,1
	cp	0E0h
	jr	c,edtc
	inc	d
	cp	0F0h
	jr	c,edtc
	inc	d
	cp	0F5h
	jr	nc,edtb
edtc:	ld	a,b
	or	c
	jr	z,edtb
	ld	a,(hl)
	and	0C0h
	cp	80h
	jr	nz,edtb
	inc	hl
	dec	bc
	dec	d
	jr	nz,edtc
	jr	edt1
edtb:	xor	a
	ld	(e_enc),a
	ret
edt9:	ld	hl,(e_sz)
	ld	de,3
	or	a
	sbc	hl,de
	ret	c
	ld	hl,(e_raw)
	ld	a,(hl)
	cp	0EFh
	ret	nz
	inc	hl
	ld	a,(hl)
	cp	0BBh
	ret	nz
	inc	hl
	ld	a,(hl)
	cp	0BFh
	ret	nz
	ld	a,1
	ld	(e_bom),a
	ret

; raw -> EB (UTF-8, LF only), sets (e_end)
e_conv:	ld	hl,(e_raw)
	ld	bc,(e_sz)
	ld	de,EB
	ld	a,(e_bom)
	or	a
	jr	z,ecv1
	inc	hl
	inc	hl
	inc	hl
	dec	bc
	dec	bc
	dec	bc
ecv1:	ld	a,b
	or	c
	jp	z,ecv9
	ld	a,(hl)
	inc	hl
	dec	bc
	cp	0Dh
	jr	nz,ecv3
	ld	a,b
	or	c
	ld	a,0Dh
	jr	z,ecv3
	ld	a,(hl)
	cp	0Ah
	ld	a,0Dh
	jr	nz,ecv3
	ld	a,1
	ld	(e_crlf),a
	jr	ecv1
ecv3:	cp	80h
	jr	c,ecvw
	ld	(e_tmp),a
	ld	a,(e_enc)
	or	a
	ld	a,(e_tmp)
	jr	nz,ecvw
	ld	(e_o),de
	ld	a,b
	or	c
	jr	z,ecvl
	ld	a,(hl)
	cp	0A1h
	jr	c,ecvl
	cp	0FFh
	jr	nc,ecvl
	ld	a,(e_tmp)
	cp	0A1h
	jr	c,ecvl
	cp	0FEh
	jr	nc,ecvl
	ld	a,(hl)
	inc	hl
	dec	bc
	ld	(e_i),a
	push	hl
	push	bc
	call	e_euc
	pop	bc
	pop	hl
	jr	ecvp
ecvl:	ld	a,(e_tmp)
	ld	e,a
	ld	d,0F8h
ecvp:	push	hl
	push	bc
	call	e_p3
	pop	bc
	pop	hl
	ld	de,(e_o)
	jp	ecv1
ecvw:	ld	(de),a
	inc	de
	jp	ecv1
ecv9:	ld	(e_end),de
	ret

; lead (e_tmp) and trail (e_i) byte of an EUC-KR pair -> DE = code point (Hangul block, else private use U+E000..)
e_euc:	ld	a,(e_tmp)
	sub	0B0h
	jr	c,eu_p
	cp	25
	jr	nc,eu_p
	ld	b,a
	ld	hl,0
	ld	de,94
	inc	b
eu1:	dec	b
	jr	z,eu2
	add	hl,de
	jr	eu1
eu2:	ld	a,(e_i)
	sub	0A1h
	ld	e,a
	ld	d,0
	add	hl,de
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
	ld	a,d
	cp	2Bh
	jr	c,eu5
	jr	nz,eu_p
	ld	a,e
	cp	0A4h
	jr	nc,eu_p
eu5:	ld	hl,0AC00h
	add	hl,de
	ex	de,hl
	ret
eu_p:	ld	a,(e_tmp)
	sub	0A1h
	ld	b,a
	ld	hl,0
	ld	de,94
	inc	b
eu3:	dec	b
	jr	z,eu4
	add	hl,de
	jr	eu3
eu4:	ld	a,(e_i)
	sub	0A1h
	ld	e,a
	ld	d,0
	add	hl,de
	ld	de,0E000h
	add	hl,de
	ex	de,hl
	ret
; DE = code point -> 3 UTF-8 bytes at (e_o)
e_p3:	ld	a,d
	rrca
	rrca
	rrca
	rrca
	and	0Fh
	or	0E0h
	call	e_pb
	ld	a,d
	add	a,a
	add	a,a
	ld	c,a
	ld	a,e
	rlca
	rlca
	and	3
	or	c
	and	3Fh
	or	80h
	call	e_pb
	ld	a,e
	and	3Fh
	or	80h
	jp	e_pb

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
	include	"ovs_edio.inc"
