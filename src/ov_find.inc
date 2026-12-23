
; ================================================================ slot 3: file find (Ctrl+F) and folder tree (Ctrl+W)
; Both walk directories breadth first through the raw FAT walker (lf_walk) with a hook that sees every 8.3 entry
; and its long name.  Folders go into a node table (parent index + name), matches into a result table.
VLEFT	equ	6
VY0	equ	17
NODEMAX	equ	160
RESMAX	equ	160
POOLSZ	equ	3000
FB	equ	VBUF
nodes	equ	FB			; 16 bytes: +0 parent (0FFh = start folder), +1 name (13), +14 long name pointer
results	equ	nodes+NODEMAX*16	; 17 bytes: +0 node, +1 attr, +2 name (13), +15 long name pointer
pool	equ	results+RESMAX*17	; long names, UCS-2, 0000 terminated
ordt	equ	pool+POOLSZ
dept	equ	ordt+NODEMAX
fx	equ	dept+NODEMAX
fx_ncount	equ	fx
fx_rcount	equ	fx+1
fx_qhead	equ	fx+2
fx_cur	equ	fx+3
fx_poolp	equ	fx+4
fx_mode	equ	fx+6
fx_ln_n	equ	fx+7
fx_ln_ok	equ	fx+8
fx_ln_chk	equ	fx+9
fx_has	equ	fx+10
fx_sp	equ	fx+11
fx_sd	equ	fx+13
fx_n	equ	fx+15
fx_sel	equ	fx+17
fx_top	equ	fx+19
fx_rows	equ	fx+21
fx_i	equ	fx+22
fx_y	equ	fx+322
fx_pl	equ	fx+25
fx_lnp	equ	fx+26
fx_ent	equ	fx+28
fx_at	equ	fx+30
fx_ttl	equ	fx+31
fx_ab	equ	fx+324
fx_pthlen	equ	fx+34
fx_pat	equ	fx+40
fx_nm	equ	fx+70
fx_u83	equ	fx+84
fx_lnb	equ	fx+112
fx_base	equ	fx+326
fx_pth	equ	fx+396
fx_str	equ	fx+480

; ---------------------------------------------------------------- Ctrl+F
k_find:	call	cur_panel
	call	ixl_path
	ld	de,fx_base
	call	copy_z
	ld	hl,s_fpr
	call	fx_inp
	jp	z,kl0
	call	fx_mkpat
	xor	a
	ld	(fx_mode),a
	call	fx_scan
	ld	a,(fx_rcount)
	or	a
	jr	nz,kf_l
	ld	hl,s_nores
	jp	msg_end
kf_l:	ld	l,a
	ld	h,0
	ld	(fx_n),hl
	ld	hl,t_fres
	call	fx_ui
	jp	c,draw_all_k
	ld	hl,(fx_sel)
	call	fx_rec17
	ld	a,(hl)
	push	hl
	pop	de
	jp	fx_go

; ---------------------------------------------------------------- Ctrl+W
k_tree:	call	cur_panel
	call	ixl_path
	ld	a,(hl)
	ld	hl,fx_base
	ld	(hl),a
	inc	hl
	ld	(hl),':'
	inc	hl
	ld	(hl),'\'
	inc	hl
	ld	(hl),0
	ld	a,1
	ld	(fx_mode),a
	call	fx_scan
	ld	hl,0
	ld	(fx_n),hl
	xor	a
	ld	b,a
	call	tr_node
	ld	hl,t_tree
	call	fx_ui
	jp	c,draw_all_k
	ld	hl,(fx_sel)
	ld	de,ordt
	add	hl,de
	ld	a,(hl)
	ld	de,0
	jp	fx_go

