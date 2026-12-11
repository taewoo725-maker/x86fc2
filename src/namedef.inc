; shared by the name dialog (slot 9, F6 / F7 input) and the file slot (slot 0, F6 / F7 file work)
AVN	equ	VBUF+VBSZ
nm_u	equ	AVN		; the typed name, UCS-2, up to 31 chars + 0 (64 bytes)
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
nm_pc	equ	AVN+128		; the pieces (3 x 32 bytes)
NMMAX	equ	31
