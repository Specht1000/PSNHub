#pragma once
#include <QDateTime>
#include <QElapsedTimer>
#include <QFile>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QTcpServer>

class DashboardController;
class DeviceSystem;
class SpotifyClient;
class QTcpSocket;

// Local-network setup page: http://<device>:8080 from a PC or phone on the same Wi-Fi.
// Access needs the 6-digit code shown on the device screen; a session cookie follows.
// Changing requests also need the X-SpechtHub header, which other web sites cannot send
// (no CORS), so a page elsewhere cannot act through the owner's browser.
class ConfigServer : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString code READ code NOTIFY changed)
    Q_PROPERTY(QStringList addresses READ addresses NOTIFY changed)
    Q_PROPERTY(bool running READ running NOTIFY changed)
public:
    ConfigServer(DashboardController *dashboard, DeviceSystem *device, QObject *parent = nullptr);
    bool start(quint16 port);
    void setWindow(QObject *window) { m_window = window; }
    void setSpotify(SpotifyClient *spotify);
    QString code() const { return m_code; }
    QStringList addresses() const;
    bool running() const { return m_server.isListening(); }
    Q_INVOKABLE void newCode();
    quint16 port() const { return m_server.serverPort(); }
signals:
    void changed();
private:
    struct Request {
        QByteArray buffer, method, path;
        QHash<QByteArray, QByteArray> headers;
        qint64 length = -1, received = 0;
        bool headersDone = false;
        QFile *upload = nullptr;
    };
    void accept();
    void read(QTcpSocket *socket);
    void handle(QTcpSocket *socket, Request &request, const QByteArray &body);
    void reply(QTcpSocket *socket, int status, const QByteArray &type, const QByteArray &body, const QByteArray &extra = {});
    void json(QTcpSocket *socket, int status, const QVariantMap &data, const QByteArray &extra = {});
    bool authorised(const Request &request) const;
    QVariantMap status() const;
    QTcpServer m_server;
    QHash<QTcpSocket *, Request> m_requests;
    QPointer<DashboardController> m_dashboard;
    QPointer<DeviceSystem> m_device;
    QPointer<QObject> m_window;
    QPointer<SpotifyClient> m_spotify;
    QString m_code;
    QSet<QByteArray> m_sessions;
    int m_failures = 0;
    QElapsedTimer m_lockout;
};
