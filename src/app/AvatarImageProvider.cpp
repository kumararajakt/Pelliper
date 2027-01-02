#include "AvatarImageProvider.h"
#include "AppSettings.h"

#include <QCryptographicHash>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QUrl>

class AvatarImageResponse : public QQuickImageResponse
{
public:
    AvatarImageResponse(AvatarImageProvider *provider, const QString &requestId, const QSize &requestedSize)
        : m_provider(provider)
        , m_isRect(requestId.startsWith(QStringLiteral("rect/")))
        , m_email(QUrl::fromPercentEncoding(
                      (m_isRect ? requestId.mid(5) : requestId).toUtf8()).trimmed().toLower())
        , m_cacheKey((m_isRect ? QStringLiteral("rect:") : QStringLiteral("circle:")) + m_email)
        , m_targetSize(requestedSize.isValid() && requestedSize.width() > 0 ? requestedSize : QSize(72, 72))
    {
        if (m_email.isEmpty()) {
            QMetaObject::invokeMethod(this, &AvatarImageResponse::finishEmpty, Qt::QueuedConnection);
            return;
        }

        if (m_provider->m_settings
            && m_provider->m_settings->blockRemoteImages()
            && !m_provider->m_settings->isSenderTrustedForImages(m_email)) {
            QMetaObject::invokeMethod(this, &AvatarImageResponse::finishEmpty, Qt::QueuedConnection);
            return;
        }

        {
            QMutexLocker lock(&m_provider->m_mutex);
            if (m_provider->m_misses.contains(m_email)) {
                QMetaObject::invokeMethod(this, &AvatarImageResponse::finishEmpty, Qt::QueuedConnection);
                return;
            }
            if (m_provider->m_cache.contains(m_cacheKey)) {
                m_image = m_provider->m_cache.value(m_cacheKey);
                QMetaObject::invokeMethod(this, &AvatarImageResponse::finished, Qt::QueuedConnection);
                return;
            }
        }

        const QByteArray hash = QCryptographicHash::hash(m_email.toUtf8(), QCryptographicHash::Md5).toHex();
        const QUrl url(QStringLiteral("https://www.gravatar.com/avatar/%1?d=404&s=%2")
                           .arg(QString::fromLatin1(hash))
                           .arg(m_targetSize.width()));
        QNetworkRequest req(url);
        req.setTransferTimeout(5000);
        m_reply = m_provider->m_nam.get(req);
        connect(m_reply, &QNetworkReply::finished, this, &AvatarImageResponse::onReplyFinished);
    }

    ~AvatarImageResponse() override
    {
        if (m_reply) {
            m_reply->disconnect(this);
            m_reply->abort();
            m_reply->deleteLater();
            m_reply = nullptr;
        }
    }

    QQuickTextureFactory *textureFactory() const override
    {
        return m_image.isNull() ? nullptr : QQuickTextureFactory::textureFactoryForImage(m_image);
    }

    QString errorString() const override
    {
        return m_error;
    }

private:
    void finishEmpty()
    {
        m_error = QStringLiteral("No avatar");
        Q_EMIT finished();
    }

    void onReplyFinished()
    {
        if (!m_reply) {
            finishEmpty();
            return;
        }
        const int status = m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray data = m_reply->readAll();
        const auto netErr = m_reply->error();
        m_reply->deleteLater();
        m_reply = nullptr;

        if (netErr != QNetworkReply::NoError || status != 200 || data.isEmpty()) {
            QMutexLocker lock(&m_provider->m_mutex);
            if (m_provider->m_misses.size() > 2000) {
                m_provider->m_misses.clear();
            }
            m_provider->m_misses.insert(m_email);
            finishEmpty();
            return;
        }

        QImage src;
        if (!src.loadFromData(data)) {
            QMutexLocker lock(&m_provider->m_mutex);
            m_provider->m_misses.insert(m_email);
            finishEmpty();
            return;
        }

        const int side = qMax(36, m_targetSize.width());
        QImage scaled = src.scaled(side, side, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        QImage shaped(side, side, QImage::Format_ARGB32_Premultiplied);
        shaped.fill(Qt::transparent);

        QPainter p(&shaped);
        p.setRenderHint(QPainter::Antialiasing, true);
        QPainterPath path;
        if (m_isRect) {
            const qreal radius = side * 0.2;
            path.addRoundedRect(0, 0, side, side, radius, radius);
        } else {
            path.addEllipse(0, 0, side, side);
        }
        p.setClipPath(path);
        const int sx = (scaled.width() - side) / 2;
        const int sy = (scaled.height() - side) / 2;
        p.drawImage(0, 0, scaled, sx, sy, side, side);
        p.end();

        {
            QMutexLocker lock(&m_provider->m_mutex);
            if (m_provider->m_cache.size() > 500) {
                m_provider->m_cache.clear();
            }
            m_provider->m_cache.insert(m_cacheKey, shaped);
        }
        m_image = shaped;
        Q_EMIT finished();
    }

    AvatarImageProvider *m_provider = nullptr;
    bool m_isRect = false;
    QString m_email;
    QString m_cacheKey;
    QSize m_targetSize;
    QNetworkReply *m_reply = nullptr;
    QImage m_image;
    QString m_error;
};

AvatarImageProvider::AvatarImageProvider(AppSettings *settings)
    : m_settings(settings)
{
}

QQuickImageResponse *AvatarImageProvider::requestImageResponse(const QString &id, const QSize &requestedSize)
{
    return new AvatarImageResponse(this, id, requestedSize);
}

void AvatarImageProvider::clearMemoryCache()
{
    QMutexLocker lock(&m_mutex);
    m_cache.clear();
}
