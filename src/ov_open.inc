
; ================================================================ slot 10: file associations (Enter on a data file, Ctrl+F3)
; X86FC2.INI lines   EXT = command %s ; second command ; ...      (%s = full path of the file)
;   #VIEW = the internal viewer, #EDIT = the internal editor.  Several commands (separated by ;) open a pull-down.
; No association: archives (by extension or signature) are listed, anything else says so (slot 6).
AVO	equ	VBUF+VBSZ
oa_ext	equ	AVO		; 4
oa_n	equ	AVO+4
oa_sel	equ	AVO+5
oa_top	equ	AVO+6
oa_mg	equ	AVO+7		; 1 = manage mode (Ctrl+F3)
oa_i	equ	AVO+8
oa_y	equ	AVO+9		; 2
oa_il	equ	AVO+11
oa_ln	equ	AVO+12
oa_src	equ	AVO+13		; 2
oa_ds	equ	AVO+15		; 2
oa_tt	equ	AVO+17
oa_hf	equ	AVO+19
INIOUT	equ	VBUF+VBSZ+1100
oa_t	equ	AVO+20		; 8 x 72 bytes
OAS	equ	72
OAMAX	equ	8
oa_cmd	equ	oa_t+576	; 120
oa_path	equ	oa_cmd+120	; 80
oa_in	equ	oa_path+80	; 76

k_open:	xor	a
	ld	(oa_mg),a
	call	oa_get
	jp	c,kl0
	ld	a,(oa_n)
	or	a
	jp	z,ar_go
	xor	a
	ld	(oa_sel),a
	ld	(oa_top),a
	ld	a,(oa_n)
	cp	1
	jr	z,oa_ex
	call	oa_menu
	jp	c,draw_all_k
oa_ex:	ld	a,(oa_sel)
	call	oa_ptr
	ld	a,(hl)
	cp	'#'
	jr	nz,oa_run
	inc	hl
	ld	a,(hl)
	call	up_a
	cp	'V'
	jp	z,op_view
	jp	op_edit
oa_run:	ld	de,oa_cmd
	ld	b,110
or1:	ld	a,(hl)
	or	a
	jr	z,or9
	inc	hl
	cp	'%'
	jr	nz,or2
	ld	a,(hl)
	call	up_a
	ld	c,a
	cp	'S'
	jr	z,o_pct
	cp	'F'
	ld	a,'%'
	jr	nz,or2
o_pct:	inc	hl
	push	hl
	call	oa_dot			; HL = the '.' of the file name (or the end)
	ld	a,c
	ld	c,(hl)
	push	hl
	cp	'F'
	jr	nz,o_pc2
	ld	(hl),0			; %f = the path without the extension
o_pc2:	ld	hl,oa_path
or3:	ld	a,(hl)
	or	a
	jr	z,or4
	ld	(de),a
	inc	hl
	inc	de
	djnz	or3
or4:	pop	hl
	ld	(hl),c
	pop	hl
	jr	or1
or2:	ld	(de),a
	inc	de
	djnz	or1
or9:	xor	a
	ld	(de),a
	ld	hl,oa_cmd
	ld	de,PROGBUF
	ld	b,79
or5:	ld	a,(hl)
	ld	(de),a
	or	a
	jr	z,or6
	inc	hl
	inc	de
	djnz	or5
	xor	a
	ld	(de),a
or6:	xor	a
	ld	(rg_dir),a
	jp	rg_sh

; HL -> the last '.' of the name in oa_path, or its closing 0
oa_dot:	push	de
	ld	hl,oa_path
	ld	de,0
odt1:	ld	a,(hl)
	or	a
	jr	z,odt4
	cp	'\'
	jr	nz,odt2
	ld	de,0
odt2:	cp	'.'
	jr	nz,odt3
	ld	e,l
	ld	d,h
odt3:	inc	hl
	jr	odt1
odt4:	ld	a,d
	or	e
	jr	z,odt5
	ex	de,hl
odt5:	pop	de
	ret

; Ctrl+Enter : the command line starts with the name under the cursor
k_cmdi:	ld	a,1
	ld	(kc_pf),a
	jp	k_cmd
kc_pf:	db	0
kc_in:	ld	a,(kc_pf)
	or	a
	jp	z,oa_inp
	xor	a
	ld	(kc_pf),a
	call	cur_entry
	jp	c,oa_inp
	ld	hl,(rent)
	ld	de,oa_in
	ld	b,0
