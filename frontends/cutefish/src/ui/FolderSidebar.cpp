#include "ui/FolderSidebar.h"

#include <base/event_loop.h>
#include <ui/button.h>
#include <ui/color_id.h>
#include <ui/color_provider.h>
#include <ui/dialog_window.h>
#include <ui/icon.h>
#include <ui/label.h>
#include <ui/painter.h>
#include <ui/text_field.h>
#include <ui/window_header.h>

#include <algorithm>
#include <cctype>
#include <map>
#include <unordered_map>

namespace pelliper::ui {

namespace {

bool equalsIgnoreCase(std::string_view a, std::string_view b)
{
    if (a.size() != b.size()) {
        return false;
    }
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

bool startsWithIgnoreCase(std::string_view s, std::string_view prefix)
{
    return s.size() >= prefix.size() && equalsIgnoreCase(s.substr(0, prefix.size()), prefix);
}

bool isGmailContainer(std::string_view fp)
{
    return equalsIgnoreCase(fp, "[Gmail]") || equalsIgnoreCase(fp, "[Google Mail]");
}

std::string effectiveGmailPath(const std::string& fp)
{
    if (startsWithIgnoreCase(fp, "[Gmail]/")) {
        return fp.substr(8);
    }
    if (startsWithIgnoreCase(fp, "[Google Mail]/")) {
        return fp.substr(14);
    }
    return fp;
}

bool lessIgnoreCase(const std::string& a, const std::string& b)
{
    const size_t n = std::min(a.size(), b.size());
    for (size_t i = 0; i < n; ++i) {
        const unsigned char ca = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(a[i])));
        const unsigned char cb = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(b[i])));
        if (ca != cb) {
            return ca < cb;
        }
    }
    return a.size() < b.size();
}

void registerFolderGlyphs()
{
    static bool registered = false;
    if (registered) {
        return;
    }
    registered = true;

    using cutefish::ui::Icon;
    Icon::registerGlyph(
        "f-inbox",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M2.5 3h11l1.5 6.2V13a1 1 0 0 1-1 1H2a1 1 0 0 1-1-1V9.2L2.5 3zm1 1.2L2.3 9h3.4l.8 1.5h3l.8-1.5h3.4l-1.2-4.8h-9z"/></svg>)");
    Icon::registerGlyph(
        "f-starred",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M8 1.6l1.95 4 4.4.64-3.18 3.1.75 4.38L8 11.65l-3.92 2.07.75-4.38L1.65 6.24l4.4-.64L8 1.6z"/></svg>)");
    Icon::registerGlyph(
        "f-drafts",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M3 2.5A1.5 1.5 0 0 1 4.5 1h5l3.5 3.5v9A1.5 1.5 0 0 1 11.5 15h-7A1.5 1.5 0 0 1 3 13.5v-11zm6 .2V5h2.3L9 2.7zM5 8h6v1.2H5V8zm0 2.5h4.5v1.2H5v-1.2z"/></svg>)");
    Icon::registerGlyph(
        "f-sent",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M14.5 2L1.5 7.4l4.6 2 1.8 4.6L14.5 2zM6.8 8.7l4.8-4.2-3.7 5.7-.6 1.6-1-2.5.5-.6z"/></svg>)");
    Icon::registerGlyph(
        "f-archive",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M2 3h12v3H2V3zm1 4h10v6a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V7zm3 2.5h4v1.2H6V9.5z"/></svg>)");
    Icon::registerGlyph(
        "f-spam",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M5.2 2h5.6L14 5.2v5.6L10.8 14H5.2L2 10.8V5.2L5.2 2zm2.2 3v4.5h1.2V5H7.4zm0 5.6V12h1.2v-1.4H7.4z"/></svg>)");
    Icon::registerGlyph(
        "f-trash",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M6 2h4l.6 1H13v1.2H3V3h2.4L6 2zm-2 3.2h8v8.3a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V5.2z"/></svg>)");
    Icon::registerGlyph(
        "f-folder",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M2 3.5A1.5 1.5 0 0 1 3.5 2h3l1.3 1.5H12.5A1.5 1.5 0 0 1 14 5v7.5a1.5 1.5 0 0 1-1.5 1.5h-9A1.5 1.5 0 0 1 2 12.5v-9z"/></svg>)");
}

const char* glyphForRole(std::string_view role)
{
    if (role == "inbox") return "f-inbox";
    if (role == "important" || role == "starred") return "f-starred";
    if (role == "drafts") return "f-drafts";
    if (role == "sent") return "f-sent";
    if (role == "archive") return "f-archive";
    if (role == "spam") return "f-spam";
    if (role == "trash") return "f-trash";
    return "f-folder";
}

