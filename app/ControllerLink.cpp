#include "ControllerLink.h"

#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSerialPortInfo>

namespace {
constexpr int kScanIntervalMs = 3000;
constexpr int kMaxLine = 512;          // firmware limit, newline included
constexpr quint16 kEspressifVid = 0x303A;
constexpr int kMaxInput = 4096;        // replies are discarded; cap the buffer
}

ControllerLink::ControllerLink(QObject *parent) : QObject(parent) {
    m_scan.setInterval(kScanIntervalMs);
    connect(&m_scan, &QTimer::timeout, this, &ControllerLink::scan);
    connect(&m_port, &QSerialPort::readyRead, this, &ControllerLink::drainInput);
    connect(&m_port, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError error) {
        // Unplugging shows up as a resource or permission error: rescan later.
        if (error != QSerialPort::NoError && error != QSerialPort::TimeoutError) close();
    });
}

void ControllerLink::start() {
    m_scan.start();
    scan();
}

bool ControllerLink::isControllerPort(const QString &manufacturer, const QString &description,
                                      bool hasVendorId, quint16 vendorId) {
    if (manufacturer.compare("SpechtHub", Qt::CaseInsensitive) == 0) return true;
    if (description.contains("PSNHub Controller", Qt::CaseInsensitive)) return true;
    return hasVendorId && vendorId == kEspressifVid;
}

QByteArray ControllerLink::trophyMessage(const QString &type, int seq) {
    static const QHash<QString, char> grades{
        {"platinum", 'P'}, {"gold", 'G'}, {"silver", 'S'}, {"bronze", 'B'}};
    const auto grade = grades.value(type, 0);
    if (!grade) return {};
    return QByteArray("{\"v\":1,\"type\":\"trophy\",\"seq\":") + QByteArray::number(seq) +
           ",\"grade\":\"" + grade + "\"}\n";
}

QString ControllerLink::buttonEvent(const QByteArray &line) {
    if (line.size() > kMaxLine) return {};
    const auto json = QJsonDocument::fromJson(line).object();
    if (json.value("v").toInt() != 1 || json.value("type").toString() != "button") return {};
    const auto name = json.value("name").toString();
    static const QStringList known{"home", "up", "down", "left", "right", "confirm", "back", "prev", "next"};
    return known.contains(name) ? name : QString();
}

QByteArray ControllerLink::statsMessage(const QByteArray &payload) {
    // Stats::devicePayload already builds a single-line versioned object.
    if (payload.isEmpty() || payload.contains('\n') || payload.size() + 1 > kMaxLine) return {};
    return payload + '\n';
}

void ControllerLink::sendTrophy(const QString &type) {
    // A trophy is a moment: if the controller is absent it is not queued.
    write(trophyMessage(type, ++m_seq));
}

void ControllerLink::sendStats(const QString &payload) {
    const auto line = statsMessage(payload.toUtf8());
    if (line.isEmpty()) return;
    m_lastStats = line;  // resent whenever the controller (re)connects
    write(line);
}

void ControllerLink::scan() {
    if (m_port.isOpen()) return;
    const auto forced = qEnvironmentVariable("SPECHTHUB_CONTROLLER_PORT");
    if (!forced.isEmpty()) {
        open(forced);
        return;
    }
    for (const auto &info : QSerialPortInfo::availablePorts()) {
        if (isControllerPort(info.manufacturer(), info.description(), info.hasVendorIdentifier(),
                             info.vendorIdentifier())) {
            open(info.portName());
            return;
        }
    }
}

void ControllerLink::open(const QString &portName) {
    m_port.setPortName(portName);
    m_port.setBaudRate(QSerialPort::Baud115200);  // ignored by USB CDC, set for clarity
    if (!m_port.open(QIODevice::ReadWrite)) return;
    m_port.setDataTerminalReady(true);
    m_input.clear();
    emit connectedChanged();
    if (!m_lastStats.isEmpty()) write(m_lastStats);
}

void ControllerLink::close() {
    if (!m_port.isOpen()) return;
    m_port.close();
    emit connectedChanged();
}

void ControllerLink::write(const QByteArray &line) {
    if (line.isEmpty() || !m_port.isOpen()) return;
    if (m_port.write(line) != line.size()) close();
}

void ControllerLink::drainInput() {
    // Button events are forwarded; ack/error replies are read and dropped.
    m_input += m_port.readAll();
    int end;
    while ((end = m_input.indexOf('\n')) >= 0) {
        const auto name = buttonEvent(m_input.left(end));
        m_input.remove(0, end + 1);
        if (!name.isEmpty()) emit buttonPressed(name);
    }
    if (m_input.size() > kMaxInput) m_input.clear();
}
