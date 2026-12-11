#!/bin/bash
# LArc/ARJ 시험: lzt.sh <시험 자료 파일> <확장자 LZH|LZS|ARJ> <결과이름> [프레임] [꼬리]
#  (자료 폴더 /root/re878/msxemu/tests/data/arc 의 파일을 A.<확장자> 로 두고 at.sh 로 첫 항목을 풀음; CRC 가 맞으면 "풀었습니다")
T=/root/at_files
V="/root/usb/Storage Device/VMFolder/NEXTOR2/Mypro/X86FC2"
rm -f $T/A.PMA $T/A.LZH $T/A.LZS $T/A.ARJ
cp /root/re878/msxemu/tests/data/arc/$1 $T/A.$2
cp "/mnt/h/msx/msx용프로그램들/X86FC2/tools/m2/at.sh" /root/at.sh
sed -i 's/\r//' /root/at.sh
sed -i 's#\$T/\*\.ZIP \$T/\*\.LZH \$T/\*\.ARJ#$T/*.ZIP $T/*.LZH $T/*.LZS $T/*.ARJ#; s#"\$V"/\*\.LZH "\$V"/\*\.ARJ#"$V"/*.LZH "$V"/*.LZS "$V"/*.ARJ "$V"/*.PMA#' /root/at.sh
rm -f "$V"/*.PMA "$V"/*.LZS "$V"/A.* 
/root/at.sh A.$2 "$3" "${4:-4200}" "${5:-6500}" 2>&1 | tail -3