int rolePriority(std::string_view role)
{
    if (role == "inbox") return 0;
    if (role == "important" || role == "starred") return 1;
    if (role == "drafts") return 2;
    if (role == "sent") return 3;
    if (role == "archive") return 4;
    if (role == "spam") return 5;
    if (role == "trash") return 6;
    return 100;
}

std::vector<std::string> splitPath(const std::string& path, const std::string& delim)
{
    std::vector<std::string> parts;
    if (path.empty()) {
        return parts;
    }
    const std::string d = delim.empty() ? "/" : delim;
    size_t pos = 0;
    while (pos < path.size()) {
        const size_t next = path.find(d, pos);
        if (next == std::string::npos) {
            if (pos < path.size()) {
                parts.push_back(path.substr(pos));
            }
            break;
        }
        if (next > pos) {
            parts.push_back(path.substr(pos, next - pos));
        }
        pos = next + d.size();
    }
    return parts;
}

class FolderRowView : public cutefish::ui::Row
{
public:
    FolderRowView()
    {
        setSpacing(6);
        setMargins({10, 5, 12, 5});

        m_arrowLabel = addChild<cutefish::ui::Label>();
        m_arrowLabel->setFontSize(11);
        m_arrowLabel->setLayoutHints({.alignment = cutefish::ui::Alignment::Center, .preferredWidth = 12});

        m_iconView = addChild<cutefish::ui::Icon>("f-folder", 14);
        m_iconView->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

        m_nameLabel = addChild<cutefish::ui::Label>();
        m_nameLabel->setElide(cutefish::ui::Label::Elide::Right);
        m_nameLabel->setLayoutHints({.fillWidth = true, .alignment = cutefish::ui::Alignment::Center});

        m_unreadLabel = addChild<cutefish::ui::Label>();
        m_unreadLabel->setFontSize(12);
        m_unreadLabel->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    }

    void bind(const FolderTreeNode& node, bool selected)
    {
        m_selected = selected && !node.isSectionHeader;
        const double leftPad = 10.0 + node.depth * 14.0;
        setMargins({leftPad, 5, 12, 5});

        if (node.hasChildren) {
            m_arrowLabel->setVisible(true);
            m_arrowLabel->setText(node.isCollapsed ? "▸" : "▾");
        } else {
            m_arrowLabel->setVisible(!node.isSectionHeader);
            m_arrowLabel->setText({});
        }

        m_nameLabel->setText(node.label);
        if (node.isSectionHeader) {
            m_iconView->setVisible(false);
            m_nameLabel->setFontSize(12);
            m_nameLabel->setWeight(600);
        } else {
            m_iconView->setVisible(true);
            m_iconView->setIconName(glyphForRole(node.role));
            m_nameLabel->setFontSize(13);
            m_nameLabel->setWeight(node.unreadCount > 0 ? 600 : 400);
        }

        m_unreadLabel->setVisible(!node.isSectionHeader && node.unreadCount > 0);
        if (!node.isSectionHeader && node.unreadCount > 0) {
            m_unreadLabel->setText(std::to_string(node.unreadCount));
        }

        if (m_selected) {
            m_arrowLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText));
            m_iconView->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText));
            m_nameLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText));
            m_unreadLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText));
        } else if (node.isSectionHeader) {
            m_arrowLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
            m_nameLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
            m_unreadLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
        } else {
            m_arrowLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
            m_iconView->setColor(cutefish::ui::ColorRecipe(
                node.role == "inbox" ? cutefish::ui::ColorId::Highlight : cutefish::ui::ColorId::DisabledText));
            m_nameLabel->setColor(std::nullopt);
            m_unreadLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
        }
        requestPaint();
    }

    bool acceptsPointer() const override { return true; }
    std::function<void()> onActivated;
    std::function<void(cutefish::ui::PointF windowPos)> onContextMenu;

protected:
    void paint(cutefish::ui::Painter& painter) override
    {
        if (m_selected) {
            const auto& colors = cutefish::ui::ColorProvider::current();
            const cutefish::ui::RectF r = localRect();
            painter.drawRoundedRect({4, 2, r.width - 8, r.height - 4}, {.radius = 6},
                                    colors.get(cutefish::ui::ColorId::Highlight));
        }
        cutefish::ui::Row::paint(painter);
    }

    void pointerPress(const cutefish::ui::PointerEvent& event) override
    {
        if (event.button == cutefish::ui::MouseButton::Right) {
            if (onContextMenu) {
                onContextMenu(mapToWindow(event.position));
            }
            return;
        }
        if (onActivated) {
            onActivated();
        }
    }

