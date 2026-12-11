; shared by the archive slots (browser = slot 6, decoders = slots 7..)
AV	equ	VBUF+VBSZ
ARMAX	equ	80
ARSZ	equ	60			; record: +0 dos name (12), +12 shown name (28), +40 osz, +44 csz, +48 offset, +52 method code
a_ecrc	equ	AV+436		; expected CRC of the item (CRC32, or CRC16 in the low word)
a_crc	equ	AV+440		; running CRC
a_cf	equ	AV+444		; 1 = the item has a CRC to check
ATAB	equ	AV+448
AWRK	equ	ATAB+ARMAX*ARSZ		; decoder work area
a_h	equ	AV
a_fmt	equ	AV+1
a_n	equ	AV+2
a_sel	equ	AV+3
a_top	equ	AV+4
a_rows	equ	AV+5
a_pos	equ	AV+6
a_size	equ	AV+10
a_cnt	equ	AV+14
a_i	equ	AV+16
a_y	equ	AV+17
a_oh	equ	AV+19
a_res	equ	AV+20
a_meth	equ	AV+21
a_csz	equ	AV+22
a_osz	equ	AV+26
a_off	equ	AV+30
a_tmp	equ	AV+34
a_dot	equ	AV+38
a_msg	equ	AV+40
a_cur	equ	AV+42
a_nx	equ	AV+44
a_ext	equ	AV+46
a_nm	equ	AV+48		; 100
a_path	equ	AV+150		; 68
a_dst	equ	AV+220		; 80
a_str	equ	AV+300		; 40
a_ok	equ	AV+340		; extracted something
; result codes in a_res: 0 ok, 3 write error, 4 bad data, 5 not supported, 6 out of memory, 2 aborted
; method codes: 0 stored, 1 deflate, 2 lh5, 3 other lzh, 4 arj 1-3, 5 arj 4, 9 unsupported
a_ln	equ	AV+342
a_mk	equ	AV+344		; 10 bytes: marked items (bit per item)
a_xi	equ	AV+354
a_ovm	equ	AV+355		; 0 ask, 1 overwrite all
a_pn	equ	AV+356
a_ps	equ	AV+357
a_pt	equ	AV+358
a_xm	equ	AV+359		; 1 = the mark was only the cursor item
a_dir	equ	AV+360		; 68 destination folder
a_pkr	equ	AV+428
a_tm	equ	AV+432		; 4 bytes: DOS time, date of the item
