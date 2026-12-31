import QtQuick
import QtWebEngine
import com.pelliper.app

Item {
    id: webRoot

    readonly property bool isDarkTheme: Theme.backgroundColor.hslLightness < 0.5
    property string htmlContent: ""
    property bool richText: true
    property bool allowRemoteImages: false
    property bool forceOriginalColors: false
    readonly property bool hasRemoteImages: /(<img\b[^>]*\bsrc\s*=\s*["']?\s*https?:\/\/|url\(\s*["']?\s*https?:\/\/)/i.test(htmlContent || "")

    function isSafeExternalUrl(url) {
        const s = (url || "").toString().trim().toLowerCase()
        return s.startsWith("https://") || s.startsWith("http://") || s.startsWith("mailto:")
    }

    function reloadHtml() {
        const body = htmlContent || ""
        const imgSrc = allowRemoteImages
            ? "data: pelliper-cid: https: http:"
            : "data: pelliper-cid:"
        const csp = "<meta http-equiv=\"Content-Security-Policy\" content=\"default-src 'none'; style-src 'unsafe-inline'; img-src " + imgSrc + ";\">"
        const wrapped = "<!DOCTYPE html><html><head><meta charset=\"utf-8\">" + csp
            + "<style>html,body{background:#ffffff;color:#1b2420;margin:0;padding:12px;"
            + "font-family:system-ui,-apple-system,sans-serif;overflow-wrap:break-word;}"
            + "img{max-width:100%;height:auto;}</style></head><body>"
            + body + "</body></html>"
        webView.loadHtml(wrapped, "pelliper-cid:///")
    }

    onHtmlContentChanged: reloadHtml()
    onAllowRemoteImagesChanged: reloadHtml()
    Component.onCompleted: reloadHtml()

    WebEngineView {
        id: webView
        anchors.fill: parent
        backgroundColor: (webRoot.isDarkTheme && !webRoot.forceOriginalColors) ? Theme.backgroundColor : "#ffffff"
        settings.forceDarkMode: webRoot.isDarkTheme && !webRoot.forceOriginalColors
        settings.javascriptEnabled: false
        settings.localContentCanAccessRemoteUrls: webRoot.allowRemoteImages
        settings.localContentCanAccessFileUrls: false

        onNavigationRequested: (request) => {
            if (request.navigationType === WebEngineNavigationRequest.LinkClickedNavigation) {
                request.reject()
                if (webRoot.isSafeExternalUrl(request.url)) {
                    Qt.openUrlExternally(request.url)
                }
            }
        }

        onNewWindowRequested: (request) => {
            if (webRoot.isSafeExternalUrl(request.requestedUrl)) {
                Qt.openUrlExternally(request.requestedUrl)
            }
        }
    }
}
