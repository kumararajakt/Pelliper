#pragma once

#include <QHash>
#include <QImage>
#include <QMutex>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QQuickAsyncImageProvider>
#include <QSet>

class AppSettings;

class AvatarImageProvider : public QQuickAsyncImageProvider
{
public:
    explicit AvatarImageProvider(AppSettings *settings = nullptr);
    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;
    void clearMemoryCache();

private:
    friend class AvatarImageResponse;
    QPointer<AppSettings> m_settings;
    QNetworkAccessManager m_nam;
    QMutex m_mutex;
    QHash<QString, QImage> m_cache;
    QSet<QString> m_misses;
};
