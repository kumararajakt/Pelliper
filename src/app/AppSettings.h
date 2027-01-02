#pragma once

#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

class AppSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString folderMode READ folderMode WRITE setFolderMode NOTIFY folderModeChanged)
    Q_PROPERTY(bool showBodyPreview READ showBodyPreview WRITE setShowBodyPreview NOTIFY showBodyPreviewChanged)
    Q_PROPERTY(int undoSendSecs READ undoSendSecs WRITE setUndoSendSecs NOTIFY undoSendSecsChanged)
    Q_PROPERTY(int windowWidth READ windowWidth WRITE setWindowWidth NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowHeight READ windowHeight WRITE setWindowHeight NOTIFY windowGeometryChanged)
    Q_PROPERTY(bool windowMaximized READ windowMaximized WRITE setWindowMaximized NOTIFY windowGeometryChanged)
    Q_PROPERTY(bool isDefaultMailClient READ isDefaultMailClient NOTIFY defaultMailClientChanged)
    Q_PROPERTY(bool blockRemoteImages READ blockRemoteImages WRITE setBlockRemoteImages NOTIFY blockRemoteImagesChanged)
    Q_PROPERTY(QStringList trustedImageSenders READ trustedImageSenders NOTIFY trustedImageSendersChanged)
    Q_PROPERTY(bool sidebarCollapsed READ sidebarCollapsed WRITE setSidebarCollapsed NOTIFY sidebarCollapsedChanged)
    Q_PROPERTY(QString rowDensity READ rowDensity WRITE setRowDensity NOTIFY rowDensityChanged)
    Q_PROPERTY(int previewLines READ previewLines WRITE setPreviewLines NOTIFY previewLinesChanged)
    Q_PROPERTY(bool groupByDate READ groupByDate WRITE setGroupByDate NOTIFY groupByDateChanged)
    Q_PROPERTY(QVariantList savedSearches READ savedSearches NOTIFY savedSearchesChanged)
    Q_PROPERTY(QStringList hiddenFolders READ hiddenFolders NOTIFY hiddenFoldersChanged)
    Q_PROPERTY(bool signatureSeparator READ signatureSeparator WRITE setSignatureSeparator NOTIFY signatureSeparatorChanged)
    Q_PROPERTY(QVariantList namedSignatures READ namedSignatures NOTIFY namedSignaturesChanged)
    Q_PROPERTY(bool attachmentReminder READ attachmentReminder WRITE setAttachmentReminder NOTIFY attachmentReminderChanged)
    Q_PROPERTY(bool spellCheckEnabled READ spellCheckEnabled WRITE setSpellCheckEnabled NOTIFY spellCheckEnabledChanged)
    Q_PROPERTY(QString markReadDelay READ markReadDelay WRITE setMarkReadDelay NOTIFY markReadDelayChanged)
    Q_PROPERTY(QString clockFormat READ clockFormat WRITE setClockFormat NOTIFY clockFormatChanged)
    Q_PROPERTY(double textScale READ textScale WRITE setTextScale NOTIFY textScaleChanged)
    Q_PROPERTY(bool closeToTray READ closeToTray WRITE setCloseToTray NOTIFY closeToTrayChanged)
    Q_PROPERTY(bool quitDaemonOnExit READ quitDaemonOnExit WRITE setQuitDaemonOnExit NOTIFY quitDaemonOnExitChanged)
    Q_PROPERTY(bool startMinimized READ startMinimized WRITE setStartMinimized NOTIFY startMinimizedChanged)
    Q_PROPERTY(bool launchAtLogin READ launchAtLogin WRITE setLaunchAtLogin NOTIFY launchAtLoginChanged)
    Q_PROPERTY(QString downloadDir READ downloadDir WRITE setDownloadDir NOTIFY downloadDirChanged)
    Q_PROPERTY(bool notificationSound READ notificationSound WRITE setNotificationSound NOTIFY notificationSoundChanged)
    Q_PROPERTY(bool trayUnreadBadge READ trayUnreadBadge WRITE setTrayUnreadBadge NOTIFY trayUnreadBadgeChanged)
    Q_PROPERTY(QString notificationScope READ notificationScope WRITE setNotificationScope NOTIFY notificationScopeChanged)
    Q_PROPERTY(bool proxyEnabled READ proxyEnabled WRITE setProxyEnabled NOTIFY proxyChanged)
    Q_PROPERTY(QString proxyType READ proxyType WRITE setProxyType NOTIFY proxyChanged)
    Q_PROPERTY(QString proxyHost READ proxyHost WRITE setProxyHost NOTIFY proxyChanged)
    Q_PROPERTY(int proxyPort READ proxyPort WRITE setProxyPort NOTIFY proxyChanged)
    Q_PROPERTY(QVariantMap shortcuts READ shortcuts NOTIFY shortcutsChanged)

