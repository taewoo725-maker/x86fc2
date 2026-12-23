
; ================================================================ slot 4: Quick-Dir (Ctrl+B) and user menu (Ctrl+G)
; lists qdl (9 x 68) and mnl (9 x 80) live in the body and are kept in X86FC2.INI (QDIRn / MENUn)
VLEFT	equ	6
VY0	equ	17
qv	equ	VBUF
q_sel	equ	qv
q_base	equ	qv+1
q_sz	equ	qv+3
q_ttl	equ	qv+4
q_hnt	equ	qv+6
q_mode	equ	qv+8
q_i	equ	qv+9
q_y	equ	qv+10
q_buf	equ	qv+16

k_qdir:	ld	hl,qdl
	ld	(q_base),hl
	ld	a,68
	ld	(q_sz),a
	ld	hl,q_tq
	ld	(q_ttl),hl
	ld	hl,q_hq
	ld	(q_hnt),hl
	ld	a,1
q_run:	ld	(q_mode),a
	xor	a
	ld	(q_sel),a
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,(v_ht)
	ld	(fh8),hl
	ld	hl,0
	ld	de,0
	ld	bc,512
	call	rcxh
q_dr:	call	q_draw
q_k:	ld	hl,q_mlt
	call	dkeyl
	or	a
	jp	nz,q_g
	ei
	halt
	jp	q_k
q_g:	cp	0Dh
	jp	z,q_en
	cp	1Bh
	jp	z,q_esc
	cp	1Fh
	jp	z,q_dn
	cp	1Eh
	jp	z,q_up
	cp	12h
	jp	z,q_ins
	cp	7Fh
	jp	z,q_del
	cp	'1'
	jp	c,q_k
	cp	'9'+1
	jp	nc,q_k
	sub	'1'
	ld	(q_sel),a
	jp	q_en
q_dn:	ld	a,(q_sel)
	cp	8
	jp	nc,q_k
	inc	a
	jp	q_ss
q_up:	ld	a,(q_sel)
	or	a
	jp	z,q_k
	dec	a
q_ss:	ld	(q_sel),a
	jp	q_dr
q_esc:	call	kilbuf
q_out:	ld	a,(ini_dirty)
	or	a
	jp	nz,ini_saved
	jp	draw_all_k

; HL = selected slot
q_ptr:	ld	a,(q_sel)
	ld	b,a
	ld	hl,(q_base)
	ld	a,(q_sz)
	ld	e,a
	ld	d,0
	inc	b
qp1:	dec	b
	ret	z
	add	hl,de
	jr	qp1

; Ins: current folder -> slot (Quick-Dir only)
q_ins:	ld	a,(q_mode)
	or	a
	jp	z,q_k
	call	q_ptr
	ex	de,hl
	call	cur_panel
	call	ixl_path
	ld	b,67
qi1:	ld	a,(hl)
	or	a
	jr	z,qi2
	ld	(de),a
	inc	hl
	inc	de
	djnz	qi1
qi2:	xor	a
	ld	(de),a
	ld	a,1
	ld	(ini_dirty),a
	jp	q_dr
q_del:	ld	a,(q_mode)
	or	a
	jp	z,q_k
	call	q_ptr
	ld	(hl),0
	ld	a,1
	ld	(ini_dirty),a
	jp	q_dr

; Enter / digit
q_en:	call	kilbuf
	call	q_ptr
	ld	a,(hl)
	or	a
	jp	z,q_dr
	push	hl
	call	cur_panel
	call	ixl_path
	ex	de,hl
	pop	hl
	call	copy_z
	call	cur_panel
	call	readdir
	call	cur_panel
	xor	a
	ld	(ix+PS_CUR),a
	ld	(ix+PS_CUR+1),a
	ld	(ix+PS_TOP),a
	ld	(ix+PS_TOP+1),a
	jp	q_out
; ---------------------------------------------------------------- panel navigation: type-ahead, Left/Right = page, Ctrl+Left/Right = first/last, Home = drive root
k_nav:	call	cur_panel
	call	ixl_cur
	ld	(oldcur),hl
	ld	a,(navk)
	cp	0Bh
	jp	z,nv_root
	cp	1Dh
	jr	z,nv_l
	cp	1Ch
	jr	z,nv_r
	cp	0F1h			; Ctrl+Up / Ctrl+Down = one page (nv_ctrl then answers "no Ctrl")
	jr	z,nv_l
	cp	0F2h
	jr	z,nv_r
	cp	21h
	jp	c,kl0
	cp	7Fh
	jp	nc,kl0
	jp	nv_type
nv_ctrl:	ld	a,(navk)
	cp	0F1h
	jr	c,nv_c1
	or	1
	ret
nv_c1:	ld	a,6
	push	ix
	call	snsmat
	pop	ix
	and	2
	ret
