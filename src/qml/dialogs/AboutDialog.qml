import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app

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
        color: Theme.baseColor
        border.width: 1
        border.color: Theme.separatorColor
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
                    ? (Theme.isDark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(0, 0, 0, 0.14))
                    : (Theme.isDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(0, 0, 0, 0.08))
                border.width: 1
                border.color: Theme.separatorColor
            }

            contentItem: Controls.Label {
                text: "×"
                color: Theme.textColor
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
                text: qsTr("Pelliper")
                color: Theme.textColor
                font.bold: true
                font.pixelSize: 22
            }

            Controls.Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("Version %1").arg(Qt.application.version)
                color: Theme.disabledTextColor
                font.pixelSize: 12
            }

            Controls.Label {
                Layout.fillWidth: true
                text: qsTr("Independent Qt email client backed by pelliper-daemon.")
                color: Theme.disabledTextColor
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pixelSize: 13
            }

            Controls.Label {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 6
                text: "https://github.com/kumararajakt/Pelliper"
                color: Theme.linkColor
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
