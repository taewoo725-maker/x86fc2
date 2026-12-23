
; ================================================================ slot 9: name dialog for F6 (rename) / F7 (new folder)
; The name is typed as UCS-2 (long names up to 31 chars, Hangul by a two-set (dubeolsik) automaton; the Han/Eng key or Tab switches).
; After Enter the name is checked and the 8.3 alias / long-name pieces are prepared; the file work is done in slot 0 (nm_fin).
; Han/Eng handling and the automaton come from X86FC 0.12.64 hanin.inc (the KANA key is taken over: KANAST is reset at once so the
; BIOS keeps giving ASCII letters).
	include	"namedef.inc"
hk_xon	equ	AVN+224
hk_st	equ	AVN+225
hk_cho	equ	AVN+226
hk_jung	equ	AVN+227
hk_jong	equ	AVN+228
hk_c	equ	AVN+229
nm_cs	equ	AVN+230
nm_key	equ	AVN+231
nm_tmp	equ	AVN+232		; 2
nm_lw	equ	AVN+234
nm_nd	equ	AVN+235
nm_ld	equ	AVN+236
nm_bad	equ	AVN+237
nm_be	equ	AVN+238
nm_es	equ	AVN+239
nm_k	equ	AVN+304
nm_j	equ	AVN+305
nm_x	equ	AVN+306
nm_p	equ	AVN+307		; 2
nm_cnt	equ	AVN+309		; 2
nm_idx	equ	AVN+311		; 2
KANAST	equ	0FCACh

k_mkdir:
	xor	a
	ld	(nm_mode),a
	ld	(nm_len),a
	ld	(nm_u),a
	ld	(nm_u+1),a
	ld	hl,s_mk
	jp	nm_st
k_ren:	call	cur_entry
	jp	c,kl0
	ld	hl,(rent)
	ld	a,(hl)
	cp	'.'
	jp	z,kl0
	ld	a,1
	ld	(nm_mode),a
	ld	hl,nm_u
	ld	de,nm_u+1
	ld	bc,211
	ld	(hl),0
	ldir
	ld	hl,(rent)
	ld	de,13
	add	hl,de
	bit	7,(hl)
	jr	z,kr_s
; long name: the pieces were read by slot 0 (k_ren0), nearest (= first part) first
	ld	a,(lfn_n)
	or	a
	jr	nz,kr_v
	ld	hl,s_toolong		; more than 8 pieces: the name cannot be shown in full, so it is not changed
	jp	msg_end
kr_v:	ld	ix,lfr
	ld	de,nm_u
	ld	c,a			; C = pieces
kr_p:	ld	hl,nm_off
	ld	b,13
kr_c:	push	hl
	ld	a,(hl)
	ld	(kr_i+2),a
	inc	a
	ld	(kr_h+2),a
kr_i:	ld	l,(ix+0)
kr_h:	ld	h,(ix+0)
	ld	a,h
	and	l
	inc	a
	jr	z,kr_d			; FFFF = padding after the end
	ld	a,h
	or	l
	jr	z,kr_d
	ex	de,hl
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ex	de,hl
	pop	hl
	inc	hl
	djnz	kr_c
	push	de
	ld	de,32
	add	ix,de
	pop	de
	dec	c
	jr	nz,kr_p
	jr	kr_n
kr_d:	pop	hl
	jr	kr_n
kr_s:	ld	hl,(rent)
	ld	de,nm_u
kr_a:	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	inc	de
	ld	a,(hl)
	or	a
	jr	nz,kr_a
kr_n:	ld	hl,nm_u
	ld	b,0
kr_l:	ld	a,(hl)
	inc	hl
	or	(hl)
	inc	hl
	jr	z,kr_e
	inc	b
	ld	a,b
	cp	NMMAX
	jr	c,kr_l
kr_e:	ld	a,b
	ld	(nm_len),a
	ld	hl,nm_u
	ld	de,nm_org
	ld	bc,212
	ldir
	ld	hl,s_rn
nm_st:	ld	(nm_ttl),hl
	ld	hl,0
	ld	(nm_msg),hl
	xor	a
	ld	(hk_xon),a
nm_again:
	xor	a
	ld	(hk_st),a
	call	nm_draw
nl_lp:	call	nl_kana
	call	dkey
	or	a
	jr	nz,nl_k
	ei
	halt
	jr	nl_lp
