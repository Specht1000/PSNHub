#include "ControllerLink.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QtGlobal>

int main() {
    const auto require = [](bool ok, const char *what) { if (!ok) qFatal("ControllerLink failed: %s", what); };

    const auto gold = ControllerLink::trophyMessage("gold", 7);
    require(gold == "{\"v\":1,\"type\":\"trophy\",\"seq\":7,\"grade\":\"G\"}\n", "trophy line matches firmware protocol");
    const auto json = QJsonDocument::fromJson(gold.trimmed()).object();
    require(json["v"].toInt() == 1 && json["grade"] == "G", "trophy line is valid JSON");
    require(ControllerLink::trophyMessage("platinum", 1).contains("\"grade\":\"P\""), "platinum grade");
    require(ControllerLink::trophyMessage("bronze", 1).contains("\"grade\":\"B\""), "bronze grade");
    require(ControllerLink::trophyMessage("unknown", 1).isEmpty(), "unknown trophy type is not sent");

    require(ControllerLink::statsMessage("{\"v\":1,\"type\":\"stats\"}") == "{\"v\":1,\"type\":\"stats\"}\n", "stats line terminated");
    require(ControllerLink::statsMessage({}).isEmpty(), "empty stats not sent");
    require(ControllerLink::statsMessage(QByteArray(600, 'x')).isEmpty(), "oversized stats not sent");
    require(ControllerLink::statsMessage("a\nb").isEmpty(), "multi-line stats not sent");

    require(ControllerLink::isControllerPort("SpechtHub", "", false, 0), "matched by manufacturer");
    require(ControllerLink::isControllerPort("", "PSNHub Controller", false, 0), "matched by product");
    require(ControllerLink::isControllerPort("Microsoft", "USB Serial Device", true, 0x303A), "matched by Espressif vendor id");
    require(!ControllerLink::isControllerPort("FTDI", "USB Serial", true, 0x0403), "other serial ports ignored");
    require(ControllerLink::buttonEvent("{\"v\":1,\"type\":\"button\",\"name\":\"home\"}") == "home", "home button event");
    require(ControllerLink::buttonEvent("{\"v\":1,\"type\":\"button\",\"name\":\"left\"}") == "left", "navigation event");
    require(ControllerLink::buttonEvent("{\"v\":1,\"type\":\"button\",\"name\":\"confirm\"}") == "confirm", "confirm event");
    require(ControllerLink::buttonEvent("{\"v\":1,\"type\":\"button\",\"name\":\"reboot\"}").isEmpty(), "unknown button ignored");
    require(ControllerLink::buttonEvent("{\"v\":1,\"type\":\"ack\",\"seq\":1}").isEmpty(), "ack is not a button");
    require(ControllerLink::buttonEvent("garbage").isEmpty(), "malformed line ignored");
    return 0;
}
