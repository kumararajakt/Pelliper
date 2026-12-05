#pragma once

#include "core/AppState.h"
#include "html/HtmlCanvasView.h"
#include "ui/AvatarView.h"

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

protected:
    void paint(cutefish::ui::Painter& painter) override;

private:
    void rebuildAttachments(const std::vector<core::AttachmentInfo>& attachments);
    void rebuildThread(const core::MessageDetail& detail);

    core::AppState& m_state;
    cutefish::ui::Row* m_headerBox = nullptr;
    AvatarView* m_avatarView = nullptr;
    cutefish::ui::Label* m_senderLabel = nullptr;
    cutefish::ui::Label* m_folderDateLabel = nullptr;
    cutefish::ui::Label* m_subjectLabel = nullptr;
    cutefish::ui::Label* m_toLabel = nullptr;
    cutefish::ui::Label* m_fromAddrLabel = nullptr;
    cutefish::ui::ScrollView* m_bodyScroll = nullptr;
    cutefish::ui::Column* m_threadBox = nullptr;
    html::HtmlCanvasView* m_htmlView = nullptr;
    cutefish::ui::Label* m_bodyLabel = nullptr;
    cutefish::ui::Row* m_attachmentBar = nullptr;
    cutefish::ui::Column* m_emptyBox = nullptr;
    cutefish::ui::Label* m_emptyLabel = nullptr;
    std::unique_ptr<cutefish::ui::FileChooser> m_fileChooser;
};

} // namespace pelliper::ui
