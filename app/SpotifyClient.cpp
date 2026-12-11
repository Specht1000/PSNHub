#include "SpotifyClient.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QProcess>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSettings>
#include <QTcpSocket>
#include <QUrlQuery>

#ifndef SPECHTHUB_SOURCE_DIR
#define SPECHTHUB_SOURCE_DIR "."
#endif

namespace {
const QString Accounts = QStringLiteral("https://accounts.spotify.com");
const QString Api = QStringLiteral("https://api.spotify.com/v1");
const QString Scopes = QStringLiteral("user-read-playback-state user-modify-playback-state user-read-currently-playing "
                                      "playlist-read-private playlist-read-collaborative");

QString redirectUri() { return QStringLiteral("http://127.0.0.1:%1/callback").arg(SpotifyClient::CallbackPort); }

QByteArray randomUrlSafe(int bytes) {
    QByteArray raw(bytes, Qt::Uninitialized);
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(raw.data()), bytes / 4);
    return raw.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
}

QString imageOf(const QJsonValue &images) {
    const auto list = images.toArray();
    if (list.isEmpty()) return {};
    // Pick the image closest to 300 px (the list is largest first).
    QString best = list.first().toObject().value("url").toString();
    for (const auto &value : list) {
        const auto image = value.toObject();
        if (image.value("width").toInt(640) >= 250) best = image.value("url").toString();
    }
    return best.startsWith("https://") ? best : QString();
}
}  // namespace

SpotifyClient::SpotifyClient(QString python, QObject *parent) : QObject(parent), m_python(std::move(python)) {
    m_clientId = qEnvironmentVariable("SPOTIFY_CLIENT_ID", QSettings().value("spotify/clientId").toString());
    connect(&m_poll, &QTimer::timeout, this, &SpotifyClient::refresh);
    m_listsTimer.setInterval(10 * 60 * 1000);
    connect(&m_listsTimer, &QTimer::timeout, this, [this] { m_playlists.clear(); refresh(); });
    connect(&m_callback, &QTcpServer::newConnection, this, &SpotifyClient::acceptCallback);
    loadToken();
}

void SpotifyClient::setActive(bool active) {
    if (m_active == active) return;
    m_active = active;
    emit changed();
    if (!connected()) return;
    // Near real time while the music page is open; slow background refresh otherwise.
    m_poll.start(active ? 1500 : 15000);
    if (active) refresh();
}

bool SpotifyClient::setClientId(const QString &id) {
    static const QRegularExpression valid("^[0-9a-fA-F]{32}$");
    if (!id.isEmpty() && !valid.match(id).hasMatch()) return false;
    m_clientId = id;
    QSettings().setValue("spotify/clientId", id);
    emit changed();
    return true;
}

QString SpotifyClient::challengeFor(const QByteArray &verifier) {
    return QString::fromLatin1(QCryptographicHash::hash(verifier, QCryptographicHash::Sha256)
                                   .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

QString SpotifyClient::codeFromRedirect(const QString &redirected, const QString &expectedState) {
    const QUrl url(redirected.trimmed());
    const QUrlQuery query(url.query());
    if (expectedState.isEmpty() || query.queryItemValue("state") != expectedState) return {};
    const auto code = query.queryItemValue("code");
    static const QRegularExpression safe("^[A-Za-z0-9_\\-]{20,1024}$");
    return safe.match(code).hasMatch() ? code : QString();
}

QString SpotifyClient::beginLogin() {
    if (!configured()) { fail("clientId"); return {}; }
    m_verifier = randomUrlSafe(64);
    m_state = QString::fromLatin1(randomUrlSafe(16));
    QUrlQuery query;
    query.addQueryItem("client_id", m_clientId);
    query.addQueryItem("response_type", "code");
    query.addQueryItem("redirect_uri", redirectUri());
    query.addQueryItem("code_challenge_method", "S256");
    query.addQueryItem("code_challenge", challengeFor(m_verifier));
    query.addQueryItem("state", m_state);
    query.addQueryItem("scope", Scopes);
    QUrl url(Accounts + "/authorize");
    url.setQuery(query);
    m_authUrl = url.toString(QUrl::FullyEncoded);
    // Catch the redirect when the browser runs on this same machine.
    if (!m_callback.isListening()) m_callback.listen(QHostAddress::LocalHost, CallbackPort);
    m_error.clear();
    emit changed();
    return m_authUrl;
}

void SpotifyClient::acceptCallback() {
    while (auto *socket = m_callback.nextPendingConnection()) {
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
            const auto head = socket->readAll();
            const auto target = head.split(' ').value(1);
            const bool ok = completeLogin(QStringLiteral("http://127.0.0.1") + QString::fromLatin1(target));
            const QByteArray page = ok ? "<h2>PSNHub: Spotify conectado. Pode fechar esta aba.</h2>"
                                       : "<h2>PSNHub: falha no login do Spotify.</h2>";
            socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\nContent-Length: "
                          + QByteArray::number(page.size()) + "\r\n\r\n" + page);
            socket->disconnectFromHost();
        });
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    }
}

