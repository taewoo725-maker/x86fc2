
; ================================================================ slot 1: X86FC2.INI (screen mode, sort order, active panel)
; text file next to the COM:  SCREEN = 212|424   SORT = NAME|EXT|SIZE|DATE   PANEL = LEFT|RIGHT
; ini_v = values found in the file (0FFh = absent): screen, sort, panel

INIOUT	equ	VBUF+VBSZ+1100		; rewrite buffer (after the slot variables, below the hook at B000h); the file is read into all of VBUF
ini_ld:	ld	a,1
	ld	(ini_lq),a
	call	ini_rd
	xor	a
	ld	(ini_lq),a
	ld	a,(ini_v)
	cp	0FFh
	jr	z,il1
	ld	(ilace),a
il1:	ld	a,(ini_v+1)
	cp	0FFh
	jr	z,il2
	ld	(smode),a
il2:	ld	a,(ini_v+2)
	cp	0FFh
	ret	z
	ld	(actp),a
	ret

; lists only (Quick-Dir, menu)
ini_ll:	ld	a,1
	ld	(ini_lq),a
	call	ini_rd
	xor	a
	ld	(ini_lq),a
	ret

; write the file only when a value differs from what it says now
ini_sv:	call	ini_rd
	ld	a,(VBUF+4094)		; longer than the buffer: never rewrite (the rest would be lost)
	or	a
	ret	nz
	ld	hl,ini_v
	ld	a,(ilace)
	cp	(hl)
	jr	nz,sv_w
	inc	hl
	ld	a,(smode)
	cp	(hl)
	jr	nz,sv_w
	inc	hl
	ld	a,(actp)
	cp	(hl)
	jr	nz,sv_w
	ld	a,(ini_dirty)
	or	a
	ret	z
sv_w:	xor	a
	ld	(ini_dirty),a
	ld	de,INIOUT
	ld	hl,t_s2
	ld	a,(ilace)
	or	a
	jr	z,sv1
	ld	hl,t_s4
sv1:	call	copy_z
	ld	hl,t_so
	call	copy_z
	ld	a,(smode)
	ld	l,a
	ld	h,0
	ld	c,l
	ld	b,h
	add	hl,hl
	add	hl,hl
	add	hl,bc
	ld	bc,t_sn
	add	hl,bc
	call	copy_z
	ld	hl,t_nl
	call	copy_z
	ld	hl,t_pl
	ld	a,(actp)
	or	a
	jr	z,sv2
	ld	hl,t_pr
sv2:	call	copy_z
	ld	hl,qdl
	ld	a,68
	ld	bc,t_qd
	call	sv_ls
	call	sv_keep
	ld	hl,0-(INIOUT)
	add	hl,de
	push	hl
	call	ini_path
	ld	de,specbuf
	xor	a
	ld	b,0
	ld	c,F_CREATE
	call	dosx
	pop	hl
	or	a
	ret	nz
	ld	a,b
	ld	(hdl),a
	ld	de,INIOUT
	ld	c,F_WRITE
	call	BDOS
	ld	a,(hdl)
	ld	b,a
	ld	c,F_CLOSE
	jp	BDOS

; the other lines of the old file stay: extension lines (key of 1..3 characters) and comments
sv_keep:
	ld	hl,VBUF
sk1:	call	ip_sp
	ld	a,(hl)
	or	a
	ret	z
	push	hl
	ld	b,0
sk2:	ld	a,(hl)
	cp	21h
	jr	c,sk3
	cp	'='
	jr	z,sk3
	inc	hl
	inc	b
	jr	sk2
sk3:	pop	hl
	ld	a,(hl)
	cp	';'			; comment lines stay whatever their first word
	jr	z,sk4
	ld	a,b
	cp	4
	jr	c,sk4
	push	hl			; a "MENU..." line (the user menu lives in the file only) stays too
	push	de			; DE = the output position
	ld	de,sk_mn
	ld	b,4
sk7:	ld	a,(hl)
	call	up_a
	ld	c,a
	ld	a,(de)
	cp	c
	jr	nz,sk8
	inc	hl
	inc	de
	djnz	sk7
sk8:	pop	de
	pop	hl
	jr	nz,sk6
