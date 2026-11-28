#include "CidSchemeHandler.h"

#ifdef HAVE_WEBENGINE

#include <QBuffer>
#include <QFile>
#include <QMimeDatabase>
#include <QWebEngineUrlRequestJob>

CidSchemeHandler::CidSchemeHandler(QObject *parent)
    : QWebEngineUrlSchemeHandler(parent)
{
}

void CidSchemeHandler::requestStarted(QWebEngineUrlRequestJob *job)
{
    const QString path = job->requestUrl().path();
    auto *file = new QFile(path, job);
    if (file->open(QIODevice::ReadOnly)) {
        const QByteArray mime = QMimeDatabase().mimeTypeForFile(path).name().toUtf8();
        job->reply(mime.isEmpty() ? QByteArrayLiteral("application/octet-stream") : mime, file);
    } else {
        job->fail(QWebEngineUrlRequestJob::UrlNotFound);
    }
}

#endif
