# pdfchecker

A minimal, CLI-first PDF print checking tool designed to replace a subset of Acrobat Pro features for print workflows.

Stage 1 (this repo) provides:
- CLI scaffold using `typer`
- Python wrappers that fall back to pure Python stubs
- pybind11/C++ stubs and CMake integration for future MuPDF + lcms2 engine
- Minimal tests for preview/annotate/measure logic

Usage
- Install editable: `pip install -e .` (requires Python 3.9+)
- CLI: `pdfchecker --help`

Commands
- `view`: prints basic info (stub)
- `preview`: returns CMYK ink-coverage (stub zeros)
- `annotate`: adds text annotation (stub success)
- `measure`: distance computation in `pt` or `mm`

Build the engine (optional)
- This stage ships a C++ extension skeleton. To build wheels or the extension locally:
  - `pip install .` or `pip wheel .`
  - Requires a C++17 compiler and CMake 3.18+
  - MuPDF and lcms2 integration will be added in later stages.

Roadmap
1. Wire MuPDF to render CMYK pixmaps
2. Channel on/off and ink coverage
3. Annotation read/write
4. Measurement refinements
5. Spot color/overprint structure
6. Wheels and PyPI

