#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "engine.h"
#include <cmath>
#if defined(PDFCHECKER_HAVE_MUPDF)
#include <mupdf/fitz.h>
#endif

namespace py = pybind11;
using namespace pdfchecker;

namespace pdfchecker {

std::unordered_map<std::string, double> ink_coverage(
    const std::string& /*pdf_path*/, int /*page*/, const std::optional<std::tuple<double,double,double,double>>& /*box*/) {
    // Dummy: return zero coverage for CMYK
    return {{"C", 0.0}, {"M", 0.0}, {"Y", 0.0}, {"K", 0.0}};
}

// add_text_annotation implemented in annotate.cpp

static double to_mm(double value_in_pt) {
    // 1 pt = 1/72 inch; 1 inch = 25.4 mm
    return value_in_pt * (25.4 / 72.0);
}

double distance(Point a, Point b, const std::string& unit) {
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double d_pt = std::sqrt(dx*dx + dy*dy);
    if (unit == "mm") return to_mm(d_pt);
    return d_pt; // default pt
}

double area(const std::vector<Point>& polygon, const std::string& unit) {
    // Shoelace formula in pt^2
    const size_t n = polygon.size();
    if (n < 3) return 0.0;
    double a = 0.0;
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        a += (polygon[j].x + polygon[i].x) * (polygon[j].y - polygon[i].y);
    }
    a = std::abs(a) * 0.5;
    if (unit == "mm") {
        // Convert pt^2 -> mm^2. (pt -> mm)^2
        const double s = (25.4 / 72.0);
        return a * s * s;
    }
    return a; // pt^2
}

#ifndef PDFCHECKER_HAVE_MUPDF
PixmapCMYK get_cmyk_pixmap(const std::string&, int, double,
                           const std::optional<std::tuple<double,double,double,double>>&,
                           const std::string&,
                           const std::vector<std::string>&,
                           bool) {
    // Dummy: return empty pixmap (MuPDF not linked)
    return PixmapCMYK{0, 0, 4, {}};
}
#endif

/**
 * @brief Retrieves the dimensions of a PDF page.
 *
 * @param pdf_path The file path to the PDF.
 * @param page The page number to measure (1-based).
 * @return A pair of integers representing the page's width and height in points.
 *         Returns {0, 0} if the page is unavailable.
 */
std::pair<int,int> page_size(const std::string& pdf_path, int page)
{
#if defined(PDFCHECKER_HAVE_MUPDF)
    struct Ctx { fz_context* ctx; Ctx(){ ctx=fz_new_context(nullptr,nullptr,FZ_STORE_UNLIMITED); fz_register_document_handlers(ctx);} ~Ctx(){ if(ctx) fz_drop_context(ctx);} };
    Ctx g;
    fz_document* doc = fz_open_document(g.ctx, pdf_path.c_str());
    if (!doc) return {0,0};
    int count = fz_count_pages(g.ctx, doc);
    int idx = page-1;
    if (idx < 0 || idx >= count) { fz_drop_document(g.ctx, doc); return {0,0}; }
    fz_page* pg = fz_load_page(g.ctx, doc, idx);
    fz_rect r = fz_bound_page(g.ctx, pg);
    fz_drop_page(g.ctx, pg);
    fz_drop_document(g.ctx, doc);
    return { (int)(r.x1 - r.x0), (int)(r.y1 - r.y0) };
#else
    (void)pdf_path; (void)page; return {0,0};
#endif
}

/**
 * @brief Lists the spot colors on a PDF page.
 *
 * This function enumerates all spot color separations on a given page,
 * excluding the standard process colors (CMYK).
 *
 * @param pdf_path The file path to the PDF.
 * @param page The page number to inspect (1-based).
 * @return A vector of strings, each containing the name of a spot color.
 */