sk4:	ld	a,(hl)
	or	a
	jr	z,sk5
	ld	(de),a
	inc	hl
	inc	de
	cp	10
	jr	nz,sk4
	jr	sk1
sk5:	ld	a,13
	ld	(de),a
	inc	de
	ld	a,10
	ld	(de),a
	inc	de
	ret
sk6:	ld	a,(hl)
	or	a
	ret	z
	inc	hl
	cp	10
	jr	nz,sk6
	jr	sk1

; HL = list, A = slot size, BC = key text : "KEYn = text" lines for the used slots (DE = output)
sv_ls:	ld	(ini_pf),bc
	ld	(ini_sz),a
	ld	a,'1'
	ld	(ini_dg),a
	ld	b,9
sl_n:	push	bc
	push	hl
	ld	a,(hl)
	or	a
	jr	z,sl_s
	push	hl
	ld	hl,(ini_pf)
	call	copy_z
	ld	a,(ini_dg)
	ld	(de),a
	inc	de
	ld	hl,t_eq
	call	copy_z
	pop	hl
	call	copy_z
	ld	hl,t_nl
	call	copy_z
sl_s:	pop	hl
	ld	a,(ini_sz)
	ld	c,a
	ld	b,0
	add	hl,bc
	ld	a,(ini_dg)
	inc	a
	ld	(ini_dg),a
	pop	bc
	djnz	sl_n
	ret
t_qd:	db	"QDIR",0
t_eq:	db	" = ",0
t_s2:	db	"SCREEN = 212",13,10,0
t_s4:	db	"SCREEN = 424",13,10,0
t_so:	db	"SORT = ",0
t_sn:	db	"NAME",0,"EXT",0,0,"SIZE",0,"DATE",0
t_nl:	db	13,10,0
t_pl:	db	"PANEL = LEFT",13,10,0
t_pr:	db	"PANEL = RIGHT",13,10,0
sk_mn:	db	"MENU"
ini_sk:	db	"NESD"

; specbuf = SELFPATH with the extension INI
ini_path:
	ld	hl,SELFPATH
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

; read the file into SECBUF (zero terminated) and pick the values
ini_rd:	ld	hl,ini_v
	ld	a,0FFh
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	ld	a,(ini_lq)
	or	a
	jr	z,ir_n
	ld	hl,qdl
	ld	de,qdl+1
	ld	bc,9*68-1
	ld	(hl),0
	ldir
ir_n:	ld	hl,VBUF
	ld	de,VBUF+1
	ld	bc,4095
	ld	(hl),0
	ldir
	call	ini_path
	ld	de,specbuf
	ld	a,1
	ld	c,F_OPEN
	call	BDOS
	or	a
	ret	nz
	ld	a,b
	ld	(hdl),a
	ld	de,VBUF
	ld	hl,4095
	ld	c,F_READ
	call	BDOS
	ld	a,(hdl)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
	ld	hl,VBUF
ip_l:	call	ip_sp
	ld	a,(hl)
	or	a
	ret	z
	ld	(ini_ls),hl
	call	up_a
	ld	b,a
	inc	hl
	ld	a,(hl)
	call	up_a
	ld	c,a
ip_e:	ld	a,(hl)
	or	a
	ret	z
	cp	'='
	jr	z,ip_v
	cp	10
	jp	z,ip_l
	inc	hl
	jr	ip_e
ip_v:	inc	hl
	push	hl			; settings have keys of 4 characters or more; shorter keys are extensions (SC2 = ...)
	ld	hl,(ini_ls)
	ld	e,4
ip_kl:	ld	a,(hl)
	cp	21h
	jr	c,ip_kx
	cp	'='
	jr	z,ip_kx
	inc	hl
	dec	e
	jr	nz,ip_kl
	pop	hl
	jr	ip_w
ip_kx:	pop	hl
	jp	ip_nx
ip_w:	ld	a,(hl)
	cp	' '
	jr	z,ip_w1
	cp	9
	jr	nz,ip_w2
ip_w1:	inc	hl
	jr	ip_w
ip_w2:	call	up_a
	ld	d,a
	ld	a,(ini_lq)
	or	a
	jr	z,ip_ns
	ld	a,b
	cp	'Q'
	jp	z,ip_q
