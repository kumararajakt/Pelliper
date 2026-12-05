#pragma once

#include "core/AppState.h"

#include <ui/layout.h>
#include <ui/list_view.h>
#include <ui/menu.h>
#include <ui/view.h>
#include <ui/window.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

namespace pelliper::ui {

struct FolderTreeNode
{
    int64_t folderId = 0;
    int64_t accountId = 0;
    std::string label;
    std::string fullPath;
    std::string role;
    std::string collapseKey;
    int unreadCount = 0;
    int depth = 0;
    bool isSectionHeader = false;
    bool hasChildren = false;
    bool isCollapsed = false;
};

class FolderSidebar : public cutefish::ui::Column
{
public:
    explicit FolderSidebar(core::AppState& state);

    void reload();
    void setFolderMode(const std::string& mode);
    const std::string& folderMode() const { return m_folderMode; }
    int64_t selectedFolderId() const { return m_selectedFolderId; }
    const std::string& selectedRole() const { return m_selectedRole; }

    std::function<void(int64_t folderId, const std::string& role, const std::string& title)> onFolderSelected;

protected:
    void paint(cutefish::ui::Painter& painter) override;

private:
    void rebuildTree();
    void toggleCollapsed(const std::string& key);
    void showContextMenu(const FolderTreeNode& node, const cutefish::ui::PointF& windowPos);
    void showPromptDialog(const std::string& title,
                          const std::string& initialValue,
                          std::function<void(const std::string&)> onAccept);

    core::AppState& m_state;
    cutefish::ui::ListView* m_listView = nullptr;
    std::unique_ptr<cutefish::ui::Menu> m_contextMenu;
    std::unique_ptr<cutefish::ui::Window> m_promptWindow;
    std::vector<FolderTreeNode> m_nodes;
    std::unordered_set<std::string> m_collapsedKeys;
    int64_t m_selectedFolderId = 0;
    std::string m_selectedRole = "inbox";
    std::string m_folderMode = "unified";
    bool m_initialSelectionSent = false;
};

} // namespace pelliper::ui
