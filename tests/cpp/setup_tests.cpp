#include "ConfigServer.h"
#include "DashboardController.h"
#include "DeviceSystem.h"
#include <QEventLoop>
#include <QGuiApplication>
#include <QTcpSocket>
#include <QTimer>

// Sends one HTTP request to the setup server and returns the raw response.
static QByteArray call(quint16 port, const QByteArray &request) {
    QTcpSocket socket;
    socket.connectToHost("127.0.0.1", port);
    if (!socket.waitForConnected(3000)) return {};
    socket.write(request);
    QByteArray response;
    QEventLoop loop;
    QObject::connect(&socket, &QTcpSocket::readyRead, [&] { response += socket.readAll(); });
    QObject::connect(&socket, &QTcpSocket::disconnected, &loop, &QEventLoop::quit);
    QTimer::singleShot(3000, &loop, &QEventLoop::quit);
    loop.exec();
    return response + socket.readAll();
}

static QByteArray post(const QByteArray &path, const QByteArray &body, const QByteArray &headers) {
    return "POST " + path + " HTTP/1.1\r\nHost: x\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\n" + headers + "\r\n" + body;
}

int main(int argc, char *argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    const auto require = [](bool ok, const char *what) { if (!ok) qFatal("Setup failed: %s", what); };
    DashboardController dashboard(true, QString());
    DeviceSystem device;
    QObject window;
    window.setProperty("theme", "blue");
    window.setProperty("lang", "pt");
    ConfigServer server(&dashboard, &device);
    server.setWindow(&window);
    require(server.start(0), "listen");
    const quint16 port = server.port();
    const QByteArray csrf = "X-SpechtHub: 1\r\n";

    require(call(port, "GET / HTTP/1.1\r\nHost: x\r\n\r\n").contains("SpechtHub"), "page served");
    require(call(port, "GET /api/status HTTP/1.1\r\nHost: x\r\n\r\n").startsWith("HTTP/1.1 401"), "status needs pairing");
    require(call(port, post("/api/pair", "{\"code\":\"" + server.code().toLatin1() + "\"}", {})).startsWith("HTTP/1.1 403"), "pairing needs the header");
    const auto paired = call(port, post("/api/pair", "{\"code\":\"" + server.code().toLatin1() + "\"}", csrf));
    require(paired.startsWith("HTTP/1.1 200"), "pairing with the screen code");
    const auto start = paired.indexOf("sh_session="), end = paired.indexOf(';', start);
    const QByteArray session = "Cookie: " + paired.mid(start, end - start) + "\r\n";

    require(call(port, "GET /api/status HTTP/1.1\r\nHost: x\r\n" + session + "\r\n").contains("\"theme\":\"blue\""), "status with session");
    require(call(port, post("/api/settings", "{\"theme\":\"white\"}", session)).startsWith("HTTP/1.1 401"), "changes need the header");
    require(call(port, post("/api/settings", "{\"theme\":\"white\",\"lang\":\"en\"}", session + csrf)).startsWith("HTTP/1.1 200")
            && window.property("theme") == "white" && window.property("lang") == "en", "settings applied");
    require(call(port, post("/api/settings", "{\"theme\":\"pink\"}", session + csrf)).startsWith("HTTP/1.1 200") && window.property("theme") == "white", "unknown theme ignored");
    require(call(port, post("/api/settings", "{\"updateUrl\":\"http://x/m.json\"}", session + csrf)).startsWith("HTTP/1.1 400"), "plain HTTP manifest refused");
    require(call(port, post("/api/psn/login", "{\"npsso\":\"short\"}", session + csrf)).startsWith("HTTP/1.1 400"), "malformed NPSSO refused");
    require(call(port, post("/api/update/upload", "not gzip", session + csrf + "X-Version: 0.9.0\r\n")).startsWith("HTTP/1.1 400"), "non-gzip upload refused");

    server.newCode();
    require(call(port, "GET /api/status HTTP/1.1\r\nHost: x\r\n" + session + "\r\n").startsWith("HTTP/1.1 401"), "new code signs out");
    for (int i = 0; i < 5; ++i) call(port, post("/api/pair", "{\"code\":\"1\"}", csrf));
    require(call(port, post("/api/pair", "{\"code\":\"" + server.code().toLatin1() + "\"}", csrf)).startsWith("HTTP/1.1 429"), "lockout after 5 wrong codes");
    return 0;
}
