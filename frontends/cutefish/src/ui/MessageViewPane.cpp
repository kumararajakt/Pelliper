#include "ui/MessageViewPane.h"

#include <base/process.h>
#include <ui/color_id.h>
#include <ui/color_provider.h>
#include <ui/painter.h>

#include <filesystem>

namespace pelliper::ui {

namespace {

class ThreadCardHeader : public cutefish::ui::Row
{
public:
    ThreadCardHeader() = default;
    bool acceptsPointer() const override { return true; }
    std::function<void()> onClicked;

protected:
    void pointerPress(const cutefish::ui::PointerEvent&) override
    {
        if (onClicked) {
            onClicked();
        }
    }
};

class ThreadCardView : public cutefish::ui::Column
{
public:
    ThreadCardView(const core::ThreadMessage& tm,
                   const std::vector<core::AttachmentInfo>& attachments,
                   std::function<void(int64_t, std::function<void(const std::string&)>)> fetchAtt)
        : m_expanded(tm.expanded)
    {
        setSpacing(6);
        setMargins({12, 10, 12, 10});

        auto* hdr = addChild<ThreadCardHeader>();
        hdr->setSpacing(8);
        hdr->setLayoutHints({.fillWidth = true});

        m_arrow = hdr->addChild<cutefish::ui::Label>(m_expanded ? "▾" : "▸");
        m_arrow->setFontSize(12);
        m_arrow->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
        m_arrow->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

        const std::string& sender = tm.senderName.empty() ? tm.senderAddress : tm.senderName;
        auto* senderLbl = hdr->addChild<cutefish::ui::Label>(sender.empty() ? "(Unknown)" : sender);
        senderLbl->setFontSize(13);
        senderLbl->setWeight(600);
        senderLbl->setElide(cutefish::ui::Label::Elide::Right);
        senderLbl->setLayoutHints({.fillWidth = true, .alignment = cutefish::ui::Alignment::Center});

        auto* dateLbl = hdr->addChild<cutefish::ui::Label>(tm.dateText);
        dateLbl->setFontSize(12);
        dateLbl->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
        dateLbl->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

        m_snippetLbl = addChild<cutefish::ui::Label>(tm.snippet);
        m_snippetLbl->setFontSize(12);
        m_snippetLbl->setElide(cutefish::ui::Label::Elide::Right);
        m_snippetLbl->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
        m_snippetLbl->setLayoutHints({.fillWidth = true});

        m_bodyContainer = addChild<cutefish::ui::Column>();
        m_bodyContainer->setLayoutHints({.fillWidth = true});

        if (!tm.textHtml.empty()) {
            auto* html = m_bodyContainer->addChild<html::HtmlCanvasView>();
            html->setLayoutHints({.fillWidth = true});
            html->onFetchAttachment = std::move(fetchAtt);
            html->setHtml(tm.textHtml, attachments);
        } else {
            const std::string text = !tm.textPlain.empty()
                                         ? tm.textPlain
                                         : (tm.bodySynced ? "(Empty message)" : "Loading message body…");
            auto* lbl = m_bodyContainer->addChild<cutefish::ui::Label>(text);
            lbl->setFontSize(13);
            lbl->setWrap(true);
            lbl->setLayoutHints({.fillWidth = true});
        }

        hdr->onClicked = [this]() {
            m_expanded = !m_expanded;
            m_arrow->setText(m_expanded ? "▾" : "▸");
            m_snippetLbl->setVisible(!m_expanded);
            m_bodyContainer->setVisible(m_expanded);
            requestLayout();
        };

        m_snippetLbl->setVisible(!m_expanded);
        m_bodyContainer->setVisible(m_expanded);
    }

protected:
    void paint(cutefish::ui::Painter& painter) override
    {
        const auto& colors = cutefish::ui::ColorProvider::current();
        const cutefish::ui::RectF r = localRect();
        painter.drawRoundedRect(r, {.radius = 8},
                                colors.get(cutefish::ui::ColorId::SecondBackground),
                                1,
                                colors.get(cutefish::ui::ColorId::Separator));
        cutefish::ui::Column::paint(painter);
    }

private:
    bool m_expanded = false;
    cutefish::ui::Label* m_arrow = nullptr;
    cutefish::ui::Label* m_snippetLbl = nullptr;
    cutefish::ui::Column* m_bodyContainer = nullptr;
};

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
    m_emptyBox = addChild<cutefish::ui::Column>();
    m_emptyBox->setLayoutHints({.fillWidth = true, .fillHeight = true});
    m_emptyBox->addStretch(1);
    m_emptyLabel = m_emptyBox->addChild<cutefish::ui::Label>("Select a message to read");
    m_emptyLabel->setFontSize(14);
    m_emptyLabel->setTextAlignment(cutefish::ui::Label::TextAlignment::Center);
    m_emptyLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
    m_emptyLabel->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    m_emptyBox->addStretch(1);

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

    m_bodyScroll = addChild<cutefish::ui::ScrollView>();
    m_bodyScroll->setLayoutHints({.fillWidth = true, .fillHeight = true});
    m_bodyScroll->setVisible(false);

    auto* bodyContainer = m_bodyScroll->setContent<cutefish::ui::Column>();
    bodyContainer->setSpacing(10);
    bodyContainer->setMargins({16, 12, 16, 20});

    m_threadBox = bodyContainer->addChild<cutefish::ui::Column>();
    m_threadBox->setSpacing(10);
    m_threadBox->setLayoutHints({.fillWidth = true});
    m_threadBox->setVisible(false);

    m_htmlView = bodyContainer->addChild<html::HtmlCanvasView>();
    m_htmlView->setLayoutHints({.fillWidth = true});
    m_htmlView->setVisible(false);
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

void MessageViewPane::rebuildThread(const core::MessageDetail& detail)
{
    while (!m_threadBox->children().empty()) {
        m_threadBox->takeChild(m_threadBox->children().front().get());
    }
    auto fetchAtt = [this](int64_t attachmentId, std::function<void(const std::string&)> done) {
        m_state.fetchAttachment(attachmentId,
                                [done = std::move(done)](const std::string& localPath, const std::string&) {
                                    if (done) {
                                        done(localPath);
                                    }
                                });
    };
    for (const auto& tm : detail.threadMessages) {
        auto* card = m_threadBox->addChild<ThreadCardView>(tm, detail.attachments, fetchAtt);
        card->setLayoutHints({.fillWidth = true});
    }
}

void MessageViewPane::reload()
{
    const auto& detail = m_state.activeMessage();
    const bool hasMessage = detail.summary.id > 0;

    m_emptyBox->setVisible(!hasMessage);
    m_headerBox->setVisible(hasMessage);
    m_bodyScroll->setVisible(hasMessage);

    if (!hasMessage) {
        m_attachmentBar->setVisible(false);
        m_threadBox->setVisible(false);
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

    if (detail.threadMessages.size() > 1) {
        m_htmlView->clear();
        m_htmlView->setVisible(false);
        m_bodyLabel->setVisible(false);
        m_threadBox->setVisible(true);
        rebuildThread(detail);
    } else {
        m_threadBox->setVisible(false);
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
