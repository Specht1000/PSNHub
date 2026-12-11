#include "ConfigServer.h"
#include "DashboardController.h"
#include "DeviceSystem.h"
#include "SpotifyClient.h"
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkInterface>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>

namespace {
constexpr qint64 MaxHeaders = 16 * 1024;
constexpr qint64 MaxBody = 64 * 1024;
constexpr qint64 MaxUpload = 512ll * 1024 * 1024;

QByteArray randomHex(int bytes) {
    QByteArray raw(bytes, Qt::Uninitialized);
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(raw.data()), bytes / 4);
    return raw.toHex();
}

QByteArray cookie(const QHash<QByteArray, QByteArray> &headers) {
    for (const auto &part : headers.value("cookie").split(';')) {
        const auto pair = part.trimmed();
        if (pair.startsWith("sh_session=")) return pair.mid(11);
    }
    return {};
}
}  // namespace

ConfigServer::ConfigServer(DashboardController *dashboard, DeviceSystem *device, QObject *parent)
    : QObject(parent), m_dashboard(dashboard), m_device(device) {
    newCode();
    connect(&m_server, &QTcpServer::newConnection, this, &ConfigServer::accept);
}

bool ConfigServer::start(quint16 port) {
    const bool ok = m_server.listen(QHostAddress::Any, port);
    emit changed();
    return ok;
}

void ConfigServer::newCode() {
    m_code = QString::number(QRandomGenerator::system()->bounded(100000, 1000000));
    m_sessions.clear();  // a new code signs every browser out
    emit changed();
}

QStringList ConfigServer::addresses() const {
    QStringList list;
    if (!m_server.isListening()) return list;
    for (const auto &address : QNetworkInterface::allAddresses()) {
        if (address.protocol() == QAbstractSocket::IPv4Protocol && !address.isLoopback() && !address.isLinkLocal())
            list << QStringLiteral("http://%1:%2").arg(address.toString()).arg(m_server.serverPort());
    }
    return list;
}

void ConfigServer::accept() {
    while (auto *socket = m_server.nextPendingConnection()) {
        m_requests.insert(socket, Request{});
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { read(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
            auto request = m_requests.take(socket);
            if (request.upload) { request.upload->remove(); delete request.upload; }
            socket->deleteLater();
        });
        QTimer::singleShot(10 * 60 * 1000, socket, [socket] { socket->abort(); });  // slow or idle clients
    }
}

void ConfigServer::read(QTcpSocket *socket) {
    if (!m_requests.contains(socket)) return;
    auto &request = m_requests[socket];
    if (!request.headersDone) {
        request.buffer += socket->readAll();
        const auto end = request.buffer.indexOf("\r\n\r\n");
        if (end < 0) {
            if (request.buffer.size() > MaxHeaders) reply(socket, 431, "text/plain", "Headers too large");
            return;
        }
        const auto lines = request.buffer.left(end).split('\n');
        const auto first = lines.value(0).trimmed().split(' ');
        if (first.size() < 2) { reply(socket, 400, "text/plain", "Bad request"); return; }
        request.method = first[0];
        request.path = first[1];
        for (int i = 1; i < lines.size(); ++i) {
            const auto colon = lines[i].indexOf(':');
            if (colon > 0) request.headers.insert(lines[i].left(colon).trimmed().toLower(), lines[i].mid(colon + 1).trimmed());
        }
        request.length = request.headers.value("content-length", "0").toLongLong();
        request.headersDone = true;
        request.buffer = request.buffer.mid(end + 4);
        const bool upload = request.path == "/api/update/upload";
        if (request.length < 0 || request.length > (upload ? MaxUpload : MaxBody)) {
            reply(socket, 413, "text/plain", "Too large"); return;
        }
        if (upload) {
            // Only paired browsers may stream a package to disk.
            if (!authorised(request)) { json(socket, 401, {{"error", "pair"}}); return; }
            const auto dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/updates";
            QDir().mkpath(dir);
            request.upload = new QFile(dir + "/upload.part");
            if (!request.upload->open(QIODevice::WriteOnly | QIODevice::Truncate)) { json(socket, 500, {{"error", "storage"}}); return; }
        }
    } else {
        request.buffer += socket->readAll();
    }
    if (request.upload) {
        request.received += request.buffer.size();
        request.upload->write(request.buffer);
        request.buffer.clear();
        if (request.received < request.length) return;
        request.upload->close();
        handle(socket, request, {});
        return;
    }
    if (request.buffer.size() < request.length) return;
    handle(socket, request, request.buffer.left(request.length));
}

