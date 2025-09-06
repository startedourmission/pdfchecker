from pdfchecker import wrappers


def test_add_text_annotation_stub():
    ok = wrappers.add_text_annotation("dummy.pdf", 1, (10.0, 10.0), "Hello", "")
    assert ok is True

