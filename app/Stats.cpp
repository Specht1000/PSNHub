#include "Stats.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>

namespace {
const QStringList kTypes{"platinum", "gold", "silver", "bronze"};
// Standard PSN trophy point values (PS3 platinum is 180).
int points(const QString &type, const QString &platform) {
    if (type == "platinum") return platform == "PS3" ? 180 : 300;
    if (type == "gold") return 90;
    if (type == "silver") return 30;
    return 15;
}
}

QVariantMap Stats::compute(const QVariantList &library, const QVariant &level) {
    QVariantMap earnedByType, platforms;
    for (const auto &t : kTypes) earnedByType[t] = 0;
    int games = 0, completed = 0, platinumGames = 0, earned = 0, defined = 0, progressSum = 0, totalPoints = 0;
    QVariantMap closest;
    for (const auto &value : library) {
        const auto title = value.toMap();
        const auto platform = title.value("platform").toString();
        const auto e = title.value("earned").toMap();
        const auto d = title.value("defined").toMap();
        const int progress = title.value("progress").toInt();
        ++games; progressSum += progress;
        if (progress >= 100) ++completed;
        if (e.value("platinum").toInt() > 0) ++platinumGames;
        int gameEarned = 0;
        for (const auto &t : kTypes) {
            const int n = e.value(t).toInt();
            earnedByType[t] = earnedByType[t].toInt() + n;
            gameEarned += n; defined += d.value(t).toInt();
            totalPoints += n * points(t, platform);
        }
        earned += gameEarned;
        auto p = platforms.value(platform).toMap();
        p["games"] = p.value("games").toInt() + 1;
        p["trophies"] = p.value("trophies").toInt() + gameEarned;
        platforms[platform] = p;
        // Closest platinum: highest progress among unfinished games that have a platinum.
        if (d.value("platinum").toInt() > 0 && e.value("platinum").toInt() == 0 && progress < 100
            && progress > closest.value("progress", -1).toInt())
            closest = QVariantMap{{"name", title.value("name")}, {"progress", progress}, {"platform", platform}};
    }
    QVariantMap result{
        {"level", level}, {"games", games}, {"completed", completed}, {"platinumGames", platinumGames},
        {"earned", earned}, {"defined", defined}, {"earnedByType", earnedByType}, {"platforms", platforms},
        {"points", totalPoints},
        {"averageProgress", games ? (progressSum + games / 2) / games : 0},
        {"completion", defined ? (earned * 1000 / defined) / 10.0 : 0.0},
        {"closest", closest},
        {"lastPlayed", library.isEmpty() ? QString() : library.first().toMap().value("name").toString()},
    };
    return result;
}

QByteArray Stats::devicePayload(const QVariantMap &stats) {
    const auto byType = stats.value("earnedByType").toMap();
    const auto platforms = stats.value("platforms").toMap();
    const auto closest = stats.value("closest").toMap();
    QJsonObject perPlatform;
    for (const auto &name : {QStringLiteral("PS3"), QStringLiteral("PS4"), QStringLiteral("PS5")}) {
        const auto p = platforms.value(name).toMap();
        perPlatform[name] = QJsonArray{p.value("games").toInt(), p.value("trophies").toInt()};
    }
    QJsonObject message{
        {"v", 1}, {"type", "stats"},
        {"lvl", stats.value("level").toInt()},
        {"t", QJsonArray{byType.value("platinum").toInt(), byType.value("gold").toInt(),
                         byType.value("silver").toInt(), byType.value("bronze").toInt()}},
        {"games", stats.value("games").toInt()}, {"done", stats.value("completed").toInt()},
        {"avg", stats.value("averageProgress").toInt()}, {"pts", stats.value("points").toInt()},
        {"pf", perPlatform},
        {"near", QJsonArray{closest.value("name").toString().left(40), closest.value("progress").toInt()}},
        {"last", stats.value("lastPlayed").toString().left(40)},
        {"ur", stats.value("rarity").toMap().value("ultraRare").toInt()},
        {"stk", stats.value("currentStreak").toInt()},
    };
    return QJsonDocument(message).toJson(QJsonDocument::Compact);
}
