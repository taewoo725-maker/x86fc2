; ---------------------------------------------------------------- input, MSB first
lh_bit:	ld	a,(lh_bc)
	or	a
	jr	nz,lb1
	call	lh_byte
	ld	(lh_bb),a
	ld	a,8
lb1:	dec	a
	ld	(lh_bc),a
	ld	a,(lh_bb)
	add	a,a
	ld	(lh_bb),a
	ld	a,0
	rla
	ret
; B bits -> HL
lh_bits:
	ld	hl,0
	ld	a,b
	or	a
	ret	z
lbs1:	push	bc
	push	hl
	call	lh_bit
	pop	hl
	pop	bc
	add	hl,hl
	or	l
	ld	l,a
	djnz	lbs1
	ret
lh_byte:
	ld	hl,(lh_ip)
	ld	de,(lh_ie)
	or	a
	sbc	hl,de
	jr	c,lby1
	call	lh_fill
lby1:	ld	hl,(lh_ip)
	ld	a,(hl)
	inc	hl
	ld	(lh_ip),hl
	ret
lh_fill:
	ld	hl,(lh_rem)
	ld	de,(lh_rem+2)
	ld	a,h
	or	l
	or	d
	or	e
	jp	z,lh_eof
	ld	bc,512
	ld	a,d
	or	e
	jr	nz,lf1
	push	hl
	or	a
	sbc	hl,bc
	pop	hl
	jr	nc,lf1
	ld	b,h
	ld	c,l
lf1:	push	bc
	ld	hl,(lh_ipos)
	ld	de,(lh_ipos+2)
	ld	a,(a_h)
	ld	b,a
	xor	a
	ld	c,F_SEEK
	call	BDOS
	pop	hl
	push	hl
	ld	a,(a_h)
	ld	b,a
	ld	de,LIB
	ld	c,F_READ
	call	BDOS
	pop	bc
	ld	hl,(lh_ipos)
	add	hl,bc
	ld	(lh_ipos),hl
	jr	nc,lf2
	ld	hl,(lh_ipos+2)
	inc	hl
	ld	(lh_ipos+2),hl
lf2:	ld	hl,(lh_rem)
	or	a
	sbc	hl,bc
	ld	(lh_rem),hl
	jr	nc,lf3
	ld	hl,(lh_rem+2)
	dec	hl
	ld	(lh_rem+2),hl
lf3:	ld	hl,LIB
	ld	(lh_ip),hl
	add	hl,bc
	ld	(lh_ie),hl
	ret

; ---------------------------------------------------------------- output: VRAM window 38000h (32 KB ring) + RAM staging buffer OB (2 KB)
lh_dorem:
	ld	hl,(lh_orem)
	ld	a,h
	or	l
	jr	nz,dr1
	ld	hl,(lh_orem+2)
	dec	hl
	ld	(lh_orem+2),hl
dr1:	ld	hl,(lh_orem)
	dec	hl
	ld	(lh_orem),hl
	ret
lh_put:	ld	hl,(lh_fs)
	ld	de,OB
	add	hl,de
	ld	(hl),a
	push	af
	ld	hl,(lh_wp)
	ld	de,8000h
	add	hl,de
	ld	c,3
	di
	call	vwr
	pop	af
	out	(98h),a
	ei
	ld	hl,(lh_wp)
	inc	hl
	ld	a,(lh_wm)
	and	h
	ld	h,a
	ld	(lh_wp),hl
	ld	hl,(lh_pr)
	ld	a,h
	cp	80h
	jr	nc,lp1
	inc	hl
	ld	(lh_pr),hl
lp1:	ld	hl,(lh_fs)
	inc	hl
	ld	(lh_fs),hl
	ld	a,h
	cp	8
	ret	c
lh_flush:
	ld	hl,(lh_fs)
	ld	a,h
	or	l
	ret	z
	ld	c,l
	ld	b,h
	ld	hl,OB
	ld	de,a_crc
	ld	a,(a_fmt)
	call	crcu
	ld	hl,(lh_fs)
	ld	de,OB
	ld	a,(a_oh)
	ld	b,a
	ld	c,F_WRITE
	call	BDOS
	or	a
	jp	nz,lh_e3
	ld	hl,0
	ld	(lh_fs),hl
	ret
; copy (lh_len) bytes from distance (lh_dst) back (stops when the output size is reached)
lh_cpy:	ld	hl,(lh_pr)
	ld	de,(lh_dst)
	or	a
	sbc	hl,de
	jp	c,lh_e4
