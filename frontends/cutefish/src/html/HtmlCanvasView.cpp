#include "html/HtmlCanvasView.h"

#include <base/process.h>
#include <ui/color_id.h>
#include <ui/color_provider.h>
#include <ui/painter.h>
#include <ui/text_layout.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <functional>

namespace pelliper::html {

namespace {

cutefish::ui::Color toColor(const litehtml::web_color& c)
{
    const uint32_t argb = (uint32_t(c.alpha) << 24)
                        | (uint32_t(c.red) << 16)
                        | (uint32_t(c.green) << 8)
                        | uint32_t(c.blue);
    return cutefish::ui::Color::fromArgb(argb);
}

bool startsWithCaseInsensitive(std::string_view s, std::string_view prefix)
{
    if (s.size() < prefix.size()) {
        return false;
    }
    for (size_t i = 0; i < prefix.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(s[i])) != std::tolower(static_cast<unsigned char>(prefix[i]))) {
            return false;
        }
    }
    return true;
}

} // namespace

HtmlCanvasView::HtmlCanvasView() = default;
HtmlCanvasView::~HtmlCanvasView() = default;

void HtmlCanvasView::setHtml(const std::string& html,
                             const std::vector<core::AttachmentInfo>& attachments)
{
    m_html = html;
    m_attachments = attachments;
    m_images.clear();
    m_pendingUrls.clear();
    m_downloads.clear();
    m_renderedWidth = 0;
    m_contentHeight = 0;

    if (m_html.empty()) {
        m_doc.reset();
    } else {
        m_doc = litehtml::document::createFromString(m_html.c_str(), this);
        const double w = geometry().width > 0 ? geometry().width : 600.0;
        renderDocument(w);
    }
    requestLayout();
    requestPaint();
}

void HtmlCanvasView::clear()
{
    setHtml({}, {});
}

void HtmlCanvasView::renderDocument(double width)
{
    if (!m_doc || width <= 0) {
        return;
    }
    m_renderedWidth = width;
    m_doc->render(static_cast<litehtml::pixel_t>(width));
    m_contentHeight = std::max(0.0, static_cast<double>(m_doc->height()));
}

cutefish::ui::SizeF HtmlCanvasView::sizeHint() const
{
    return {m_renderedWidth > 0 ? m_renderedWidth : 400.0, m_contentHeight};
}

double HtmlCanvasView::heightForWidth(double width) const
{
    if (!m_doc || width <= 0) {
        return 0;
    }
    if (std::abs(width - m_renderedWidth) > 1.0) {
        const_cast<HtmlCanvasView*>(this)->renderDocument(width);
    }
    return m_contentHeight;
}

void HtmlCanvasView::layout()
{
    const double w = geometry().width;
    if (m_doc && w > 0 && std::abs(w - m_renderedWidth) > 1.0) {
        renderDocument(w);
        requestLayout();
    }
}

void HtmlCanvasView::paint(cutefish::ui::Painter& painter)
{
    const auto& colors = cutefish::ui::ColorProvider::current();
    painter.fillRect(localRect(), colors.get(cutefish::ui::ColorId::Background));

    if (!m_doc) {
        return;
    }

    const cutefish::ui::RectF r = localRect();
    litehtml::position clip(0, 0,
                            static_cast<litehtml::pixel_t>(r.width),
                            static_cast<litehtml::pixel_t>(r.height));
    m_doc->draw(reinterpret_cast<litehtml::uint_ptr>(&painter), 0, 0, &clip);
}

void HtmlCanvasView::pointerPress(const cutefish::ui::PointerEvent& event)
{
    if (!m_doc) {
        return;
    }
    litehtml::position::vector redrawBoxes;
    m_doc->on_lbutton_down(static_cast<litehtml::pixel_t>(event.position.x),
                           static_cast<litehtml::pixel_t>(event.position.y),
                           static_cast<litehtml::pixel_t>(event.position.x),
                           static_cast<litehtml::pixel_t>(event.position.y),
                           redrawBoxes);
}

void HtmlCanvasView::pointerRelease(const cutefish::ui::PointerEvent& event)
{
    if (!m_doc) {
        return;
    }
    litehtml::position::vector redrawBoxes;
    m_doc->on_lbutton_up(static_cast<litehtml::pixel_t>(event.position.x),
                         static_cast<litehtml::pixel_t>(event.position.y),
                         static_cast<litehtml::pixel_t>(event.position.x),
                         static_cast<litehtml::pixel_t>(event.position.y),
                         redrawBoxes);
}

