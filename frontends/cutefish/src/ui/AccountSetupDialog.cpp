#include "ui/AccountSetupDialog.h"

#include <base/event_loop.h>
#include <base/process.h>
#include <ui/color_id.h>
#include <ui/window_header.h>

#include <cctype>
#include <cstdlib>
#include <iostream>

namespace pelliper::ui {

namespace {

void openExternalUrl(const std::string& url)
{
    if (url.empty()) {
        return;
    }
    const pid_t pid = cutefish::base::Process::startDetached("xdg-open", {url});
    if (pid <= 0) {
        cutefish::base::Process::startDetached("gio", {"open", url});
    }
}

std::string trim(const std::string& s)
{
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

} // namespace

AccountSetupDialog::AccountSetupDialog(core::AppState& state, cutefish::ui::Window* parent)
    : m_state(state)
    , m_parent(parent)
{
}

void AccountSetupDialog::closeWindow()
{
    if (auto* loop = cutefish::base::EventLoop::current()) {
        loop->post([this]() {
            m_window.reset();
        });
    } else {
        m_window.reset();
    }
}

void AccountSetupDialog::ensureWindow()
{
    if (m_window) {
        return;
    }
    m_window = std::make_unique<cutefish::ui::Window>();
    m_window->setTitle("Add Account");
    m_window->resize({480, 360});
    m_window->setMinimumSize({440, 300});
    m_window->onCloseRequested = [this]() { closeWindow(); };
    if (m_parent) {
        m_window->setTransientParent(m_parent, true);
    }

    auto root = std::make_unique<cutefish::ui::Column>();
    auto* rootPtr = root.get();

    auto* header = rootPtr->addChild<cutefish::ui::WindowHeader>(44);
    header->setCloseOnly(true);
    header->setLayoutHints({.fillWidth = true});

    auto* headerContent = header->setContent<cutefish::ui::Row>();
    headerContent->setMargins({8, 0, 12, 0});
    headerContent->addStretch(1);
    m_titleLabel = headerContent->addChild<cutefish::ui::Label>("Add Account");
    m_titleLabel->setFontSize(15);
    m_titleLabel->setWeight(600);
    m_titleLabel->setMovesWindow(true);
    m_titleLabel->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    headerContent->addStretch(1);

    auto* body = rootPtr->addChild<cutefish::ui::Column>();
    body->setSpacing(12);
    body->setMargins({20, 14, 20, 16});
    body->setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_errorLabel = body->addChild<cutefish::ui::Label>();
    m_errorLabel->setFontSize(12);
    m_errorLabel->setWrap(true);
    m_errorLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DestructiveAction));
    m_errorLabel->setVisible(false);
    m_errorLabel->setLayoutHints({.fillWidth = true});

    // Step 1: Email Address
    m_step1Box = body->addChild<cutefish::ui::Column>();
    m_step1Box->setSpacing(8);
    m_step1Box->setLayoutHints({.fillWidth = true});

    auto* emailPrompt = m_step1Box->addChild<cutefish::ui::Label>("Enter your email address");
    emailPrompt->setLayoutHints({.fillWidth = true});

    m_emailField = m_step1Box->addChild<cutefish::ui::TextField>();
    m_emailField->setPlaceholder("user@example.com");
    m_emailField->setLayoutHints({.fillWidth = true});
    m_emailField->onTextEdited = [this]() {
        m_nextBtn->setEnabled(!m_busy && isValidEmail(m_emailField->text()));
    };
    m_emailField->onAccepted = [this]() {
        if (!m_busy && isValidEmail(m_emailField->text())) {
            runAutoconfig();
        }
    };

    // Busy / Step 4: Spinner text
    m_busyBox = body->addChild<cutefish::ui::Column>();
    m_busyBox->setSpacing(8);
    m_busyBox->setLayoutHints({.fillWidth = true});
    m_busyBox->setVisible(false);

    m_busyLabel = m_busyBox->addChild<cutefish::ui::Label>("Looking up server settings via Mozilla Autoconfig…");
    m_busyLabel->setTextAlignment(cutefish::ui::Label::TextAlignment::Center);
    m_busyLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
    m_busyLabel->setLayoutHints({.fillWidth = true, .alignment = cutefish::ui::Alignment::Center});

    // Step 2: Manual Server Settings
    m_step2Box = body->addChild<cutefish::ui::Column>();
    m_step2Box->setSpacing(8);
    m_step2Box->setLayoutHints({.fillWidth = true});
    m_step2Box->setVisible(false);

    auto* manualHint = m_step2Box->addChild<cutefish::ui::Label>(
        "Automatic configuration was not found. Enter your server details:");
    manualHint->setWrap(true);
    manualHint->setLayoutHints({.fillWidth = true});

