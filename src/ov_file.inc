; file operations overlay (slot 0): copy / delete / move / new folder / rename
; ---------------------------------------------------------------- Ins copy / Del delete / ^X move
; selection (attr bit 6) or the cursor entry; folders are done recursively
k_copy:	xor	a
	jr	fo_go
k_del:	ld	a,1
	jr	fo_go
k_move:	ld	a,2
fo_go:	ld	(fop),a
	call	cur_panel
	ld	(fsp),ix
	call	oth_panel
	ld	(fdp),ix
	ld	ix,(fsp)
	call	sel_scan
	ld	hl,(scnt)
	ld	a,h
	or	l
	jr	nz,fo_m
	call	cur_entry
	jp	c,kl0
	call	is_dotdot
	jp	z,kl0
	ld	hl,(rent)
	ld	(fent),hl
	ld	(cfn),hl
	jr	fo_q
fo_m:	ld	hl,(scnt)
	ld	de,specbuf
	call	put_dec16
	ld	hl,s_selc
	call	copy_z
	ld	hl,specbuf
	ld	(cfn),hl
fo_q:	ld	hl,s_cping
	ld	(ftitle),hl
	ld	hl,s_cpq
	ld	a,(fop)
	or	a
	jr	z,fo_q2
	ld	hl,s_dling
	ld	(ftitle),hl
	ld	hl,s_dlq
	dec	a
	jr	z,fo_q2
	ld	hl,s_mving
	ld	(ftitle),hl
	ld	hl,s_mvq
fo_q2:	call	confirm
	jp	nz,draw_all_k
	; same folder? (copy / move only)
	ld	a,(fop)
	cp	1
	jr	z,fo_ns
	ld	ix,(fsp)
	call	ixl_path
	push	hl
	ld	ix,(fdp)
	call	ixl_path
	pop	de
	call	streq
	ld	hl,s_same
	jp	z,msg_end
fo_ns:	ld	ix,(fsp)
	call	ixl_path
	ld	b,(hl)
	ld	ix,(fdp)
	call	ixl_path
	ld	a,(hl)
	sub	b
	ld	a,1
	jr	z,fo_s1
	xor	a
fo_s1:	ld	(fsame),a
	xor	a
	ld	(ovm),a
	ld	(fabt),a
	ld	hl,0
	ld	(fnmp),hl
	call	cp_draw
	ld	hl,(scnt)
	ld	a,h
	or	l
	jr	nz,fo_ml
	ld	hl,(fent)
	call	fo_one
	jr	fo_end
fo_ml:	ld	hl,0
	ld	(fidx),hl
fo_lp:	ld	a,(fabt)
	or	a
	jr	nz,fo_end
	ld	ix,(fsp)
	call	ixl_cnt
	ld	de,(fidx)
	or	a
	sbc	hl,de
	jr	z,fo_end
	ld	ix,(fsp)
	call	ent_ptr
	push	hl
	ld	de,13
	add	hl,de
	bit	6,(hl)
	pop	hl
	jr	z,fo_nx
	call	fo_one
fo_nx:	ld	hl,(fidx)
	inc	hl
	ld	(fidx),hl
	jr	fo_lp
fo_end:	call	kilbuf
	call	reread
	ld	ix,pan0
	call	clamp_cur
	ld	ix,pan1
	call	clamp_cur
	jp	draw_all_k

; HL = source entry (in the active panel)
fo_one:	ld	(fent),hl
	xor	a
	ld	(fskp),a
	ld	(fdepth),a
	ld	ix,(fsp)
	ld	hl,(fent)
	ld	de,spath
	call	mkpath
	ld	ix,(fdp)
	ld	hl,(fent)
	ld	de,dpath
	call	mkpath
	ld	hl,(fent)
	ld	de,13
	add	hl,de
	ld	a,(hl)
	ld	(fattr),a
	ld	a,(fop)
	or	a
	jr	z,fo_dc
	dec	a
	jr	z,fo_dd
	ld	a,(fsame)
	or	a
	jp	nz,fo_mvs
fo_xm:	call	fo_dc
	ld	a,(fabt)
	or	a
	ret	nz
	ld	a,(fskp)
	or	a
	ret	nz
fo_dd:	ld	hl,(fent)
	ld	de,13
	add	hl,de
	ld	a,(hl)
	and	10h
	jp	z,del_file
	jp	tr_del

fo_dc:	ld	a,(fattr)
	and	10h
	jr	nz,fo_dd2
	ld	hl,(fent)
	ld	de,16
	add	hl,de
	ld	(fszp),hl
	jp	cp_file
fo_dd2:	ld	hl,spath
	ld	de,dpath
	call	fo_in
	ld	a,0FCh
	jp	z,fo_err
	jp	tr_copy

; Z = path DE is the folder HL or inside it
fo_in:	ld	a,(hl)
	or	a
	jr	z,fi_e
	ld	b,a
	ld	a,(de)
	cp	b
	ret	nz
	inc	hl
	inc	de
	jr	fo_in
fi_e:	ld	a,(de)
	or	a
	ret	z
	cp	'\'
	ret

; HL = ASCIIZ, DE = ASCIIZ : Z = equal
streq:	ld	a,(de)
	cp	(hl)
	ret	nz
	or	a
	ret	z
	inc	hl
	inc	de
	jr	streq

; HL = string -> HL = its NUL, B = length
str_end:
	ld	b,0
stre1:	ld	a,(hl)
	or	a
	ret	z
	inc	hl
	inc	b
	jr	stre1

; ESC pressed -> abort
fo_esc:	call	escq
	jr	c,foe1
	ld	a,7
	call	snsmat
	bit	2,a
	ret	nz
foe1:	ld	a,1
	ld	(fabt),a
	ld	hl,s_abort
	ld	(msgp),hl
	jp	kilbuf

; show the last component of spath in the progress box ; (fnmp) = it
fo_nm:	ld	hl,spath
	ld	d,h
	ld	e,l
fnm1:	ld	a,(hl)
	or	a
	jr	z,fnm2
	inc	hl
	cp	'\'
	jr	nz,fnm1
	ld	d,h
	ld	e,l
	jr	fnm1
