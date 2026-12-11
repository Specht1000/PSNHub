"""Per-title trophy cache and trophy-site style statistics.

The cache holds the owner's own trophy progress (no credentials) in the user's
local data folder. A title is downloaded again only when PSN reports a newer
lastUpdated value for it, so later launches fetch only what changed.
"""
import json
import os
import time
from collections import Counter, deque
from datetime import datetime, timedelta
from pathlib import Path

from psnawp_api.utils.endpoints import API_PATH, BASE_PATH

CACHE_VERSION = 1
RARITY = ("ultraRare", "veryRare", "rare", "common")  # PSN trophyRare 0..3
SCAN_BUDGET = 120          # scan requests per window; the rest stays for refresh/clicks
SCAN_WINDOW = 15 * 60


def cache_path():
    root = os.environ.get("LOCALAPPDATA") or os.path.join(Path.home(), ".cache")
    return Path(root) / "SpechtHub" / "trophy-cache.json"


def forget_cache(path=None):
    try:
        (path or cache_path()).unlink()
    except OSError:
        pass


def _iso(value):
    return value.isoformat() if value else ""


def _parse(value):
    try:
        return datetime.fromisoformat(value.replace("Z", "+00:00")) if value else None
    except ValueError:
        return None


class TrophyCache:
    def __init__(self, client, path=None, clock=time.monotonic):
        self.client = client
        self.path = path or cache_path()
        self.clock = clock
        self.recent = deque()
        self.titles = {}
        self.dirty = False
        try:
            data = json.loads(self.path.read_text(encoding="utf-8"))
            if data.get("v") == CACHE_VERSION and data.get("account") == str(getattr(client, "account_id", "")):
                self.titles = data.get("titles", {})
        except (OSError, ValueError, AttributeError):
            self.titles = {}

    # --- persistence -------------------------------------------------------
    def save(self):
        if not self.dirty:
            return
        try:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            temporary = self.path.with_suffix(".tmp")
            temporary.write_text(json.dumps({"v": CACHE_VERSION, "account": str(getattr(self.client, "account_id", "")),
                                             "titles": self.titles}, ensure_ascii=True), encoding="utf-8")
            os.replace(temporary, self.path)
            self.dirty = False
        except OSError:
            pass

    # --- scanning ----------------------------------------------------------
    def pending(self, titles, platform_of):
        """Titles with earned trophies whose cached copy is missing or outdated."""
        result = []
        for t in titles:
            target = platform_of(t)
            if target is None or sum(getattr(t.earned_trophies, k) for k in ("platinum", "gold", "silver", "bronze")) == 0:
                continue
            entry = self.titles.get(str(t.np_communication_id))
            if entry is None or entry.get("updated") != _iso(t.last_updated_datetime):
                result.append(t)
        return result

    def can_scan(self):
        now = self.clock()
        while self.recent and now - self.recent[0] > SCAN_WINDOW:
            self.recent.popleft()
        return len(self.recent) < SCAN_BUDGET

    def scan(self, title, target):
        """One request: earned state, date and rarity of every trophy (no names)."""
        self.recent.append(self.clock())
        url = BASE_PATH["trophies"] + API_PATH["trophies_earned_for_title"].format(
            account_id=self.client.account_id, np_communication_id=title.np_communication_id, trophy_group_id="all")
        response = self.client.authenticator.get(
            url=url, params={"npServiceName": target.get_trophy_service_name()}).json()
        trophies = []
        for t in response.get("trophies", []):
            rate = t.get("trophyEarnedRate")
            trophies.append([t.get("trophyId"), t.get("trophyType", "bronze"), bool(t.get("earned")),
                             t.get("earnedDateTime", "") if t.get("earned") else "",
                             float(rate) if rate not in (None, "") else -1.0, t.get("trophyRare", 3)])
        old = self.titles.get(str(title.np_communication_id), {})
        self.titles[str(title.np_communication_id)] = {
            "name": (title.title_name or "")[:200], "platform": target.value,
            "updated": _iso(title.last_updated_datetime), "trophies": trophies,
            "details": old.get("details"), "detailsUpdated": old.get("detailsUpdated"),
        }
        self.dirty = True

    # --- trophy list for the Trophies page -----------------------------------
    def details(self, identifier, updated):
        entry = self.titles.get(identifier)
        if entry and entry.get("details") and updated and entry.get("detailsUpdated") == updated:
            return entry["details"]
        return None

    def store_details(self, identifier, title_name, target, updated, details):
        # "updated" belongs to the statistics scan; details carry their own version.
        entry = self.titles.setdefault(identifier, {"name": title_name, "platform": target, "trophies": None})
        entry["details"] = details
        entry["detailsUpdated"] = updated
        self.dirty = True

    def store_progress(self, identifier, title_name, target, updated, details):
        """Statistics data taken from an opened trophy list (no extra request)."""
        entry = self.titles.setdefault(identifier, {})
        entry.update({"name": title_name or entry.get("name", ""), "platform": target, "updated": updated,
                      "trophies": [[d["id"], d["type"], d["earned"], d["earnedAt"], d["rate"], d.get("rare", 3)] for d in details]})
        self.dirty = True

    # --- trophy names (one definitions request per title) -------------------
    def name_of(self, identifier, trophy_id):
        entry = self.titles.get(identifier) or {}
        names = entry.get("names") or {}
        if str(trophy_id) in names:
            return names[str(trophy_id)]
        for d in entry.get("details") or []:
            if d.get("id") == trophy_id:
                return [d.get("name", ""), d.get("detail", ""), d.get("iconUrl", "")]
        return None

    def fetch_names(self, identifier, target):
        from psnawp_api.models.trophies.trophy_constants import PlatformType
        self.recent.append(self.clock())
        names = {}
        for t in self.client.trophies(identifier, PlatformType(target), include_progress=False, trophy_group_id="all"):
            names[str(t.trophy_id)] = [(t.trophy_name or "")[:200], (getattr(t, "trophy_detail", "") or "")[:300],
                                       getattr(t, "trophy_icon_url", "") or ""]
        self.titles.setdefault(identifier, {"trophies": None})["names"] = names
        self.dirty = True

    # --- statistics --------------------------------------------------------
    def statistics(self, scanned, total, now=None):
        now = now or datetime.now().astimezone()
        earned = []
        for identifier, entry in self.titles.items():
            for trophy_id, kind, got, when, rate, rare in entry.get("trophies") or []:
                stamp = _parse(when)
                if got and stamp:
                    earned.append((stamp.astimezone(), kind, rate, rare, entry["name"], identifier, trophy_id))
        earned.sort(key=lambda e: e[0])
        stats = {"scanned": scanned, "total": total, "earnedWithDates": len(earned), "complete": scanned >= total}
        if not earned:
            return stats
        rated = [e for e in earned if e[2] >= 0]
        stats["rarity"] = dict(Counter(RARITY[e[3]] if 0 <= e[3] <= 3 else "common" for e in earned))
        stats["averageRarity"] = round(sum(e[2] for e in rated) / len(rated), 1) if rated else -1
        stats["rarest"] = [self._describe(e) for e in sorted(rated, key=lambda e: e[2])[:5]]
        platinums = [e for e in earned if e[1] == "platinum"]
        stats["firstTrophy"] = self._describe(earned[0])
        stats["latestTrophy"] = self._describe(earned[-1])
        if platinums:
            stats["firstPlatinum"] = self._describe(platinums[0])
            stats["latestPlatinum"] = self._describe(platinums[-1])
            rare_plat = [p for p in platinums if p[2] >= 0]
            if rare_plat:
                stats["rarestPlatinum"] = self._describe(min(rare_plat, key=lambda e: e[2]))
            first_in_game = {}
            for e in earned:
                first_in_game.setdefault(e[5], e[0])
            # A platinum stamped within 2 minutes of the game's first trophy is a bulk
            # unlock (save transfer / delayed sync), not a real completion time.
            genuine = [p for p in platinums if (p[0] - first_in_game[p[5]]).total_seconds() > 120]
            if genuine:
                fastest = min(genuine, key=lambda p: p[0] - first_in_game[p[5]])
                stats["fastestPlatinum"] = dict(self._describe(fastest),
                                                hours=round((fastest[0] - first_in_game[fastest[5]]).total_seconds() / 3600, 1))
        days = Counter(e[0].date() for e in earned)
        best_day, best_count = max(days.items(), key=lambda item: (item[1], item[0]))
        stats["bestDay"] = {"date": best_day.isoformat(), "count": best_count}
        ordered = sorted(days)
        longest = run = 1
        for previous, current in zip(ordered, ordered[1:]):
            run = run + 1 if current - previous == timedelta(days=1) else 1
            longest = max(longest, run)
        stats["longestStreak"] = longest
        today = now.date()
        streak, day = 0, today if today in days else today - timedelta(days=1)
        while day in days:
            streak += 1
            day -= timedelta(days=1)
        stats["currentStreak"] = streak
        span = max((today - ordered[0]).days + 1, 1)
        stats["perDay"] = round(len(earned) / span, 2)
        stats["daysActive"] = len(days)
        months = []
        for back in range(11, -1, -1):
            year, month = today.year, today.month - back
            while month <= 0:
                month += 12
                year -= 1
            months.append({"label": f"{month:02d}/{year % 100:02d}",
                           "count": sum(1 for e in earned if e[0].year == year and e[0].month == month)})
        stats["months"] = months
        # Every year from the first trophy up to the current one (new years appear by themselves).
        per_month = {}
        for e in earned:
            per_month[(e[0].year, e[0].month)] = per_month.get((e[0].year, e[0].month), 0) + 1
        stats["years"] = [{"year": y, "months": [per_month.get((y, m), 0) for m in range(1, 13)],
                           "total": sum(per_month.get((y, m), 0) for m in range(1, 13))}
                          for y in range(ordered[0].year, today.year + 1)]
        stats["thisYear"] = sum(1 for e in earned if e[0].year == today.year)
        return stats

    @staticmethod
    def _describe(e):
        return {"game": e[4], "type": e[1], "rate": e[2], "date": e[0].isoformat(), "titleId": e[5], "trophyId": e[6],
                "name": "", "detail": "", "iconUrl": ""}
