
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
	jp	q_run
k_menu:	ld	hl,mnl
	ld	(q_base),hl
	ld	a,80
	ld	(q_sz),a
	ld	hl,q_tm
	ld	(q_ttl),hl
	ld	hl,q_hm
	ld	(q_hnt),hl
	xor	a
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
	ld	a,(q_mode)
	or	a
	jp	z,q_run2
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
	cp	14h
	jr	z,nv_th
	cp	21h
	jp	c,kl0
	cp	7Fh
	jp	nc,kl0
	jp	nv_type
; Ctrl+T : light / dark theme
nv_th:	ld	a,(theme)
	xor	1
	ld	(theme),a
	ld	a,1
	ld	(ini_dirty),a
	call	set_pal
	jp	kl0
nv_ctrl:	ld	a,6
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
; menu: run the line through the shell like a program
q_run2:	ld	de,PROGBUF
	call	copy_z
	xor	a
	ld	(rg_dir),a
	jp	rg_sh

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