fnm2:	ld	(fnmp),de
	ld	a,C_PN
	ld	(fcol),a
	ld	hl,97
	ld	de,86
	ld	bc,318
	ld	a,12
	call	rcx
	ld	a,C_TX
	ld	(tcol),a
	ld	hl,106
	ld	(tx),hl
	ld	hl,87
	ld	(ty),hl
	ld	hl,(fnmp)
	jp	puts

; A = error code -> dialog, abort the whole job
fo_err:	ld	hl,s_exist
	cp	0FFh
	jr	z,fe_s
	ld	hl,s_long
	cp	0FEh
	jr	z,fe_s
	ld	hl,s_deep
	cp	0FDh
	jr	z,fe_s
	ld	hl,s_into
	cp	0FCh
	jr	z,fe_s
	ld	b,a
	ld	de,errbuf
	ld	c,F_EXPLAIN
	call	BDOS
	ld	hl,errbuf
fe_s:	push	hl
	ld	a,1
	ld	(fabt),a
	ld	hl,(fnmp)
	ld	(cfn),hl
	pop	hl
	ld	de,s_okh
	jp	confirm_h

; (dpath) exists? -> A = 0 go on, 1 skip, 2 aborted ; (fex) = 1 if a file is to be overwritten
fo_chk:	xor	a
	ld	(fex),a
	ld	(lfn_al),a
	ld	(dk_n),a
	ld	de,dpath
	ld	b,SRCH
	ld	ix,fibt
	ld	c,F_FFIRST
	call	BDOS
	or	a
	jr	z,fk_x
	xor	a
	ret
fk_x:	ld	a,(fibt+14)
	and	10h
	ld	a,0FFh
	jp	nz,fk_err
	ld	a,1
	ld	(fex),a
	call	lc_dst
	ld	a,(lfn_n)
	or	a
	jr	z,fk_q
	ld	b,a
	ld	a,(lfn_n2)
	cp	b
	jr	nz,fk_alias
	call	cmp_names
	jr	nz,fk_alias
fk_q:	ld	a,(ovm)
	cp	1
	jr	z,fk_y
	cp	2
	jr	z,fk_sk
	call	fo_ask
	cp	'Y'
	jr	z,fk_y
	cp	'N'
	jr	z,fk_sk
	cp	'A'
	jr	nz,fk_a2
	ld	a,1
	ld	(ovm),a
	jr	fk_y
fk_a2:	cp	'S'
	jr	nz,fk_esc
	ld	a,2
	ld	(ovm),a
	jr	fk_sk
fk_esc:	ld	a,1
	ld	(fabt),a
	ld	a,2
	ret
fk_y:	xor	a
	ret
fk_alias:
	xor	a
	ld	(dk_n),a
	call	gen_alias
	or	a
	jr	nz,fk_ae
	ld	a,1
	ld	(lfn_al),a
	xor	a
	ld	(fex),a
	ret
fk_ae:	ld	a,0FFh
	jr	fk_err
fk_sk:	xor	a
	ld	(dk_n),a
	ld	hl,fskp
	inc	(hl)
	ld	a,1
	ret
fk_err:	call	fo_err
	ld	a,2
	ret

; overwrite question -> A = 'Y' 'N' 'A' 'S' or 0 (Esc); progress box is restored afterwards
fo_ask:	ld	hl,(fnmp)
	ld	(cfn),hl
	ld	hl,s_ask4
	ld	(hintp),hl
	ld	hl,s_owq
	call	cf_draw
fa_l:	call	dkey
	or	a
	jr	nz,fa_k
	ei
	halt
	jr	fa_l
fa_k:	cp	1Bh
	jr	z,fa_e
	cp	0Dh			; mouse left click = Yes
	jr	nz,fa_c
	ld	a,'Y'
fa_c:	and	0DFh
	cp	'Y'
	jr	z,fa_x
	cp	'N'
	jr	z,fa_x
	cp	'A'
	jr	z,fa_x
	cp	'S'
	jr	nz,fa_l
fa_x:	push	af
	call	cp_draw
	call	fo_nm
	pop	af
	ret
fa_e:	xor	a
	jr	fa_x

; ---------------------------------------------------------------- one file
del_file:
	call	fo_nm
	call	fo_esc
	ld	a,(fabt)
	or	a
	ret	nz
	call	lc_src
	ld	de,spath
	ld	a,1
	ld	l,0
	ld	c,F_ATTR
	call	dosx
	ld	de,spath
	ld	c,F_DELETE
	call	dosx
	or	a
	jp	z,lc_kd
	jp	fo_err

; copy spath -> dpath ; (fszp) -> size, (fattr)
cp_file:
	call	fo_nm
	call	lc_src
	call	fo_chk
	or	a
	ret	nz
	ld	de,spath
	ld	a,1
	ld	c,F_OPEN
	call	BDOS
	or	a
	jp	nz,fo_err
	ld	a,b
	ld	(hs),a
	ld	hl,hs
	ld	(hold_h),hl
	ld	hl,spath
	ld	(hold_p),hl
	ld	de,dpath
	xor	a
	ld	b,a
	ld	c,F_CREATE
	call	dosx
	or	a
	jr	z,cpf_1
	ld	hl,0
	ld	(hold_p),hl
	push	af
	ld	a,(hs)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	pop	af
	jp	fo_err
cpf_1:	ld	a,b
	ld	(hd),a
	; blocks = size >> 13 + 1 (CPSZ = 8192 per read/write)
	ld	hl,(fszp)
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	ld	a,13
cpf_s:	srl	b
	rr	c
	rr	d
	rr	e
	dec	a
	jr	nz,cpf_s
	inc	de
	ld	(cp_tot),de
	ld	hl,0
	ld	(cp_acc),hl
	xor	a
	ld	(cp_bar),a
	call	cp_bg
cpf_l:	call	fo_esc
	ld	a,(fabt)
	or	a
	jr	nz,cpf_ab
	ld	a,(hs)
	ld	b,a
	ld	de,CPBIG
	ld	hl,CPSZ
	ld	c,F_READ
	call	BDOS
	cp	0C7h
	jr	z,cpf_e
	or	a
	jr	nz,cpf_er
