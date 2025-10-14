"""Python wrappers over the C++ engine with safe fallbacks.

Stage 1 provides dummy behavior consistent with pybind11 stubs so
the CLI and tests can run without compiling the extension yet.
"""
from __future__ import annotations

from typing import Dict, Iterable, List, Optional, Sequence, Tuple

try:
    from ._engine import ink_coverage as _ink_coverage  # type: ignore
    from ._engine import add_text_annotation as _add_text_annotation  # type: ignore
    from ._engine import add_highlight_annotation as _add_highlight_annotation  # type: ignore
    from ._engine import distance as _distance  # type: ignore
    from ._engine import area as _area  # type: ignore
    from ._engine import get_cmyk_pixmap as _get_cmyk_pixmap  # type: ignore
    from ._engine import Point as _Point  # type: ignore
    from ._engine import export_preview_pdf as _export_preview_pdf  # type: ignore
    HAVE_ENGINE = True
except Exception:
    HAVE_ENGINE = False
    _ink_coverage = None
    _add_text_annotation = None
    _add_highlight_annotation = None
    _distance = None
    _area = None
    _get_cmyk_pixmap = None
    _export_preview_pdf = None
try:
    from ._engine import page_spots as _page_spots  # type: ignore
except Exception:
    _page_spots = None


def ink_coverage(
    pdf_path: str,
    page: int = 1,
    box: Optional[Tuple[float, float, float, float]] = None,
    *,
    zoom: float = 1.0,
    c: bool = True,
    m: bool = True,
    y: bool = True,
    k: bool = True,
    stat: str = "mean",  # "mean" or "max"
    tac: bool = False,    # include total area coverage stats
) -> Dict[str, float]:
    """
    Estimates ink coverage of a PDF page using a CMYK pixmap.

    This function renders a PDF page to a CMYK pixmap and computes the
    ink coverage for each channel (Cyan, Magenta, Yellow, Black). It can
    calculate either the mean or maximum coverage and can optionally
    include Total Area Coverage (TAC) statistics.

    If the C++ engine is not available, it returns a dictionary with
    zero values for all channels.

    Args:
        pdf_path: The file path to the PDF.
        page: The page number to analyze (1-based).
        box: An optional tuple (x0, y0, x1, y1) defining a crop box
             in points.
        zoom: The zoom factor for rendering the pixmap.
        c: If True, enables the Cyan channel.
        m: If True, enables the Magenta channel.
        y: If True, enables the Yellow channel.
        k: If True, enables the Black channel.
        stat: The statistic to compute: 'mean' for average coverage or
              'max' for maximum coverage.
        tac: If True, includes Total Area Coverage (TAC) statistics in
             the output.

    Returns:
        A dictionary mapping channel names (e.g., "C", "M", "Y", "K")
        and TAC keys to their respective coverage percentages.
    """
    # Prefer pixmap-based computation for real values
    if HAVE_ENGINE and _get_cmyk_pixmap is not None:
        w, h, ch, data = get_cmyk_pixmap(pdf_path, page=page, zoom=zoom, box=box)
        if w <= 0 or h <= 0 or ch < 4 or not data:
            # If rendering failed, try native (may return stub)
            if HAVE_ENGINE and _ink_coverage is not None:
                try:
                    return _ink_coverage(pdf_path, page, box)
                except Exception:
                    return {"C": 0.0, "M": 0.0, "Y": 0.0, "K": 0.0}
            else:
                return {"C": 0.0, "M": 0.0, "Y": 0.0, "K": 0.0}
        N = w * h
        mv = memoryview(data)
        # Channel masks
        mask = (1 if c else 0, 1 if m else 0, 1 if y else 0, 1 if k else 0)
        # Accumulators
        sC = sM = sY = sK = 0
        maxC = maxM = maxY = maxK = 0
        tac_sum = 0
        tac_max = 0
        # Iterate once for sums/max/TAC if needed
        step = 4
        for i in range(0, len(mv), step):
            vC = mv[i + 0]
            vM = mv[i + 1]
            vY = mv[i + 2]
            vK = mv[i + 3]
            if mask[0]:
                sC += vC
                if vC > maxC:
                    maxC = vC
            if mask[1]:
                sM += vM
                if vM > maxM:
                    maxM = vM
            if mask[2]:
                sY += vY
                if vY > maxY:
                    maxY = vY
            if mask[3]:
                sK += vK
                if vK > maxK:
                    maxK = vK
            if tac:
                t = (vC if mask[0] else 0) + (vM if mask[1] else 0) + (vY if mask[2] else 0) + (vK if mask[3] else 0)
                tac_sum += t
                if t > tac_max:
                    tac_max = t

        to_pct = (lambda v: (v * 100.0) / (255.0 * float(N))) if stat == "mean" else (lambda v: (v * 100.0) / 255.0)
        out = {
            "C": 0.0 if not mask[0] else to_pct(sC if stat == "mean" else maxC),
            "M": 0.0 if not mask[1] else to_pct(sM if stat == "mean" else maxM),
            "Y": 0.0 if not mask[2] else to_pct(sY if stat == "mean" else maxY),
            "K": 0.0 if not mask[3] else to_pct(sK if stat == "mean" else maxK),
        }
        if tac:
            if stat == "mean":
                out["TAC_mean"] = (tac_sum * 100.0) / (255.0 * float(N))
            else:
                out["TAC_max"] = (tac_max * 100.0) / 255.0
        return out

    # If engine/pixmap are not available, return zeros
    return {"C": 0.0, "M": 0.0, "Y": 0.0, "K": 0.0}