; A = node, B = depth : append to the tree order, then its children
tr_node:
	push	bc
	push	af
	ld	hl,(fx_n)
	ld	de,ordt
	add	hl,de
	ld	(hl),a
	ld	de,NODEMAX
	add	hl,de
	ld	(hl),b
	ld	hl,(fx_n)
	inc	hl
	ld	(fx_n),hl
	pop	af
	pop	bc
	ld	c,a
	inc	b
	ld	d,a
	inc	d
tn_l:	ld	a,(fx_ncount)
	cp	d
	ret	z
	ret	c
	ld	a,d
	call	nd_ptr
	ld	a,(hl)
	cp	c
	jr	nz,tn_n
	push	bc
	push	de
	ld	a,d
	call	tr_node
	pop	de
	pop	bc
tn_n:	inc	d
	jr	tn_l

; ---------------------------------------------------------------- go to the chosen entry
; A = node, DE = result record (find) or 0 (tree)
fx_go:	push	de
	push	af
	call	cur_panel
	call	ixl_path
	ex	de,hl
	pop	af
	call	nd_path
	call	cur_panel
	call	readdir
	call	cur_panel
	xor	a
	ld	(ix+PS_CUR),a
	ld	(ix+PS_CUR+1),a
	ld	(ix+PS_TOP),a
	ld	(ix+PS_TOP+1),a
	pop	hl
	ld	a,h
	or	l
	jp	z,draw_all_k
	inc	hl
	inc	hl
	ld	de,inb
	ld	bc,13
	ldir
	call	find_cur
	jp	draw_all_k

; ---------------------------------------------------------------- node helpers
nd_ptr:	ld	l,a
	ld	h,0
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	push	de
	ld	de,nodes
	add	hl,de
	pop	de
	ret

; HL = index -> HL = results + index*17
fx_rec17:
	ld	d,h
	ld	e,l
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,de
	ld	de,results
	add	hl,de
	ret

; A = node, DE = dest : full path of the node (ASCIIZ)
nd_path:
	push	af
	ld	hl,fx_base
	call	copy_z
	pop	af
	ld	c,0
np_u:	or	a
	jr	z,np_d
	push	af
	inc	c
	call	nd_ptr
	ld	a,(hl)
	jr	np_u
np_d:	ld	a,c
	or	a
	ret	z
	pop	af
	push	bc
	call	nd_ptr
	inc	hl
	dec	de
	ld	a,(de)
	inc	de
	cp	'\'
	jr	z,np_c
	ld	a,'\'
	ld	(de),a
	inc	de
np_c:	call	copy_z
	pop	bc
	dec	c
	jr	np_d

; ---------------------------------------------------------------- breadth first scan of fx_base
fx_scan:
	ld	a,1
	ld	(fx_ncount),a
	xor	a
	ld	(fx_rcount),a
	ld	(fx_qhead),a
	ld	hl,nodes
	ld	(hl),0FFh
	inc	hl
	ld	(hl),0
	inc	hl
	ld	b,14
fz0:	ld	(hl),0
	inc	hl
	djnz	fz0
	ld	hl,pool
	ld	(fx_poolp),hl
fz_l:	ld	a,(fx_qhead)
	ld	b,a
	ld	a,(fx_ncount)
	cp	b
	ret	z
	call	fx_stat
	ld	a,(fx_qhead)
	ld	(fx_cur),a
	ld	de,fx_pth
	call	nd_path
	ld	hl,fx_pth
	ld	bc,0
fz1:	ld	a,(hl)
	or	a
	jr	z,fz2
	inc	hl
	inc	c
	jr	fz1
fz2:	ld	a,c
	ld	(fx_pthlen),a
	xor	a
	ld	(fx_ln_ok),a
	ld	(lf_done),a
	ld	hl,fh_sec
	ld	(lf_hook),hl
	ld	hl,fx_pth
	call	lf_walk
	ld	hl,fx_qhead
	inc	(hl)
	call	escq
	jr	c,fz_es
	ld	e,0FFh
	ld	c,F_DIRIO
	call	BDOS
	cp	1Bh
	jr	nz,fz_l
	call	esc_fl
