import QtQuick
import QtWebEngine
import org.kde.kirigami as Kirigami

Item {
    id: webRoot

    readonly property bool isDarkTheme: Kirigami.Theme.backgroundColor.hslLightness < 0.5
    property string htmlContent: ""
    property bool richText: true

    function reloadHtml() {
        const body = htmlContent || ""
        const wrapped = "<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
            + "<style>html,body{background:#ffffff;color:#1b2420;margin:0;padding:12px;"
            + "font-family:system-ui,-apple-system,sans-serif;overflow-wrap:break-word;}"
            + "img{max-width:100%;height:auto;}</style></head><body>"
            + body + "</body></html>"
        webView.loadHtml(wrapped, "pelliper-cid:///")
    }

    onHtmlContentChanged: reloadHtml()
    Component.onCompleted: reloadHtml()

    WebEngineView {
        id: webView
        anchors.fill: parent
        backgroundColor: webRoot.isDarkTheme ? Kirigami.Theme.backgroundColor : "#ffffff"
        settings.forceDarkMode: webRoot.isDarkTheme
        settings.javascriptEnabled: false
        settings.localContentCanAccessRemoteUrls: true
        settings.localContentCanAccessFileUrls: true

        onNavigationRequested: (request) => {
            if (request.navigationType === WebEngineNavigationRequest.LinkClickedNavigation) {
                request.reject()
                Qt.openUrlExternally(request.url)
            }
        }

        onNewWindowRequested: (request) => {
            Qt.openUrlExternally(request.requestedUrl)
        }
    }
}
