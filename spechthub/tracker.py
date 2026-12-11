"""Session-local trophy baseline and ID-based detection across PS3/PS4/PS5."""
import re
from datetime import datetime, timezone

TYPES = ("platinum", "gold", "silver", "bronze")


def key(title):
    return (title.np_service_name, title.np_communication_id)


def platform(title):
    return next((p for p in title.title_platform if p.value in ("PS5", "PS4", "PS3")), None)


def fingerprint(title):
    return (tuple(getattr(title.earned_trophies, t) for t in TYPES), title.last_updated_datetime)


def earned(client, title):
    target = platform(title)
    if target is None or sum(getattr(title.earned_trophies, t) for t in TYPES) == 0:
        return {}
    return {str(t.trophy_id): t for t in client.trophies(
        title.np_communication_id, target, include_progress=True, trophy_group_id="all")
        if t.earned and t.trophy_id is not None}


TITLE_ID = re.compile(r"^NPWR\d{5}_\d{2}$")
LIBRARY_CHUNK = 25


def _counts(trophy_set):
    return {t: getattr(trophy_set, t, 0) or 0 for t in TYPES} if trophy_set is not None else {t: 0 for t in TYPES}


def library_entry(title):
    updated = getattr(title, "last_updated_datetime", None)
    return {
        "id": str(title.np_communication_id), "name": (title.title_name or "")[:200],
        "platform": platform(title).value, "iconUrl": getattr(title, "title_icon_url", "") or "",
        "progress": title.progress or 0, "earned": _counts(title.earned_trophies),
        "defined": _counts(getattr(title, "defined_trophies", None)),
        "lastUpdated": updated.isoformat() if updated else "",
    }


def newest_by_count(trophies, previous_fingerprint, title):
    """First detail fetch for a title: the count increase per type says how many
    trophies are new; the most recently earned of each type are taken."""
    before = dict(zip(TYPES, previous_fingerprint[0])) if previous_fingerprint else {t: 0 for t in TYPES}
    result = set()
    for t in TYPES:
        added = getattr(title.earned_trophies, t) - before[t]
        if added <= 0:
            continue
        of_type = [i for i, tr in trophies.items() if tr.trophy_type.value == t]
        # Ties (same timestamp) fall back to the higher trophy id.
        of_type.sort(key=lambda i: (trophies[i].earned_date_time or datetime.min.replace(tzinfo=timezone.utc),
                                    int(i) if i.isdigit() else -1), reverse=True)
        result.update(of_type[:added])
    return result