    auto* imapRow = m_step2Box->addChild<cutefish::ui::Row>();
    imapRow->setSpacing(8);
    imapRow->setLayoutHints({.fillWidth = true});
    auto* imapLbl = imapRow->addChild<cutefish::ui::Label>("IMAP:");
    imapLbl->setLayoutHints({.alignment = cutefish::ui::Alignment::Center, .preferredWidth = 56});
    m_imapHostField = imapRow->addChild<cutefish::ui::TextField>();
    m_imapHostField->setPlaceholder("imap.example.com");
    m_imapHostField->setLayoutHints({.fillWidth = true});
    m_imapPortField = imapRow->addChild<cutefish::ui::TextField>("993");
    m_imapPortField->setLayoutHints({.preferredWidth = 72});

    auto* smtpRow = m_step2Box->addChild<cutefish::ui::Row>();
    smtpRow->setSpacing(8);
    smtpRow->setLayoutHints({.fillWidth = true});
    auto* smtpLbl = smtpRow->addChild<cutefish::ui::Label>("SMTP:");
    smtpLbl->setLayoutHints({.alignment = cutefish::ui::Alignment::Center, .preferredWidth = 56});
    m_smtpHostField = smtpRow->addChild<cutefish::ui::TextField>();
    m_smtpHostField->setPlaceholder("smtp.example.com");
    m_smtpHostField->setLayoutHints({.fillWidth = true});
    m_smtpPortField = smtpRow->addChild<cutefish::ui::TextField>("465");
    m_smtpPortField->setLayoutHints({.preferredWidth = 72});

    auto* authRow = m_step2Box->addChild<cutefish::ui::Row>();
    authRow->setSpacing(8);
    authRow->setLayoutHints({.fillWidth = true});
    auto* authLbl = authRow->addChild<cutefish::ui::Label>("Auth:");
    authLbl->setLayoutHints({.alignment = cutefish::ui::Alignment::Center, .preferredWidth = 56});
    m_authCombo = authRow->addChild<cutefish::ui::ComboBox>(std::vector<std::string>{"Password", "OAuth2"});
    m_authCombo->setCurrentIndex(0);
    m_authCombo->onActivated = [this](int index) {
        m_authType = (index == 1) ? "oauth2" : "password";
    };

    // Step 3: Auth (Password or OAuth2)
    m_step3Box = body->addChild<cutefish::ui::Column>();
    m_step3Box->setSpacing(8);
    m_step3Box->setLayoutHints({.fillWidth = true});
    m_step3Box->setVisible(false);

    m_authPromptLabel = m_step3Box->addChild<cutefish::ui::Label>();
    m_authPromptLabel->setWrap(true);
    m_authPromptLabel->setLayoutHints({.fillWidth = true});

    m_passwordField = m_step3Box->addChild<cutefish::ui::TextField>();
    m_passwordField->setEchoMode(cutefish::ui::TextField::EchoMode::Password);
    m_passwordField->setPlaceholder("Password / App Password");
    m_passwordField->setLayoutHints({.fillWidth = true});
    m_passwordField->onAccepted = [this]() {
        if (!m_busy && m_authType != "oauth2") {
            submitPasswordAccount();
        }
    };

    m_oauthRow = m_step3Box->addChild<cutefish::ui::Row>();
    m_oauthRow->setSpacing(8);
    m_oauthRow->setLayoutHints({.fillWidth = true});
    m_oauthRow->setVisible(false);

    m_oauthUrlField = m_oauthRow->addChild<cutefish::ui::TextField>();
    m_oauthUrlField->setReadOnly(true);
    m_oauthUrlField->setPlaceholder("Generating OAuth2 link…");
    m_oauthUrlField->setLayoutHints({.fillWidth = true});

    m_openBrowserBtn = m_oauthRow->addChild<cutefish::ui::Button>("Open Browser");
    m_openBrowserBtn->onClicked = [this]() {
        openExternalUrl(m_oauthUrl);
    };

    m_copyLinkBtn = m_oauthRow->addChild<cutefish::ui::Button>("Copy Link");
    m_copyLinkBtn->onClicked = [this]() {
        m_oauthUrlField->selectAll();
        m_oauthUrlField->copy();
    };

    m_editServerBtn = m_step3Box->addChild<cutefish::ui::Button>("Edit server settings");
    m_editServerBtn->setVisible(false);
    m_editServerBtn->onClicked = [this]() {
        m_step = 2;
        updateStepUi();
    };

    body->addStretch(1);

    // Footer Buttons
    auto* footer = body->addChild<cutefish::ui::Row>();
    footer->setSpacing(8);
    footer->setLayoutHints({.fillWidth = true});
    footer->addStretch(1);

    m_cancelBtn = footer->addChild<cutefish::ui::Button>("Cancel");
    m_cancelBtn->onClicked = [this]() {
        closeWindow();
    };

