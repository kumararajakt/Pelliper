#pragma once

#include "core/AppState.h"

#include <ui/button.h>
#include <ui/file_chooser.h>
#include <ui/label.h>
#include <ui/text_area.h>
#include <ui/text_field.h>
#include <ui/window.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace pelliper::ui {

class ComposerDialog
{
public:
    ComposerDialog(core::AppState& state, cutefish::ui::Window* parent);

    void openNew();
    void openReply(const core::MessageDetail& original, bool replyAll);
    void openForward(const core::MessageDetail& original);

private:
    void ensureWindow();
    void closeWindow();
    void resetFields();
    void showWindow();
    void updateAttachmentsLabel();

    core::AppState& m_state;
    cutefish::ui::Window* m_parent = nullptr;
    std::unique_ptr<cutefish::ui::Window> m_window;
    std::unique_ptr<cutefish::ui::FileChooser> m_fileChooser;

    cutefish::ui::TextField* m_toField = nullptr;
    cutefish::ui::TextField* m_ccField = nullptr;
    cutefish::ui::TextField* m_subjectField = nullptr;
    cutefish::ui::TextArea* m_bodyArea = nullptr;
    cutefish::ui::Label* m_attachmentsLabel = nullptr;
    cutefish::ui::Label* m_statusLabel = nullptr;

    int64_t m_accountId = 0;
    int64_t m_draftId = 0;
    std::vector<std::string> m_attachmentPaths;
};

} // namespace pelliper::ui
