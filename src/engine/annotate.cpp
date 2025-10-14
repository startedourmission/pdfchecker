#include "engine.h"
#if defined(PDFCHECKER_HAVE_MUPDF)
#include <mupdf/fitz.h>
#include <mupdf/pdf.h>
#endif

namespace pdfchecker {

#if defined(PDFCHECKER_HAVE_MUPDF)
/**
 * @brief Saves the modified PDF document.
 *
 * @param ctx The MuPDF context.
 * @param doc The MuPDF document.
 * @param out The output file path.
 * @return True if the document was saved successfully, false otherwise.
 */
static bool save_pdf(fz_context* ctx, fz_document* doc, const std::string& out)
{
    pdf_document* pdoc = pdf_specifics(ctx, doc);
    if (!pdoc) return false;
    if (out.empty()) return false;
    pdf_save_document(ctx, pdoc, out.c_str(), &pdf_default_write_options);
    return true;
}
#endif

bool add_text_annotation(const std::string& pdf_path, int page,
                         Point pos, const std::string& text,
                         const std::string& output_path)
{
#if defined(PDFCHECKER_HAVE_MUPDF)
    fz_context* ctx = fz_new_context(nullptr, nullptr, FZ_STORE_UNLIMITED);
    if (!ctx) return false;
    fz_register_document_handlers(ctx);
    fz_document* doc = nullptr;
    fz_page* fzp = nullptr;
    pdf_page* ppage = nullptr;
    bool ok = false;
    try {
        doc = fz_open_document(ctx, pdf_path.c_str());
        int count = fz_count_pages(ctx, doc);
        int idx = page - 1;
        if (idx < 0 || idx >= count) throw std::runtime_error("page out of range");
        fzp = fz_load_page(ctx, doc, idx);
        ppage = pdf_page_from_fz_page(ctx, fzp);
        if (!ppage) throw std::runtime_error("not a PDF page");

        pdf_annot* a = pdf_create_annot(ctx, ppage, PDF_ANNOT_TEXT);
        fz_rect r;
        r.x0 = pos.x; r.y0 = pos.y; r.x1 = pos.x + 18.0f; r.y1 = pos.y + 18.0f;
        pdf_set_annot_rect(ctx, a, r);
        pdf_set_annot_icon_name(ctx, a, "Comment");
        pdf_set_annot_is_open(ctx, a, 0);
        pdf_set_annot_contents(ctx, a, text.c_str());
        pdf_update_page(ctx, ppage);
        ok = save_pdf(ctx, doc, output_path);
    } catch (...) {
        ok = false;
    }
    if (fzp) fz_drop_page(ctx, fzp);
    if (doc) fz_drop_document(ctx, doc);
    fz_drop_context(ctx);
    return ok;
#else
    (void)pdf_path; (void)page; (void)pos; (void)text; (void)output_path; return false;
#endif
}

bool add_highlight_annotation(const std::string& pdf_path, int page,
                              const std::vector<std::tuple<double,double,double,double>>& rects,
                              const std::string& output_path)
{
#if defined(PDFCHECKER_HAVE_MUPDF)
    fz_context* ctx = fz_new_context(nullptr, nullptr, FZ_STORE_UNLIMITED);
    if (!ctx) return false;
    fz_register_document_handlers(ctx);
    fz_document* doc = nullptr;
    fz_page* fzp = nullptr;
    pdf_page* ppage = nullptr;
    bool ok = false;
    try {
        doc = fz_open_document(ctx, pdf_path.c_str());
        int count = fz_count_pages(ctx, doc);
        int idx = page - 1;
        if (idx < 0 || idx >= count) throw std::runtime_error("page out of range");
        fzp = fz_load_page(ctx, doc, idx);
        ppage = pdf_page_from_fz_page(ctx, fzp);
        if (!ppage) throw std::runtime_error("not a PDF page");

        pdf_annot* a = pdf_create_annot(ctx, ppage, PDF_ANNOT_HIGHLIGHT);
        // Set quads
        for (const auto& t : rects) {
            fz_rect rr = { (float)std::get<0>(t),(float)std::get<1>(t),(float)std::get<2>(t),(float)std::get<3>(t) };
            fz_quad q = fz_quad_from_rect(rr);
            pdf_add_annot_quad_point(ctx, a, q);
        }
        // Set a typical highlight color (yellow)
        float col[3] = {1.0f, 1.0f, 0.0f};
        pdf_set_annot_color(ctx, a, 3, col);
        pdf_set_annot_opacity(ctx, a, 0.4f);
        pdf_update_page(ctx, ppage);
        ok = save_pdf(ctx, doc, output_path);
    } catch (...) {
        ok = false;
    }
    if (fzp) fz_drop_page(ctx, fzp);
    if (doc) fz_drop_document(ctx, doc);
    fz_drop_context(ctx);
    return ok;
#else
    (void)pdf_path; (void)page; (void)rects; (void)output_path; return false;
#endif
}

} // namespace pdfchecker

