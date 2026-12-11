from datetime import datetime, timezone
from pathlib import Path
import tempfile
from types import SimpleNamespace as Obj
import unittest

from psnawp_api.models.trophies.trophy_constants import PlatformType
from spechthub import stats
from spechthub.stats import TrophyCache
from spechthub.tracker import platform


def title(identifier, day, earned=1, plat=PlatformType.PS5):
    return Obj(np_communication_id=identifier, title_name="Game " + identifier, title_platform=frozenset([plat]),
               earned_trophies=Obj(platinum=0, gold=0, silver=0, bronze=earned),
               last_updated_datetime=datetime(2026, 1, day, tzinfo=timezone.utc))


class Client:
    account_id = "123"
    def __init__(self):
        self.calls = []
        self.authenticator = self
        self.responses = {}
    def get(self, url, params):
        identifier = url.split("/npCommunicationIds/")[1].split("/")[0]
        self.calls.append(identifier)
        return Obj(json=lambda: {"trophies": self.responses[identifier]})


def earned(trophy_id, kind, when, rate, rare):
    return {"trophyId": trophy_id, "trophyType": kind, "earned": True, "earnedDateTime": when,
            "trophyEarnedRate": str(rate), "trophyRare": rare}


class CacheTests(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.path = Path(self.dir.name) / "cache.json"
        self.client = Client()
        self.client.responses = {
            "NPWR00001_00": [earned(0, "bronze", "2026-01-01T10:00:00Z", 50.0, 3),
                             earned(1, "platinum", "2026-01-02T10:00:00Z", 2.5, 0)],
            "NPWR00002_00": [earned(0, "gold", "2026-01-03T10:00:00Z", 9.0, 1),
                             {"trophyId": 1, "trophyType": "bronze", "earned": False, "trophyEarnedRate": "80", "trophyRare": 3}],
        }

    def tearDown(self):
        self.dir.cleanup()

    def scan_all(self, cache, titles):
        for t in cache.pending(titles, platform):
            cache.scan(t, platform(t))
        cache.save()

    def test_second_launch_downloads_only_changed_titles(self):
        titles = [title("NPWR00001_00", 2), title("NPWR00002_00", 3), title("NPWR00003_00", 3, earned=0)]
        self.scan_all(TrophyCache(self.client, self.path), titles)
        self.assertEqual(self.client.calls, ["NPWR00001_00", "NPWR00002_00"])  # no request for unplayed title
        self.client.calls.clear()
        reloaded = TrophyCache(self.client, self.path)
        self.assertEqual(reloaded.pending(titles, platform), [])
        titles[1] = title("NPWR00002_00", 9)
        self.assertEqual([t.np_communication_id for t in reloaded.pending(titles, platform)], ["NPWR00002_00"])

    def test_cache_of_another_account_is_ignored(self):
        self.scan_all(TrophyCache(self.client, self.path), [title("NPWR00001_00", 2)])
        other = Client(); other.account_id = "999"
        self.assertEqual(TrophyCache(other, self.path).titles, {})

    def test_opening_a_game_does_not_skip_its_statistics_scan(self):
        cache = TrophyCache(self.client, self.path)
        cache.store_details("NPWR00001_00", "", "PS5", "2026-01-02T00:00:00+00:00", [{"id": 1, "name": "Plat"}])
        self.assertEqual(len(cache.pending([title("NPWR00001_00", 2)], platform)), 1)

    def test_statistics_like_trophy_sites(self):
        cache = TrophyCache(self.client, self.path)
        self.scan_all(cache, [title("NPWR00001_00", 2), title("NPWR00002_00", 3)])
        result = cache.statistics(2, 2, now=datetime(2026, 1, 3, 12, tzinfo=timezone.utc))
        self.assertEqual(result["earnedWithDates"], 3)
        self.assertEqual(result["rarest"][0]["rate"], 2.5)
        self.assertEqual(result["rarity"], {"common": 1, "ultraRare": 1, "veryRare": 1})
        self.assertEqual(result["firstPlatinum"]["game"], "Game NPWR00001_00")
        self.assertEqual(result["fastestPlatinum"]["hours"], 24.0)
        self.assertEqual((result["longestStreak"], result["currentStreak"]), (3, 3))
        self.assertEqual(len(result["months"]), 12)
        self.assertEqual(result["months"][-1]["count"], 3)
        years = result["years"]
        self.assertEqual(years[-1]["year"], datetime.now(timezone.utc).year)
        self.assertEqual(sum(y["total"] for y in years), sum(sum(y["months"]) for y in years))

    def test_bulk_unlocked_platinum_is_not_fastest(self):
        self.client.responses["NPWR00003_00"] = [earned(0, "bronze", "2026-01-01T09:00:00Z", 40.0, 3),
                                                 earned(1, "platinum", "2026-01-01T09:00:30Z", 1.0, 0)]
        cache = TrophyCache(self.client, self.path)
        self.scan_all(cache, [title("NPWR00001_00", 2), title("NPWR00003_00", 2)])
        result = cache.statistics(2, 2)
        self.assertEqual(result["fastestPlatinum"]["game"], "Game NPWR00001_00")
        self.assertTrue(result["complete"])

    def test_highlight_names_fetched_once_after_complete_scan(self):
        from spechthub.tracker import TrophyTracker
        cache = TrophyCache(self.client, self.path)
        requested = []
        def trophies(identifier, target, *, include_progress, trophy_group_id):
            requested.append(identifier)
            return [Obj(trophy_id=1, trophy_name="Plat name", trophy_detail="Get all", trophy_icon_url="")]
        self.client.trophies = trophies
        tracker = TrophyTracker(self.client, cache)
        tracker.to_scan = [title("NPWR00001_00", 2)]
        tracker.scan_total = 1
        messages = []
        while tracker.has_scan_work():
            tracker.scan_step(messages.append)
        self.assertEqual(requested, ["NPWR00001_00"])
        final = messages[-1]["stats"]
        self.assertEqual((final["firstPlatinum"]["name"], final["firstPlatinum"]["detail"]), ("Plat name", "Get all"))
        self.assertEqual(final["firstTrophy"]["name"], "")  # id 0 not in names: no repeated requests
        tracker.emit_stats(messages.append)
        self.assertFalse(tracker.has_scan_work())

    def test_opened_game_counts_for_statistics_and_is_not_scanned_again(self):
        from spechthub.tracker import TrophyTracker
        when = datetime(2026, 1, 2, tzinfo=timezone.utc)
        self.client.trophies = lambda *a, **k: [Obj(trophy_id=0, trophy_name="P", trophy_type=PlatformType and Obj(value="platinum"),
                                                    earned=True, earned_date_time=when, trophy_earn_rate=4.0)]
        tracker = TrophyTracker(self.client, TrophyCache(self.client, self.path))
        tracker.plan_scan([title("NPWR00001_00", 2)])
        self.assertTrue(tracker.has_scan_work())
        tracker.title_trophies("NPWR00001_00", "PS5")
        self.assertFalse(tracker.has_scan_work())
        self.assertEqual(self.client.calls, [])
        self.assertEqual(tracker.cache.statistics(1, 1)["firstPlatinum"]["game"], "Game NPWR00001_00")

    def test_scan_budget_reserves_requests(self):
        now = [0.0]
        cache = TrophyCache(self.client, self.path, clock=lambda: now[0])
        cache.recent.extend([0.0] * stats.SCAN_BUDGET)
        self.assertFalse(cache.can_scan())
        now[0] = stats.SCAN_WINDOW + 1
        self.assertTrue(cache.can_scan())


if __name__ == "__main__":
    unittest.main()