private:
    cutefish::ui::Label* m_arrowLabel = nullptr;
    cutefish::ui::Icon* m_iconView = nullptr;
    cutefish::ui::Label* m_nameLabel = nullptr;
    cutefish::ui::Label* m_unreadLabel = nullptr;
    bool m_selected = false;
};

} // namespace

FolderSidebar::FolderSidebar(core::AppState& state)
    : m_state(state)
{
    registerFolderGlyphs();
    m_listView = addChild<cutefish::ui::ListView>();
    m_listView->setRowHeight(32);
    m_listView->setMargins({0, 6, 0, 8});
    m_listView->setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_listView->createItem = []() {
        return std::make_unique<FolderRowView>();
    };

    m_listView->bindItem = [this](cutefish::ui::View* view, size_t row) {
        if (row >= m_nodes.size()) {
            return;
        }
        auto* item = static_cast<FolderRowView*>(view);
        const FolderTreeNode& node = m_nodes[row];
        const bool selected = !node.isSectionHeader && (
            (node.folderId > 0 && node.folderId == m_selectedFolderId) ||
            (node.folderId == 0 && !node.role.empty() && node.role == m_selectedRole && m_selectedFolderId == 0));

        item->bind(node, selected);
        item->onActivated = [this, node]() {
            const FolderTreeNode activated = node;
            if (auto* loop = cutefish::base::EventLoop::current()) {
                loop->post([this, activated]() {
                    if (activated.hasChildren && !activated.collapseKey.empty()) {
                        toggleCollapsed(activated.collapseKey);
                        if (activated.isSectionHeader) {
                            return;
                        }
                    }
                    if (activated.isSectionHeader) {
                        return;
                    }
                    m_selectedFolderId = activated.folderId;
                    m_selectedRole = activated.role;
                    m_listView->reload();
                    if (onFolderSelected) {
                        onFolderSelected(activated.folderId, activated.role, activated.label);
                    }
                });
            }
        };
        item->onContextMenu = [this, node](cutefish::ui::PointF windowPos) {
            showContextMenu(node, windowPos);
        };
    };
}

void FolderSidebar::showPromptDialog(const std::string& title,
                                     const std::string& initialValue,
                                     std::function<void(const std::string&)> onAccept)
{
    m_promptWindow = std::make_unique<cutefish::ui::Window>();
    m_promptWindow->setTitle(title);
    m_promptWindow->resize({360, 150});
    m_promptWindow->setMinimumSize({320, 140});
    if (window()) {
        m_promptWindow->setTransientParent(window(), true);
    }
    auto closePrompt = [this]() {
        if (auto* loop = cutefish::base::EventLoop::current()) {
            loop->post([this]() { m_promptWindow.reset(); });
        } else {
            m_promptWindow.reset();
        }
    };
    m_promptWindow->onCloseRequested = closePrompt;

    auto root = std::make_unique<cutefish::ui::Column>();
    auto* rootPtr = root.get();

    auto* header = rootPtr->addChild<cutefish::ui::WindowHeader>(40);
    header->setCloseOnly(true);
    header->setLayoutHints({.fillWidth = true});
    auto* headerContent = header->setContent<cutefish::ui::Row>();
    headerContent->setMargins({8, 0, 12, 0});
    auto* titleLbl = headerContent->addChild<cutefish::ui::Label>(title);
    titleLbl->setWeight(600);
    titleLbl->setMovesWindow(true);
    titleLbl->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

    auto* body = rootPtr->addChild<cutefish::ui::Column>();
    body->setSpacing(12);
    body->setMargins({16, 12, 16, 14});
    body->setLayoutHints({.fillWidth = true, .fillHeight = true});

    auto* field = body->addChild<cutefish::ui::TextField>(initialValue);
    field->setPlaceholder("Folder path");
    field->setLayoutHints({.fillWidth = true});

    auto* btnRow = body->addChild<cutefish::ui::Row>();
    btnRow->setSpacing(8);
    btnRow->setLayoutHints({.fillWidth = true});
    btnRow->addStretch(1);

    auto* cancelBtn = btnRow->addChild<cutefish::ui::Button>("Cancel");
    cancelBtn->onClicked = closePrompt;

    auto* okBtn = btnRow->addChild<cutefish::ui::DialogButton>("OK", true);
    auto accept = [field, onAccept = std::move(onAccept), closePrompt]() {
        if (onAccept && !field->text().empty()) {
            onAccept(field->text());
        }
        closePrompt();
    };
    okBtn->onClicked = accept;
    field->onAccepted = accept;

    m_promptWindow->setContentView(std::move(root));
    m_promptWindow->show();
}

