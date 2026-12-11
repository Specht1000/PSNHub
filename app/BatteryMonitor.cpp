#include "BatteryMonitor.h"

#include <QProcess>
#include <QRegularExpression>
#include <QTimer>

#ifdef Q_OS_LINUX
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace {
constexpr int kAddress = 0x36;
constexpr int kPowerGpio = 6;
constexpr int kIntervalMs = 10000;

// Reads one 16-bit big-endian register; false if the gauge does not answer.
bool readRegister(quint8 reg, quint16 &value) {
#ifdef Q_OS_LINUX
    const int fd = ::open("/dev/i2c-1", O_RDWR);   // X1200 gauge: I2C bus 1
    if (fd < 0) return false;
    bool ok = ::ioctl(fd, I2C_SLAVE, kAddress) >= 0 && ::write(fd, &reg, 1) == 1;
    quint8 buf[2] = {0, 0};
    ok = ok && ::read(fd, buf, 2) == 2;
    ::close(fd);
    if (ok) value = quint16(buf[0] << 8 | buf[1]);
    return ok;
#else
    Q_UNUSED(reg) Q_UNUSED(value)
    return false;
#endif
}

std::optional<bool> readPowerPresent() {
    QProcess p;
    p.start("pinctrl", {"get", QString::number(kPowerGpio)});
    if (!p.waitForFinished(2000) || p.exitCode() != 0) return std::nullopt;
    return BatteryMonitor::levelFromPinctrl(QString::fromUtf8(p.readAllStandardOutput()));
}
}  // namespace

BatteryMonitor::BatteryMonitor(QObject *parent) : QObject(parent) {}

BatteryMonitor::~BatteryMonitor() {
    m_thread.quit();
    m_thread.wait();
}

void BatteryMonitor::start() {
#ifdef Q_OS_LINUX
    if (m_thread.isRunning()) return;
    auto *timer = new QTimer;
    timer->setInterval(kIntervalMs);
    timer->moveToThread(&m_thread);
    auto poll = [this] {
        quint16 soc = 0, vcell = 0;
        const bool ok = readRegister(0x04, soc) && readRegister(0x02, vcell);
        const bool charging = readPowerPresent().value_or(false);
        QMetaObject::invokeMethod(this, [this, ok, soc, vcell, charging] {
            apply(ok, percentFromSoc(soc), voltsFromVcell(vcell), charging);
        }, Qt::QueuedConnection);
    };
    connect(timer, &QTimer::timeout, timer, poll);
    connect(&m_thread, &QThread::started, timer, [timer, poll] { poll(); timer->start(); });
    connect(&m_thread, &QThread::finished, timer, &QObject::deleteLater);
    m_thread.start();
#endif
}

void BatteryMonitor::apply(bool ok, int percent, double volts, bool charging) {
    if (!ok) {
        if (m_available) { m_available = false; emit changed(); }
        m_lowReads = 0;
        return;
    }
    m_available = true;
    m_percent = percent;
    m_voltage = volts;
    m_charging = charging;
    emit changed();
    if (updateShutdownCount(m_lowReads, percent, charging)) emit shutdownRequested();
}

int BatteryMonitor::percentFromSoc(quint16 soc) {
    // High byte = whole percent, low byte = 1/256 %.
    const int pct = int((soc + 128) >> 8);
    return qBound(0, pct, 100);
}

double BatteryMonitor::voltsFromVcell(quint16 vcell) {
    return (vcell >> 4) * 1.25 / 1000.0;
}

std::optional<bool> BatteryMonitor::levelFromPinctrl(const QString &line) {
    static const QRegularExpression re(R"(\|\s*(hi|lo)\b)");
    const auto m = re.match(line);
    if (!m.hasMatch()) return std::nullopt;
    return m.captured(1) == "hi";
}

bool BatteryMonitor::updateShutdownCount(int &count, int percent, bool charging) {
    if (charging || percent > kShutdownPercent) { count = 0; return false; }
    return ++count == kShutdownReads;   // fires once
}
