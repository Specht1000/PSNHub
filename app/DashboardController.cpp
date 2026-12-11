#include "DashboardController.h"
#include "Profile.h"
#include "Stats.h"
#include <QDateTime>
#include <QDesktopServices>
#include <QFile>
#include <QJsonDocument>
#include <QProcessEnvironment>
#include <QUrl>
#include <QJsonArray>
#include <QRegularExpression>

DashboardController::DashboardController(bool demo, QString python, QObject *parent)
    : QObject(parent), m_profile(Profile::empty()), m_python(std::move(python)), m_demo(demo) {
    if (demo) {
        QFile fixture(QStringLiteral(SPECHTHUB_SOURCE_DIR "/tests/fixtures/profile.json"));
        if (fixture.open(QIODevice::ReadOnly)) Profile::parse(QJsonDocument::fromJson(fixture.readAll()).object(), m_profile);
        m_status = "Demo / simulated data";
        // Explicitly simulated library for the demo screen only.
        const auto c = [](int p, int g, int s, int b) { return QVariantMap{{"platinum", p}, {"gold", g}, {"silver", s}, {"bronze", b}}; };
        m_library = {
            QVariantMap{{"id", "NPWR00001_00"}, {"name", "Demo game A"}, {"platform", "PS5"}, {"progress", 100}, {"earned", c(1, 4, 10, 30)}, {"defined", c(1, 4, 10, 30)}},
            QVariantMap{{"id", "NPWR00002_00"}, {"name", "Demo game B"}, {"platform", "PS4"}, {"progress", 87}, {"earned", c(0, 5, 12, 25)}, {"defined", c(1, 6, 14, 28)}},
            QVariantMap{{"id", "NPWR00003_00"}, {"name", "Demo game C"}, {"platform", "PS3"}, {"progress", 35}, {"earned", c(0, 1, 4, 12)}, {"defined", c(1, 8, 12, 30)}},
        };
        m_libraryTotal = m_library.size();
        // Demo plan: clearly simulated suggestions (no account or owner data).
        QVariantList items;
        const char *names[] = {"Demo adventure", "Demo puzzle", "Demo racer", "Demo platformer"};
        const char *times[] = {"10-15 hours", "3-5 hours", "25-30 hours", "8 hours"};
        const int levels[] = {3, 2, 5, 4};
        for (int i = 0; i < 4; ++i)
            items.append(QVariantMap{{"name", names[i]}, {"source", "demo"}, {"status", "new"}, {"time", times[i]},
                                     {"difficulty", QString("%1/10").arg(levels[i])}, {"level", levels[i]}, {"hours", 10},
                                     {"needsOnline", false}, {"why", QVariantList{QVariantMap{{"kind", "franchise"}, {"value", ""}}}}});
        m_plan = {{"items", items}, {"finish", QVariantList{QVariantMap{{"name", "Demo game B"}, {"progress", 87}}}},
                  {"roadmapCount", 0}, {"guideCount", 0}, {"done", 0}};
        QVariantList months;
        const int demoCounts[12] = {12, 30, 8, 0, 22, 41, 15, 9, 27, 18, 5, 33};
        for (int i = 0; i < 12; ++i) months.append(QVariantMap{{"label", QString("%1/26").arg(i + 1, 2, 10, QChar('0'))}, {"count", demoCounts[i]}});
        const QVariantMap plat{{"name", "Demo platinum"}, {"game", "Demo game A"}, {"type", "platinum"}, {"rate", 3.2}, {"date", "2026-03-14T20:00:00Z"}, {"detail", "Simulated description"}};
        m_deepStats = {{"scanned", 3}, {"total", 3}, {"complete", true}, {"averageRarity", 21.4}, {"thisYear", 220},
            {"rarity", QVariantMap{{"ultraRare", 9}, {"veryRare", 21}, {"rare", 40}, {"common", 34}}},
            {"months", months}, {"years", [&demoCounts] {
                QVariantList years;
                for (int y = 2024; y <= 2026; ++y) {
                    QVariantList counts; int total = 0;
                    for (int m = 0; m < 12; ++m) { const int c = demoCounts[(m + y) % 12]; counts.append(c); total += c; }
                    years.append(QVariantMap{{"year", y}, {"months", counts}, {"total", total}});
                }
                return years; }()}, {"firstTrophy", plat}, {"firstPlatinum", plat}, {"latestPlatinum", plat}, {"rarestPlatinum", plat},
            {"fastestPlatinum", QVariantMap{{"game", "Demo game A"}, {"hours", 31.5}}}, {"bestDay", QVariantMap{{"date", "2026-06-02"}, {"count", 17}}},
            {"currentStreak", 3}, {"longestStreak", 12}, {"perDay", 1.8}, {"daysActive", 96}, {"rarest", QVariantList{plat}}};
    }
    m_timeout.setSingleShot(true);
    m_cooldown.setSingleShot(true); m_cooldown.setInterval(60000);
    m_poll.setSingleShot(true);
    m_noticeTimer.setSingleShot(true); m_noticeTimer.setInterval(8000);
    connect(&m_noticeTimer, &QTimer::timeout, this, [this] { showNextNotification(); });
    connect(&m_poll, &QTimer::timeout, this, [this] {
        if (m_process.state() != QProcess::Running || m_busy) return;
        m_busy = true; m_status = "Checking PSN..."; emit stateChanged();
        m_process.write("refresh\n"); m_timeout.start(180000);
    });
    connect(&m_process, &QProcess::started, this, [this] {
        m_process.write(m_secret + '\n');
        m_secret.fill('\0'); m_secret.clear();
    });
    connect(&m_process, &QProcess::readyReadStandardOutput, this, &DashboardController::receive);
    connect(&m_process, &QProcess::readyReadStandardError, this, [this] { m_process.readAllStandardError(); });
    connect(&m_process, &QProcess::finished, this, &DashboardController::finish);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) fail("PSN helper unavailable. Check Python.");
    });
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        m_process.kill(); fail("PSN request timed out. Reconnect to resume tracking.");
    });
}