public:
    explicit AppSettings(QObject *parent = nullptr);

    QString folderMode() const;
    void setFolderMode(const QString &mode);

    bool showBodyPreview() const;
    void setShowBodyPreview(bool show);

    int undoSendSecs() const;
    void setUndoSendSecs(int secs);

    int windowWidth() const;
    void setWindowWidth(int width);

    int windowHeight() const;
    void setWindowHeight(int height);

    bool windowMaximized() const;
    void setWindowMaximized(bool maximized);

    bool isDefaultMailClient() const { return m_isDefaultMailClient; }
    Q_INVOKABLE void refreshDefaultMailClient();
    Q_INVOKABLE void setAsDefaultMailClient();

    bool blockRemoteImages() const;
    void setBlockRemoteImages(bool block);
    QStringList trustedImageSenders() const;
    Q_INVOKABLE bool isSenderTrustedForImages(const QString &senderEmail) const;
    Q_INVOKABLE void trustSenderForImages(const QString &senderEmail);
    Q_INVOKABLE void untrustSenderForImages(const QString &senderEmail);

    bool sidebarCollapsed() const;
    void setSidebarCollapsed(bool collapsed);
    QString rowDensity() const;
    void setRowDensity(const QString &density);
    int previewLines() const;
    void setPreviewLines(int lines);
    bool groupByDate() const;
    void setGroupByDate(bool group);
    QVariantList savedSearches() const;
    Q_INVOKABLE void addSavedSearch(const QString &name, const QString &query);
    Q_INVOKABLE void removeSavedSearch(int index);
    QStringList hiddenFolders() const;
    Q_INVOKABLE bool isFolderHidden(const QString &fullPath) const;
    Q_INVOKABLE void toggleFolderHidden(const QString &fullPath);

    bool signatureSeparator() const;
    void setSignatureSeparator(bool sep);
    QVariantList namedSignatures() const;
    Q_INVOKABLE void addNamedSignature(qint64 accountId, const QString &name, const QString &body);
    Q_INVOKABLE void removeNamedSignature(int index);

    bool attachmentReminder() const;
    void setAttachmentReminder(bool enabled);
    bool spellCheckEnabled() const;
    void setSpellCheckEnabled(bool enabled);
    Q_INVOKABLE QStringList checkSpelling(const QString &text) const;
    Q_INVOKABLE QString shrinkImageAttachment(const QString &localPath, int maxDim = 1600) const;

    QString markReadDelay() const;
    void setMarkReadDelay(const QString &delay);
    QString clockFormat() const;
    void setClockFormat(const QString &fmt);
    double textScale() const;
    void setTextScale(double scale);
    bool closeToTray() const;
    void setCloseToTray(bool close);
    bool quitDaemonOnExit() const;
    void setQuitDaemonOnExit(bool quit);
    bool startMinimized() const;
    void setStartMinimized(bool minimized);
    bool launchAtLogin() const;
    void setLaunchAtLogin(bool launch);
    QString downloadDir() const;
    void setDownloadDir(const QString &dir);

    bool notificationSound() const;
    void setNotificationSound(bool sound);
    bool trayUnreadBadge() const;
    void setTrayUnreadBadge(bool badge);
    QString notificationScope() const;
    void setNotificationScope(const QString &scope);

    bool proxyEnabled() const;
    void setProxyEnabled(bool enabled);
    QString proxyType() const;
    void setProxyType(const QString &type);
    QString proxyHost() const;
    void setProxyHost(const QString &host);
    int proxyPort() const;
    void setProxyPort(int port);
    void applyNetworkProxy() const;

    Q_INVOKABLE QVariantMap shortcuts() const;
    Q_INVOKABLE QString shortcutFor(const QString &action) const;
    Q_INVOKABLE QString defaultShortcutFor(const QString &action) const;
    Q_INVOKABLE void setShortcut(const QString &action, const QString &sequence);
    Q_INVOKABLE void resetShortcuts();
    Q_INVOKABLE QString keyEventToSequence(int key, int modifiers) const;

    Q_INVOKABLE QVariantMap storageStats() const;
    Q_INVOKABLE bool exportDatabaseSnapshot(const QUrl &destUrl) const;
    Q_INVOKABLE void deleteLocalCache() const;
    Q_INVOKABLE bool launchCalendarApp() const;
    Q_INVOKABLE bool launchContactsApp() const;

Q_SIGNALS:
    void folderModeChanged();
    void showBodyPreviewChanged();
    void undoSendSecsChanged();
    void windowGeometryChanged();
    void defaultMailClientChanged();
    void blockRemoteImagesChanged();
    void trustedImageSendersChanged();
    void sidebarCollapsedChanged();
    void rowDensityChanged();
    void previewLinesChanged();
    void groupByDateChanged();
    void savedSearchesChanged();
    void hiddenFoldersChanged();
    void signatureSeparatorChanged();
    void namedSignaturesChanged();
    void attachmentReminderChanged();
    void spellCheckEnabledChanged();
    void markReadDelayChanged();
    void clockFormatChanged();
    void textScaleChanged();
    void closeToTrayChanged();
    void quitDaemonOnExitChanged();
    void startMinimizedChanged();
    void launchAtLoginChanged();
    void downloadDirChanged();
    void notificationSoundChanged();
    void trayUnreadBadgeChanged();
    void notificationScopeChanged();
    void proxyChanged();
    void shortcutsChanged();

private:
    QSettings m_settings;
    bool m_isDefaultMailClient = false;
};
