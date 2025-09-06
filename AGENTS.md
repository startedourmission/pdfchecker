PDF 인쇄 검수 툴 – LLM Context

최종 목표
	•	Acrobat Pro 구독 해제를 위해, 필요한 기능만 구현한 pip 배포 CLI 툴을 만든다.

필요한 기능
	1.	뷰어(Viewer)
	•	PDF 열기, 페이지 이동, 확대/축소
	2.	인쇄 미리보기(Output Preview)
	•	CMYK 채널별 on/off 프리뷰
	•	Ink Coverage 계산
	•	확장성: Spot Color, Overprint, Transparency (처음엔 제외, 구조만 열어둠)
	3.	주석(Annotation)
	•	텍스트 메모, 하이라이트 추가
	•	주석 포함 저장
	4.	측정(Measurement)
	•	거리(pt, mm), 면적 계산

기술 스택
	•	PDF 엔진: MuPDF (렌더링, 주석 API)
	•	컬러 관리: lcms2 (ICC, CMYK 변환)
	•	코어: C++ (MuPDF + lcms2)
	•	바인딩: pybind11 (Python ↔ C++ 연결)
	•	CLI/배포: Python (click 또는 typer), pip + wheel

프로젝트 구조

pdfchecker/
 ├─ pyproject.toml          # 빌드/배포 메타데이터
 ├─ CMakeLists.txt          # 최상위 CMake, 엔진 빌드 설정
 ├─ src/
 │   ├─ pdfchecker/         # Python 코드
 │   │   ├─ __init__.py
 │   │   ├─ cli.py          # CLI 엔트리포인트
 │   │   ├─ commands/       # CLI 명령어별 모듈
 │   │   │   ├─ view.py
 │   │   │   ├─ preview.py
 │   │   │   ├─ annotate.py
 │   │   │   └─ measure.py
 │   │   └─ wrappers.py     # C++ 바인딩 호출
 │   └─ engine/             # C++ 코어
 │       ├─ engine.cpp
 │       ├─ engine.h
 │       ├─ preview.cpp     # 분판, Ink coverage
 │       ├─ annotate.cpp    # 주석 처리
 │       ├─ measure.cpp     # 측정 로직
 │       └─ CMakeLists.txt
 ├─ include/                # 공용 헤더 (pybind11 노출)
 │   └─ pdfchecker/
 │       ├─ preview.h
 │       ├─ annotate.h
 │       └─ measure.h
 ├─ tests/
 │   ├─ test_preview.py
 │   ├─ test_annotate.py
 │   └─ test_measure.py
 └─ README.md

개발 단계
	1.	CLI 뼈대 (click/typer)와 pybind11 더미 함수 연결
	2.	MuPDF 연동 → CMYK Pixmap 추출
	3.	채널 on/off, Ink coverage 기능 구현
	4.	주석 기능 추가
	5.	측정 기능 추가
	6.	Spot Color/Overprint 확장성 고려
	7.	Wheel 빌드, PyPI 배포