nl_k:	ld	c,a
	ld	hl,0
	ld	(nm_msg),hl
	ld	a,c
	cp	1Bh
	jp	z,nl_esc
	cp	0Dh
	jp	z,nl_ent
	cp	9
	jp	z,nl_tab
	cp	8
	jr	z,nl_bs
	cp	7Fh
	jr	z,nl_bs
	cp	20h
	jp	c,nl_lp
	cp	7Fh
	jp	nc,nl_lp
	ld	(nm_key),a
	ld	a,(hk_xon)
	or	a
	jr	z,nl_asc
	ld	a,(nm_key)
	call	hk_key
	jr	c,nl_re
nl_asc:	xor	a
	ld	(hk_st),a
	ld	a,(nm_len)
	cp	NMMAX
	jp	nc,nl_lp
	ld	a,(nm_key)
	ld	c,a
	ld	hl,nm_ill
	ld	b,9
nl_ci:	cp	(hl)
	jp	z,nl_lp
	inc	hl
	djnz	nl_ci
	ld	a,(nm_len)
	ld	e,a
	ld	d,0
	ld	hl,nm_u
	add	hl,de
	add	hl,de
	ld	(hl),c
	inc	hl
	xor	a
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	ld	hl,nm_len
	inc	(hl)
nl_re:	call	nm_draw
	jp	nl_lp
nl_bs:	ld	a,(hk_st)
	or	a
	jr	z,nb_p
	call	hk_cbs
	jr	nl_re
nb_p:	ld	a,(nm_len)
	or	a
	jp	z,nl_lp
	dec	a
	ld	(nm_len),a
	ld	e,a
	ld	d,0
	ld	hl,nm_u
	add	hl,de
	add	hl,de
	xor	a
	ld	(hl),a
	inc	hl
	ld	(hl),a
	jr	nl_re
nl_tab:	call	nl_tg
	jr	nl_re
nl_tg:	ld	a,(hk_xon)
	xor	1
	ld	(hk_xon),a
	xor	a
	ld	(hk_st),a
	jp	hk_led
nl_kana:
	ld	a,(KANAST)
	or	a
	ret	z
	xor	a
	ld	(KANAST),a
	call	nl_tg
	jp	nm_draw
nm_ill:	db	'\','/',':','*','?','"','<','>','|'
nl_esc:	xor	a
	ld	(nm_ok),a
nl_out:	call	hk_off
	jp	nm_f0

; ---------------------------------------------------------------- drawing
nm_draw:
	ld	hl,(nm_ttl)
	call	box_frame
	ld	a,C_HD
	ld	(fcol),a
	ld	hl,106
	ld	de,90
	ld	bc,300
	ld	a,13
	call	rcx
	ld	a,C_TX
	ld	(tcol),a
	ld	hl,110
	ld	(tx),hl
	ld	hl,91
	ld	(ty),hl
	ld	a,(nm_len)
	ld	hl,nm_u
	cp	22
	jr	c,nd1
	sub	21
	ld	e,a
	ld	d,0
	add	hl,de
	add	hl,de
nd1:	call	putu
	ld	a,C_AC
	ld	(fcol),a
	ld	hl,(tx)
	ld	de,91
	ld	bc,5
	ld	a,10
	call	rcx
	ld	a,C_CY
	ld	(tcol),a
	ld	hl,350
	ld	(tx),hl
	ld	hl,74
	ld	(ty),hl
	ld	hl,n_eng
	ld	a,(hk_xon)
	or	a
	jr	z,nd2
	ld	hl,n_han
nd2:	call	puts
	ld	a,C_CO
	ld	(tcol),a
	ld	de,106
	ld	(tx),de
	ld	de,108
	ld	(ty),de
	ld	hl,(nm_msg)
	ld	a,h
	or	l
	jr	nz,nd3
	ld	a,C_TX
	ld	(tcol),a
	ld	hl,n_hint
nd3:	jp	puts

; ---------------------------------------------------------------- Enter: check the name, prepare alias and pieces
nl_ent:	ld	a,(nm_len)
	or	a
	jp	z,nl_bad
	dec	a
	ld	e,a
	ld	d,0
	ld	hl,nm_u
	add	hl,de
	add	hl,de
	ld	a,(hl)
	inc	hl
	ld	b,(hl)
	ld	c,a
	ld	a,b
	or	a
	jr	nz,ne1
	ld	a,c
	cp	'.'
	jp	z,nl_bad
	cp	' '
	jp	z,nl_bad
