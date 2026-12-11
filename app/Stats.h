#pragma once
#include <QByteArray>
#include <QVariantList>
#include <QVariantMap>

// Collection statistics derived from the library summaries (no extra PSN requests).
namespace Stats {
QVariantMap compute(const QVariantList &library, const QVariant &level);
// Compact, versioned, single-line JSON for the planned ESP32-S3 USB serial link (< 512 bytes).
QByteArray devicePayload(const QVariantMap &stats);
}
