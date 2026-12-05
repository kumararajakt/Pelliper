#include "ui/ThreadListPane.h"

#include <base/event_loop.h>
#include <base/hash.h>
#include <base/process.h>
#include <ui/check_box.h>
#include <ui/color_id.h>
#include <ui/color_provider.h>
#include <ui/image.h>
#include <ui/label.h>
#include <ui/painter.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <unordered_map>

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

class AvatarView : public cutefish::ui::View
{
public:
    AvatarView()
    {
        m_label = addChild<cutefish::ui::Label>();
        m_label->setFontSize(13);
        m_label->setWeight(600);
        m_label->setTextAlignment(cutefish::ui::Label::TextAlignment::Center);
        m_label->setVerticallyCentered(true);
        m_label->setColor(cutefish::ui::ColorRecipe(cutefish::ui::Color::fromArgb(0xFFFFFFFF)));
    }

    void setSender(const std::string& name, const std::string& email)
    {
        m_label->setText(extractInitials(name));
        m_bgColor = colorFromName(name);
        m_image = cutefish::ui::Image();
        m_label->setVisible(true);

        const std::string normEmail = normalizeEmail(email);
        if (!normEmail.empty()) {
            m_currentEmail = normEmail;
            auto& cache = imageCache();
            if (auto it = cache.find(normEmail); it != cache.end()) {
                m_image = it->second;
                m_label->setVisible(false);
            } else if (!missSet().contains(normEmail)) {
                fetchGravatar(normEmail);
            }
        }
        requestPaint();
    }

    cutefish::ui::SizeF sizeHint() const override { return {36.0, 36.0}; }

protected:
    void layout() override
    {
        m_label->setGeometry(localRect());
    }

    void paint(cutefish::ui::Painter& painter) override
    {
        if (!m_image.isNull()) {
            painter.save();
            painter.clipRoundedRect(localRect(), 18.0);
            painter.drawImage(m_image, localRect());
            painter.restore();
            return;
        }
        painter.fillEllipse(localRect(), m_bgColor);
        cutefish::ui::View::paint(painter);
    }

private:
    static std::unordered_map<std::string, cutefish::ui::Image>& imageCache()
    {
        static std::unordered_map<std::string, cutefish::ui::Image> s_cache;
        return s_cache;
    }

    static std::unordered_set<std::string>& missSet()
    {
        static std::unordered_set<std::string> s_misses;
        return s_misses;
    }

    static std::unordered_map<std::string, std::vector<AvatarView*>>& pendingWaiters()
    {
        static std::unordered_map<std::string, std::vector<AvatarView*>> s_waiters;
        return s_waiters;
    }

    static std::vector<std::unique_ptr<cutefish::base::Process>>& activeDownloads()
    {
        static std::vector<std::unique_ptr<cutefish::base::Process>> s_procs;
        return s_procs;
    }

    static std::string normalizeEmail(const std::string& raw)
    {
        std::string out;
        for (unsigned char ch : raw) {
            if (!std::isspace(ch)) {
                out.push_back(static_cast<char>(std::tolower(ch)));
            }
        }
        return out;
    }

