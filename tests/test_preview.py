from pdfchecker import wrappers


def test_ink_coverage_stub_keys():
    cov = wrappers.ink_coverage("dummy.pdf", page=1)
    assert set(cov.keys()) == {"C", "M", "Y", "K"}
    for v in cov.values():
        assert isinstance(v, float)

