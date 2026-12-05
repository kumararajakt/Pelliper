#include "ui/MessageViewPane.h"

#include <ui/color_id.h>
#include <ui/color_provider.h>
#include <ui/painter.h>

namespace pelliper::ui {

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

    m_bodyScroll = addChild<cutefish::ui::ScrollView>();
    m_bodyScroll->setLayoutHints({.fillWidth = true, .fillHeight = true});
    m_bodyScroll->setVisible(false);

    auto* bodyContainer = m_bodyScroll->setContent<cutefish::ui::Column>();
    bodyContainer->setMargins({16, 12, 16, 20});

    m_bodyLabel = bodyContainer->addChild<cutefish::ui::Label>();
    m_bodyLabel->setFontSize(14);
    m_bodyLabel->setWrap(true);
    m_bodyLabel->setLayoutHints({.fillWidth = true});
}

void MessageViewPane::reload()
{
    const auto& detail = m_state.activeMessage();
    const bool hasMessage = detail.summary.id > 0;

    m_emptyLabel->setVisible(!hasMessage);
    m_headerBox->setVisible(hasMessage);
    m_bodyScroll->setVisible(hasMessage);

    if (!hasMessage) {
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

    if (!detail.textPlain.empty()) {
        m_bodyLabel->setText(detail.textPlain);
    } else if (!detail.summary.snippet.empty()) {
        m_bodyLabel->setText(detail.summary.snippet);
    } else if (!detail.textHtml.empty()) {
        m_bodyLabel->setText("[HTML message — Phase 7 will render rich HTML with litehtml]");
    } else {
        m_bodyLabel->setText("(Empty message body)");
    }

    requestLayout();
}

void MessageViewPane::paint(cutefish::ui::Painter& painter)
{
    const auto& colors = cutefish::ui::ColorProvider::current();
    painter.fillRect(localRect(), colors.get(cutefish::ui::ColorId::Background));
    cutefish::ui::Column::paint(painter);
}

} // namespace pelliper::ui
