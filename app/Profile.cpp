#include "Profile.h"
#include <QJsonArray>
#include <QUrl>
#include <cmath>

namespace {
bool integerInRange(const QJsonValue &value, int maximum) {
    const double number = value.toDouble(-1);
    return value.isDouble() && std::isfinite(number) && number >= 0
        && number <= maximum && std::floor(number) == number;
}
}

QVariantMap Profile::empty() {
    QVariantList trophies;
    const QStringList labels{"PLATINUM", "GOLD", "SILVER", "BRONZE"};
    const QStringList accents{"#7fb6ff", "#e7b53b", "#b8c3cf", "#c47a4a"};
    for (int i = 0; i < labels.size(); ++i)
        trophies.append(QVariantMap{{"label", labels[i]}, {"count", QStringLiteral("—")}, {"accent", accents[i]}});
    return {{"onlineId", "Connect your PSN"}, {"level", "—"}, {"trophies", trophies}, {"games", QVariantList{}}, {"avatarUrl", QString()}};
}

bool Profile::parse(const QJsonObject &json, QVariantMap &result) {
    if (json.value("schemaVersion").toInt() != 1 || json.value("source").toString() != "psn"
        || json.value("onlineId").toString().trimmed().isEmpty()
        || !integerInRange(json.value("level"), 100000)
        || !json.value("counts").isObject() || !json.value("games").isArray()) return false;
    auto candidate = empty();
    auto trophies = candidate["trophies"].toList();
    const auto counts = json.value("counts").toObject();
    const QStringList types{"platinum", "gold", "silver", "bronze"};
    for (int i = 0; i < types.size(); ++i) {
        if (!integerInRange(counts.value(types[i]), 100000000)) return false;
        auto trophy = trophies[i].toMap();
        trophy["count"] = counts.value(types[i]).toInt();
        trophies[i] = trophy;
    }
    QVariantList games;
    const auto titles = json.value("games").toArray();
    if (titles.size() > 3) return false;
    for (const auto &value : titles) {
        const auto game = value.toObject();
        if (game.value("title").toString().trimmed().isEmpty()
            || !integerInRange(game.value("progress"), 100)) return false;
        games.append(QVariantMap{{"title", game.value("title").toString()},
                                 {"progress", game.value("progress").toInt()}});
    }
    candidate["onlineId"] = json.value("onlineId").toString();
    candidate["level"] = json.value("level").toInt();
    candidate["trophies"] = trophies;
    candidate["games"] = games;
    const QUrl avatar(json.value("avatarUrl").toString());
    if (avatar.isValid() && avatar.scheme() == "https") candidate["avatarUrl"] = avatar.toString();
    result = candidate;
    return true;
}