ne1:	call	nm_dup
	cp	1
	jp	z,nl_dup
	cp	2
	jp	z,nl_same
	call	nm_prep
	ld	a,1
	ld	(nm_ok),a
	jp	nl_out
nl_same:
	xor	a
	ld	(nm_ok),a
	jp	nl_out
nl_dup:	ld	hl,s_exist
	jr	nl_msg
nl_bad:	ld	hl,s_bad
nl_msg:	ld	(nm_msg),hl
	jp	nm_again

; the other names of the folder: A = 0 none equal, 1 another entry has this name (case-insensitive),
; 2 it is exactly the name of the entry being renamed
nm_dup:	call	cur_panel
	ld	l,(ix+PS_ENT)
	ld	h,(ix+PS_ENT+1)
	ld	(nm_p),hl
	call	ixc_cnt
	ld	(nm_cnt),bc
	ld	hl,0
	ld	(nm_idx),hl
nd_l:	ld	hl,(nm_cnt)
	ld	a,h
	or	l
	jp	z,nd_none
	ld	hl,(nm_p)
	ld	de,13
	add	hl,de
	bit	7,(hl)
	jr	z,nd_s
	call	cur_panel
	ld	de,(nm_idx)
	call	lf_vaddr
	di
	call	vrd
	ld	hl,nm_bf
	ld	b,64
nd_v:	in	a,(98h)
	ld	(hl),a
	inc	hl
	djnz	nd_v
	ei
	jr	nd_c
nd_s:	ld	hl,0
	ld	(nm_bf+60),hl
	ld	hl,(nm_p)
	ld	de,nm_bf
nd_w:	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	xor	a
	ld	(de),a
	inc	de
	ld	a,(hl)
	or	a
	jr	nz,nd_w
	ld	(de),a
	inc	de
	ld	(de),a
nd_c:	xor	a
	ld	(nm_cs),a
	ld	de,nm_bf
	ld	a,(nm_mode)
	or	a
	jr	z,nd_o
	ld	hl,(nm_p)
	ld	bc,(rent)
	or	a
	sbc	hl,bc
	jr	nz,nd_o
	ld	a,1
	ld	(nm_cs),a
	ld	de,nm_org
	jr	nd_cmp
nd_o:	ld	hl,(nm_bf+60)		; 31st char present: not decided here
	ld	a,h
	or	l
	jr	nz,nd_next
	ld	de,nm_bf
nd_cmp:	call	nm_eq
	jr	nz,nd_next
	ld	a,(nm_cs)
	or	a
	ld	a,1
	ret	z
	ld	a,2
	ret
nd_next:
	ld	hl,(nm_p)
	ld	de,ESZ
	add	hl,de
	ld	(nm_p),hl
	ld	hl,(nm_idx)
	inc	hl
	ld	(nm_idx),hl
	ld	hl,(nm_cnt)
	dec	hl
	ld	(nm_cnt),hl
	jp	nd_l
nd_none:
	xor	a
	ret
; nm_u == nm_bf ? (case-insensitive unless nm_cs) : Z = equal
nm_eq:	ld	hl,nm_u		; DE = the other name
ne_l:	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	inc	hl
	ld	a,(de)
	inc	de
	ld	(nm_tmp),a
	ld	a,(de)
	inc	de
	ld	(nm_tmp+1),a
	push	hl
	push	de
	ld	a,(nm_cs)
	or	a
	jr	nz,ne_x
	ld	a,b
	or	a
	jr	nz,ne_x
	ld	a,c
	call	up_a
	ld	c,a
	ld	a,(nm_tmp)
	call	up_a
	ld	(nm_tmp),a
ne_x:	ld	a,b
	ld	hl,nm_tmp+1
	cp	(hl)
	jr	nz,ne_n
	ld	a,(nm_tmp)
	cp	c
	jr	nz,ne_n
	pop	de
	pop	hl
	ld	a,b
	or	c
	jr	nz,ne_l
	xor	a
	ret
ne_n:	pop	de
	pop	hl
	or	1
	ret

; ---------------------------------------------------------------- alias / pieces
; A = ASCII (upper case) : Z = valid in an 8.3 name
nm_cls:	push	hl
	push	bc
	cp	'A'
	jr	c,nc2
	cp	'Z'+1
	jr	c,nc_y
nc2:	cp	'0'
	jr	c,nc3
	cp	'9'+1
	jr	c,nc_y
nc3:	ld	hl,nm_okc
	ld	b,16
