import typer
from . import wrappers

app = typer.Typer(help="PDF print checking CLI")


@app.callback()
def version_callback():
    """
    Provides a placeholder for global options.

    This function is registered as a callback to the main Typer application.
    It can be used in the future to implement global command-line options,
    such as a `--version` flag.
    """
    pass


@app.command()
def view(
    pdf: str = typer.Argument(..., help="Path to PDF"),
    page: int = typer.Option(1, help="Page number (1-based)"),
    zoom: float = typer.Option(1.0, help="Zoom factor"),
):
    """
    Displays basic information about a PDF file.

    This command serves as a placeholder for a future GUI-based viewer.
    Currently, it prints a message acknowledging the request with the
    specified file, page, and zoom level.

    Args:
        pdf: The file path to the PDF.
        page: The page number to view (1-based).
        zoom: The zoom factor for viewing.
    """
    # No GUI yet; we just acknowledge the request.
    typer.echo(f"Viewing {pdf} page {page} at {zoom}x (stub)")


@app.command()
def preview(
    pdf: str = typer.Argument(..., help="Path to PDF"),
    page: int = typer.Option(1, help="Page number (1-based)"),
    zoom: float = typer.Option(1.0, help="Zoom factor for rendering"),
    box: str = typer.Option("", help="Crop box as x0,y0,x1,y1 in pt (optional)"),
    c: bool = typer.Option(True, "--c/--no-c", help="Enable Cyan"),
    m: bool = typer.Option(True, "--m/--no-m", help="Enable Magenta"),
    y: bool = typer.Option(True, "--y/--no-y", help="Enable Yellow"),
    k: bool = typer.Option(True, "--k/--no-k", help="Enable Black"),
    stat: str = typer.Option("mean", help="Statistic: mean or max", rich_help_panel="Stats"),
    tac: bool = typer.Option(False, help="Include total area coverage (TAC)"),
    export_dir: str = typer.Option("", help="Export separations to this directory (PNG)"),
    export_prefix: str = typer.Option("sep", help="Filename prefix for exported files"),
    composite: bool = typer.Option(False, help="Also export composite preview (RGB/ PDF)"),
    combos: str = typer.Option("", help="Comma-separated channel combos to export (e.g., 'cm,ckm')"),
    spots: str = typer.Option("", help="Semicolon-separated spot names to enable (others disabled)"),
    overprint: bool = typer.Option(False, help="Simulate overprint for spots/composite"),
    spot_coverage: bool = typer.Option(False, help="Report per-spot TAC_mean (%) by rendering each spot alone"),
    export_pdf_dir: str = typer.Option("", help="Export previews as PDF pages to this directory"),
):
    """
    Analyzes and previews CMYK ink coverage of a PDF page.

    This function computes ink coverage statistics from a rendered CMYK
    pixmap of the specified page. It can also export color separations
    and composite views as PNG or PDF files.

    Args:
        pdf: The file path to the PDF.
        page: The page number to analyze (1-based).
        zoom: The zoom factor for rendering the page pixmap.
        box: An optional crop box as a string of four comma-separated
             numbers (x0,y0,x1,y1) in points.
        c: Toggles the Cyan channel.
        m: Toggles the Magenta channel.
        y: Toggles the Yellow channel.
        k: Toggles the Black channel.
        stat: The statistic to compute for ink coverage ('mean' or 'max').
        tac: If True, includes Total Area Coverage (TAC) in the output.
        export_dir: If specified, exports separations as PNG files to this
                    directory.
        export_prefix: The filename prefix for exported separation files.
        composite: If True, also exports a composite preview (RGB PNG or PDF).
        combos: Comma-separated channel combinations to export (e.g., 'cm,ckm').
        spots: Semicolon-separated spot color names to include in the preview.
        overprint: If True, simulates overprinting for spot colors and composites.
        spot_coverage: If True, reports the Total Area Coverage (TAC) for each spot color.
        export_pdf_dir: If specified, exports previews as PDF pages to this directory.
    """
    box_t = None
    if box:
        try:
            parts = [float(x) for x in box.split(",")]
            if len(parts) != 4:
                raise ValueError
            box_t = (parts[0], parts[1], parts[2], parts[3])
        except Exception:
            raise typer.BadParameter("box must be 'x0,y0,x1,y1'")
    cov = wrappers.ink_coverage(pdf, page=page, box=box_t, zoom=zoom, c=c, m=m, y=y, k=k, stat=stat, tac=tac)
    # Print in CMYK order with 2 decimals; include TAC keys if present
    keys = ["C", "M", "Y", "K"] + [k for k in ("TAC_mean", "TAC_max") if k in cov]
    formatted = {key: round(float(cov.get(key, 0.0)), 2) for key in keys}
    # Optional spot coverage: render each spot alone and compute TAC_mean
    if spot_coverage:
        spot_list = [s.strip() for s in spots.split(";") if s.strip()] if spots else wrappers.list_spots(pdf, page=page)
        for s in spot_list:
            ww, hh, chh, data_s = wrappers.get_cmyk_pixmap(pdf, page=page, zoom=zoom, box=box_t, spots=[s], overprint=overprint)
            if ww > 0 and hh > 0 and data_s:
                N = ww * hh
                mv = memoryview(data_s)
                tac_sum = 0
                for i in range(0, len(mv), 4):
                    tac_sum += mv[i] + mv[i+1] + mv[i+2] + mv[i+3]
                tac_mean = (tac_sum * 100.0) / (255.0 * float(N))
                formatted[f"SPOT:{s}"] = round(float(tac_mean), 2)
    typer.echo(f"Coverage (%): {formatted}")

    # Optional export of separations/composite
    if export_dir or export_pdf_dir:
        from pathlib import Path
        from PIL import Image
        out_img = Path(export_dir) if export_dir else None
        out_pdf = Path(export_pdf_dir) if export_pdf_dir else None
        if out_img:
            out_img.mkdir(parents=True, exist_ok=True)
        if out_pdf:
            out_pdf.mkdir(parents=True, exist_ok=True)
        spot_list = [s.strip() for s in spots.split(";") if s.strip()] if spots else []
        w, h, ch, data = wrappers.get_cmyk_pixmap(pdf, page=page, zoom=zoom, box=box_t, spots=spot_list, overprint=overprint)
        if w <= 0 or h <= 0 or ch < 4 or not data:
            raise typer.Exit(code=1)
        if out_img:
            img = Image.frombytes("CMYK", (w, h), data)
            C, M, Y, K = img.split()
            inv = Image.eval
            if c:
                inv(C, lambda v: 255 - v).save(out_img / f"{export_prefix}_C.png")
            if m:
                inv(M, lambda v: 255 - v).save(out_img / f"{export_prefix}_M.png")
            if y:
                inv(Y, lambda v: 255 - v).save(out_img / f"{export_prefix}_Y.png")
            if k:
                inv(K, lambda v: 255 - v).save(out_img / f"{export_prefix}_K.png")
            if composite:
                img.convert("RGB").save(out_img / f"{export_prefix}_RGB.png")
        if out_pdf:
            # Export per-plate PDFs and optional composite
            if c:
                wrappers.export_preview_pdf(pdf, str(out_pdf / f"{export_prefix}_C.pdf"), page, zoom, box_t, channels="c", spots=spot_list, overprint=overprint)
            if m:
                wrappers.export_preview_pdf(pdf, str(out_pdf / f"{export_prefix}_M.pdf"), page, zoom, box_t, channels="m", spots=spot_list, overprint=overprint)
            if y:
                wrappers.export_preview_pdf(pdf, str(out_pdf / f"{export_prefix}_Y.pdf"), page, zoom, box_t, channels="y", spots=spot_list, overprint=overprint)
            if k:
                wrappers.export_preview_pdf(pdf, str(out_pdf / f"{export_prefix}_K.pdf"), page, zoom, box_t, channels="k", spots=spot_list, overprint=overprint)
            if composite:
                wrappers.export_preview_pdf(pdf, str(out_pdf / f"{export_prefix}_RGB.pdf"), page, zoom, box_t, channels=None, spots=spot_list, overprint=overprint)

        # Export requested combinations, e.g., 'cm', 'ckm' using engine separations
        if combos:
            for raw in combos.split(","):
                key = raw.strip().lower()
                if not key:
                    continue
                if any(ch not in "cmyk" for ch in key):
                    raise typer.BadParameter("combos must be combinations of c,m,y,k, comma-separated")
                if out_img:
                    ww, hh, chh, data2 = wrappers.get_cmyk_pixmap(pdf, page=page, zoom=zoom, box=box_t, channels=key, spots=spot_list, overprint=overprint)
                    if ww > 0 and hh > 0 and data2:
                        Image.frombytes("CMYK", (ww, hh), data2).convert("RGB").save(
                            out_img / f"{export_prefix}_combo_{key.upper()}_RGB.png"
                        )
                if out_pdf:
                    wrappers.export_preview_pdf(pdf, str(out_pdf / f"{export_prefix}_combo_{key.upper()}.pdf"), page, zoom, box_t, channels=key, spots=spot_list, overprint=overprint)