std::vector<std::string> page_spots(const std::string& pdf_path, int page)
{
#if defined(PDFCHECKER_HAVE_MUPDF)
    struct Ctx { fz_context* ctx; Ctx(){ ctx=fz_new_context(nullptr,nullptr,FZ_STORE_UNLIMITED); fz_register_document_handlers(ctx);} ~Ctx(){ if(ctx) fz_drop_context(ctx);} };
    Ctx g;
    fz_document* doc = fz_open_document(g.ctx, pdf_path.c_str());
    if (!doc) return {};
    int count = fz_count_pages(g.ctx, doc);
    int idx = page-1;
    if (idx < 0 || idx >= count) { fz_drop_document(g.ctx, doc); return {}; }
    fz_page* pg = fz_load_page(g.ctx, doc, idx);
    std::vector<std::string> names;
    if (fz_separations* seps = fz_page_separations(g.ctx, pg)) {
        const int n = fz_count_separations(g.ctx, seps);
        for (int i=0;i<n;++i) {
            const char* nm = fz_separation_name(g.ctx, seps, i);
            if (!nm) continue;
            std::string s(nm);
            if (s == "Cyan" || s == "Magenta" || s == "Yellow" || s == "Black") continue;
            names.push_back(std::move(s));
        }
    }
    fz_drop_page(g.ctx, pg);
    fz_drop_document(g.ctx, doc);
    return names;
#else
    (void)pdf_path; (void)page; return {};
#endif
}
} // namespace pdfchecker

PYBIND11_MODULE(_engine, m) {
    m.doc() = R"pbdoc(
        pdfchecker C++ engine
        -----------------------
        .. currentmodule:: pdfchecker._engine
        .. autosummary::
           :toctree: _generate
           ink_coverage
           add_text_annotation
           add_highlight_annotation
           distance
           area
           get_cmyk_pixmap
           page_size
           page_spots
           export_preview_pdf
    )pbdoc";

    py::class_<Point>(m, "Point")
        .def(py::init<double,double>())
        .def_readwrite("x", &Point::x)
        .def_readwrite("y", &Point::y);

    py::class_<PixmapCMYK>(m, "PixmapCMYK")
        .def_readonly("width", &PixmapCMYK::width)
        .def_readonly("height", &PixmapCMYK::height)
        .def_readonly("channels", &PixmapCMYK::channels)
        .def_readonly("data", &PixmapCMYK::data);

    m.def("ink_coverage", &ink_coverage,
          py::arg("pdf_path"), py::arg("page") = 1, py::arg("box") = py::none(),
          "Return dummy CMYK coverage (all zeros)");

    m.def("add_text_annotation", &add_text_annotation,
          py::arg("pdf_path"), py::arg("page"), py::arg("pos"),
          py::arg("text"), py::arg("output_path") = std::string(),
          "Add a text annotation (dummy, returns True)");

    m.def("add_highlight_annotation", &add_highlight_annotation,
          py::arg("pdf_path"), py::arg("page"), py::arg("rects"),
          py::arg("output_path") = std::string(),
          "Add a highlight annotation covering rects");

    m.def("distance", &distance, py::arg("a"), py::arg("b"), py::arg("unit") = "pt",
          "Distance between two points in pt or mm");
    m.def("area", &area, py::arg("polygon"), py::arg("unit") = "pt",
          "Polygon area in pt^2 or mm^2");

    m.def("get_cmyk_pixmap",
          static_cast<PixmapCMYK (*)(const std::string&, int, double, const std::optional<std::tuple<double,double,double,double>>&, const std::string&, const std::vector<std::string>&, bool)>(&get_cmyk_pixmap),
          py::arg("pdf_path"), py::arg("page") = 1, py::arg("zoom") = 1.0,
          py::arg("box") = py::none(),
          py::arg("channels_mask") = std::string(),
          py::arg("spot_allow") = std::vector<std::string>{},
          py::arg("simulate_overprint") = false,
          "Get CMYK pixmap for a page (dummy empty pixmap)");

    m.def("page_size", &page_size, py::arg("pdf_path"), py::arg("page") = 1,
          "Return (width,height) in points if available, else (0,0)");

    m.def("page_spots", &page_spots, py::arg("pdf_path"), py::arg("page") = 1,
          "Return list of spot separation names on page (if any)");

    m.def("export_preview_pdf", &export_preview_pdf,
          py::arg("pdf_path"), py::arg("page") = 1, py::arg("zoom") = 1.0,
          py::arg("box") = py::none(), py::arg("channels_mask") = std::string(),
          py::arg("spot_allow") = std::vector<std::string>{},
          py::arg("simulate_overprint") = false,
          py::arg("output_pdf"),
          "Render preview into a single-page PDF");
}