bool SpotifyClient::completeLogin(const QString &redirected) {
    const auto code = codeFromRedirect(redirected, m_state);
    if (code.isEmpty() || m_verifier.isEmpty()) return false;
    m_state.clear();
    m_callback.close();
    QUrlQuery form;
    form.addQueryItem("grant_type", "authorization_code");
    form.addQueryItem("code", code);
    form.addQueryItem("redirect_uri", redirectUri());
    form.addQueryItem("client_id", m_clientId);
    form.addQueryItem("code_verifier", QString::fromLatin1(m_verifier));
    m_verifier.clear();
    exchange(form.toString(QUrl::FullyEncoded).toUtf8());
    return true;
}

void SpotifyClient::exchange(const QByteArray &form) {
    m_busy = true; emit changed();
    QNetworkRequest request(QUrl(Accounts + "/api/token"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    request.setTransferTimeout(20000);
    auto *reply = m_network.post(request, form);
    m_refreshing = true;
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        m_refreshing = false; m_busy = false;
        const auto json = QJsonDocument::fromJson(reply->readAll()).object();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status != 200 || json.value("access_token").toString().isEmpty()) {
            // A revoked or expired sign-in: forget it, the owner signs in again.
            if (status == 400 || status == 401) { m_refreshToken.clear(); saveToken({}); }
            m_waiting.clear();
            fail(status == 0 ? "network" : "auth");
            return;
        }
        m_accessToken = json.value("access_token").toString();
        m_accessExpiry = QDateTime::currentSecsSinceEpoch() + json.value("expires_in").toInt(3600) - 60;
        const auto newRefresh = json.value("refresh_token").toString();
        if (!newRefresh.isEmpty() && newRefresh != m_refreshToken) { m_refreshToken = newRefresh; saveToken(newRefresh); }
        m_error.clear();
        emit changed();
        m_poll.start(m_active ? 1500 : 15000);
        m_listsTimer.start();
        const auto waiting = m_waiting;
        m_waiting.clear();
        for (const auto &then : waiting) then();
        if (waiting.isEmpty()) refresh();
    });
}

void SpotifyClient::ensureToken(std::function<void()> then) {
    if (!connected()) return;
    if (!m_accessToken.isEmpty() && QDateTime::currentSecsSinceEpoch() < m_accessExpiry) { then(); return; }
    m_waiting.append(std::move(then));
    if (m_refreshing) return;
    QUrlQuery form;
    form.addQueryItem("grant_type", "refresh_token");
    form.addQueryItem("refresh_token", m_refreshToken);
    form.addQueryItem("client_id", m_clientId);
    exchange(form.toString(QUrl::FullyEncoded).toUtf8());
}

