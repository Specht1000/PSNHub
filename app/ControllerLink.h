#pragma once
#include <QByteArray>
#include <QObject>
#include <QSerialPort>
#include <QTimer>

// USB CDC link to the ESP32-S3 controller (firmware/). Sends newline-delimited,
// versioned JSON: trophy alerts for the LEDs and the collection stats payload.
// Non-blocking: QSerialPort runs on the event loop, and a timer rescans for the
// controller every few seconds so it can be plugged in or out at any time.
// The controller never receives credentials or account identifiers.
class ControllerLink : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
public:
    explicit ControllerLink(QObject *parent = nullptr);
    void start();
    bool connected() const { return m_port.isOpen(); }

    // Message builders (public for tests). Empty result = nothing to send.
    static QByteArray trophyMessage(const QString &type, int seq);
    static QByteArray statsMessage(const QByteArray &payload);
    // Parses one line from the firmware; returns the button name for
    // {"v":1,"type":"button","name":"home"} (also up/down/left/right,
    // confirm, back, prev, next), otherwise an empty string.
    static QString buttonEvent(const QByteArray &line);
    // True for the controller's USB serial port. The firmware reports
    // manufacturer "SpechtHub" and product "PSNHub Controller"; Espressif's
    // USB vendor id is the fallback where the OS hides those strings.
    static bool isControllerPort(const QString &manufacturer, const QString &description,
                                 bool hasVendorId, quint16 vendorId);

public slots:
    void sendTrophy(const QString &type);
    void sendStats(const QString &payload);

signals:
    void connectedChanged();
    void buttonPressed(const QString &name);

private:
    void scan();
    void open(const QString &portName);
    void close();
    void write(const QByteArray &line);
    void drainInput();

    QSerialPort m_port;
    QTimer m_scan;
    QByteArray m_lastStats;
    QByteArray m_input;
    int m_seq = 0;
};
