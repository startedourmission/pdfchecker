from pdfchecker import wrappers


def test_distance_pt_and_mm():
    assert wrappers.distance((0, 0), (3, 4), unit="pt") == 5.0
    mm = wrappers.distance((0, 0), (72, 0), unit="mm")
    assert abs(mm - 25.4) < 1e-6


def test_area_rectangle():
    # 10x20 rectangle area in pt^2
    pts = [(0, 0), (10, 0), (10, 20), (0, 20)]
    a_pt2 = wrappers.area(pts, unit="pt")
    assert abs(a_pt2 - 200.0) < 1e-9

