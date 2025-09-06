#pragma once

#include <optional>
#include <tuple>
#include <vector>

namespace pdfchecker {
struct PixmapCMYK;

// Public API: Retrieve CMYK pixmap for a page.
PixmapCMYK get_cmyk_pixmap(const std::string& pdf_path, int page,
                           double zoom,
                           const std::optional<std::tuple<double,double,double,double>>& box);
}
