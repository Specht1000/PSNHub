#pragma once
#include <QJsonObject>
#include <QVariantMap>

namespace Profile {
QVariantMap empty();
// Reject incomplete responses instead of presenting missing counts as zero.
bool parse(const QJsonObject &json, QVariantMap &result);
}