nv_l:	call	nv_ctrl
	ld	hl,0
	jr	z,nv_set
	ld	a,(v_nrow)
	dec	a
	ld	e,a
	ld	d,0
	call	ixl_cur
	or	a
	sbc	hl,de
	jr	nc,nv_set
	ld	hl,0
	jr	nv_set
nv_r:	call	ixl_cnt
	ld	a,h
	or	l
	jp	z,kl0
	dec	hl
	push	hl
	call	nv_ctrl
	pop	hl
	jr	z,nv_set
	ex	de,hl
	call	ixl_cur
	push	de
	ld	a,(v_nrow)
	dec	a
	ld	e,a
	ld	d,0
	add	hl,de
	pop	de
	or	a
	sbc	hl,de
	add	hl,de
	jr	c,nv_set
	ex	de,hl
nv_set:	jp	mv_set
nv_root:
	call	ixl_path
	inc	hl
	inc	hl
	inc	hl
	ld	(hl),0
	call	readdir
	call	cur_panel
	xor	a
	ld	(ix+PS_CUR),a
	ld	(ix+PS_CUR+1),a
	ld	(ix+PS_TOP),a
	ld	(ix+PS_TOP+1),a
	jp	draw_all_k
; type-ahead: the typed letters (A) select the first entry whose name starts with them
nv_type:
	ld	b,a
	ld	hl,(0FC9Eh)
	ld	de,(tpt)
	or	a
	sbc	hl,de
	ld	de,90
	sbc	hl,de
	jr	c,nt1
	xor	a
	ld	(tpl),a
nt1:	ld	hl,(0FC9Eh)
	ld	(tpt),hl
	ld	a,(tpl)
	cp	12
	jp	nc,kl0
	ld	e,a
	ld	d,0
	ld	hl,tpb
	add	hl,de
	ld	a,b
	call	up_a
	ld	(hl),a
	ld	hl,tpl
	inc	(hl)
	ld	hl,0
nt2:	push	hl
	call	ixl_cnt
	ex	de,hl
	pop	hl
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	nc,nt_no
	ex	de,hl
	ld	(nv_i),de
	call	nv_cmp
	jr	z,nt_hit
	ld	hl,(nv_i)
	inc	hl
	jr	nt2
nt_hit:	ld	hl,(nv_i)
	jp	mv_set
nt_no:	ld	hl,tpl
	dec	(hl)
	jp	kl0
; DE = index (nv_i) : Z when the name starts with tpb[0..tpl-1]
nv_cmp:	call	ent_ptr
	push	hl
	ld	de,13
	add	hl,de
	bit	7,(hl)
	pop	hl
	jr	z,nc_s
	ld	de,(nv_i)
	call	lf_vaddr
	call	vrd
	ld	a,(tpl)
	ld	b,a
	ld	hl,tpb
nc1:	in	a,(98h)
	ld	d,a
	in	a,(98h)
	or	a
	jr	nz,nc_x
	ld	a,d
	call	up_a
	cp	(hl)
	jr	nz,nc_x
	inc	hl
	djnz	nc1
	xor	a
	ret
nc_x:	or	1
	ret
nc_s:	ld	a,(tpl)
	ld	b,a
	ld	de,tpb
nc2:	ld	a,(hl)
	call	up_a
	ex	de,hl
	cp	(hl)
	ex	de,hl
	jr	nz,nc_x
	inc	hl
	inc	de
	djnz	nc2
	xor	a
	ret
nv_i:	dw	0
q_draw:	ld	a,C_HD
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
	ld	hl,(q_ttl)
	call	puts
	xor	a
	ld	(q_i),a
	ld	hl,VY0
	ld	(q_y),hl
qd_l:	call	q_row
	ld	hl,(q_y)
	ld	de,11
	add	hl,de
	ld	(q_y),hl
	ld	hl,q_i
	inc	(hl)
	ld	a,(hl)
	cp	9
	jr	c,qd_l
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
	ld	hl,(q_hnt)
	jp	puts

q_row:	ld	a,(q_i)
	ld	hl,q_sel
	cp	(hl)
	ld	a,C_BG
	ld	b,C_TX
	jr	nz,qr_c
	ld	a,C_AC
	ld	b,C_DK
qr_c:	ld	(fcol),a
	ld	a,b
	ld	(tcol),a
	ld	hl,0
	ld	de,(q_y)
	ld	bc,512
	ld	a,11
	call	rcx
	ld	hl,(q_y)
	ld	(ty),hl
	ld	hl,VLEFT
	ld	(tx),hl
	ld	a,(q_i)
	add	a,'1'
	ld	de,q_buf
	ld	(de),a
	inc	de
	ld	a,' '
	ld	(de),a
	inc	de
	ld	a,(q_i)
	ld	b,a
	ld	hl,(q_base)
	ld	a,(q_sz)
	push	de
	ld	e,a
	ld	d,0
	inc	b
qr1:	dec	b
	jr	z,qr2
	add	hl,de
	jr	qr1
