#pragma once
#include <QCryptographicHash>
#include <QFile>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>

class QNetworkReply;

// Device-level services kept apart from the PSN bridge: system information,
// over-the-air updates and the in-app guide reader. All network I/O is asynchronous.
class DeviceSystem : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap info READ info NOTIFY infoChanged)
    Q_PROPERTY(QString updateState READ updateState NOTIFY updateChanged)
    Q_PROPERTY(QString updateVersion READ updateVersion NOTIFY updateChanged)
    Q_PROPERTY(QString updateNotes READ updateNotes NOTIFY updateChanged)
    Q_PROPERTY(QString updateError READ updateError NOTIFY updateChanged)
    Q_PROPERTY(double updateProgress READ updateProgress NOTIFY updateChanged)
    Q_PROPERTY(QString lastCheck READ lastCheck NOTIFY updateChanged)
    Q_PROPERTY(QVariantMap guide READ guide NOTIFY guideChanged)
public:
    explicit DeviceSystem(QObject *parent = nullptr);
    QVariantMap info() const { return m_info; }
    QString updateState() const { return m_state; }
    QString updateVersion() const { return m_version; }
    QString updateNotes() const { return m_notes; }
    QString updateError() const { return m_error; }
    double updateProgress() const { return m_progress; }
    QString lastCheck() const { return m_lastCheck; }
    QVariantMap guide() const { return m_guide; }

    Q_INVOKABLE void refreshInfo();
    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void downloadUpdate();
    Q_INVOKABLE void installUpdate();
    Q_INVOKABLE void openGuide(const QString &url);
    QString manifest() const { return manifestUrl().toString(); }
    bool setManifest(const QString &url);                         // empty clears; HTTPS only
    bool stageUpload(const QString &file, const QString &version); // package sent from the setup page
    Q_INVOKABLE void closeGuide();

    // Exposed for tests: "linux-arm64", "winnt-x86_64", ...
    static QString platformKey();
    static bool isNewer(const QString &candidate, const QString &current);
signals:
    void infoChanged();
    void updateChanged();
    void guideChanged();
private:
    void setState(const QString &state, const QString &error = {});
    QUrl manifestUrl() const;
    QString stagingPath() const;
    QNetworkAccessManager m_network;
    QTimer m_dailyCheck;
    QVariantMap m_info;
    QString m_state = "idle";
    QString m_version, m_notes, m_error, m_lastCheck;
    QUrl m_packageUrl;
    QByteArray m_packageSha256;
    qint64 m_packageSize = 0;
    double m_progress = 0;
    QPointer<QNetworkReply> m_download;
    QFile m_staging;
    QCryptographicHash m_hash{QCryptographicHash::Sha256};
    QVariantMap m_guide;
    QPointer<QNetworkReply> m_guideReply;
};