fz_es:	jp	esc_up

; status on the info line: "<text> <folders done>/<found>"
fx_stat:
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,0
	ld	de,(v_iy)
	ld	bc,512
	ld	a,12
	call	rcx
	ld	de,fx_str
	ld	a,(fx_qhead)
	ld	l,a
	ld	h,0
	call	fx_num
	ld	a,'/'
	ld	(de),a
	inc	de
	ld	a,(fx_ncount)
	ld	l,a
	ld	h,0
	call	fx_num
	ld	a,' '
	ld	(de),a
	inc	de
	ld	a,(fx_rcount)
	ld	l,a
	ld	h,0
	call	fx_num
	xor	a
	ld	(de),a
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,VLEFT
	ld	(tx),hl
	ld	hl,(v_iy)
	ld	(ty),hl
	ld	hl,s_fscan
	call	puts
	ld	a,C_T2
	ld	(tcol),a
	ld	hl,fx_str
	jp	puts

; HL = number -> (DE++), 0 shown as "0"
fx_num:	ld	a,h
	or	l
	jr	nz,fn1
	ld	a,'0'
	ld	(de),a
	inc	de
	ret
fn1:	jp	put_dec16

; ---------------------------------------------------------------- directory sector hook
fh_sec:	ld	hl,SECBUF
	ld	b,16
fh_l:	push	bc
	push	hl
	call	fh_ent
	pop	hl
	ld	de,32
	add	hl,de
	pop	bc
	ld	a,(lf_done)
	or	a
	ret	nz
	djnz	fh_l
	ret

fh_ent:	ld	a,(hl)
	or	a
	jr	nz,fe1
	ld	a,1
	ld	(lf_done),a
	ret
fe1:	cp	0E5h
	jp	z,fe_rs
	push	hl
	ld	de,11
	add	hl,de
	ld	a,(hl)
	pop	hl
	cp	0Fh
	jr	z,fe_lfn
	and	08h
	jp	nz,fe_rs
	ld	a,(hl)
	cp	'.'
	jp	nz,fe_sfn
fe_rs:	xor	a
	ld	(fx_ln_ok),a
	ret
; long name piece
fe_lfn:	ld	a,(hl)
	and	40h
	jr	z,fl_n
	push	hl
	ld	hl,fx_lnb
	ld	de,fx_lnb+1
	ld	bc,209
	ld	(hl),0
	ldir
	pop	hl
	ld	a,(hl)
	and	3Fh
	ld	(fx_ln_n),a
	push	hl
	ld	de,13
	add	hl,de
	ld	a,(hl)
	ld	(fx_ln_chk),a
	pop	hl
	ld	a,1
	ld	(fx_ln_ok),a
	jr	fl_c
fl_n:	ld	a,(fx_ln_ok)
	or	a
	ret	z
	ld	a,(hl)
	and	3Fh
	ld	b,a
	ld	a,(fx_ln_n)
	dec	a
	cp	b
	jp	nz,fe_rs
	ld	(fx_ln_n),a
	push	hl
	ld	de,13
	add	hl,de
	ld	a,(fx_ln_chk)
	cp	(hl)
	pop	hl
	jp	nz,fe_rs
fl_c:	ld	a,(fx_ln_n)
	or	a
	jp	z,fe_rs
	cp	9
	jp	nc,fe_rs
	dec	a
	push	hl
	ld	l,a
	ld	h,0
	add	hl,hl
	push	hl
	add	hl,hl
	add	hl,hl
	push	hl
	add	hl,hl
	pop	de
	add	hl,de
	pop	de
	add	hl,de
	ld	de,fx_lnb
	add	hl,de
	ex	de,hl
	pop	hl
	inc	hl
	ld	bc,10
	ldir
	inc	hl
	inc	hl
	inc	hl
	ld	bc,12
	ldir
	inc	hl
	inc	hl
	ld	bc,4
	ldir
	ret
