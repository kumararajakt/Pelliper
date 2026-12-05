#include "ui/ComposerDialog.h"

#include <base/event_loop.h>
#include <ui/color_id.h>
#include <ui/layout.h>
#include <ui/window_header.h>

#include <filesystem>

namespace pelliper::ui {

ComposerDialog::ComposerDialog(core::AppState& state, cutefish::ui::Window* parent)
    : m_state(state)
    , m_parent(parent)
{
}

void ComposerDialog::closeWindow()
{
    if (auto* loop = cutefish::base::EventLoop::current()) {
        loop->post([this]() {
            m_window.reset();
        });
    } else {
        m_window.reset();
    }
}

void ComposerDialog::ensureWindow()
{
    if (m_window) {
        return;
    }
    m_window = std::make_unique<cutefish::ui::Window>();
    m_window->setTitle("Compose Message");
    m_window->resize({640, 520});
    m_window->setMinimumSize({460, 380});
    m_window->onCloseRequested = [this]() { closeWindow(); };
    if (m_parent) {
        m_window->setTransientParent(m_parent, false);
    }

    auto root = std::make_unique<cutefish::ui::Column>();
    auto* rootPtr = root.get();

    auto* header = rootPtr->addChild<cutefish::ui::WindowHeader>(40);
    header->setCloseOnly(true);
    header->setLayoutHints({.fillWidth = true});

    auto* headerContent = header->setContent<cutefish::ui::Row>();
    headerContent->setSpacing(8);
    headerContent->setMargins({8, 0, 12, 0});

    auto* title = headerContent->addChild<cutefish::ui::Label>("New Message");
    title->setWeight(600);
    title->setMovesWindow(true);
    title->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

    headerContent->addStretch(1);

    auto* attachBtn = headerContent->addChild<cutefish::ui::Button>("Attach…");
    attachBtn->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    attachBtn->onClicked = [this]() {
        m_fileChooser = std::make_unique<cutefish::ui::FileChooser>(m_window.get());
        m_fileChooser->setMode(cutefish::ui::FileChooser::Mode::OpenFiles);
        m_fileChooser->setTitle("Attach Files");
        m_fileChooser->onAccepted = [this](const std::vector<std::string>& paths, const std::string&) {
            for (const auto& p : paths) {
                m_attachmentPaths.push_back(p);
            }
            updateAttachmentsLabel();
        };
        m_fileChooser->open();
    };

    auto* draftBtn = headerContent->addChild<cutefish::ui::Button>("Save Draft");
    draftBtn->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    draftBtn->onClicked = [this]() {
        if (m_accountId <= 0 && !m_state.accounts().empty()) {
            m_accountId = m_state.accounts().front().id;
        }
        m_statusLabel->setText("Saving draft…");
        m_state.saveDraft(m_draftId, m_accountId,
                          m_toField->text(), m_ccField->text(),
                          m_subjectField->text(), m_bodyArea->text(),
                          [this](int64_t newDraftId, const std::string& error) {
                              if (error.empty()) {
                                  m_draftId = newDraftId;
                                  m_statusLabel->setText("Draft saved");
                              } else {
                                  m_statusLabel->setText("Error: " + error);
                              }
                          });
    };

    auto* sendBtn = headerContent->addChild<cutefish::ui::Button>("Send");
    sendBtn->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    sendBtn->onClicked = [this]() {
        if (m_accountId <= 0 && !m_state.accounts().empty()) {
            m_accountId = m_state.accounts().front().id;
        }
        if (m_accountId <= 0) {
            m_statusLabel->setText("No account configured");
            return;
        }
        m_statusLabel->setText("Sending…");
        m_state.sendMessage(m_accountId,
                            m_toField->text(), m_ccField->text(),
                            m_subjectField->text(), m_bodyArea->text(),
                            m_attachmentPaths,
                            [this](const std::string& error) {
                                if (error.empty()) {
                                    closeWindow();
                                } else {
                                    m_statusLabel->setText("Send failed: " + error);
                                }
                            });
    };

    auto* form = rootPtr->addChild<cutefish::ui::Column>();
    form->setSpacing(8);
    form->setMargins({14, 10, 14, 14});
    form->setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_toField = form->addChild<cutefish::ui::TextField>();
    m_toField->setPlaceholder("To:");
    m_toField->setLayoutHints({.fillWidth = true});

    m_ccField = form->addChild<cutefish::ui::TextField>();
    m_ccField->setPlaceholder("Cc:");
    m_ccField->setLayoutHints({.fillWidth = true});

    m_subjectField = form->addChild<cutefish::ui::TextField>();
    m_subjectField->setPlaceholder("Subject:");
    m_subjectField->setLayoutHints({.fillWidth = true});

    m_attachmentsLabel = form->addChild<cutefish::ui::Label>();
    m_attachmentsLabel->setFontSize(12);
    m_attachmentsLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
    m_attachmentsLabel->setVisible(false);
    m_attachmentsLabel->setLayoutHints({.fillWidth = true});

    m_bodyArea = form->addChild<cutefish::ui::TextArea>();
    m_bodyArea->setPlaceholder("Write your message…");
    m_bodyArea->setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_statusLabel = form->addChild<cutefish::ui::Label>();
    m_statusLabel->setFontSize(12);
    m_statusLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
    m_statusLabel->setLayoutHints({.fillWidth = true});

    m_window->setContentView(std::move(root));
}

void ComposerDialog::resetFields()
{
    m_draftId = 0;
    m_accountId = m_state.accounts().empty() ? 0 : m_state.accounts().front().id;
    m_attachmentPaths.clear();
    m_toField->clear();
    m_ccField->clear();
    m_subjectField->clear();
    m_bodyArea->setText({});
    m_statusLabel->setText({});
    updateAttachmentsLabel();
}

void ComposerDialog::updateAttachmentsLabel()
{
    if (m_attachmentPaths.empty()) {
        m_attachmentsLabel->setVisible(false);
        return;
    }
    std::string text = "Attachments: ";
    for (size_t i = 0; i < m_attachmentPaths.size(); ++i) {
        if (i > 0) {
            text += ", ";
        }
        text += std::filesystem::path(m_attachmentPaths[i]).filename().string();
    }
    m_attachmentsLabel->setText(std::move(text));
    m_attachmentsLabel->setVisible(true);
}

void ComposerDialog::showWindow()
{
    m_window->show();
}

void ComposerDialog::openNew()
{
    ensureWindow();
    resetFields();
    m_window->setTitle("New Message");
    showWindow();
}

void ComposerDialog::openReply(const core::MessageDetail& original, bool replyAll)
{
    ensureWindow();
    resetFields();
    m_accountId = original.summary.accountId;
    m_toField->setText(original.summary.fromAddr);
    if (replyAll && !original.cc.empty()) {
        m_ccField->setText(original.cc);
    }
    const std::string& subj = original.summary.subject;
    m_subjectField->setText(subj.rfind("Re:", 0) == 0 ? subj : ("Re: " + subj));
    m_bodyArea->setText("\n\nOn previous message:\n" + original.textPlain);
    m_window->setTitle(replyAll ? "Reply All" : "Reply");
    showWindow();
}

void ComposerDialog::openForward(const core::MessageDetail& original)
{
    ensureWindow();
    resetFields();
    m_accountId = original.summary.accountId;
    const std::string& subj = original.summary.subject;
    m_subjectField->setText(subj.rfind("Fwd:", 0) == 0 ? subj : ("Fwd: " + subj));
    m_bodyArea->setText("\n\n---------- Forwarded message ---------\nSubject: "
                        + subj + "\n\n" + original.textPlain);
    m_window->setTitle("Forward");
    showWindow();
}

} // namespace pelliper::ui