void SpotifyClient::api(const QByteArray &verb, const QString &path, const QByteArray &body, std::function<void(int, const QJsonObject &)> done) {
    if (QDateTime::currentSecsSinceEpoch() < m_pausedUntil) return;  // honouring Retry-After
    ensureToken([this, verb, path, body, done] {
        QNetworkRequest request(QUrl(Api + path));
        request.setRawHeader("Authorization", "Bearer " + m_accessToken.toLatin1());
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
        request.setTransferTimeout(15000);
        auto *reply = m_network.sendCustomRequest(request, verb, body);
        connect(reply, &QNetworkReply::finished, this, [this, reply, done] {
            reply->deleteLater();
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (status == 429) {
                m_pausedUntil = QDateTime::currentSecsSinceEpoch() + qBound(1, reply->rawHeader("Retry-After").toInt(), 300);
                return;
            }
            if (status == 401) { m_accessToken.clear(); return; }  // next call refreshes
            const auto json = QJsonDocument::fromJson(reply->read(4 * 1024 * 1024)).object();
            if (status == 403 && json.value("error").toObject().value("reason").toString() == "PREMIUM_REQUIRED") fail("premium");
            if (done) done(status, json);
        });
    });
}

void SpotifyClient::command(const QByteArray &verb, const QString &path, const QByteArray &body) {
    api(verb, path, body, [this](int status, const QJsonObject &json) {
        // Show why Spotify refused (no active device, restricted content, ...).
        qInfo("spotify command -> HTTP %d %s", status, qPrintable(json.value("error").toObject().value("reason").toString()
                                                                  + " " + json.value("error").toObject().value("message").toString().left(120)));
        if (status >= 400) {
            const auto error = json.value("error").toObject();
            const auto reason = error.value("reason").toString();
            fail(reason == "PREMIUM_REQUIRED" ? "premium" : reason == "NO_ACTIVE_DEVICE" ? "noDevice"
                 : QStringLiteral("%1 %2").arg(status).arg(error.value("message").toString().left(120)));
        } else if (!m_error.isEmpty()) {
            m_error.clear(); emit changed();
        }
        QTimer::singleShot(350, this, &SpotifyClient::refresh);
    });
}

void SpotifyClient::refresh() {
    if (!connected()) return;
    api("GET", "/me/player?additional_types=episode", {}, [this](int status, const QJsonObject &json) {
        const auto player = status == 204 ? QVariantMap{{"idle", true}} : status == 200 ? parsePlayer(json) : m_player;
        if (player != m_player) { m_player = player; emit playerChanged(); }
    });
    if (m_active || m_devices.isEmpty()) {
        api("GET", "/me/player/devices", {}, [this](int status, const QJsonObject &json) {
            if (status != 200) return;
            const auto devices = parseDevices(json);
            if (devices != m_devices) { m_devices = devices; emit listsChanged(); }
        });
    }
    if (m_playlists.isEmpty()) {
        api("GET", "/me/playlists?limit=50", {}, [this](int status, const QJsonObject &json) {
            if (status != 200) return;
            m_playlists = parsePlaylists(json);
            emit listsChanged();
        });
    }
}

QVariantMap SpotifyClient::parsePlayer(const QJsonObject &json) {
    const auto item = json.value("item").toObject();
    const auto device = json.value("device").toObject();
    QStringList artists;
    for (const auto &artist : item.value("artists").toArray()) artists << artist.toObject().value("name").toString();
    const auto album = item.value("album").toObject();
    return {
        {"idle", item.isEmpty()},
        {"track", item.value("name").toString().left(200)},
        {"artist", (artists.isEmpty() ? item.value("show").toObject().value("name").toString() : artists.join(", ")).left(200)},
        {"album", album.value("name").toString().left(200)},
        {"image", imageOf(album.contains("images") ? album.value("images") : item.value("images"))},
        {"durationMs", item.value("duration_ms").toInt()},
        {"progressMs", json.value("progress_ms").toInt()},
        {"playing", json.value("is_playing").toBool()},
        {"shuffle", json.value("shuffle_state").toBool()},
        {"repeat", json.value("repeat_state").toString("off")},
        {"device", device.value("name").toString().left(100)},
        {"deviceId", device.value("id").toString()},
        {"volume", device.value("volume_percent").toInt(-1)},
        {"context", json.value("context").toObject().value("uri").toString()},
        {"at", QDateTime::currentMSecsSinceEpoch()},
    };
}

