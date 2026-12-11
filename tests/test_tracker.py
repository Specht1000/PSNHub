from datetime import datetime, timezone
from types import SimpleNamespace as Obj
import unittest
from psnawp_api.models.trophies.trophy_constants import PlatformType, TrophyType
from spechthub.tracker import TrophyTracker


def counts(number):
    return Obj(platinum=0, gold=0, silver=0, bronze=number)


class Client:
    online_id = "TestPlayer"
    def __init__(self):
        self.titles = [Obj(np_service_name=p.get_trophy_service_name(), np_communication_id=p.value,
            title_platform=frozenset([p]), title_name="Game " + p.value, progress=10,
            earned_trophies=counts(1), last_updated_datetime=datetime(2026, 1, 1, tzinfo=timezone.utc))
            for p in (PlatformType.PS3, PlatformType.PS4, PlatformType.PS5)]
        self.data = {p.value: {0: self.trophy(0)} for p in (PlatformType.PS3, PlatformType.PS4, PlatformType.PS5)}
        self.failed = None
        self.groups = []

    @staticmethod
    def trophy(identifier):
        # Older earned time deliberately tests offline trophies synchronized later.
        return Obj(trophy_id=identifier, trophy_name="Trophy " + str(identifier), trophy_type=TrophyType.BRONZE,
            earned=True, earned_date_time=datetime(2025, 1, 1, tzinfo=timezone.utc))

    def trophy_titles(self, *, limit, page_size):
        if limit is not None: raise AssertionError("Must scan all titles")
        return self.titles

    def trophy_summary(self):
        return Obj(trophy_level=10, earned_trophies=counts(sum(len(v) for v in self.data.values())))

    def trophies(self, identifier, target, *, include_progress, trophy_group_id):
        if identifier == self.failed: raise RuntimeError("network failure")
        self.groups.append(trophy_group_id)
        return self.data[identifier].values()

    def unlock(self, index, identifier=1):
        title = self.titles[index]
        self.data[title.np_communication_id][identifier] = self.trophy(identifier)
        title.earned_trophies = counts(len(self.data[title.np_communication_id]))


class TrackerTests(unittest.TestCase):
    def setUp(self):
        self.client = Client()
        self.tracker = TrophyTracker(self.client)
        self.messages = []

    def events(self):
        return [m["trophy"] for m in self.messages if m["kind"] == "trophy"]

    def test_baseline_suppresses_history_then_detects_each_platform_once(self):
        self.tracker.refresh(self.messages.append)
        self.assertEqual(self.events(), [])
        for index in range(3): self.client.unlock(index)
        self.messages.clear()
        self.tracker.refresh(self.messages.append)
        self.assertEqual({e["platform"] for e in self.events()}, {"PS3", "PS4", "PS5"})
        self.assertTrue(all(e["name"] == "Trophy 1" for e in self.events()))
        self.assertTrue(all(g == "all" for g in self.client.groups))
        self.messages.clear()
        self.tracker.refresh(self.messages.append)
        self.assertEqual(self.events(), [])

    def test_partial_network_failure_does_not_consume_new_trophies(self):
        self.tracker.refresh(self.messages.append)
        self.client.unlock(0); self.client.unlock(1)
        self.client.failed = "PS4"
        with self.assertRaises(RuntimeError): self.tracker.refresh(self.messages.append)
        self.client.failed = None
        self.messages.clear()
        self.tracker.refresh(self.messages.append)
        self.assertEqual(len(self.events()), 2)

    def test_new_title_after_baseline_is_detected(self):
        self.tracker.refresh(self.messages.append)
        title = Obj(**vars(self.client.titles[0])); title.np_communication_id = "NEW"
        self.client.titles.append(title); self.client.data["NEW"] = {0: self.client.trophy(0)}
        self.messages.clear()
        self.tracker.refresh(self.messages.append)
        self.assertEqual(self.events()[0]["id"], "NEW:0")

    def test_initial_baseline_makes_no_per_game_requests(self):
        self.tracker.refresh(self.messages.append)
        self.assertTrue(self.tracker.initialized)
        self.assertEqual(self.client.groups, [])
        self.assertEqual(self.events(), [])

    def test_first_change_reports_only_the_count_increase(self):
        self.tracker.refresh(self.messages.append)
        self.client.unlock(0, 1); self.client.unlock(0, 2)
        self.messages.clear()
        self.tracker.refresh(self.messages.append)
        self.assertEqual(sorted(e["name"] for e in self.events()), ["Trophy 1", "Trophy 2"])
        self.client.unlock(0, 3)
        self.messages.clear()
        self.tracker.refresh(self.messages.append)
        self.assertEqual([e["name"] for e in self.events()], ["Trophy 3"])
