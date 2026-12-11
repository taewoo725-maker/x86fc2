#!/bin/bash
# PMA 시험 준비: pmt.sh  (pm0.pma 를 A.PMA 로 두고 at.sh 로 풀기)
T=/root/at_files
cd $T
cp /root/re878/msxemu/tests/data/arc/${PMA:-pm0.pma} A.PMA
rm -f A.LZH
dd if=A.PMA of=ref_GPL-2.GZ bs=1 skip=32 count=6912 2>/dev/null
cp "/mnt/h/msx/msx용프로그램들/X86FC2/tools/m2/at.sh" /root/at.sh
sed -i 's/\r//' /root/at.sh
sed -i 's/\$T\/\*\.LZH/$T\/*.LZH $T\/*.PMA/' /root/at.sh
sed -i 's/for f in BIG.TXT GPL-2;/for f in BIG.TXT GPL-2 GPL-2.GZ;/' /root/at.sh
sed -i 's/rm -f "\$V"\/GPL-2 /rm -f "$V"\/GPL-2 "$V"\/GPL-2.GZ "$V"\/*.PMA /' /root/at.sh
/root/at.sh A.PMA "$1" "${2:-4200}" "${3:-6500}" 2>&1 | tail -5