def add_text_annotation(
    pdf_path: str,
    page: int,
    pos: Tuple[float, float],
    text: str,
    output_path: str = "",
) -> bool:
    """
    Adds a text annotation to a specified page in a PDF.

    This function calls the underlying C++ engine to add a text annotation
    at a given position. If the engine is not available, it provides a
    fallback that returns True without modifying the file.

    Args:
        pdf_path: The file path to the PDF.
        page: The page number to annotate (1-based).
        pos: A tuple (x, y) representing the coordinates for the annotation.
        text: The text content of the annotation.
        output_path: The path to save the modified PDF.

    Returns:
        True if the annotation was added successfully (or if the engine
        is not available), False otherwise.
    """
    if HAVE_ENGINE and _add_text_annotation is not None:
        return _add_text_annotation(pdf_path, page, _Point(pos[0], pos[1]), text, output_path)
    # Fallback: pretend success without I/O
    return True


def add_highlight_annotation(
    pdf_path: str,
    page: int,
    rects: Sequence[Tuple[float, float, float, float]],
    output_path: str,
) -> bool:
    """
    Adds a highlight annotation to a specified page in a PDF.

    This function calls the C++ engine to add one or more highlight
    annotations defined by a sequence of rectangles. If the engine is
    not available, it returns False.

    Args:
        pdf_path: The file path to the PDF.
        page: The page number to annotate (1-based).
        rects: A sequence of tuples, where each tuple (x0, y0, x1, y1)
               defines a rectangle to be highlighted.
        output_path: The path to save the modified PDF.

    Returns:
        True if the annotation was added successfully, False otherwise.
    """
    if HAVE_ENGINE and _add_highlight_annotation is not None:
        return _add_highlight_annotation(pdf_path, page, list(rects), output_path)
    return False


def distance(a: Tuple[float, float], b: Tuple[float, float], unit: str = "pt") -> float:
    """
    Calculates the distance between two points.

    This function computes the Euclidean distance between two points (a and b).
    It can return the result in either points ('pt') or millimeters ('mm').
    It uses the C++ engine if available; otherwise, it falls back to a
    pure Python implementation.

    Args:
        a: A tuple (x, y) representing the first point.
        b: A tuple (x, y) representing the second point.
        unit: The desired unit for the return value ('pt' or 'mm').

    Returns:
        The distance between the two points in the specified unit.
    """
    if HAVE_ENGINE and _distance is not None:
        return _distance({"x": a[0], "y": a[1]}, {"x": b[0], "y": b[1]}, unit)
    # Fallback: compute in Python
    from math import hypot

    d_pt = hypot(b[0] - a[0], b[1] - a[1])
    if unit == "mm":
        return d_pt * (25.4 / 72.0)
    return d_pt