; 8.3 entry
fe_sfn:	ld	(fx_ent),hl
	xor	a
	ld	(fx_has),a
	ld	a,(fx_ln_ok)
	or	a
	jr	z,fs_n
	ld	a,(fx_ln_n)
	cp	1
	jr	nz,fs_n
	call	fx_sum
	ld	b,a
	ld	a,(fx_ln_chk)
	cp	b
	jr	nz,fs_n
	ld	a,1
	ld	(fx_has),a
fs_n:	xor	a
	ld	(fx_ln_ok),a
	ld	hl,(fx_ent)
	ld	de,fx_nm
	call	fx_dot
	ld	hl,0
	ld	(fx_lnp),hl
	ld	a,(fx_has)
	or	a
	call	nz,fx_pool
	ld	hl,(fx_ent)
	ld	de,11
	add	hl,de
	ld	a,(hl)
	ld	(fx_at),a
	ld	a,(fx_mode)
	or	a
	jr	nz,fs_d
	call	fx_match
	call	z,fx_addres
fs_d:	ld	a,(fx_at)
	and	10h
	ret	z
	jp	fx_addnode

; HL = entry -> A = checksum of its 11 name bytes
fx_sum:	ld	hl,(fx_ent)
	ld	b,11
	xor	a
fm1:	rrca
	add	a,(hl)
	inc	hl
	djnz	fm1
	ret

; HL = entry, DE = dest : "NAME.EXT"
fx_dot:	push	hl
	ld	b,8
fd1:	ld	a,(hl)
	cp	' '
	jr	z,fd2
	ld	(de),a
	inc	de
	inc	hl
	djnz	fd1
fd2:	pop	hl
	ld	bc,8
	add	hl,bc
	ld	a,(hl)
	cp	' '
	jr	z,fd9
	ld	a,'.'
	ld	(de),a
	inc	de
	ld	b,3
fd3:	ld	a,(hl)
	cp	' '
	jr	z,fd9
	ld	(de),a
	inc	de
	inc	hl
	djnz	fd3
fd9:	xor	a
	ld	(de),a
	ret

; long name -> pool (fx_lnp stays 0 when the pool is full)
fx_pool:
	ld	hl,(fx_poolp)
	ld	de,pool+POOLSZ-84
	or	a
	sbc	hl,de
	ret	nc
	ld	hl,(fx_poolp)
	ld	(fx_lnp),hl
	ex	de,hl
	ld	hl,fx_lnb
	ld	b,40
fp1:	ld	a,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	(de),a
	inc	de
	or	c
	ld	a,c
	ld	(de),a
	inc	de
	jr	z,fp9
	djnz	fp1
	xor	a
	ld	(de),a
	inc	de
	ld	(de),a
	inc	de
fp9:	ld	(fx_poolp),de
	ret

; the entry matches the pattern (8.3 name, else long name)? Z = yes
fx_match:
	ld	hl,fx_nm
	ld	de,fx_u83
fq1:	ld	a,(hl)
	ld	(de),a
	inc	de
	xor	a
	ld	(de),a
	inc	de
	ld	a,(hl)
	inc	hl
	or	a
	jr	nz,fq1
	ld	de,fx_u83
	call	mt_go
	ret	z
	ld	a,(fx_has)
	or	a
	jr	z,fq9
	ld	de,fx_lnb
	call	mt_go
	ret
fq9:	or	1
	ret

; DE = subject (UCS-2), pattern fx_pat : Z = match.  '*' any run, '?' one char, case folded
mt_go:	ld	hl,fx_pat
	ld	bc,0
	ld	(fx_sp),bc
mg_l:	ld	a,(hl)
	cp	'*'
	jr	nz,mg_c
