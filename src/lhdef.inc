; shared by the decoder slots (7 and 12): work area and variables
LIB	equ	AWRK
OB	equ	LIB+512
LLENS	equ	OB+2048
LOFFS	equ	LLENS+512
TL	equ	LOFFS+36
QT	equ	TL+72
CT	equ	QT+72
LDV	equ	CT+1056
lh_ip	equ	LDV
lh_ie	equ	LDV+2
lh_ipos	equ	LDV+4
lh_rem	equ	LDV+8
lh_orem	equ	LDV+12
lh_bb	equ	LDV+16
lh_bc	equ	LDV+17
lh_wp	equ	LDV+18
lh_fs	equ	LDV+20
lh_pr	equ	LDV+22
lh_tb	equ	LDV+24
lh_cd	equ	LDV+26
lh_fi	equ	LDV+28
lh_ix	equ	LDV+30
lh_ln	equ	LDV+32
lh_len	equ	LDV+33
lh_dst	equ	LDV+35
lh_bs	equ	LDV+37
lh_np	equ	LDV+39
lh_pb	equ	LDV+40
lh_nn	equ	LDV+41
lh_nb	equ	LDV+43
lh_isp	equ	LDV+44
lh_i	equ	LDV+45
lh_n	equ	LDV+47
lh_src	equ	LDV+49
lh_wm	equ	LDV+77
lh_cn	equ	LDV+95	; chunk length of lh_cpy (LDV+80..89 belong to the lh1 cell, 128.. to its tables)
lh_cs	equ	LDV+90	; chunk source offset (2)
