# 시험 빌드: x86fc2.asm + 글자 키 (j/k = 아래/위, m = F7, r = F6, b = F5, f = F4, s = F8, d = F9, q = 끝)
# 사용: python3 mktst.py <src/x86fc2.asm> <출력 tst.asm>
import sys
s = open(sys.argv[1], encoding="utf-8").read()
old = "kl_k:\tcp\t1Bh\n\tjp\tz,k_dos\n"
new = old + ("\tcp\t'q'\n\tret\tz\n\tcp\t'j'\n\tjp\tz,k_down\n\tcp\t'k'\n\tjp\tz,k_up\n"
             "\tcp\t'm'\n\tjp\tz,k_mkdir\n\tcp\t's'\n\tjp\tz,k_sort\n\tcp\t'd'\n\tjp\tz,k_drv\n"
             "\tcp\t'r'\n\tjp\tz,k_ren\n\tcp\t'b'\n\tjp\tz,k_bas\n\tcp\t'f'\n\tjp\tz,k_scr\n"
             "\tcp\t'w'\n\tjp\tz,k_space\n\tcp\t'a'\n\tjp\tz,k_all\n\tcp\t'v'\n\tjp\tz,k_move\n\tcp\t'i'\n\tjp\tz,k_copy\n\tcp\t'x'\n\tjp\tz,k_del\n"
             "\tcp\t'p'\n\tjp\tz,k_pgu\n\tcp\t'n'\n\tjp\tz,k_pgd\n\tcp\t'c'\n\tjp\tz,k_cmdi\n"
             "\tcp\t'z'\n\tjp\tz,k_view\n\tcp\t'h'\n\tjp\tz,k_help\n\tcp\t'e'\n\tjp\tz,k_edit\n")
assert old in s
open(sys.argv[2], "w", encoding="utf-8").write(s.replace(old, new, 1))
import os
if os.environ.get('X2NOSAME'):
    t = open(sys.argv[2], encoding='utf-8').read()
    o = "fo_s1:\tld\t(fsame),a\n"
    assert o in t
    open(sys.argv[2], 'w', encoding='utf-8').write(t.replace(o, "fo_s1:\txor\ta\n\tld\t(fsame),a\n", 1))
