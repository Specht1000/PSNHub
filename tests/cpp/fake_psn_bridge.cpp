#include <QCoreApplication>
#include <QFile>
#include <iostream>
#include <string>
#include <QJsonDocument>
#include <QJsonObject>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    std::string input;
    std::getline(std::cin, input);
    if (input == std::string(64, 'w') || input == std::string(64, 'x')) {
        QFile fixture(QStringLiteral(SPECHTHUB_SOURCE_DIR "/tests/fixtures/profile.json"));
        if (!fixture.open(QIODevice::ReadOnly)) return 1;
        QJsonObject message{{"kind", "snapshot"}, {"profile", QJsonDocument::fromJson(fixture.readAll()).object()}};
        std::cout << QJsonDocument(message).toJson(QJsonDocument::Compact).constData() << '\n';
        if (input == std::string(64, 'w'))
            std::cout << "{\"kind\":\"trophy\",\"trophy\":{\"name\":\"Test trophy\",\"type\":\"gold\",\"platform\":\"PS3\",\"game\":\"Test game\",\"earnedAt\":\"2026-01-01T10:00:00Z\"}}\n";
        std::cout << "{\"kind\":\"library\",\"reset\":true,\"total\":2,\"titles\":["
                     "{\"id\":\"NPWR00001_00\",\"name\":\"Test game\",\"platform\":\"PS5\",\"progress\":50,\"iconUrl\":\"http://insecure\"},"
                     "{\"id\":\"NPWR00002_00\",\"name\":\"\",\"platform\":\"PS4\",\"progress\":1}]}\n";
        std::cout << "{\"kind\":\"deepStats\",\"stats\":{\"scanned\":1,\"total\":1,\"currentStreak\":4,\"rarity\":{\"ultraRare\":2}}}\n";
        std::cout << "{\"kind\":\"ready\"}\n" << std::flush;
        while (std::getline(std::cin, input)) {
            if (input.rfind("trophies NPWR00001_00 PS5", 0) != 0) return 0;
            std::cout << "{\"kind\":\"titleTrophies\",\"id\":\"NPWR00001_00\",\"trophies\":["
                         "{\"name\":\"A\",\"type\":\"gold\",\"earned\":true,\"earnedAt\":\"2026-01-01T10:00:00Z\"},"
                         "{\"name\":\"B\",\"type\":\"bronze\",\"earned\":false,\"earnedAt\":\"\"}]}\n" << std::flush;
        }
        return 0;
    }
    if (input == "@stored") {
        std::cout << "{\"kind\":\"error\",\"error\":\"no_saved_login\"}\n" << std::flush;
        return 2;
    }
    if (input == std::string(64, 'y')) {
        std::cout << "{\"kind\":\"error\",\"error\":\"authentication\"}\n" << std::flush;
        return 1;
    }
    std::cout << "{\"schemaVersion\":1}";
    return 0;
}