QVariantList SpotifyClient::parsePlaylists(const QJsonObject &json) {
    QVariantList list;
    for (const auto &value : json.value("items").toArray()) {
        const auto p = value.toObject();
        if (p.isEmpty() || !p.value("uri").toString().startsWith("spotify:")) continue;
        list.append(QVariantMap{{"name", p.value("name").toString().left(150)}, {"uri", p.value("uri").toString()},
                                {"image", imageOf(p.value("images"))},
                                {"tracks", (p.contains("items") ? p.value("items") : p.value("tracks")).toObject().value("total").toInt()},
                                {"owner", p.value("owner").toObject().value("display_name").toString().left(100)}});
    }
    return list;
}

QVariantList SpotifyClient::parseDevices(const QJsonObject &json) {
    QVariantList list;
    for (const auto &value : json.value("devices").toArray()) {
        const auto d = value.toObject();
        if (d.value("id").toString().isEmpty() || d.value("is_restricted").toBool()) continue;
        list.append(QVariantMap{{"id", d.value("id").toString()}, {"name", d.value("name").toString().left(100)},
                                {"type", d.value("type").toString()}, {"active", d.value("is_active").toBool()}});
    }
    return list;
}

void SpotifyClient::togglePlay() {
    const bool playing = m_player.value("playing").toBool();
    m_player["playing"] = !playing; m_player["at"] = QDateTime::currentMSecsSinceEpoch(); emit playerChanged();  // instant feedback
    command("PUT", playing ? "/me/player/pause" : "/me/player/play");
}
void SpotifyClient::next() { command("POST", "/me/player/next"); }
void SpotifyClient::previous() { command("POST", "/me/player/previous"); }
void SpotifyClient::setVolume(int percent) { command("PUT", QStringLiteral("/me/player/volume?volume_percent=%1").arg(qBound(0, percent, 100))); }
void SpotifyClient::seek(int positionMs) { command("PUT", QStringLiteral("/me/player/seek?position_ms=%1").arg(qMax(0, positionMs))); }
void SpotifyClient::toggleShuffle() { command("PUT", QStringLiteral("/me/player/shuffle?state=%1").arg(m_player.value("shuffle").toBool() ? "false" : "true")); }
void SpotifyClient::cycleRepeat() {
    const auto now = m_player.value("repeat").toString();
    command("PUT", "/me/player/repeat?state=" + QString(now == "off" ? "context" : now == "context" ? "track" : "off"));
}
void SpotifyClient::playContext(const QString &uri) {
    if (!uri.startsWith("spotify:")) return;
    play(QJsonObject{{"context_uri", uri}});
}

void SpotifyClient::playTrack(const QString &contextUri, const QString &trackUri) {
    if (!contextUri.startsWith("spotify:") || !trackUri.startsWith("spotify:")) return;
    play(QJsonObject{{"context_uri", contextUri}, {"offset", QJsonObject{{"uri", trackUri}}}});
}

void SpotifyClient::play(const QJsonObject &body) {
    // Target the device that is playing (or the first available one): without it Spotify
    // answers 404 when no device is marked active.
    QString device = m_player.value("deviceId").toString();
    if (device.isEmpty() && !m_devices.isEmpty()) device = m_devices.first().toMap().value("id").toString();
    const QString path = device.isEmpty() ? QStringLiteral("/me/player/play")
                                          : QStringLiteral("/me/player/play?device_id=") + QString::fromLatin1(QUrl::toPercentEncoding(device));
    command("PUT", path, QJsonDocument(body).toJson(QJsonDocument::Compact));
}

void SpotifyClient::openPlaylist(const QString &uri, const QString &name) {
    static const QRegularExpression playlist("^spotify:playlist:([A-Za-z0-9]{10,40})$");
    const auto match = playlist.match(uri);
    if (!match.hasMatch()) return;
    m_openList = {{"uri", uri}, {"name", name.left(150)}, {"loading", true}, {"tracks", QVariantList{}}};
    emit tracksChanged();
    // Newer API: /items; older apps: /tracks.
    loadTracks(QStringLiteral("/playlists/%1/items?limit=100").arg(match.captured(1)), true);
}