DashboardController::~DashboardController() {
    // Stop the helper before member timers are destroyed; its finished signal must not reach this object.
    m_active = false;
    m_process.disconnect(this);
    if (m_process.state() != QProcess::NotRunning) { m_process.kill(); m_process.waitForFinished(2000); }
    m_secret.fill('\0');
}

void DashboardController::connectPsn(const QString &token, bool remember) {
    if (m_busy || m_process.state() != QProcess::NotRunning) return;
    if (m_cooldown.isActive()) { m_status = "Wait one minute between connection attempts."; emit stateChanged(); return; }
    const auto clean = token.trimmed();
    if (clean.size() != 64 || clean.contains('\n') || clean.contains('\r') || clean.startsWith('@')) {
        m_status = "Enter the 64-character NPSSO value, without quotes."; emit stateChanged(); return;
    }
    m_cooldown.start();
    startHelper(clean.toUtf8(), remember ? QStringList{"--remember"} : QStringList{});
}

void DashboardController::autoConnect() {
    // The helper reads the login from the OS credential vault; it never reaches this process.
    if (m_demo || m_busy || m_process.state() != QProcess::NotRunning) return;
    startHelper(QByteArrayLiteral("@stored"), {});
    m_status = "Connecting with saved PSN login..."; emit stateChanged();
}

void DashboardController::forgetLogin() {
    disconnectPsn();
    QProcess::startDetached(m_python, {"-m", "spechthub.psn_bridge", "--forget"}, QStringLiteral(SPECHTHUB_SOURCE_DIR));
    m_status = "Saved PSN login removed from this device"; emit stateChanged();
}

void DashboardController::startHelper(const QByteArray &secret, const QStringList &extraArguments) {
    m_active = true; m_live = false; m_profile = Profile::empty(); emit profileChanged();
    m_lastUpdated.clear(); m_lastTrophyTime.clear(); m_notification.clear(); m_notifications.clear(); m_noticeTimer.stop();
    clearAccountData();
    m_secret = secret; m_output.clear(); m_retryMs = 60000;
    m_busy = true; m_status = "Connecting to PSN..."; emit stateChanged();
    auto env = QProcessEnvironment::systemEnvironment(); env.remove("PSN_NPSSO");
    env.insert("PYTHONIOENCODING", "utf-8");
    m_process.setProcessEnvironment(env);
    m_process.setWorkingDirectory(QStringLiteral(SPECHTHUB_SOURCE_DIR));
    m_process.setProgram(m_python);
    m_process.setArguments(QStringList{"-m", "spechthub.psn_bridge", "--watch"} + extraArguments);
    m_timeout.start(180000); m_process.start();
}

void DashboardController::clearAccountData() {
    m_library.clear(); m_libraryTotal = 0; m_trophyCache.clear(); m_deepStats.clear();
    if (!m_demo) { m_plan.clear(); emit planChanged(); }
    m_trophies.clear(); m_trophiesTitleId.clear(); m_trophiesError.clear(); m_trophiesLoading = false;
    emit libraryChanged(); emit trophiesChanged();
}

