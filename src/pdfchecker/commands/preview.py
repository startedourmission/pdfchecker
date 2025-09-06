from __future__ import annotations

from .. import wrappers


def ink_coverage(pdf_path: str, page: int = 1):
    return wrappers.ink_coverage(pdf_path, page)

