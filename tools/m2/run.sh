#!/bin/sh
# 시험 실행: FETYPE(키 버퍼 글, | = Enter) KEYS(프런트엔드 키, 쉼표) 를 환경 변수로. 결과 그림 /root/x2t/out/s_NN.png
W=/root/x2t
rm -rf $W/out; mkdir -p $W/out
cd /root/re878/msxemu
FEV9968=1 ROOT=$W/root MACHINE="MSXturboR - Panasonic FS-A1GT" FEVHD=NEXTOR2 FEVHD_F=2 \
 START=${START:-400} GAP=${GAP:-25} TAIL=${TAIL:-60} SHOT=$W/out/s \
 timeout 300 ./build/fehost > $W/out/log.txt 2>&1
python3 - <<'PY'
import glob
from PIL import Image
for f in glob.glob('/root/x2t/out/s_*.ppm'):
    Image.open(f).save(f[:-4]+'.png')
PY
tail -3 $W/out/log.txt
