import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app
import "../components"

Controls.Dialog {
    id: wizard
    title: qsTr("Add Account")
    modal: true
    anchors.centerIn: Controls.Overlay.overlay
    width: 480
    padding: Theme.largeSpacing
    standardButtons: Controls.Dialog.NoButton

    header: ColumnLayout {
        spacing: 0
        Item {
            Layout.fillWidth: true
            implicitHeight: titleHeading.implicitHeight + Theme.largeSpacing * 2
            Controls.Label {
                id: titleHeading
                anchors.centerIn: parent
                text: wizard.step === 1 ? qsTr("Add Account") : qsTr("Add Email Account")
                font.bold: true
                font.pixelSize: Math.round(Theme.defaultFont.pixelSize > 0 ? Theme.defaultFont.pixelSize * 1.25 : 16)
            }
        }
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.separatorColor
        }
    }

    property int step: 1 // 1=Identity, 2=ManualServer, 3=Auth, 4=Verifying
    property bool autoconfigFound: false
    property string authType: "password"
    property string oauthProvider: ""
    property string oauthUrl: ""

    function isValidEmail(email) {
        return /^[^\s@]+@[^\s@]+\.[^\s@]{2,}$/.test(email.trim())
    }

    function resetWizard() {
        step = 1
        autoconfigFound = false
        emailField.text = ""
        passwordField.text = ""
        imapHostField.text = ""
        imapPortField.text = "993"
        smtpHostField.text = ""
        smtpPortField.text = "465"
        authType = "password"
        oauthProvider = ""
        oauthUrl = ""
        errorBanner.visible = false
    }

    Connections {
        target: accountController
        function onAutoconfigCompleted(found, config) {
            wizard.autoconfigFound = found
            if (found) {
                imapHostField.text = config.imap_host || ""
                imapPortField.text = String(config.imap_port || 993)
                smtpHostField.text = config.smtp_host || ""
                smtpPortField.text = String(config.smtp_port || 465)
                wizard.authType = config.auth_type || "password"
                wizard.oauthProvider = config.oauth_provider || ""
                wizard.step = 3
                if (wizard.authType === "oauth2") {
                    accountController.startOAuth(wizard.oauthProvider, emailField.text)
                }
            } else {
                wizard.step = 2
            }
        }
        function onOauthUrlReady(authUrl) {
            wizard.oauthUrl = authUrl
            Qt.openUrlExternally(authUrl)
        }
        function onOauthCompleted(success, accessToken, refreshToken, expiresAt, error) {
            if (!success) {
                errorBanner.text = error
                errorBanner.visible = true
                return
            }
            wizard.step = 4
            accountController.testAndAddAccount({
                "email": emailField.text.trim(),
                "display_name": "",
                "imap_host": imapHostField.text.trim(),
                "imap_port": parseInt(imapPortField.text) || 993,
                "imap_tls": "tls",
                "smtp_host": smtpHostField.text.trim(),
                "smtp_port": parseInt(smtpPortField.text) || 465,
                "smtp_tls": "tls",
                "auth_type": "oauth2",
                "oauth_provider": wizard.oauthProvider.length > 0 ? wizard.oauthProvider : "google",
                "access_token": accessToken,
                "refresh_token": refreshToken,
                "expires_at": expiresAt
            })
        }
        function onAccountAdded(account) {
            folderModel.refresh()
            wizard.close()
        }
        function onAccountVerifyFailed(error) {
            errorBanner.text = error
            errorBanner.visible = true
            wizard.step = 3
        }
    }

    ColumnLayout {
        width: parent.width
        spacing: Theme.largeSpacing

        InlineBanner {
            id: errorBanner
            Layout.fillWidth: true
            type: InlineBanner.Type.Error
            visible: false
        }

        // Step 1: Email Address
        ColumnLayout {
            visible: wizard.step === 1 && !accountController.busy
            Layout.fillWidth: true
            spacing: Theme.smallSpacing

            Controls.Label {
                Layout.fillWidth: true
                text: qsTr("Enter your email address")
            }

            Controls.TextField {
                id: emailField
                Layout.fillWidth: true
                placeholderText: "user@example.com"
                inputMethodHints: Qt.ImhEmailCharactersOnly
                onAccepted: {
                    if (wizard.isValidEmail(text) && !accountController.busy) {
                        errorBanner.visible = false
                        accountController.lookupAutoconfig(text.trim())
                    }
                }
            }
        }

        // Silent Autoconfig or Verification Spinner
        ColumnLayout {
            visible: accountController.busy || wizard.step === 4
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignHCenter
            spacing: Theme.smallSpacing

            Controls.BusyIndicator {
                Layout.alignment: Qt.AlignHCenter
                running: parent.visible
            }
            Controls.Label {
                Layout.alignment: Qt.AlignHCenter
                text: wizard.step === 4
                    ? qsTr("Verifying IMAP and SMTP connection…")
                    : qsTr("Looking up server settings via Mozilla Autoconfig…")
            }
        }

        // Step 2: Manual Server Settings (only if Autoconfig did not find settings)
        ColumnLayout {
            visible: wizard.step === 2 && !accountController.busy
            Layout.fillWidth: true
            spacing: Theme.smallSpacing

            Controls.Label {
                text: qsTr("Automatic configuration was not found. Enter your server details:")
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: Theme.largeSpacing
                rowSpacing: Theme.smallSpacing

                Controls.Label {
                    text: qsTr("Protocol:")
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Controls.ComboBox {
                    id: protocolCombo
                    Layout.fillWidth: true
                    model: [qsTr("IMAP / SMTP"), qsTr("JMAP (Fastmail / Stalwart)")]
                    currentIndex: 0
                }

                Controls.Label {
                    visible: protocolCombo.currentIndex === 1
                    text: qsTr("JMAP URL:")
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Controls.TextField {
                    id: jmapUrlField
                    visible: protocolCombo.currentIndex === 1
                    Layout.fillWidth: true
                    placeholderText: "https://api.fastmail.com/jmap/session"
                }

                Controls.Label {
                    visible: protocolCombo.currentIndex === 0
                    text: qsTr("IMAP Host:")
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Controls.TextField {
                    id: imapHostField
                    visible: protocolCombo.currentIndex === 0
                    Layout.fillWidth: true
                    placeholderText: "imap.example.com"
                }

                Controls.Label {
                    visible: protocolCombo.currentIndex === 0
                    text: qsTr("IMAP Port:")
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Controls.TextField {
                    id: imapPortField
                    visible: protocolCombo.currentIndex === 0
                    Layout.fillWidth: true
                    text: "993"
                }

                Controls.Label {
                    visible: protocolCombo.currentIndex === 0
                    text: qsTr("SMTP Host:")
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Controls.TextField {
                    id: smtpHostField
                    visible: protocolCombo.currentIndex === 0
                    Layout.fillWidth: true
                    placeholderText: "smtp.example.com"
                }

                Controls.Label {
                    visible: protocolCombo.currentIndex === 0
                    text: qsTr("SMTP Port:")
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Controls.TextField {
                    id: smtpPortField
                    visible: protocolCombo.currentIndex === 0
                    Layout.fillWidth: true
                    text: "465"
                }

                Controls.Label {
                    text: qsTr("Auth Method:")
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Controls.ComboBox {
                    id: authCombo
                    Layout.fillWidth: true
                    model: protocolCombo.currentIndex === 1 ? ["API Token (Bearer)", "Password (Basic)"] : ["Password", "OAuth2"]
                    onCurrentIndexChanged: {
                        if (protocolCombo.currentIndex === 1) {
                            wizard.authType = (currentIndex === 0 ? "bearer" : "password")
                        } else {
                            wizard.authType = (currentIndex === 1 ? "oauth2" : "password")
                        }
                    }
                }
            }
        }

        // Step 3: Authentication (Password or OAuth2)
        ColumnLayout {
            visible: wizard.step === 3 && !accountController.busy
            Layout.fillWidth: true
            spacing: Theme.smallSpacing

            Controls.Label {
                text: wizard.authType === "oauth2"
                    ? qsTr("Sign in with OAuth2 in your browser, or copy the link below:")
                    : qsTr("Enter your password or app password for %1:").arg(emailField.text)
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Controls.TextField {
                id: passwordField
                visible: wizard.authType !== "oauth2"
                Layout.fillWidth: true
                echoMode: TextInput.Password
                placeholderText: qsTr("Password / App Password")
            }

            RowLayout {
                visible: wizard.authType === "oauth2"
                Layout.fillWidth: true
                Controls.TextField {
                    id: oauthUrlField
                    Layout.fillWidth: true
                    readOnly: true
                    text: wizard.oauthUrl
                    placeholderText: qsTr("Generating OAuth2 link…")
                }
                Controls.Button {
                    text: qsTr("Copy Link")
                    enabled: wizard.oauthUrl.length > 0
                    onClicked: {
                        oauthUrlField.selectAll()
                        oauthUrlField.copy()
                    }
                }
            }

            Controls.Button {
                visible: wizard.autoconfigFound
                flat: true
                text: qsTr("Edit server settings")
                onClicked: wizard.step = 2
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.separatorColor
        }

        // Wizard Footer Buttons
        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }

            Controls.Button {
                text: qsTr("Cancel")
                onClicked: wizard.close()
            }

            Controls.Button {
                visible: wizard.step === 2 || wizard.step === 3
                enabled: !accountController.busy
                text: qsTr("Back")
                onClicked: wizard.step = (wizard.step === 3 && wizard.autoconfigFound) ? 1 : (wizard.step - 1)
            }

            Controls.Button {
                highlighted: true
                palette.buttonText: Theme.highlightedTextColor
                palette.brightText: Theme.highlightedTextColor
                visible: !(wizard.step === 3 && wizard.authType === "oauth2")
                enabled: !accountController.busy && (wizard.step !== 1 || wizard.isValidEmail(emailField.text))
                text: wizard.step === 3 ? qsTr("Connect") : (wizard.step === 1 ? qsTr("OK") : qsTr("Continue"))
                contentItem: Controls.Label {
                    text: parent.text
                    font: parent.font
                    color: Theme.highlightedTextColor
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
                onClicked: {
                    errorBanner.visible = false
                    if (wizard.step === 1) {
                        accountController.lookupAutoconfig(emailField.text.trim())
                    } else if (wizard.step === 2) {
                        wizard.step = 3
                        if (wizard.authType === "oauth2") {
                            accountController.startOAuth(wizard.oauthProvider, emailField.text)
                        }
                    } else if (wizard.step === 3) {
                        wizard.step = 4
                        accountController.testAndAddAccount({
                            "email": emailField.text.trim(),
                            "display_name": "",
                            "protocol": protocolCombo.currentIndex === 1 ? "jmap" : "imap",
                            "jmap_url": jmapUrlField.text.trim(),
                            "imap_host": imapHostField.text.trim(),
                            "imap_port": parseInt(imapPortField.text) || 993,
                            "imap_tls": "tls",
                            "smtp_host": smtpHostField.text.trim(),
                            "smtp_port": parseInt(smtpPortField.text) || 465,
                            "smtp_tls": "tls",
                            "auth_type": wizard.authType,
                            "oauth_provider": wizard.oauthProvider.length > 0 ? wizard.oauthProvider : null,
                            "password": passwordField.text
                        })
                    }
                }
            }
        }
    }
}
