#pragma once

#include "core/AppState.h"
#include "core/SettingsStore.h"

#include <ui/layout.h>
#include <ui/list_view.h>

#include <cstdint>
#include <functional>

namespace pelliper::ui {

class ThreadListPane : public cutefish::ui::Column
{
public:
    ThreadListPane(core::AppState& state, core::SettingsStore& settings);

    void reload();
    int64_t selectedMessageId() const { return m_selectedMessageId; }

    std::function<void(int64_t accountId, int64_t messageId)> onMessageSelected;

protected:
    void paint(cutefish::ui::Painter& painter) override;

private:
    core::AppState& m_state;
    core::SettingsStore& m_settings;
    cutefish::ui::ListView* m_listView = nullptr;
    int64_t m_selectedMessageId = 0;
};

} // namespace pelliper::ui