lc1:	ld	hl,(lh_orem)
	ld	de,(lh_orem+2)
	ld	a,h
	or	l
	or	d
	or	e
	ret	z
	ld	a,(lh_np)		; 0 = PMarc (hook per byte): slow path only
	or	a
	jr	z,lc_s
	call	lc_chunk
	jr	z,lc_s
	ld	hl,(lh_len)
	ld	a,h
	or	l
	jr	nz,lc1
	ret
lc_s:	ld	hl,(lh_wp)
	ld	de,(lh_dst)
	or	a
	sbc	hl,de
	ld	a,h
	and	7Fh
	or	80h
	ld	h,a
	ld	c,3
	di
	call	vrd
	in	a,(98h)
	ei
	call	lh_out
	ld	hl,(lh_len)
	dec	hl
	ld	(lh_len),hl
	ld	a,h
	or	l
	jr	nz,lc1
	ret
; copy up to 255 bytes at once: n <= len, dst (source does not overlap the new bytes), window end of source / destination, room in OB, bytes left.
; The source is read from VRAM into OB+fs, then written back to the ring in one go. Z = nothing done (use the byte path)
lc_chunk:
	ld	hl,(lh_len)
	ld	c,255
	ld	a,h
	or	a
	jr	nz,lcz1
	ld	c,l
lcz1:	ld	a,c
	or	a
	ret	z
	ld	hl,(lh_dst)
	call	lcz_min
	ld	hl,(lh_wp)
	ex	de,hl
	ld	hl,8000h
	or	a
	sbc	hl,de
	call	lcz_min
	ld	hl,(lh_wp)
	ld	de,(lh_dst)
	or	a
	sbc	hl,de
	ld	a,h
	and	7Fh
	ld	h,a
	ld	(lh_cs),hl
	ex	de,hl
	ld	hl,8000h
	or	a
	sbc	hl,de
	call	lcz_min
	ld	hl,(lh_fs)
	ex	de,hl
	ld	hl,800h
	or	a
	sbc	hl,de
	call	lcz_min
	ld	hl,(lh_orem+2)
	ld	a,h
	or	l
	jr	nz,lcz2
	ld	hl,(lh_orem)
	call	lcz_min
lcz2:	ld	a,c
	or	a
	ret	z
	ld	(lh_cn),a
	ld	hl,(lh_cs)
	ld	de,8000h
	add	hl,de
	ld	c,3
	di
	call	vrd
	ld	hl,(lh_fs)
	ld	de,OB
	add	hl,de
	ld	a,(lh_cn)
	ld	b,a
lcz3:	in	a,(98h)
	ld	(hl),a
	inc	hl
	djnz	lcz3
	ld	hl,(lh_wp)
	ld	de,8000h
	add	hl,de
	ld	c,3
	call	vwr
	ld	hl,(lh_fs)
	ld	de,OB
	add	hl,de
	ld	a,(lh_cn)
	ld	b,a
lcz4:	ld	a,(hl)
	out	(98h),a
	inc	hl
	djnz	lcz4
	ei
	ld	a,(lh_cn)
	ld	e,a
	ld	d,0
	ld	hl,(lh_wp)
	add	hl,de
	ld	a,(lh_wm)
	and	h
	ld	h,a
	ld	(lh_wp),hl
	ld	hl,(lh_pr)
	add	hl,de
	ld	bc,8000h
	push	hl
	or	a
	sbc	hl,bc
	pop	hl
	jr	c,lcz5
	ld	h,b
	ld	l,c
lcz5:	ld	(lh_pr),hl
	ld	hl,(lh_fs)
	add	hl,de
	ld	(lh_fs),hl
	ld	hl,(lh_orem)
	or	a
	sbc	hl,de
	ld	(lh_orem),hl
	jr	nc,lcz6
	ld	hl,(lh_orem+2)
	dec	hl
	ld	(lh_orem+2),hl
lcz6:	ld	hl,(lh_len)
	or	a
	sbc	hl,de
	ld	(lh_len),hl
	ld	hl,(lh_fs)
	ld	a,h
	cp	8
	jr	c,lcz7
	call	lh_flush
lcz7:	or	1
	ret
lcz_min:	ld	a,h
	or	a
	ret	nz
	ld	a,l
	cp	c
	ret	nc
	ld	c,a
	ret

