#include "DashboardController.h"
#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <QDebug>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (argc != 2) return 2;
    const auto require = [](bool condition, const char *description) {
        if (!condition) qFatal("Controller failed: %s", description);
    };
    const auto waitFor = [](DashboardController &controller) {
        QEventLoop loop;
        QTimer deadline;
        deadline.setSingleShot(true);
        QObject::connect(&deadline, &QTimer::timeout, &loop, &QEventLoop::quit);
        QObject::connect(&controller, &DashboardController::stateChanged, &loop, [&] {
            if (!controller.busy()) loop.quit();
        });
        deadline.start(5000);
        if (controller.busy()) loop.exec();
        return !controller.busy();
    };
    DashboardController controller(false, QString::fromLocal8Bit(argv[1]));
    require(!controller.live() && controller.profile()["games"].toList().isEmpty(), "disconnected starts empty");
    controller.connectPsn("invalid");
    require(!controller.busy() && !controller.live(), "bad credential format stays offline");
    controller.connectPsn(QString(64, 'x'));
    const bool completed = waitFor(controller);
    if (!completed || !controller.live()) qWarning() << controller.status();
    require(completed && controller.live(), "async bridge result becomes a real snapshot");
    require(controller.profile()["onlineId"] == "DemoPlayer", "account identity comes from bridge");
    controller.disconnectPsn();
    require(!controller.live() && controller.profile()["games"].toList().isEmpty(), "disconnect removes personal data");
    controller.connectPsn(QString(64, 'x'));
    require(!controller.busy() && !controller.live(), "cooldown prevents immediate retries");
    DashboardController failed(false, QString::fromLocal8Bit(argv[1]));
    failed.connectPsn(QString(64, 'y'));
    require(waitFor(failed) && !failed.live() && failed.status().contains("authentication failed"), "safe authentication error");
    DashboardController malformed(false, QString::fromLocal8Bit(argv[1]));
    malformed.connectPsn(QString(64, 'z'));
    require(waitFor(malformed) && !malformed.live(), "malformed helper output is rejected");
    DashboardController streaming(false, QString::fromLocal8Bit(argv[1]));
    QStringList earnedTypes;
    QObject::connect(&streaming, &DashboardController::trophyEarned, [&](const QString &type) { earnedTypes << type; });
    streaming.connectPsn(QString(64, 'w'));
    require(waitFor(streaming) && streaming.live(), "streamed snapshot accepted");
    require(!streaming.lastUpdated().isEmpty(), "successful refresh updates timestamp");
    require(streaming.notificationVisible() && streaming.notification()["platform"] == "PS3", "real trophy notification delivered");
    require(!streaming.lastTrophyTime().isEmpty(), "new trophy updates trophy time");
    require(earnedTypes == QStringList{"gold"}, "live trophy forwarded to the handheld controller");
    require(streaming.deepStats()["currentStreak"].toInt() == 4, "deep statistics received");
    require(streaming.devicePayload().contains("\"ur\":2"), "payload includes rarity");
    require(streaming.library().size() == 1 && streaming.libraryTotal() == 2, "library keeps only valid titles");
    require(streaming.library().first().toMap()["iconUrl"].toString().isEmpty(), "insecure icon URLs are dropped");
    streaming.loadTrophies("NPWR00001_00\nrefresh", "PS5");
    require(streaming.trophiesTitleId().isEmpty(), "invalid title id is never sent to the helper");
    streaming.loadTrophies("NPWR00001_00", "PS5");
    {
        QEventLoop loop; QTimer deadline; deadline.setSingleShot(true);
        QObject::connect(&deadline, &QTimer::timeout, &loop, &QEventLoop::quit);
        QObject::connect(&streaming, &DashboardController::trophiesChanged, &loop, [&] { if (!streaming.trophiesLoading()) loop.quit(); });
        deadline.start(5000); if (streaming.trophiesLoading()) loop.exec();
    }
    require(streaming.trophies().size() == 2 && !streaming.trophies().first().toMap()["earnedTime"].toString().isEmpty(), "title trophies loaded");
    streaming.disconnectPsn();
    require(streaming.library().isEmpty() && streaming.trophies().isEmpty() && streaming.deepStats().isEmpty(), "disconnect clears trophy library");
    DashboardController saved(false, QString::fromLocal8Bit(argv[1]));
    saved.autoConnect();
    require(waitFor(saved) && !saved.live() && saved.status().contains("connect once"), "missing saved login stays offline");
    require(!streaming.notificationVisible() && streaming.notification().isEmpty(), "disconnect clears notifications");
    return 0;
}
