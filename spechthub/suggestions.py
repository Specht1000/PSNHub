"""Platinum suggestions: live PowerPyx roadmaps ranked by taste (plus optional private notes).

The PowerPyx trophy-guide RSS feed (published for automated readers; robots.txt
allows all) is read by the device itself, paced and cached, so suggestions keep
updating on the Raspberry Pi without a PC. Ranking uses the owner's PSN library:
franchises already platinumed or played, games already started, ease and length.
"""
import html
import json
import re
import time
import unicodedata
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

from .stats import cache_path

FEED = "https://www.powerpyx.com/trophy-guide/feed/"
USER_AGENT = "PSNHub/0.2 (personal trophy dashboard; RSS reader)"
FIRST_RUN_PAGES = 30          # ~300 roadmaps back to early 2022
REFRESH_SECONDS = 24 * 3600
PAGE_DELAY = 2.0              # polite spacing between feed pages
# Optional private notes (time, tips) kept next to the caches, never in the repository.
ROADMAP_FILE = None

STOP = {"the", "of", "and", "edition", "remastered", "remaster", "definitive", "collection", "game", "ps4", "ps5",
        "trophies", "trophy", "director", "directors", "cut", "complete", "deluxe", "master", "vol", "part", "remake",
        "classic", "classics", "for", "from", "with", "anniversary", "enhanced", "standard", "goty", "year", "version",
        "marvel", "marvels", "lego", "disney", "pixar", "tom", "clancy", "clancys", "jogavel", "no", "playstation"}
ROMAN = {"ii", "iii", "iv", "vi", "vii", "viii", "ix", "xi", "xii"}


def feed_path():
    return cache_path().with_name("powerpyx-guides.json")


def normalize(text):
    # Strip marks first: NFKD turns "RING\u2122" into "RINGTM", a different word.
    text = re.sub(r"[\u2122\u00ae\u00a9]", " ", text or "")
    text = unicodedata.normalize("NFKD", text).encode("ascii", "ignore").decode().lower()
    return re.sub(r"[^a-z0-9]+", " ", text).strip()


def tokens(text):
    return {w for w in normalize(text).split() if len(w) >= 3 and w not in STOP and not w.isdigit()}


def identity(text):
    """Tokens that identify one specific game: numbers and roman numerals count."""
    words = normalize(re.sub(r"\(.*?\)", "", text or "")).split()
    return frozenset(w for w in words if w not in STOP and (len(w) >= 3 or w.isdigit() or w in ROMAN or w == "ii"))


def franchise(text):
    """First two distinctive words: "call duty", "metal gear", "infamous first"."""
    return [w for w in normalize(text).split() if w not in STOP and not w.isdigit() and w not in ROMAN and len(w) >= 3][:2]


def same_franchise(a, b):
    fa, fb = franchise(a), franchise(b)
    if not fa or not fb:
        return False
    return fa == fb or (fa[0] == fb[0] and len(fa[0]) >= 5)


def _first_number(text):
    match = re.search(r"\d+(?:\.\d+)?", text or "")
    return float(match.group()) if match else None


# --- PowerPyx feed -----------------------------------------------------------
# Each field is read on its own: PowerPyx summaries vary (extra notes, missing lines).
DIFFICULTY = re.compile(r"Estimated trophy difficulty:\s*(.+?)\s+Approximate amount of time to platinum:", re.S)
TIME = re.compile(r"Approximate amount of time to platinum:\s*(.+?)\s+(?:Offline Trophies|Online Trophies|Number of missable)", re.S)
ONLINE = re.compile(r"Online Trophies:\s*(\d+)")
MISSABLE = re.compile(r"Number of missable trophies:\s*(.+?)(?:\s+(?:Glitched trophies|Does difficulty)|$)", re.S)


