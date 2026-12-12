import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app

Controls.Dialog {
    id: settingsDialog
    title: qsTr("Settings")
    modal: true
    anchors.centerIn: Controls.Overlay.overlay
    width: 680
    height: 520
    padding: 0
    standardButtons: Controls.Dialog.Close

    property int currentSection: 0

    onOpened: appSettings.refreshDefaultMailClient()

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
        { title: qsTr("General"), icon: "general" },
        { title: qsTr("Accounts"), icon: "accounts" }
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

                Repeater {
                    model: settingsDialog.sections
                    delegate: Controls.ItemDelegate {
                        id: navItem
                        Layout.fillWidth: true
                        implicitHeight: 34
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
                                        text: qsTr("Enabled")
                                        checked: modelData.enabled
                                    }
                                }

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
                                        text: qsTr("Save")
                                        onClicked: accountController.updateAccount(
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
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