void FolderSidebar::showContextMenu(const FolderTreeNode& node, const cutefish::ui::PointF& windowPos)
{
    if (!window()) {
        return;
    }

    m_contextMenu = std::make_unique<cutefish::ui::Menu>();
    bool hasItems = false;

    if (node.folderId > 0) {
        m_contextMenu->addItem("Mark Folder as Read", [this, id = node.folderId]() {
            m_state.markFolderAsRead(id);
        });
        hasItems = true;
    }

    int64_t targetAccountId = node.accountId;
    if (targetAccountId <= 0 && !m_state.accounts().empty()) {
        targetAccountId = m_state.accounts().front().id;
    }
    if (targetAccountId > 0) {
        m_contextMenu->addItem("New Folder…", [this, targetAccountId]() {
            showPromptDialog("New Folder", {}, [this, targetAccountId](const std::string& path) {
                m_state.createFolder(targetAccountId, path);
            });
        });
        hasItems = true;
    }

    if (node.folderId > 0 && (node.role == "custom" || node.role.empty())) {
        m_contextMenu->addItem("Rename Folder…", [this, id = node.folderId, path = node.fullPath]() {
            showPromptDialog("Rename Folder", path, [this, id](const std::string& newPath) {
                m_state.renameFolder(id, newPath);
            });
        });
        m_contextMenu->addItem("Delete Folder", [this, id = node.folderId]() {
            m_state.deleteFolder(id);
        });
        hasItems = true;
    }

    if (node.folderId > 0 && (node.role == "trash" || node.role == "spam")) {
        m_contextMenu->addSeparator();
        m_contextMenu->addItem(node.role == "trash" ? "Empty Trash" : "Empty Spam",
                               [this, id = node.folderId]() {
                                   m_state.emptyFolder(id);
                               });
        hasItems = true;
    }

    if (hasItems) {
        m_contextMenu->popupAt(window(), windowPos);
    }
}

void FolderSidebar::toggleCollapsed(const std::string& key)
{
    if (m_collapsedKeys.contains(key)) {
        m_collapsedKeys.erase(key);
    } else {
        m_collapsedKeys.insert(key);
    }
    rebuildTree();
    m_listView->setRowCount(m_nodes.size());
    m_listView->reload();
}

void FolderSidebar::setFolderMode(const std::string& mode)
{
    if (m_folderMode == mode) {
        return;
    }
    m_folderMode = mode;
    rebuildTree();
    m_listView->setRowCount(m_nodes.size());
    m_listView->reload();
}