qr2:	pop	de
	ld	b,70
qr3:	ld	a,(hl)
	or	a
	jr	z,qr4
	ld	(de),a
	inc	hl
	inc	de
	djnz	qr3
qr4:	xor	a
	ld	(de),a
	ld	hl,q_buf
	jp	puts

	include	"ovs_qdir.inc"
q_mlt:	dw	17
	db	11,9
	dw	q_sel,0,0
	db	0

; ================================================================ user menu (Ctrl+G): up to 20 items, lines "MENU title = command" of X86FC2.INI
; (the lines the old X86FC reads; the older X86FC2 form "MENUn = command" still shows, with an empty title).
; The whole INI is read into MB (CPBIG: idle outside a file copy); Ins / F2 / Del change that text and write it back, every other line stays.
; Command: "CD path" opens the folder in the active panel, anything else runs like the '/' command line; %s = name under the cursor, %f = that name without extension.
MB	equ	CPBIG
MBMAX	equ	7900
MR	equ	VBUF+128
mp_rs	equ	VBUF+126		; result of the file list (slot 9)
mn_sel	equ	MR
mn_top	equ	MR+1
mn_n	equ	MR+2
mn_nv	equ	MR+3
mn_i	equ	MR+4
mn_y	equ	MR+5		; 2
mn_tp	equ	MR+7		; 2 title start
mn_te	equ	MR+9		; 2 title end (blanks trimmed)
mn_cp	equ	MR+11		; 2 command start
mn_end	equ	MR+13		; 2 the zero that ends the text
mn_ps	equ	MR+15		; 2
mn_pl	equ	MR+17		; 2
mn_pt	equ	MR+19		; 2
mn_big	equ	MR+21
mn_ix	equ	MR+22
mn_pre	equ	MR+23
mn_ls	equ	MR+24		; 2 line being edited
mn_ip	equ	MR+26		; 2 prompt
mn_ib	equ	MR+28		; 2 buffer
mn_im	equ	MR+30
mn_ie	equ	MR+31
mn_il	equ	MR+32
mn_f	equ	MR+33
mn_p	equ	MR+384		; row pitch
mn_mlt	equ	MR+34		; 11
mn_tab	equ	MR+48		; 20 words
mn_tb	equ	MR+88		; 16
mn_cb	equ	MR+104		; 80
mn_nm	equ	MR+184		; 16 name under the cursor
mn_rw	equ	MR+200		; 48 row text
mn_tmp	equ	MR+250		; 130 new line

k_menu:	call	mn_load
	xor	a
	ld	(mn_f),a
	ld	(mn_sel),a
	ld	(mn_top),a
	ld	a,(ilace)
	or	a
	ld	a,11
	ld	b,15
	jr	z,mn_v
	ld	a,IPITCH
	ld	b,20
mn_v:	ld	(mn_p),a
	ld	a,b
	ld	(mn_nv),a
	ld	hl,mn_mlt
	ld	(hl),VY0
	inc	hl
	ld	(hl),0
	inc	hl
	ld	a,(mn_p)
	ld	(hl),a
	inc	hl
	ld	a,(mn_nv)
	ld	(hl),a
	inc	hl
	ld	de,mn_sel
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	de,mn_top
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	de,mn_n
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	(hl),0
	call	mn_clr
mn_dr:	call	mn_draw
mn_k:	ld	hl,mn_mlt
	call	dkeyl
	push	af
	call	mn_f2s
	or	a
	jr	nz,mf2
	pop	af
	or	a
	jr	nz,mn_g
	ei
	halt
	jp	mn_k
mf2:	pop	af
	call	kilbuf			; F2 types its function-key text: throw it away
	ei
	halt
	call	kilbuf
	jp	mn_ed
; A = 1 when F2 (without Shift) has just been pressed
mn_f2s:	ld	a,6
	call	snsmat
	and	41h
	cp	1
	ld	a,0
	jr	nz,f2a
	inc	a
f2a:	ld	hl,mn_f
	ld	b,(hl)
	ld	(hl),a
	ld	c,a
	ld	a,b
	cpl
	and	c
	ret
mn_g:	cp	1Bh
	jp	z,mn_esc
	cp	0Dh
	jp	z,mn_en
	cp	1Fh
	jr	z,mn_dn
	cp	1Eh
	jr	z,mn_up
	cp	12h
	jp	z,mn_add
	cp	7Fh
	jp	z,mn_dl
	cp	'0'
	jp	c,mn_k
	jr	nz,mg1
	ld	a,9
	jr	mg3
mg1:	cp	'9'+1
	jr	nc,mg2
	sub	'1'
	jr	mg3
mg2:	call	up_a
	cp	'A'
	jp	c,mn_k
	cp	'K'
	jp	nc,mn_k
	sub	'A'-10
mg3:	ld	hl,mn_n
	cp	(hl)
	jp	nc,mn_k
	ld	(mn_sel),a
	jr	mn_go