def area(polygon: Sequence[Tuple[float, float]], unit: str = "pt") -> float:
    """
    Calculates the area of a polygon.

    This function computes the area of a polygon defined by a sequence of
    vertices. It can return the result in square points ('pt') or square
    millimeters ('mm'). It uses the C++ engine if available; otherwise,
    it falls back to a pure Python implementation using the shoelace formula.

    Args:
        polygon: A sequence of tuples, where each tuple (x, y) is a vertex
                 of the polygon.
        unit: The desired unit for the return value ('pt' or 'mm').

    Returns:
        The area of the polygon in the specified unit.
    """
    if HAVE_ENGINE and _area is not None:
        return _area([{"x": x, "y": y} for x, y in polygon], unit)
    # Fallback: shoelace formula
    pts: List[Tuple[float, float]] = list(polygon)
    n = len(pts)
    if n < 3:
        return 0.0
    a = 0.0
    for i in range(n):
        x1, y1 = pts[i]
        x2, y2 = pts[(i + 1) % n]
        a += x1 * y2 - x2 * y1
    a = abs(a) * 0.5
    if unit == "mm":
        s = 25.4 / 72.0
        return a * s * s
    return a


def get_cmyk_pixmap(
    pdf_path: str,
    page: int = 1,
    zoom: float = 1.0,
    box: Optional[Tuple[float, float, float, float]] = None,
    channels: Optional[str] = None,
    spots: Optional[Sequence[str]] = None,
    overprint: bool = False,
) -> Tuple[int, int, int, bytes]:
    """
    Renders a PDF page to a CMYK pixmap.

    This function calls the C++ engine to render a specified PDF page into
    a CMYK pixmap. It allows for options such as zooming, cropping, channel
    selection, and overprint simulation. If the engine is not available,
    it returns an empty pixmap.

    Args:
        pdf_path: The file path to the PDF.
        page: The page number to render (1-based).
        zoom: The zoom factor for rendering.
        box: An optional tuple (x0, y0, x1, y1) to define a crop box.
        channels: An optional string to mask channels (e.g., "cmy").
        spots: An optional sequence of spot color names to include.
        overprint: If True, simulates overprinting.

    Returns:
        A tuple containing the pixmap's width, height, number of channels,
        and a bytes object with the raw pixel data. If the engine is not
        available, it returns (0, 0, 4, b"").
    """
    if HAVE_ENGINE and _get_cmyk_pixmap is not None:
        pm = _get_cmyk_pixmap(pdf_path, page, zoom, box, (channels or ""), list(spots or ()), bool(overprint))
        return int(pm.width), int(pm.height), int(pm.channels), bytes(pm.data)
    return 0, 0, 4, b""


def list_spots(pdf_path: str, page: int = 1) -> List[str]:
    """
    Lists the spot colors found on a specified PDF page.

    This function calls the C++ engine to identify and return the names
    of all spot colors present on a given page. If the engine is not
    available or an error occurs, it returns an empty list.

    Args:
        pdf_path: The file path to the PDF.
        page: The page number to inspect (1-based).

    Returns:
        A list of strings, where each string is the name of a spot color.
    """
    if _page_spots is not None:
        try:
            return list(_page_spots(pdf_path, page))
        except Exception:
            return []
    return []


def export_preview_pdf(
    pdf_path: str,
    output_pdf: str,
    page: int = 1,
    zoom: float = 1.0,
    box: Optional[Tuple[float, float, float, float]] = None,
    channels: Optional[str] = None,
    spots: Optional[Sequence[str]] = None,
    overprint: bool = False,
) -> bool:
    """
    Exports a rendered preview of a PDF page as a new PDF file.

    This function uses the C++ engine to render a preview of a specific
    PDF page with various options, such as channel masking and overprint
    simulation. The rendered output is then saved as a single-page PDF.

    Args:
        pdf_path: The file path to the source PDF.
        output_pdf: The file path to save the output PDF.
        page: The page number to render (1-based).
        zoom: The zoom factor for rendering.
        box: An optional tuple (x0, y0, x1, y1) to define a crop box.
        channels: An optional string to mask channels (e.g., "cmy").
        spots: An optional sequence of spot color names to include.
        overprint: If True, simulates overprinting.

    Returns:
        True if the export was successful, False otherwise.
    """
    if _export_preview_pdf is None:
        return False
    return bool(
        _export_preview_pdf(
            pdf_path,
            page,
            zoom,
            box,
            (channels or ""),
            list(spots or ()),
            bool(overprint),
            output_pdf,
        )
    )
