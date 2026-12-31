#include "CidSchemeHandler.h"

#ifdef HAVE_WEBENGINE

#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QMutexLocker>
#include <QUuid>
#include <QWebEngineUrlRequestJob>

QMutex CidSchemeHandler::s_mutex;
QHash<QString, QString> CidSchemeHandler::s_tokenToPath;
QHash<QString, QString> CidSchemeHandler::s_pathToToken;
QQueue<QString> CidSchemeHandler::s_insertionOrder;

CidSchemeHandler::CidSchemeHandler(QObject *parent)
    : QWebEngineUrlSchemeHandler(parent)
{
}

QString CidSchemeHandler::registerFile(const QString &localPath)
{
    const QFileInfo fi(localPath);
    const QString canonicalPath = fi.canonicalFilePath();
    if (canonicalPath.isEmpty() || !fi.isFile() || !fi.isReadable()) {
        return {};
    }

    QMutexLocker lock(&s_mutex);
    const auto existing = s_pathToToken.constFind(canonicalPath);
    if (existing != s_pathToToken.constEnd()) {
        return existing.value();
    }

    while (s_tokenToPath.size() >= kMaxRegisteredFiles && !s_insertionOrder.isEmpty()) {
        const QString oldestToken = s_insertionOrder.dequeue();
        const QString removedPath = s_tokenToPath.take(oldestToken);
        if (!removedPath.isEmpty()) {
            s_pathToToken.remove(removedPath);
        }
    }

    const QString token = QUuid::createUuid().toString(QUuid::Id128);
    s_tokenToPath.insert(token, canonicalPath);
    s_pathToToken.insert(canonicalPath, token);
    s_insertionOrder.enqueue(token);
    return token;
}

QString CidSchemeHandler::resolveToken(const QString &token)
{
    if (token.isEmpty()) {
        return {};
    }
    QMutexLocker lock(&s_mutex);
    return s_tokenToPath.value(token);
}

void CidSchemeHandler::clearRegisteredFiles()
{
    QMutexLocker lock(&s_mutex);
    s_tokenToPath.clear();
    s_pathToToken.clear();
    s_insertionOrder.clear();
}

void CidSchemeHandler::requestStarted(QWebEngineUrlRequestJob *job)
{
    QString token = job->requestUrl().path();
    if (token.startsWith(QLatin1Char('/'))) {
        token.remove(0, 1);
    }

    const QString path = resolveToken(token);
    if (path.isEmpty()) {
        job->fail(QWebEngineUrlRequestJob::UrlNotFound);
        return;
    }

    auto *file = new QFile(path, job);
    if (file->open(QIODevice::ReadOnly)) {
        const QByteArray mime = QMimeDatabase().mimeTypeForFile(path).name().toUtf8();
        job->reply(mime.isEmpty() ? QByteArrayLiteral("application/octet-stream") : mime, file);
    } else {
        job->fail(QWebEngineUrlRequestJob::UrlNotFound);
    }
}

#endif
