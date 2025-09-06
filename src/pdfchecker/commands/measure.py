from __future__ import annotations

from typing import Iterable, Tuple

from .. import wrappers


def distance(a: Tuple[float, float], b: Tuple[float, float], unit: str = "pt") -> float:
    return wrappers.distance(a, b, unit)


def area(points: Iterable[Tuple[float, float]], unit: str = "pt") -> float:
    return wrappers.area(tuple(points), unit)

