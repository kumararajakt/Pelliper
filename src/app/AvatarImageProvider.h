#pragma once

#include <QHash>
#include <QImage>
#include <QMutex>
#include <QQuickAsyncImageProvider>
#include <QSet>

class AvatarImageProvider : public QQuickAsyncImageProvider
{
public:
    AvatarImageProvider();
    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;

private:
    friend class AvatarImageResponse;
    QMutex m_mutex;
    QHash<QString, QImage> m_cache;
    QSet<QString> m_misses;
};
