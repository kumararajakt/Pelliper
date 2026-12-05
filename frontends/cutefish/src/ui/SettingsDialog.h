#pragma once

#include "core/AppState.h"
#include "core/SettingsStore.h"

#include <ui/layout.h>
#include <ui/switch.h>
#include <ui/window.h>

#include <functional>
#include <memory>

namespace pelliper::ui {

class SettingsDialog
{
public:
    SettingsDialog(core::AppState& state,
                   core::SettingsStore& settings,
                   cutefish::ui::Window* parent);

    void open();

    std::function<void()> onAddAccountRequested;
    std::function<void()> onSettingsChanged;

private:
    void rebuildAccounts();

    core::AppState& m_state;
    core::SettingsStore& m_settings;
    cutefish::ui::Window* m_parent = nullptr;
    std::unique_ptr<cutefish::ui::Window> m_window;
    cutefish::ui::Switch* m_previewSwitch = nullptr;
    cutefish::ui::Switch* m_remoteImgSwitch = nullptr;
    cutefish::ui::Column* m_accountsBox = nullptr;
};

} // namespace pelliper::ui
