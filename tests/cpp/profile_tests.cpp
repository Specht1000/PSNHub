#include "Profile.h"
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QJsonObject sample{{"schemaVersion", 1}, {"source", "psn"}, {"onlineId", "TestPlayer"}, {"level", 50},
        {"counts", QJsonObject{{"platinum", 2}, {"gold", 3}, {"silver", 4}, {"bronze", 5}}},
        {"games", QJsonArray{QJsonObject{{"title", "Test title"}, {"progress", 80}}}}};
    QVariantMap profile;
    auto require = [](bool condition, const char *description) {
        if (!condition) qFatal("Contract failed: %s", description);
    };
    require(Profile::parse(sample, profile), "valid snapshot accepted");
    require(profile["trophies"].toList()[0].toMap()["count"].toInt() == 2, "platinum mapped correctly");
    const auto original = profile;
    auto invalid = sample;
    invalid["counts"] = QJsonObject{{"platinum", 2}};
    require(!Profile::parse(invalid, profile) && profile == original, "partial counts rejected atomically");
    invalid = sample; invalid["level"] = -1;
    require(!Profile::parse(invalid, profile), "negative level rejected");
    invalid = sample; invalid["games"] = QJsonArray{QJsonObject{{"title", "Test"}, {"progress", 101}}};
    require(!Profile::parse(invalid, profile), "invalid completion rejected");
    invalid = sample; invalid["level"] = 1.5;
    require(!Profile::parse(invalid, profile), "fractional level rejected");
    return 0;
}