kc_c:	ld	a,(hl)
	or	a
	jr	z,kc_e
	ld	(de),a
	inc	hl
	inc	de
	inc	b
	jr	kc_c
kc_e:	ld	(de),a
	ld	a,b
	ld	(oa_ln),a
	xor	a
	ld	(oa_i),a
	jp	oi_d

; '/' : command line (DOS internal commands too), Up/Down = earlier commands
k_cmd:	ld	hl,hist
	ld	de,hist+1
	ld	bc,OAS*6-1
	ld	(hl),0
	ldir
	call	oa_hst
	ld	de,specbuf
	ld	a,1
	ld	c,F_OPEN
	call	BDOS
	or	a
	jr	nz,kc0
	ld	a,b
	ld	(hdl),a
	ld	de,hist
	ld	hl,OAS*6
	ld	c,F_READ
	call	BDOS
	ld	a,(hdl)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
kc0:	ld	a,1
	ld	(oa_hf),a
	ld	hl,o_cmd
	ld	(oa_tt),hl
	call	kc_in
	jp	c,draw_all_k
	xor	a
	ld	(oa_hf),a
	ld	hl,hist
	ld	de,oa_in
kc1:	ld	a,(de)
	cp	(hl)
	jr	nz,kc2
	inc	hl
	inc	de
	or	a
	jr	nz,kc1
	jr	kc4
kc2:	ld	hl,hist+OAS*5-1
	ld	de,hist+OAS*6-1
	ld	bc,OAS*5
	lddr
	ld	hl,oa_in
	ld	de,hist
	ld	bc,OAS-1
	ldir
	xor	a
	ld	(de),a
kc4:	call	oa_hst
	ld	de,specbuf
	xor	a
	ld	b,0
	ld	c,F_CREATE
	call	dosx
	or	a
	jr	nz,kc7
	ld	a,b
	ld	(hdl),a
	ld	de,hist
	ld	hl,OAS*6
	ld	c,F_WRITE
	call	BDOS
	ld	a,(hdl)
	ld	b,a
	ld	c,F_CLOSE
	call	BDOS
kc7:	ld	hl,oa_in
	ld	de,PROGBUF
	ld	b,79
kc5:	ld	a,(hl)
	ld	(de),a
	or	a
	jr	z,kc6
	inc	hl
	inc	de
	djnz	kc5
	xor	a
	ld	(de),a
kc6:	xor	a
	ld	(rg_dir),a
	jp	rg_shp

; no association and not an archive (called from slot 6): ask, Yes = the manage list with Ins; the added command runs at once (oa_mg = 2)
lk_ask:	call	cur_entry
	jp	c,kl0
	ld	hl,(rent)
	call	s_ext
	ld	a,(hl)
	cp	' '
	jr	z,kk_no
	or	a
	jr	z,kk_no
	ld	hl,o_ask
	call	confirm
	jp	nz,draw_all_k
	ld	a,2
	jr	ka_mg
kk_no:	ld	hl,o_nolk
	jp	msg_end

; Ctrl+F3: manage the commands of the extension under the cursor
k_assoc:
	ld	a,1
ka_mg:	ld	(oa_mg),a
	call	oa_get
	jp	c,kl0
	xor	a
	ld	(oa_sel),a
	ld	(oa_top),a
oa_ml:	call	oa_menu
	jp	c,draw_all_k
	ld	a,(oa_n)
	or	a
	jr	z,oa_ml
	jp	oa_ex

; cursor file -> oa_ext, oa_path, the commands (oa_t, oa_n) ; C = nothing to do
oa_get:	call	cur_entry
	ret	c
	call	is_dir
	jr	z,og1
	scf
	ret
og1:	call	cur_panel
	ld	hl,(rent)
	ld	de,oa_path
	call	mkpath
	ld	hl,(rent)
	call	s_ext
	ld	de,oa_ext
	ld	b,3
og2:	ld	a,(hl)
	cp	' '
	jr	z,og3
	or	a
	jr	z,og3
	call	up_a
	ld	(de),a
	inc	hl
	inc	de
	djnz	og2
og3:	xor	a
	ld	(de),a
	ld	(oa_n),a
	ld	a,(oa_ext)
	or	a
	jr	z,og9
	call	oa_ini
	call	oa_find
og9:	or	a
	ret

