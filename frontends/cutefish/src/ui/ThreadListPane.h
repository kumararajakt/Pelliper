#pragma once

#include "core/AppState.h"
#include "core/SettingsStore.h"

#include <ui/button.h>
#include <ui/label.h>
#include <ui/layout.h>
#include <ui/list_view.h>
#include <ui/search_field.h>

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_set>

namespace pelliper::ui {

class ThreadListPane : public cutefish::ui::Column
{
public:
    ThreadListPane(core::AppState& state, core::SettingsStore& settings);

    void reload();
    void setFolderTitle(const std::string& title);
    void toggleSearch();
    int64_t selectedMessageId() const { return m_selectedMessageId; }

    std::function<void(int64_t accountId, int64_t messageId)> onMessageSelected;

protected:
    void paint(cutefish::ui::Painter& painter) override;

private:
    void updateBulkBar();

    core::AppState& m_state;
    core::SettingsStore& m_settings;
    cutefish::ui::Label* m_titleLabel = nullptr;
    cutefish::ui::Button* m_selectBtn = nullptr;
    cutefish::ui::SearchField* m_searchField = nullptr;
    cutefish::ui::ListView* m_listView = nullptr;
    cutefish::ui::Row* m_bulkBar = nullptr;
    cutefish::ui::Label* m_bulkCountLabel = nullptr;
    int64_t m_selectedMessageId = 0;
    bool m_selectionMode = false;
    std::unordered_set<int64_t> m_checkedIds;
};

} // namespace pelliper::ui
