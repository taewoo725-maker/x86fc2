; X86FC2 M0 시험 롬 (V9968 + C-BIOS 에뮬레이터용)
;   - SCREEN 7(512x212, 16색) + 확장 팔레트(EPAL) + SP3(끼워 넣기 없음)
;   - 글꼴(Galmuri11 세로 배열)을 VRAM 0x20000 에 올리고 LFMM(TPSET, 바탕 투명)으로 글자 그림
;   - 그리기 목록(m0data.inc)을 차례로 실행: 1 = 사각형(LMMV), 2 = 글자(LFMM)
;   빌드: pasmo --bin M0.ASM M0.ROM   (m0data.inc 는 mkm0.py 가 만듦)
	org	4000h
	db	'A','B'
	dw	init,0,0,0
	db	0,0,0,0,0,0

init:	di
	ld	sp,0F380h
	xor	a
	out	(9Ch),a			; 잠금 풀기
	ld	c,21
	xor	a
	call	vr			; R#21 = 0 (V9968 방식, 256KB)
	ld	c,20
	ld	a,18h|HS
	call	vr			; EPAL + SP3 (+ HS)
	ld	c,0
	ld	a,0Ah
	call	vr			; SCREEN 7
	ld	c,1
	ld	a,40h
	call	vr
	ld	c,2
	ld	a,1Fh
	call	vr
	ld	c,7
	xor	a
	call	vr
	ld	c,8
	ld	a,0Ah
	call	vr			; 스프라이트 끔
	ld	c,9
	ld	a,R9V
	call	vr			; 212줄 (424 시험은 IL+EO)
	ld	c,14
	xor	a
	call	vr
	; 팔레트 (R#16 = 0 부터 5비트 R,G,B)
	ld	c,16
	xor	a
	call	vr
	ld	hl,pal5
	ld	b,48
palp:	ld	a,(hl)
	out	(9Ah),a
	inc	hl
	djnz	palp
	; 글꼴 올리기: VRAM 0x20000
	ld	c,14
	ld	a,8
	call	vr
	xor	a
	out	(99h),a
	ld	a,40h
	out	(99h),a
	ld	hl,fontblob
	ld	bc,FONT_LEN
fllp:	ld	a,(hl)
	out	(98h),a
	inc	hl
	dec	bc
	ld	a,b
	or	c
	jr	nz,fllp
	ld	c,14
	xor	a
	call	vr
	; 그리기
	ld	hl,recs
rlp:	ld	a,(hl)
	or	a
	jr	z,done
	inc	hl
	cp	1
	jr	z,rrect
	call	wce			; 글자 (LFMM, TPSET)
	ld	a,32
	out	(99h),a
	ld	a,80h+17
	out	(99h),a
	ld	c,9Bh
	outi				; R#32 원본 하위
	outi				; R#33 원본 상위
	outi				; R#34 원본 뱅크
	xor	a
	out	(c),a			; R#35
	outi
	outi
	outi
	outi				; R#36~39 DX,DY
	outi				; R#40 NX
	xor	a
	out	(c),a			; R#41
	ld	a,ROWS
	out	(c),a			; R#42 NY
	xor	a
	out	(c),a			; R#43
	outi				; R#44 색
	xor	a
	out	(c),a			; R#45
	ld	a,18h
	out	(c),a			; R#46 LFMM + TPSET
	jr	rlp
rrect:	call	wce			; 사각형 (LMMV)
	ld	a,36
	out	(99h),a
	ld	a,80h+17
	out	(99h),a
	ld	c,9Bh
	outi
	outi
	outi
	outi
	outi
	outi
	outi
	outi
	outi				; R#36~44
	xor	a
	out	(c),a			; R#45
	ld	a,80h
	out	(c),a			; R#46 LMMV
	jr	rlp
done:	call	wce
	ld	a,0A5h
	ld	(0C000h),a
fin:	jr	fin

; 레지스터 C 에 A 쓰기
vr:	out	(99h),a
	ld	a,c
	or	80h
	out	(99h),a
	ret

; 명령 끝 기다리기 (S#2 비트 0)
wce:	ld	a,2
	out	(99h),a
	ld	a,8Fh
	out	(99h),a
wc1:	in	a,(99h)
	rra
	jr	c,wc1
	xor	a
	out	(99h),a
	ld	a,8Fh
	out	(99h),a
	ret

	include	"m0data.inc"
	ds	8000h-$
