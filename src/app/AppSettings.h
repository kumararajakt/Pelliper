#pragma once

#include <QObject>
#include <QSettings>
#include <QString>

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

Q_SIGNALS:
    void folderModeChanged();
    void showBodyPreviewChanged();
    void undoSendSecsChanged();
    void windowGeometryChanged();
    void defaultMailClientChanged();

private:
    QSettings m_settings;
    bool m_isDefaultMailClient = false;
};
