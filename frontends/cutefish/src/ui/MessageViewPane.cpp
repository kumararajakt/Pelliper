#include "ui/MessageViewPane.h"

#include <base/process.h>
#include <ui/color_id.h>
#include <ui/color_provider.h>
#include <ui/painter.h>

#include <filesystem>

namespace pelliper::ui {

namespace {

std::string formatSize(int64_t bytes)
{
    if (bytes < 1024) {
        return std::to_string(bytes) + " B";
    }
    if (bytes < 1024 * 1024) {
        return std::to_string(bytes / 1024) + " KB";
    }
    return std::to_string(bytes / (1024 * 1024)) + " MB";
}

} // namespace

MessageViewPane::MessageViewPane(core::AppState& state)
    : m_state(state)
{
    m_emptyLabel = addChild<cutefish::ui::Label>("Select a message to read");
    m_emptyLabel->setFontSize(14);
    m_emptyLabel->setTextAlignment(cutefish::ui::Label::TextAlignment::Center);
    m_emptyLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
    m_emptyLabel->setLayoutHints({.fillWidth = true, .fillHeight = true, .alignment = cutefish::ui::Alignment::Center});

    m_headerBox = addChild<cutefish::ui::Column>();
    m_headerBox->setSpacing(6);
    m_headerBox->setMargins({16, 14, 16, 12});
    m_headerBox->setLayoutHints({.fillWidth = true});
    m_headerBox->setVisible(false);

    m_subjectLabel = m_headerBox->addChild<cutefish::ui::Label>();
    m_subjectLabel->setFontSize(18);
    m_subjectLabel->setWeight(600);
    m_subjectLabel->setWrap(true);
    m_subjectLabel->setLayoutHints({.fillWidth = true});

    m_metaLabel = m_headerBox->addChild<cutefish::ui::Label>();
    m_metaLabel->setFontSize(12);
    m_metaLabel->setWrap(true);
    m_metaLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
    m_metaLabel->setLayoutHints({.fillWidth = true});

    auto* actionsRow = m_headerBox->addChild<cutefish::ui::Row>();
    actionsRow->setSpacing(8);
    actionsRow->setMargins({0, 4, 0, 0});

    m_readBtn = actionsRow->addChild<cutefish::ui::Button>("Mark Unread");
    m_readBtn->onClicked = [this]() {
        const auto& msg = m_state.activeMessage().summary;
        if (msg.id > 0) {
            m_state.setMessageFlags(msg.accountId, msg.id, "is_read", !msg.isRead);
        }
    };

    m_starBtn = actionsRow->addChild<cutefish::ui::Button>("Star");
    m_starBtn->onClicked = [this]() {
        const auto& msg = m_state.activeMessage().summary;
        if (msg.id > 0) {
            m_state.setMessageFlags(msg.accountId, msg.id, "is_starred", !msg.isStarred);
        }
    };

    m_deleteBtn = actionsRow->addChild<cutefish::ui::Button>("Delete");
    m_deleteBtn->onClicked = [this]() {
        const auto& msg = m_state.activeMessage().summary;
        if (msg.id > 0) {
            m_state.deleteMessage(msg.accountId, msg.id);
        }
    };

    auto* replyBtn = actionsRow->addChild<cutefish::ui::Button>("Reply");
    replyBtn->onClicked = [this]() {
        if (m_state.activeMessage().summary.id > 0 && onReplyRequested) {
            onReplyRequested(m_state.activeMessage(), false);
        }
    };

    auto* replyAllBtn = actionsRow->addChild<cutefish::ui::Button>("Reply All");
    replyAllBtn->onClicked = [this]() {
        if (m_state.activeMessage().summary.id > 0 && onReplyRequested) {
            onReplyRequested(m_state.activeMessage(), true);
        }
    };

    auto* forwardBtn = actionsRow->addChild<cutefish::ui::Button>("Forward");
    forwardBtn->onClicked = [this]() {
        if (m_state.activeMessage().summary.id > 0 && onForwardRequested) {
            onForwardRequested(m_state.activeMessage());
        }
    };

    m_remoteBanner = addChild<cutefish::ui::Row>();
    m_remoteBanner->setSpacing(10);
    m_remoteBanner->setMargins({16, 6, 16, 6});
    m_remoteBanner->setLayoutHints({.fillWidth = true});
    m_remoteBanner->setVisible(false);

    auto* bannerText = m_remoteBanner->addChild<cutefish::ui::Label>("Remote images are blocked for privacy.");
    bannerText->setFontSize(12);
    bannerText->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
    bannerText->setLayoutHints({.fillWidth = true, .alignment = cutefish::ui::Alignment::Center});

    auto* loadImagesBtn = m_remoteBanner->addChild<cutefish::ui::Button>("Load remote images");
    loadImagesBtn->onClicked = [this]() {
        m_htmlView->setAllowRemoteImages(true);
        m_remoteBanner->setVisible(false);
        requestLayout();
    };

    m_bodyScroll = addChild<cutefish::ui::ScrollView>();
    m_bodyScroll->setLayoutHints({.fillWidth = true, .fillHeight = true});
    m_bodyScroll->setVisible(false);

    auto* bodyContainer = m_bodyScroll->setContent<cutefish::ui::Column>();
    bodyContainer->setMargins({16, 12, 16, 20});

    m_htmlView = bodyContainer->addChild<html::HtmlCanvasView>();
    m_htmlView->setLayoutHints({.fillWidth = true});
    m_htmlView->setVisible(false);
    m_htmlView->onBlockedRemoteImagesChanged = [this](bool blocked) {
        m_remoteBanner->setVisible(blocked);
        requestLayout();
    };
    m_htmlView->onFetchAttachment = [this](int64_t attachmentId,
                                           std::function<void(const std::string&)> done) {
        m_state.fetchAttachment(attachmentId,
                                [done = std::move(done)](const std::string& localPath, const std::string&) {
                                    if (done) {
                                        done(localPath);
                                    }
                                });
    };

    m_bodyLabel = bodyContainer->addChild<cutefish::ui::Label>();
    m_bodyLabel->setFontSize(14);
    m_bodyLabel->setWrap(true);
    m_bodyLabel->setLayoutHints({.fillWidth = true});

    m_attachmentBar = addChild<cutefish::ui::Row>();
    m_attachmentBar->setSpacing(8);
    m_attachmentBar->setMargins({16, 8, 16, 12});
    m_attachmentBar->setLayoutHints({.fillWidth = true});
    m_attachmentBar->setVisible(false);
}

void MessageViewPane::rebuildAttachments(const std::vector<core::AttachmentInfo>& attachments)
{
    while (!m_attachmentBar->children().empty()) {
        m_attachmentBar->takeChild(m_attachmentBar->children().front().get());
    }

    int count = 0;
    for (const auto& att : attachments) {
        if (att.isInline) {
            continue;
        }
        ++count;
        const std::string label = (att.filename.empty() ? "attachment" : att.filename)
                                + " (" + formatSize(att.size) + ")";
        auto* openBtn = m_attachmentBar->addChild<cutefish::ui::Button>(label);
        openBtn->onClicked = [this, attId = att.id]() {
            m_state.fetchAttachment(attId, [](const std::string& localPath, const std::string&) {
                if (!localPath.empty()) {
                    cutefish::base::Process::startDetached("xdg-open", {localPath});
                }
            });
        };

        auto* saveBtn = m_attachmentBar->addChild<cutefish::ui::Button>("Save");
        saveBtn->onClicked = [this, attId = att.id, filename = att.filename]() {
            m_state.fetchAttachment(attId, [this, filename](const std::string& localPath, const std::string&) {
                if (localPath.empty()) {
                    return;
                }
                m_fileChooser = std::make_unique<cutefish::ui::FileChooser>(window());
                m_fileChooser->setMode(cutefish::ui::FileChooser::Mode::SaveFile);
                m_fileChooser->setTitle("Save Attachment");
                m_fileChooser->setCurrentFile(filename.empty() ? "attachment" : filename);
                m_fileChooser->onAccepted = [localPath](const std::vector<std::string>& paths, const std::string&) {
                    if (paths.empty()) {
                        return;
                    }
                    std::error_code ec;
                    std::filesystem::copy_file(localPath, paths.front(),
                                               std::filesystem::copy_options::overwrite_existing, ec);
                };
                m_fileChooser->open();
            });
        };
    }

    m_attachmentBar->setVisible(count > 0);
}

void MessageViewPane::reload()
{
    const auto& detail = m_state.activeMessage();
    const bool hasMessage = detail.summary.id > 0;

    m_emptyLabel->setVisible(!hasMessage);
    m_headerBox->setVisible(hasMessage);
    m_bodyScroll->setVisible(hasMessage);

    if (!hasMessage) {
        m_remoteBanner->setVisible(false);
        m_attachmentBar->setVisible(false);
        m_htmlView->clear();
        requestLayout();
        return;
    }

    m_subjectLabel->setText(detail.summary.subject);

    std::string meta = "From: ";
    if (!detail.summary.fromName.empty()) {
        meta += detail.summary.fromName + " <" + detail.summary.fromAddr + ">";
    } else {
        meta += detail.summary.fromAddr;
    }
    if (!detail.to.empty()) {
        meta += "\nTo: " + detail.to;
    }
    if (!detail.cc.empty()) {
        meta += "\nCc: " + detail.cc;
    }
    m_metaLabel->setText(meta);

    m_readBtn->setText(detail.summary.isRead ? "Mark Unread" : "Mark Read");
    m_starBtn->setText(detail.summary.isStarred ? "Unstar" : "Star");

    m_htmlView->setAllowRemoteImages(false);
    if (!detail.textHtml.empty()) {
        m_htmlView->setVisible(true);
        m_bodyLabel->setVisible(false);
        m_htmlView->setHtml(detail.textHtml, detail.attachments);
    } else {
        m_htmlView->clear();
        m_htmlView->setVisible(false);
        m_bodyLabel->setVisible(true);
        if (!detail.textPlain.empty()) {
            m_bodyLabel->setText(detail.textPlain);
        } else if (!detail.summary.snippet.empty()) {
            m_bodyLabel->setText(detail.summary.snippet);
        } else {
            m_bodyLabel->setText("(Empty message body)");
        }
    }

    rebuildAttachments(detail.attachments);
    requestLayout();
}

void MessageViewPane::paint(cutefish::ui::Painter& painter)
{
    const auto& colors = cutefish::ui::ColorProvider::current();
    painter.fillRect(localRect(), colors.get(cutefish::ui::ColorId::Background));
    cutefish::ui::Column::paint(painter);
}

} // namespace pelliper::ui
