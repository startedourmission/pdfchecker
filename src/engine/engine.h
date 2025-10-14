#pragma once
#include <string>
#include <vector>
#include <tuple>
#include <unordered_map>
#include <optional>
#include <utility>

namespace pdfchecker {

/**
 * @struct Point
 * @brief Represents a 2D point with x and y coordinates.
 */
struct Point { double x; double y; };

/**
 * @struct PixmapCMYK
 * @brief Represents a CMYK pixmap.
 *
 * This struct stores the dimensions and pixel data of a CMYK image.
 * The pixel data is stored in a row-major, interleaved format.
 */
struct PixmapCMYK {
    int width;      ///< The width of the pixmap in pixels.
    int height;     ///< The height of the pixmap in pixels.
    int channels;   ///< The number of color channels (expected to be 4 for CMYK).
    std::vector<unsigned char> data; ///< The raw, interleaved CMYK pixel data.
};

/**
 * @brief Estimates the ink coverage of a PDF page.
 *
 * This function provides a stub for ink coverage analysis. In a full
 * implementation, it would calculate the percentage of ink coverage for
 * each CMYK channel.
 *
 * @param pdf_path The file path to the PDF.
 * @param page The page number to analyze (1-based).
 * @param box An optional tuple defining a crop box (x0, y0, x1, y1).
 * @return A map from channel name (e.g., "C", "M", "Y", "K") to coverage percentage.
 */
std::unordered_map<std::string, double> ink_coverage(
    const std::string& pdf_path, int page,
    const std::optional<std::tuple<double,double,double,double>>& box);

/**
 * @brief Adds a text annotation to a PDF page.
 *
 * @param pdf_path The file path to the source PDF.
 * @param page The page number to annotate (1-based).
 * @param pos The position (x, y) of the annotation.
 * @param text The text content of the annotation.
 * @param output_path The file path to save the modified PDF.
 * @return True if the annotation was added successfully, false otherwise.
 */
bool add_text_annotation(const std::string& pdf_path, int page,
                         Point pos, const std::string& text,
                         const std::string& output_path);

/**
 * @brief Adds a highlight annotation to a PDF page.
 *
 * @param pdf_path The file path to the source PDF.
 * @param page The page number to annotate (1-based).
 * @param rects A vector of tuples, each defining a rectangle to highlight.
 * @param output_path The file path to save the modified PDF.
 * @return True if the annotation was added successfully, false otherwise.
 */
bool add_highlight_annotation(const std::string& pdf_path, int page,
                              const std::vector<std::tuple<double,double,double,double>>& rects,
                              const std::string& output_path);

/**
 * @brief Calculates the distance between two points.
 *
 * @param a The first point.
 * @param b The second point.
 * @param unit The unit for the return value ("pt" or "mm").
 * @return The distance in the specified unit.
 */
double distance(Point a, Point b, const std::string& unit);

/**
 * @brief Calculates the area of a polygon.
 *
 * This function computes the area of a polygon defined by a sequence of
 * vertices using the shoelace formula.
 *
 * @param polygon A vector of points representing the polygon's vertices.
 * @param unit The unit for the return value ("pt" or "mm").
 * @return The area in the specified unit.
 */
double area(const std::vector<Point>& polygon, const std::string& unit);

/**
 * @brief Renders a PDF page to a CMYK pixmap.
 *
 * This function renders a specified page of a PDF into a CMYK pixmap,
 * which can be used for ink analysis or preview generation. It supports
 * various rendering options, including zooming, cropping, channel masking,
 * spot color selection, and overprint simulation.
 *
 * @param pdf_path The file path to the PDF.
 * @param page The page number to render (1-based).
 * @param zoom The zoom factor for rendering.
 * @param box An optional tuple defining a crop box (x0, y0, x1, y1).
 * @param channels_mask A string to mask CMYK channels (e.g., "cmy").
 * @param spot_allow A list of spot color names to include.
 * @param simulate_overprint If true, simulates overprinting effects.
 * @return A PixmapCMYK struct containing the rendered image data.
 */
PixmapCMYK get_cmyk_pixmap(const std::string& pdf_path, int page,
                           double zoom,
                           const std::optional<std::tuple<double,double,double,double>>& box,
                           const std::string& channels_mask = "",
                           const std::vector<std::string>& spot_allow = {},
                           bool simulate_overprint = false);

/**
 * @brief Retrieves the dimensions of a PDF page.
 *
 * @param pdf_path The file path to the PDF.
 * @param page The page number to measure (1-based).
 * @return A pair of integers representing the page's width and height in points.
 *         Returns {0, 0} if the page is unavailable.
 */
std::pair<int,int> page_size(const std::string& pdf_path, int page);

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
std::vector<std::string> page_spots(const std::string& pdf_path, int page);

} // namespace pdfchecker

namespace pdfchecker {
/**
 * @brief Exports a rendered preview as a new PDF file.
 *
 * This function renders a preview of a PDF page with specified options
 * (such as channel masking, spot color selection, and overprint simulation)
 * and saves the output as a new single-page PDF file.
 *
 * @param pdf_path The file path to the source PDF.
 * @param page The page number to render (1-based).
 * @param zoom The zoom factor for rendering.
 * @param box An optional tuple defining a crop box (x0, y0, x1, y1).
 * @param channels_mask A string to mask CMYK channels (e.g., "cmy").
 * @param spot_allow A list of spot color names to include.
 * @param simulate_overprint If true, simulates overprinting effects.
 * @param output_pdf The file path to save the output PDF.
 * @return True if the export was successful, false otherwise.
 */
bool export_preview_pdf(const std::string& pdf_path, int page,
                        double zoom,
                        const std::optional<std::tuple<double,double,double,double>>& box,
                        const std::string& channels_mask,
                        const std::vector<std::string>& spot_allow,
                        bool simulate_overprint,
                        const std::string& output_pdf);
}