bool ConfigServer::authorised(const Request &request) const {
    const auto session = cookie(request.headers);
    if (session.isEmpty() || !m_sessions.contains(session)) return false;
    // State-changing calls must carry the custom header (blocks cross-site requests).
    return request.method == "GET" || request.headers.value("x-spechthub") == "1";
}

QVariantMap ConfigServer::status() const {
    QVariantMap data;
    if (m_device) {
        data["info"] = m_device->info();
        data["update"] = QVariantMap{{"state", m_device->updateState()}, {"version", m_device->updateVersion()},
                                     {"notes", m_device->updateNotes()}, {"error", m_device->updateError()},
                                     {"progress", m_device->updateProgress()}, {"manifest", m_device->manifest()}};
    }
    if (m_dashboard) {
        data["psn"] = QVariantMap{{"status", m_dashboard->status()}, {"live", m_dashboard->live()}, {"busy", m_dashboard->busy()},
                                  {"onlineId", m_dashboard->profile().value("onlineId")}};
    }
    if (m_spotify) {
        data["spotify"] = QVariantMap{{"configured", m_spotify->configured()}, {"connected", m_spotify->connected()},
                                      {"error", m_spotify->error()}, {"clientId", m_spotify->clientId()},
                                      {"redirect", QStringLiteral("http://127.0.0.1:%1/callback").arg(SpotifyClient::CallbackPort)}};
    }
    if (m_window) {
        data["theme"] = m_window->property("theme");
        data["lang"] = m_window->property("lang");
    }
    return data;
}

