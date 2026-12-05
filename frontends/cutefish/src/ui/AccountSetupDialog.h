#pragma once

#include "core/AppState.h"

#include <ui/button.h>
#include <ui/combo_box.h>
#include <ui/dialog_window.h>
#include <ui/label.h>
#include <ui/layout.h>
#include <ui/text_field.h>
#include <ui/window.h>

#include <memory>
#include <string>

namespace pelliper::ui {

class AccountSetupDialog
{
public:
    AccountSetupDialog(core::AppState& state, cutefish::ui::Window* parent);

    void open();

private:
    void ensureWindow();
    void closeWindow();
    void resetWizard();
    void updateStepUi();
    bool isValidEmail(const std::string& email) const;
    void runAutoconfig();
    void beginOAuth();
    void submitPasswordAccount();

    core::AppState& m_state;
    cutefish::ui::Window* m_parent = nullptr;
    std::unique_ptr<cutefish::ui::Window> m_window;

    int m_step = 1; // 1=Email, 2=ManualServer, 3=Auth, 4=Verifying
    bool m_busy = false;
    bool m_autoconfigFound = false;
    std::string m_authType = "password";
    std::string m_oauthProvider;
    std::string m_oauthUrl;

    cutefish::ui::Label* m_titleLabel = nullptr;
    cutefish::ui::Label* m_errorLabel = nullptr;

    // Step 1: Email
    cutefish::ui::Column* m_step1Box = nullptr;
    cutefish::ui::TextField* m_emailField = nullptr;

    // Busy / Step 4
    cutefish::ui::Column* m_busyBox = nullptr;
    cutefish::ui::Label* m_busyLabel = nullptr;

    // Step 2: Manual Server Settings
    cutefish::ui::Column* m_step2Box = nullptr;
    cutefish::ui::TextField* m_imapHostField = nullptr;
    cutefish::ui::TextField* m_imapPortField = nullptr;
    cutefish::ui::TextField* m_smtpHostField = nullptr;
    cutefish::ui::TextField* m_smtpPortField = nullptr;
    cutefish::ui::ComboBox* m_authCombo = nullptr;

    // Step 3: Authentication
    cutefish::ui::Column* m_step3Box = nullptr;
    cutefish::ui::Label* m_authPromptLabel = nullptr;
    cutefish::ui::TextField* m_passwordField = nullptr;
    cutefish::ui::Row* m_oauthRow = nullptr;
    cutefish::ui::TextField* m_oauthUrlField = nullptr;
    cutefish::ui::Button* m_openBrowserBtn = nullptr;
    cutefish::ui::Button* m_copyLinkBtn = nullptr;
    cutefish::ui::Button* m_editServerBtn = nullptr;

    // Footer buttons
    cutefish::ui::Button* m_cancelBtn = nullptr;
    cutefish::ui::Button* m_backBtn = nullptr;
    cutefish::ui::DialogButton* m_nextBtn = nullptr;
};

} // namespace pelliper::ui
