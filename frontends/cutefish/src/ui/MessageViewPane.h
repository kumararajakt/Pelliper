#pragma once

#include "core/AppState.h"
#include "html/HtmlCanvasView.h"

#include <ui/button.h>
#include <ui/file_chooser.h>
#include <ui/label.h>
#include <ui/layout.h>
#include <ui/scroll_view.h>

#include <memory>

namespace pelliper::ui {

class MessageViewPane : public cutefish::ui::Column
{
public:
    explicit MessageViewPane(core::AppState& state);

    void reload();

    std::function<void(const core::MessageDetail& msg, bool replyAll)> onReplyRequested;
    std::function<void(const core::MessageDetail& msg)> onForwardRequested;

protected:
    void paint(cutefish::ui::Painter& painter) override;

private:
    void rebuildAttachments(const std::vector<core::AttachmentInfo>& attachments);

    core::AppState& m_state;
    cutefish::ui::Column* m_headerBox = nullptr;
    cutefish::ui::Label* m_subjectLabel = nullptr;
    cutefish::ui::Label* m_metaLabel = nullptr;
    cutefish::ui::Button* m_readBtn = nullptr;
    cutefish::ui::Button* m_starBtn = nullptr;
    cutefish::ui::Button* m_archiveBtn = nullptr;
    cutefish::ui::Button* m_deleteBtn = nullptr;
    cutefish::ui::ScrollView* m_bodyScroll = nullptr;
    html::HtmlCanvasView* m_htmlView = nullptr;
    cutefish::ui::Label* m_bodyLabel = nullptr;
    cutefish::ui::Row* m_attachmentBar = nullptr;
    cutefish::ui::Column* m_emptyBox = nullptr;
    cutefish::ui::Label* m_emptyLabel = nullptr;
    std::unique_ptr<cutefish::ui::FileChooser> m_fileChooser;
};

} // namespace pelliper::ui
