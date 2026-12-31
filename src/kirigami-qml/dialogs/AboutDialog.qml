import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Controls.Dialog {
    id: aboutDialog
    modal: true
    anchors.centerIn: Controls.Overlay.overlay
    width: 310
    height: 340
    padding: 0
    header: null
    footer: null
    standardButtons: Controls.Dialog.NoButton

    background: Rectangle {
        radius: 14
        color: Kirigami.Theme.backgroundColor
        border.width: 1
        border.color: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.14)
    }

    contentItem: Item {
        anchors.fill: parent

        Controls.ToolButton {
            id: closeBtn
            anchors {
                top: parent.top
                left: parent.left
                topMargin: 12
                leftMargin: 12
            }
            width: 24
            height: 24
            padding: 0
            onClicked: aboutDialog.close()

            background: Rectangle {
                radius: 12
                color: closeBtn.hovered
                    ? Kirigami.ColorUtils.tintWithAlpha(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.18)
                    : Kirigami.ColorUtils.tintWithAlpha(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.10)
                border.width: 1
                border.color: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.14)
            }

            contentItem: Controls.Label {
                text: "×"
                color: Kirigami.Theme.textColor
                font.pixelSize: 15
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }

        ColumnLayout {
            anchors.centerIn: parent
            width: parent.width - 48
            spacing: 12

            Image {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 92
                Layout.preferredHeight: 92
                sourceSize.width: 184
                sourceSize.height: 184
                source: "qrc:/icons/pelliper.svg"
                fillMode: Image.PreserveAspectFit
            }

            Controls.Label {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 4
                text: i18n("Pelliper")
                color: Kirigami.Theme.textColor
                font.bold: true
                font.pixelSize: 22
            }

            Controls.Label {
                Layout.alignment: Qt.AlignHCenter
                text: i18n("Version %1", Qt.application.version)
                color: Kirigami.Theme.disabledTextColor
                font.pixelSize: 12
            }

            Controls.Label {
                Layout.fillWidth: true
                text: i18n("Independent Qt/Kirigami email client backed by pelliper-daemon.")
                color: Kirigami.Theme.disabledTextColor
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pixelSize: 13
            }

            Controls.Label {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 6
                text: "https://github.com/kumararajakt/Pelliper"
                color: Kirigami.Theme.linkColor
                font.underline: true
                font.pixelSize: 14

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: Qt.openUrlExternally("https://github.com/kumararajakt/Pelliper")
                }
            }
        }
    }
}
