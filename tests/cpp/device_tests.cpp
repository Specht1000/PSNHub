#include "DeviceSystem.h"
#include "GuideParser.h"
#include <QCoreApplication>
#include <QtGlobal>

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    const auto require = [](bool ok, const char *what) { if (!ok) qFatal("Device failed: %s", what); };

    const QString page = QStringLiteral(
        "<h1 class=\"entry-title\" itemprop=\"headline\">Game Trophy Guide &#038; Roadmap</h1>"
        "<div class=\"entry-content\" itemprop=\"text\"><script>alert(1)</script>"
        "<h3>Step 1: Story</h3><p>Play on <strong>Easy</strong>&nbsp;difficulty &#8211; it&#8217;s fine.</p>"
        "<p><img class=\"inlineimg\" title=\"Gold Trophy\" src=\"x\"> <b>Hero</b><br/>Beat the game.</p>"
        "<ul><li>Collect all items</li></ul></div><h3>Comments</h3><p>spam</p>");
    const auto guide = GuideParser::parse(page);
    require(guide["title"] == "Game Trophy Guide & Roadmap", "title and entities");
    const auto blocks = guide["blocks"].toList();
    require(blocks.size() == 4, "blocks stop before comments, scripts dropped");
    require(blocks[0].toMap()["kind"] == "h" && blocks[0].toMap()["text"] == "Step 1: Story", "heading");
    require(blocks[1].toMap()["text"] == QString::fromUtf8("Play on Easy difficulty – it’s fine."), "paragraph text");
    require(blocks[2].toMap()["trophy"] == "gold" && blocks[2].toMap()["text"] == "Hero Beat the game.", "trophy block");
    require(blocks[3].toMap()["kind"] == "li", "list item");
    require(GuideParser::parse("<p>no article</p>")["blocks"].toList().isEmpty(), "pages without an article");

    require(DeviceSystem::isNewer("0.3.0", "0.2.0") && !DeviceSystem::isNewer("0.2.0", "0.2.0")
            && !DeviceSystem::isNewer("0.1.9", "0.2.0") && !DeviceSystem::isNewer("garbage", "0.2.0"), "version order");
    qputenv("SPECHTHUB_UPDATE_URL", "http://insecure.example/manifest.json");
    DeviceSystem insecure;
    require(insecure.updateState() == "unconfigured", "plain HTTP update sources are refused");
    require(!insecure.info()["appVersion"].toString().isEmpty() && !insecure.info()["os"].toString().isEmpty(), "system info");
    return 0;
}
