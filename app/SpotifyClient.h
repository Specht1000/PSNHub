#pragma once
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QTcpServer>
#include <QTimer>
#include <QVariantMap>

// Spotify Web API remote control (now playing, playback, playlists, devices).
// Sign-in: Authorization Code with PKCE (no client secret), redirect to a loopback
// address on the device; from another computer the redirected address is pasted on
// the setup page. The refresh token lives in the OS vault (spechthub.vault helper).
class SpotifyClient : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool configured READ configured NOTIFY changed)
    Q_PROPERTY(bool connected READ connected NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString clientId READ clientId NOTIFY changed)
    Q_PROPERTY(QString authUrl READ authUrl NOTIFY changed)
    Q_PROPERTY(QVariantMap player READ player NOTIFY playerChanged)
    Q_PROPERTY(QVariantList playlists READ playlists NOTIFY listsChanged)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY listsChanged)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY changed)
    Q_PROPERTY(QVariantMap openList READ openList NOTIFY tracksChanged)   // {uri, name, loading, tracks: [...]}
public:
    static constexpr quint16 CallbackPort = 43821;
    SpotifyClient(QString python, QObject *parent = nullptr);
    bool configured() const { return !m_clientId.isEmpty(); }
    bool connected() const { return !m_refreshToken.isEmpty(); }
    bool busy() const { return m_busy; }
    QString error() const { return m_error; }
    QString clientId() const { return m_clientId; }
    QString authUrl() const { return m_authUrl; }
    QVariantMap player() const { return m_player; }
    QVariantList playlists() const { return m_playlists; }
    QVariantList devices() const { return m_devices; }
    bool active() const { return m_active; }
    QVariantMap openList() const { return m_openList; }
    void setActive(bool active);

    bool setClientId(const QString &id);
    Q_INVOKABLE QString beginLogin();                 // returns the Spotify authorize address
    Q_INVOKABLE bool completeLogin(const QString &redirected);
    Q_INVOKABLE void logout();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void togglePlay();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void setVolume(int percent);
    Q_INVOKABLE void seek(int positionMs);
    Q_INVOKABLE void toggleShuffle();
    Q_INVOKABLE void cycleRepeat();
    Q_INVOKABLE void playContext(const QString &uri);
    Q_INVOKABLE void transfer(const QString &deviceId);
    Q_INVOKABLE void openPlaylist(const QString &uri, const QString &name);
    Q_INVOKABLE void closePlaylist();
    Q_INVOKABLE void playTrack(const QString &contextUri, const QString &trackUri);
    static QVariantList parseTracks(const QJsonObject &json);

    // Pure helpers (tested).
    static QString challengeFor(const QByteArray &verifier);
    static QString codeFromRedirect(const QString &redirected, const QString &expectedState);
    static QVariantMap parsePlayer(const QJsonObject &json);
    static QVariantList parsePlaylists(const QJsonObject &json);
    static QVariantList parseDevices(const QJsonObject &json);
signals:
    void changed();
    void playerChanged();
    void listsChanged();
    void tracksChanged();
private:
    void loadToken();
    void saveToken(const QString &token);
    void exchange(const QByteArray &form);
    void ensureToken(std::function<void()> then);
    void api(const QByteArray &verb, const QString &path, const QByteArray &body, std::function<void(int, const QJsonObject &)> done = {});
    void command(const QByteArray &verb, const QString &path, const QByteArray &body = {});
    void play(const QJsonObject &body);
    void loadTracks(const QString &path, bool fallback);
    void fail(const QString &message);
    void acceptCallback();
    QString m_python;
    QNetworkAccessManager m_network;
    QTcpServer m_callback;
    QTimer m_poll;
    QTimer m_listsTimer;
    QString m_clientId, m_refreshToken, m_accessToken, m_error, m_authUrl, m_state;
    QByteArray m_verifier;
    qint64 m_accessExpiry = 0;
    qint64 m_pausedUntil = 0;
    bool m_busy = false, m_active = false, m_refreshing = false;
    QList<std::function<void()>> m_waiting;
    QVariantMap m_player;
    QVariantMap m_openList;
    QVariantList m_playlists, m_devices;
};
