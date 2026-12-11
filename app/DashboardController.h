#pragma once
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantMap>
#include <QQueue>
#include <QJsonObject>
#include <QHash>

// QObject bridges native application state and QML bindings.
class DashboardController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap profile READ profile NOTIFY profileChanged)
    Q_PROPERTY(QString status READ status NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool live READ live NOTIFY stateChanged)
    Q_PROPERTY(bool demo READ demo CONSTANT)
    Q_PROPERTY(bool native READ isNative CONSTANT)
    Q_PROPERTY(QString lastUpdated READ lastUpdated NOTIFY stateChanged)
    Q_PROPERTY(QString lastTrophyTime READ lastTrophyTime NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap notification READ notification NOTIFY stateChanged)
    Q_PROPERTY(bool notificationVisible READ notificationVisible NOTIFY stateChanged)
    Q_PROPERTY(QVariantList library READ library NOTIFY libraryChanged)
    Q_PROPERTY(int libraryTotal READ libraryTotal NOTIFY libraryChanged)
    Q_PROPERTY(QVariantMap stats READ stats NOTIFY libraryChanged)
    Q_PROPERTY(QVariantMap deepStats READ deepStats NOTIFY libraryChanged)
    Q_PROPERTY(QVariantMap plan READ plan NOTIFY planChanged)
    Q_PROPERTY(QString devicePayload READ devicePayload NOTIFY libraryChanged)
    Q_PROPERTY(QVariantList trophies READ trophies NOTIFY trophiesChanged)
    Q_PROPERTY(QString trophiesTitleId READ trophiesTitleId NOTIFY trophiesChanged)
    Q_PROPERTY(QString trophiesError READ trophiesError NOTIFY trophiesChanged)
    Q_PROPERTY(bool trophiesLoading READ trophiesLoading NOTIFY trophiesChanged)
public:
    explicit DashboardController(bool demo, QString python, QObject *parent = nullptr);
    ~DashboardController() override;
    QVariantMap profile() const { return m_profile; }
    QString status() const { return m_status; }
    bool busy() const { return m_busy; }
    bool live() const { return m_live; }
    bool demo() const { return m_demo; }
    bool isNative() const { return true; }
    QString lastUpdated() const { return m_lastUpdated; }
    QString lastTrophyTime() const { return m_lastTrophyTime; }
    QVariantMap notification() const { return m_notification; }
    bool notificationVisible() const { return m_noticeTimer.isActive(); }
    QVariantList library() const { return m_library; }
    int libraryTotal() const { return m_libraryTotal; }
    QVariantMap stats() const;
    QVariantMap deepStats() const { return m_deepStats; }
    QVariantMap plan() const { return m_plan; }
    QString devicePayload() const;
    QVariantList trophies() const { return m_trophies; }
    QString trophiesTitleId() const { return m_trophiesTitleId; }
    QString trophiesError() const { return m_trophiesError; }
    bool trophiesLoading() const { return m_trophiesLoading; }
    Q_INVOKABLE void connectPsn(const QString &token, bool remember = true);
    Q_INVOKABLE void autoConnect();
    Q_INVOKABLE void forgetLogin();
    Q_INVOKABLE void loadTrophies(const QString &titleId, const QString &platform);
    Q_INVOKABLE void disconnectPsn();
    Q_INVOKABLE void openLoginHelp();
signals:
    void profileChanged();
    void stateChanged();
    void libraryChanged();
    void trophiesChanged();
    void planChanged();
    // A live (never demo) trophy was earned; type is platinum/gold/silver/bronze.
    void trophyEarned(const QString &type);
private:
    void finish(int exitCode, QProcess::ExitStatus exitStatus);
    void fail(const QString &message);
    void receive();
    void handle(const QJsonObject &message);
    void showNextNotification();
    void startHelper(const QByteArray &secret, const QStringList &extraArguments);
    void clearAccountData();
    QVariantMap m_profile;
    QString m_status = "PSN disconnected";
    QString m_python;
    QProcess m_process;
    QTimer m_timeout;
    QTimer m_cooldown;
    QTimer m_poll;
    QTimer m_noticeTimer;
    QQueue<QVariantMap> m_notifications;
    QVariantMap m_notification;
    QString m_lastUpdated;
    QString m_lastTrophyTime;
    QVariantList m_library;
    QVariantMap m_deepStats;
    QVariantMap m_plan;
    int m_libraryTotal = 0;
    QHash<QString, QVariantList> m_trophyCache;
    QVariantList m_trophies;
    QString m_trophiesTitleId;
    QString m_trophiesError;
    bool m_trophiesLoading = false;
    int m_retryMs = 60000;
    QByteArray m_output;
    QByteArray m_secret;
    bool m_busy = false;
    bool m_live = false;
    bool m_demo = false;
    bool m_active = false;
};
