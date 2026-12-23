# X86FC2 — MSX-DOS2 / Nextor 용 파일 관리자 (V9968 전용)

**x86 File Commander 2** · 두 패널 · 긴 파일 이름(VFAT) · 한글 비례 글꼴 · 512×212 / 512×424

[X86FC](https://github.com/taewoo725-maker/X86fc) 의 후속으로, 화면 계층을 새로 만든 MSX-DOS2 / Nextor 용 `.COM` 파일 관리자입니다. Z80 어셈블리(pasmo)로 만들었고, V9968 비디오 칩에서만 동작합니다. 실행 파일은 **`X86FC2.COM` + `X86FC2.OVL` + `X86FC2.FNT`** 세 개입니다.

- 만든이: KimTaeWoo
- 라이선스: GPL-3.0-or-later (`LICENSE`). 한글 글꼴 Galmuri9(OFL)는 `release/Galmuri_OFL_LICENSE.txt` 참고
- 필요한 것: V9968 이 있는 MSX + MSX-DOS2 또는 Nextor (마우스는 선택)

![패널](docs/images/01_패널.png)

## 특징
- 복사·이동·삭제·이름 바꾸기·새 폴더, 폴더 통째 처리, 날짜·시간·속성 보존, 덮어쓰기 질문
- 파일이 많은 폴더도 빠르게 읽기, Backspace 로 상위 폴더, 파일 종류별 색
- 윈도에서 만든 **긴 파일 이름(VFAT)** 읽기와 보존, 한글 이름 입력(두벌식)
- 파일 찾기(Ctrl+F), 폴더 트리(Ctrl+W), 빠른 폴더(Ctrl+B), 사용자 메뉴(Ctrl+G), 연결 프로그램(확장자별)
- F2 보기(UTF-8 / EUC-KR), F3 내장 편집기(한글 입력, 찾기·바꾸기, 블록 복사·붙여넣기, 되돌리기)
- 압축 파일 목록·풀기: ZIP · LZH(lh0~lh7, lz4/lz5/lzs) · ARJ · PMA, CRC 검사
- `/` 명령줄, Esc = 어느 창에서든 파일 목록으로, MSX 마우스
- 설정은 `X86FC2.INI` 에 자동 저장(화면 크기, 정렬, 패널, 빠른 폴더, 메뉴, 연결 프로그램)

![도움말](docs/images/02_도움말.png)
![편집기](docs/images/03_편집기.png)

## 설치와 사용
1. `release/` 의 `X86FC2.COM`, `X86FC2.OVL`, `X86FC2.FNT` 를 **같은 폴더**에 복사합니다. 세 파일은 같은 빌드 세트여야 합니다.
2. MSX-DOS2 / Nextor 에서 `X86FC2` 를 실행합니다. `X86FC2 /212`, `/424` 로 화면 크기를 지정할 수 있습니다.
3. 종료는 **F10**, 도움말은 **F1** 입니다. 자세한 키와 설정은 [`docs/사용설명_X86FC2.md`](docs/사용설명_X86FC2.md) 를 보세요.

## 빌드
- 도구: [pasmo](https://pasmo.speccy.org/), Python 3
- `sh tools/build.sh` (소스 폴더에서 `x86fc2.asm` → `X86FC2.COM`, `tools/mkovl.py` → `X86FC2.OVL`)
- 글꼴 파일 `X86FC2.FNT` 는 `tools/mkfnt.py`, `tools/fnt1to2.py` 로 만듭니다(Galmuri9 에서 변환).
- `tools/m2/` 는 개발 중 에뮬레이터 시험에 쓴 스크립트들이며 작성자 환경(WSL, 에뮬레이터 경로)에 맞춰져 있습니다.

## 문서
- [`docs/사용설명_X86FC2.md`](docs/사용설명_X86FC2.md) — 사용 설명
- [`docs/설계_X86FC2.md`](docs/설계_X86FC2.md) — 설계와 단계별 구현·시험 기록(마지막 절이 최신 한계 요약)

## 알려진 한계
마우스 휠 없음, 압축 목록 80개 제한, LZH 수준 2 날짜 보존 없음, 편집기 파일 크기 한도(UTF-8 약 20KB), FAT32 의 긴 이름은 미시험 등. 전체 목록은 설계서 마지막 절을 보세요.