; read the INI into VBUF (zero terminated)
oa_ini:	ld	hl,VBUF
	ld	de,VBUF+1
	ld	bc,4095
	ld	(hl),0
	ldir
	call	oa_pth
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
	jp	BDOS

; specbuf = SELFPATH with the extension INI ; DE = its last character
oa_pth:	ld	hl,SELFPATH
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
; the history file X86FC2.HST
oa_hst:	call	oa_pth
	dec	de
	dec	de
	ld	a,'H'
	ld	(de),a
	inc	de
	ld	a,'S'
	ld	(de),a
	inc	de
	ld	a,'T'
	ld	(de),a
	ret
oa_sp:	ld	a,(hl)
	or	a
	ret	z
	cp	21h
	ret	nc
	inc	hl
	jr	oa_sp
; HL = start of a line : Z = its key is oa_ext (HL kept)
oa_key:	push	hl
	ld	de,oa_ext
ok1:	ld	a,(de)
	or	a
	jr	z,ok2
	ld	b,a
	ld	a,(hl)
	call	up_a
	cp	b
	jr	nz,okn
	inc	hl
	inc	de
	jr	ok1
ok2:	ld	a,(hl)
	cp	' '
	jr	z,oky
	cp	'='
	jr	z,oky
	cp	9
	jr	z,oky
okn:	pop	hl
	or	1
	ret
oky:	pop	hl
	xor	a
	ret
oa_nl:	ld	a,(hl)
	or	a
	ret	z
	inc	hl
	cp	10
	jr	nz,oa_nl
	ret
; A = index -> HL = oa_t + 72 * A
oa_ptr:	ld	l,a
	ld	h,0
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	e,l
	ld	d,h
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,de
	ld	de,oa_t
	add	hl,de
	ret
; look for the line of the extension, split its value at ';'
oa_find:
	ld	hl,VBUF
of1:	call	oa_sp
	ld	a,(hl)
	or	a
	ret	z
	call	oa_key
	jr	z,of2
	call	oa_nl
	jr	of1
of2:	ld	a,(hl)
	inc	hl
	cp	'='
	jr	nz,of2
of3:	ld	a,(hl)
	cp	' '
	jr	z,of4
	cp	9
	jr	nz,of5
of4:	inc	hl
	jr	of3
of5:	ld	(oa_src),hl
of6:	ld	a,(oa_n)
	cp	OAMAX
	ret	nc
	call	oa_ptr
	ld	(oa_ds),hl
	ex	de,hl
	ld	hl,(oa_src)
	ld	b,OAS-2
of7:	ld	a,(hl)
	or	a
	jr	z,of8
	cp	13
	jr	z,of8
	cp	10
	jr	z,of8
	cp	';'
	jr	z,of8
	ld	(de),a
	inc	hl
	inc	de
	djnz	of7
of8:	ld	(oa_src),hl
	xor	a
	ld	(de),a
	ld	hl,(oa_ds)
	ld	a,(hl)
	or	a
	jr	z,of11
	ld	hl,oa_n
	inc	(hl)
of11:	ld	hl,(oa_src)
	ld	a,(hl)
	cp	';'
	ret	nz
of12:	inc	hl
	ld	a,(hl)
	cp	' '
	jr	z,of12
	ld	(oa_src),hl
	jr	of6

; ---------------------------------------------------------------- pull-down / manage list : C = cancelled
oa_menu:
	call	oa_draw
om_k:	ld	hl,om_mlt
	call	dkeyl
	or	a
	jr	nz,om_g
	ei
	halt
	jr	om_k
om_g:	cp	1Bh
	jr	z,om_esc
	cp	0Dh
	jr	z,om_en
	cp	1Eh
	jr	z,om_up
	cp	1Fh
	jr	z,om_dn
	ld	c,a
	ld	a,(oa_mg)
	or	a
	jr	z,om_k
	ld	a,c
	cp	12h
	jr	z,om_ins
	cp	7Fh
	jp	z,om_del
	call	up_a
	cp	'D'
	jp	z,om_def
	jr	om_k
om_esc:	scf
	ret
om_en:	ld	a,(oa_n)
	or	a
	jr	z,om_k
	ret
om_up:	ld	a,(oa_sel)
	or	a
	jr	z,om_k
	dec	a
	ld	(oa_sel),a
	ld	hl,oa_top
	cp	(hl)
	jr	nc,om_r
	ld	(hl),a
	jr	om_r