nc4:	cp	(hl)
	jr	z,nc_y
	inc	hl
	djnz	nc4
	pop	bc
	pop	hl
	or	1
	ret
nc_y:	pop	bc
	pop	hl
	xor	a
	ret
nm_okc:	db	"!#$%&'()-@^_`{}~"

nm_prep:
	xor	a
	ld	(nm_nd),a
	ld	(nm_bad),a
	ld	(nm_lw),a
	ld	a,0FFh
	ld	(nm_ld),a
	ld	hl,nm_u
	ld	ix,nm_bf
	ld	a,(nm_len)
	ld	b,a
	ld	c,0
pp1:	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,d
	or	a
	jr	nz,pp_na
	ld	a,e
	cp	80h
	jr	nc,pp_na
	call	up_a
	ld	d,a
	cp	e
	jr	z,pp_u
	ld	a,1
	ld	(nm_lw),a
pp_u:	ld	a,d
	cp	'.'
	jr	nz,pp_nd
	ld	a,(nm_nd)
	inc	a
	ld	(nm_nd),a
	ld	a,c
	ld	(nm_ld),a
	jr	pp_st
pp_nd:	call	nm_cls
	jr	z,pp_st
pp_ba:	ld	a,1
	ld	(nm_bad),a
	jr	pp_st
pp_na:	ld	a,1
	ld	(nm_bad),a
	ld	d,0FFh
pp_st:	ld	(ix+0),d
	inc	ix
	inc	c
	djnz	pp1
; is it an 8.3 name?
	ld	a,(nm_bad)
	or	a
	jp	nz,pp_n83
	ld	a,(nm_nd)
	cp	2
	jp	nc,pp_n83
	ld	a,(nm_len)
	ld	b,a
	ld	a,(nm_nd)
	or	a
	jr	nz,pp_d1
	ld	a,b
	cp	9
	jp	nc,pp_n83
	jr	pp_83
pp_d1:	ld	a,(nm_ld)
	or	a
	jp	z,pp_n83
	cp	9
	jp	nc,pp_n83
	ld	c,a
	ld	a,b
	sub	c
	dec	a
	cp	4
	jp	nc,pp_n83
pp_83:	ld	hl,nm_bf
	ld	de,nm_al
	ld	a,(nm_len)
	ld	c,a
	ld	b,0
	ldir
	xor	a
	ld	(de),a
	ld	a,1
	ld	(nm_is83),a
	ld	a,(nm_lw)
	or	a
	jp	nz,pp_pc
	ld	(nm_lfn),a
	ret
pp_n83:	xor	a
	ld	(nm_is83),a
	ld	hl,nm_al
	ld	(hl),'X'
	inc	hl
	ld	(hl),0
	ld	hl,nm_n11
	ld	de,nm_n11+1
	ld	(hl),' '
	ld	bc,10
	ldir
	ld	a,(nm_len)
	ld	(nm_be),a
	ld	a,0FFh
	ld	(nm_es),a
	ld	a,(nm_ld)
	or	a
	jr	z,pb_s
	cp	0FFh
	jr	z,pb_s
	ld	(nm_be),a
	inc	a
	ld	(nm_es),a
pb_s:	ld	a,(nm_be)
	ld	b,a
	ld	c,8
	ld	hl,nm_bf
	ld	de,nm_n11
	call	nm_map
	ld	a,(nm_es)
	cp	0FFh
	jr	z,pb_e
	ld	e,a
	ld	d,0
	ld	hl,nm_bf
	add	hl,de
	ld	a,(nm_len)
	sub	e
	ld	b,a
	ld	c,3
	ld	de,nm_n11+8
	call	nm_map
pb_e:	ld	a,(nm_n11)
	cp	' '
	jr	nz,pp_pc
	ld	a,'_'
	ld	(nm_n11),a
; ---- the long-name pieces
pp_pc:	ld	a,(nm_len)
	ld	b,0
np1:	inc	b
	sub	13
	jr	z,np2
	jr	nc,np1
np2:	ld	a,b
	ld	(nm_lfn),a
	xor	a
	ld	(nm_k),a
	ld	(nm_x),a
	ld	ix,nm_pc
pc_k:	push	ix
	pop	hl
	ld	d,h
	ld	e,l
	inc	de
	ld	(hl),0
	ld	bc,31
	ldir
	ld	a,(nm_k)
	inc	a
	ld	hl,nm_lfn
	cp	(hl)
	jr	nz,pc_n
	or	40h
