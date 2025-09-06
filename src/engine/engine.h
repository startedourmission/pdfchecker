#pragma once
#include <string>
#include <vector>
#include <tuple>
#include <unordered_map>
#include <optional>
#include <utility>

namespace pdfchecker {

struct Point { double x; double y; };
struct PixmapCMYK {
    int width;
    int height;
    int channels; // expected 4 for CMYK
    std::vector<unsigned char> data; // row-major, interleaved CMYK
};

// Preview stubs
std::unordered_map<std::string, double> ink_coverage(
    const std::string& pdf_path, int page,
    const std::optional<std::tuple<double,double,double,double>>& box);

// Annotation stubs
bool add_text_annotation(const std::string& pdf_path, int page,
                         Point pos, const std::string& text,
                         const std::string& output_path);

bool add_highlight_annotation(const std::string& pdf_path, int page,
                              const std::vector<std::tuple<double,double,double,double>>& rects,
                              const std::string& output_path);

// Measurement utils (pure calcs)
double distance(Point a, Point b, const std::string& unit);
double area(const std::vector<Point>& polygon, const std::string& unit);

// Rendering: obtain CMYK pixmap for a page (MuPDF-backed when available)
PixmapCMYK get_cmyk_pixmap(const std::string& pdf_path, int page,
                           double zoom,
                           const std::optional<std::tuple<double,double,double,double>>& box,
                           const std::string& channels_mask = "",
                           const std::vector<std::string>& spot_allow = {},
                           bool simulate_overprint = false);

// Debug/utility: page size in points (width,height), 0 if unavailable
std::pair<int,int> page_size(const std::string& pdf_path, int page);

// Enumerate spot separations on a page (excluding process CMYK names)
std::vector<std::string> page_spots(const std::string& pdf_path, int page);

} // namespace pdfchecker

namespace pdfchecker {
// Export a rendered preview (with optional CMYK mask/spot/overprint) as a PDF page.
bool export_preview_pdf(const std::string& pdf_path, int page,
                        double zoom,
                        const std::optional<std::tuple<double,double,double,double>>& box,
                        const std::string& channels_mask,
                        const std::vector<std::string>& spot_allow,
                        bool simulate_overprint,
                        const std::string& output_pdf);
}
