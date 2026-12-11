#include "BatteryMonitor.h"

#include <cstdio>
#include <cstdlib>

static void require(bool ok, const char *what) {
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", what); std::exit(1); }
}

int main() {
    require(BatteryMonitor::percentFromSoc(0x5A00) == 90, "90 % from SOC high byte");
    require(BatteryMonitor::percentFromSoc(0x4980) == 74, "rounds the 1/256 fraction");
    require(BatteryMonitor::percentFromSoc(0x7000) == 100, "clamped to 100 %");
    // 4.000 V = 3200 counts of 1.25 mV, shifted left by 4 in the register.
    const double v = BatteryMonitor::voltsFromVcell(quint16(3200 << 4));
    require(v > 3.999 && v < 4.001, "VCELL to volts");
    require(BatteryMonitor::levelFromPinctrl("6: ip pu | hi // GPIO6 = input") == true, "power present");
    require(BatteryMonitor::levelFromPinctrl(" 6: ip pd | lo // GPIO6 = input\n") == false, "power lost");
    require(!BatteryMonitor::levelFromPinctrl("pinctrl: not found").has_value(), "unknown output");
    int count = 0;
    require(!BatteryMonitor::updateShutdownCount(count, 3, false), "first low read");
    require(!BatteryMonitor::updateShutdownCount(count, 2, false), "second low read");
    require(BatteryMonitor::updateShutdownCount(count, 2, false), "third low read powers off");
    require(!BatteryMonitor::updateShutdownCount(count, 1, false), "fires only once");
    count = 2;
    require(!BatteryMonitor::updateShutdownCount(count, 2, true) && count == 0, "charging resets");
    std::puts("battery tests passed");
    return 0;
}
