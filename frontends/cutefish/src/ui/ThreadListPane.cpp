#include "ui/ThreadListPane.h"

#include <base/event_loop.h>
#include <ui/color_id.h>
#include <ui/color_provider.h>
#include <ui/label.h>
#include <ui/painter.h>

namespace pelliper::ui {

namespace {

class MessageRowView : public cutefish::ui::Column
{
public:
    MessageRowView()
    {
        setSpacing(2);
        setMargins({20, 8, 12, 8});

        auto* topRow = addChild<cutefish::ui::Row>();
        topRow->setSpacing(6);
        topRow->setLayoutHints({.fillWidth = true});

        m_senderLabel = topRow->addChild<cutefish::ui::Label>();
        m_senderLabel->setFontSize(13);
        m_senderLabel->setElide(cutefish::ui::Label::Elide::Right);
        m_senderLabel->setLayoutHints({.fillWidth = true});

        m_starLabel = topRow->addChild<cutefish::ui::Label>("★");
        m_starLabel->setFontSize(12);

        m_subjectLabel = addChild<cutefish::ui::Label>();
        m_subjectLabel->setFontSize(13);
        m_subjectLabel->setElide(cutefish::ui::Label::Elide::Right);
        m_subjectLabel->setLayoutHints({.fillWidth = true});

        m_snippetLabel = addChild<cutefish::ui::Label>();
        m_snippetLabel->setFontSize(12);
        m_snippetLabel->setElide(cutefish::ui::Label::Elide::Right);
        m_snippetLabel->setLayoutHints({.fillWidth = true});
    }

    void bind(const core::MessageSummary& msg, bool selected, bool showSnippet)
    {
        m_selected = selected;
        m_unread = !msg.isRead;

        const std::string& sender = msg.fromName.empty() ? msg.fromAddr : msg.fromName;
        m_senderLabel->setText(sender.empty() ? "(Unknown Sender)" : sender);
        m_senderLabel->setWeight(msg.isRead ? 400 : 700);
        m_starLabel->setVisible(msg.isStarred);

        m_subjectLabel->setText(msg.subject);
        m_subjectLabel->setWeight(msg.isRead ? 400 : 600);

        m_snippetLabel->setVisible(showSnippet);
        if (showSnippet) {
            m_snippetLabel->setText(msg.snippet.empty() ? " " : msg.snippet);
        }

        if (selected) {
            m_senderLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText));
            m_subjectLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText));
            m_snippetLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText));
            m_starLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText));
        } else {
            m_senderLabel->setColor(std::nullopt);
            m_subjectLabel->setColor(std::nullopt);
            m_snippetLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
            m_starLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::Highlight));
        }
        requestPaint();
    }

    bool acceptsPointer() const override { return true; }
    std::function<void()> onActivated;

protected:
    void paint(cutefish::ui::Painter& painter) override
    {
        const auto& colors = cutefish::ui::ColorProvider::current();
        const cutefish::ui::RectF r = localRect();
        if (m_selected) {
            painter.drawRoundedRect({6, 2, r.width - 12, r.height - 4}, {.radius = 8},
                                    colors.get(cutefish::ui::ColorId::Highlight));
        } else {
            painter.fillRect({20, r.height - 1, r.width - 32, 1},
                             colors.get(cutefish::ui::ColorId::Separator));
        }
        if (m_unread) {
            const auto dotColor = m_selected
                ? colors.get(cutefish::ui::ColorId::HighlightedText)
                : colors.get(cutefish::ui::ColorId::Highlight);
            painter.fillEllipse({8, 13, 7, 7}, dotColor);
        }
        cutefish::ui::Column::paint(painter);
    }

    void pointerPress(const cutefish::ui::PointerEvent&) override
    {
        if (onActivated) {
            onActivated();
        }
    }

private:
    cutefish::ui::Label* m_senderLabel = nullptr;
    cutefish::ui::Label* m_starLabel = nullptr;
    cutefish::ui::Label* m_subjectLabel = nullptr;
    cutefish::ui::Label* m_snippetLabel = nullptr;
    bool m_selected = false;
    bool m_unread = false;
};

} // namespace

ThreadListPane::ThreadListPane(core::AppState& state, core::SettingsStore& settings)
    : m_state(state)
    , m_settings(settings)
{
    auto* topBar = addChild<cutefish::ui::Column>();
    topBar->setSpacing(8);
    topBar->setMargins({12, 10, 12, 8});
    topBar->setLayoutHints({.fillWidth = true});

    m_titleLabel = topBar->addChild<cutefish::ui::Label>("Inbox");
    m_titleLabel->setFontSize(16);
    m_titleLabel->setWeight(700);
    m_titleLabel->setLayoutHints({.fillWidth = true});

    m_searchField = topBar->addChild<cutefish::ui::SearchField>("Search mail…");
    m_searchField->setLayoutHints({.fillWidth = true});
    m_searchField->onAccepted = [this]() {
        m_state.searchMessages(m_searchField->text(), true);
    };
    m_searchField->onTextEdited = [this]() {
        if (m_searchField->text().empty()) {
            m_state.searchMessages({}, false);
        }
    };

    m_listView = addChild<cutefish::ui::ListView>();
    m_listView->setRowHeight(m_settings.data().showBodyPreview ? 72 : 52);
    m_listView->setMargins({0, 4, 0, 8});
    m_listView->setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_listView->createItem = []() {
        return std::make_unique<MessageRowView>();
    };

    m_listView->bindItem = [this](cutefish::ui::View* view, size_t row) {
        if (row >= m_state.messages().size()) {
            return;
        }
        auto* item = static_cast<MessageRowView*>(view);
        const auto& msg = m_state.messages()[row];
        item->bind(msg, msg.id == m_selectedMessageId, m_settings.data().showBodyPreview);
        item->onActivated = [this, accountId = msg.accountId, messageId = msg.id]() {
            if (auto* loop = cutefish::base::EventLoop::current()) {
                loop->post([this, accountId, messageId]() {
                    m_selectedMessageId = messageId;
                    m_listView->reload();
                    if (onMessageSelected) {
                        onMessageSelected(accountId, messageId);
                    }
                });
            }
        };
    };
}

void ThreadListPane::setFolderTitle(const std::string& title)
{
    m_titleLabel->setText(title.empty() ? "Inbox" : title);
}

void ThreadListPane::reload()
{
    m_listView->setRowHeight(m_settings.data().showBodyPreview ? 72 : 52);
    m_listView->setRowCount(m_state.messages().size());
    m_listView->reload();
}

void ThreadListPane::paint(cutefish::ui::Painter& painter)
{
    const auto& colors = cutefish::ui::ColorProvider::current();
    const cutefish::ui::RectF r = localRect();
    painter.fillRect(r, colors.get(cutefish::ui::ColorId::Background));
    cutefish::ui::Column::paint(painter);
    painter.fillRect({r.width - 1, 0, 1, r.height}, colors.get(cutefish::ui::ColorId::Separator));
}

} // namespace pelliper::ui