ann = typer.Typer(help="Annotation commands")
app.add_typer(ann, name="annotate")


@ann.command("text")
def annotate_text(
    pdf: str = typer.Argument(..., help="Path to PDF"),
    page: int = typer.Option(1, help="Page number (1-based)"),
    x: float = typer.Option(72.0, help="X position (pt)"),
    y: float = typer.Option(72.0, help="Y position (pt)"),
    text: str = typer.Option("Note", help="Annotation text"),
    output: str = typer.Option(..., help="Output PDF path"),
):
    """
    Adds a text annotation to a specified PDF page.

    This command places a text note at a given (x, y) coordinate on the
    page and saves the modified PDF to a new file.

    Args:
        pdf: The file path to the PDF.
        page: The page number to annotate (1-based).
        x: The X-coordinate for the annotation, in points.
        y: The Y-coordinate for the annotation, in points.
        text: The text content of the annotation.
        output: The file path to save the annotated PDF.
    """
    ok = wrappers.add_text_annotation(pdf, page, (x, y), text, output)
    typer.echo("Annotation added" if ok else "Failed to add annotation")


@ann.command("highlight")
def annotate_highlight(
    pdf: str = typer.Argument(..., help="Path to PDF"),
    page: int = typer.Option(1, help="Page number (1-based)"),
    rects: str = typer.Option(..., help="Semicolon-separated rects x0,y0,x1,y1;... in pt"),
    output: str = typer.Option(..., help="Output PDF path"),
):
    """
    Adds one or more highlight annotations to a specified PDF page.

    This command applies highlights to the areas defined by a series of
    rectangles and saves the result to a new PDF file.

    Args:
        pdf: The file path to the PDF.
        page: The page number to annotate (1-based).
        rects: A string of semicolon-separated rectangles, where each
               rectangle is defined by four comma-separated numbers
               (x0,y0,x1,y1) in points.
        output: The file path to save the annotated PDF.
    """
    rect_list = []
    try:
        for part in rects.split(";"):
            xs = [float(v) for v in part.split(",")]
            if len(xs) != 4:
                raise ValueError
            rect_list.append((xs[0], xs[1], xs[2], xs[3]))
    except Exception:
        raise typer.BadParameter("rects must be 'x0,y0,x1,y1;...' in pt")
    ok = wrappers.add_highlight_annotation(pdf, page, rect_list, output)
    typer.echo("Highlight added" if ok else "Failed to add highlight")


@app.command()
def measure(
    x1: float = typer.Option(0.0, help="x1 (pt)"),
    y1: float = typer.Option(0.0, help="y1 (pt)"),
    x2: float = typer.Option(3.0, help="x2 (pt)"),
    y2: float = typer.Option(4.0, help="y2 (pt)"),
    unit: str = typer.Option("pt", help="pt or mm"),
):
    """
    Measures the distance between two points.

    This command calculates the Euclidean distance between two points (x1, y1)
    and (x2, y2) and displays the result in either points or millimeters.

    Args:
        x1: The X-coordinate of the first point, in points.
        y1: The Y-coordinate of the first point, in points.
        x2: The X-coordinate of the second point, in points.
        y2: The Y-coordinate of the second point, in points.
        unit: The unit of measurement for the result ('pt' or 'mm').
    """
    d = wrappers.distance((x1, y1), (x2, y2), unit=unit)
    typer.echo(f"Distance: {d:.3f} {unit}")


if __name__ == "__main__":
    app()