ip_ns:	ld	a,b
	cp	'P'
	jp	z,ip_p
	cp	'S'
	jp	nz,ip_nx
	ld	a,c
	cp	'C'
	jp	z,ip_c
	cp	'O'
	jp	nz,ip_nx
	push	hl
	ld	hl,ini_sk
	ld	e,0
ip_s1:	ld	a,(hl)
	cp	d
	jr	z,ip_s2
	inc	hl
	inc	e
	ld	a,e
	cp	4
	jr	c,ip_s1
	pop	hl
	jp	ip_nx
ip_s2:	ld	a,e
	ld	(ini_v+1),a
	pop	hl
	jp	ip_nx
ip_c:	ld	a,d
	cp	'4'
	ld	a,0
	jr	nz,ip_c1
	inc	a
ip_c1:	ld	(ini_v),a
	jp	ip_nx
ip_p:	ld	a,d
	cp	'R'
	ld	a,0
	jr	nz,ip_p1
	inc	a
ip_p1:	ld	(ini_v+2),a
ip_q:	ld	a,c
	cp	'D'
	jp	nz,ip_nx
	push	hl
	ld	hl,qdl
	ld	b,67
	jr	ip_cs
ip_cs:	ld	a,b
	inc	a
	ld	e,a
	ld	d,0
	push	hl
	ld	hl,(ini_ls)
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	ld	a,(hl)
	sub	'1'
	cp	9
	jr	c,ip_o9
	pop	hl
	pop	hl
	jp	ip_nx
ip_o9:	ld	c,a
	pop	hl
ip_mu:	ld	a,c
	or	a
	jr	z,ip_cp
	add	hl,de
	dec	c
	jr	ip_mu
ip_cp:	ex	de,hl
	pop	hl
ip_cl:	ld	a,(hl)
	or	a
	jr	z,ip_ce
	cp	13
	jr	z,ip_ce
	cp	10
	jr	z,ip_ce
	ld	(de),a
	inc	hl
	inc	de
	djnz	ip_cl
ip_ce:	xor	a
	ld	(de),a
ip_nx:	ld	a,(hl)
	or	a
	ret	z
	inc	hl
	cp	10
	jp	nz,ip_nx
	jp	ip_l
; skip blanks and line ends
ip_sp:	ld	a,(hl)
	or	a
	ret	z
	cp	21h
	ret	nc
	inc	hl
	jr	ip_sp

	include	"arcdef.inc"
; ---------------------------------------------------------------- slot 1 also holds the destination folder pull-down (called from slot 6 through ar_gpk)
VLEFT	equ	6
ar_pke:	call	ar_pick
	ld	a,0
	rla
	ld	(a_pkr),a
	jp	ar_gpb
; ---------------------------------------------------------------- destination folder pull-down : NC = a_dir chosen
ar_pick:
	ld	a,(actp)
	xor	1
	ld	ix,pan0
	jr	z,pk0
	ld	ix,pan1
pk0:	call	ixl_path
	ld	de,a_dir
	call	copy_z
	call	pk_trim
pk_ld:	xor	a
	ld	(a_pn),a
	ld	(a_ps),a
	ld	(a_pt),a
	ld	hl,a_dir
	ld	de,a_dst
	call	copy_z
	dec	de
	ld	a,(de)
	cp	'\'
	jr	z,pk1
	inc	de
	ld	a,'\'
	ld	(de),a
pk1:	inc	de
	ld	a,'*'
	ld	(de),a
	inc	de
	ld	a,'.'
	ld	(de),a
	inc	de
	ld	a,'*'
	ld	(de),a
	inc	de
	xor	a
	ld	(de),a
	ld	de,a_dst
	ld	b,SRCH
	ld	c,F_FFIRST
	call	bdos_fib
	jr	nz,pk_dr
pk2:	ld	a,(FIB+14)
	and	10h
	jr	z,pk3
	ld	hl,FIB+1
	ld	a,(hl)
	cp	'.'
	jr	nz,pk4
	inc	hl
	ld	a,(hl)
	or	a
	jr	z,pk3