mg_s:	inc	hl
	ld	a,(hl)
	cp	'*'
	jr	z,mg_s
	or	a
	ret	z
	ld	(fx_sp),hl
	ld	(fx_sd),de
	jr	mg_l
mg_c:	or	a
	jr	z,mg_e
	ld	a,(de)
	ld	c,a
	inc	de
	ld	a,(de)
	dec	de
	ld	b,a
	or	c
	jr	z,mg_f
	ld	a,(hl)
	cp	'?'
	jr	z,mg_ok
	ld	a,b
	or	a
	jr	nz,mg_f
	ld	a,c
	call	up_a
	cp	(hl)
	jr	nz,mg_f
mg_ok:	inc	hl
	inc	de
	inc	de
	jr	mg_l
mg_e:	ld	a,(de)
	ld	c,a
	inc	de
	ld	a,(de)
	dec	de
	or	c
	ret	z
mg_f:	ld	hl,(fx_sp)
	ld	a,h
	or	l
	jr	z,mg_no
	ld	de,(fx_sd)
	ld	a,(de)
	ld	c,a
	inc	de
	ld	a,(de)
	or	c
	jr	z,mg_no
	inc	de
	ld	(fx_sd),de
	jr	mg_l
mg_no:	or	1
	ret

; record the current entry as a result
fx_addres:
	ld	a,(fx_rcount)
	cp	RESMAX
	ret	nc
	ld	l,a
	ld	h,0
	call	fx_rec17
	inc	a
	ld	(fx_rcount),a
	ld	a,(fx_cur)
	ld	(hl),a
	inc	hl
	ld	a,(fx_at)
	ld	(hl),a
	inc	hl
	ex	de,hl
	ld	hl,fx_nm
	ld	bc,13
	ldir
	ex	de,hl
	ld	de,(fx_lnp)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	ret

; record the current entry (a folder) as a node to walk later
fx_addnode:
	ld	a,(fx_ncount)
	cp	NODEMAX
	ret	nc
	ld	hl,fx_nm
	ld	c,0
fa1:	ld	a,(hl)
	or	a
	jr	z,fa2
	inc	hl
	inc	c
	jr	fa1
fa2:	ld	a,(fx_pthlen)
	add	a,c
	add	a,2
	cp	66
	ret	nc
	ld	a,(fx_ncount)
	call	nd_ptr
	inc	a
	ld	(fx_ncount),a
	ld	a,(fx_cur)
	ld	(hl),a
	inc	hl
	ex	de,hl
	ld	hl,fx_nm
	ld	bc,13
	ldir
	ex	de,hl
	ld	de,(fx_lnp)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	ret

; ---------------------------------------------------------------- pattern input (info line)
; HL = prompt : Z = nothing entered
fx_inp:	ld	(fx_ttl),hl
	xor	a
	ld	(fx_pl),a
	ld	(fx_pat),a
fi_d:	ld	a,C_BG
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
	ld	hl,(fx_ttl)
	call	puts
	ld	a,C_TX
	ld	(tcol),a
	ld	hl,fx_pat
	call	puts
fi_k:	call	dkey
	or	a
	jr	nz,fi_g
	ei
	halt
	jr	fi_k
fi_g:	cp	0Dh
	jr	z,fi_ok
	cp	1Bh
	jr	z,fi_no
	cp	8
	jr	z,fi_bs
	cp	20h
	jr	c,fi_k
	cp	7Fh
	jr	nc,fi_k
	ld	b,a
	ld	a,(fx_pl)
	cp	24
	jr	nc,fi_k
	ld	e,a
	ld	d,0
	ld	hl,fx_pat
	add	hl,de
	ld	a,b
	call	up_a
	ld	(hl),a
	inc	hl
	ld	(hl),0
	ld	a,e
	inc	a
	ld	(fx_pl),a
	jp	fi_d
