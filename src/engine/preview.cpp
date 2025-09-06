#include "engine.h"

// MuPDF 연동 구현. 로컬 소스(mupdf/)가 있고 라이브러리가 감지된 경우에만 컴파일됩니다.
#if defined(PDFCHECKER_HAVE_MUPDF)
#include <mupdf/fitz.h>
#include <mupdf/pdf.h>

using namespace pdfchecker;

namespace {
struct Ctx {
    fz_context* ctx{nullptr};
    Ctx() { ctx = fz_new_context(nullptr, nullptr, FZ_STORE_UNLIMITED); if (!ctx) throw std::runtime_error("fz_new_context failed"); fz_register_document_handlers(ctx); }
    ~Ctx() { if (ctx) fz_drop_context(ctx); }
};
}

PixmapCMYK pdfchecker::get_cmyk_pixmap(const std::string& path, int page, double zoom,
                           const std::optional<std::tuple<double,double,double,double>>& box,
                           const std::string& channels_mask,
                           const std::vector<std::string>& spot_allow,
                           bool simulate_overprint)
{
    Ctx g;
    fz_document* doc = nullptr;
    fz_page* pg = nullptr;
    fz_pixmap* pix = nullptr;
    fz_device* dev = nullptr;
    fz_separations* seps = nullptr;

    try {
        doc = fz_open_document(g.ctx, path.c_str());
        if (!doc) throw std::runtime_error("open_document failed");
        int count = fz_count_pages(g.ctx, doc);
        int idx = page - 1;
        if (idx < 0 || idx >= count) throw std::out_of_range("page out of range");
        pg = fz_load_page(g.ctx, doc, idx);

        fz_matrix ctm = fz_scale(zoom, zoom);
        fz_colorspace* cs = fz_device_cmyk(g.ctx);

        // Spot separations on page (if any)
        fz_separations* page_seps = fz_page_separations(g.ctx, pg);
        if (page_seps) {
            seps = fz_keep_separations(g.ctx, page_seps);
            if (!spot_allow.empty()) {
                // Disable spots not in allow-list
                const int n = fz_count_separations(g.ctx, seps);
                for (int i = 0; i < n; ++i) {
                    const char* nm = fz_separation_name(g.ctx, seps, i);
                    bool allowed = false;
                    for (const auto& s : spot_allow) {
                        if (s == nm) { allowed = true; break; }
                    }
                    if (!allowed) {
                        fz_set_separation_behavior(g.ctx, seps, i, FZ_SEPARATION_DISABLED);
                    }
                }
            }
            if (simulate_overprint) {
                // Ensure composite spots render according to equivalents for overprint preview
                fz_separations* over = fz_clone_separations_for_overprint(g.ctx, seps);
                if (over) {
                    fz_drop_separations(g.ctx, seps);
                    seps = over;
                }
            }
        }

        // Render full page at ctm
        fz_drop_page(g.ctx, pg); pg = nullptr; // use page number API
        if (seps) {
            pix = fz_new_pixmap_from_page_with_separations(g.ctx, pg, ctm, cs, seps, 0);
        } else {
            pix = fz_new_pixmap_from_page(g.ctx, pg, ctm, cs, 0);
        }

        int w = fz_pixmap_width(g.ctx, pix);
        int h = fz_pixmap_height(g.ctx, pix);
        int comps = fz_pixmap_components(g.ctx, pix); // may be 4 or 5 (with alpha)
        const unsigned char* samples = fz_pixmap_samples(g.ctx, pix);
        std::vector<unsigned char> out;
        out.resize(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);
        if (comps == 4) {
            std::copy(samples, samples + out.size(), out.begin());
        } else {
            // Strip alpha if present (comps >= 5)
            const size_t stride = static_cast<size_t>(comps);
            size_t oi = 0;
            for (size_t i = 0, N = static_cast<size_t>(w) * static_cast<size_t>(h); i < N; ++i) {
                out[oi++] = samples[i*stride + 0];
                out[oi++] = samples[i*stride + 1];
                out[oi++] = samples[i*stride + 2];
                out[oi++] = samples[i*stride + 3];
            }
        }

        // Post-mask channels to enforce zeros for disabled plates
        if (!channels_mask.empty()) {
            bool mc = false, mm = false, my = false, mk = false;
            for (char ch : channels_mask) {
                char q = (char)tolower((unsigned char)ch);
                if (q=='c') mc = true; else if (q=='m') mm = true; else if (q=='y') my = true; else if (q=='k') mk = true;
            }
            for (size_t i = 0, N = out.size(); i < N; i += 4) {
                if (!mc) out[i+0] = 0;
                if (!mm) out[i+1] = 0;
                if (!my) out[i+2] = 0;
                if (!mk) out[i+3] = 0;
            }
        }

        // Cleanup
        if (seps) { fz_drop_separations(g.ctx, seps); seps = nullptr; }
        if (dev) { fz_drop_device(g.ctx, dev); dev = nullptr; }
        fz_drop_pixmap(g.ctx, pix); pix = nullptr;
        fz_drop_page(g.ctx, pg); pg = nullptr;
        fz_drop_document(g.ctx, doc); doc = nullptr;

        return PixmapCMYK{w, h, 4, std::move(out)};
    } catch (...) {
        if (seps) fz_drop_separations(g.ctx, seps);
        if (dev) fz_drop_device(g.ctx, dev);
        if (pix) fz_drop_pixmap(g.ctx, pix);
        if (pg) fz_drop_page(g.ctx, pg);
        if (doc) fz_drop_document(g.ctx, doc);
        return PixmapCMYK{0,0,4,{}};
    }
}