pk4:	ld	a,(a_pn)
	cp	40
	jr	nc,pk3
	ld	l,a
	ld	h,0
	ld	d,h
	ld	e,l
	add	hl,hl
	add	hl,de
	add	hl,hl
	add	hl,hl
	add	hl,de
	ld	de,AWRK
	add	hl,de
	ex	de,hl
	ld	hl,FIB+1
	ld	bc,13
	ldir
	ld	hl,a_pn
	inc	(hl)
pk3:	ld	c,F_FNEXT
	call	bdos_fib
	jr	z,pk2
pk_dr:	call	pk_draw
pk_k:	call	fk_scan
	cp	7
	jp	z,pk_nf
	ld	hl,pk_mlt
	call	dkeyl
	or	a
	jr	nz,pk_g
	ei
	halt
	jr	pk_k
pk_g:	cp	1Bh
	jr	nz,pk5
	call	esc_up
	scf
	ret
pk5:	cp	1Eh
	jr	z,pk_u
	cp	1Fh
	jp	z,pk_d
	cp	0Dh
	jr	nz,pk_k
	ld	a,(a_ps)
	or	a
	ret	z
	dec	a
	call	pk_nm
	ld	a,(hl)
	cp	'.'
	jr	z,pk_up
	ld	de,a_dir
	call	pk_end
	dec	hl
	ld	a,(hl)
	cp	'\'
	inc	hl
	jr	z,pk6
	ld	(hl),'\'
	inc	hl
pk6:	ld	d,h
	ld	e,l
	push	de
	ld	a,(a_ps)
	dec	a
	call	pk_nm
	pop	de
	call	copy_z
	jp	pk_ld
pk_up:	call	pk_end
pk7:	dec	hl
	ld	a,(hl)
	cp	'\'
	jr	nz,pk7
	ld	(hl),0
	call	pk_trim
	jp	pk_ld
; HL -> end (zero) of a_dir
pk_end:	ld	hl,a_dir
pk8:	ld	a,(hl)
	or	a
	ret	z
	inc	hl
	jr	pk8
; a_dir without a trailing '\' unless it is the root
pk_trim:
	call	pk_end
	dec	hl
	ld	a,(hl)
	cp	'\'
	ret	nz
	ld	de,a_dir+2
	or	a
	sbc	hl,de
	add	hl,de
	ret	z
	ld	(hl),0
	ret
; A = entry -> HL = name
pk_nm:	ld	l,a
	ld	h,0
	ld	d,h
	ld	e,l
	add	hl,hl
	add	hl,de
	add	hl,hl
	add	hl,hl
	add	hl,de
	ld	de,AWRK
	add	hl,de
	ret
pk_u:	ld	a,(a_ps)
	or	a
	jp	z,pk_k
	dec	a
	ld	(a_ps),a
	ld	hl,a_pt
	cp	(hl)
	jr	nc,pk_r
	ld	(hl),a
	jr	pk_r
pk_d:	ld	a,(a_ps)
	ld	hl,a_pn
	cp	(hl)
	jp	nc,pk_k
	inc	a
	ld	(a_ps),a
	ld	hl,a_pt
	sub	(hl)
	cp	3
	jr	c,pk_r
	inc	(hl)
pk_r:	call	pk_draw
	jp	pk_k
pk_draw:
	ld	hl,a_pkt
	call	box_frame
	xor	a
	ld	(a_i),a
	ld	hl,88
	ld	(a_y),hl
pd1:	ld	a,(a_pt)
	ld	hl,a_i
	add	a,(hl)
	ld	(a_ln),a
	ld	hl,a_pn
	cp	(hl)
	jr	z,pd2
	jr	nc,pd6
pd2:	ld	hl,a_ps
	cp	(hl)
	ld	a,C_TX
	ld	(tcol),a
	jr	nz,pd3
	ld	a,C_AC
	ld	(fcol),a
	ld	hl,100
	ld	de,(a_y)
	ld	bc,312
	ld	a,11
	call	rcx
	ld	a,C_DK
	ld	(tcol),a
pd3:	ld	hl,106
	ld	(tx),hl
	ld	hl,(a_y)
	ld	(ty),hl
	ld	a,(a_ln)
	or	a
	ld	hl,a_here
	jr	z,pd4
	dec	a
	call	pk_nm