void DashboardController::loadTrophies(const QString &titleId, const QString &platform) {
    static const QRegularExpression validId(QStringLiteral("^NPWR\\d{5}_\\d{2}$"));
    if (!validId.match(titleId).hasMatch() || !QStringList{"PS3", "PS4", "PS5"}.contains(platform)) return;
    m_trophiesTitleId = titleId; m_trophiesError.clear();
    if (m_trophyCache.contains(titleId)) {
        m_trophies = m_trophyCache.value(titleId); m_trophiesLoading = false; emit trophiesChanged(); return;
    }
    m_trophies.clear();
    if (m_process.state() != QProcess::Running || !m_active) {
        m_trophiesLoading = false; m_trophiesError = "Connect PSN to load trophies."; emit trophiesChanged(); return;
    }
    m_trophiesLoading = true; emit trophiesChanged();
    m_process.write(QStringLiteral("trophies %1 %2\n").arg(titleId, platform).toUtf8());
}

void DashboardController::receive() {
    if (!m_active) { m_process.readAllStandardOutput(); return; }
    m_output += m_process.readAllStandardOutput();
    while (m_output.contains('\n')) {
        const auto end = m_output.indexOf('\n');
        if (end > 1048576) { m_process.kill(); fail("Invalid PSN response size."); return; }
        const auto line = m_output.left(end); m_output.remove(0, end + 1);
        const auto doc = QJsonDocument::fromJson(line);
        if (!doc.isObject()) { m_process.kill(); fail("Invalid PSN response."); return; }
        handle(doc.object());
        if (!m_active) { m_output.clear(); return; }
    }
    if (m_output.size() > 1048576) { m_process.kill(); fail("Invalid PSN response size."); }
}

void DashboardController::handle(const QJsonObject &message) {
    const auto kind = message.value("kind").toString();
    if (kind == "snapshot") {
        QVariantMap profile;
        if (!Profile::parse(message.value("profile").toObject(), profile)) {
            m_process.kill(); fail("Incomplete PSN response."); return;
        }
        m_profile = profile; m_live = true;
        m_lastUpdated = QDateTime::currentDateTime().toString("HH:mm:ss");
        m_status = "PSN updated " + m_lastUpdated;
        emit profileChanged(); emit stateChanged(); emit libraryChanged();
    } else if (kind == "progress") {
        const auto total = message.value("total").toInt();
        m_status = total > 0 ? QString("Indexing trophy history %1/%2").arg(message.value("current").toInt() + 1).arg(total)
                            : "Checking new trophies...";
        m_timeout.start(180000); emit stateChanged();
    } else if (kind == "ready") {
        m_timeout.stop(); m_busy = false; m_retryMs = 60000;
        if (!m_status.startsWith("New ")) m_status = "Tracking PS3 / PS4 / PS5 - updated " + m_lastUpdated;
        m_poll.start(60000); emit stateChanged();
    } else if (kind == "trophy") {
        auto trophy = message.value("trophy").toObject().toVariantMap();
        const QStringList types{"platinum", "gold", "silver", "bronze"};
        const QStringList platforms{"PS3", "PS4", "PS5"};
        if (trophy.value("name").toString().isEmpty() || !types.contains(trophy.value("type").toString())
            || !platforms.contains(trophy.value("platform").toString())) return;
        const auto earned = QDateTime::fromString(trophy.value("earnedAt").toString(), Qt::ISODate);
        const QUrl icon(trophy.value("iconUrl").toString());
        if (icon.scheme() != "https") trophy["iconUrl"] = "";
        trophy["earnedTime"] = earned.isValid() ? earned.toLocalTime().toString("dd/MM HH:mm:ss") : "Time unavailable";
        // A new trophy refreshes the visible update time immediately.
        m_lastUpdated = QDateTime::currentDateTime().toString("HH:mm:ss");
        m_lastTrophyTime = earned.isValid() ? earned.toLocalTime().toString("dd/MM HH:mm:ss") : m_lastUpdated;
        m_status = "New " + trophy.value("platform").toString() + " trophy - updated " + m_lastUpdated;
        m_notifications.enqueue(trophy);
        emit stateChanged();
        emit trophyEarned(trophy.value("type").toString());
        if (!m_noticeTimer.isActive()) showNextNotification();
    } else if (kind == "library") {
        if (message.value("reset").toBool()) m_library.clear();
        m_libraryTotal = message.value("total").toInt();
        for (const auto &value : message.value("titles").toArray()) {
            auto title = value.toObject().toVariantMap();
            if (title.value("name").toString().isEmpty() || !QStringList{"PS3", "PS4", "PS5"}.contains(title.value("platform").toString())) continue;
            if (QUrl(title.value("iconUrl").toString()).scheme() != "https") title["iconUrl"] = "";
            m_library.append(title);
        }
        emit libraryChanged();
    } else if (kind == "plan") {
        // Platinum suggestions (owner roadmap + live PowerPyx feed) ranked by the helper.
        m_plan = message.value("plan").toObject().toVariantMap();
        emit planChanged();
    } else if (kind == "deepStats") {
        // Statistics derived from the owner's cached trophy dates and rarity.
        m_deepStats = message.value("stats").toObject().toVariantMap();
        emit libraryChanged();
    } else if (kind == "titleTrophies") {
        const auto id = message.value("id").toString();
        if (message.contains("error")) {
            if (id == m_trophiesTitleId) { m_trophiesLoading = false; m_trophiesError = "Could not load trophies. Try again."; emit trophiesChanged(); }
            return;
        }
        QVariantList list;
        for (const auto &value : message.value("trophies").toArray()) {
            auto trophy = value.toObject().toVariantMap();
            const auto earned = QDateTime::fromString(trophy.value("earnedAt").toString(), Qt::ISODate);
            trophy["earnedTime"] = earned.isValid() ? earned.toLocalTime().toString("dd/MM/yyyy HH:mm") : "";
            if (QUrl(trophy.value("iconUrl").toString()).scheme() != "https") trophy["iconUrl"] = "";
            list.append(trophy);
        }
        m_trophyCache.insert(id, list);
        if (id == m_trophiesTitleId) { m_trophies = list; m_trophiesLoading = false; emit trophiesChanged(); }
    } else if (kind == "remembered") {
        m_status = message.value("ok").toBool() ? "PSN login saved securely on this device" : "Could not save PSN login on this device";
        emit stateChanged();
    } else if (kind == "error") {
        m_timeout.stop(); m_busy = false; m_live = false;
        const auto error = message.value("error").toString();
        if (error == "no_saved_login") {
            m_process.kill(); fail("PSN disconnected - connect once to save your login");
        } else if (error == "authentication" || error == "privacy" || error == "dependency" || error == "request_failed_fatal") {
            m_process.kill();
            fail(error == "request_failed_fatal" ? "Could not reach PSN. Reconnect to try again." : error == "authentication" ? "PSN authentication failed. Reconnect with a fresh NPSSO." : "PSN access failed. Check privacy and dependencies.");
        } else {
            m_retryMs = error == "rate_limit" ? 900000 : qMin(m_retryMs * 2, 900000);
            m_status = QString("Cached data - PSN unavailable. Retry in %1 s").arg(m_retryMs / 1000);
            m_poll.start(m_retryMs); emit stateChanged();
        }
    }
}