cpf_e:	ld	(cp_fin),a
	ld	a,h
	or	l
	jr	z,cpf_ok
	ld	(cp_n),hl
	ld	a,(hd)
	ld	b,a
	ld	de,CPBIG
	ld	hl,(cp_n)
	ld	c,F_WRITE
	call	BDOS
	or	a
	jr	nz,cpf_er
	call	cp_prog
	ld	a,(cp_fin)
	or	a
	jr	z,cpf_l
cpf_ok:	; date / time (handle), attributes (path)
	ld	a,(hs)
	ld	b,a
	xor	a
	ld	c,F_HFTIME
	call	BDOS
	push	de
	pop	ix
	ld	a,(hd)
	ld	b,a
	ld	a,1
	ld	c,F_HFTIME
	call	dosx
	call	cp_close
	ld	a,(fattr)
	and	27h
	ld	l,a
	ld	a,1
	ld	de,dpath
	ld	c,F_ATTR
	call	dosx
	jp	lc_fin
cpf_er:	push	af
	call	cp_close
	ld	de,dpath
	ld	c,F_DELETE
	call	dosx
	pop	af
	jp	fo_err
cpf_ab:	call	cp_close
	ld	de,dpath
	ld	c,F_DELETE
	jp	dosx

cp_close:
	ld	hl,0
	ld	(hold_p),hl
	ld	a,(hs)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	ld	a,(hd)
	ld	b,a
	ld	c,F_CLOSE
	jp	BDOS

; ---------------------------------------------------------------- same drive: move
fo_mvs:	call	fo_nm
	ld	a,(fattr)
	and	10h
	jr	z,fm_f
	ld	hl,spath
	ld	de,dpath
	call	fo_in
	ld	a,0FCh
	jp	z,fo_err
fm_f:	call	lc_src
	call	fo_chk
	or	a
	ret	nz
	ld	a,(lfn_al)
	or	a
	jp	nz,fo_xm
	ld	a,(fex)
	or	a
	jr	z,fm_g
	ld	de,dpath
	ld	c,F_DELETE
	call	dosx
	or	a
	jp	nz,fo_err
fm_g:	ld	ix,(fdp)
	call	ixl_path
	ld	de,spath
	ld	c,F_MOVE
	call	dosx
	or	a
	jp	nz,fo_err
	call	lc_kd
	jp	lc_fin

; ---------------------------------------------------------------- folders
; spath = "\" + "*.*" appended
sp_star:
	ld	hl,spath
	call	str_end
	ld	(hl),'\'
	inc	hl
	ld	(hl),'*'
	inc	hl
	ld	(hl),'.'
	inc	hl
	ld	(hl),'*'
	inc	hl
	ld	(hl),0
	ret

; HL = path buffer, DE = name : append "\name" -> A = 0 ok
fo_ap1:	call	str_end
	ld	a,b
	cp	67
	jr	nc,fo_apx
	ld	(hl),'\'
	inc	hl
	ex	de,hl
	call	copy_z
	xor	a
	ret
fo_apx:	ld	a,0FEh
	ret

; IX = frame (name at +1) : append the name to spath and dpath
fo_app:	push	ix
	pop	de
	inc	de
	push	de
	ld	hl,spath
	call	fo_ap1
	pop	de
	or	a
	ret	nz
	ld	hl,dpath
	jr	fo_ap1

; IX = frame, (ix+64) = dpath length, (ix+65) = spath length
fo_cut:	ld	e,(ix+65)
	ld	d,0
	ld	hl,spath
	add	hl,de
	ld	(hl),0
	ld	e,(ix+64)
	ld	hl,dpath
	add	hl,de
	ld	(hl),0
	ret

; dpath: create the folder (an existing folder is fine) -> A = 0 ok
fo_mkd:	xor	a
	ld	(fnew),a
	ld	de,dpath
	ld	b,SRCH
	ld	ix,fibt
	ld	c,F_FFIRST
	call	BDOS
	or	a
	jr	nz,mkd_n
	ld	a,(fibt+14)
	and	10h
	ld	a,0FFh
	ret	z
	xor	a
	ret
mkd_n:	ld	a,1
	ld	(fnew),a
	xor	a
	ld	b,10h
	ld	de,dpath
	ld	c,F_CREATE
	jp	dosx

; recursive copy: spath -> dpath
tr_copy:
	ld	a,(fdepth)
	cp	MAXD
	ld	a,0FDh
	jp	nc,fo_err
	ld	hl,fdepth
	inc	(hl)
	call	fo_nm
	call	fo_mkd
	or	a
	jp	nz,fo_err
	ld	a,(fnew)
	or	a
	jr	z,trc_nl
	xor	a
	ld	(dk_n),a
	call	lc_src
	call	lc_fin
trc_nl:	ld	hl,dpath
	call	str_end
	ld	c,b
	ld	hl,spath
	call	str_end
	push	bc
	ld	hl,-64
	add	hl,sp
	ld	sp,hl
	ld	ix,0
	add	ix,sp
	call	sp_star
	ld	de,spath
	ld	b,SRCH
	ld	c,F_FFIRST
	call	BDOS
	or	a
	jr	nz,trc_end
trc_l:	ld	ix,0
	add	ix,sp
	ld	a,(ix+14)
	and	08h
	jr	nz,trc_n
	ld	a,(ix+1)
	cp	'.'
	jr	nz,trc_ok
	ld	a,(ix+2)
	or	a
	jr	z,trc_n
	cp	'.'
	jr	nz,trc_ok
	ld	a,(ix+3)
	or	a
	jr	z,trc_n
trc_ok:	call	fo_cut
	call	fo_app
	or	a
	jr	nz,trc_x
	ld	a,(ix+14)
	ld	(fattr),a
	push	ix
	pop	hl
	ld	de,21
	add	hl,de
	ld	(fszp),hl
	ld	a,(fattr)
	and	10h
	jr	nz,trc_d
	call	cp_file
	jr	trc_a
trc_d:	call	tr_copy
trc_a:	ld	a,(fabt)
	or	a
	jr	nz,trc_end
