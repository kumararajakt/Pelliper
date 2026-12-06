import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app

Controls.Dialog {
    id: settingsDialog
    title: qsTr("Settings")
    modal: true
    anchors.centerIn: Controls.Overlay.overlay
    width: 560
    height: 520
    padding: Theme.largeSpacing
    standardButtons: Controls.Dialog.Close

    Controls.ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: settingsDialog.availableWidth
            spacing: Theme.largeSpacing

            Controls.Label {
                text: qsTr("General")
                font.bold: true
                font.pixelSize: Math.round(Theme.defaultFont.pixelSize > 0 ? Theme.defaultFont.pixelSize * 1.15 : 15)
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: Theme.largeSpacing
                rowSpacing: Theme.smallSpacing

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
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: Theme.separatorColor
            }

            Controls.Label {
                text: qsTr("Accounts")
                font.bold: true
                font.pixelSize: Math.round(Theme.defaultFont.pixelSize > 0 ? Theme.defaultFont.pixelSize * 1.15 : 15)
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
                                    enabledSwitch.checked
                                )
                            }
                        }
                    }
                }
            }
        }
    }
}
