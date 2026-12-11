#include "DeviceSystem.h"
#include "GuideParser.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QSysInfo>
#include <QVersionNumber>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

#ifndef SPECHTHUB_VERSION
#define SPECHTHUB_VERSION "0.0.0"
#endif

namespace {
constexpr qint64 MaxManifest = 64 * 1024;
constexpr qint64 MaxPackage = 512ll * 1024 * 1024;
constexpr qint64 MaxGuide = 4 * 1024 * 1024;
const QByteArray UserAgent = "PSNHub/" SPECHTHUB_VERSION " (personal trophy dashboard)";

QString readFirstLine(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return QString::fromUtf8(file.readLine(256)).remove(QChar('\0')).trimmed();
}

QString gib(qint64 bytes) { return QString::number(bytes / 1073741824.0, 'f', 1) + " GB"; }

QString uptimeText(qint64 seconds) {
    if (seconds <= 0) return QStringLiteral("—");
    const qint64 days = seconds / 86400, hours = (seconds % 86400) / 3600, minutes = (seconds % 3600) / 60;
    return days > 0 ? QStringLiteral("%1d %2h").arg(days).arg(hours) : QStringLiteral("%1h %2min").arg(hours).arg(minutes);
}

QNetworkRequest request(const QUrl &url) {
    QNetworkRequest r(url);
    r.setHeader(QNetworkRequest::UserAgentHeader, UserAgent);
    r.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    r.setTransferTimeout(30000);
    return r;
}
}  // namespace

DeviceSystem::DeviceSystem(QObject *parent) : QObject(parent) {
    refreshInfo();
    m_state = manifestUrl().isValid() ? "idle" : "unconfigured";
    m_dailyCheck.setInterval(24 * 3600 * 1000);
    connect(&m_dailyCheck, &QTimer::timeout, this, &DeviceSystem::checkForUpdates);
    if (m_state == "idle") {
        m_dailyCheck.start();
        QTimer::singleShot(30000, this, &DeviceSystem::checkForUpdates);
    }
}

QString DeviceSystem::platformKey() {
    return QSysInfo::kernelType() + "-" + QSysInfo::currentCpuArchitecture();
}

bool DeviceSystem::isNewer(const QString &candidate, const QString &current) {
    const auto next = QVersionNumber::fromString(candidate), now = QVersionNumber::fromString(current);
    return !next.isNull() && QVersionNumber::compare(next, now) > 0;
}

QUrl DeviceSystem::manifestUrl() const {
    // Update source: SPECHTHUB_UPDATE_URL or the saved setting; HTTPS only.
    QString value = qEnvironmentVariable("SPECHTHUB_UPDATE_URL");
    if (value.isEmpty()) value = QSettings().value("update/manifest").toString();
    const QUrl url(value);
    return url.isValid() && url.scheme() == "https" ? url : QUrl();
}

QString DeviceSystem::stagingPath() const {
    const auto dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/updates";
    QDir().mkpath(dir);
    return dir + "/spechthub-" + m_version + ".tar.gz";
}

bool DeviceSystem::setManifest(const QString &value) {
    const QUrl url(value.trimmed());
    if (!value.trimmed().isEmpty() && (!url.isValid() || url.scheme() != "https" || url.host().isEmpty())) return false;
    QSettings().setValue("update/manifest", value.trimmed());
    refreshInfo();
    if (!manifestUrl().isValid()) { m_dailyCheck.stop(); setState("unconfigured"); return true; }
    m_dailyCheck.start();
    setState("idle");
    checkForUpdates();
    return true;
}

bool DeviceSystem::stageUpload(const QString &file, const QString &version) {
    // Sent by a paired browser on the local network; the installer validates the contents.
    if (QVersionNumber::fromString(version).isNull() || !QRegularExpression("^[0-9.]+$").match(version).hasMatch()) return false;
    if (m_state == "downloading" || m_state == "installing" || !QFile::exists(file)) return false;
    QFile package(file);
    if (!package.open(QIODevice::ReadOnly) || package.read(2) != QByteArray("\x1f\x8b", 2)) return false;  // gzip
    package.close();
    m_version = version;
    m_notes = QStringLiteral("Uploaded from the setup page");
    QFile::remove(stagingPath());
    if (!QFile::rename(file, stagingPath())) return false;
    m_progress = 1;
    setState("ready");
    return true;
}