def parse_feed(xml):
    guides = []
    for item in re.findall(r"<item>(.*?)</item>", xml, re.S):
        title = html.unescape(re.sub(r"<!\[CDATA\[|\]\]>", "", (re.search(r"<title>(.*?)</title>", item, re.S) or [None, ""])[1])).strip()
        if not title.endswith("Trophy Guide & Roadmap") or "DLC" in title:
            continue
        link = (re.search(r"<link>(.*?)</link>", item, re.S) or [None, ""])[1].strip()
        if not link.startswith("https://www.powerpyx.com/"):
            continue
        description = (re.search(r"<description>(.*?)</description>", item, re.S) or [None, ""])[1]
        text = re.sub(r"\s+", " ", html.unescape(re.sub(r"<[^>]+>", " ", html.unescape(re.sub(r"<!\[CDATA\[|\]\]>", "", description)))))
        difficulty, length = DIFFICULTY.search(text), TIME.search(text)
        if not difficulty or not length:
            continue  # no platinum (time to 100% only) or not a roadmap summary
        online, missable = ONLINE.search(text), MISSABLE.search(text)
        date = (re.search(r"<pubDate>(.*?)</pubDate>", item) or [None, ""])[1]
        guides.append({
            "name": title[: -len(" Trophy Guide & Roadmap")].strip()[:150], "link": link[:300],
            "difficulty": difficulty[1].strip()[:60], "time": length[1].strip()[:60],
            "online": int(online[1]) if online else 0,
            "missable": missable[1].strip()[:120] if missable else "", "published": date[:40],
        })
    return guides


IMAGE = re.compile(r'<meta property="og:image" content="(https://www\.powerpyx\.com/wp-content/uploads/[^"<>\s]+)"')


def fetch_image(link, opener=None):
    """Cover art of one guide: the page's og:image (only the head is read)."""
    request = urllib.request.Request(link, headers={"User-Agent": USER_AGENT})
    with (opener or urllib.request.urlopen)(request, timeout=20) as response:
        head = response.read(200_000).decode("utf-8", "replace")
    match = IMAGE.search(head)
    return match[1][:300] if match else ""


def fetch_page(page, opener=None):
    url = FEED + (f"?paged={page}" if page > 1 else "")
    request = urllib.request.Request(url, headers={"User-Agent": USER_AGENT})
    with (opener or urllib.request.urlopen)(request, timeout=20) as response:
        return response.read(2_000_000).decode("utf-8", "replace")


class GuideFeed:
    """Cached PowerPyx roadmaps; refreshed at most once a day, page by page."""

    def __init__(self, path=None, fetch=fetch_page, clock=time.time, sleep=time.sleep, image=fetch_image):
        self.path = path or feed_path()
        self.fetch, self.clock, self.sleep, self.image = fetch, clock, sleep, image
        try:
            data = json.loads(self.path.read_text(encoding="utf-8"))
            self.guides, self.updated = data.get("guides", []), float(data.get("updated", 0))
        except (OSError, ValueError):
            self.guides, self.updated = [], 0.0

    def due(self):
        return self.clock() - self.updated > REFRESH_SECONDS

    def refresh(self):
        """Read new pages until a known guide appears. Returns True if anything changed."""
        known = {g["link"] for g in self.guides}
        pages = FIRST_RUN_PAGES if not self.guides else 5
        fresh = []
        for page in range(1, pages + 1):
            if page > 1:
                self.sleep(PAGE_DELAY)
            try:
                found = parse_feed(self.fetch(page))
            except Exception:
                break  # offline or feed change: keep what we have
            new = [g for g in found if g["link"] not in known]
            fresh.extend(new)
            if len(new) < len(found) or not found:
                break
        self.updated = self.clock()
        if fresh:
            self.guides = fresh + self.guides
        self.save()
        return bool(fresh)

    def fill_images(self, links, limit=40):
        """Fetch cover art for the given guides (once each, paced). Returns True if any was found."""
        found = False
        for guide in [g for g in self.guides if g["link"] in links and "image" not in g][:limit]:
            try:
                guide["image"] = self.image(guide["link"])
            except Exception:
                break  # offline: try again later
            found = found or bool(guide["image"])
            self.sleep(1.0)
        self.save()
        return found

    def save(self):
        try:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            self.path.write_text(json.dumps({"updated": self.updated, "guides": self.guides}, ensure_ascii=True), encoding="utf-8")
        except OSError:
            pass


# --- Ranking -----------------------------------------------------------------
def load_roadmap(path=ROADMAP_FILE):
    try:
        path = Path(path) if path else cache_path().with_name("platinum_roadmap.json")
        return json.loads(path.read_text(encoding="utf-8")).get("games", [])
    except (OSError, ValueError):
        return []