void HtmlCanvasView::pointerMove(const cutefish::ui::PointerEvent& event)
{
    if (!m_doc) {
        return;
    }
    litehtml::position::vector redrawBoxes;
    m_doc->on_mouse_over(static_cast<litehtml::pixel_t>(event.position.x),
                         static_cast<litehtml::pixel_t>(event.position.y),
                         static_cast<litehtml::pixel_t>(event.position.x),
                         static_cast<litehtml::pixel_t>(event.position.y),
                         redrawBoxes);
}

litehtml::uint_ptr HtmlCanvasView::create_font(const litehtml::font_description& descr,
                                               const litehtml::document*,
                                               litehtml::font_metrics* fm)
{
    auto* entry = new FontEntry{};
    entry->spec.family = descr.family;
    entry->spec.pointSize = descr.size > 0 ? (descr.size * 72.0 / 96.0) : 10.5;
    entry->spec.bold = descr.weight >= 600;
    entry->spec.italic = descr.style == litehtml::font_style_italic;
    entry->underline = (descr.decoration_line & litehtml::text_decoration_line_underline) != 0;
    entry->strikeout = (descr.decoration_line & litehtml::text_decoration_line_line_through) != 0;

    if (fm) {
        const auto mode = textLayoutMode();
        cutefish::ui::FontMetrics metrics(entry->spec, mode.scale, mode.hinted);
        fm->ascent = static_cast<litehtml::pixel_t>(std::ceil(metrics.ascentF()));
        fm->descent = static_cast<litehtml::pixel_t>(std::ceil(metrics.descentF()));
        fm->height = static_cast<litehtml::pixel_t>(std::ceil(metrics.heightF()));
        fm->x_height = static_cast<litehtml::pixel_t>(std::ceil(metrics.ascentF() * 0.5));
        fm->draw_spaces = entry->underline || entry->strikeout;
    }

    return reinterpret_cast<litehtml::uint_ptr>(entry);
}

void HtmlCanvasView::delete_font(litehtml::uint_ptr hFont)
{
    delete reinterpret_cast<FontEntry*>(hFont);
}

litehtml::pixel_t HtmlCanvasView::text_width(const char* text, litehtml::uint_ptr hFont)
{
    auto* entry = reinterpret_cast<FontEntry*>(hFont);
    if (!entry || !text || !*text) {
        return 0;
    }
    const auto mode = textLayoutMode();
    cutefish::ui::FontMetrics metrics(entry->spec, mode.scale, mode.hinted);
    return static_cast<litehtml::pixel_t>(std::ceil(metrics.horizontalAdvanceF(text)));
}

void HtmlCanvasView::draw_text(litehtml::uint_ptr hdc,
                               const char* text,
                               litehtml::uint_ptr hFont,
                               litehtml::web_color color,
                               const litehtml::position& pos)
{
    auto* painter = reinterpret_cast<cutefish::ui::Painter*>(hdc);
    auto* entry = reinterpret_cast<FontEntry*>(hFont);
    if (!painter || !entry || !text || !*text) {
        return;
    }

    const auto mode = textLayoutMode();
    cutefish::ui::TextLayout layout(text, entry->spec, mode.scale, mode.hinted);
    layout.setDefaultColor(toColor(color));
    layout.beginLayout();
    layout.createLine(1e9, {0, 0});
    layout.endLayout();
    layout.draw(*painter, {static_cast<double>(pos.x), static_cast<double>(pos.y)});
}

litehtml::pixel_t HtmlCanvasView::pt_to_px(float pt) const
{
    return static_cast<litehtml::pixel_t>(pt * 96.0f / 72.0f);
}

litehtml::pixel_t HtmlCanvasView::get_default_font_size() const
{
    return 14;
}

const char* HtmlCanvasView::get_default_font_name() const
{
    return "sans-serif";
}

void HtmlCanvasView::draw_list_marker(litehtml::uint_ptr hdc, const litehtml::list_marker& marker)
{
    auto* painter = reinterpret_cast<cutefish::ui::Painter*>(hdc);
    if (!painter) {
        return;
    }
    const cutefish::ui::RectF r{
        static_cast<double>(marker.pos.x),
        static_cast<double>(marker.pos.y),
        static_cast<double>(marker.pos.width),
        static_cast<double>(marker.pos.height),
    };
    if (marker.marker_type == litehtml::list_style_type_disc) {
        painter->fillEllipse(r, toColor(marker.color));
    } else if (marker.marker_type == litehtml::list_style_type_square) {
        painter->fillRect(r, toColor(marker.color));
    }
}