fi_bs:	ld	a,(fx_pl)
	or	a
	jp	z,fi_k
	dec	a
	ld	(fx_pl),a
	ld	e,a
	ld	d,0
	ld	hl,fx_pat
	add	hl,de
	ld	(hl),0
	jp	fi_d
fi_no:	xor	a
	ld	(fx_pl),a
fi_ok:	ld	a,(fx_pl)
	or	a
	ret

; no wildcard typed: search "*text*"
fx_mkpat:
	ld	hl,fx_pat
mk1:	ld	a,(hl)
	or	a
	jr	z,mk2
	cp	'*'
	ret	z
	cp	'?'
	ret	z
	inc	hl
	jr	mk1
mk2:	ld	de,fx_pth
	ld	a,'*'
	ld	(de),a
	inc	de
	ld	hl,fx_pat
	call	copy_z
	ld	a,'*'
	ld	(de),a
	inc	de
	xor	a
	ld	(de),a
	ld	hl,fx_pth
	ld	de,fx_pat
	jp	copy_z

; ---------------------------------------------------------------- list screen
; (fx_n) items, HL = title.  Carry = cancelled, else (fx_sel) = chosen item
fx_ui:	ld	(fx_ttl),hl
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,(v_ht)
	ld	(fh8),hl
	ld	hl,0
	ld	de,0
	ld	bc,512
	call	rcxh
	ld	hl,(v_iy)
	ld	de,VY0
	or	a
	sbc	hl,de
	ld	b,0
fu_d:	ld	de,11
	or	a
	sbc	hl,de
	jr	c,fu_r
	inc	b
	jr	fu_d
fu_r:	ld	a,b
	ld	(fx_rows),a
	ld	(fu_mln),a
	ld	hl,0
	ld	(fx_sel),hl
	ld	(fx_top),hl
fu_dr:	call	fu_draw
fu_k:	ld	hl,fu_mlt
	call	dkeyl
	or	a
	jr	nz,fu_g
	ei
	halt
	jr	fu_k
fu_g:	cp	0Dh
	jr	z,fu_ok
	cp	1Bh
	jr	z,fu_no
	cp	1Fh
	jr	z,fu_dn
	cp	1Eh
	jr	z,fu_up
	cp	1Ch
	jr	z,fu_pd
	cp	1Dh
	jr	z,fu_pu
	cp	0Bh
	jr	nz,fu_k
	ld	hl,0
	ld	(fx_sel),hl
	jr	fu_adj
fu_ok:	call	kilbuf
	or	a
	ret
fu_no:	call	kilbuf
	scf
	ret
fu_dn:	ld	bc,1
	jr	fu_mv
fu_up:	ld	bc,-1
	jr	fu_mv
fu_pd:	ld	a,(fx_rows)
	dec	a
	ld	c,a
	ld	b,0
	jr	fu_mv
fu_pu:	ld	a,(fx_rows)
	dec	a
	ld	c,a
	ld	b,0
	ld	hl,0
	or	a
	sbc	hl,bc
	ld	b,h
	ld	c,l
fu_mv:	ld	hl,(fx_sel)
	add	hl,bc
	bit	7,h
	jr	z,fu_m1
	ld	hl,0
fu_m1:	ld	de,(fx_n)
	push	hl
	or	a
	sbc	hl,de
	pop	hl
	jr	c,fu_m2
	ld	hl,(fx_n)
	dec	hl
fu_m2:	ld	(fx_sel),hl
fu_adj:	ld	hl,(fx_sel)
	ld	de,(fx_top)
	or	a
	sbc	hl,de
	jr	nc,fu_a1
	ld	hl,(fx_sel)
	ld	(fx_top),hl
	jp	fu_dr
fu_a1:	ld	a,(fx_rows)
	ld	c,a
	ld	b,0
	or	a
	sbc	hl,bc
	jp	c,fu_dr
	ld	hl,(fx_sel)
	or	a
	sbc	hl,bc
	inc	hl
	ld	(fx_top),hl
	jp	fu_dr