om_dn:	ld	a,(oa_sel)
	inc	a
	ld	hl,oa_n
	cp	(hl)
	jr	nc,om_k
	ld	(oa_sel),a
	ld	hl,oa_top
	sub	(hl)
	cp	3
	jr	c,om_r
	inc	(hl)
om_r:	call	oa_draw
	jr	om_k
; Ins: add a command
om_ins:	ld	a,(oa_n)
	cp	OAMAX
	jr	nc,om_k
	xor	a
	ld	(oa_hf),a
	ld	hl,o_add
	ld	(oa_tt),hl
	call	pf_pick			; C = cancelled, Z = type it by hand, NZ = oa_in holds "program %s"
	push	af
	call	draw_all		; the file list is larger than the small dialog
	pop	af
	jp	c,om_r
	jr	z,om_man
	ld	hl,oa_in
	ld	b,0
om_ln:	ld	a,(hl)
	or	a
	jr	z,om_l9
	inc	hl
	inc	b
	jr	om_ln
om_l9:	ld	a,b
	ld	(oa_ln),a
	xor	a
	ld	(oa_i),a
	call	oi_d			; edit the prepared command
	jr	om_got
om_man:	call	oa_inp
om_got:	jp	c,om_r
	ld	a,(oa_n)
	push	af
	call	oa_ptr
	ex	de,hl
	ld	hl,oa_in
	ld	bc,OAS-1
	ldir
	xor	a
	ld	(de),a
	pop	af
	ld	(oa_sel),a
	inc	a
	ld	(oa_n),a
	ld	hl,oa_top
	ld	a,(oa_sel)
	sub	2
	jr	nc,oi1
	xor	a
oi1:	ld	(hl),a
	call	oa_wr
	ld	a,(oa_mg)
	cp	2
	jr	nz,om_r
	or	a
	ret
; Del: remove the selected command
om_del:	ld	a,(oa_n)
	or	a
	jp	z,om_k
	ld	b,a
	ld	a,(oa_sel)
	ld	c,a
	ld	a,b
	dec	a
	sub	c
	jr	z,od9
	call	oa_len
	push	bc
	ld	a,(oa_sel)
	inc	a
	call	oa_ptr
	push	hl
	ld	a,(oa_sel)
	call	oa_ptr
	ex	de,hl
	pop	hl
	pop	bc
	ldir
od9:	ld	hl,oa_n
	dec	(hl)
	ld	a,(oa_n)
	ld	b,a
	ld	a,(oa_sel)
	cp	b
	jr	c,od10
	ld	a,b
	or	a
	jr	z,od10b
	dec	a
od10b:	ld	(oa_sel),a
od10:	xor	a
	ld	(oa_top),a
	ld	a,(oa_sel)
	cp	3
	jr	c,od11
	sub	2
	ld	(oa_top),a
od11:	call	oa_wr
	jp	om_r
; D: make the selected command the default (first)
om_def:	ld	a,(oa_sel)
	or	a
	jp	z,om_k
	call	oa_ptr
	ld	de,oa_cmd
	ld	bc,OAS
	ldir
	ld	a,(oa_sel)
	call	oa_len
	ld	hl,oa_t
	add	hl,bc
	dec	hl
	ld	d,h
	ld	e,l
	push	hl
	ld	hl,OAS
	add	hl,de
	ex	de,hl
	pop	hl
	lddr
	ld	hl,oa_cmd
	ld	de,oa_t
	ld	bc,OAS
	ldir
	xor	a
	ld	(oa_sel),a
	ld	(oa_top),a
	call	oa_wr
	jp	om_r
; A = count -> BC = count * 72
oa_len:	call	oa_ptr
	ld	bc,oa_t
	or	a
	sbc	hl,bc
	ld	b,h
	ld	c,l
	ret

; ---------------------------------------------------------------- drawing
oa_draw:
	ld	hl,o_t1
	ld	a,(oa_mg)
	or	a
	jr	z,oq1
	ld	hl,o_t2
oq1:	call	box_frame
	ld	a,(oa_n)
	or	a
	jr	nz,oq2
	ld	a,C_CO
	ld	(tcol),a
	ld	hl,106
	ld	(tx),hl
	ld	hl,90
	ld	(ty),hl
	ld	hl,o_none
	jp	puts
oq2:	xor	a
	ld	(oa_i),a
	ld	hl,88
	ld	(oa_y),hl
