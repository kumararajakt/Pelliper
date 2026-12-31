import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import com.pelliper.app

Controls.Dialog {
    id: settingsDialog
    title: i18n("Settings")
    modal: true
    anchors.centerIn: Controls.Overlay.overlay
    width: 780
    height: 580
    padding: 0
    standardButtons: Controls.Dialog.Close

    property int currentSection: 0
    property string sectionFilter: ""
    property var storageInfo: ({})

    onOpened: {
        appSettings.refreshDefaultMailClient()
        storageInfo = appSettings.storageStats()
        accountController.refreshRules()
        accountController.refreshBlockedSenders()
    }

    function sectionIconSvg(name, colorStr) {
        const c = encodeURIComponent(colorStr.toString())
        let path = ""
        if (name === "general") {
            path = "<circle cx='8' cy='8' r='2.3' fill='none' stroke='" + c + "' stroke-width='1.4'/><path d='M8 2.2v1.3M8 12.5v1.3M2.2 8h1.3M12.5 8h1.3M3.9 3.9l.9.9M11.2 11.2l.9.9M12.1 3.9l-.9.9M4.8 11.2l-.9.9' fill='none' stroke='" + c + "' stroke-width='1.4' stroke-linecap='round'/>"
        } else if (name === "accounts") {
            path = "<circle cx='8' cy='5.5' r='2.5' fill='none' stroke='" + c + "' stroke-width='1.4'/><path d='M3.2 13.5a4.8 4.8 0 0 1 9.6 0' fill='none' stroke='" + c + "' stroke-width='1.4' stroke-linecap='round'/>"
        }
        return "data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'>" + path + "</svg>"
    }

    readonly property var sections: [
        { title: i18n("General"), icon: "general", keywords: "general theme font density clock tray autostart download" },
        { title: i18n("Accounts"), icon: "accounts", keywords: "accounts signature tls imap smtp oauth" },
        { title: i18n("Notifications"), icon: "general", keywords: "notifications sound badge unread" },
        { title: i18n("Shortcuts"), icon: "general", keywords: "shortcuts keyboard navigation" },
        { title: i18n("Rules"), icon: "general", keywords: "rules sieve filter block sender" },
        { title: i18n("Data & Storage"), icon: "general", keywords: "data storage cache database export" },
        { title: i18n("Network"), icon: "general", keywords: "network proxy http socks5" },
        { title: i18n("About"), icon: "general", keywords: "about version pelliper" }
    ]

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Left Sidebar: Headings
        Rectangle {
            Layout.preferredWidth: 170
            Layout.fillHeight: true
            color: Theme.alternateBackgroundColor

            ColumnLayout {
                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    margins: Theme.largeSpacing
                }
                spacing: Theme.smallSpacing

                Controls.TextField {
                    Layout.fillWidth: true
                    placeholderText: i18n("Search settings…")
                    text: settingsDialog.sectionFilter
                    onTextChanged: settingsDialog.sectionFilter = text
                }

                Repeater {
                    model: settingsDialog.sections
                    delegate: Controls.ItemDelegate {
                        id: navItem
                        Layout.fillWidth: true
                        readonly property bool matchesSearch: settingsDialog.sectionFilter.trim().length === 0
                            || modelData.title.toLowerCase().indexOf(settingsDialog.sectionFilter.trim().toLowerCase()) >= 0
                            || modelData.keywords.indexOf(settingsDialog.sectionFilter.trim().toLowerCase()) >= 0
                        visible: matchesSearch
                        implicitHeight: visible ? 34 : 0
                        highlighted: settingsDialog.currentSection === index
                        onClicked: settingsDialog.currentSection = index

                        background: Rectangle {
                            radius: 6
                            color: navItem.highlighted
                                ? Theme.highlightColor
                                : (navItem.hovered ? Theme.hoverColor : "transparent")
                        }

                        contentItem: RowLayout {
                            spacing: Theme.largeSpacing

                            Image {
                                Layout.preferredWidth: 15
                                Layout.preferredHeight: 15
                                Layout.alignment: Qt.AlignVCenter
                                sourceSize.width: 30
                                sourceSize.height: 30
                                source: settingsDialog.sectionIconSvg(
                                    modelData.icon,
                                    navItem.highlighted ? Theme.highlightedTextColor : Theme.textColor
                                )
                            }

                            Controls.Label {
                                Layout.fillWidth: true
                                text: modelData.title
                                color: navItem.highlighted ? Theme.highlightedTextColor : Theme.textColor
                                font.bold: navItem.highlighted
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }

            Rectangle {
                anchors {
                    right: parent.right
                    top: parent.top
                    bottom: parent.bottom
                }
                width: 1
                color: Theme.separatorColor
            }
        }

        // Right Main Page: Section Content
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: settingsDialog.currentSection

            // Page 0: General
            Controls.ScrollView {
                id: generalScroll
                contentWidth: availableWidth
                padding: Theme.largeSpacing * 1.5

                ColumnLayout {
                    width: generalScroll.availableWidth
                    spacing: Theme.largeSpacing

                    Controls.Label {
                        text: i18n("General")
                        font.bold: true
                        font.pixelSize: 18
                        color: Theme.textColor
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: Theme.separatorColor
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: Theme.largeSpacing
                        rowSpacing: Theme.mediumSpacing

                        Controls.Label {
                            text: i18n("Message List:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.Switch {
                            text: i18n("Show message body preview (Line 3)")
                            checked: appSettings.showBodyPreview
                            onToggled: appSettings.showBodyPreview = checked
                        }

                        Controls.Label {
                            text: i18n("Folder Mode:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.ComboBox {
                            model: [i18n("Unified"), i18n("All Folders")]
                            currentIndex: appSettings.folderMode === "all" ? 1 : 0
                            onActivated: appSettings.folderMode = (currentIndex === 1 ? "all" : "unified")
                        }

                        Controls.Label {
                            text: i18n("Undo Send Delay:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.ComboBox {
                            model: [i18n("Off (0s)"), i18n("5 seconds"), i18n("10 seconds")]
                            currentIndex: appSettings.undoSendSecs === 10 ? 2 : (appSettings.undoSendSecs === 0 ? 0 : 1)
                            onActivated: appSettings.undoSendSecs = (currentIndex === 2 ? 10 : (currentIndex === 0 ? 0 : 5))
                        }

                        Controls.Label {
                            text: i18n("Row Density:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.ComboBox {
                            model: [i18n("Comfortable"), i18n("Compact")]
                            currentIndex: appSettings.rowDensity === "compact" ? 1 : 0
                            onActivated: appSettings.rowDensity = (currentIndex === 1 ? "compact" : "comfortable")
                        }

                        Controls.Label {
                            text: i18n("Preview Lines:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.SpinBox {
                            from: 0
                            to: 3
                            value: appSettings.previewLines
                            onValueModified: appSettings.previewLines = value
                        }

                        Controls.Label {
                            text: i18n("Date Grouping:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.CheckBox {
                            text: i18n("Group messages by date (Today, Yesterday, …)")
                            checked: appSettings.groupByDate
                            onToggled: appSettings.groupByDate = checked
                        }

                        Controls.Label {
                            text: i18n("Privacy:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.CheckBox {
                            text: i18n("Block remote images by default")
                            checked: appSettings.blockRemoteImages
                            onToggled: appSettings.blockRemoteImages = checked
                        }

                        Controls.Label {
                            text: i18n("Mark as Read:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.ComboBox {
                            readonly property var delayKeys: ["immediately", "2s", "5s", "never"]
                            model: [i18n("Immediately"), i18n("After 2 seconds"), i18n("After 5 seconds"), i18n("Never automatically")]
                            currentIndex: Math.max(0, delayKeys.indexOf(appSettings.markReadDelay))
                            onActivated: appSettings.markReadDelay = delayKeys[currentIndex]
                        }

                        Controls.Label {
                            text: i18n("Clock Format:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.ComboBox {
                            model: [i18n("12-hour"), i18n("24-hour")]
                            currentIndex: appSettings.clockFormat === "24h" ? 1 : 0
                            onActivated: appSettings.clockFormat = (currentIndex === 1 ? "24h" : "12h")
                        }

                        Controls.Label {
                            text: i18n("Composer:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignTop
                        }
                        ColumnLayout {
                            spacing: 4
                            Controls.CheckBox {
                                text: i18n("Warn if attachment may be missing")
                                checked: appSettings.attachmentReminder
                                onToggled: appSettings.attachmentReminder = checked
                            }
                            Controls.CheckBox {
                                text: i18n("Enable Hunspell spell check")
                                checked: appSettings.spellCheckEnabled
                                onToggled: appSettings.spellCheckEnabled = checked
                            }
                            Controls.CheckBox {
                                text: i18n("Prepend '-- ' before signatures")
                                checked: appSettings.signatureSeparator
                                onToggled: appSettings.signatureSeparator = checked
                            }
                        }

                        Controls.Label {
                            text: i18n("System Tray:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignTop
                        }
                        ColumnLayout {
                            spacing: 4
                            Controls.CheckBox {
                                text: i18n("Close window to system tray")
                                checked: appSettings.closeToTray
                                onToggled: appSettings.closeToTray = checked
                            }
                            Controls.CheckBox {
                                text: i18n("Start minimized to tray")
                                checked: appSettings.startMinimized
                                onToggled: appSettings.startMinimized = checked
                            }
                            Controls.CheckBox {
                                text: i18n("Launch at login")
                                checked: appSettings.launchAtLogin
                                onToggled: appSettings.launchAtLogin = checked
                            }
                        }

                        Controls.Label {
                            text: i18n("Download Folder:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.TextField {
                            Layout.fillWidth: true
                            text: appSettings.downloadDir
                            onEditingFinished: appSettings.downloadDir = text
                        }

                        Controls.Label {
                            text: i18n("Default Email App:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        RowLayout {
                            spacing: Theme.largeSpacing

                            Controls.Button {
                                visible: !appSettings.isDefaultMailClient
                                text: i18n("Make Default")
                                onClicked: appSettings.setAsDefaultMailClient()
                            }

                            Controls.Label {
                                visible: appSettings.isDefaultMailClient
                                text: i18n("Pelliper is your default email app")
                                color: Theme.positiveTextColor
                            }
                        }
                    }
                }
            }

            // Page 1: Accounts
            Controls.ScrollView {
                id: accountsScroll
                contentWidth: availableWidth
                padding: Theme.largeSpacing * 1.5

                ColumnLayout {
                    width: accountsScroll.availableWidth
                    spacing: Theme.largeSpacing

                    Controls.Label {
                        text: i18n("Accounts")
                        font.bold: true
                        font.pixelSize: 18
                        color: Theme.textColor
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: Theme.separatorColor
                    }

                    Controls.Label {
                        visible: accountController.accountCount === 0
                        text: i18n("No accounts configured yet.")
                        opacity: 0.7
                    }

                    Repeater {
                        model: accountController.accounts
                        delegate: Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: cardCol.implicitHeight + Theme.largeSpacing * 2
                            radius: 6
                            color: Theme.baseColor
                            border.width: 1
                            border.color: Theme.separatorColor

                            ColumnLayout {
                                id: cardCol
                                anchors {
                                    left: parent.left
                                    right: parent.right
                                    top: parent.top
                                    margins: Theme.largeSpacing
                                }
                                spacing: Theme.smallSpacing

                                RowLayout {
                                    Layout.fillWidth: true
                                    Controls.Label {
                                        Layout.fillWidth: true
                                        text: modelData.email
                                        font.bold: true
                                    }
                                    Controls.Switch {
                                        id: enabledSwitch
                                        text: i18n("Enabled")
                                        checked: modelData.enabled
                                    }
                                }

                                GridLayout {
                                    Layout.fillWidth: true
                                    columns: 2
                                    columnSpacing: Theme.largeSpacing
                                    rowSpacing: Theme.smallSpacing

                                    Controls.Label {
                                        text: i18n("Display Name:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.TextField {
                                        id: nameInput
                                        Layout.fillWidth: true
                                        text: modelData.display_name
                                    }

                                    Controls.Label {
                                        text: i18n("Sync Interval (s):")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.SpinBox {
                                        id: intervalSpin
                                        from: 60
                                        to: 3600
                                        stepSize: 60
                                        value: modelData.sync_interval_secs
                                    }

                                    Controls.Label {
                                        text: i18n("Offline Cache:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.ComboBox {
                                        id: downloadPolicyCombo
                                        Layout.fillWidth: true
                                        readonly property var policyValues: ["bodies", "headers", "all"]
                                        model: [
                                            i18n("Bodies (90 days)"),
                                            i18n("Headers only"),
                                            i18n("Everything (with attachments)")
                                        ]
                                        currentIndex: {
                                            const idx = policyValues.indexOf(modelData.download_policy || "bodies");
                                            return idx >= 0 ? idx : 0;
                                        }
                                    }

                                    Controls.Label {
                                        text: i18n("Auto Cc:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.TextField {
                                        id: autoCcInput
                                        Layout.fillWidth: true
                                        text: modelData.auto_cc || ""
                                        placeholderText: i18n("Comma-separated Cc addresses…")
                                    }

                                    Controls.Label {
                                        text: i18n("Auto Bcc:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.TextField {
                                        id: autoBccInput
                                        Layout.fillWidth: true
                                        text: modelData.auto_bcc || ""
                                        placeholderText: i18n("Comma-separated Bcc addresses…")
                                    }

                                    Controls.Label {
                                        text: i18n("Delegated Mailbox:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.TextField {
                                        id: delegatedInput
                                        Layout.fillWidth: true
                                        text: modelData.delegated_user || ""
                                        placeholderText: i18n("Optional shared/delegated mailbox user…")
                                    }

                                    Controls.Label {
                                        text: i18n("Read Receipts:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.CheckBox {
                                        id: readReceiptCheck
                                        text: i18n("Request read receipts by default")
                                        checked: !!modelData.request_read_receipt
                                    }

                                    Controls.Label {
                                        text: i18n("Trusted TLS PEM:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignTop
                                    }
                                    Controls.TextArea {
                                        id: tlsPemInput
                                        Layout.fillWidth: true
                                        implicitHeight: 56
                                        text: modelData.custom_tls_pem || ""
                                        placeholderText: i18n("Optional custom PEM certificate (-----BEGIN CERTIFICATE-----)…")
                                    }

                                    Controls.Label {
                                        text: i18n("Signature:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignTop
                                    }
                                    Controls.TextArea {
                                        id: sigInput
                                        Layout.fillWidth: true
                                        implicitHeight: 64
                                        text: modelData.signature || ""
                                        placeholderText: i18n("Optional email signature…")
                                    }

                                    Controls.Label {
                                        text: i18n("Auto-Reply:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 12
                                        Controls.Switch {
                                            id: autoReplySwitch
                                            text: i18n("Enable Out-of-Office")
                                        }
                                        Controls.Label {
                                            text: i18n("Repeat every (days):")
                                            visible: autoReplySwitch.checked
                                        }
                                        Controls.SpinBox {
                                            id: autoReplyIntervalSpin
                                            visible: autoReplySwitch.checked
                                            from: 1
                                            to: 90
                                            value: 7
                                        }
                                    }

                                    Controls.Label {
                                        visible: autoReplySwitch.checked
                                        text: i18n("Reply Subject:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.TextField {
                                        id: autoReplySubject
                                        visible: autoReplySwitch.checked
                                        Layout.fillWidth: true
                                        placeholderText: i18n("Out of Office")
                                    }

                                    Controls.Label {
                                        visible: autoReplySwitch.checked
                                        text: i18n("Reply Message:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignTop
                                    }
                                    Controls.TextArea {
                                        id: autoReplyBody
                                        visible: autoReplySwitch.checked
                                        Layout.fillWidth: true
                                        implicitHeight: 64
                                        placeholderText: i18n("I am currently away and will reply when I return…")
                                    }
                                }

                                Component.onCompleted: accountController.loadAutoReply(modelData.id)

                                Connections {
                                    target: accountController
                                    function onAutoReplyLoaded(accId, cfg) {
                                        if (accId === modelData.id) {
                                            autoReplySwitch.checked = !!cfg.enabled
                                            autoReplySubject.text = cfg.subject || i18n("Out of Office")
                                            autoReplyBody.text = cfg.body || ""
                                            autoReplyIntervalSpin.value = cfg.interval_days || 7
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Controls.Button {
                                        text: i18n("Remove Cache")
                                        icon.name: "edit-clear-history"
                                        onClicked: accountController.clearAccountCache(modelData.id)
                                    }
                                    Controls.Button {
                                        text: i18n("Remove Account")
                                        icon.name: "edit-delete"
                                        onClicked: accountController.removeAccount(modelData.id)
                                    }
                                    Item { Layout.fillWidth: true }
                                    Controls.Button {
                                        highlighted: true
                                        text: i18n("Save")
                                        onClicked: {
                                            accountController.updateAccount(
                                                modelData.id,
                                                nameInput.text.trim(),
                                                intervalSpin.value,
                                                sigInput.text,
                                                enabledSwitch.checked,
                                                downloadPolicyCombo.policyValues[downloadPolicyCombo.currentIndex],
                                                tlsPemInput.text,
                                                delegatedInput.text.trim(),
                                                autoCcInput.text.trim(),
                                                autoBccInput.text.trim(),
                                                readReceiptCheck.checked
                                            )
                                            accountController.saveAutoReply(
                                                modelData.id,
                                                autoReplySwitch.checked,
                                                autoReplySubject.text.trim(),
                                                autoReplyBody.text,
                                                0,
                                                0,
                                                autoReplyIntervalSpin.value
                                            )
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // Named Signatures
                    Controls.Label {
                        text: i18n("Named Signatures")
                        font.bold: true
                        font.pixelSize: 15
                        color: Theme.textColor
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Controls.TextField { id: newSigName; Layout.preferredWidth: 150; placeholderText: i18n("Name (e.g. Work)") }
                        Controls.TextField { id: newSigBody; Layout.fillWidth: true; placeholderText: i18n("Signature text…") }
                        Controls.Button {
                            text: i18n("Add")
                            enabled: newSigName.text.trim().length > 0 || newSigBody.text.trim().length > 0
                            onClicked: {
                                appSettings.addNamedSignature(0, newSigName.text, newSigBody.text)
                                newSigName.text = ""
                                newSigBody.text = ""
                            }
                        }
                    }
                    Repeater {
                        model: appSettings.namedSignatures
                        delegate: RowLayout {
                            Layout.fillWidth: true
                            Controls.Label { text: modelData.name; font.bold: true; Layout.preferredWidth: 150 }
                            Controls.Label { text: modelData.body; Layout.fillWidth: true; elide: Text.ElideRight }
                            Controls.Button { text: i18n("Remove"); onClicked: appSettings.removeNamedSignature(index) }
                        }
                    }
                }
            }

            // Page 2: Notifications
            Controls.ScrollView {
                contentWidth: availableWidth
                padding: Theme.largeSpacing * 1.5
                ColumnLayout {
                    spacing: Theme.largeSpacing
                    Controls.Label { text: i18n("Notifications"); font.bold: true; font.pixelSize: 18; color: Theme.textColor }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Controls.CheckBox {
                        text: i18n("Play sound for new mail notifications")
                        checked: appSettings.notificationSound
                        onToggled: appSettings.notificationSound = checked
                    }
                    Controls.CheckBox {
                        text: i18n("Show unread count badge on system tray icon")
                        checked: appSettings.trayUnreadBadge
                        onToggled: appSettings.trayUnreadBadge = checked
                    }
                    RowLayout {
                        Controls.Label { text: i18n("Notification Scope:") }
                        Controls.ComboBox {
                            model: [i18n("All new messages"), i18n("Important / Starred only")]
                            currentIndex: appSettings.notificationScope === "important" ? 1 : 0
                            onActivated: appSettings.notificationScope = (currentIndex === 1 ? "important" : "all")
                        }
                    }
                }
            }

            // Page 3: Shortcuts
            Controls.ScrollView {
                contentWidth: availableWidth
                padding: Theme.largeSpacing * 1.5
                ColumnLayout {
                    spacing: Theme.smallSpacing
                    Controls.Label { text: i18n("Keyboard Shortcuts"); font.bold: true; font.pixelSize: 18; color: Theme.textColor }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Repeater {
                        model: [
                            { key: "N / Ctrl+N", desc: i18n("Compose new message") },
                            { key: "R / A / F", desc: i18n("Reply / Reply All / Forward") },
                            { key: "E / Delete", desc: i18n("Archive / Delete message") },
                            { key: "S / U", desc: i18n("Toggle Star / Toggle Read") },
                            { key: "J / K or ↑ / ↓", desc: i18n("Next / Previous message") },
                            { key: "Return", desc: i18n("Open selected message in new window") },
                            { key: "F6", desc: i18n("Cycle focus between Sidebar, List, and Message View") },
                            { key: "/ or Ctrl+F", desc: i18n("Focus search bar") }
                        ]
                        delegate: RowLayout {
                            Layout.fillWidth: true
                            Controls.Label { text: modelData.key; font.bold: true; Layout.preferredWidth: 160 }
                            Controls.Label { text: modelData.desc; Layout.fillWidth: true }
                        }
                    }
                }
            }

            // Page 4: Rules & Blocked Senders
            Controls.ScrollView {
                contentWidth: availableWidth
                padding: Theme.largeSpacing * 1.5
                ColumnLayout {
                    width: availableWidth
                    spacing: Theme.largeSpacing
                    Controls.Label { text: i18n("Mail Rules & Blocked Senders"); font.bold: true; font.pixelSize: 18; color: Theme.textColor }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Controls.Label { text: i18n("Active Rules (%1)", accountController.rules.length); font.bold: true }
                    Repeater {
                        model: accountController.rules
                        delegate: RowLayout {
                            Layout.fillWidth: true
                            Controls.Label { text: modelData.name; Layout.fillWidth: true }
                            Controls.Button { text: i18n("Delete"); onClicked: accountController.deleteRule(modelData.id) }
                        }
                    }
                    Controls.Label { text: i18n("Import Sieve Script:"); font.bold: true }
                    Controls.TextArea {
                        id: sieveInput
                        Layout.fillWidth: true
                        implicitHeight: 80
                        placeholderText: i18n("if header :contains \"From\" \"news@example.com\" { fileinto \"Archive\"; }")
                    }
                    Controls.Button {
                        text: i18n("Import Sieve Rules")
                        enabled: sieveInput.text.trim().length > 0
                        onClicked: {
                            accountController.importSieve(0, sieveInput.text)
                            sieveInput.text = ""
                        }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Controls.Label { text: i18n("Blocked Senders (%1)", accountController.blockedSenders.length); font.bold: true }
                    Repeater {
                        model: accountController.blockedSenders
                        delegate: RowLayout {
                            Layout.fillWidth: true
                            Controls.Label { text: modelData.email_or_domain; Layout.fillWidth: true }
                            Controls.Button { text: i18n("Unblock"); onClicked: accountController.unblockSender(modelData.id) }
                        }
                    }
                }
            }

            // Page 5: Data & Storage
            Controls.ScrollView {
                contentWidth: availableWidth
                padding: Theme.largeSpacing * 1.5
                ColumnLayout {
                    spacing: Theme.largeSpacing
                    Controls.Label { text: i18n("Data & Storage"); font.bold: true; font.pixelSize: 18; color: Theme.textColor }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Controls.Label { text: i18n("Database (%1): %2 MB", settingsDialog.storageInfo.dataDir || "", settingsDialog.storageInfo.dbMb || "0.00") }
                    Controls.Label { text: i18n("Attachment Cache (%1): %2 MB", settingsDialog.storageInfo.cacheDir || "", settingsDialog.storageInfo.cacheMb || "0.00") }
                    RowLayout {
                        spacing: Theme.largeSpacing
                        Controls.Button {
                            text: i18n("Export Database Snapshot…")
                            onClicked: {
                                dbExportDialog.currentFile = "pelliper-backup.db"
                                dbExportDialog.open()
                            }
                        }
                        Controls.Button {
                            text: i18n("Clear Attachment Cache")
                            onClicked: {
                                appSettings.deleteLocalCache()
                                settingsDialog.storageInfo = appSettings.storageStats()
                            }
                        }
                    }
                }
            }

            // Page 6: Network
            Controls.ScrollView {
                contentWidth: availableWidth
                padding: Theme.largeSpacing * 1.5
                ColumnLayout {
                    spacing: Theme.largeSpacing
                    Controls.Label { text: i18n("Network & Proxy"); font.bold: true; font.pixelSize: 18; color: Theme.textColor }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Controls.CheckBox {
                        text: i18n("Use custom proxy")
                        checked: appSettings.proxyEnabled
                        onToggled: appSettings.proxyEnabled = checked
                    }
                    GridLayout {
                        columns: 2
                        columnSpacing: Theme.largeSpacing
                        rowSpacing: Theme.smallSpacing
                        enabled: appSettings.proxyEnabled
                        Controls.Label { text: i18n("Proxy Type:") }
                        Controls.ComboBox {
                            model: ["HTTP", "SOCKS5"]
                            currentIndex: appSettings.proxyType === "socks5" ? 1 : 0
                            onActivated: appSettings.proxyType = (currentIndex === 1 ? "socks5" : "http")
                        }
                        Controls.Label { text: i18n("Host:") }
                        Controls.TextField {
                            text: appSettings.proxyHost
                            placeholderText: "127.0.0.1"
                            onEditingFinished: appSettings.proxyHost = text
                        }
                        Controls.Label { text: i18n("Port:") }
                        Controls.SpinBox {
                            from: 1
                            to: 65535
                            value: appSettings.proxyPort
                            onValueModified: appSettings.proxyPort = value
                        }
                    }
                    Controls.Label {
                        Layout.fillWidth: true
                        text: i18n("Applies to UI network requests (such as avatars and embedded web content). Mail, Calendar, and Contacts daemon sync uses system HTTP_PROXY / HTTPS_PROXY environment variables.")
                        color: Theme.disabledTextColor
                        font.pointSize: Theme.smallFont.pointSize
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // Page 7: About
            Controls.ScrollView {
                contentWidth: availableWidth
                padding: Theme.largeSpacing * 1.5
                ColumnLayout {
                    spacing: Theme.largeSpacing
                    Controls.Label { text: i18n("About Pelliper"); font.bold: true; font.pixelSize: 18; color: Theme.textColor }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Controls.Label { text: i18n("Pelliper Email Client v%1", Qt.application.version) }
                    Controls.Label { text: i18n("Independent Qt 6 / QML desktop client backed by pelliper-daemon (Rust)."); wrapMode: Text.WordWrap }
                }
            }
        }
    }

    FileDialog {
        id: dbExportDialog
        fileMode: FileDialog.SaveFile
        nameFilters: ["SQLite Database (*.db)"]
        onAccepted: appSettings.exportDatabaseSnapshot(selectedFile)
    }
}
