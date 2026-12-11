#pragma once
#include <QObject>
#include <QThread>
#include <optional>

// Battery state of the Geekworm X1200 UPS under the Pi 5.
//  - Fuel gauge on I2C bus 1, address 0x36 (MAX1704x register map:
//    VCELL 0x02, SOC 0x04). VERIFY the gauge model on the bought board.
//  - GPIO6: external power present (high = OK), read with `pinctrl`.
// Reads happen on a worker thread every 10 s; nothing runs off Linux or when
// the gauge is missing, and `available` stays false (no simulated values).
class BatteryMonitor : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(int percent READ percent NOTIFY changed)
    Q_PROPERTY(double voltage READ voltage NOTIFY changed)
    Q_PROPERTY(bool charging READ charging NOTIFY changed)
    Q_PROPERTY(bool low READ low NOTIFY changed)
public:
    static constexpr int kLowPercent = 10;       // warning in the UI
    static constexpr int kShutdownPercent = 3;   // safe power-off on battery
    static constexpr int kShutdownReads = 3;     // consecutive low reads (30 s)

    explicit BatteryMonitor(QObject *parent = nullptr);
    ~BatteryMonitor() override;
    void start();

    bool available() const { return m_available; }
    int percent() const { return m_percent; }
    double voltage() const { return m_voltage; }
    bool charging() const { return m_charging; }
    bool low() const { return m_available && !m_charging && m_percent <= kLowPercent; }

    // Pure helpers, exposed for tests. Register words are big-endian.
    static int percentFromSoc(quint16 soc);       // 0..100
    static double voltsFromVcell(quint16 vcell);  // MAX17040: 1.25 mV per 16 counts
    // "6: ip pu | hi // GPIO6 = input" -> true; "| lo" -> false; other -> nullopt.
    static std::optional<bool> levelFromPinctrl(const QString &line);
    // Counts consecutive low reads on battery; true when it is time to power off.
    static bool updateShutdownCount(int &count, int percent, bool charging);

signals:
    void changed();
    void shutdownRequested();

private:
    void apply(bool ok, int percent, double volts, bool charging);
    QThread m_thread;
    bool m_available = false;
    int m_percent = 0;
    double m_voltage = 0;
    bool m_charging = false;
    int m_lowReads = 0;
};
