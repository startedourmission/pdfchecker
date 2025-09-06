from __future__ import annotations

from .. import wrappers


def add_text(pdf_path: str, page: int, x: float, y: float, text: str, output_path: str = "") -> bool:
    return wrappers.add_text_annotation(pdf_path, page, (x, y), text, output_path)