trc_n:	ld	ix,0
	add	ix,sp
	ld	c,F_FNEXT
	call	BDOS
	or	a
	jr	z,trc_l
trc_end:
	ld	ix,0
	add	ix,sp
	call	fo_cut
	ld	hl,66
	add	hl,sp
	ld	sp,hl
	ld	hl,fdepth
	dec	(hl)
	ret
trc_x:	call	fo_err
	jr	trc_end

; recursive delete of the folder spath
tr_del:	ld	a,(fdepth)
	cp	MAXD
	ld	a,0FDh
	jp	nc,fo_err
	ld	hl,fdepth
	inc	(hl)
	ld	hl,spath
	call	str_end
	push	bc
td_l:	call	td_cut
	call	sp_star
	ld	ix,fibd
	ld	de,spath
	ld	b,SRCH
	ld	c,F_FFIRST
	call	BDOS
	or	a
	jr	nz,td_done
td_f:	ld	a,(fibd+14)
	and	08h
	jr	nz,td_n
	ld	a,(fibd+1)
	cp	'.'
	jr	nz,td_do
	ld	a,(fibd+2)
	or	a
	jr	z,td_n
	cp	'.'
	jr	nz,td_do
	ld	a,(fibd+3)
	or	a
	jr	nz,td_do
td_n:	ld	ix,fibd
	ld	c,F_FNEXT
	call	BDOS
	or	a
	jr	z,td_f
	jr	td_done
td_do:	call	td_cut
	ld	hl,spath
	ld	de,fibd+1
	call	fo_ap1
	or	a
	jr	nz,td_x
	ld	a,(fibd+14)
	ld	(fattr),a
	and	10h
	jr	nz,td_d
	call	del_file
	jr	td_a
td_d:	call	tr_del
td_a:	ld	a,(fabt)
	or	a
	jr	z,td_l
	jr	td_end
td_done:
	call	td_cut
	call	fo_nm
	call	lc_src
	ld	de,spath
	ld	c,F_DELETE
	call	dosx
	or	a
	jr	z,td_k
	call	fo_err
	jr	td_end
td_k:	call	lc_kd
td_end:	pop	bc
	ld	hl,fdepth
	dec	(hl)
	ret
td_x:	call	fo_err
	jr	td_end

; spath cut back to the folder (length is on top of the stack: (sp+3) after the call)
td_cut:	ld	ix,0
	add	ix,sp
	ld	e,(ix+3)
	ld	d,0
	ld	hl,spath
	add	hl,de
	ld	(hl),0
	ret


; progress bar (256 px wide): add 256 per block, bar grows by 1 whenever acc >= total blocks
cp_prog:
	ld	hl,(cp_acc)
	ld	de,(cp_tot)
	ld	bc,256
	add	hl,bc
	ld	b,0
cpp1:	or	a
	sbc	hl,de
	jr	c,cpp2
	inc	b
	jr	cpp1
cpp2:	add	hl,de
	ld	(cp_acc),hl
	ld	a,b
	or	a
	ret	z
	ld	hl,cp_bar
	add	a,(hl)
	jr	nc,cpp3
	ld	a,255
cpp3:	ld	(hl),a
; draw the filled part
	ld	a,C_CY
	ld	(fcol),a
	ld	a,(cp_bar)
	ld	c,a
	ld	b,0
	ld	hl,106
	ld	de,106
	ld	a,6
	jp	rcx

cp_draw:
	ld	hl,(ftitle)
	call	box_frame
cp_bg:	ld	a,C_HD
	ld	(fcol),a
	ld	hl,106
	ld	de,106
	ld	bc,256
	ld	a,6
	jp	rcx


; F6: the whole long name of the cursor entry -> lfr / lfn_n, then the dialog
k_ren0:	call	cur_entry
	jp	c,kl0
	xor	a
	ld	(lfn_n),a
	ld	hl,(rent)
	ld	a,(hl)
	cp	'.'
	jp	z,kl0
	ld	de,13
	add	hl,de
	bit	7,(hl)
	jp	z,nm_f6
	call	cur_panel
	ld	hl,(rent)
	ld	de,spath
	call	mkpath
	call	lc_src
	jp	nm_f6

	include	"namedef.inc"
; the name dialog (slot 9) is done: nm_ok, nm_u (the name), nm_al / nm_n11 (the 8.3 name or the alias base), nm_lfn / nm_pc (long-name pieces)
nm_fin:	ld	a,(nm_ok)
	or	a
	jp	z,mk_end
	call	nf_dup
	jr	nz,nf_go
	ld	hl,s_exist
	jp	nf_err
nf_go:	call	cur_panel
	ld	hl,nm_al
	ld	de,dpath
	call	mkpath
	ld	a,(nm_is83)
	or	a
	jr	nz,nf_h
	ld	hl,nm_n11
	ld	de,n11a
	ld	bc,11
	ldir
	call	gen_alias
	or	a
	jr	z,nf_h
	ld	hl,s_fail
	jp	nf_err
nf_h:	ld	a,(nm_mode)
	or	a
	jr	nz,nf_ren
	ld	de,dpath
	xor	a
	ld	b,10h
	ld	c,F_CREATE
	call	dosx
	or	a
	jr	z,nf_lf
	ld	hl,s_fail
	jp	nf_err
nf_ren:	call	cur_panel
	ld	hl,(rent)
	ld	de,dstbuf
	call	mkpath_n
	ld	hl,dstbuf
	ld	de,spath
	call	copy_z
	call	lc_src
	ld	hl,n11a
	ld	de,nm_o11
	ld	bc,11
	ldir
	ld	hl,dpath
	call	pa_split
	ld	hl,n11a
	ld	de,nm_o11
	ld	b,11
nf_c:	ld	a,(de)
	cp	(hl)
	jr	nz,nf_do
	inc	hl
	inc	de
	djnz	nf_c
	jr	nf_k
nf_do:	call	nf_last
	ld	de,dstbuf
	ld	c,F_RENAME
	call	dosx
	or	a
	jr	z,nf_k
	ld	hl,s_rfail
	jp	nf_err
