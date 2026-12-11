#include "SpotifyClient.h"
#include <QGuiApplication>
#include <QJsonDocument>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    const auto require = [](bool ok, const char *what) { if (!ok) qFatal("Spotify failed: %s", what); };
    // RFC 7636 appendix B test vector.
    require(SpotifyClient::challengeFor("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk") == "E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM", "PKCE challenge");
    const QString code(40, 'a');
    require(SpotifyClient::codeFromRedirect("http://127.0.0.1:43821/callback?code=" + code + "&state=xyz", "xyz") == code, "code read");
    require(SpotifyClient::codeFromRedirect("http://127.0.0.1:43821/callback?code=" + code + "&state=bad", "xyz").isEmpty(), "state mismatch refused");
    require(SpotifyClient::codeFromRedirect("http://127.0.0.1:43821/callback?error=access_denied&state=xyz", "xyz").isEmpty(), "denied");
    require(SpotifyClient::codeFromRedirect("http://x/?code=" + code + "&state=", "").isEmpty(), "no pending login");

    const auto player = SpotifyClient::parsePlayer(QJsonDocument::fromJson(R"J({
        "is_playing": true, "progress_ms": 61000, "shuffle_state": false, "repeat_state": "context",
        "device": {"id": "d1", "name": "Raspberry", "volume_percent": 55},
        "context": {"uri": "spotify:playlist:abc"},
        "item": {"name": "Song", "duration_ms": 200000, "artists": [{"name": "A"}, {"name": "B"}],
                 "album": {"name": "Album", "images": [{"url": "https://i/640", "width": 640}, {"url": "https://i/300", "width": 300}, {"url": "https://i/64", "width": 64}]}}
    })J").object());
    require(player["track"] == "Song" && player["artist"] == "A, B" && player["album"] == "Album", "track fields");
    require(player["image"] == "https://i/300" && player["playing"] == true && player["volume"] == 55, "image, state, volume");
    require(player["repeat"] == "context" && player["context"] == "spotify:playlist:abc" && player["idle"] == false, "context");

    const auto lists = SpotifyClient::parsePlaylists(QJsonDocument::fromJson(R"J({"items": [
        {"name": "Mix", "uri": "spotify:playlist:1", "images": [{"url": "http://insecure/x"}], "tracks": {"total": 30}, "owner": {"display_name": "me"}},
        null, {"name": "Bad", "uri": "javascript:alert(1)"}]})J").object());
    require(lists.size() == 1 && lists[0].toMap()["tracks"] == 30 && lists[0].toMap()["image"] == "", "playlists filtered, http images dropped");
    const auto devices = SpotifyClient::parseDevices(QJsonDocument::fromJson(R"J({"devices": [
        {"id": "a", "name": "Phone", "type": "Smartphone", "is_active": true}, {"id": "b", "name": "TV", "is_restricted": true}]})J").object());
    require(devices.size() == 1 && devices[0].toMap()["active"] == true, "devices");

    const auto tracks = SpotifyClient::parseTracks(QJsonDocument::fromJson(R"J({"items": [
        {"item": {"uri": "spotify:track:1", "name": "New shape", "duration_ms": 1000, "artists": [{"name": "A"}]}},
        {"track": {"uri": "spotify:track:2", "name": "Old shape", "artists": []}},
        {"track": {"uri": "spotify:local:x", "name": "Local file"}}, {"track": null}]})J").object());
    require(tracks.size() == 2 && tracks[0].toMap()["name"] == "New shape" && tracks[1].toMap()["uri"] == "spotify:track:2", "track list shapes");
    const auto counted = SpotifyClient::parsePlaylists(QJsonDocument::fromJson(R"J({"items": [
        {"name": "N", "uri": "spotify:playlist:2", "items": {"total": 12}}]})J").object());
    require(counted[0].toMap()["tracks"] == 12, "new playlist item count");

    SpotifyClient client{QString()};
    require(!client.setClientId("not-an-id") && client.setClientId(QString(32, 'f')) && client.configured(), "client id validation");
    const auto url = client.beginLogin();
    require(url.startsWith("https://accounts.spotify.com/authorize?") && url.contains("code_challenge_method=S256") && !url.contains("secret"), "authorize address");
    client.setClientId({});
    return 0;
}