oq3:	ld	a,(oa_top)
	ld	hl,oa_i
	add	a,(hl)
	ld	(oa_il),a
	ld	hl,oa_n
	cp	(hl)
	jr	nc,od6
	ld	hl,oa_sel
	cp	(hl)
	ld	a,C_TX
	ld	(tcol),a
	jr	nz,oq4
	ld	a,C_AC
	ld	(fcol),a
	ld	hl,100
	ld	de,(oa_y)
	ld	bc,312
	ld	a,11
	call	rcx
	ld	a,C_DK
	ld	(tcol),a
oq4:	ld	hl,106
	ld	(tx),hl
	ld	hl,(oa_y)
	ld	(ty),hl
	ld	a,(oa_il)
	call	oa_ptr
	call	puts
od6:	ld	hl,(oa_y)
	ld	de,11
	add	hl,de
	ld	(oa_y),hl
	ld	hl,oa_i
	inc	(hl)
	ld	a,(hl)
	cp	3
	jr	nz,oq3
	ret

; ---------------------------------------------------------------- one text line (ASCII) -> oa_in ; C = cancelled
oa_inp:	xor	a
	ld	(oa_ln),a
	ld	(oa_in),a
	ld	(oa_i),a
oi_d:	ld	hl,(oa_tt)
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
	ld	hl,oa_in
	ld	a,(oa_ln)
	cp	40
	jr	c,oi_p
	sub	39
	ld	e,a
	ld	d,0
	add	hl,de
oi_p:	call	puts
	ld	a,C_AC
	ld	(fcol),a
	ld	hl,(tx)
	ld	de,91
	ld	bc,5
	ld	a,10
	call	rcx
oi_k:	call	dkey
	or	a
	jr	nz,oi_g
	ei
	halt
	jr	oi_k
oi_g:	cp	1Bh
	jr	nz,oi_1
	call	esc_up
	scf
	ret
oi_1:	cp	0Dh
	jr	nz,oi_2
	ld	a,(oa_ln)
	or	a
	jr	z,oi_k
	ret
oi_2:	cp	1Eh
	jr	z,oi_hu
	cp	1Fh
	jr	z,oi_hd
	cp	8
	jp	z,oi_bs
	cp	7Fh
	jp	z,oi_bs
	cp	20h
	jr	c,oi_k
	cp	7Fh
	jr	nc,oi_k
	ld	c,a
	ld	a,(oa_ln)
	cp	70
	jr	nc,oi_k
	ld	e,a
	ld	d,0
	ld	hl,oa_in
	add	hl,de
	ld	(hl),c
	inc	hl
	ld	(hl),0
	ld	hl,oa_ln
	inc	(hl)
	jp	oi_d
oi_hu:	ld	a,(oa_hf)
	or	a
	jp	z,oi_k
	ld	a,(oa_i)
	cp	6
	jp	nc,oi_k
	call	oi_hp
	ld	a,(hl)
	or	a
	jp	z,oi_k
	ld	a,(oa_i)
	inc	a
	ld	(oa_i),a
	dec	a
	jr	oi_ld
oi_hd:	ld	a,(oa_hf)
	or	a
	jp	z,oi_k
	ld	a,(oa_i)
	or	a
	jp	z,oi_k
	dec	a
	ld	(oa_i),a
	jr	nz,oi_h1
	ld	(oa_ln),a
	ld	(oa_in),a
	jp	oi_d
oi_h1:	dec	a
oi_ld:	call	oi_hp
	ld	de,oa_in
	ld	bc,OAS
	ldir
	ld	hl,oa_in
	ld	b,0
oi_l1:	ld	a,(hl)
	or	a
	jr	z,oi_l2
	inc	hl
	inc	b
	jr	oi_l1
oi_l2:	ld	a,b
	ld	(oa_ln),a
	jp	oi_d
oi_hp:	call	oa_ptr
	ld	de,hist-oa_t
	add	hl,de
	ret
oi_bs:	ld	a,(oa_ln)
	or	a
	jp	z,oi_k
	dec	a
	ld	(oa_ln),a
	ld	e,a
	ld	d,0
	ld	hl,oa_in
	add	hl,de
	ld	(hl),0
	jp	oi_d

; ---------------------------------------------------------------- rewrite the INI: every other line stays, the extension line is replaced
oa_wr:	call	oa_ini
	ld	a,(VBUF+4094)		; too long to rewrite without losing the rest
	or	a
	ld	hl,o_big
	jp	nz,confirm
	ld	de,INIOUT
	ld	hl,VBUF