nf_k:	call	lc_kd
; long-name pieces of the new name in front of the (new) 8.3 entry
nf_lf:	ld	a,(nm_lfn)
	or	a
	jr	z,nf_dn
	ld	(lfn_n),a
	ld	l,a
	ld	h,0
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	b,h
	ld	c,l
	ld	hl,nm_pc
	ld	de,lfr
	ldir
	ld	hl,dpath
	call	pa_split
	ld	hl,pbuf
	ld	de,n11a
	call	lf_inst
nf_dn:	call	nf_last
	ld	de,inb
	call	copy_z
	call	read_both
	call	cur_panel
	call	find_cur
mk_end:	call	draw_all
	jp	kl0
nf_err:	ld	(nm_msg),hl
	jp	nm_f9
; another entry whose shown name is 31 chars (maybe cut) and starts like the typed one: compare the whole long names.
; Z = the typed name is taken
nf_dup:	ld	hl,0
	ld	(fidx),hl
nu_l:	call	cur_panel
	ld	hl,(fidx)
	ld	e,(ix+PS_COUNT)
	ld	d,(ix+PS_COUNT+1)
	or	a
	sbc	hl,de
	jp	nc,nu_no
	ld	de,(fidx)
	call	ent_ptr
	ld	(fent),hl
	ld	a,(nm_mode)
	or	a
	jp	z,nu_o
	ld	de,(rent)
	sbc	hl,de
	jp	z,nu_nx			; itself
	ld	hl,(fent)
nu_o:	ld	de,13
	add	hl,de
	bit	7,(hl)
	jp	z,nu_nx
	ld	de,(fidx)
	call	lf_vaddr
	di
	call	vrd
	ld	hl,nm_u
	ld	b,31
nu_p:	in	a,(98h)
	ld	e,a
	in	a,(98h)
	ld	d,a
	or	e
	jp	z,nu_e			; shorter than 31: slot 8 has compared it
	ld	a,d
	or	a
	ld	a,e
	call	z,up_a
	ld	e,a
	inc	hl
	ld	a,(hl)
	cp	d
	jp	nz,nu_e
	dec	hl
	ld	a,d
	or	a
	ld	a,(hl)
	call	z,up_a
	inc	hl
	inc	hl
	cp	e
	jp	nz,nu_e
	djnz	nu_p
	ei
	call	cur_panel
	ld	hl,(fent)
	ld	de,spath
	call	mkpath
	call	lc_src
	ld	a,(lfn_n)
	ld	hl,nm_lfn
	cp	(hl)
	jp	nz,nu_nx
	ld	hl,nm_pc
	ld	de,lfr2
	ld	bc,256
	ldir
	call	cmp_names
	ret	z
	jp	nu_nx
nu_e:	ei
nu_nx:	ld	hl,(fidx)
	inc	hl
	ld	(fidx),hl
	jp	nu_l
nu_no:	or	1
	ret
nf_last:
	ld	hl,dpath
	ld	d,h
	ld	e,l
nfl1:	ld	a,(hl)
	or	a
	jr	z,nfl2
	inc	hl
	cp	'\'
	jr	nz,nfl1
	ld	d,h
	ld	e,l
	jr	nfl1
nfl2:	ex	de,hl
	ret