pc_n:	ld	(ix+0),a
	ld	(ix+11),0Fh
	xor	a
	ld	(nm_j),a
pc_j:	ld	a,(nm_x)
	ld	hl,nm_len
	cp	(hl)
	jr	c,pv_ch
	jr	z,pv_z
	ld	de,0FFFFh
	jr	pv_s
pv_z:	ld	de,0
	jr	pv_s
pv_ch:	ld	e,a
	ld	d,0
	ld	hl,nm_u
	add	hl,de
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
pv_s:	ld	a,(nm_j)
	ld	c,a
	ld	b,0
	ld	hl,nm_off
	add	hl,bc
	ld	c,(hl)
	ld	b,0
	push	ix
	pop	hl
	add	hl,bc
	ld	(hl),e
	inc	hl
	ld	(hl),d
	ld	hl,nm_x
	inc	(hl)
	ld	hl,nm_j
	inc	(hl)
	ld	a,(nm_j)
	cp	13
	jr	nz,pc_j
	ld	de,32
	add	ix,de
	ld	hl,nm_k
	inc	(hl)
	ld	a,(nm_k)
	ld	hl,nm_lfn
	cp	(hl)
	jr	nz,pc_k
	ret
nm_off:	db	1,3,5,7,9,14,16,18,20,22,24,28,30
; HL = mapped chars, B = count, DE = dest, C = max : copy valid 8.3 chars (others -> '_', blanks and dots skipped)
nm_map:	ld	a,b
	or	a
	ret	z
nm_ml:	ld	a,(hl)
	inc	hl
	cp	' '
	jr	z,nm_mk
	cp	'.'
	jr	z,nm_mk
	cp	0FFh
	jr	z,nm_us
	push	af
	call	nm_cls
	jr	z,nm_vk
	pop	af
nm_us:	ld	a,'_'
	jr	nm_s2
nm_vk:	pop	af
nm_s2:	ld	(de),a
	inc	de
	dec	c
	ret	z
nm_mk:	djnz	nm_ml
	ret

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
	call	hk_fab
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
	call	hk_fr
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
	call	hk_fab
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
	ld	a,(nm_len)
	dec	a
	ld	(nm_len),a
	ld	e,a
	ld	d,0
	ld	hl,nm_u
	add	hl,de
	add	hl,de
	xor	a
	ld	(hl),a
	inc	hl
	ld	(hl),a
	ret
hz_hb3:	ld	a,(hk_jong)
	ld	b,a
	ld	hl,hk_cj
	ld	e,11
	call	hk_fr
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
	call	hk_fr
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
hk_fab:	ld	a,(hl)
	cp	b
	jr	nz,hz_fab_n
	inc	hl
	ld	a,(hl)
	dec	hl
	cp	c
	ret	z
hz_fab_n:
	inc	hl
	inc	hl
	inc	hl
	dec	e
	jr	nz,hk_fab
	or	1
	ret
hk_fr:	inc	hl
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
	jr	nz,hk_fr
	or	1
	ret
; state -> HL = syllable U+AC00 + ((initial * 21 + medial) * 28 + final)
hk_calc:
	ld	a,(hk_jung)
	cp	0FFh
	jr	nz,hz_kc_1
	ld	a,18
hz_kc_1:
	ld	e,a
	ld	d,0
	ld	a,(hk_cho)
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
	ld	a,(hk_jong)
	ld	e,a
	ld	d,0
	add	hl,de
	ld	de,0AC00h
	add	hl,de
	ret
hk_put:	call	hk_calc
	ex	de,hl
	ld	a,(nm_len)
	dec	a
	ld	l,a
	ld	h,0
	add	hl,hl
	ld	bc,nm_u
	add	hl,bc
	ld	(hl),e
	inc	hl
	ld	(hl),d
	scf
	ret
hk_app:	ld	a,(nm_len)
	cp	NMMAX
	jr	c,hz_ha_ok
	xor	a
	ld	(hk_st),a
	scf
	ret
hz_ha_ok:
	call	hk_calc
	ex	de,hl
	ld	a,(nm_len)
	ld	l,a
	ld	h,0
	add	hl,hl
	ld	bc,nm_u
	add	hl,bc
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	xor	a
	ld	(hl),a
	inc	hl
	ld	(hl),a
	ld	hl,nm_len
	inc	(hl)
	scf
	ret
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
	include	"ovs_name.inc"