    void fetchGravatar(const std::string& normEmail)
    {
        auto& waiters = pendingWaiters();
        auto& list = waiters[normEmail];
        const bool alreadyFetching = !list.empty();
        list.push_back(this);
        if (alreadyFetching) {
            return;
        }

        const std::string hash = cutefish::base::CryptographicHash::hashHex(
            normEmail, cutefish::base::CryptographicHash::Algorithm::Sha256);

        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path cacheDir = "/tmp/pelliper-avatar-cache";
        fs::create_directories(cacheDir, ec);
        const std::string cachePath = (cacheDir / hash).string();

        if (fs::exists(cachePath, ec)) {
            auto img = cutefish::ui::Image::fromFile(cachePath);
            if (!img.isNull()) {
                imageCache()[normEmail] = img;
                for (AvatarView* v : waiters[normEmail]) {
                    if (v->m_currentEmail == normEmail) {
                        v->m_image = img;
                        v->m_label->setVisible(false);
                        v->requestPaint();
                    }
                }
                waiters.erase(normEmail);
                return;
            }
        }

        const std::string url = "https://www.gravatar.com/avatar/" + hash + "?d=404&s=72";
        auto proc = std::make_unique<cutefish::base::Process>();
        proc->onFinished = [normEmail, cachePath](int exitCode, bool crashed) {
            auto& w = pendingWaiters();
            auto listCopy = std::move(w[normEmail]);
            w.erase(normEmail);

            if (crashed || exitCode != 0) {
                missSet().insert(normEmail);
                return;
            }
            auto img = cutefish::ui::Image::fromFile(cachePath);
            if (img.isNull()) {
                missSet().insert(normEmail);
                return;
            }
            imageCache()[normEmail] = img;
            for (AvatarView* v : listCopy) {
                if (v->m_currentEmail == normEmail) {
                    v->m_image = img;
                    v->m_label->setVisible(false);
                    v->requestPaint();
                }
            }
        };
        if (proc->start("curl", {"-fsSL", "--max-time", "5", "-o", cachePath, url})) {
            activeDownloads().push_back(std::move(proc));
        } else {
            waiters.erase(normEmail);
        }
    }

public:
    ~AvatarView() override
    {
        if (!m_currentEmail.empty()) {
            auto& waiters = pendingWaiters();
            if (auto it = waiters.find(m_currentEmail); it != waiters.end()) {
                std::erase(it->second, this);
            }
        }
    }

private:
    static std::string extractInitials(const std::string& raw)
    {
        std::string cleaned;
        for (unsigned char ch : raw) {
            if (ch != '"' && ch != '<' && ch != '>') {
                cleaned.push_back(static_cast<char>(ch));
            }
        }
        std::vector<std::string> parts;
        size_t pos = 0;
        while (pos < cleaned.size()) {
            while (pos < cleaned.size() && std::isspace(static_cast<unsigned char>(cleaned[pos]))) {
                ++pos;
            }
            const size_t start = pos;
            while (pos < cleaned.size() && !std::isspace(static_cast<unsigned char>(cleaned[pos]))) {
                ++pos;
            }
            if (pos > start) {
                parts.push_back(cleaned.substr(start, pos - start));
            }
        }
        if (parts.empty()) {
            return "?";
        }
        std::string out;
        out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(parts[0][0]))));
        if (parts.size() >= 2) {
            out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(parts[1][0]))));
        }
        return out;
    }

    static cutefish::ui::Color colorFromName(const std::string& s)
    {
        int32_t hash = 0;
        for (unsigned char ch : s) {
            hash = static_cast<int32_t>((static_cast<uint32_t>(hash) << 5) - static_cast<uint32_t>(hash) + ch);
        }
        const double hue = static_cast<double>(std::abs(hash) % 360) / 60.0;
        constexpr double sat = 0.55;
        constexpr double light = 0.42;
        const double c = (1.0 - std::abs(2.0 * light - 1.0)) * sat;
        const double x = c * (1.0 - std::abs(std::fmod(hue, 2.0) - 1.0));
        const double m = light - c / 2.0;
        double r = 0, g = 0, b = 0;
        if (hue < 1.0) { r = c; g = x; }
        else if (hue < 2.0) { r = x; g = c; }
        else if (hue < 3.0) { g = c; b = x; }
        else if (hue < 4.0) { g = x; b = c; }
        else if (hue < 5.0) { r = x; b = c; }
        else { r = c; b = x; }
        const uint32_t ri = static_cast<uint32_t>(std::round((r + m) * 255.0));
        const uint32_t gi = static_cast<uint32_t>(std::round((g + m) * 255.0));
        const uint32_t bi = static_cast<uint32_t>(std::round((b + m) * 255.0));
        return cutefish::ui::Color::fromArgb(0xFF000000u | (ri << 16) | (gi << 8) | bi);
    }

    cutefish::ui::Label* m_label = nullptr;
    cutefish::ui::Color m_bgColor = cutefish::ui::Color::fromArgb(0xFF5A78A0);
    cutefish::ui::Image m_image;
    std::string m_currentEmail;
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
    auto* topBar = addChild<cutefish::ui::Column>();
    topBar->setSpacing(8);
    topBar->setMargins({12, 10, 12, 8});
    topBar->setLayoutHints({.fillWidth = true});

    auto* titleRow = topBar->addChild<cutefish::ui::Row>();
    titleRow->setSpacing(8);
    titleRow->setLayoutHints({.fillWidth = true});

    m_titleLabel = titleRow->addChild<cutefish::ui::Label>("Inbox");
    m_titleLabel->setFontSize(16);
    m_titleLabel->setWeight(700);
    m_titleLabel->setLayoutHints({.fillWidth = true, .alignment = cutefish::ui::Alignment::Center});

    m_selectBtn = titleRow->addChild<cutefish::ui::Button>("Select");
    m_selectBtn->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    m_selectBtn->onClicked = [this]() {
        m_selectionMode = !m_selectionMode;
        if (!m_selectionMode) {
            m_checkedIds.clear();
        }
        m_selectBtn->setText(m_selectionMode ? "Done" : "Select");
        updateBulkBar();
        m_listView->reload();
    };

    m_searchField = topBar->addChild<cutefish::ui::SearchField>("Search mail…");
    m_searchField->setVisible(false);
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

void ThreadListPane::setFolderTitle(const std::string& title)
{
    m_titleLabel->setText(title.empty() ? "Inbox" : title);
}

void ThreadListPane::toggleSearch()
{
    const bool show = !m_searchField->isVisible();
    m_searchField->setVisible(show);
    if (show) {
        m_searchField->setFocus();
    } else if (!m_searchField->text().empty()) {
        m_searchField->clear();
        m_state.searchMessages({}, false);
    }
    requestLayout();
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
