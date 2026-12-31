#pragma once

#ifdef HAVE_WEBENGINE

#include <QHash>
#include <QMutex>
#include <QQueue>
#include <QString>
#include <QWebEngineUrlSchemeHandler>

class CidSchemeHandler : public QWebEngineUrlSchemeHandler
{
    Q_OBJECT
public:
    explicit CidSchemeHandler(QObject *parent = nullptr);
    void requestStarted(QWebEngineUrlRequestJob *job) override;

    static QString registerFile(const QString &localPath);
    static QString resolveToken(const QString &token);
    static void clearRegisteredFiles();

private:
    static constexpr int kMaxRegisteredFiles = 256;
    static QMutex s_mutex;
    static QHash<QString, QString> s_tokenToPath;
    static QHash<QString, QString> s_pathToToken;
    static QQueue<QString> s_insertionOrder;
};

#endif