fu_draw:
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
	ld	hl,(fx_ttl)
	call	puts
	ld	hl,VY0
	ld	(fx_y),hl
	ld	hl,(fx_top)
	ld	(fx_i),hl
	ld	a,(fx_rows)
	ld	(fx_ab),a
fu_r2:	call	fx_drow
	ld	hl,(fx_y)
	ld	de,11
	add	hl,de
	ld	(fx_y),hl
	ld	hl,(fx_i)
	inc	hl
	ld	(fx_i),hl
	ld	hl,fx_ab
	dec	(hl)
	jr	nz,fu_r2
	ld	a,C_BG
	ld	(fcol),a
	ld	hl,0
	ld	de,(v_iy)
	ld	bc,512
	ld	a,12
	call	rcx
	ld	de,fx_str
	ld	hl,(fx_sel)
	inc	hl
	call	fx_num
	ld	a,'/'
	ld	(de),a
	inc	de
	ld	hl,(fx_n)
	call	fx_num
	xor	a
	ld	(de),a
	ld	a,C_T2
	ld	(tcol),a
	ld	hl,VLEFT
	ld	(tx),hl
	ld	hl,(v_iy)
	ld	(ty),hl
	ld	hl,fx_str
	call	puts
	ld	hl,100
	ld	(tx),hl
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,t_lh
	jp	puts

; one row: item (fx_i) at y = (fx_y)
fx_drow:
	ld	hl,(fx_i)
	ld	de,(fx_sel)
	or	a
	sbc	hl,de
	ld	a,C_BG
	ld	b,C_TX
	jr	nz,dr_c
	ld	a,C_AC
	ld	b,C_DK
dr_c:	ld	(fcol),a
	ld	a,b
	ld	(tcol),a
	ld	hl,0
	ld	de,(fx_y)
	ld	bc,512
	ld	a,11
	call	rcx
	ld	hl,(fx_i)
	ld	de,(fx_n)
	or	a
	sbc	hl,de
	ret	nc
	ld	hl,(fx_y)
	ld	(ty),hl
	ld	hl,VLEFT
	ld	(tx),hl
	ld	a,(fx_mode)
	or	a
	jr	nz,dr_tr
	ld	hl,(fx_i)
	call	fx_rec17
	push	hl
	ld	de,15
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	pop	hl
	push	hl
	ld	hl,290
	ld	(clipx),hl
	ld	a,d
	or	e
	jr	z,dr_s
	ex	de,hl
	call	putu
	jr	dr_p
dr_s:	pop	hl
	push	hl
	inc	hl
	inc	hl
	call	puts
dr_p:	pop	hl
	ld	a,(hl)
	ld	de,fx_pth
	call	nd_path
	ld	hl,300
	ld	(tx),hl
	ld	a,(fcol)
	cp	C_AC
	jr	z,dr_p2
	ld	a,C_T2
	ld	(tcol),a
dr_p2:	ld	hl,fx_pth
	jp	puts
dr_tr:	ld	hl,(fx_i)
	ld	de,ordt
	add	hl,de
	ld	a,(hl)
	push	af
	ld	de,NODEMAX
	add	hl,de
	ld	a,(hl)
	ld	l,a
	ld	h,0
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	de,VLEFT
	add	hl,de
	ld	(tx),hl
	ld	hl,500
	ld	(clipx),hl
	pop	af
	or	a
	jr	nz,dr_n
	ld	hl,fx_base
	jp	puts
dr_n:	call	nd_ptr
	push	hl
	ld	de,14
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	pop	hl
	ld	a,d
	or	e
	jr	z,dr_t
	ex	de,hl
	jp	putu
dr_t:	inc	hl
	jp	puts

	include	"ovs_find.inc"
fu_mlt:	dw	17
	db	11
fu_mln:	db	0
	dw	fx_sel,fx_top,fx_n
	db	1