ow1:	call	oa_sp
	ld	a,(hl)
	or	a
	jr	z,ow9
	push	de			; oa_key destroys DE (the output position)
	call	oa_key
	pop	de
	jr	z,ow_s
ow2:	ld	a,(hl)
	or	a
	jr	z,ow3
	ld	(de),a
	inc	hl
	inc	de
	cp	10
	jr	nz,ow2
	jr	ow1
ow3:	ld	a,13
	ld	(de),a
	inc	de
	ld	a,10
	ld	(de),a
	inc	de
	jr	ow9
ow_s:	call	oa_nl
	jr	ow1
ow9:	ld	a,(oa_n)
	or	a
	jr	z,ow_w
	ld	hl,oa_ext
	call	copy_z
	ld	hl,o_eq
	call	copy_z
	xor	a
	ld	(oa_i),a
ow5:	ld	a,(oa_i)
	push	de			; oa_ptr destroys DE (the output position): without this the command was not written
	call	oa_ptr
	pop	de
	call	copy_z
	ld	hl,oa_i
	inc	(hl)
	ld	a,(hl)
	ld	hl,oa_n
	cp	(hl)
	jr	nc,ow6
	ld	a,';'
	ld	(de),a
	inc	de
	jr	ow5
ow6:	ld	hl,o_crlf
	call	copy_z
ow_w:	ld	hl,0-(INIOUT)
	add	hl,de
	ld	a,h
	or	l
	jr	nz,ow_x
	ld	a,13
	ld	(de),a
	inc	de
	ld	a,10
	ld	(de),a
	inc	de
	ld	hl,2
ow_x:	push	hl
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
; ---------------------------------------------------------------- Ins: pick a program (.COM / .BAT) with a file list
; C = cancelled ; Z = "type it by hand" chosen ; NZ = oa_in holds "path %s"
PFROWS	equ	10
PFMAX	equ	200
	include	"arcdef.inc"
PFLIST	equ	AWRK			; 14 bytes per entry: name (13), type (0 by hand, 1 up, 2 folder, 3 file)
pf_dir	equ	AVO+900			; 80: always ends with '\'
pf_pat	equ	AVO+980			; 86
pf_n	equ	AVO+1070
pf_sel	equ	AVO+1071
pf_top	equ	AVO+1072
pf_i	equ	AVO+1073
pf_y	equ	AVO+1074		; 2
pf_ty	equ	AVO+1076
pf_pick:
	ld	hl,oa_path
	ld	de,pf_dir
	call	copy_z
	call	pf_cut
pf_ld:	xor	a
	ld	(pf_n),a
	ld	(pf_sel),a
	ld	(pf_top),a
	ld	hl,o_up			; (the name of the "by hand" row is not shown)
	call	pf_add			; A = 0 = type 0
	ld	hl,pf_dir+3
	ld	a,(hl)
	or	a
	jr	z,pf_l1
	ld	a,1
	ld	hl,o_up
	call	pf_add
pf_l1:	ld	a,2
	call	pf_scan
	ld	a,3
	call	pf_scan
pf_dr:	call	pf_draw
pf_k:	ld	hl,pf_mlt
	call	dkeyl
	or	a
	jr	nz,pf_g
	ei
	halt
	jr	pf_k
pf_g:	cp	1Bh
	jr	nz,pf_1
	call	esc_up
	scf
	ret
pf_1:	cp	0Dh
	jr	z,pf_en
	ld	b,1
	cp	1Eh
	jr	z,pf_up
	cp	1Fh
	jr	z,pf_dn
	ld	b,PFROWS
	cp	1Dh
	jr	z,pf_up
	cp	1Ch
	jr	z,pf_dn
	jr	pf_k
pf_up:	ld	a,(pf_sel)
	sub	b
	jr	nc,pf_s
	xor	a
	jr	pf_s
pf_dn:	ld	a,(pf_sel)
	add	a,b
	ld	hl,pf_n
	cp	(hl)
	jr	c,pf_s
	ld	a,(hl)
	dec	a
pf_s:	ld	(pf_sel),a
	ld	hl,pf_top
	cp	(hl)
	jr	nc,pf_s1
	ld	(hl),a
pf_s1:	sub	(hl)
	cp	PFROWS
	jr	c,pf_s2
	sub	PFROWS-1
	add	a,(hl)
	ld	(hl),a
