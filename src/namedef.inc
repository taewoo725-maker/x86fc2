; shared by the name dialog (slot 9, F6 / F7 input) and the file slot (slot 0, F6 / F7 file work)
AVN	equ	VBUF+VBSZ
nm_len	equ	AVN+64
nm_mode	equ	AVN+65		; 0 = new folder, 1 = rename
nm_msg	equ	AVN+66		; message text pointer (0 = none)
nm_ttl	equ	AVN+68
nm_ok	equ	AVN+70		; 1 = Enter (go on), 0 = Esc
nm_al	equ	AVN+72		; 8.3 name (dotted) when nm_is83, else a placeholder
nm_n11	equ	AVN+88		; base for gen_alias (11 bytes)
nm_is83	equ	AVN+100		; 1 = the typed name (upper case) is a valid 8.3 name
nm_lfn	equ	AVN+101		; long-name pieces needed (0 = none)
nm_o11	equ	AVN+102		; old 11 byte name (rename)
; the large buffers sit behind the small variables, at the start of the file-copy buffer (idle while a name is typed)
NMMAX	equ	104		; 8 long-name pieces, the most that copy / move keep
nm_u	equ	AVN+448		; the typed name, UCS-2, up to NMMAX chars + 0 (212 bytes)
nm_org	equ	AVN+660		; rename: the name before editing (212 bytes)
nm_bf	equ	AVN+872		; a name of the folder / the upper-case copy (212 bytes)
nm_pc	equ	AVN+1084	; the pieces (8 x 32 bytes)