mn_dn:	ld	a,(mn_sel)
	inc	a
	ld	hl,mn_n
	cp	(hl)
	jp	nc,mn_k
	jr	mn_mv
mn_up:	ld	a,(mn_sel)
	or	a
	jp	z,mn_k
	dec	a
mn_mv:	ld	(mn_sel),a
	call	mn_vis
	jp	mn_dr
mn_esc:	call	kilbuf
	jp	draw_all_k
mn_en:	ld	a,(mn_n)
	or	a
	jp	z,mn_k
mn_go:	ld	a,(mn_sel)
	call	mn_dec
	ld	hl,(mn_cp)
	ld	a,(hl)
	call	up_a
	cp	'C'
	jp	nz,mn_cm
	inc	hl
	ld	a,(hl)
	call	up_a
	cp	'D'
	jp	nz,mn_cm
	inc	hl
	ld	a,(hl)
	cp	' '
	jr	z,mn_cd
	cp	9
	jr	z,mn_cd
	cp	'\'
	jp	nz,mn_cm
mn_cd:	ld	a,(hl)			; skip blanks before the path
	cp	' '
	jr	z,cd1
	cp	9
	jr	nz,cd2
cd1:	inc	hl
	jr	mn_cd
cd2:	ld	a,(hl)
	cp	21h
	jp	c,mn_k			; empty path: nothing
	push	hl
	call	cur_panel
	call	ixl_path
	ex	de,hl
	pop	hl
	inc	hl
	ld	a,(hl)
	dec	hl
	ld	b,66
	cp	':'
	jr	z,cd5			; "X:..." as it is
	ld	a,(hl)
	cp	'\'
	jr	nz,cd3
	inc	de			; "\path": keep the drive of the panel
	inc	de
	ld	b,64
	jr	cd5
cd3:	ld	c,0			; relative: after the folder shown now
cd3a:	ld	a,(de)
	or	a
	jr	z,cd4
	inc	de
	inc	c
	jr	cd3a
cd4:	dec	de
	ld	a,(de)
	inc	de
	cp	'\'
	ld	b,0
	jr	z,cd6
	ld	b,1
cd6:	ld	a,66
	sub	c
	sub	b
	jp	c,mn_k
	jp	z,mn_k
	push	af
	ld	a,b
	or	a
	jr	z,cd6b
	ld	a,'\'
	ld	(de),a
	inc	de
cd6b:	pop	af
	ld	b,a
cd5:	ld	a,(hl)
	cp	20h
	jr	c,cd7
	ld	(de),a
	inc	hl
	inc	de
	djnz	cd5
cd7:	dec	de			; no blanks at the end
	ld	a,(de)
	cp	' '
	jr	z,cd7
	inc	de
	xor	a
	ld	(de),a
	call	cur_panel
	call	ixl_path
	inc	hl
	inc	hl
	ld	a,(hl)
	or	a
	jr	nz,cd8
	ld	(hl),'\'		; "X:" -> "X:\"
	inc	hl
	ld	(hl),0
cd8:	call	cur_panel
	call	readdir
	call	cur_panel
	xor	a
	ld	(ix+PS_CUR),a
	ld	(ix+PS_CUR+1),a
	ld	(ix+PS_TOP),a
	ld	(ix+PS_TOP+1),a
	call	kilbuf
	jp	draw_all_k
; a command: %s / %f expanded into PROGBUF, then like the '/' line
mn_cm:	xor	a
	ld	(mn_nm),a
	call	cur_entry
	jr	c,mc1
	ld	hl,(rent)
	ld	de,mn_nm
	ld	bc,13
	ldir
	xor	a
	ld	(mn_nm+13),a
mc1:	ld	hl,(mn_cp)
	ld	de,PROGBUF
	ld	b,78
mc2:	ld	a,b
	or	a
	jr	z,mc9
	ld	a,(hl)
	cp	20h
	jr	c,mc9
	inc	hl
	cp	'%'
	jr	nz,mc8
	ld	a,(hl)
	call	up_a
	cp	'S'
	jr	z,mc4
	cp	'F'
	jr	z,mc4
	ld	a,'%'
	jr	mc8
mc4:	inc	hl
	ld	c,a
	push	hl
	ld	hl,mn_nm
mc5:	ld	a,(hl)
	or	a
	jr	z,mc6
	cp	'.'
	jr	nz,mc7
	ld	a,c
	cp	'F'
	jr	z,mc6			; %f stops at the dot
	ld	a,'.'
mc7:	ld	(de),a
	inc	hl
	inc	de
	dec	b
	jr	nz,mc5
mc6:	pop	hl
	jr	mc2
mc8:	ld	(de),a
	inc	de
	djnz	mc2
mc9:	xor	a
	ld	(de),a
	ld	a,(PROGBUF)
	or	a
	jp	z,mn_k
	call	kilbuf
	xor	a
	ld	(rg_dir),a
	jp	rg_shp