    m_backBtn = footer->addChild<cutefish::ui::Button>("Back");
    m_backBtn->setVisible(false);
    m_backBtn->onClicked = [this]() {
        m_errorLabel->setVisible(false);
        m_step = (m_step == 3 && m_autoconfigFound) ? 1 : (m_step - 1);
        updateStepUi();
    };

    m_nextBtn = footer->addChild<cutefish::ui::DialogButton>("OK", true);
    m_nextBtn->onClicked = [this]() {
        m_errorLabel->setVisible(false);
        if (m_step == 1) {
            runAutoconfig();
        } else if (m_step == 2) {
            m_step = 3;
            updateStepUi();
            if (m_authType == "oauth2") {
                beginOAuth();
            }
        } else if (m_step == 3 && m_authType != "oauth2") {
            submitPasswordAccount();
        }
    };

    m_window->setContentView(std::move(root));
}

bool AccountSetupDialog::isValidEmail(const std::string& email) const
{
    const std::string e = trim(email);
    const size_t at = e.find('@');
    if (at == std::string::npos || at == 0) {
        return false;
    }
    const size_t dot = e.find('.', at + 1);
    return dot != std::string::npos && dot > at + 1 && dot + 2 <= e.size();
}

void AccountSetupDialog::resetWizard()
{
    m_step = 1;
    m_busy = false;
    m_autoconfigFound = false;
    m_authType = "password";
    m_oauthProvider.clear();
    m_oauthUrl.clear();

    m_emailField->clear();
    m_passwordField->clear();
    m_imapHostField->clear();
    m_imapPortField->setText("993");
    m_smtpHostField->clear();
    m_smtpPortField->setText("465");
    m_authCombo->setCurrentIndex(0);
    m_oauthUrlField->clear();
    m_errorLabel->setVisible(false);
    updateStepUi();
}

void AccountSetupDialog::updateStepUi()
{
    m_titleLabel->setText(m_step == 1 ? "Add Account" : "Add Email Account");
    m_window->setTitle(m_step == 1 ? "Add Account" : "Add Email Account");

    const bool showBusy = m_busy || m_step == 4;
    m_busyBox->setVisible(showBusy);
    m_busyLabel->setText(m_step == 4
                             ? "Verifying IMAP and SMTP connection…"
                             : "Looking up server settings via Mozilla Autoconfig…");

    m_step1Box->setVisible(!showBusy && m_step == 1);
    m_step2Box->setVisible(!showBusy && m_step == 2);
    m_step3Box->setVisible(!showBusy && m_step == 3);

    if (m_step == 3) {
        const bool isOAuth = (m_authType == "oauth2");
        m_authPromptLabel->setText(
            isOAuth
                ? "Sign in with OAuth2 in your browser, or copy the link below:"
                : ("Enter your password or app password for " + trim(m_emailField->text()) + ":"));
        m_passwordField->setVisible(!isOAuth);
        m_oauthRow->setVisible(isOAuth);
        m_openBrowserBtn->setEnabled(!m_oauthUrl.empty());
        m_copyLinkBtn->setEnabled(!m_oauthUrl.empty());
        m_editServerBtn->setVisible(m_autoconfigFound);
    }

    m_backBtn->setVisible(m_step == 2 || m_step == 3);
    m_backBtn->setEnabled(!m_busy);

    m_nextBtn->setVisible(!(m_step == 3 && m_authType == "oauth2") && m_step != 4);
    m_nextBtn->setEnabled(!m_busy && (m_step != 1 || isValidEmail(m_emailField->text())));
    if (m_step == 1) {
        m_nextBtn->setText("OK");
    } else if (m_step == 2) {
        m_nextBtn->setText("Continue");
    } else if (m_step == 3) {
        m_nextBtn->setText("Connect");
    }

    if (m_window->contentView()) {
        m_window->contentView()->requestLayout();
        m_window->contentView()->requestPaint();
    }
}

void AccountSetupDialog::runAutoconfig()
{
    const std::string email = trim(m_emailField->text());
    m_busy = true;
    updateStepUi();

    m_state.autoconfigAccount(email, [this](const cutefish::base::json::Value& result, const std::string& error) {
        m_busy = false;
        const bool ok = error.empty() && result.isObject() && result["found"].toBool(false);
        const auto& cfg = result["config"];
        m_autoconfigFound = ok && cfg.isObject();

        if (m_autoconfigFound) {
            m_imapHostField->setText(cfg["imap_host"].toString());
            m_imapPortField->setText(std::to_string(cfg["imap_port"].toInt(993)));
            m_smtpHostField->setText(cfg["smtp_host"].toString());
            m_smtpPortField->setText(std::to_string(cfg["smtp_port"].toInt(465)));
            m_authType = cfg["auth_type"].toString("password");
            m_oauthProvider = cfg["oauth_provider"].toString();
            m_authCombo->setCurrentIndex(m_authType == "oauth2" ? 1 : 0);
            m_step = 3;
            updateStepUi();
            if (m_authType == "oauth2") {
                beginOAuth();
            }
        } else {
            m_step = 2;
            updateStepUi();
        }
    });
}