void DeviceSystem::refreshInfo() {
    QVariantMap info;
    info["appVersion"] = QStringLiteral(SPECHTHUB_VERSION);
    info["build"] = QStringLiteral(__DATE__ " " __TIME__);
    info["qt"] = QString::fromLatin1(qVersion());
    info["os"] = QSysInfo::prettyProductName();
    info["kernel"] = QSysInfo::kernelType() + " " + QSysInfo::kernelVersion();
    info["arch"] = QSysInfo::currentCpuArchitecture();
    info["host"] = QSysInfo::machineHostName();
    QString model = readFirstLine("/proc/device-tree/model");  // "Raspberry Pi 5 Model B Rev 1.0"
    info["model"] = model.isEmpty() ? QStringLiteral("—") : model;
    qint64 uptime = 0;
#ifdef Q_OS_WIN
    uptime = static_cast<qint64>(GetTickCount64() / 1000);
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory))
        info["memory"] = gib(memory.ullTotalPhys - memory.ullAvailPhys) + " / " + gib(memory.ullTotalPhys);
#else
    uptime = static_cast<qint64>(readFirstLine("/proc/uptime").section(' ', 0, 0).toDouble());
    QFile meminfo("/proc/meminfo");
    if (meminfo.open(QIODevice::ReadOnly)) {
        const auto text = QString::fromUtf8(meminfo.read(4096));
        const auto total = QRegularExpression("MemTotal:\\s+(\\d+)").match(text).captured(1).toLongLong() * 1024;
        const auto available = QRegularExpression("MemAvailable:\\s+(\\d+)").match(text).captured(1).toLongLong() * 1024;
        if (total > 0) info["memory"] = gib(total - available) + " / " + gib(total);
    }
#endif
    if (!info.contains("memory")) info["memory"] = QStringLiteral("—");
    info["uptime"] = uptimeText(uptime);
    const QString temp = readFirstLine("/sys/class/thermal/thermal_zone0/temp");
    info["temperature"] = temp.isEmpty() ? QStringLiteral("—") : QString::number(temp.toDouble() / 1000.0, 'f', 1) + " °C";
    const QStorageInfo storage(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation).section('/', 0, 0) + "/");
    info["storage"] = storage.isValid() ? gib(storage.bytesAvailable()) + " / " + gib(storage.bytesTotal()) : QStringLiteral("—");
    info["updateSource"] = manifestUrl().isValid() ? manifestUrl().host() : QString();
    info["platform"] = platformKey();
    if (info != m_info) { m_info = info; emit infoChanged(); }
}

void DeviceSystem::setState(const QString &state, const QString &error) {
    m_state = state; m_error = error;
    emit updateChanged();
}

void DeviceSystem::checkForUpdates() {
    const QUrl url = manifestUrl();
    if (!url.isValid()) { setState("unconfigured"); return; }
    if (m_state == "checking" || m_state == "downloading" || m_state == "installing") return;
    setState("checking");
    auto *reply = m_network.get(request(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        m_lastCheck = QDateTime::currentDateTime().toString("dd/MM HH:mm");
        if (reply->error() != QNetworkReply::NoError) { setState("error", "network"); return; }
        const auto data = reply->read(MaxManifest + 1);
        if (data.size() > MaxManifest) { setState("error", "manifest"); return; }
        const auto manifest = QJsonDocument::fromJson(data).object();
        const QString version = manifest.value("version").toString();
        const auto package = manifest.value("packages").toObject().value(platformKey()).toObject();
        const QUrl packageUrl(package.value("url").toString());
        const QByteArray sha = package.value("sha256").toString().toLatin1().toLower();
        static const QRegularExpression hex("^[0-9a-f]{64}$");
        if (QVersionNumber::fromString(version).isNull()) { setState("error", "manifest"); return; }
        if (!isNewer(version, SPECHTHUB_VERSION)) { m_version = version; setState("upToDate"); return; }
        if (packageUrl.scheme() != "https" || !hex.match(QString::fromLatin1(sha)).hasMatch()) {
            m_version = version; setState("error", "noPackage"); return;
        }
        m_version = version;
        m_notes = manifest.value("notes").toString().left(600);
        m_packageUrl = packageUrl; m_packageSha256 = sha;
        m_packageSize = package.value("size").toInteger(0);
        m_progress = 0;
        // A package downloaded and verified earlier is reused.
        QFile staged(stagingPath());
        if (staged.open(QIODevice::ReadOnly)) {
            QCryptographicHash hash(QCryptographicHash::Sha256);
            hash.addData(&staged);
            if (hash.result().toHex() == m_packageSha256) { m_progress = 1; setState("ready"); return; }
        }
        setState("available");
    });
}