#endif // PDFCHECKER_HAVE_MUPDF

#if defined(PDFCHECKER_HAVE_MUPDF)
bool pdfchecker::export_preview_pdf(const std::string& path, int page, double zoom,
                        const std::optional<std::tuple<double,double,double,double>>& box,
                        const std::string& channels_mask,
                        const std::vector<std::string>& spot_allow,
                        bool simulate_overprint,
                        const std::string& output_pdf)
{
    Ctx g;
    fz_document* doc = nullptr;
    fz_page* pg = nullptr;
    fz_pixmap* pix = nullptr;
    fz_separations* seps = nullptr;
    bool ok = false;
    try {
        doc = fz_open_document(g.ctx, path.c_str());
        if (!doc) throw std::runtime_error("open_document failed");
        int count = fz_count_pages(g.ctx, doc);
        int idx = page - 1;
        if (idx < 0 || idx >= count) throw std::out_of_range("page out of range");
        pg = fz_load_page(g.ctx, doc, idx);

        fz_matrix ctm = fz_scale(zoom, zoom);
        fz_colorspace* cs = fz_device_cmyk(g.ctx);

        // Spots/separations
        if (fz_separations* page_seps = fz_page_separations(g.ctx, pg)) {
            seps = fz_keep_separations(g.ctx, page_seps);
            if (!spot_allow.empty()) {
                const int n = fz_count_separations(g.ctx, seps);
                for (int i=0;i<n;++i) {
                    const char* nm = fz_separation_name(g.ctx, seps, i);
                    bool allowed = false;
                    for (const auto& s : spot_allow) { if (s == nm) { allowed = true; break; } }
                    if (!allowed) fz_set_separation_behavior(g.ctx, seps, i, FZ_SEPARATION_DISABLED);
                }
            }
            if (simulate_overprint) {
                fz_separations* over = fz_clone_separations_for_overprint(g.ctx, seps);
                if (over) { fz_drop_separations(g.ctx, seps); seps = over; }
            }
        }

        // Render page
        if (seps) pix = fz_new_pixmap_from_page_with_separations(g.ctx, pg, ctm, cs, seps, 0);
        else pix = fz_new_pixmap_from_page(g.ctx, pg, ctm, cs, 0);

        // Post-mask channels
        if (!channels_mask.empty()) {
            bool mc=false, mm=false, my=false, mk=false;
            for (char ch : channels_mask) { char q=(char)tolower((unsigned char)ch); if(q=='c') mc=true; else if(q=='m') mm=true; else if(q=='y') my=true; else if(q=='k') mk=true; }
            int comps = fz_pixmap_components(g.ctx, pix);
            unsigned char* s = fz_pixmap_samples(g.ctx, pix);
            int w = fz_pixmap_width(g.ctx, pix);
            int h = fz_pixmap_height(g.ctx, pix);
            size_t stride = (size_t)comps;
            for (size_t i=0, N=(size_t)w*(size_t)h; i<N; ++i) {
                if (!mc) s[i*stride+0]=0;
                if (!mm) s[i*stride+1]=0;
                if (!my) s[i*stride+2]=0;
                if (!mk) s[i*stride+3]=0;
            }
        }

        // Write PDF with image filling page
        int w = fz_pixmap_width(g.ctx, pix);
        int h = fz_pixmap_height(g.ctx, pix);
        fz_rect mediabox = {0,0,(float)w,(float)h};
        fz_document_writer* wr = fz_new_document_writer(g.ctx, output_pdf.c_str(), "pdf", nullptr);
        if (!wr) throw std::runtime_error("writer create failed");
        fz_device* wdev = fz_begin_page(g.ctx, wr, mediabox);
        fz_image* img = fz_new_image_from_pixmap(g.ctx, pix, nullptr);
        fz_matrix im = fz_scale(1,1); // image 1:1 in device pixels
        fz_fill_image(g.ctx, wdev, img, im, 1.0f, fz_default_color_params);
        fz_drop_image(g.ctx, img);
        fz_end_page(g.ctx, wr);
        fz_close_document_writer(g.ctx, wr);
        fz_drop_document_writer(g.ctx, wr);
        ok = true;

        if (seps) fz_drop_separations(g.ctx, seps);
        if (pix) fz_drop_pixmap(g.ctx, pix);
        if (pg) fz_drop_page(g.ctx, pg);
        if (doc) fz_drop_document(g.ctx, doc);
        return ok;
    } catch (...) {
        if (seps) fz_drop_separations(g.ctx, seps);
        if (pix) fz_drop_pixmap(g.ctx, pix);
        if (pg) fz_drop_page(g.ctx, pg);
        if (doc) fz_drop_document(g.ctx, doc);
        return false;
    }
}
#else
bool pdfchecker::export_preview_pdf(const std::string&, int, double,
                        const std::optional<std::tuple<double,double,double,double>>& ,
                        const std::string& ,
                        const std::vector<std::string>& ,
                        bool ,
                        const std::string& ) { return false; }
#endif