void AccountSetupDialog::beginOAuth()
{
    const std::string email = trim(m_emailField->text());
    m_oauthUrl.clear();
    m_oauthUrlField->clear();
    m_openBrowserBtn->setEnabled(false);
    m_copyLinkBtn->setEnabled(false);

    m_state.startOAuth(
        m_oauthProvider,
        email,
        [this](const std::string& authUrl, const std::string& error) {
            if (!error.empty()) {
                std::cerr << "[oauth] start failed: " << error << '\n';
                m_errorLabel->setText(error);
                m_errorLabel->setVisible(true);
                return;
            }
            m_oauthUrl = authUrl;
            m_oauthUrlField->setText(authUrl);
            m_openBrowserBtn->setEnabled(!authUrl.empty());
            m_copyLinkBtn->setEnabled(!authUrl.empty());
            openExternalUrl(authUrl);
        },
        [this](bool success,
               const std::string& accessToken,
               const std::string& refreshToken,
               int64_t expiresAt,
               const std::string& error) {
            std::cerr << "[AccountSetupDialog] oauth completed success=" << success
                      << " err=" << error << '\n';
            if (!success) {
                m_errorLabel->setText(error.empty() ? "OAuth2 sign-in failed" : error);
                m_errorLabel->setVisible(true);
                updateStepUi();
                return;
            }
            m_step = 4;
            m_busy = true;
            updateStepUi();

            using JsonValue = cutefish::base::json::Value;
            const int imapPort = std::atoi(m_imapPortField->text().c_str());
            const int smtpPort = std::atoi(m_smtpPortField->text().c_str());
            JsonValue params = JsonValue::object({
                {"email", JsonValue(trim(m_emailField->text()))},
                {"display_name", JsonValue("")},
                {"imap_host", JsonValue(trim(m_imapHostField->text()))},
                {"imap_port", JsonValue(imapPort > 0 ? imapPort : 993)},
                {"imap_tls", JsonValue("tls")},
                {"smtp_host", JsonValue(trim(m_smtpHostField->text()))},
                {"smtp_port", JsonValue(smtpPort > 0 ? smtpPort : 465)},
                {"smtp_tls", JsonValue("tls")},
                {"auth_type", JsonValue("oauth2")},
                {"oauth_provider", JsonValue(m_oauthProvider.empty() ? std::string("google") : m_oauthProvider)},
                {"access_token", JsonValue(accessToken)},
                {"refresh_token", JsonValue(refreshToken)},
                {"expires_at", JsonValue(expiresAt)},
            });

            m_state.addAccount(std::move(params), [this](const std::string& addErr) {
                m_busy = false;
                if (addErr.empty()) {
                    closeWindow();
                } else {
                    m_errorLabel->setText(addErr);
                    m_errorLabel->setVisible(true);
                    m_step = 3;
                    updateStepUi();
                }
            });
        });
}

void AccountSetupDialog::submitPasswordAccount()
{
    m_step = 4;
    m_busy = true;
    updateStepUi();

    using JsonValue = cutefish::base::json::Value;
    const int imapPort = std::atoi(m_imapPortField->text().c_str());
    const int smtpPort = std::atoi(m_smtpPortField->text().c_str());
    JsonValue params = JsonValue::object({
        {"email", JsonValue(trim(m_emailField->text()))},
        {"display_name", JsonValue("")},
        {"imap_host", JsonValue(trim(m_imapHostField->text()))},
        {"imap_port", JsonValue(imapPort > 0 ? imapPort : 993)},
        {"imap_tls", JsonValue("tls")},
        {"smtp_host", JsonValue(trim(m_smtpHostField->text()))},
        {"smtp_port", JsonValue(smtpPort > 0 ? smtpPort : 465)},
        {"smtp_tls", JsonValue("tls")},
        {"auth_type", JsonValue(m_authType)},
        {"oauth_provider", m_oauthProvider.empty() ? JsonValue(nullptr) : JsonValue(m_oauthProvider)},
        {"password", JsonValue(m_passwordField->text())},
    });

    m_state.addAccount(std::move(params), [this](const std::string& error) {
        m_busy = false;
        if (error.empty()) {
            closeWindow();
        } else {
            m_errorLabel->setText(error);
            m_errorLabel->setVisible(true);
            m_step = 3;
            updateStepUi();
        }
    });
}

void AccountSetupDialog::open()
{
    ensureWindow();
    resetWizard();
    m_window->show();
}

} // namespace pelliper::ui
