import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import com.pelliper.app

Controls.Dialog {
    id: settingsDialog
    title: qsTr("Settings")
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
        { title: qsTr("General"), icon: "general", keywords: "general theme font density clock tray autostart download daemon quit" },
        { title: qsTr("Accounts"), icon: "accounts", keywords: "accounts signature tls imap smtp oauth" },
        { title: qsTr("Notifications"), icon: "general", keywords: "notifications sound badge unread" },
        { title: qsTr("Shortcuts"), icon: "general", keywords: "shortcuts keyboard navigation" },
        { title: qsTr("Rules"), icon: "general", keywords: "rules sieve filter block sender" },
        { title: qsTr("Data & Storage"), icon: "general", keywords: "data storage cache database export" },
        { title: qsTr("Network"), icon: "general", keywords: "network proxy http socks5" }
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
                    placeholderText: qsTr("Search settings…")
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
                        text: qsTr("General")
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
                            text: qsTr("Message List:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.Switch {
                            text: qsTr("Show message body preview (Line 3)")
                            checked: appSettings.showBodyPreview
                            onToggled: appSettings.showBodyPreview = checked
                        }

                        Controls.Label {
                            text: qsTr("Folder Mode:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.ComboBox {
                            model: [qsTr("Unified"), qsTr("All Folders")]
                            currentIndex: appSettings.folderMode === "all" ? 1 : 0
                            onActivated: appSettings.folderMode = (currentIndex === 1 ? "all" : "unified")
                        }

                        Controls.Label {
                            text: qsTr("Undo Send Delay:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.ComboBox {
                            model: [qsTr("Off (0s)"), qsTr("5 seconds"), qsTr("10 seconds")]
                            currentIndex: appSettings.undoSendSecs === 10 ? 2 : (appSettings.undoSendSecs === 0 ? 0 : 1)
                            onActivated: appSettings.undoSendSecs = (currentIndex === 2 ? 10 : (currentIndex === 0 ? 0 : 5))
                        }

                        Controls.Label {
                            text: qsTr("Row Density:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.ComboBox {
                            model: [qsTr("Comfortable"), qsTr("Compact")]
                            currentIndex: appSettings.rowDensity === "compact" ? 1 : 0
                            onActivated: appSettings.rowDensity = (currentIndex === 1 ? "compact" : "comfortable")
                        }

                        Controls.Label {
                            text: qsTr("Preview Lines:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.SpinBox {
                            from: 0
                            to: 3
                            value: appSettings.previewLines
                            onValueModified: appSettings.previewLines = value
                        }

                        Controls.Label {
                            text: qsTr("Date Grouping:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.CheckBox {
                            text: qsTr("Group messages by date (Today, Yesterday, …)")
                            checked: appSettings.groupByDate
                            onToggled: appSettings.groupByDate = checked
                        }

                        Controls.Label {
                            text: qsTr("Privacy:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.CheckBox {
                            text: qsTr("Block remote images by default")
                            checked: appSettings.blockRemoteImages
                            onToggled: appSettings.blockRemoteImages = checked
                        }

                        Controls.Label {
                            text: qsTr("Mark as Read:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.ComboBox {
                            readonly property var delayKeys: ["immediately", "2s", "5s", "never"]
                            model: [qsTr("Immediately"), qsTr("After 2 seconds"), qsTr("After 5 seconds"), qsTr("Never automatically")]
                            currentIndex: Math.max(0, delayKeys.indexOf(appSettings.markReadDelay))
                            onActivated: appSettings.markReadDelay = delayKeys[currentIndex]
                        }

                        Controls.Label {
                            text: qsTr("Clock Format:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.ComboBox {
                            model: [qsTr("12-hour"), qsTr("24-hour")]
                            currentIndex: appSettings.clockFormat === "24h" ? 1 : 0
                            onActivated: appSettings.clockFormat = (currentIndex === 1 ? "24h" : "12h")
                        }

                        Controls.Label {
                            text: qsTr("Composer:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignTop
                        }
                        ColumnLayout {
                            spacing: 4
                            Controls.CheckBox {
                                text: qsTr("Warn if attachment may be missing")
                                checked: appSettings.attachmentReminder
                                onToggled: appSettings.attachmentReminder = checked
                            }
                            Controls.CheckBox {
                                text: qsTr("Enable Hunspell spell check")
                                checked: appSettings.spellCheckEnabled
                                onToggled: appSettings.spellCheckEnabled = checked
                            }
                            Controls.CheckBox {
                                text: qsTr("Prepend '-- ' before signatures")
                                checked: appSettings.signatureSeparator
                                onToggled: appSettings.signatureSeparator = checked
                            }
                        }

                        Controls.Label {
                            text: qsTr("System Tray:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignTop
                        }
                        ColumnLayout {
                            spacing: 4
                            Controls.CheckBox {
                                text: qsTr("Close window to system tray")
                                checked: appSettings.closeToTray
                                onToggled: appSettings.closeToTray = checked
                            }
                            Controls.CheckBox {
                                text: qsTr("Start minimized to tray")
                                checked: appSettings.startMinimized
                                onToggled: appSettings.startMinimized = checked
                            }
                            Controls.CheckBox {
                                text: qsTr("Launch at login")
                                checked: appSettings.launchAtLogin
                                onToggled: appSettings.launchAtLogin = checked
                            }
                            Controls.CheckBox {
                                text: qsTr("Quit background sync daemon when quitting Pelliper")
                                checked: appSettings.quitDaemonOnExit
                                onToggled: appSettings.quitDaemonOnExit = checked
                            }
                        }

                        Controls.Label {
                            text: qsTr("Download Folder:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        Controls.TextField {
                            Layout.fillWidth: true
                            text: appSettings.downloadDir
                            onEditingFinished: appSettings.downloadDir = text
                        }

                        Controls.Label {
                            text: qsTr("Default Email App:")
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }
                        RowLayout {
                            spacing: Theme.largeSpacing

                            Controls.Button {
                                visible: !appSettings.isDefaultMailClient
                                text: qsTr("Make Default")
                                onClicked: appSettings.setAsDefaultMailClient()
                            }

                            Controls.Label {
                                visible: appSettings.isDefaultMailClient
                                text: qsTr("Pelliper is your default email app")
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
                property double expandedAccountId: -1

                ColumnLayout {
                    width: accountsScroll.availableWidth
                    spacing: Theme.largeSpacing

                    Controls.Label {
                        text: qsTr("Accounts")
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
                        text: qsTr("No accounts configured yet.")
                        opacity: 0.7
                    }

                    Repeater {
                        model: accountController.accounts
                        delegate: Rectangle {
                            id: accountCard
                            readonly property bool expanded: accountsScroll.expandedAccountId === modelData.id
                            Layout.fillWidth: true
                            implicitHeight: cardCol.implicitHeight
                            radius: 6
                            color: Theme.baseColor
                            border.width: 1
                            border.color: Theme.separatorColor
                            clip: true

                            ColumnLayout {
                                id: cardCol
                                anchors {
                                    left: parent.left
                                    right: parent.right
                                    top: parent.top
                                }
                                spacing: 0

                                Rectangle {
                                    Layout.fillWidth: true
                                    implicitHeight: headerRow.implicitHeight + Theme.largeSpacing * 2
                                    color: headerMouse.containsMouse ? Theme.hoverColor : "transparent"

                                    MouseArea {
                                        id: headerMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            accountsScroll.expandedAccountId = accountCard.expanded ? -1 : modelData.id
                                        }
                                    }

                                    RowLayout {
                                        id: headerRow
                                        anchors {
                                            left: parent.left
                                            right: parent.right
                                            verticalCenter: parent.verticalCenter
                                            leftMargin: Theme.largeSpacing
                                            rightMargin: Theme.largeSpacing
                                        }
                                        spacing: Theme.mediumSpacing

                                        Image {
                                            Layout.preferredWidth: 14
                                            Layout.preferredHeight: 14
                                            sourceSize.width: 28
                                            sourceSize.height: 28
                                            fillMode: Image.PreserveAspectFit
                                            opacity: 0.75
                                            source: {
                                                const c = encodeURIComponent(Theme.textColor.toString())
                                                const path = accountCard.expanded
                                                    ? "<path d='M4 6l4 4 4-4' fill='none' stroke='" + c + "' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round'/>"
                                                    : "<path d='M6 4l4 4-4 4' fill='none' stroke='" + c + "' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round'/>"
                                                return "data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'>" + path + "</svg>"
                                            }
                                        }

                                        Controls.Label {
                                            Layout.fillWidth: true
                                            text: modelData.email
                                            font.bold: true
                                            color: Theme.textColor
                                            elide: Text.ElideRight
                                        }

                                        Controls.Switch {
                                            id: enabledSwitch
                                            text: qsTr("Enabled")
                                            checked: modelData.enabled
                                        }
                                    }
                                }

                                Rectangle {
                                    visible: accountCard.expanded
                                    Layout.fillWidth: true
                                    height: 1
                                    color: Theme.separatorColor
                                }

                                ColumnLayout {
                                    visible: accountCard.expanded
                                    Layout.fillWidth: true
                                    Layout.margins: Theme.largeSpacing
                                    spacing: Theme.smallSpacing

                                    GridLayout {
                                    Layout.fillWidth: true
                                    columns: 2
                                    columnSpacing: Theme.largeSpacing
                                    rowSpacing: Theme.smallSpacing

                                    Controls.Label {
                                        text: qsTr("Display Name:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.TextField {
                                        id: nameInput
                                        Layout.fillWidth: true
                                        text: modelData.display_name
                                    }

                                    Controls.Label {
                                        text: qsTr("Sync Interval (s):")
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
                                        text: qsTr("Offline Cache:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.ComboBox {
                                        id: downloadPolicyCombo
                                        Layout.fillWidth: true
                                        readonly property var policyValues: ["bodies", "headers", "all"]
                                        model: [
                                            qsTr("Bodies (90 days)"),
                                            qsTr("Headers only"),
                                            qsTr("Everything (with attachments)")
                                        ]
                                        currentIndex: {
                                            const idx = policyValues.indexOf(modelData.download_policy || "bodies");
                                            return idx >= 0 ? idx : 0;
                                        }
                                    }

                                    Controls.Label {
                                        text: qsTr("Auto Cc:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.TextField {
                                        id: autoCcInput
                                        Layout.fillWidth: true
                                        text: modelData.auto_cc || ""
                                        placeholderText: qsTr("Comma-separated Cc addresses…")
                                    }

                                    Controls.Label {
                                        text: qsTr("Auto Bcc:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.TextField {
                                        id: autoBccInput
                                        Layout.fillWidth: true
                                        text: modelData.auto_bcc || ""
                                        placeholderText: qsTr("Comma-separated Bcc addresses…")
                                    }

                                    Controls.Label {
                                        text: qsTr("Delegated Mailbox:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.TextField {
                                        id: delegatedInput
                                        Layout.fillWidth: true
                                        text: modelData.delegated_user || ""
                                        placeholderText: qsTr("Optional shared/delegated mailbox user…")
                                    }

                                    Controls.Label {
                                        text: qsTr("Read Receipts:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.CheckBox {
                                        id: readReceiptCheck
                                        text: qsTr("Request read receipts by default")
                                        checked: !!modelData.request_read_receipt
                                    }

                                    Controls.Label {
                                        text: qsTr("Trusted TLS PEM:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignTop
                                    }
                                    Controls.TextArea {
                                        id: tlsPemInput
                                        Layout.fillWidth: true
                                        implicitHeight: 56
                                        text: modelData.custom_tls_pem || ""
                                        placeholderText: qsTr("Optional custom PEM certificate (-----BEGIN CERTIFICATE-----)…")
                                    }

                                    Controls.Label {
                                        text: qsTr("Signature:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignTop
                                    }
                                    Controls.TextArea {
                                        id: sigInput
                                        Layout.fillWidth: true
                                        implicitHeight: 64
                                        text: modelData.signature || ""
                                        placeholderText: qsTr("Optional email signature…")
                                    }

                                    Controls.Label {
                                        text: qsTr("Auto-Reply:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 12
                                        Controls.Switch {
                                            id: autoReplySwitch
                                            text: qsTr("Enable Out-of-Office")
                                        }
                                        Controls.Label {
                                            text: qsTr("Repeat every (days):")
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
                                        text: qsTr("Reply Subject:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    Controls.TextField {
                                        id: autoReplySubject
                                        visible: autoReplySwitch.checked
                                        Layout.fillWidth: true
                                        placeholderText: qsTr("Out of Office")
                                    }

                                    Controls.Label {
                                        visible: autoReplySwitch.checked
                                        text: qsTr("Reply Message:")
                                        Layout.alignment: Qt.AlignRight | Qt.AlignTop
                                    }
                                    Controls.TextArea {
                                        id: autoReplyBody
                                        visible: autoReplySwitch.checked
                                        Layout.fillWidth: true
                                        implicitHeight: 64
                                        placeholderText: qsTr("I am currently away and will reply when I return…")
                                    }
                                }

                                Component.onCompleted: accountController.loadAutoReply(modelData.id)

                                Connections {
                                    target: accountController
                                    function onAutoReplyLoaded(accId, cfg) {
                                        if (accId === modelData.id) {
                                            autoReplySwitch.checked = !!cfg.enabled
                                            autoReplySubject.text = cfg.subject || qsTr("Out of Office")
                                            autoReplyBody.text = cfg.body || ""
                                            autoReplyIntervalSpin.value = cfg.interval_days || 7
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Controls.Button {
                                        text: qsTr("Remove Cache")
                                        icon.name: "edit-clear-history"
                                        onClicked: accountController.clearAccountCache(modelData.id)
                                    }
                                    Controls.Button {
                                        text: qsTr("Remove Account")
                                        icon.name: "edit-delete"
                                        onClicked: accountController.removeAccount(modelData.id)
                                    }
                                    Item { Layout.fillWidth: true }
                                    Controls.Button {
                                        highlighted: true
                                        palette.buttonText: Theme.highlightedTextColor
                                        palette.brightText: Theme.highlightedTextColor
                                        text: qsTr("Save")
                                        contentItem: Controls.Label {
                                            text: parent.text
                                            font: parent.font
                                            color: Theme.highlightedTextColor
                                            horizontalAlignment: Text.AlignHCenter
                                            verticalAlignment: Text.AlignVCenter
                                            elide: Text.ElideRight
                                        }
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
                    }

                    // Named Signatures
                    Controls.Label {
                        text: qsTr("Named Signatures")
                        font.bold: true
                        font.pixelSize: 15
                        color: Theme.textColor
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Controls.TextField { id: newSigName; Layout.preferredWidth: 150; placeholderText: qsTr("Name (e.g. Work)") }
                        Controls.TextField { id: newSigBody; Layout.fillWidth: true; placeholderText: qsTr("Signature text…") }
                        Controls.Button {
                            text: qsTr("Add")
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
                            Controls.Button { text: qsTr("Remove"); onClicked: appSettings.removeNamedSignature(index) }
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
                    Controls.Label { text: qsTr("Notifications"); font.bold: true; font.pixelSize: 18; color: Theme.textColor }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Controls.CheckBox {
                        text: qsTr("Play sound for new mail notifications")
                        checked: appSettings.notificationSound
                        onToggled: appSettings.notificationSound = checked
                    }
                    Controls.CheckBox {
                        text: qsTr("Show unread count badge on system tray icon")
                        checked: appSettings.trayUnreadBadge
                        onToggled: appSettings.trayUnreadBadge = checked
                    }
                    RowLayout {
                        Controls.Label { text: qsTr("Notification Scope:") }
                        Controls.ComboBox {
                            model: [qsTr("All new messages"), qsTr("Important / Starred only")]
                            currentIndex: appSettings.notificationScope === "important" ? 1 : 0
                            onActivated: appSettings.notificationScope = (currentIndex === 1 ? "important" : "all")
                        }
                    }
                }
            }

            // Page 3: Shortcuts
            Controls.ScrollView {
                id: shortcutsScroll
                contentWidth: availableWidth
                padding: Theme.largeSpacing * 1.5
                property string recordingAction: ""

                ColumnLayout {
                    width: shortcutsScroll.availableWidth
                    spacing: Theme.mediumSpacing

                    RowLayout {
                        Layout.fillWidth: true
                        Controls.Label {
                            Layout.fillWidth: true
                            text: qsTr("Keyboard Shortcuts")
                            font.bold: true
                            font.pixelSize: 18
                            color: Theme.textColor
                        }
                        Controls.Button {
                            text: qsTr("Reset All")
                            onClicked: {
                                shortcutsScroll.recordingAction = ""
                                appSettings.resetShortcuts()
                            }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }

                    Controls.Label {
                        Layout.fillWidth: true
                        text: qsTr("Click a shortcut to record a new key combination. Press Esc to cancel.")
                        color: Theme.disabledTextColor
                        font.pointSize: Theme.smallFont.pointSize
                        wrapMode: Text.WordWrap
                    }

                    Repeater {
                        model: [
                            { id: "compose", desc: qsTr("Compose new message") },
                            { id: "reply", desc: qsTr("Reply") },
                            { id: "replyAll", desc: qsTr("Reply All") },
                            { id: "forward", desc: qsTr("Forward") },
                            { id: "star", desc: qsTr("Toggle Star") },
                            { id: "toggleRead", desc: qsTr("Toggle Read / Unread") },
                            { id: "archive", desc: qsTr("Archive message") },
                            { id: "delete", desc: qsTr("Delete message") },
                            { id: "focusSearch", desc: qsTr("Focus search bar") },
                            { id: "cyclePaneFocus", desc: qsTr("Cycle focus between Sidebar, List, and Message View") },
                            { id: "settings", desc: qsTr("Open Settings") },
                            { id: "quit", desc: qsTr("Quit Pelliper") }
                        ]
                        delegate: Rectangle {
                            id: shortcutRow
                            readonly property bool isRecording: shortcutsScroll.recordingAction === modelData.id
                            readonly property string currentSeq: appSettings.shortcuts[modelData.id] || ""
                            readonly property string defaultSeq: appSettings.defaultShortcutFor(modelData.id)
                            Layout.fillWidth: true
                            implicitHeight: shortcutRowLayout.implicitHeight + Theme.smallSpacing * 2
                            radius: 6
                            color: isRecording ? Theme.hoverColor : Theme.baseColor
                            border.width: 1
                            border.color: isRecording ? Theme.highlightColor : Theme.separatorColor

                            RowLayout {
                                id: shortcutRowLayout
                                anchors {
                                    left: parent.left
                                    right: parent.right
                                    verticalCenter: parent.verticalCenter
                                    leftMargin: Theme.largeSpacing
                                    rightMargin: Theme.largeSpacing
                                }
                                spacing: Theme.mediumSpacing

                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: modelData.desc
                                    color: Theme.textColor
                                    elide: Text.ElideRight
                                }

                                Controls.Button {
                                    id: recordBtn
                                    Layout.preferredWidth: 140
                                    highlighted: shortcutRow.isRecording
                                    palette.buttonText: shortcutRow.isRecording ? Theme.highlightedTextColor : Theme.buttonTextColor
                                    palette.brightText: shortcutRow.isRecording ? Theme.highlightedTextColor : Theme.buttonTextColor
                                    text: shortcutRow.isRecording
                                        ? qsTr("Press keys…")
                                        : (shortcutRow.currentSeq.length > 0 ? shortcutRow.currentSeq : qsTr("Not set"))
                                    contentItem: Controls.Label {
                                        text: parent.text
                                        font.bold: shortcutRow.currentSeq.length > 0 || shortcutRow.isRecording
                                        color: shortcutRow.isRecording
                                            ? Theme.highlightedTextColor
                                            : (shortcutRow.currentSeq.length > 0 ? Theme.textColor : Theme.disabledTextColor)
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                        elide: Text.ElideRight
                                    }
                                    onClicked: {
                                        if (shortcutRow.isRecording) {
                                            shortcutsScroll.recordingAction = ""
                                        } else {
                                            shortcutsScroll.recordingAction = modelData.id
                                            recordBtn.forceActiveFocus()
                                        }
                                    }
                                    onActiveFocusChanged: {
                                        if (!activeFocus && shortcutRow.isRecording) {
                                            shortcutsScroll.recordingAction = ""
                                        }
                                    }
                                    Keys.onPressed: (event) => {
                                        if (!shortcutRow.isRecording) {
                                            return
                                        }
                                        event.accepted = true
                                        if (event.key === Qt.Key_Escape) {
                                            shortcutsScroll.recordingAction = ""
                                            return
                                        }
                                        const seq = appSettings.keyEventToSequence(event.key, event.modifiers)
                                        if (seq.length > 0) {
                                            appSettings.setShortcut(modelData.id, seq)
                                            shortcutsScroll.recordingAction = ""
                                        }
                                    }
                                }

                                Controls.ToolButton {
                                    visible: shortcutRow.currentSeq.length > 0
                                    implicitWidth: 26
                                    implicitHeight: 26
                                    padding: 0
                                    text: "×"
                                    Controls.ToolTip.visible: hovered
                                    Controls.ToolTip.text: qsTr("Clear shortcut")
                                    onClicked: {
                                        shortcutsScroll.recordingAction = ""
                                        appSettings.setShortcut(modelData.id, "")
                                    }
                                }

                                Controls.ToolButton {
                                    visible: shortcutRow.currentSeq !== shortcutRow.defaultSeq
                                    implicitWidth: 26
                                    implicitHeight: 26
                                    padding: 0
                                    text: "↺"
                                    Controls.ToolTip.visible: hovered
                                    Controls.ToolTip.text: qsTr("Reset to default (%1)").arg(shortcutRow.defaultSeq)
                                    onClicked: {
                                        shortcutsScroll.recordingAction = ""
                                        appSettings.setShortcut(modelData.id, shortcutRow.defaultSeq)
                                    }
                                }
                            }
                        }
                    }

                    Controls.Label {
                        Layout.fillWidth: true
                        Layout.topMargin: Theme.smallSpacing
                        text: qsTr("List navigation: ↑ / ↓, Home / End, Page Up / Page Down.")
                        color: Theme.disabledTextColor
                        font.pointSize: Theme.smallFont.pointSize
                        wrapMode: Text.WordWrap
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
                    Controls.Label { text: qsTr("Mail Rules & Blocked Senders"); font.bold: true; font.pixelSize: 18; color: Theme.textColor }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Controls.Label { text: qsTr("Active Rules (%1)").arg(accountController.rules.length); font.bold: true }
                    Repeater {
                        model: accountController.rules
                        delegate: RowLayout {
                            Layout.fillWidth: true
                            Controls.Label { text: modelData.name; Layout.fillWidth: true }
                            Controls.Button { text: qsTr("Delete"); onClicked: accountController.deleteRule(modelData.id) }
                        }
                    }
                    Controls.Label { text: qsTr("Import Sieve Script:"); font.bold: true }
                    Controls.TextArea {
                        id: sieveInput
                        Layout.fillWidth: true
                        implicitHeight: 80
                        placeholderText: qsTr("if header :contains \"From\" \"news@example.com\" { fileinto \"Archive\"; }")
                    }
                    Controls.Button {
                        text: qsTr("Import Sieve Rules")
                        enabled: sieveInput.text.trim().length > 0
                        onClicked: {
                            accountController.importSieve(0, sieveInput.text)
                            sieveInput.text = ""
                        }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Controls.Label { text: qsTr("Blocked Senders (%1)").arg(accountController.blockedSenders.length); font.bold: true }
                    Repeater {
                        model: accountController.blockedSenders
                        delegate: RowLayout {
                            Layout.fillWidth: true
                            Controls.Label { text: modelData.email_or_domain; Layout.fillWidth: true }
                            Controls.Button { text: qsTr("Unblock"); onClicked: accountController.unblockSender(modelData.id) }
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
                    Controls.Label { text: qsTr("Data & Storage"); font.bold: true; font.pixelSize: 18; color: Theme.textColor }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Controls.Label { text: qsTr("Database (%1): %2 MB").arg(settingsDialog.storageInfo.dataDir || "").arg(settingsDialog.storageInfo.dbMb || "0.00") }
                    Controls.Label { text: qsTr("Attachment Cache (%1): %2 MB").arg(settingsDialog.storageInfo.cacheDir || "").arg(settingsDialog.storageInfo.cacheMb || "0.00") }
                    RowLayout {
                        spacing: Theme.largeSpacing
                        Controls.Button {
                            text: qsTr("Export Database Snapshot…")
                            onClicked: {
                                dbExportDialog.currentFile = "pelliper-backup.db"
                                dbExportDialog.open()
                            }
                        }
                        Controls.Button {
                            text: qsTr("Clear Attachment Cache")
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
                    Controls.Label { text: qsTr("Network & Proxy"); font.bold: true; font.pixelSize: 18; color: Theme.textColor }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }
                    Controls.CheckBox {
                        text: qsTr("Use custom proxy")
                        checked: appSettings.proxyEnabled
                        onToggled: appSettings.proxyEnabled = checked
                    }
                    GridLayout {
                        columns: 2
                        columnSpacing: Theme.largeSpacing
                        rowSpacing: Theme.smallSpacing
                        enabled: appSettings.proxyEnabled
                        Controls.Label { text: qsTr("Proxy Type:") }
                        Controls.ComboBox {
                            model: ["HTTP", "SOCKS5"]
                            currentIndex: appSettings.proxyType === "socks5" ? 1 : 0
                            onActivated: appSettings.proxyType = (currentIndex === 1 ? "socks5" : "http")
                        }
                        Controls.Label { text: qsTr("Host:") }
                        Controls.TextField {
                            text: appSettings.proxyHost
                            placeholderText: "127.0.0.1"
                            onEditingFinished: appSettings.proxyHost = text
                        }
                        Controls.Label { text: qsTr("Port:") }
                        Controls.SpinBox {
                            from: 1
                            to: 65535
                            value: appSettings.proxyPort
                            onValueModified: appSettings.proxyPort = value
                        }
                    }
                    Controls.Label {
                        Layout.fillWidth: true
                        text: qsTr("Applies to UI network requests (such as avatars and embedded web content). Mail, Calendar, and Contacts daemon sync uses system HTTP_PROXY / HTTPS_PROXY environment variables.")
                        color: Theme.disabledTextColor
                        font.pointSize: Theme.smallFont.pointSize
                        wrapMode: Text.WordWrap
                    }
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