pd4:	call	puts
pd6:	ld	hl,(a_y)
	ld	de,11
	add	hl,de
	ld	(a_y),hl
	ld	hl,a_i
	inc	(hl)
	ld	a,(hl)
	cp	3
	jr	nz,pd1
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
	ld	hl,a_dir
	jp	puts
; F7: new folder (8.3 name typed here)
pk_nf:	xor	a
	ld	(a_ln),a
	ld	(a_nm),a
nf_d:	ld	hl,a_nft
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
	ld	hl,a_nm
	call	puts
nf_k:	call	dkey
	or	a
	jr	nz,nf_g
	ei
	halt
	jr	nf_k
nf_g:	cp	1Bh
	jr	nz,nf_g1
	call	esc_up
	jp	pk_dr
nf_g1:
	cp	0Dh
	jr	z,nf_ok
	cp	8
	jr	z,nf_bs
	cp	21h
	jr	c,nf_k
	cp	7Fh
	jr	nc,nf_k
	ld	b,a
	ld	a,(a_ln)
	cp	12
	jr	nc,nf_k
	ld	e,a
	ld	d,0
	ld	hl,a_nm
	add	hl,de
	ld	a,b
	call	up_a
	ld	(hl),a
	inc	hl
	ld	(hl),0
	ld	hl,a_ln
	inc	(hl)
	jr	nf_d
nf_bs:	ld	a,(a_ln)
	or	a
	jr	z,nf_k
	dec	a
	ld	(a_ln),a
	ld	e,a
	ld	d,0
	ld	hl,a_nm
	add	hl,de
	ld	(hl),0
	jp	nf_d
nf_ok:	ld	a,(a_ln)
	or	a
	jr	z,nf_k
	ld	hl,a_dir
	ld	de,a_dst
	call	copy_z
	dec	de
	ld	a,(de)
	cp	'\'
	jr	z,nf1
	inc	de
	ld	a,'\'
	ld	(de),a
nf1:	inc	de
	ld	hl,a_nm
	call	copy_z
	xor	a
	ld	b,10h
	ld	de,a_dst
	ld	c,F_CREATE
	call	dosx
	jp	pk_ld

; ---------------------------------------------------------------- F9 / Ctrl+D drive pull-down (entry 4)
; the drives come from _LOGIN (no disk is touched, so an empty floppy cannot hang it); up to 8 rows, a letter key picks at once.
; Picking another drive opens its root in the active panel; the drive the panel is on (or Esc) changes nothing.
DP_Y	equ	60
k_drvp:	ld	c,F_LOGIN
	call	BDOS
	push	hl
	call	cur_panel
	call	ixl_path
	ld	a,(hl)
	ld	(a_pkr),a
	pop	hl
	ld	de,AWRK
	ld	b,16
	ld	c,'A'
	xor	a
	ld	(a_pn),a
dp_l:	srl	h
	rr	l
	jr	c,dp_in
	ld	a,(a_pkr)
	cp	c
	jr	nz,dp_n
dp_in:	ld	a,c
	ld	(de),a
	inc	de
	ld	a,(a_pn)
	inc	a
	ld	(a_pn),a
dp_n:	inc	c
	djnz	dp_l
	ld	hl,AWRK			; cursor on the current drive
	ld	a,(a_pn)
	ld	b,a
	ld	c,0
dp_f:	ld	a,(a_pkr)
	cp	(hl)
	jr	z,dp_fd
	inc	hl
	inc	c
	djnz	dp_f
	ld	c,0
dp_fd:	ld	a,c
	ld	(a_ps),a
	sub	7
	jr	nc,dp_t
	xor	a
dp_t:	ld	(a_pt),a
dp_dr:	ld	a,(a_pn)
	cp	9
	jr	c,dp_r
	ld	a,8
dp_r:	ld	(a_rows),a
	ld	b,a
	ld	c,25