pf_s2:	call	pf_draw
	jr	pf_k
pf_en:	ld	a,(pf_sel)
	call	pf_ent
	push	hl
	ld	de,13
	add	hl,de
	ld	a,(hl)
	pop	hl
	or	a
	jr	nz,pf_e1
	ret				; Z, NC
pf_e1:	cp	1
	jr	nz,pf_e2
	call	pf_end			; up: drop the last '\', then the last name
	dec	hl
	ld	(hl),0
	call	pf_cut
	jp	pf_ld
pf_e2:	cp	2
	jr	nz,pf_e3
	push	hl
	call	pf_len			; B = length of dir + name
	pop	hl
	ld	a,b
	cp	66
	jp	nc,pf_k
	push	hl
	call	pf_end
	ex	de,hl
	pop	hl
	call	copy_z
	ex	de,hl
	ld	(hl),'\'
	inc	hl
	ld	(hl),0
	jp	pf_ld
pf_e3:	push	hl
	call	pf_len
	pop	hl
	ld	a,b
	cp	67			; + " %s" must fit in 70
	jp	nc,pf_k
	push	hl
	ld	hl,pf_dir
	ld	de,oa_in
	call	copy_z
	pop	hl
	call	copy_z
	ld	hl,o_ps
	call	copy_z
	or	1			; NZ, NC
	ret
; HL = name -> B = strlen(pf_dir) + strlen(name)
pf_len:	ld	b,0
	push	hl
	ld	hl,pf_dir
	call	pf_cnt
	pop	hl
pf_cnt:	ld	a,(hl)
	or	a
	ret	z
	inc	hl
	inc	b
	jr	pf_cnt
; HL -> the zero at the end of pf_dir
pf_end:	ld	hl,pf_dir
pf_e9:	ld	a,(hl)
	or	a
	ret	z
	inc	hl
	jr	pf_e9
; cut pf_dir after its last '\'
pf_cut:	call	pf_end
pf_c1:	dec	hl
	ld	a,(hl)
	cp	'\'
	jr	nz,pf_c1
	inc	hl
	ld	(hl),0
	ret
; A = index -> HL = entry
pf_ent:	ld	l,a
	ld	h,0
	add	hl,hl
	ld	d,h
	ld	e,l
	add	hl,hl
	add	hl,hl
	add	hl,hl
	or	a
	sbc	hl,de
	ld	de,PFLIST
	add	hl,de
	ret
; A = type, HL = name (type 0 keeps no name) : append
pf_add:	ld	(pf_ty),a
	ld	a,(pf_n)
	cp	PFMAX
	ret	nc
	push	hl
	call	pf_ent
	ex	de,hl
	pop	hl
	ld	bc,13
	ldir
	ld	a,(pf_ty)
	ld	(de),a
	ld	hl,pf_n
	inc	(hl)
	ret
; A = 2 folders / 3 program files of pf_dir
pf_scan:
	ld	(pf_i),a
	ld	hl,pf_dir
	ld	de,pf_pat
	call	copy_z
	ld	hl,o_all
	call	copy_z
	ld	de,pf_pat
	ld	b,SRCH
	ld	c,F_FFIRST
	call	bdos_fib
	ret	nz
ps_l:	ld	a,(FIB+14)
	and	10h
	jr	z,ps_f
	ld	a,(FIB+1)
	cp	'.'
	jr	z,ps_n
	ld	a,(pf_i)
	cp	2
	jr	nz,ps_n
	jr	ps_a
ps_f:	ld	a,(pf_i)
	cp	3
	jr	nz,ps_n
	ld	hl,FIB+1
	call	s_ext
	push	hl
	ld	de,o_com
	call	ps_eq
	pop	hl
	jr	z,ps_a
	ld	de,o_bat
	call	ps_eq
	jr	nz,ps_n
ps_a:	ld	a,(pf_i)
	ld	hl,FIB+1
	call	pf_add
ps_n:	ld	c,F_FNEXT
	call	bdos_fib
	jr	z,ps_l
	ret
; Z when the 3 characters at HL equal those at DE
ps_eq:	ld	b,3
ps_q:	ld	a,(de)
	cp	(hl)
	ret	nz
	inc	hl
	inc	de
	djnz	ps_q
	ret
