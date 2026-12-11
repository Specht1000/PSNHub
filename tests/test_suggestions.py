import unittest
from spechthub.suggestions import GuideFeed, identity, parse_feed, rank, same_franchise

ITEM = """<item><title>{title}</title><link>https://www.powerpyx.com/{slug}/</link>
<pubDate>Wed, 18 Nov 2026 11:00:01 +0000</pubDate><description><![CDATA[<p>{title} Trophy Roadmap Estimated trophy difficulty: 3/10
Approximate amount of time to platinum: 20-25 hours Offline Trophies: 36 (1, 4, 9, 22) Online Trophies: {online}
Number of missable trophies: 2 Glitched trophies: 0 Does difficulty affect trophies? No</p>]]></description></item>"""


def feed(*items):
    return "<rss><channel>" + "".join(items) + "</channel></rss>"


class SuggestionTests(unittest.TestCase):
    def test_feed_parses_roadmaps_and_skips_other_posts(self):
        xml = feed(ITEM.format(title="A Plague Tale Requiem Trophy Guide &amp; Roadmap", slug="apt", online=0),
                   ITEM.format(title="Some DLC Trophy Guide &amp; Roadmap", slug="dlc", online=0),
                   "<item><title>GTA 6 All Animals</title><link>https://www.powerpyx.com/x/</link><description>x</description></item>",
                   ITEM.format(title="Evil Trophy Guide &amp; Roadmap", slug="", online=0).replace("https://www.powerpyx.com/", "http://evil.example/"))
        guides = parse_feed(xml)
        self.assertEqual([g["name"] for g in guides], ["A Plague Tale Requiem"])
        self.assertEqual((guides[0]["difficulty"], guides[0]["time"], guides[0]["online"]), ("3/10", "20-25 hours", 0))

    def test_feed_tolerates_format_variations(self):
        def item(title, body):
            return ("<item><title>%s</title><link>https://www.powerpyx.com/x-%d/</link><description><![CDATA[%s]]></description></item>"
                    % (title, abs(hash(title)), body))
        xml = feed(
            item("AC Shadows Trophy Guide &amp; Roadmap", "Estimated trophy difficulty: 3.5/10 Approximate amount of time to platinum: 50-75 hours Offline Trophies: 0 Online Trophies: 55 (1, 1, 10, 43) – all online"),
            item("Hogwarts Legacy Trophy Guide &amp; Roadmap", "Estimated trophy difficulty: 3/10 Approximate amount of time to platinum: 60-80 hours Offline Trophies: 46 Online Trophies: 0 Number of missable trophies: 4 – the trophies for houses"),
            item("RE4 Remake Trophy Guide &amp; Roadmap", "Estimated trophy difficulty: 6/10 Approximate amount of time to platinum: 30-40 Hours Offline Trophies: 40 (1, 4, 10, 35) Number of missable trophies: All story"),
            item("Season Trophy Guide &amp; Roadmap", "Estimated trophy difficulty: 1/10 Approximate amount of time to 100%: 2-4 hours Offline Trophies: 16"))
        guides = {g["name"]: g for g in parse_feed(xml)}
        self.assertEqual(sorted(guides), ["AC Shadows", "Hogwarts Legacy", "RE4 Remake"])  # no platinum: skipped
        self.assertEqual(guides["AC Shadows"]["online"], 55)
        self.assertEqual(guides["RE4 Remake"]["online"], 0)
        self.assertTrue(guides["Hogwarts Legacy"]["missable"].startswith("4"))

    def test_feed_reads_only_new_pages_and_survives_offline(self):
        pages = {1: feed(ITEM.format(title="New Trophy Guide &amp; Roadmap", slug="new", online=0),
                         ITEM.format(title="Old Trophy Guide &amp; Roadmap", slug="old", online=0))}
        calls = []
        def fetch(page):
            calls.append(page)
            if page not in pages:
                raise OSError("offline")
            return pages[page]
        import tempfile, pathlib
        with tempfile.TemporaryDirectory() as folder:
            path = pathlib.Path(folder) / "g.json"
            first = GuideFeed(path, fetch=fetch, clock=lambda: 1e6, sleep=lambda s: None)
            self.assertTrue(first.refresh())
            self.assertEqual(calls, [1, 2])  # page 2 failed: kept page 1
            again = GuideFeed(path, fetch=fetch, clock=lambda: 1e6 + 10, sleep=lambda s: None)
            self.assertFalse(again.due())
            self.assertEqual(len(again.guides), 2)

    def test_identity_and_franchise(self):
        self.assertNotEqual(identity("Call of Duty: Black Ops"), identity("Call of Duty®: Black Ops II"))
        self.assertEqual(identity("Marvel's Wolverine"), identity("Marvel’s Wolverine"))
        self.assertTrue(same_franchise("Metal Gear Solid Δ", "METAL GEAR SOLID V: THE PHANTOM PAIN"))
        self.assertFalse(same_franchise("The Wolf Among Us", "Uncharted 2: Among Thieves"))
        self.assertFalse(same_franchise("007 First Light", "inFAMOUS First Light"))

    def test_rank_prefers_taste_hides_platinumed_and_merges_sources(self):
        library = [
            {"name": "Resident Evil 4", "progress": 100, "earned": {"platinum": 1}, "defined": {"platinum": 1}},
            {"name": "Mad Max", "progress": 82, "earned": {"platinum": 0}, "defined": {"platinum": 1}},
            {"name": "GRIS", "progress": 100, "earned": {"platinum": 1}, "defined": {"platinum": 1}},
        ]
        library.append({"name": "Mad Max 2", "id": "NPWR00001_00", "platform": "PS4", "iconUrl": "https://img/x.png",
                        "progress": 30, "earned": {"platinum": 0}, "defined": {"platinum": 1}})
        roadmap = [{"order": 1, "name": "GRIS", "time": "5–7 h", "difficulty": "2/10", "online": "Não"},
                   {"order": 2, "name": "Resident Evil 7", "time": "20–30 h", "difficulty": "4/10", "online": "Não"}]
        guides = [{"name": "Resident Evil 7", "link": "https://www.powerpyx.com/re7/", "time": "20 hours", "difficulty": "4/10", "online": 0, "missable": "0"},
                  {"name": "GRIS", "link": "https://www.powerpyx.com/gris/", "time": "5 hours", "difficulty": "2/10", "online": 0, "missable": "0"},
                  {"name": "Mad Max 2", "link": "https://www.powerpyx.com/mm2/", "time": "30 hours", "difficulty": "3/10", "online": 0, "missable": "0"},
                  {"name": "Unrelated Puzzle", "link": "https://www.powerpyx.com/u/", "time": "200 hours", "difficulty": "9/10", "online": 5, "missable": "0"}]
        plan = rank(library, roadmap, guides)
        names = [i["name"] for i in plan["items"]]
        self.assertNotIn("GRIS", names)
        self.assertEqual(plan["done"], 1)
        self.assertEqual(names[0], "Resident Evil 7")
        self.assertEqual(names.count("Resident Evil 7"), 1)
        self.assertEqual(plan["items"][0]["link"], "https://www.powerpyx.com/re7/")
        self.assertIn({"kind": "platinumed", "value": "Resident Evil 4"}, plan["items"][0]["why"])
        self.assertIn({"kind": "roadmap", "value": "2"}, plan["items"][0]["why"])
        self.assertTrue(all(i["source"] == "powerpyx" for i in plan["items"]))  # roadmap-only entries are not suggested
        started = next(i for i in plan["items"] if i["name"] == "Mad Max 2")
        self.assertEqual((started["titleId"], started["platform"], started["image"]), ("NPWR00001_00", "PS4", "https://img/x.png"))
        self.assertEqual(plan["finish"][0]["name"], "Mad Max")

    def test_ps3_title_with_similar_name_is_not_the_web_game(self):
        library = [{"name": "Wolverine Trophies", "id": "NPWR1", "platform": "PS3", "progress": 11, "earned": {"platinum": 0}}]
        guides = [{"name": "Marvel's Wolverine", "link": "https://www.powerpyx.com/w/", "time": "15 hours", "difficulty": "2/10", "online": 0, "missable": "0"}]
        item = rank(library, [], guides)["items"][0]
        self.assertEqual((item["status"], item["titleId"]), ("new", ""))

    def test_trademark_signs_and_any_platinumed_version_hide_a_game(self):
        library = [{"name": "ELDEN RING\u2122", "platform": "PS4", "progress": 100, "earned": {"platinum": 1}},
                   {"name": "ELDEN RING\u2122", "platform": "PS5", "progress": 40, "earned": {"platinum": 0}},
                   {"name": "The Last of Us\u2122 Part I", "platform": "PS5", "progress": 100, "earned": {"platinum": 1}}]
        guides = [{"name": "Elden Ring", "link": "https://www.powerpyx.com/er/", "time": "80 hours", "difficulty": "5/10", "online": 0, "missable": ""},
                  {"name": "The Last of Us PS5 Remake", "link": "https://www.powerpyx.com/tlou/", "time": "20 hours", "difficulty": "2/10", "online": 0, "missable": ""}]
        plan = rank(library, [], guides)
        self.assertEqual((plan["items"], plan["done"]), ([], 2))

    def test_cover_art_is_fetched_once_and_kept(self):
        import tempfile
        from pathlib import Path
        calls = []
        with tempfile.TemporaryDirectory() as folder:
            feed = GuideFeed(Path(folder) / "g.json", fetch=lambda p: "", sleep=lambda s: None,
                             image=lambda link: calls.append(link) or "https://www.powerpyx.com/wp-content/uploads/a.jpg")
            feed.guides = [{"name": "A", "link": "https://www.powerpyx.com/a/"}, {"name": "B", "link": "https://www.powerpyx.com/b/"}]
            self.assertTrue(feed.fill_images({"https://www.powerpyx.com/a/"}))
            self.assertFalse(feed.fill_images({"https://www.powerpyx.com/a/"}))
            self.assertEqual(calls, ["https://www.powerpyx.com/a/"])
            self.assertEqual(GuideFeed(Path(folder) / "g.json").guides[0]["image"], "https://www.powerpyx.com/wp-content/uploads/a.jpg")


if __name__ == "__main__":
    unittest.main()