; keep the cursor row inside the window
mn_vis:	ld	a,(mn_sel)
	ld	hl,mn_top
	cp	(hl)
	jr	nc,mv1
	ld	(hl),a
	ret
mv1:	ld	a,(mn_top)
	ld	hl,mn_nv
	add	a,(hl)
	ld	c,a
	ld	a,(mn_sel)
	cp	c
	ret	c
	sub	(hl)
	inc	a
	ld	(mn_top),a
	ret

; ---------------------------------------------------------------- the text
mn_pth:	ld	hl,SELFPATH
	ld	de,specbuf
	call	copy_z
	dec	de
	dec	de
	dec	de
	ld	a,'I'
	ld	(de),a
	inc	de
	ld	a,'N'
	ld	(de),a
	inc	de
	ld	a,'I'
	ld	(de),a
	ret
; read X86FC2.INI into MB (zero terminated)
mn_load:
	xor	a
	ld	(mn_big),a
	ld	hl,MB
	ld	de,MB+1
	ld	bc,MBMAX+1
	ld	(hl),a
	ldir
	call	mn_pth
	ld	de,specbuf
	ld	a,1
	ld	c,F_OPEN
	call	BDOS
	or	a
	jr	nz,ml_s
	ld	a,b
	ld	(hdl),a
	ld	de,MB
	ld	hl,MBMAX
	ld	c,F_READ
	call	BDOS
	ld	a,(hdl)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
ml_s:	ld	hl,MB
	ld	bc,MBMAX+1
	xor	a
	cpir
	dec	hl
	ld	(mn_end),hl
	ld	de,MB+MBMAX
	or	a
	sbc	hl,de
	jr	c,mn_scan
	ld	a,1
	ld	(mn_big),a
; list the menu lines of MB
mn_scan:
	xor	a
	ld	(mn_n),a
	ld	hl,MB
ms_l:	ld	a,(hl)
	or	a
	ret	z
	cp	21h
	jr	nc,ms_t
	inc	hl
	jr	ms_l
ms_t:	call	mn_is
	jr	nz,ms_nx
	ld	a,(mn_n)
	cp	20
	jr	nc,ms_nx
	push	hl
	ld	l,a
	ld	h,0
	add	hl,hl
	ld	de,mn_tab
	add	hl,de
	pop	de
	ld	(hl),e
	inc	hl
	ld	(hl),d
	ex	de,hl
	push	hl
	ld	hl,mn_n
	inc	(hl)
	pop	hl
ms_nx:	ld	a,(hl)
	or	a
	ret	z
	inc	hl
	cp	10
	jr	nz,ms_nx
	jr	ms_l
; HL = start of a line : Z when it is a menu line (HL kept)
mn_is:	push	hl
	ld	de,mn_kw
	ld	b,4
mi1:	ld	a,(hl)
	call	up_a
	ld	c,a
	ld	a,(de)
	cp	c
	jr	nz,mi_no
	inc	hl
	inc	de
	djnz	mi1
	ld	a,(hl)
	cp	' '
	jr	z,mi2
	cp	9
	jr	z,mi2
	cp	'1'
	jr	c,mi_no
	cp	'9'+1
	jr	nc,mi_no
mi2:	ld	a,(hl)			; there must be a '=' on the line
	cp	'='
	jr	z,mi_ok
	cp	20h
	jr	c,mi3
	inc	hl
	jr	mi2
mi3:	cp	9
	jr	nz,mi_no
	inc	hl
	jr	mi2
mi_ok:	pop	hl
	xor	a
	ret
mi_no:	pop	hl
	or	1
	ret
mn_kw:	db	"MENU",0
mn_kw5:	db	"MENU ",0
mn_eq:	db	" = ",0
; A = item -> HL = its line
mn_item:
	ld	l,a
	ld	h,0
	add	hl,hl
	ld	de,mn_tab
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ex	de,hl
	ret
; A = item : mn_tp / mn_te = title, mn_cp = command
mn_dec:	call	mn_item
	ld	de,4
	add	hl,de
	ld	c,0
	ld	a,(hl)
	cp	' '
	jr	z,md1
	cp	9
	jr	z,md1
	ld	c,1			; "MENUn = ..." : no title
	ld	(mn_tp),hl
	ld	(mn_te),hl
	jr	md4
md1:	ld	a,(hl)
	cp	' '
	jr	z,md2
	cp	9
	jr	nz,md3
md2:	inc	hl
	jr	md1
md3:	ld	(mn_tp),hl
	ld	(mn_te),hl
md4:	ld	a,(hl)
	cp	'='
	jr	z,md5
	cp	20h
	jr	c,md6
	inc	hl
	jr	md4
md5:	ld	a,c
	or	a
	jr	nz,md5b
	push	hl
	ld	de,(mn_tp)