dp_h:	ld	a,c
	add	a,11
	ld	c,a
	djnz	dp_h
	ld	a,c
	push	af			; box height = 25 + 11 * rows
	ld	a,C_AC
	ld	(fcol),a
	ld	hl,96
	ld	de,DP_Y
	ld	bc,320
	pop	af
	push	af
	call	rcx
	ld	a,C_PN
	ld	(fcol),a
	ld	hl,97
	ld	de,DP_Y+1
	ld	bc,318
	pop	af
	sub	2
	call	rcx
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,106
	ld	(tx),hl
	ld	hl,DP_Y+4
	ld	(ty),hl
	ld	hl,a_drt
	call	puts
	xor	a
	ld	(a_i),a
	ld	hl,DP_Y+18
	ld	(a_y),hl
dp_rw:	ld	a,(a_pt)
	ld	hl,a_i
	add	a,(hl)
	ld	c,a
	ld	hl,a_pn
	cp	(hl)
	jr	nc,dp_nx
	ld	e,a
	ld	d,0
	ld	hl,AWRK
	add	hl,de
	ld	a,(hl)
	ld	(a_str),a
	ld	a,':'
	ld	(a_str+1),a
	xor	a
	ld	(a_str+2),a
	ld	a,(a_ps)
	cp	c
	ld	a,C_TX
	ld	(tcol),a
	jr	nz,dp_tx
	ld	a,C_AC
	ld	(fcol),a
	ld	hl,100
	ld	de,(a_y)
	ld	bc,312
	ld	a,11
	call	rcx
	ld	a,C_DK
	ld	(tcol),a
dp_tx:	ld	hl,106
	ld	(tx),hl
	ld	hl,(a_y)
	ld	(ty),hl
	ld	hl,a_str
	call	puts
dp_nx:	ld	hl,(a_y)
	ld	de,11
	add	hl,de
	ld	(a_y),hl
	ld	hl,a_i
	inc	(hl)
	ld	a,(a_rows)
	cp	(hl)
	jr	nz,dp_rw
dp_k:	ld	hl,dp_mlt
	call	dkeyl
	or	a
	jr	nz,dp_g
	ei
	halt
	jr	dp_k
dp_g:	cp	1Bh
	jp	z,draw_all_k
	cp	0Dh
	jr	z,dp_ok
	cp	1Eh
	jr	z,dp_u
	cp	1Fh
	jr	z,dp_d
	call	up_a
	ld	c,a
	ld	hl,AWRK
	ld	a,(a_pn)
	ld	b,a
	ld	d,0
dp_s:	ld	a,(hl)
	cp	c
	jr	z,dp_hit
	inc	hl
	inc	d
	djnz	dp_s
	jr	dp_k
dp_hit:	ld	a,d
	ld	(a_ps),a
	jr	dp_ok
dp_u:	ld	a,(a_ps)
	or	a
	jr	z,dp_k
	dec	a
	ld	(a_ps),a
	ld	hl,a_pt
	cp	(hl)
	jr	nc,dp_rd
	ld	(hl),a
	jr	dp_rd
dp_d:	ld	a,(a_ps)
	inc	a
	ld	hl,a_pn
	cp	(hl)
	jr	nc,dp_k
	ld	(a_ps),a
	ld	hl,a_pt
	sub	(hl)
	cp	8
	jr	c,dp_rd
	inc	(hl)
dp_rd:	jp	dp_dr
dp_ok:	ld	a,(a_ps)
	ld	e,a
	ld	d,0
	ld	hl,AWRK
	add	hl,de
	ld	a,(a_pkr)
	cp	(hl)
	jp	z,draw_all_k
	ld	a,(hl)
	push	af
	call	cur_panel
	call	ixl_path
	pop	af
	ld	(hl),a
	inc	hl
	ld	(hl),':'
	inc	hl
	ld	(hl),'\'
	inc	hl
	ld	(hl),0
	call	cur_panel
	call	readdir
	call	cur_panel
	xor	a
	ld	(ix+PS_CUR),a
	ld	(ix+PS_CUR+1),a
	ld	(ix+PS_TOP),a
	ld	(ix+PS_TOP+1),a
	jp	draw_all_k
dp_mlt:	dw	DP_Y+18
	db	11,8
	dw	a_ps,a_pt,a_pn
	db	0

	include	"ovs_pick.inc"
pk_mlt:	dw	88
	db	11,3
	dw	a_ps,a_pt,0
	db	0
