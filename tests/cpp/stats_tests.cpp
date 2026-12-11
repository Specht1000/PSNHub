#include "Stats.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QtGlobal>

static QVariantMap counts(int p, int g, int s, int b) {
    return {{"platinum", p}, {"gold", g}, {"silver", s}, {"bronze", b}};
}

int main() {
    const auto require = [](bool ok, const char *what) { if (!ok) qFatal("Stats failed: %s", what); };
    const QVariantList library{
        QVariantMap{{"name", "Recent"}, {"platform", "PS5"}, {"progress", 100}, {"earned", counts(1, 2, 3, 4)}, {"defined", counts(1, 2, 3, 4)}},
        QVariantMap{{"name", "Almost"}, {"platform", "PS4"}, {"progress", 90}, {"earned", counts(0, 1, 0, 9)}, {"defined", counts(1, 2, 3, 10)}},
        QVariantMap{{"name", "Old"}, {"platform", "PS3"}, {"progress", 20}, {"earned", counts(0, 0, 1, 1)}, {"defined", counts(1, 5, 5, 20)}},
    };
    const auto s = Stats::compute(library, 439);
    require(s["games"] == 3 && s["completed"] == 1 && s["platinumGames"] == 1, "game counters");
    require(s["earned"] == 22 && s["averageProgress"] == 70, "earned and average progress");
    require(s["points"] == 300 + 180 + 90 + 60 + 90 + 135 + 30 + 15, "trophy points");
    require(s["closest"].toMap()["name"] == "Almost", "closest platinum");
    require(s["lastPlayed"] == "Recent", "last played");
    require(s["platforms"].toMap()["PS3"].toMap()["trophies"] == 2, "per platform");
    const auto payload = Stats::devicePayload(s);
    require(payload.size() < 512 && !payload.contains('\n'), "bounded single-line payload");
    const auto json = QJsonDocument::fromJson(payload).object();
    require(json["v"].toInt() == 1 && json["type"] == "stats" && json["lvl"].toInt() == 439, "versioned payload");
    const auto empty = Stats::compute({}, 1);
    require(empty["games"] == 0 && empty["completion"].toDouble() == 0.0, "empty library");
    return 0;
}
