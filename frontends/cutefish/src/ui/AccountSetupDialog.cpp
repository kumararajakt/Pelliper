#include "ui/AccountSetupDialog.h"

#include <ui/button.h>
#include <ui/color_id.h>
#include <ui/layout.h>
#include <ui/window_header.h>

#include <cstdlib>

namespace pelliper::ui {

AccountSetupDialog::AccountSetupDialog(core::AppState& state, cutefish::ui::Window* parent)
    : m_state(state)
    , m_parent(parent)
{
    m_window = std::make_unique<cutefish::ui::Window>();
    m_window->setTitle("Add Email Account");
    m_window->resize({460, 440});
    m_window->setMinimumSize({400, 380});
    if (m_parent) {
        m_window->setTransientParent(m_parent, true);
    }

    auto root = std::make_unique<cutefish::ui::Column>();
    auto* rootPtr = root.get();

    auto* header = rootPtr->addChild<cutefish::ui::WindowHeader>(40);
    header->setCloseOnly(true);
    header->setLayoutHints({.fillWidth = true});

    auto* headerContent = header->setContent<cutefish::ui::Row>();
    headerContent->setMargins({8, 0, 12, 0});
    auto* title = headerContent->addChild<cutefish::ui::Label>("Add Account");
    title->setWeight(600);
    title->setMovesWindow(true);
    title->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

    auto* body = rootPtr->addChild<cutefish::ui::Column>();
    body->setSpacing(10);
    body->setMargins({16, 12, 16, 16});
    body->setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_nameField = body->addChild<cutefish::ui::TextField>();
    m_nameField->setPlaceholder("Display Name");
    m_nameField->setLayoutHints({.fillWidth = true});

    auto* emailRow = body->addChild<cutefish::ui::Row>();
    emailRow->setSpacing(8);
    emailRow->setLayoutHints({.fillWidth = true});

    m_emailField = emailRow->addChild<cutefish::ui::TextField>();
    m_emailField->setPlaceholder("Email Address");
    m_emailField->setLayoutHints({.fillWidth = true});

    auto* autoBtn = emailRow->addChild<cutefish::ui::Button>("Autoconfig");
    autoBtn->onClicked = [this]() {
        m_statusLabel->setText("Looking up mail server settings…");
        m_state.autoconfigAccount(m_emailField->text(),
                                  [this](const cutefish::base::json::Value& result, const std::string& error) {
                                      if (!error.empty()) {
                                          m_statusLabel->setText("Autoconfig failed: " + error);
                                          return;
                                      }
                                      m_imapHostField->setText(result["imap_host"].toString());
                                      m_imapPortField->setText(std::to_string(result["imap_port"].toInt(993)));
                                      m_smtpHostField->setText(result["smtp_host"].toString());
                                      m_smtpPortField->setText(std::to_string(result["smtp_port"].toInt(465)));
                                      m_statusLabel->setText("Server settings populated");
                                  });
    };

    auto* imapRow = body->addChild<cutefish::ui::Row>();
    imapRow->setSpacing(8);
    imapRow->setLayoutHints({.fillWidth = true});
    m_imapHostField = imapRow->addChild<cutefish::ui::TextField>();
    m_imapHostField->setPlaceholder("IMAP Host");
    m_imapHostField->setLayoutHints({.fillWidth = true});
    m_imapPortField = imapRow->addChild<cutefish::ui::TextField>("993");
    m_imapPortField->setLayoutHints({.preferredWidth = 80});

    auto* smtpRow = body->addChild<cutefish::ui::Row>();
    smtpRow->setSpacing(8);
    smtpRow->setLayoutHints({.fillWidth = true});
    m_smtpHostField = smtpRow->addChild<cutefish::ui::TextField>();
    m_smtpHostField->setPlaceholder("SMTP Host");
    m_smtpHostField->setLayoutHints({.fillWidth = true});
    m_smtpPortField = smtpRow->addChild<cutefish::ui::TextField>("465");
    m_smtpPortField->setLayoutHints({.preferredWidth = 80});

    m_passwordField = body->addChild<cutefish::ui::TextField>();
    m_passwordField->setPlaceholder("Password / App Password");
    m_passwordField->setEchoMode(cutefish::ui::TextField::EchoMode::Password);
    m_passwordField->setLayoutHints({.fillWidth = true});

    m_statusLabel = body->addChild<cutefish::ui::Label>();
    m_statusLabel->setFontSize(12);
    m_statusLabel->setWrap(true);
    m_statusLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
    m_statusLabel->setLayoutHints({.fillWidth = true});

    body->addStretch(1);

    auto* btnRow = body->addChild<cutefish::ui::Row>();
    btnRow->setSpacing(8);
    btnRow->setLayoutHints({.fillWidth = true});
    btnRow->addStretch(1);

    auto* addBtn = btnRow->addChild<cutefish::ui::Button>("Test & Add Account");
    addBtn->onClicked = [this]() {
        m_statusLabel->setText("Testing IMAP/SMTP connection…");
        using JsonValue = cutefish::base::json::Value;
        const int imapPort = std::atoi(m_imapPortField->text().c_str());
        const int smtpPort = std::atoi(m_smtpPortField->text().c_str());
        JsonValue params = JsonValue::object({
            {"display_name", JsonValue(m_nameField->text())},
            {"email", JsonValue(m_emailField->text())},
            {"imap_host", JsonValue(m_imapHostField->text())},
            {"imap_port", JsonValue(imapPort > 0 ? imapPort : 993)},
            {"smtp_host", JsonValue(m_smtpHostField->text())},
            {"smtp_port", JsonValue(smtpPort > 0 ? smtpPort : 465)},
            {"password", JsonValue(m_passwordField->text())},
            {"auth_method", JsonValue("password")},
        });

        m_state.addAccount(std::move(params), [this](const std::string& error) {
            if (error.empty()) {
                m_window->hide();
            } else {
                m_statusLabel->setText("Error: " + error);
            }
        });
    };

    m_window->setContentView(std::move(root));
}

void AccountSetupDialog::open()
{
    m_statusLabel->setText({});
    m_window->show();
}

} // namespace pelliper::ui