md7:	dec	hl			; the title ends before the blanks that precede '='
	or	a
	sbc	hl,de
	add	hl,de
	jr	c,md8
	ld	a,(hl)
	cp	' '
	jr	z,md7
	cp	9
	jr	z,md7
md8:	inc	hl
	ld	(mn_te),hl
	pop	hl
md5b:	inc	hl
md9:	ld	a,(hl)
	cp	' '
	jr	z,mda
	cp	9
	jr	nz,mdb
mda:	inc	hl
	jr	md9
mdb:	ld	(mn_cp),hl
	ret
md6:	ld	(mn_cp),hl
	ret

; ---------------------------------------------------------------- the list
mn_draw:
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
	ld	hl,q_tm
	call	puts
	xor	a
	ld	(mn_i),a
	ld	hl,VY0
	ld	(mn_y),hl
mdw1:	call	mn_row
	ld	hl,(mn_y)
	ld	a,(mn_p)
	ld	e,a
	ld	d,0
	add	hl,de
	ld	(mn_y),hl
	ld	hl,mn_i
	inc	(hl)
	ld	a,(mn_nv)
	cp	(hl)
	jr	nz,mdw1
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
	ld	hl,q_hm
	jp	puts
mn_row:	ld	a,(mn_top)
	ld	hl,mn_i
	add	a,(hl)
	ld	(mn_ix),a
	ld	hl,mn_sel
	cp	(hl)
	ld	a,C_BG
	ld	b,C_TX
	jr	nz,mr1
	ld	a,C_AC
	ld	b,C_DK
mr1:	ld	(fcol),a
	ld	a,b
	ld	(tcol),a
	ld	hl,0
	ld	de,(mn_y)
	ld	bc,512
	ld	a,(mn_p)
	call	rcx
	ld	a,(mn_ix)
	ld	hl,mn_n
	cp	(hl)
	jr	c,mr2
	ld	a,(hl)			; empty list: a hint on the first row
	or	a
	ret	nz
	ld	a,(mn_i)
	or	a
	ret	nz
	ld	hl,VLEFT
	ld	(tx),hl
	ld	hl,(mn_y)
	ld	(ty),hl
	ld	hl,q_em
	jp	puts
mr2:	cp	9
	jr	c,lb1
	jr	z,lb0
	add	a,'A'-10
	jr	lb2
lb0:	ld	a,'0'
	jr	lb2
lb1:	add	a,'1'
lb2:	ld	hl,mn_rw
	ld	(hl),a
	inc	hl
	ld	(hl),0
	ld	hl,VLEFT
	ld	(tx),hl
	ld	hl,(mn_y)
	ld	(ty),hl
	ld	hl,mn_rw
	call	puts
	ld	a,(mn_ix)
	call	mn_dec
	ld	hl,(mn_te)
	ld	de,(mn_tp)
	or	a
	sbc	hl,de
	ld	a,h
	or	a
	ld	a,12
	jr	nz,tl1
	ld	a,l
	cp	13
	jr	c,tl1
	ld	a,12
tl1:	ld	c,a
	ld	b,0
	ld	hl,(mn_tp)
	ld	de,mn_rw
	or	a
	jr	z,tl2
	ldir
tl2:	xor	a
	ld	(de),a
	ld	hl,24
	ld	(tx),hl
	ld	hl,mn_rw
	call	puts
	ld	hl,(mn_cp)
	ld	de,mn_rw
	ld	b,38
tc1:	ld	a,(hl)
	cp	20h
	jr	c,tc2
	ld	(de),a
	inc	hl
	inc	de
	djnz	tc1
tc2:	xor	a
	ld	(de),a
	ld	hl,150
	ld	(tx),hl
	ld	hl,mn_rw
	jp	puts

; ---------------------------------------------------------------- Ins / F2 / Del
mn_chk:	ld	a,(mn_big)
	or	a
	ret	z
	ld	hl,q_bg
	ld	de,s_okh
	call	confirm_h
	or	1
	ret
mn_ed:	ld	a,(mn_n)
	or	a
	jp	z,mn_k
	call	mn_chk
	jp	nz,mn_dr
	ld	a,(mn_sel)
	call	mn_dec
	ld	a,(mn_sel)
	call	mn_item
	ld	(mn_ls),hl
	ld	hl,(mn_te)
	ld	de,(mn_tp)
	or	a
	sbc	hl,de
	ld	a,h
	or	a
	ld	a,12
	jr	nz,me1
	ld	a,l
	cp	13
	jr	c,me1
	ld	a,12
me1:	ld	c,a
	ld	b,0
	ld	hl,(mn_tp)
	ld	de,mn_tb
	or	a
	jr	z,me1b
	ldir
me1b:	xor	a
	ld	(de),a
	ld	hl,(mn_cp)
	ld	de,mn_cb
	ld	b,76
me2:	ld	a,(hl)
	cp	20h
	jr	c,me3
	ld	(de),a
	inc	hl
	inc	de
	djnz	me2
