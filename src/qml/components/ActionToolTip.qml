import QtQuick
import QtQuick.Controls as Controls

Controls.ToolTip {
    property bool active: parent !== null && parent.hovered === true && parent.down !== true
    y: parent ? parent.height + 6 : 0
    x: parent ? Math.round((parent.width - width) / 2) : 0
    margins: 6
    delay: 450
    timeout: 3500
    visible: active
}
