#pragma once

#include "core/AppState.h"

#include <ui/label.h>
#include <ui/text_field.h>
#include <ui/window.h>

#include <memory>

namespace pelliper::ui {

class AccountSetupDialog
{
public:
    AccountSetupDialog(core::AppState& state, cutefish::ui::Window* parent);

    void open();

private:
    core::AppState& m_state;
    cutefish::ui::Window* m_parent = nullptr;
    std::unique_ptr<cutefish::ui::Window> m_window;

    cutefish::ui::TextField* m_nameField = nullptr;
    cutefish::ui::TextField* m_emailField = nullptr;
    cutefish::ui::TextField* m_imapHostField = nullptr;
    cutefish::ui::TextField* m_imapPortField = nullptr;
    cutefish::ui::TextField* m_smtpHostField = nullptr;
    cutefish::ui::TextField* m_smtpPortField = nullptr;
    cutefish::ui::TextField* m_passwordField = nullptr;
    cutefish::ui::Label* m_statusLabel = nullptr;
};

} // namespace pelliper::ui