void FolderSidebar::rebuildTree()
{
    m_nodes.clear();
    const auto& folders = m_state.folders();
    if (folders.empty()) {
        return;
    }

    if (m_folderMode == "unified") {
        // 1. Unified special folders (no "Unified" header row)
        static const std::vector<std::pair<std::string, std::string>> kSpecialOrder = {
            {"inbox", "Inbox"},
            {"important", "Starred"},
            {"drafts", "Drafts"},
            {"sent", "Sent"},
            {"archive", "Archive"},
            {"spam", "Spam"},
            {"trash", "Trash"},
        };

        std::map<std::string, int> unifiedUnread;
        for (const auto& f : folders) {
            unifiedUnread[f.role] += f.unreadCount;
        }

        for (const auto& [role, label] : kSpecialOrder) {
            m_nodes.push_back(FolderTreeNode{
                .folderId = 0,
                .label = label,
                .role = role,
                .unreadCount = unifiedUnread[role],
                .depth = 0,
            });
        }
    }

    // 2. Per-account folders in hierarchical tree (custom folders in unified, all folders in "all" mode)
    std::map<int64_t, std::string> accountEmails;
    std::map<int64_t, std::vector<const core::FolderInfo*>> listByAccount;
    for (const auto& f : folders) {
        accountEmails[f.accountId] = f.accountEmail;
        if (isGmailContainer(f.fullPath)) {
            continue;
        }
        if (m_folderMode == "all" || f.role == "custom" || f.role.empty()) {
            listByAccount[f.accountId].push_back(&f);
        }
    }

    for (const auto& [accountId, customList] : listByAccount) {
        if (customList.empty()) {
            continue;
        }
        const std::string accKey = "acc:" + std::to_string(accountId);
        const bool accCollapsed = m_collapsedKeys.contains(accKey);
        const std::string accLabel = accountEmails[accountId].empty()
                                         ? ("Account " + std::to_string(accountId))
                                         : accountEmails[accountId];

        m_nodes.push_back(FolderTreeNode{
            .accountId = accountId,
            .label = accLabel,
            .collapseKey = accKey,
            .isSectionHeader = true,
            .hasChildren = true,
            .isCollapsed = accCollapsed,
        });

        if (accCollapsed) {
            continue;
        }

        // Sort folders by Thunderbird/Apple Mail role priority, keeping parent/child hierarchy intact
        std::unordered_map<std::string, int> rootPriority;
        for (const auto* f : customList) {
            const std::string eff = effectiveGmailPath(f->fullPath);
            const auto parts = splitPath(eff, f->delimiter);
            if (parts.size() == 1) {
                rootPriority[eff] = rolePriority(f->role);
            }
        }

        auto sorted = customList;
        std::sort(sorted.begin(), sorted.end(), [&](const core::FolderInfo* a, const core::FolderInfo* b) {
            const std::string effA = effectiveGmailPath(a->fullPath);
            const std::string effB = effectiveGmailPath(b->fullPath);
            const auto partsA = splitPath(effA, a->delimiter);
            const auto partsB = splitPath(effB, b->delimiter);
            const std::string rootA = partsA.empty() ? effA : partsA.front();
            const std::string rootB = partsB.empty() ? effB : partsB.front();
            const int prioA = rootPriority.contains(rootA) ? rootPriority[rootA] : rolePriority(a->role);
            const int prioB = rootPriority.contains(rootB) ? rootPriority[rootB] : rolePriority(b->role);
            if (prioA != prioB) {
                return prioA < prioB;
            }
            return lessIgnoreCase(effA, effB);
        });

        std::unordered_set<std::string> presentPaths;
        for (const auto* f : sorted) {
            presentPaths.insert(effectiveGmailPath(f->fullPath));
        }

        for (size_t i = 0; i < sorted.size(); ++i) {
            const auto* f = sorted[i];
            const std::string effPath = effectiveGmailPath(f->fullPath);
            const auto parts = splitPath(effPath, f->delimiter);
            int depth = 0;
            std::string ancestorCheck;
            for (size_t p = 0; p + 1 < parts.size(); ++p) {
                ancestorCheck += (p > 0 ? f->delimiter : "") + parts[p];
                if (presentPaths.contains(ancestorCheck)) {
                    ++depth;
                }
            }
            const std::string prefix = effPath + f->delimiter;

            bool hasChild = false;
            if (i + 1 < sorted.size() && startsWithIgnoreCase(effectiveGmailPath(sorted[i + 1]->fullPath), prefix)) {
                hasChild = true;
            }

            // Skip if any ancestor path is collapsed
            bool ancestorCollapsed = false;
            std::string ancestor;
            for (size_t p = 0; p + 1 < parts.size(); ++p) {
                ancestor += (p > 0 ? f->delimiter : "") + parts[p];
                if (m_collapsedKeys.contains("folder:" + std::to_string(accountId) + ":" + ancestor)) {
                    ancestorCollapsed = true;
                    break;
                }
            }
            if (ancestorCollapsed) {
                continue;
            }

            const std::string folderKey = "folder:" + std::to_string(accountId) + ":" + effPath;
            m_nodes.push_back(FolderTreeNode{
                .folderId = f->id,
                .accountId = f->accountId,
                .label = parts.empty() ? (f->name.empty() ? f->fullPath : f->name) : parts.back(),
                .fullPath = f->fullPath,
                .role = f->role,
                .collapseKey = hasChild ? folderKey : std::string{},
                .unreadCount = f->unreadCount,
                .depth = depth,
                .isSectionHeader = false,
                .hasChildren = hasChild,
                .isCollapsed = m_collapsedKeys.contains(folderKey),
            });
        }
    }
}

void FolderSidebar::reload()
{
    rebuildTree();
    m_listView->setRowCount(m_nodes.size());
    m_listView->reload();

    if (!m_initialSelectionSent && !m_nodes.empty()) {
        m_initialSelectionSent = true;
        m_selectedFolderId = 0;
        m_selectedRole = "inbox";
        if (onFolderSelected) {
            onFolderSelected(0, "inbox", "Inbox");
        }
    }
}

void FolderSidebar::paint(cutefish::ui::Painter& painter)
{
    const auto& colors = cutefish::ui::ColorProvider::current();
    const cutefish::ui::RectF r = localRect();
    painter.fillRect(r, colors.get(cutefish::ui::ColorId::SecondBackground));
    cutefish::ui::Column::paint(painter);
    painter.fillRect({r.width - 1, 0, 1, r.height}, colors.get(cutefish::ui::ColorId::Separator));
}

} // namespace pelliper::ui