pf_draw:
	ld	a,C_AC
	ld	(fcol),a
	ld	hl,96
	ld	de,40
	ld	bc,320
	ld	a,150
	call	rcx
	ld	a,C_PN
	ld	(fcol),a
	ld	hl,97
	ld	de,41
	ld	bc,318
	ld	a,148
	call	rcx
	ld	a,C_AC
	ld	(tcol),a
	ld	hl,106
	ld	(tx),hl
	ld	hl,44
	ld	(ty),hl
	ld	hl,o_pick
	call	puts
	ld	a,C_T2
	ld	(tcol),a
	ld	hl,106
	ld	(tx),hl
	ld	hl,58
	ld	(ty),hl
	ld	hl,pf_dir
	call	puts
	xor	a
	ld	(pf_i),a
	ld	hl,74
	ld	(pf_y),hl
pd_l:	ld	a,(pf_top)
	ld	hl,pf_i
	add	a,(hl)
	ld	hl,pf_n
	cp	(hl)
	ret	nc
	ld	hl,pf_sel
	cp	(hl)
	push	af
	ld	a,C_TX
	ld	(tcol),a
	pop	af
	jr	nz,pd_1
	push	af
	ld	a,C_AC
	ld	(fcol),a
	ld	hl,100
	ld	de,(pf_y)
	ld	bc,312
	ld	a,11
	call	rcx
	ld	a,C_DK
	ld	(tcol),a
	pop	af
pd_1:	call	pf_ent
	ld	de,106
	ld	(tx),de
	ld	de,(pf_y)
	ld	(ty),de
	push	hl
	ld	de,13
	add	hl,de
	ld	a,(hl)
	pop	hl
	or	a
	jr	nz,pd_2
	ld	hl,o_typ
pd_2:	push	af
	call	puts
	pop	af
	cp	2
	ld	hl,o_bs
	call	z,puts
	ld	hl,(pf_y)
	ld	de,11
	add	hl,de
	ld	(pf_y),hl
	ld	hl,pf_i
	inc	(hl)
	ld	a,(hl)
	cp	PFROWS
	jr	c,pd_l
	ret
pf_mlt:	dw	74
	db	11,PFROWS
	dw	pf_sel,pf_top,pf_n
	db	0
o_up:	db	"..",0,0,0,0,0,0,0,0,0,0,0
o_all:	db	"*.*",0
o_com:	db	"COM"
o_bat:	db	"BAT"
o_ps:	db	" %s",0
o_bs:	db	5Ch,0
o_eq:	db	" = ",0
o_crlf:	db	13,10,0
	include	"ovs_open.inc"
om_mlt:	dw	88
	db	11,3
	dw	oa_sel,oa_top,oa_n
	db	0

; ---------------------------------------------------------------- menu Ins (called from slot 4 through mn_gpick): pick a program
; mp_rs = 0 cancelled, 1 type it by hand, 2 chosen : mp_cb = "path %s", mp_tb = its name as the title (the same places as mn_cb / mn_tb of slot 4)
mp_rs	equ	VBUF+126
mp_tb	equ	VBUF+216
mp_cb	equ	VBUF+232
mp_run:	call	cur_panel
	call	ixl_path
	ld	de,oa_path
	call	copy_z
	dec	de
	ld	a,(de)
	inc	de
	cp	'\'
	jr	z,mp_r1
	ld	a,'\'
	ld	(de),a
	inc	de
mp_r1:	ld	a,'x'
	ld	(de),a
	inc	de
	xor	a
	ld	(de),a
	call	pf_pick
	ld	a,0
	jr	c,mp_o
	ld	a,1
	jr	z,mp_o
	ld	a,2
mp_o:	ld	(mp_rs),a
	cp	2
	jp	nz,mn_gback
	ld	hl,oa_in
	ld	de,mp_cb
	call	copy_z
	ld	hl,oa_in
	ld	d,h
	ld	e,l
mp_s:	ld	a,(hl)
	or	a
	jr	z,mp_t
	inc	hl
	cp	'\'
	jr	nz,mp_s
	ld	d,h
	ld	e,l
	jr	mp_s
mp_t:	ex	de,hl
	ld	de,mp_tb
	ld	b,12
mp_c:	ld	a,(hl)
	cp	'.'
	jr	z,mp_e
	cp	' '
	jr	z,mp_e
	or	a
	jr	z,mp_e
	ld	(de),a
	inc	hl
	inc	de
	djnz	mp_c
mp_e:	xor	a
	ld	(de),a
	jp	mn_gback