; ================================================================ long file names: preserve on copy / move / delete
; (raw directory sectors via the body's walker; the DOS operation is done first, then the long-name pieces are fixed up)
F_WRDRV	equ	74h
F_WRABS	equ	30h
F_FLUSH	equ	5Fh

lf_flush:
	ld	b,0FFh
	ld	d,0FFh		; flush and invalidate: DOS must not keep (and write back) a stale copy of a sector we write raw
	ld	c,F_FLUSH
	jp	BDOS

; write SECBUF to sector lf_sh:lf_s : Z = ok
wr_sec:	push	ix
	ld	de,SECBUF
	ld	c,F_SETDTA
	call	BDOS
	ld	a,(lf_nx)
	or	a
	jr	z,ws_old
	ld	hl,(lf_sh)
	ld	de,(lf_s)
	ld	b,1
	ld	a,(lf_drv)
	ld	c,F_WRDRV
	call	BDOS
	pop	ix
	or	a
	ret
ws_old:	ld	de,(lf_s)
	ld	h,1
	ld	a,(lf_drv)
	ld	l,a
	ld	c,F_WRABS
	call	BDOS
	pop	ix
	or	a
	ret

; A = slot 0..15 -> HL = address in SECBUF
slot_ptr:
	ld	l,a
	ld	h,0
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	push	de
	ld	de,SECBUF
	add	hl,de
	pop	de
	ret


; HL = 11-byte name -> A = checksum
lf_sum:	ld	b,11
	xor	a
ls1:	rrca
	add	a,(hl)
	inc	hl
	djnz	ls1
	ret

; HL = "NAME.EXT" ASCIIZ, DE = 11 bytes out (padded, upper case)
to11:	push	de
	push	hl
	ld	h,d
	ld	l,e
	ld	b,11
	ld	a,' '
to1:	ld	(hl),a
	inc	hl
	djnz	to1
	pop	hl
	pop	de
	push	de
	ld	b,8
to2:	ld	a,(hl)
	or	a
	jr	z,to9
	cp	'.'
	jr	z,to3
	call	up_a
	ld	(de),a
	inc	de
	inc	hl
	djnz	to2
to3:	ld	a,(hl)
	or	a
	jr	z,to9
	cp	'.'
	jr	z,to4
	inc	hl
	jr	to3
to4:	inc	hl
	pop	de
	push	de
	ex	de,hl
	ld	bc,8
	add	hl,bc
	ex	de,hl
	ld	b,3
to5:	ld	a,(hl)
	or	a
	jr	z,to9
	call	up_a
	ld	(de),a
	inc	de
	inc	hl
	djnz	to5
to9:	pop	de
	ret

; HL = full path -> pbuf = parent folder, n11a = 11-byte name of the last component
pa_split:
	ld	de,pbuf
	call	copy_z
	ld	hl,pbuf
	ld	d,h
	ld	e,l
ps1:	ld	a,(hl)
	or	a
	jr	z,ps2
	cp	'\'
	jr	nz,ps3
	ld	d,h
	ld	e,l
ps3:	inc	hl
	jr	ps1
ps2:	inc	de
	push	de
	ex	de,hl
	ld	de,n11a
	call	to11
	pop	hl
	dec	hl
	ld	de,pbuf+2
	or	a
	sbc	hl,de
	add	hl,de
	jr	nz,ps4
	inc	hl
ps4:	ld	(hl),0
	ret

; HL = folder path, DE = 11-byte name -> Z = found.  (lc_blk) = position, (lc_ent) = the 8.3 entry
lf_find:
	ld	(lc_tgt),de
	push	hl
	call	lf_flush
	pop	hl
	xor	a
	ld	(lc_found),a
	ld	(hk_cn),a
	ld	(lf_done),a
	ld	(lf_valid),a
	ld	de,h_find
	ld	(lf_hook),de
	call	lf_walk
	ld	a,(lc_found)
	cp	1
	ret

h_find:	ld	hl,(hk_cs)
	ld	(hk_ps),hl
	ld	hl,(hk_csh)
	ld	(hk_psh),hl
	ld	hl,(lf_s)
	ld	(hk_cs),hl
	ld	hl,(lf_sh)
	ld	(hk_csh),hl
	ld	a,(hk_cn)
	ld	(hk_pv),a
	ld	a,1
	ld	(hk_cn),a
	ld	hl,SECBUF
	ld	b,16
	ld	c,0
hf_l:	ld	a,(hl)
	or	a
	jr	z,hf_end
	cp	0E5h
	jr	z,hf_nx
	push	hl
	ld	de,11
	add	hl,de
	ld	a,(hl)
	pop	hl
	cp	0Fh
	jr	z,hf_nx
	push	hl
	push	bc
	ld	de,(lc_tgt)
	ld	b,11
hf_c:	ld	a,(de)
	cp	(hl)
	jr	nz,hf_no
	inc	de
	inc	hl
	djnz	hf_c
	pop	bc
	pop	hl
	ld	a,c
	ld	(lc_k),a
	ld	de,(lf_s)
	ld	(lc_fs),de
	ld	de,(lf_sh)
	ld	(lc_fsh),de
	ld	de,lc_ent
	ld	bc,32
	ldir
	ld	a,1
	ld	(lc_found),a
	ld	(lf_done),a
	ret
hf_no:	pop	bc
	pop	hl
hf_nx:	ld	de,32
	add	hl,de
	inc	c
	djnz	hf_l
	ret
hf_end:	ld	a,1
	ld	(lf_done),a
	ret

; after lf_find: raw long-name pieces just before the entry -> (DE) buffer, nearest first.  A = number (0 = none)
lf_pieces:
	ld	(lc_buf),de
	ld	hl,(lc_tgt)
	call	lf_sum
	ld	(in_sum),a
	xor	a
	ld	(lc_n),a
	ld	(lc_pv),a
	ld	a,(lc_k)
	ld	(lc_j),a
lp_l:	ld	a,(lc_j)
	or	a
	jr	nz,lp_c
	ld	a,(lc_pv)
	or	a
	jr	nz,lp_bad
	ld	a,(hk_pv)
	or	a
	jr	z,lp_bad
	ld	hl,(hk_ps)
	ld	(lf_s),hl
	ld	hl,(hk_psh)
	ld	(lf_sh),hl
	ld	hl,(lf_s)
	call	rd_sec
	jr	nz,lp_bad
	ld	a,1
	ld	(lc_pv),a
	ld	a,16
lp_c:	dec	a
	ld	(lc_j),a
	call	slot_ptr
	push	hl
	ld	de,11
	add	hl,de
	ld	a,(hl)
	cp	0Fh
	jr	nz,lp_bad1
	inc	hl
	inc	hl
	ld	a,(in_sum)
	cp	(hl)
	jr	nz,lp_bad1
	pop	hl
	ld	a,(hl)
	ld	(lc_fl),a
	and	3Fh
	ld	c,a
	ld	a,(lc_n)
	inc	a
	cp	c
	jr	nz,lp_bad
	cp	9
	jr	nc,lp_bad
	ld	(lc_n),a
	push	hl
	dec	a
	ld	l,a
	ld	h,0
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	de,(lc_buf)
	add	hl,de
	ex	de,hl
	pop	hl
	ld	bc,32
	ldir
	ld	a,(lc_fl)
	and	40h
	jr	nz,lp_ok
	jr	lp_l
lp_ok:	ld	a,(lc_n)
	ret
lp_bad1:
	pop	hl
lp_bad:	xor	a
	ret

; HL = position block (10 bytes), A = number of pieces : mark them deleted
lf_kill:
	ld	(lk_n),a
	ld	de,lk_blk
	ld	bc,10
	ldir
	call	lf_flush
	ld	hl,(lk_fs)
	ld	(lf_s),hl
	ld	hl,(lk_fsh)
	ld	(lf_sh),hl
	ld	hl,(lf_s)
	call	rd_sec
	ret	nz
	ld	a,(lk_k)
	ld	b,a
	ld	a,(lk_n)
	ld	c,a
	ld	a,b
	cp	c
	jr	c,lk_m
	ld	a,c
lk_m:	ld	d,a
	ld	e,b
lk_1:	ld	a,d
	or	a
	jr	z,lk_2
	dec	e
	ld	a,e
	call	slot_ptr
	ld	(hl),0E5h
	dec	d
	jr	lk_1
lk_2:	call	wr_sec
	ld	a,(lk_n)
	ld	b,a
	ld	a,(lk_k)
	ld	c,a
	ld	a,b
	sub	c
	jr	c,lk_9
	jr	z,lk_9
	ld	d,a
	ld	a,(lk_pv)
	or	a
	jr	z,lk_9
	ld	hl,(lk_ps)
	ld	(lf_s),hl
	ld	hl,(lk_psh)
	ld	(lf_sh),hl
	ld	hl,(lf_s)
	call	rd_sec
	ret	nz
	ld	e,16
lk_3:	dec	e
	ld	a,e
	call	slot_ptr
	ld	(hl),0E5h
	dec	d
	jr	nz,lk_3
	call	wr_sec
lk_9:	jp	lf_flush

; HL = folder, DE = 11-byte name of an existing entry : write the (lfn_n) pieces of lfr in front of it
lf_inst:
	push	hl
	push	de
	call	li_try		; CY = no run of free slots anywhere in this folder
	pop	de
	pop	hl
	ret	nc
	push	hl
	push	de
	call	lf_grow		; let DOS make the folder one cluster longer, then try once more
	pop	de
	pop	hl
	call	li_try
	ret	nc
li_no:	ld	hl,s_nolfn
	ld	(msgp),hl
	or	a
	ret
li_try:	call	lf_find
	jr	nz,li_no
	ld	a,(lfn_n)
	inc	a
	ld	(in_need),a
	ld	hl,(lc_tgt)
	call	lf_sum
	ld	(in_sum),a
	xor	a
	ld	(lf_done),a
	ld	(in_placed),a
	ld	de,h_run
	ld	(lf_hook),de
	ld	hl,(lf_pathp)
	call	lf_walk
	ld	a,(in_placed)
	or	a
	scf
	ret	z
	ld	hl,(in_ps)
	ld	de,(lc_fs)
	or	a
	sbc	hl,de
	jr	nz,li_er
	ld	hl,(in_psh)
	ld	de,(lc_fsh)
	or	a
	sbc	hl,de
	jr	z,li_ok
li_er:	call	lc_del		; could not be placed where the entry is now: drop the duplicate
li_ok:	call	lf_flush
	or	a
	ret

; mark the entry lf_find found (lc_fs, lc_k) deleted
lc_del:	ld	hl,(lc_fs)
	ld	(lf_s),hl
	ld	hl,(lc_fsh)
	ld	(lf_sh),hl
	ld	hl,(lf_s)
	call	rd_sec
	ret	nz
	ld	a,(lc_k)
	call	slot_ptr
	ld	(hl),0E5h
	jp	wr_sec

; HL = folder : create up to 20 empty files and remove them again. They fill the free slots and then force DOS to add a
; cluster to the folder, which leaves a run of free slots. (The root folder cannot grow: then nothing changes.)
lf_grow:
	ld	(gw_dir),hl
	ld	a,'A'
	ld	(gw_n11+6),a
	ld	de,specbuf
gw_c:	ld	a,(hl)
	ld	(de),a
	or	a
	jr	z,gw_e
	inc	hl
	inc	de
	jr	gw_c
gw_e:	dec	de
	ld	a,(de)
	inc	de
	cp	'\'
	jr	z,gw_n
	ld	a,'\'
	ld	(de),a
	inc	de
gw_n:	ld	hl,gw_nm
	ld	bc,12
	ldir
	ld	hl,-6
	add	hl,de
	ld	(gw_p),hl		; the letter that makes each name different
	call	lf_flush
	ld	b,0			; files made
gw_mk:	push	bc
	ld	de,specbuf
	xor	a
	ld	b,80h			; create new: never touch a file that is already there
	ld	c,F_CREATE
	call	BDOS
	or	a
	jr	nz,gw_st
	ld	c,F_CLOSE		; B = the handle
	call	BDOS
	pop	bc
	inc	b
	ld	hl,(gw_p)
	inc	(hl)
	ld	a,b
	cp	20
	jr	c,gw_mk
	jr	gw_rm
gw_st:	pop	bc
; remove them by marking the entries deleted (they are empty, there is no cluster to free). F_DELETE is not used: it
; refuses some entries with "File is already in use" while the font file is open
gw_rm:	ld	a,b
	or	a
	jp	z,lf_flush
	push	bc
	ld	hl,(gw_dir)
	ld	de,gw_n11
	call	lf_find
	call	z,lc_del
	ld	hl,gw_n11+6
	inc	(hl)
	pop	bc
	dec	b
	jr	gw_rm
gw_nm:	db	'X2TMP$A.$$$',0
gw_n11:	db	'X2TMP$A $$$'
gw_p:	dw	0
gw_dir:	dw	0

; HL = slot, C = slot number : A = 1 if free (deleted, unused, or the entry being relocated)
slot_free:
	ld	a,(hl)
	or	a
	jr	z,sf_y
	cp	0E5h
	jr	z,sf_y
	ld	hl,(lf_s)
	ld	de,(lc_fs)
	or	a
	sbc	hl,de
	jr	nz,sf_n
	ld	hl,(lf_sh)
	ld	de,(lc_fsh)
	or	a
	sbc	hl,de
	jr	nz,sf_n
	ld	a,(lc_k)
	cp	c
	jr	nz,sf_n
sf_y:	ld	a,1
	ret
sf_n:	xor	a
	ret

h_run:	xor	a
	ld	(rn_len),a
	ld	hl,SECBUF
	ld	b,16
	ld	c,0
hr_l:	push	hl
	push	bc
	call	slot_free
	pop	bc
	pop	hl
	or	a
	jr	z,hr_used
	ld	a,(rn_len)
	or	a
	jr	nz,hr_inc
	ld	a,c
	ld	(rn_st),a
	xor	a
hr_inc:	inc	a
	ld	(rn_len),a
	ld	d,a
	ld	a,(in_need)
	cp	d
	jr	z,hr_place
	jr	hr_nx
hr_used:
	xor	a
	ld	(rn_len),a
hr_nx:	ld	de,32
	add	hl,de
	inc	c
	djnz	hr_l
; no room in this sector, the walk goes on.  DOS stops reading a folder at the first 00 entry, so the unused slots left
; behind must become "deleted" (E5), or an entry placed further on (the file itself) disappears
	ld	hl,SECBUF
	ld	b,16
	ld	c,0
hr_z:	ld	a,(hl)
	or	a
	jr	nz,hr_zn
	ld	(hl),0E5h
	inc	c
hr_zn:	add	hl,de
	djnz	hr_z
	ld	a,c
	or	a
	ret	z
	jp	wr_sec
hr_place:
	ld	hl,(lf_s)
	ld	(in_ps),hl
	ld	hl,(lf_sh)
	ld	(in_psh),hl
	ld	a,(lfn_n)
	ld	b,a
	ld	a,(rn_st)
	call	slot_ptr
	ex	de,hl
hr_pl:	ld	a,b
	dec	a
	ld	l,a
	ld	h,0
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	push	de
	ld	de,lfr
	add	hl,de
	pop	de
	push	bc
	ld	bc,32
	ldir
	pop	bc
	ld	hl,-19
	add	hl,de
	ld	a,(in_sum)
	ld	(hl),a
	djnz	hr_pl
	ld	hl,lc_ent
	ld	bc,32
	ldir
	ld	hl,(lf_s)
	ld	de,(lc_fs)
	or	a
	sbc	hl,de
	jr	nz,hr_wr
	ld	hl,(lf_sh)
	ld	de,(lc_fsh)
	or	a
	sbc	hl,de
	jr	nz,hr_wr
	ld	a,(lc_k)
	ld	b,a
	ld	a,(rn_st)
	cp	b
	jr	z,hr_wr
	jr	nc,hr_out
	ld	c,a
	ld	a,(in_need)
	add	a,c
	cp	b
	jr	z,hr_out
	jr	c,hr_out
	jr	hr_wr
hr_out:	ld	a,b
	call	slot_ptr
	ld	(hl),0E5h
hr_wr:	call	wr_sec
	ld	a,1
	ld	(in_placed),a
	ld	(lf_done),a
	ret

; lfr / lfr2 (lfn_n pieces) : Z = same long name
cmp_names:
	ld	a,(lfn_n)
	ld	(cn_c),a
	ld	hl,lfr
	ld	de,lfr2
cn_l:	push	hl
	push	de
	call	cmp_piece
	pop	de
	pop	hl
	ret	nz
	ld	bc,32
	add	hl,bc
	ex	de,hl
	add	hl,bc
	ex	de,hl
	ld	a,(cn_c)
	dec	a
	ld	(cn_c),a
	jr	nz,cn_l
	ret
cmp_piece:
	inc	hl
	inc	de
	ld	b,10
	call	cmp_seg
	ret	nz
	ld	bc,3
	add	hl,bc
	ex	de,hl
	add	hl,bc
	ex	de,hl
	ld	b,12
	call	cmp_seg
	ret	nz
	ld	bc,2
	add	hl,bc
	ex	de,hl
	add	hl,bc
	ex	de,hl
	ld	b,4
cmp_seg:
	ld	a,(hl)
	call	up_a
	ld	c,a
	ld	a,(de)
	call	up_a
	cp	c
	ret	nz
	inc	hl
	inc	de
	djnz	cmp_seg
	ret

; new alias BASE~N.EXT (from n11a) not present in the folder of dpath : A = 0 ok
gen_alias:
	ld	a,'1'
	ld	(ga_n),a
ga_l:	ld	hl,n11a
	ld	de,nbuf
	ld	b,6
ga_b:	ld	a,(hl)
	cp	' '
	jr	z,ga_t
	cp	'~'
	jr	z,ga_t
	ld	(de),a
	inc	hl
	inc	de
	djnz	ga_b
ga_t:	ld	a,'~'
	ld	(de),a
	inc	de
	ld	a,(ga_n)
	ld	(de),a
	inc	de
	ld	hl,n11a+8
	ld	a,(hl)
	cp	' '
	jr	z,ga_e
	ld	a,'.'
	ld	(de),a
	inc	de
	ld	b,3
ga_x:	ld	a,(hl)
	cp	' '
	jr	z,ga_e
	ld	(de),a
	inc	de
	inc	hl
	djnz	ga_x
ga_e:	xor	a
	ld	(de),a
	ld	hl,dpath
	ld	d,h
	ld	e,l
ga_f:	ld	a,(hl)
	or	a
	jr	z,ga_g
	inc	hl
	cp	'\'
	jr	nz,ga_f
	ld	d,h
	ld	e,l
	jr	ga_f
ga_g:	ld	hl,nbuf
	call	copy_z
	ld	de,dpath
	ld	b,SRCH
	ld	ix,fibt
	ld	c,F_FFIRST
	call	BDOS
	or	a
	jr	nz,ga_ok
	ld	a,(ga_n)
	inc	a
	ld	(ga_n),a
	cp	':'
	jr	nz,ga_l
	ld	a,0FFh
	ret
ga_ok:	xor	a
	ret

; capture the long name of spath (-> lfr, lfn_n, sk_blk)
lc_src:	ld	hl,spath
	call	pa_split
	xor	a
	ld	(lfn_n),a
	ld	hl,pbuf
	ld	de,n11a
	call	lf_find
	ret	nz
	ld	de,lfr
	call	lf_pieces
	ld	(lfn_n),a
	or	a
	ret	z
	ld	hl,lc_blk
	ld	de,sk_blk
	ld	bc,10
	ldir
	ret

; long name of an existing dpath -> lfr2, lfn_n2, dk_blk/dk_n
lc_dst:	ld	hl,dpath
	call	pa_split
	xor	a
	ld	(lfn_n2),a
	ld	hl,pbuf
	ld	de,n11a
	call	lf_find
	ret	nz
	ld	de,lfr2
	call	lf_pieces
	ld	(lfn_n2),a
	or	a
	ret	z
	ld	(dk_n),a
	ld	hl,lc_blk
	ld	de,dk_blk
	ld	bc,10
	ldir
	ret

; the destination now exists: drop the overwritten file's pieces, write the source's
lc_fin:	ld	a,(dk_n)
	or	a
	jr	z,lf_a
	ld	hl,dk_blk
	call	lf_kill
	xor	a
	ld	(dk_n),a
lf_a:	ld	a,(lfn_n)
	or	a
	jr	z,lcd9
	ld	hl,dpath
	call	pa_split
	ld	hl,pbuf
	ld	de,n11a
	call	lf_inst
	xor	a
	ret

; the source entry is gone: drop its pieces
lc_kd:	ld	a,(lfn_n)
	or	a
	jr	z,lcd9
	ld	hl,sk_blk
	call	lf_kill
lcd9:	xor	a
	ret