class TrophyTracker:
    def __init__(self, client, cache=None):
        self.client = client
        self.cache = cache          # optional TrophyCache (disk), set by the bridge
        self.updated = {}           # title id -> PSN lastUpdated (iso)
        self.title_names = {}
        self.library = []
        self.to_scan = []
        self.name_jobs = []
        self.names_tried = set()
        self.scan_total = 0
        self.known = {}
        self.fingerprints = {}
        self.initialized = False
        self.avatar = None

    def avatar_url(self):
        # Fetched once per session; a failure only means no picture.
        if self.avatar is None:
            try:
                urls = self.client.get_profile_legacy()["profile"]["avatarUrls"]
                best = max(urls, key=lambda a: {"s": 1, "m": 2, "l": 3, "xl": 4}.get(a.get("size"), 0))
                url = best.get("avatarUrl", "") or ""
                # PSN returns http:// avatar URLs; the same CDN serves them over HTTPS.
                if url.startswith("http://"):
                    url = "https://" + url[len("http://"):]
                self.avatar = url if url.startswith("https://") else ""
            except Exception:
                self.avatar = ""
        return self.avatar

    def snapshot(self, titles):
        summary = self.client.trophy_summary()
        return {
            "schemaVersion": 1, "source": "psn", "onlineId": self.client.online_id,
            "level": summary.trophy_level,
            "counts": {t: getattr(summary.earned_trophies, t) for t in TYPES},
            "games": [{"title": t.title_name, "progress": t.progress} for t in titles[:3]],
            "fetchedAt": datetime.now(timezone.utc).isoformat(),
            "avatarUrl": self.avatar_url(),
        }

    def emit_library(self, titles, emit):
        entries = [library_entry(t) for t in titles if platform(t) is not None and t.title_name]
        self.library = entries
        for start in range(0, max(len(entries), 1), LIBRARY_CHUNK):
            emit({"kind": "library", "reset": start == 0, "total": len(entries),
                  "titles": entries[start:start + LIBRARY_CHUNK]})

    def title_trophies(self, identifier, target):
        """Every trophy (earned and locked) of one title, including DLC groups."""
        from psnawp_api.models.trophies.trophy_constants import PlatformType
        if not TITLE_ID.match(identifier) or target not in ("PS3", "PS4", "PS5"):
            raise ValueError("Invalid title")
        updated = self.updated.get(identifier, "")
        if self.cache is not None:
            cached = self.cache.details(identifier, updated)
            if cached is not None:
                return cached
        result = []
        for t in self.client.trophies(identifier, PlatformType(target), include_progress=True, trophy_group_id="all"):
            earned_at = getattr(t, "earned_date_time", None)
            rate = getattr(t, "trophy_earn_rate", None)
            result.append({
                "id": t.trophy_id, "name": (t.trophy_name or "Hidden trophy")[:200],
                "detail": (getattr(t, "trophy_detail", "") or "")[:300],
                "type": t.trophy_type.value if t.trophy_type else "bronze",
                "earned": bool(t.earned), "earnedAt": earned_at.isoformat() if earned_at and t.earned else "",
                "iconUrl": getattr(t, "trophy_icon_url", "") or "",
                "hidden": bool(getattr(t, "trophy_hidden", False)),
                "rate": float(rate) if rate is not None else -1.0,
                "group": getattr(t, "trophy_group_id", "") or "default",
                "rare": getattr(getattr(t, "trophy_rarity", None), "value", 3),
            })
        if self.cache is not None and updated:
            self.cache.store_details(identifier, self.title_names.get(identifier, ""), target, updated, result)
            # The opened list also carries dates and rarity: it counts for statistics
            # right away and the background scan skips this title.
            self.cache.store_progress(identifier, self.title_names.get(identifier, ""), target, updated, result)
            self.to_scan = [t for t in self.to_scan if str(t.np_communication_id) != identifier]
            self.cache.save()
        return result

    # --- background statistics scan (only titles changed since the cache) ---
    def plan_scan(self, titles):
        self.updated = {str(t.np_communication_id): (t.last_updated_datetime.isoformat() if t.last_updated_datetime else "")
                        for t in titles}
        self.title_names = {str(t.np_communication_id): (t.title_name or "")[:200] for t in titles}
        if self.cache is None:
            return
        self.to_scan = self.cache.pending(titles, platform)
        self.scan_total = sum(1 for t in titles if platform(t) is not None
                              and sum(getattr(t.earned_trophies, k) for k in TYPES) > 0)

    def has_scan_work(self):
        return bool(self.to_scan or self.name_jobs)

    def scan_step(self, emit):
        if self.to_scan:
            title = self.to_scan[0]
            self.cache.scan(title, platform(title))
            self.to_scan.pop(0)
            if not self.to_scan or len(self.to_scan) % 10 == 0:
                self.cache.save()
                self.emit_stats(emit)
            return
        identifier, target = self.name_jobs.pop(0)   # dropped even on failure: no retry loop
        self.names_tried.add(identifier)
        self.cache.fetch_names(identifier, target)
        if not self.name_jobs:
            self.cache.save()
            self.emit_stats(emit)

    def emit_stats(self, emit):
        if self.cache is None:
            return
        stats = self.cache.statistics(self.scan_total - len(self.to_scan), self.scan_total)
        missing = []
        for key_name in ("rarest", "firstTrophy", "latestTrophy", "firstPlatinum", "latestPlatinum", "rarestPlatinum", "fastestPlatinum"):
            items = stats.get(key_name)
            for item in (items if isinstance(items, list) else [items] if items else []):
                found = self.cache.name_of(item["titleId"], item["trophyId"])
                if found:
                    item["name"], item["detail"], item["iconUrl"] = found
                else:
                    target = (self.cache.titles.get(item["titleId"]) or {}).get("platform")
                    if target and item["titleId"] not in self.names_tried and (item["titleId"], target) not in missing:
                        missing.append((item["titleId"], target))
        # Names are requested only once the scan is complete, so highlights are final.
        if stats.get("complete") and not self.to_scan:
            self.name_jobs = [job for job in missing if job not in self.name_jobs] + self.name_jobs
        emit({"kind": "deepStats", "stats": stats})

    def refresh(self, emit):
        # Scan the entire paginated title collection, not only the three visible cards.
        titles = list(self.client.trophy_titles(limit=None, page_size=100))
        if not self.initialized:
            # Fast baseline: per-title counts from the summary pages only (no per-game requests).
            emit({"kind": "snapshot", "profile": self.snapshot(titles)})
            self.emit_library(titles, emit)
            self.fingerprints = {key(t): fingerprint(t) for t in titles if platform(t) is not None}
            self.known = {}
            self.initialized = True
            self.plan_scan(titles)
            self.emit_stats(emit)
        else:
            # Commit changes only when the entire batch succeeds. Transient errors
            # must not consume events that have not yet reached the native host.
            known = {k: set(v) for k, v in self.known.items()}
            fingerprints = dict(self.fingerprints)
            events = []
            for title in titles:
                if platform(title) is None or fingerprints.get(key(title)) == fingerprint(title):
                    continue
                emit({"kind": "progress", "current": 0, "total": 0})
                trophies = earned(self.client, title)
                if key(title) in known:
                    new_ids = set(trophies) - known[key(title)]
                else:
                    new_ids = newest_by_count(trophies, fingerprints.get(key(title)), title)
                for trophy_id in sorted(new_ids):
                    trophy = trophies[trophy_id]
                    events.append({
                        "id": str(title.np_communication_id) + ":" + trophy_id,
                        "name": (trophy.trophy_name or "Hidden trophy")[:200],
                        "type": trophy.trophy_type.value,
                        "iconUrl": getattr(trophy, "trophy_icon_url", "") or "",
                        "game": title.title_name[:200], "platform": platform(title).value,
                        "earnedAt": trophy.earned_date_time.isoformat() if trophy.earned_date_time else "",
                    })
                known[key(title)] = known.get(key(title), set()) | set(trophies)
                fingerprints[key(title)] = fingerprint(title)
            snapshot = self.snapshot(titles)
            self.known, self.fingerprints = known, fingerprints
            emit({"kind": "snapshot", "profile": snapshot})
            self.emit_library(titles, emit)
            self.plan_scan(titles)
            for event in sorted(events, key=lambda e: (e["earnedAt"], e["id"])):
                emit({"kind": "trophy", "trophy": event})
        emit({"kind": "ready"})