void DashboardController::showNextNotification() {
    if (!m_notifications.isEmpty()) { m_notification = m_notifications.dequeue(); m_noticeTimer.start(); }
    emit stateChanged();
}

void DashboardController::finish(int exitCode, QProcess::ExitStatus exitStatus) {
    Q_UNUSED(exitCode); Q_UNUSED(exitStatus);
    if (!m_active) return;
    receive();
    fail("PSN session ended. Reconnect to resume tracking.");
}

void DashboardController::fail(const QString &message) {
    m_timeout.stop(); m_poll.stop(); m_secret.fill('\0'); m_secret.clear(); m_output.clear();
    m_active = false; m_busy = false; m_live = false; m_status = message;
    if (m_trophiesLoading) { m_trophiesLoading = false; m_trophiesError = "PSN session ended."; emit trophiesChanged(); }
    emit stateChanged();
}

void DashboardController::disconnectPsn() {
    m_active = false; m_busy = false; m_poll.stop(); m_timeout.stop(); m_noticeTimer.stop();
    m_process.kill(); m_secret.fill('\0'); m_secret.clear(); m_output.clear();
    m_profile = Profile::empty(); m_live = false; m_status = "PSN disconnected";
    m_notifications.clear(); m_notification.clear(); m_lastUpdated.clear(); m_lastTrophyTime.clear();
    clearAccountData();
    emit profileChanged(); emit stateChanged();
}

void DashboardController::openLoginHelp() {
    QDesktopServices::openUrl(QUrl("https://ca.account.sony.com/api/v1/ssocookie"));
}

QVariantMap DashboardController::stats() const {
    return Stats::compute(m_library, m_profile.value("level"));
}

QString DashboardController::devicePayload() const {
    if (m_library.isEmpty()) return {};
    auto all = stats();
    all["rarity"] = m_deepStats.value("rarity");
    all["currentStreak"] = m_deepStats.value("currentStreak");
    return QString::fromUtf8(Stats::devicePayload(all));
}