void SpotifyClient::loadTracks(const QString &path, bool fallback) {
    const QString uri = m_openList.value("uri").toString();
    api("GET", path, {}, [this, path, fallback, uri](int status, const QJsonObject &json) {
        if (m_openList.value("uri").toString() != uri) return;  // another list was opened meanwhile
        if (status == 404 && fallback) { loadTracks(QString(path).replace("/items?", "/tracks?"), false); return; }
        auto tracks = m_openList.value("tracks").toList();
        if (status == 200) tracks += parseTracks(json);
        const QString next = json.value("next").toString();
        const bool more = status == 200 && next.startsWith(Api) && tracks.size() < 500;
        m_openList["tracks"] = tracks;
        m_openList["loading"] = more;
        if (status != 200) m_openList["error"] = status == 403 ? QStringLiteral("restricted") : QString::number(status);
        emit tracksChanged();
        if (more) loadTracks(next.mid(Api.size()), false);
    });
}

void SpotifyClient::closePlaylist() { m_openList.clear(); emit tracksChanged(); }

QVariantList SpotifyClient::parseTracks(const QJsonObject &json) {
    QVariantList list;
    for (const auto &value : json.value("items").toArray()) {
        const auto entry = value.toObject();
        const auto track = (entry.contains("item") ? entry.value("item") : entry.value("track")).toObject();
        const QString uri = track.value("uri").toString();
        if (!uri.startsWith("spotify:track:") && !uri.startsWith("spotify:episode:")) continue;
        QStringList artists;
        for (const auto &artist : track.value("artists").toArray()) artists << artist.toObject().value("name").toString();
        list.append(QVariantMap{{"uri", uri}, {"name", track.value("name").toString().left(200)},
                                {"artist", artists.join(", ").left(200)}, {"durationMs", track.value("duration_ms").toInt()},
                                {"image", imageOf(track.value("album").toObject().value("images"))}});
    }
    return list;
}

void SpotifyClient::transfer(const QString &deviceId) {
    if (deviceId.isEmpty()) return;
    command("PUT", "/me/player", QJsonDocument(QJsonObject{{"device_ids", QJsonArray{deviceId}}, {"play", true}}).toJson(QJsonDocument::Compact));
}

void SpotifyClient::logout() {
    m_refreshToken.clear(); m_accessToken.clear(); m_player.clear(); m_playlists.clear(); m_devices.clear(); m_openList.clear();
    m_poll.stop(); m_listsTimer.stop();
    saveToken({});
    emit changed(); emit playerChanged(); emit listsChanged();
}

void SpotifyClient::fail(const QString &message) { m_error = message; emit changed(); }

// --- OS vault through the Python keyring helper (asynchronous; secrets on stdin/stdout only).
void SpotifyClient::loadToken() {
    if (m_python.isEmpty()) return;
    auto *process = new QProcess(this);
    process->setWorkingDirectory(QStringLiteral(SPECHTHUB_SOURCE_DIR));
    connect(process, &QProcess::finished, this, [this, process](int code) {
        process->deleteLater();
        const auto token = QString::fromUtf8(process->readAllStandardOutput()).trimmed();
        if (code == 0 && !token.isEmpty() && token.size() < 2048) {
            m_refreshToken = token;
            emit changed();
            m_poll.start(m_active ? 1500 : 15000);
            refresh();
        }
    });
    process->start(m_python, {"-m", "spechthub.vault", "get", "spotify"});
}

void SpotifyClient::saveToken(const QString &token) {
    if (m_python.isEmpty()) return;
    auto *process = new QProcess(this);
    process->setWorkingDirectory(QStringLiteral(SPECHTHUB_SOURCE_DIR));
    connect(process, &QProcess::finished, process, &QObject::deleteLater);
    if (token.isEmpty()) {
        process->start(m_python, {"-m", "spechthub.vault", "delete", "spotify"});
        return;
    }
    process->start(m_python, {"-m", "spechthub.vault", "set", "spotify"});
    process->write(token.toUtf8() + "\n");
    process->closeWriteChannel();
}
