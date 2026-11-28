import QtQuick
import QtQuick.Controls as Controls

Controls.ScrollView {
    id: fallbackRoot

    property string htmlContent: ""
    property bool richText: true

    Controls.TextArea {
        readOnly: true
        wrapMode: TextEdit.Wrap
        textFormat: fallbackRoot.richText ? TextEdit.RichText : TextEdit.PlainText
        text: fallbackRoot.htmlContent
        background: null
    }
}
