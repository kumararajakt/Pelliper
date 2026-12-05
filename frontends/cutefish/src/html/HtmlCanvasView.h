#pragma once

#include "core/AppState.h"

#include <litehtml/litehtml.h>
#include <ui/glyph_run.h>
#include <ui/image.h>
#include <ui/view.h>

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace pelliper::html {

class HtmlCanvasView : public cutefish::ui::View, public litehtml::document_container
{
public:
    HtmlCanvasView();
    ~HtmlCanvasView() override;

    void setHtml(const std::string& html,
                 const std::vector<core::AttachmentInfo>& attachments = {});
    void clear();

    void setAllowRemoteImages(bool allow);
    bool allowRemoteImages() const { return m_allowRemoteImages; }
    bool hasBlockedRemoteImages() const { return m_hasBlockedRemoteImages; }

    std::function<void(bool blocked)> onBlockedRemoteImagesChanged;
    std::function<void(int64_t attachmentId, std::function<void(const std::string& localPath)>)> onFetchAttachment;

    cutefish::ui::SizeF sizeHint() const override;
    double heightForWidth(double width) const override;
    bool acceptsPointer() const override { return true; }

protected:
    void layout() override;
    void paint(cutefish::ui::Painter& painter) override;
    void pointerPress(const cutefish::ui::PointerEvent& event) override;
    void pointerRelease(const cutefish::ui::PointerEvent& event) override;
    void pointerMove(const cutefish::ui::PointerEvent& event) override;

    // litehtml::document_container
    litehtml::uint_ptr create_font(const litehtml::font_description& descr,
                                   const litehtml::document* doc,
                                   litehtml::font_metrics* fm) override;
    void delete_font(litehtml::uint_ptr hFont) override;
    litehtml::pixel_t text_width(const char* text, litehtml::uint_ptr hFont) override;
    void draw_text(litehtml::uint_ptr hdc,
                   const char* text,
                   litehtml::uint_ptr hFont,
                   litehtml::web_color color,
                   const litehtml::position& pos) override;
    litehtml::pixel_t pt_to_px(float pt) const override;
    litehtml::pixel_t get_default_font_size() const override;
    const char* get_default_font_name() const override;
    void draw_list_marker(litehtml::uint_ptr hdc, const litehtml::list_marker& marker) override;
    void load_image(const char* src, const char* baseurl, bool redraw_on_ready) override;
    void get_image_size(const char* src, const char* baseurl, litehtml::size& sz) override;
    void draw_image(litehtml::uint_ptr hdc,
                    const litehtml::background_layer& layer,
                    const std::string& url,
                    const std::string& base_url) override;
    void draw_solid_fill(litehtml::uint_ptr hdc,
                         const litehtml::background_layer& layer,
                         const litehtml::web_color& color) override;
    void draw_linear_gradient(litehtml::uint_ptr hdc,
                              const litehtml::background_layer& layer,
                              const litehtml::background_layer::linear_gradient& gradient) override;
    void draw_radial_gradient(litehtml::uint_ptr hdc,
                              const litehtml::background_layer& layer,
                              const litehtml::background_layer::radial_gradient& gradient) override;
    void draw_conic_gradient(litehtml::uint_ptr hdc,
                             const litehtml::background_layer& layer,
                             const litehtml::background_layer::conic_gradient& gradient) override;
    void draw_borders(litehtml::uint_ptr hdc,
                      const litehtml::borders& borders,
                      const litehtml::position& draw_pos,
                      bool root) override;
    void set_caption(const char* caption) override;
    void set_base_url(const char* base_url) override;
    void link(const std::shared_ptr<litehtml::document>& doc,
              const litehtml::element::ptr& el) override;
    void on_anchor_click(const char* url, const litehtml::element::ptr& el) override;
    void on_mouse_event(const litehtml::element::ptr& el, litehtml::mouse_event event) override;
    void set_cursor(const char* cursor) override;
    void transform_text(litehtml::string& text, litehtml::text_transform tt) override;
    void import_css(litehtml::string& text,
                    const litehtml::string& url,
                    litehtml::string& baseurl) override;
    void set_clip(const litehtml::position& pos,
                  const litehtml::border_radiuses& bdr_radius) override;
    void del_clip() override;
    void get_viewport(litehtml::position& viewport) const override;
    litehtml::element::ptr create_element(const char* tag_name,
                                          const litehtml::string_map& attributes,
                                          const std::shared_ptr<litehtml::document>& doc) override;
    void get_media_features(litehtml::media_features& media) const override;
    void get_language(litehtml::string& language, litehtml::string& culture) const override;

private:
    struct FontEntry
    {
        cutefish::ui::FontSpec spec;
        bool underline = false;
        bool strikeout = false;
    };

    void renderDocument(double width);

    std::string m_html;
    std::vector<core::AttachmentInfo> m_attachments;
    std::shared_ptr<litehtml::document> m_doc;
    double m_renderedWidth = 0;
    double m_contentHeight = 0;
    bool m_allowRemoteImages = false;
    bool m_hasBlockedRemoteImages = false;
    std::unordered_map<std::string, cutefish::ui::Image> m_images;
    std::unordered_map<std::string, bool> m_pendingCids;
};

} // namespace pelliper::html