me3:	xor	a
	ld	(de),a
	call	mn_ask
	jp	c,mn_dr
	ld	hl,(mn_ls)
	call	mn_le
	ld	hl,(mn_ls)
	call	mn_cut
	xor	a
	ld	(mn_pre),a
	call	mn_build
	ld	hl,(mn_ls)
	call	mn_pin
	call	mn_save
	jp	mn_dr
mn_clr:	ld	a,C_BG
	ld	(fcol),a
	ld	hl,(v_ht)
	ld	(fh8),hl
	ld	hl,0
	ld	de,0
	ld	bc,512
	jp	rcxh
; Ins : pick a program first (slot 9 keeps the file list), then title and command
mn_add:	ld	a,(mn_n)
	cp	20
	jp	nc,mn_k
	call	mn_chk
	jp	nz,mn_dr
	jp	mn_gpick
; back from the file list : mp_rs = 0 cancelled, 1 type it by hand, 2 mn_tb / mn_cb are filled
mn_pkb:	call	mn_load			; the file list used the INI buffer : read it again
	call	mn_clr
	call	mn_draw
	ld	a,(mp_rs)
	or	a
	jp	z,mn_k
	dec	a
	jr	nz,ma1
	ld	(mn_tb),a
	ld	(mn_cb),a
ma1:	call	mn_ask
	jp	c,mn_dr
	xor	a			; the new line goes last; a last line without a line end gets one first
	ld	(mn_pre),a
	ld	hl,(mn_end)
	ld	de,MB
	or	a
	sbc	hl,de
	jr	z,ad1
	ld	hl,(mn_end)
	dec	hl
	ld	a,(hl)
	cp	10
	jr	z,ad1
	ld	a,1
	ld	(mn_pre),a
ad1:	call	mn_build
	ld	hl,(mn_end)
	call	mn_pin
	call	mn_save
	ld	a,(mn_n)
	or	a
	jr	z,ad2
	dec	a
	ld	(mn_sel),a
ad2:	xor	a
	ld	(mn_top),a
	call	mn_vis
	jp	mn_dr
mn_dl:	ld	a,(mn_n)
	or	a
	jp	z,mn_k
	call	mn_chk
	jp	nz,mn_dr
	ld	hl,q_dq
	call	confirm
	jp	nz,mn_dr
	ld	a,(mn_sel)
	call	mn_item
	call	mn_le
	call	mn_cut
	call	mn_save
	ld	a,(mn_sel)
	ld	hl,mn_n
	cp	(hl)
	jr	c,dl2
	ld	a,(hl)
	or	a
	jr	z,dl1
	dec	a
dl1:	ld	(mn_sel),a
dl2:	xor	a
	ld	(mn_top),a
	call	mn_vis
	jp	mn_dr
; title, then command : NC = both typed
mn_ask:	ld	hl,q_pt
	ld	de,mn_tb
	ld	bc,0C01h
	call	mn_in
	ret	c
	ld	hl,q_pc
	ld	de,mn_cb
	ld	bc,4C00h
	jp	mn_in
; HL = prompt, DE = text (zero terminated, kept as a start), B = longest, C = 1: no '=' ; C = cancelled
mn_in:	ld	(mn_ip),hl
	ld	(mn_ib),de
	ld	a,b
	ld	(mn_im),a
	ld	a,c
	ld	(mn_ie),a
	xor	a
	ld	(x_xon),a
	ld	(x_st),a
	ld	hl,(mn_ib)
	ld	(x_buf),hl
	ld	hl,mn_il
	ld	(x_lenp),hl
	ld	a,(mn_im)
	ld	(x_max),a
	ld	hl,(mn_ib)
	ld	b,0
mi_c:	ld	a,(hl)
	or	a
	jr	z,mi_n
	inc	hl
	inc	b
	jr	mi_c
mi_n:	ld	a,b
	ld	(mn_il),a
mi_d:	ld	hl,(mn_ip)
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
	ld	hl,(mn_ib)
	ld	a,(mn_il)
	cp	40
	jr	c,mi_p
	sub	39
	ld	e,a
	ld	d,0
	add	hl,de
mi_p:	call	puts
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
	ld	hl,q_me
	ld	a,(x_xon)
	or	a
	jr	z,mi_m
	ld	hl,q_mh
mi_m:	call	puts
mi_k:	call	dkey
	or	a
	jr	nz,mi_g
	ld	a,(x_kana)
	or	a
	jr	z,mi_w
	xor	a
	ld	(x_kana),a
	call	mi_tg
	jp	mi_d
mi_w:	ei
	halt
	jr	mi_k
mi_tg:	ld	a,(x_xon)
	xor	1
	ld	(x_xon),a
	xor	a
	ld	(x_st),a
	jp	hx_led
mi_g:	cp	1Bh
	jr	nz,mi_1
	call	esc_up
	call	hx_off
	scf
	ret
