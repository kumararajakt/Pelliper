#pragma once

#ifdef HAVE_WEBENGINE

#include <QWebEngineUrlSchemeHandler>

class CidSchemeHandler : public QWebEngineUrlSchemeHandler
{
    Q_OBJECT
public:
    explicit CidSchemeHandler(QObject *parent = nullptr);
    void requestStarted(QWebEngineUrlRequestJob *job) override;
};

#endif
