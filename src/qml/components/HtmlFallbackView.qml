import QtQuick
import QtQuick.Controls as Controls

Controls.ScrollView {
    id: fallbackRoot

    property string htmlContent: ""
    property bool richText: true

    function escapeHtml(str) {
        return (str || "")
            .replace(/&/g, "&amp;")
            .replace(/</g, "&lt;")
            .replace(/>/g, "&gt;")
            .replace(/"/g, "&quot;")
    }

    function linkifyPlainText(str) {
        let escaped = escapeHtml(str)
        escaped = escaped.replace(/(https?:\/\/[^\s<>"')]+)/gi, '<a href="$1">$1</a>')
        escaped = escaped.replace(/\b([A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,})\b/g, '<a href="mailto:$1">$1</a>')
        return "<pre style=\"white-space:pre-wrap;font-family:inherit;margin:0;\">" + escaped + "</pre>"
    }

    Controls.TextArea {
        id: textArea
        readOnly: true
        selectByMouse: true
        wrapMode: TextEdit.Wrap
        textFormat: TextEdit.RichText
        text: fallbackRoot.richText ? fallbackRoot.htmlContent : fallbackRoot.linkifyPlainText(fallbackRoot.htmlContent)
        background: null
        onLinkActivated: (link) => {
            const s = (link || "").toString().trim().toLowerCase()
            if (s.startsWith("https://") || s.startsWith("http://") || s.startsWith("mailto:")) {
                Qt.openUrlExternally(link)
            }
        }
    }
}