mi_1:	cp	0Dh
	jr	nz,mi_t
	ld	a,(mn_il)
	or	a
	jr	z,mi_k
	call	hx_off
	or	a
	ret				; NC
mi_t:	cp	9
	jr	nz,mi_2
	call	mi_tg
	jp	mi_d
mi_2:	cp	8
	jr	z,mi_bs
	cp	7Fh
	jr	z,mi_bs
	cp	20h
	jr	c,mi_k
	cp	7Fh
	jr	nc,mi_k
	ld	c,a
	ld	a,(x_xon)
	or	a
	jr	z,mi_nh
	ld	a,c
	call	hx_key
	jp	c,mi_d
mi_nh:	ld	a,(mn_ie)
	or	a
	jr	z,mi_3
	ld	a,c
	cp	'='
	jr	z,mi_k
mi_3:	ld	a,(mn_il)
	ld	hl,mn_im
	cp	(hl)
	jr	nc,mi_k
	ld	e,a
	ld	d,0
	ld	hl,(mn_ib)
	add	hl,de
	ld	(hl),c
	inc	hl
	ld	(hl),0
	ld	hl,mn_il
	inc	(hl)
	jp	mi_d
mi_bs:	ld	a,(x_st)
	or	a
	jr	z,mi_b0
	call	hx_cbs
	jp	mi_d
mi_b0:	ld	a,(mn_il)
	or	a
	jp	z,mi_k
	dec	a
	ld	e,a
	ld	d,0
	ld	hl,(mn_ib)
	add	hl,de
	ld	a,(hl)
	cp	0A1h
	jr	c,mi_b1
	ld	a,e
	or	a
	jr	z,mi_b1
	dec	e
	dec	hl
mi_b1:	ld	(hl),0
	ld	a,e
	ld	(mn_il),a
	jp	mi_d

; ---------------------------------------------------------------- text edits
; HL = line -> DE = just after its line end (HL kept)
mn_le:	push	hl
mle1:	ld	a,(hl)
	or	a
	jr	z,mle2
	inc	hl
	cp	10
	jr	nz,mle1
mle2:	ex	de,hl
	pop	hl
	ret
; delete [HL, DE)
mn_cut:	push	hl
	ld	hl,(mn_end)
	or	a
	sbc	hl,de
	inc	hl
	ld	b,h
	ld	c,l
	pop	hl
	ex	de,hl
	ldir
	dec	de
	ld	(mn_end),de
	ret
; insert BC bytes from DE at HL
mn_pin:	ld	(mn_ps),hl
	ld	(mn_pl),bc
	ld	(mn_pt),de
	ld	hl,(mn_end)
	ld	de,(mn_pl)
	add	hl,de
	ex	de,hl
	ld	hl,(mn_end)
	push	hl
	ld	bc,(mn_ps)
	or	a
	sbc	hl,bc
	inc	hl
	ld	b,h
	ld	c,l
	pop	hl
	lddr
	ld	hl,(mn_pt)
	ld	de,(mn_ps)
	ld	bc,(mn_pl)
	ldir
	ld	hl,(mn_end)
	ld	de,(mn_pl)
	add	hl,de
	ld	(mn_end),hl
	ret
; mn_tmp = [CR LF] "MENU title = command" CR LF ; DE = mn_tmp, BC = its length
mn_build:
	ld	de,mn_tmp
	ld	a,(mn_pre)
	or	a
	jr	z,mb1
	ld	a,13
	ld	(de),a
	inc	de
	ld	a,10
	ld	(de),a
	inc	de
mb1:	ld	hl,mn_kw5
	call	copy_z
	ld	hl,mn_tb
	call	copy_z
	ld	hl,mn_eq
	call	copy_z
	ld	hl,mn_cb
	call	copy_z
	ld	a,13
	ld	(de),a
	inc	de
	ld	a,10
	ld	(de),a
	inc	de
	xor	a
	ld	(de),a
	ld	hl,0-(mn_tmp)
	add	hl,de
	ld	b,h
	ld	c,l
	ld	de,mn_tmp
	ret
; write MB back to the INI (a failure reads the old file again) and list the items again
mn_save:
	call	mn_pth
	ld	de,specbuf
	xor	a
	ld	b,0
	ld	c,F_CREATE
	call	dosx
	or	a
	jp	nz,mn_load
	ld	a,b
	ld	(hdl),a
	ld	hl,(mn_end)
	ld	de,MB
	or	a
	sbc	hl,de
	ld	a,h
	or	l
	jr	nz,sv1
	ld	hl,MB
	ld	(hl),13
	inc	hl
	ld	(hl),10
	inc	hl
	ld	(hl),0
	ld	(mn_end),hl
	ld	hl,2
sv1:	ld	de,MB
	ld	c,F_WRITE
	call	BDOS
	ld	a,(hdl)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	jp	mn_scan
