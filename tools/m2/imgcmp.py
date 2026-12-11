# 두 태그의 시험 그림을 픽셀 비교: python3 imgcmp.py before after
import sys
from PIL import Image, ImageChops
a, b = sys.argv[1], sys.argv[2]
ok = True
for i in range(1, 99):
    pa, pb = '/root/x2t/img_%s/%02d.png' % (a, i), '/root/x2t/img_%s/%02d.png' % (b, i)
    try:
        ia, ib = Image.open(pa).convert('RGB'), Image.open(pb).convert('RGB')
    except FileNotFoundError:
        break
    d = ImageChops.difference(ia, ib).getbbox()
    print('%02d %s' % (i, 'SAME' if d is None else 'DIFF %s' % (d,)))
    ok &= d is None
print('ALL SAME' if ok else 'DIFFERENCES')