void HtmlCanvasView::load_image(const char* src, const char*, bool)
{
    if (!src || !*src) {
        return;
    }
    const std::string url(src);
    if (m_images.contains(url) || m_pendingUrls.contains(url)) {
        return;
    }

    if (startsWithCaseInsensitive(url, "http://") || startsWithCaseInsensitive(url, "https://")) {
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path cacheDir = "/tmp/pelliper-img-cache";
        fs::create_directories(cacheDir, ec);
        const std::string cachePath = (cacheDir / std::to_string(std::hash<std::string>{}(url))).string();

        if (fs::exists(cachePath, ec)) {
            auto img = cutefish::ui::Image::fromFile(cachePath);
            if (!img.isNull()) {
                m_images[url] = std::move(img);
                return;
            }
        }

        m_pendingUrls[url] = true;
        auto proc = std::make_unique<cutefish::base::Process>();
        proc->onFinished = [this, url, cachePath](int exitCode, bool crashed) {
            m_pendingUrls.erase(url);
            if (crashed || exitCode != 0) {
                return;
            }
            auto img = cutefish::ui::Image::fromFile(cachePath);
            if (!img.isNull()) {
                m_images[url] = std::move(img);
                if (m_doc) {
                    renderDocument(m_renderedWidth > 0 ? m_renderedWidth : 600.0);
                }
                requestLayout();
                requestPaint();
            }
        };
        if (proc->start("curl", {"-fsSL", "--max-time", "10", "-o", cachePath, url})) {
            m_downloads.push_back(std::move(proc));
        } else {
            m_pendingUrls.erase(url);
        }
        return;
    }

    if (startsWithCaseInsensitive(url, "cid:")) {
        if (!onFetchAttachment) {
            return;
        }
        const std::string cid = url.substr(4);
        for (const auto& att : m_attachments) {
            if (att.contentId == cid || ("<" + att.contentId + ">") == cid) {
                m_pendingUrls[url] = true;
                onFetchAttachment(att.id, [this, url](const std::string& localPath) {
                    m_pendingUrls.erase(url);
                    if (localPath.empty()) {
                        return;
                    }
                    auto img = cutefish::ui::Image::fromFile(localPath);
                    if (!img.isNull()) {
                        m_images[url] = std::move(img);
                        if (m_doc) {
                            renderDocument(m_renderedWidth > 0 ? m_renderedWidth : 600.0);
                        }
                        requestLayout();
                        requestPaint();
                    }
                });
                break;
            }
        }
    }
}

void HtmlCanvasView::get_image_size(const char* src, const char*, litehtml::size& sz)
{
    if (!src) {
        return;
    }
    auto it = m_images.find(src);
    if (it != m_images.end()) {
        sz.width = it->second.width();
        sz.height = it->second.height();
    } else {
        sz.width = 0;
        sz.height = 0;
    }
}

void HtmlCanvasView::draw_image(litehtml::uint_ptr hdc,
                                const litehtml::background_layer& layer,
                                const std::string& url,
                                const std::string&)
{
    auto* painter = reinterpret_cast<cutefish::ui::Painter*>(hdc);
    if (!painter) {
        return;
    }
    auto it = m_images.find(url);
    if (it == m_images.end() || it->second.isNull()) {
        return;
    }
    const cutefish::ui::RectF dest{
        static_cast<double>(layer.origin_box.x),
        static_cast<double>(layer.origin_box.y),
        static_cast<double>(layer.origin_box.width),
        static_cast<double>(layer.origin_box.height),
    };
    painter->drawImage(it->second, dest);
}

void HtmlCanvasView::draw_solid_fill(litehtml::uint_ptr hdc,
                                     const litehtml::background_layer& layer,
                                     const litehtml::web_color& color)
{
    auto* painter = reinterpret_cast<cutefish::ui::Painter*>(hdc);
    if (!painter || color.alpha == 0) {
        return;
    }
    painter->fillRect({
        static_cast<double>(layer.clip_box.x),
        static_cast<double>(layer.clip_box.y),
        static_cast<double>(layer.clip_box.width),
        static_cast<double>(layer.clip_box.height),
    }, toColor(color));
}

