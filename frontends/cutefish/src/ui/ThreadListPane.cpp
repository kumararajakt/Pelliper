#include "ui/ThreadListPane.h"
#include "ui/AvatarView.h"

#include <base/event_loop.h>
#include <ui/check_box.h>
#include <ui/color_id.h>
#include <ui/color_provider.h>
#include <ui/label.h>
#include <ui/painter.h>

#include <algorithm>
#include <ctime>

namespace pelliper::ui {

namespace {

std::string formatShortTimestamp(int64_t epochSecs)
{
    if (epochSecs <= 0) {
        return {};
    }
    const std::time_t t = static_cast<std::time_t>(epochSecs);
    const std::time_t now = std::time(nullptr);
    std::tm tmMsg{};
    std::tm tmNow{};
    if (!localtime_r(&t, &tmMsg) || !localtime_r(&now, &tmNow)) {
        return {};
    }
    const bool isToday = (tmMsg.tm_year == tmNow.tm_year && tmMsg.tm_yday == tmNow.tm_yday);
    char buf[32];
    if (isToday) {
        if (std::strftime(buf, sizeof(buf), "%I:%M %p", &tmMsg) == 0) {
            return {};
        }
        return (buf[0] == '0') ? std::string(buf + 1) : std::string(buf);
    }
    if (std::strftime(buf, sizeof(buf), "%b %d", &tmMsg) == 0) {
        return {};
    }
    // Strip leading zero on day (e.g. "Dec 04" -> "Dec 4")
    std::string out(buf);
    if (out.size() >= 6 && out[4] == '0') {
        out.erase(4, 1);
    }
    return out;
}

class ThreadCountBadge : public cutefish::ui::View
{
public:
    ThreadCountBadge()
    {
        m_label = addChild<cutefish::ui::Label>();
        m_label->setFontSize(11);
        m_label->setWeight(600);
        m_label->setTextAlignment(cutefish::ui::Label::TextAlignment::Center);
    }

    void setCount(int count, bool selected)
    {
        m_selected = selected;
        m_label->setText(std::to_string(count));
        m_label->setColor(selected
                              ? cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText)
                              : cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
        requestLayout();
        requestPaint();
    }

    cutefish::ui::SizeF sizeHint() const override
    {
        const auto s = m_label->preferredSize();
        return {std::max(18.0, s.width + 10.0), 16.0};
    }

protected:
    void layout() override
    {
        m_label->setGeometry(localRect());
    }

    void paint(cutefish::ui::Painter& painter) override
    {
        const auto& colors = cutefish::ui::ColorProvider::current();
        const auto bg = m_selected
            ? cutefish::ui::Color::fromArgb(0x40FFFFFF)
            : colors.get(cutefish::ui::ColorId::SecondBackground);
        painter.drawRoundedRect(localRect(), {.radius = 8}, bg);
        cutefish::ui::View::paint(painter);
    }

private:
    cutefish::ui::Label* m_label = nullptr;
    bool m_selected = false;
};

class MessageRowView : public cutefish::ui::Column
{
public:
    MessageRowView()
    {
        setMargins({20, 8, 12, 8});

        auto* mainRow = addChild<cutefish::ui::Row>();
        mainRow->setSpacing(10);
        mainRow->setLayoutHints({.fillWidth = true, .fillHeight = true});

        m_checkBox = mainRow->addChild<cutefish::ui::CheckBox>();
        m_checkBox->setVisible(false);
        m_checkBox->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
        m_checkBox->onToggled = [this](bool) {
            if (onToggleChecked) {
                onToggleChecked();
            }
        };

        m_avatarView = mainRow->addChild<AvatarView>();
        m_avatarView->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

        auto* textCol = mainRow->addChild<cutefish::ui::Column>();
        textCol->setSpacing(2);
        textCol->setLayoutHints({.fillWidth = true, .alignment = cutefish::ui::Alignment::Center});

        auto* topRow = textCol->addChild<cutefish::ui::Row>();
        topRow->setSpacing(6);
        topRow->setLayoutHints({.fillWidth = true});

        m_senderLabel = topRow->addChild<cutefish::ui::Label>();
        m_senderLabel->setFontSize(13);
        m_senderLabel->setElide(cutefish::ui::Label::Elide::Right);
        m_senderLabel->setLayoutHints({.fillWidth = true});

        m_threadBadge = topRow->addChild<ThreadCountBadge>();
        m_threadBadge->setVisible(false);
        m_threadBadge->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

        m_starLabel = topRow->addChild<cutefish::ui::Label>("★");
        m_starLabel->setFontSize(12);

        m_dateLabel = topRow->addChild<cutefish::ui::Label>();
        m_dateLabel->setFontSize(11);
        m_dateLabel->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

        m_subjectLabel = textCol->addChild<cutefish::ui::Label>();
        m_subjectLabel->setFontSize(13);
        m_subjectLabel->setElide(cutefish::ui::Label::Elide::Right);
        m_subjectLabel->setLayoutHints({.fillWidth = true});

        m_snippetLabel = textCol->addChild<cutefish::ui::Label>();
        m_snippetLabel->setFontSize(12);
        m_snippetLabel->setElide(cutefish::ui::Label::Elide::Right);
        m_snippetLabel->setLayoutHints({.fillWidth = true});
    }