void DeviceSystem::downloadUpdate() {
    if (m_state != "available" && !(m_state == "error" && m_packageUrl.isValid())) return;
    if (m_packageSize > MaxPackage) { setState("error", "size"); return; }
    m_staging.setFileName(stagingPath() + ".part");
    if (!m_staging.open(QIODevice::WriteOnly | QIODevice::Truncate)) { setState("error", "storage"); return; }
    m_hash.reset();
    m_progress = 0;
    setState("downloading");
    m_download = m_network.get(request(m_packageUrl));
    connect(m_download, &QNetworkReply::readyRead, this, [this] {
        const auto chunk = m_download->readAll();
        if (m_staging.pos() + chunk.size() > MaxPackage) { m_download->abort(); return; }
        m_hash.addData(chunk);
        m_staging.write(chunk);
    });
    connect(m_download, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
        const qint64 size = total > 0 ? total : m_packageSize;
        if (size > 0) { m_progress = qBound(0.0, double(received) / size, 1.0); emit updateChanged(); }
    });
    connect(m_download, &QNetworkReply::finished, this, [this] {
        m_download->deleteLater();
        const bool ok = m_download->error() == QNetworkReply::NoError;
        const auto rest = m_download->readAll();
        m_hash.addData(rest);
        m_staging.write(rest);
        m_staging.close();
        if (!ok) { m_staging.remove(); setState("error", "network"); return; }
        // Integrity: the package must match the manifest's SHA-256 before it can be installed.
        if (m_hash.result().toHex() != m_packageSha256) { m_staging.remove(); setState("error", "checksum"); return; }
        QFile::remove(stagingPath());
        if (!m_staging.rename(stagingPath())) { setState("error", "storage"); return; }
        m_progress = 1;
        setState("ready");
    });
}

void DeviceSystem::installUpdate() {
    if (m_state != "ready") return;
#ifdef Q_OS_LINUX
    // The installer unpacks into a new release folder, switches the "current" link
    // atomically and keeps the previous release for rollback; systemd restarts the app.
    QString script = qEnvironmentVariable("SPECHTHUB_APPLY_SCRIPT");
    if (script.isEmpty()) script = QCoreApplication::applicationDirPath() + "/apply-update.sh";
    if (!QFile::exists(script)) { setState("error", "installer"); return; }
    setState("installing");
    if (!QProcess::startDetached(script, {stagingPath(), m_version})) { setState("error", "installer"); return; }
    QTimer::singleShot(500, qApp, &QCoreApplication::quit);
#else
    setState("error", "platform");
#endif
}

void DeviceSystem::openGuide(const QString &url) {
    const QUrl guide(url);
    // Only PowerPyx guide pages supplied by the suggestion helper.
    if (guide.scheme() != "https" || guide.host() != "www.powerpyx.com") return;
    if (m_guideReply) m_guideReply->abort();
    m_guide = {{"url", guide.toString()}, {"loading", true}, {"title", QString()}, {"blocks", QVariantList{}}};
    emit guideChanged();
    auto *reply = m_network.get(request(guide));
    m_guideReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply != m_guideReply) return;
        QVariantMap result = m_guide;
        result["loading"] = false;
        if (reply->error() != QNetworkReply::NoError) {
            if (reply->error() != QNetworkReply::OperationCanceledError) { result["error"] = "network"; m_guide = result; emit guideChanged(); }
            return;
        }
        const auto page = reply->read(MaxGuide);
        const auto parsed = GuideParser::parse(QString::fromUtf8(page));
        result["title"] = parsed.value("title");
        result["blocks"] = parsed.value("blocks");
        if (parsed.value("blocks").toList().isEmpty()) result["error"] = "empty";
        m_guide = result;
        emit guideChanged();
    });
}

void DeviceSystem::closeGuide() {
    if (m_guideReply) m_guideReply->abort();
    m_guide.clear();
    emit guideChanged();
}