void HtmlCanvasView::draw_linear_gradient(litehtml::uint_ptr,
                                          const litehtml::background_layer&,
                                          const litehtml::background_layer::linear_gradient&)
{
}

void HtmlCanvasView::draw_radial_gradient(litehtml::uint_ptr,
                                          const litehtml::background_layer&,
                                          const litehtml::background_layer::radial_gradient&)
{
}

void HtmlCanvasView::draw_conic_gradient(litehtml::uint_ptr,
                                         const litehtml::background_layer&,
                                         const litehtml::background_layer::conic_gradient&)
{
}

void HtmlCanvasView::draw_borders(litehtml::uint_ptr hdc,
                                  const litehtml::borders& borders,
                                  const litehtml::position& draw_pos,
                                  bool)
{
    auto* painter = reinterpret_cast<cutefish::ui::Painter*>(hdc);
    if (!painter) {
        return;
    }
    if (borders.top.width > 0) {
        painter->fillRect({double(draw_pos.x), double(draw_pos.y), double(draw_pos.width), double(borders.top.width)},
                          toColor(borders.top.color));
    }
    if (borders.bottom.width > 0) {
        painter->fillRect({double(draw_pos.x), double(draw_pos.bottom() - borders.bottom.width),
                           double(draw_pos.width), double(borders.bottom.width)},
                          toColor(borders.bottom.color));
    }
    if (borders.left.width > 0) {
        painter->fillRect({double(draw_pos.x), double(draw_pos.y), double(borders.left.width), double(draw_pos.height)},
                          toColor(borders.left.color));
    }
    if (borders.right.width > 0) {
        painter->fillRect({double(draw_pos.right() - borders.right.width), double(draw_pos.y),
                           double(borders.right.width), double(draw_pos.height)},
                          toColor(borders.right.color));
    }
}

void HtmlCanvasView::set_caption(const char*) {}
void HtmlCanvasView::set_base_url(const char*) {}
void HtmlCanvasView::link(const std::shared_ptr<litehtml::document>&, const litehtml::element::ptr&) {}

void HtmlCanvasView::on_anchor_click(const char* url, const litehtml::element::ptr&)
{
    if (!url || !*url) {
        return;
    }
    if (startsWithCaseInsensitive(url, "http://") ||
        startsWithCaseInsensitive(url, "https://") ||
        startsWithCaseInsensitive(url, "mailto:")) {
        cutefish::base::Process::startDetached("xdg-open", {url});
    }
}

void HtmlCanvasView::on_mouse_event(const litehtml::element::ptr&, litehtml::mouse_event) {}
void HtmlCanvasView::set_cursor(const char*) {}

void HtmlCanvasView::transform_text(litehtml::string& text, litehtml::text_transform tt)
{
    if (tt == litehtml::text_transform_uppercase) {
        for (auto& ch : text) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }
    } else if (tt == litehtml::text_transform_lowercase) {
        for (auto& ch : text) {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
    }
}

void HtmlCanvasView::import_css(litehtml::string&, const litehtml::string&, litehtml::string&) {}

void HtmlCanvasView::set_clip(const litehtml::position&, const litehtml::border_radiuses&) {}
void HtmlCanvasView::del_clip() {}

void HtmlCanvasView::get_viewport(litehtml::position& viewport) const
{
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = static_cast<litehtml::pixel_t>(m_renderedWidth > 0 ? m_renderedWidth : 600.0);
    viewport.height = static_cast<litehtml::pixel_t>(m_contentHeight > 0 ? m_contentHeight : 400.0);
}

litehtml::element::ptr HtmlCanvasView::create_element(const char*,
                                                      const litehtml::string_map&,
                                                      const std::shared_ptr<litehtml::document>&)
{
    return nullptr;
}

void HtmlCanvasView::get_media_features(litehtml::media_features& media) const
{
    media.type = litehtml::media_type_screen;
    media.width = static_cast<litehtml::pixel_t>(m_renderedWidth > 0 ? m_renderedWidth : 600.0);
    media.height = static_cast<litehtml::pixel_t>(m_contentHeight > 0 ? m_contentHeight : 400.0);
    media.device_width = media.width;
    media.device_height = media.height;
    media.color = 8;
    media.resolution = 96;
}

void HtmlCanvasView::get_language(litehtml::string& language, litehtml::string& culture) const
{
    language = "en";
    culture = "US";
}

} // namespace pelliper::html