def _matches(name, library):
    """Every library title that is this game (PS4 and PS5 versions are separate titles)."""
    target = identity(re.sub(r"\u2014.*$", "", name))
    if not target:
        return []
    # PowerPyx roadmaps cover PS4/PS5-era releases: a PS3/Vita title with a similar
    # name (Wolverine 2009 vs Marvel's Wolverine) is a different game.
    return [t for t in library if t.get("platform") not in ("PS3", "PSVITA") and identity(t["name"]) == target]


def _match(name, library):
    found = _matches(name, library)
    return max(found, key=lambda t: t.get("progress", 0)) if found else None


def rank(library, roadmap, guides, limit=150):
    """Suggestions come only from live guides; optional private notes only add tips and taste."""
    platinumed = [t for t in library if (t.get("earned") or {}).get("platinum", 0) > 0]
    notes = {}
    for entry in roadmap:
        key = identity(re.sub(r"\u2014.*$", "", entry.get("name", "")))
        if key and not re.match(r"PS3(?!.*PS[45])", entry.get("platform", "")):  # PS3-only notes are another game
            notes.setdefault(key, entry)

    items, seen, done = [], set(), 0
    for g in guides:
        key = identity(g["name"]) or normalize(g["name"])
        if key in seen:
            continue
        seen.add(key)
        versions = _matches(g["name"], library)
        owned = max(versions, key=lambda t: t.get("progress", 0)) if versions else None
        status, progress = "new", 0
        if owned:
            progress = owned.get("progress", 0)
            if any((t.get("earned") or {}).get("platinum", 0) > 0 or t.get("progress", 0) >= 100 for t in versions):
                done += 1
                continue  # already platinumed: never suggested
            status = "started"
        mine = notes.get(key, {})
        hours = _first_number(g.get("time"))
        difficulty = _first_number(g.get("difficulty"))
        online = bool(g.get("online"))
        why, score = [], 0.0
        related = next((t["name"] for t in platinumed if same_franchise(g["name"], t["name"])), None)
        if related:
            score += 3
            why.append(("platinumed", related))
        elif any(same_franchise(g["name"], t["name"]) for t in library):
            score += 1
            why.append(("franchise", ""))
        if mine:
            score += 1
            why.append(("roadmap", str(mine.get("order", ""))))
        if status == "started":
            score += 1 + progress / 25
            why.append(("started", str(progress)))
        if difficulty is not None:
            score += max(0.0, (10 - difficulty) / 3)
        if hours is not None:
            score += 1.5 if hours <= 15 else 0.8 if hours <= 40 else 0
        if not online:
            score += 0.5
        items.append({
            "name": g["name"][:150], "source": "powerpyx", "time": g.get("time", ""), "hours": hours if hours is not None else -1,
            "difficulty": g.get("difficulty", ""), "level": difficulty if difficulty is not None else -1,
            "online": int(g.get("online") or 0), "needsOnline": online, "missable": g.get("missable", ""),
            "tips": mine.get("tips", ""), "link": g.get("link", ""),
            "image": g.get("image") or (owned or {}).get("iconUrl", ""),
            "titleId": (owned or {}).get("id", ""), "platform": (owned or {}).get("platform", ""),
            "status": status, "progress": progress, "score": round(score, 2),
            "why": [{"kind": k, "value": v} for k, v in why],
        })
    active = sorted(items, key=lambda i: -i["score"])
    finish = sorted(
        ({"name": t["name"], "progress": t.get("progress", 0), "platform": t.get("platform", ""),
          "id": t.get("id", ""), "iconUrl": t.get("iconUrl", "")}
         for t in library if (t.get("defined") or {}).get("platinum", 0) > 0
         and (t.get("earned") or {}).get("platinum", 0) == 0 and t.get("progress", 0) >= 50),
        key=lambda t: -t["progress"])[:12]
    return {"items": active[:limit], "done": done, "finish": finish,
            "roadmapCount": len(roadmap), "guideCount": len(guides),
            "computedAt": datetime.now(timezone.utc).isoformat()}