void ConfigServer::handle(QTcpSocket *socket, Request &request, const QByteArray &body) {
    const QByteArray path = QUrl(QString::fromLatin1(request.path)).path().toLatin1();
    if (request.method == "GET" && (path == "/" || path == "/index.html")) {
        QFile page(":/spechthub/web/index.html");
        page.open(QIODevice::ReadOnly);
        reply(socket, 200, "text/html; charset=utf-8", page.readAll());
        return;
    }
    const auto input = QJsonDocument::fromJson(body).object();
    if (request.method == "POST" && path == "/api/pair") {
        if (m_lockout.isValid() && m_lockout.elapsed() < 60000) { json(socket, 429, {{"error", "wait"}}); return; }
        if (request.headers.value("x-spechthub") != "1" || input.value("code").toString() != m_code) {
            if (++m_failures >= 5) { m_failures = 0; m_lockout.start(); }
            json(socket, 403, {{"error", "code"}});
            return;
        }
        m_failures = 0;
        const auto session = randomHex(32);
        m_sessions.insert(session);
        json(socket, 200, {{"ok", true}}, "Set-Cookie: sh_session=" + session + "; HttpOnly; SameSite=Strict; Path=/\r\n");
        return;
    }
    if (!path.startsWith("/api/")) { reply(socket, 404, "text/plain", "Not found"); return; }
    if (!authorised(request)) { json(socket, 401, {{"error", "pair"}}); return; }

    if (request.method == "GET" && path == "/api/status") { json(socket, 200, status()); return; }
    if (request.method != "POST") { json(socket, 405, {{"error", "method"}}); return; }

    if (path == "/api/settings") {
        const auto theme = input.value("theme").toString(), lang = input.value("lang").toString();
        if (m_window && QStringList{"black", "blue", "white"}.contains(theme)) m_window->setProperty("theme", theme);
        if (m_window && QStringList{"pt", "en"}.contains(lang)) m_window->setProperty("lang", lang);
        if (input.contains("updateUrl") && m_device && !m_device->setManifest(input.value("updateUrl").toString())) {
            json(socket, 400, {{"error", "updateUrl"}}); return;
        }
    } else if (path == "/api/psn/login") {
        // The sign-in token is handed to the helper and never stored or logged here.
        static const QRegularExpression token("^[A-Za-z0-9]{64}$");
        const auto npsso = input.value("npsso").toString().trimmed();
        if (!token.match(npsso).hasMatch()) { json(socket, 400, {{"error", "npsso"}}); return; }
        if (m_dashboard) m_dashboard->connectPsn(npsso, input.value("remember").toBool(true));
    } else if (path == "/api/psn/disconnect") {
        if (m_dashboard) m_dashboard->disconnectPsn();
    } else if (path == "/api/psn/forget") {
        if (m_dashboard) m_dashboard->forgetLogin();
    } else if (path == "/api/update/check") {
        if (m_device) m_device->checkForUpdates();
    } else if (path == "/api/update/download") {
        if (m_device) m_device->downloadUpdate();
    } else if (path == "/api/update/install") {
        if (m_device) m_device->installUpdate();
    } else if (path == "/api/update/upload") {
        const auto version = QString::fromLatin1(request.headers.value("x-version"));
        const QString file = request.upload ? request.upload->fileName() : QString();
        delete request.upload;
        request.upload = nullptr;
        if (!m_device || !m_device->stageUpload(file, version)) { QFile::remove(file); json(socket, 400, {{"error", "package"}}); return; }
    } else if (path == "/api/spotify/client") {
        if (!m_spotify || !m_spotify->setClientId(input.value("clientId").toString().trimmed())) { json(socket, 400, {{"error", "clientId"}}); return; }
    } else if (path == "/api/spotify/login") {
        const auto url = m_spotify ? m_spotify->beginLogin() : QString();
        if (url.isEmpty()) { json(socket, 400, {{"error", "clientId"}}); return; }
        auto data = status();
        data["authUrl"] = url;
        json(socket, 200, data);
        return;
    } else if (path == "/api/spotify/callback") {
        if (!m_spotify || !m_spotify->completeLogin(input.value("url").toString())) { json(socket, 400, {{"error", "redirect"}}); return; }
    } else if (path == "/api/spotify/logout") {
        if (m_spotify) m_spotify->logout();
    } else if (path == "/api/logout") {
        m_sessions.remove(cookie(request.headers));
    } else {
        json(socket, 404, {{"error", "route"}});
        return;
    }
    json(socket, 200, status());
}

void ConfigServer::json(QTcpSocket *socket, int status, const QVariantMap &data, const QByteArray &extra) {
    reply(socket, status, "application/json", QJsonDocument(QJsonObject::fromVariantMap(data)).toJson(QJsonDocument::Compact), extra);
}

void ConfigServer::reply(QTcpSocket *socket, int status, const QByteArray &type, const QByteArray &body, const QByteArray &extra) {
    static const QHash<int, QByteArray> reasons{{200, "OK"}, {400, "Bad Request"}, {401, "Unauthorized"}, {403, "Forbidden"},
        {404, "Not Found"}, {405, "Method Not Allowed"}, {413, "Payload Too Large"}, {429, "Too Many Requests"},
        {431, "Request Header Fields Too Large"}, {500, "Internal Server Error"}};
    QByteArray head = "HTTP/1.1 " + QByteArray::number(status) + " " + reasons.value(status, "Error") + "\r\n"
        "Content-Type: " + type + "\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\n"
        "Cache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\n"
        "Content-Security-Policy: default-src 'self'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src https: data:\r\n"
        "Connection: close\r\n" + extra + "\r\n";
    auto finished = m_requests.take(socket);
    if (finished.upload) { finished.upload->remove(); delete finished.upload; }
    socket->write(head + body);
    socket->disconnectFromHost();
}

void ConfigServer::setSpotify(SpotifyClient *spotify) { m_spotify = spotify; }
