#include "DashboardController.h"
#include "DeviceSystem.h"
#include "ConfigServer.h"
#include "ControllerLink.h"
#include <QProcess>
#include "InputModeFilter.h"
#include "BatteryMonitor.h"
#include "SpotifyClient.h"
#include <QCommandLineParser>
#include <QDir>
#include <QFontDatabase>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlError>
#include <QQuickWindow>
#include <QQuickStyle>
#include <QTimer>
#include <QFont>

int main(int argc, char *argv[]) {
    // Offscreen switches must be set before constructing the GUI application.
    for (int i = 1; i < argc; ++i) {
        if (QByteArray(argv[i]) == "--smoke-test" || QByteArray(argv[i]) == "--screenshot") {
            qputenv("QT_QPA_PLATFORM", "offscreen"); qputenv("QT_QUICK_BACKEND", "software");
        }
    }
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Basic");
    QCoreApplication::setOrganizationName("SpechtHub");
    QCoreApplication::setApplicationName("SpechtHub");
    // Distance-field text remains sharp when the ultrawide scene is scaled.
    QQuickWindow::setTextRenderType(QQuickWindow::QtTextRendering);
#ifdef Q_OS_WIN
    QFontDatabase::addApplicationFont(qEnvironmentVariable("WINDIR", "C:/Windows") + "/Fonts/segoeui.ttf");
#endif
    const auto customFont = qEnvironmentVariable("SPECHTHUB_FONT");
    QStringList customFamilies;
    if (!customFont.isEmpty()) {
        const auto fontId = QFontDatabase::addApplicationFont(customFont);
        if (fontId >= 0) customFamilies = QFontDatabase::applicationFontFamilies(fontId);
    }
    const auto families = QFontDatabase::families();
    QString family = app.font().family();
    for (const auto &candidate : {QString("SST"), QString("SST Pro"), QString("Inter"), QString("Segoe UI"), QString("Noto Sans"), QString("DejaVu Sans"), QString("Arial")}) {
        if (families.contains(candidate, Qt::CaseInsensitive)) { family = candidate; break; }
    }
    for (const auto &installed : families) {
        if (installed.startsWith("SST", Qt::CaseInsensitive)) { family = installed; break; }
    }
    if (!customFamilies.isEmpty()) family = customFamilies.first();
    QFont applicationFont(family); applicationFont.setPixelSize(15); app.setFont(applicationFont);
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({"demo", "Use explicitly simulated fixture data"});
    parser.addOption({"fullscreen", "Run fullscreen"});
    parser.addOption({"connect", "Open the local PSN authentication dialog"});
    parser.addOption({"no-auto-connect", "Do not connect with the saved PSN login at startup"});
    parser.addOption({"smoke-test", "Load QML offscreen and exit"});
    parser.addOption({"screenshot", "Save an offscreen screenshot", "path"});
    parser.addOption({"pad", "Send controller inputs after start, e.g. down,right (for screenshots)", "names"});
    parser.addOption({"tab", "Open a page at startup (0-6; 6 = Spotify)", "index"});
    parser.addOption({"theme", "Colour theme: black, blue or white (saved)", "name"});
    parser.addOption({"lang", "Interface language: pt or en (saved)", "code"});
    parser.addOption({"config-port", "Port of the local-network setup page (0 disables; default 8080)", "port", "8080"});
    parser.addOption({"guide", "Open a PowerPyx guide in the reader at startup", "url"});
    parser.addOption({"python", "Python executable used by the PSN adapter", "path"});
    parser.process(app);
    QString python = parser.value("python");
    if (python.isEmpty()) {
#ifdef Q_OS_WIN
        python = QStringLiteral(SPECHTHUB_SOURCE_DIR "/.venv/Scripts/python.exe");
#else
        python = QStringLiteral(SPECHTHUB_SOURCE_DIR "/.venv/bin/python");
#endif
    }
    DashboardController controller(parser.isSet("demo"), python);
    bool qmlWarnings = false;
    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, &app,
        [&qmlWarnings](const QList<QQmlError> &) { qmlWarnings = true; });
    DeviceSystem device;
    engine.rootContext()->setContextProperty("dashboard", &controller);
    engine.rootContext()->setContextProperty("device", &device);
    SpotifyClient spotify(parser.isSet("smoke-test") || parser.isSet("screenshot") ? QString() : python);
    engine.rootContext()->setContextProperty("spotify", &spotify);
    ConfigServer setup(&controller, &device);
    setup.setSpotify(&spotify);
    engine.rootContext()->setContextProperty("setup", &setup);
    // Handheld controller (ESP32-S3) link; started below only for live runs.
    ControllerLink controllerLink;
    engine.rootContext()->setContextProperty("handheld", &controllerLink);
    // X1200 UPS battery; only read on the device, never simulated.
    BatteryMonitor battery;
    engine.rootContext()->setContextProperty("battery", &battery);
    engine.setInitialProperties({{"connectOnLaunch", parser.isSet("connect")}});
    engine.load(QUrl("qrc:/spechthub/qml/Main.qml"));
    if (engine.rootObjects().isEmpty()) return 1;
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (!window) return 1;
    if (QStringList{"black", "blue", "white"}.contains(parser.value("theme"))) window->setProperty("theme", parser.value("theme"));
    if (QStringList{"pt", "en"}.contains(parser.value("lang"))) window->setProperty("lang", parser.value("lang"));
    if (parser.isSet("tab")) window->setProperty("selectedTab", qBound(0, parser.value("tab").toInt(), 6));
    if (parser.isSet("fullscreen")) window->showFullScreen();
    // Any touch or click switches the UI to touch mode (hides the focus aura).
    InputModeFilter inputModeFilter(window);
    app.installEventFilter(&inputModeFilter);
    const bool offline = parser.isSet("smoke-test") || parser.isSet("screenshot") || parser.isSet("demo");
    // Live trophies and stats only, never demo data. Home returns to the first page.
    if (!offline) {
        QObject::connect(&controllerLink, &ControllerLink::buttonPressed, window,
            [window](const QString &name) { QMetaObject::invokeMethod(window, "padInput", Q_ARG(QVariant, name)); });
        QObject::connect(&controller, &DashboardController::trophyEarned, &controllerLink, &ControllerLink::sendTrophy);
        QObject::connect(&controller, &DashboardController::libraryChanged, &controllerLink,
            [&] { controllerLink.sendStats(controller.devicePayload()); });
        controllerLink.start();
        battery.start();
        // Safe power-off when the battery is nearly empty and unplugged.
        QObject::connect(&battery, &BatteryMonitor::shutdownRequested, &app, [] {
            QProcess::startDetached("systemctl", {"poweroff"});
        });
    }
    if (!offline && !parser.isSet("connect") && !parser.isSet("no-auto-connect"))
        QTimer::singleShot(0, &controller, &DashboardController::autoConnect);
    if (parser.isSet("smoke-test")) {
        // Exercise all pages and the transient notification without network access.
        QTimer::singleShot(100, window, [window] { window->setProperty("selectedTab", 1); });
        QTimer::singleShot(200, window, [window] { window->setProperty("selectedTab", 2); });
        QTimer::singleShot(300, window, [window] { window->setProperty("selectedTab", 3); });
        QTimer::singleShot(400, window, [window] { window->setProperty("selectedTab", 4); });
        QTimer::singleShot(500, window, [window] { window->setProperty("selectedTab", 5); });
        QTimer::singleShot(550, window, [window] { window->setProperty("celebration", true); });
        // Controller navigation (no "confirm": it could open links).
        QTimer::singleShot(600, window, [window] {
            for (const char *name : {"down", "right", "down", "left", "up", "next", "prev", "back"})
                QMetaObject::invokeMethod(window, "padInput", Q_ARG(QVariant, QString::fromLatin1(name)));
        });
        QTimer::singleShot(700, &app, &QCoreApplication::quit);
    }
    setup.setWindow(window);
    const int setupPort = parser.value("config-port").toInt();
    if (!parser.isSet("smoke-test") && !parser.isSet("screenshot") && setupPort > 0 && setupPort < 65536) setup.start(static_cast<quint16>(setupPort));
    if (parser.isSet("guide")) device.openGuide(parser.value("guide"));
    if (parser.isSet("pad")) QTimer::singleShot(300, window, [window, names = parser.value("pad").split(',')] {
        for (const auto &name : names) QMetaObject::invokeMethod(window, "padInput", Q_ARG(QVariant, name.trimmed()));
    });
    if (parser.isSet("screenshot")) QTimer::singleShot(parser.isSet("guide") ? 6000 : 800, &app, [&] {
        const auto path = parser.value("screenshot");
        const auto directory = QFileInfo(path).absolutePath();
        QDir().mkpath(directory);
        app.exit(window->grabWindow().save(path) ? 0 : 1);
    });
    const int result = app.exec();
    return qmlWarnings && (parser.isSet("smoke-test") || parser.isSet("screenshot")) ? 1 : result;
}
