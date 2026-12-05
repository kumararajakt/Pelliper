#pragma once

#include "core/AppState.h"

#include <ui/layout.h>
#include <ui/list_view.h>
#include <ui/view.h>

#include <cstdint>
#include <functional>

namespace pelliper::ui {

class FolderSidebar : public cutefish::ui::Column
{
public:
    explicit FolderSidebar(core::AppState& state);

    void reload();
    int64_t selectedFolderId() const { return m_selectedFolderId; }

    std::function<void(int64_t folderId)> onFolderSelected;

protected:
    void paint(cutefish::ui::Painter& painter) override;

private:
    core::AppState& m_state;
    cutefish::ui::ListView* m_listView = nullptr;
    int64_t m_selectedFolderId = 0;
};

} // namespace pelliper::ui