    void bind(const core::MessageSummary& msg, bool selected, bool showSnippet, bool selectionMode, bool checked)
    {
        m_selected = selected;
        m_unread = !msg.isRead;
        m_checkBox->setVisible(selectionMode);
        m_checkBox->setChecked(checked);

        const std::string& sender = msg.fromName.empty() ? msg.fromAddr : msg.fromName;
        const std::string displaySender = sender.empty() ? "(Unknown Sender)" : sender;
        m_avatarView->setSender(displaySender, msg.fromAddr);
        m_senderLabel->setText(displaySender);
        m_senderLabel->setWeight(msg.isRead ? 400 : 700);
        m_threadBadge->setVisible(msg.threadCount > 1);
        if (msg.threadCount > 1) {
            m_threadBadge->setCount(msg.threadCount, selected);
        }
        m_starLabel->setVisible(msg.isStarred);
        m_dateLabel->setText(formatShortTimestamp(msg.dateTs));
        m_dateLabel->setWeight(msg.isRead ? 400 : 700);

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
            m_dateLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText));
        } else {
            m_senderLabel->setColor(std::nullopt);
            m_subjectLabel->setColor(std::nullopt);
            m_snippetLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
            m_starLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::Highlight));
            m_dateLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
        }
        requestPaint();
    }

    bool acceptsPointer() const override { return true; }
    std::function<void()> onActivated;
    std::function<void()> onToggleChecked;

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
            painter.fillEllipse({8, (r.height - 7) * 0.5, 7, 7}, dotColor);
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
    cutefish::ui::CheckBox* m_checkBox = nullptr;
    AvatarView* m_avatarView = nullptr;
    cutefish::ui::Label* m_senderLabel = nullptr;
    ThreadCountBadge* m_threadBadge = nullptr;
    cutefish::ui::Label* m_starLabel = nullptr;
    cutefish::ui::Label* m_dateLabel = nullptr;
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
    m_searchBox = addChild<cutefish::ui::Column>();
    m_searchBox->setMargins({12, 8, 12, 6});
    m_searchBox->setLayoutHints({.fillWidth = true});
    m_searchBox->setVisible(false);

    m_searchField = m_searchBox->addChild<cutefish::ui::SearchField>("Search mail…");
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
        const bool checked = m_checkedIds.contains(msg.id);
        item->bind(msg, msg.id == m_selectedMessageId, m_settings.data().showBodyPreview,
                   m_selectionMode, checked);
        item->onToggleChecked = [this, messageId = msg.id]() {
            if (auto* loop = cutefish::base::EventLoop::current()) {
                loop->post([this, messageId]() {
                    if (m_checkedIds.contains(messageId)) {
                        m_checkedIds.erase(messageId);
                    } else {
                        m_checkedIds.insert(messageId);
                    }
                    updateBulkBar();
                    m_listView->reload();
                });
            }
        };
        item->onActivated = [this, accountId = msg.accountId, messageId = msg.id]() {
            if (auto* loop = cutefish::base::EventLoop::current()) {
                loop->post([this, accountId, messageId]() {
                    if (m_selectionMode) {
                        if (m_checkedIds.contains(messageId)) {
                            m_checkedIds.erase(messageId);
                        } else {
                            m_checkedIds.insert(messageId);
                        }
                        updateBulkBar();
                        m_listView->reload();
                        return;
                    }
                    m_selectedMessageId = messageId;
                    m_listView->reload();
                    if (onMessageSelected) {
                        onMessageSelected(accountId, messageId);
                    }
                });
            }
        };
    };

    m_listView->onScrolled = [this]() {
        const double scrollY = m_listView->scrollPosition().y;
        const double viewH = m_listView->localRect().height;
        const double contentH = m_listView->contentSize().height;
        const double rowH = std::max(1.0, m_listView->rowHeight());

        if (viewH > 0) {
            const size_t firstRow = static_cast<size_t>(std::max(0.0, scrollY) / rowH);
            const size_t lastRow = static_cast<size_t>(std::max(0.0, scrollY + viewH) / rowH);
            m_state.prefetchVisibleBodies(firstRow, lastRow);
        }

        if (contentH > 0 && viewH > 0 && scrollY + viewH >= contentH - 220.0) {
            m_state.loadMoreMessages();
        }
    };

    m_bulkBar = addChild<cutefish::ui::Row>();
    m_bulkBar->setSpacing(6);
    m_bulkBar->setMargins({10, 6, 10, 8});
    m_bulkBar->setLayoutHints({.fillWidth = true});
    m_bulkBar->setVisible(false);

    m_bulkCountLabel = m_bulkBar->addChild<cutefish::ui::Label>();
    m_bulkCountLabel->setFontSize(12);
    m_bulkCountLabel->setLayoutHints({.fillWidth = true, .alignment = cutefish::ui::Alignment::Center});

    auto* bulkReadBtn = m_bulkBar->addChild<cutefish::ui::Button>("Read");
    bulkReadBtn->onClicked = [this]() {
        const auto ids = std::vector<int64_t>(m_checkedIds.begin(), m_checkedIds.end());
        for (int64_t id : ids) {
            for (const auto& m : m_state.messages()) {
                if (m.id == id) {
                    m_state.setMessageFlags(m.accountId, id, "is_read", true);
                    break;
                }
            }
        }
        m_checkedIds.clear();
        updateBulkBar();
    };

    auto* bulkStarBtn = m_bulkBar->addChild<cutefish::ui::Button>("Star");
    bulkStarBtn->onClicked = [this]() {
        const auto ids = std::vector<int64_t>(m_checkedIds.begin(), m_checkedIds.end());
        for (int64_t id : ids) {
            for (const auto& m : m_state.messages()) {
                if (m.id == id) {
                    m_state.setMessageFlags(m.accountId, id, "is_starred", true);
                    break;
                }
            }
        }
        m_checkedIds.clear();
        updateBulkBar();
    };

    auto* bulkArchiveBtn = m_bulkBar->addChild<cutefish::ui::Button>("Archive");
    bulkArchiveBtn->onClicked = [this]() {
        const auto ids = std::vector<int64_t>(m_checkedIds.begin(), m_checkedIds.end());
        for (int64_t id : ids) {
            m_state.archiveMessage(id);
        }
        m_checkedIds.clear();
        updateBulkBar();
    };

    auto* bulkDeleteBtn = m_bulkBar->addChild<cutefish::ui::Button>("Delete");
    bulkDeleteBtn->onClicked = [this]() {
        const auto ids = std::vector<int64_t>(m_checkedIds.begin(), m_checkedIds.end());
        for (int64_t id : ids) {
            for (const auto& m : m_state.messages()) {
                if (m.id == id) {
                    m_state.deleteMessage(m.accountId, id);
                    break;
                }
            }
        }
        m_checkedIds.clear();
        updateBulkBar();
    };
}

void ThreadListPane::updateBulkBar()
{
    const bool show = !m_checkedIds.empty();
    m_bulkBar->setVisible(show);
    if (show) {
        m_bulkCountLabel->setText(std::to_string(m_checkedIds.size()) + " selected");
    }
    requestLayout();
}

void ThreadListPane::setFolderTitle(const std::string&)
{
}

void ThreadListPane::toggleSearch()
{
    const bool show = !m_searchBox->isVisible();
    m_searchBox->setVisible(show);
    if (show) {
        m_searchField->setFocus();
    } else if (!m_searchField->text().empty()) {
        m_searchField->clear();
        m_state.searchMessages({}, false);
    }
    requestLayout();
}

bool ThreadListPane::toggleSelectionMode()
{
    m_selectionMode = !m_selectionMode;
    if (!m_selectionMode) {
        m_checkedIds.clear();
    }
    updateBulkBar();
    m_listView->reload();
    return m_selectionMode;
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
