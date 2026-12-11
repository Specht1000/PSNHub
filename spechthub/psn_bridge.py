"""Read-only PSN adapter for the native Qt process.

Input: NPSSO on stdin (never command-line arguments).
Output: JSON snapshot or a newline-delimited watch stream.
With --remember, the accepted NPSSO is stored only in the OS credential vault.
"""
import json
import logging
import sys
from datetime import datetime, timezone


def collect_snapshot(client):
    summary = client.trophy_summary()
    counts = summary.earned_trophies
    games = []
    for title in client.trophy_titles(limit=3, page_size=3):
        if not title.title_name or title.progress is None:
            raise ValueError("Incomplete title response")
        games.append({"title": title.title_name, "progress": title.progress})
    return {
        "schemaVersion": 1,
        "source": "psn",
        "onlineId": client.online_id,
        "level": summary.trophy_level,
        "counts": {name: getattr(counts, name) for name in ("platinum", "gold", "silver", "bronze")},
        "games": games,
        "fetchedAt": datetime.now(timezone.utc).isoformat(),
    }


def run(token):
    if len(token) != 64 or "\n" in token or "\r" in token:
        return {"error": "missing_credentials"}, 2
    # No raw third-party log or exception text crosses the process boundary.
    logging.disable(logging.CRITICAL)
    try:
        from psnawp_api import PSNAWP
        from psnawp_api.core import PSNAWPAuthenticationError, PSNAWPForbiddenError, PSNAWPTooManyRequestsError, PSNAWPUnauthorizedError
    except ImportError:
        return {"error": "dependency"}, 1
    try:
        return collect_snapshot(PSNAWP(token).me()), 0
    except (PSNAWPAuthenticationError, PSNAWPUnauthorizedError):
        return {"error": "authentication"}, 1
    except PSNAWPTooManyRequestsError:
        return {"error": "rate_limit"}, 1
    except PSNAWPForbiddenError:
        return {"error": "privacy"}, 1
    except Exception:
        return {"error": "request_failed"}, 1


STORED = "@stored"


def burst_rate():
    """Same long-term budget class as PSNAWP's pacing, but allows short bursts:
    startup and opening a game no longer wait 3 s per request. 150 requests per
    15 minutes stays well below commonly reported PSN throttling (~300/15 min);
    a 60 s refresh uses about 4 requests."""
    from pyrate_limiter import Duration, Rate
    return Rate(150, Duration.MINUTE * 15)


def main():
    if "--forget" in sys.argv:
        from . import credentials
        from .stats import forget_cache
        credentials.forget()
        forget_cache()
        return 0
    # Watch mode keeps stdin open for native commands. The first line is the
    # NPSSO, or "@stored" to use the login saved in the OS credential vault.
    token = sys.stdin.readline(256).strip()
    if "--watch" in sys.argv:
        return watch(token, remember="--remember" in sys.argv)
    result, exit_code = run(token)
    token = ""
    sys.stdout.write(json.dumps(result, ensure_ascii=True) + "\n")
    return exit_code


def watch(token, remember=False):
    """Keep the PSNAWP session in this process; native Qt sends commands."""
    logging.disable(logging.CRITICAL)
    import threading
    output_lock = threading.Lock()
    def emit(message):
        # The suggestion thread also writes; one JSON line at a time.
        with output_lock:
            print(json.dumps(message, ensure_ascii=True), flush=True)
    from . import credentials
    stored = token == STORED
    if stored:
        token = credentials.load()
        if not token:
            emit({"kind": "error", "error": "no_saved_login"})
            return 2
    if len(token) != 64:
        emit({"kind": "error", "error": "authentication"})
        return 2
    try:
        from psnawp_api import PSNAWP
        from psnawp_api.core import PSNAWPAuthenticationError, PSNAWPUnauthorizedError, PSNAWPTooManyRequestsError, PSNAWPForbiddenError
        from .tracker import TrophyTracker
    except Exception:
        emit({"kind": "error", "error": "dependency"})
        return 1
    try:
        from .stats import TrophyCache
        client = PSNAWP(token, rate_limit=burst_rate()).me()
        tracker = TrophyTracker(client, TrophyCache(client))
    except (PSNAWPAuthenticationError, PSNAWPUnauthorizedError):
        if stored:
            credentials.forget()
        emit({"kind": "error", "error": "authentication"})
        return 1
    except Exception:
        emit({"kind": "error", "error": "request_failed_fatal"})
        return 1
    # Save only after PSN accepted the login, then drop the local copy.
    pending = token if remember and not stored else ""
    token = ""
    commands = start_reader()
    publish_plan = start_suggestions(tracker, emit)
    command = "refresh"
    while True:
        if command.startswith("trophies "):
            parts = command.split(" ")
            identifier = parts[1] if len(parts) == 3 else ""
            try:
                emit({"kind": "titleTrophies", "id": identifier, "trophies": tracker.title_trophies(identifier, parts[2])})
            except Exception:
                emit({"kind": "titleTrophies", "id": identifier, "error": "request_failed"})
        elif command == "refresh":
            try:
                tracker.refresh(emit)
                publish_plan()
                if pending:
                    emit({"kind": "remembered", "ok": credentials.save(pending)})
                    pending = ""
            except (PSNAWPAuthenticationError, PSNAWPUnauthorizedError):
                if stored:
                    credentials.forget()
                emit({"kind": "error", "error": "authentication"})
                return 1
            except PSNAWPForbiddenError:
                emit({"kind": "error", "error": "privacy"})
                return 1
            except PSNAWPTooManyRequestsError:
                emit({"kind": "error", "error": "rate_limit"})
            except Exception:
                emit({"kind": "error", "error": "request_failed"})
        else:
            return 0
        command = next_command(commands, tracker, emit)
        if command is None:
            return 0


def start_suggestions(tracker, emit):
    """Live platinum suggestions: PowerPyx RSS on its own thread (not PSN traffic)."""
    import threading
    from .suggestions import GuideFeed, load_roadmap, rank
    feed, roadmap = GuideFeed(), load_roadmap()
    shown = set()
    def publish():
        if tracker.library:
            try:
                plan = rank(tracker.library, roadmap, feed.guides)
                shown.clear()
                shown.update(i["link"] for i in plan["items"])
                emit({"kind": "plan", "plan": plan})
            except Exception:
                pass
    def loop():
        while True:
            try:
                if feed.due() and feed.refresh():
                    publish()
                if shown and feed.fill_images(set(shown)):
                    publish()  # cover art for the cards on screen
            except Exception:
                pass
            time.sleep(60 if not shown or any("image" not in g for g in feed.guides if g["link"] in shown) else 3600)
    import time
    threading.Thread(target=loop, daemon=True).start()
    return publish


def start_reader():
    """Native commands arrive on a thread so idle time can scan statistics."""
    import queue
    import threading
    commands = queue.Queue()
    def read():
        for line in iter(lambda: sys.stdin.readline(512), ""):
            commands.put(line.strip())
        commands.put(None)
    threading.Thread(target=read, daemon=True).start()
    return commands


def next_command(commands, tracker, emit):
    """Wait for the next command; meanwhile scan changed titles within the budget."""
    import queue
    backoff = 0
    while True:
        if tracker.has_scan_work() and tracker.cache.can_scan() and not backoff:
            try:
                return commands.get_nowait()
            except queue.Empty:
                pass
            try:
                tracker.scan_step(emit)
            except Exception:
                backoff = 1  # throttled or transient: pause, keep the title queued
            continue
        try:
            return commands.get(timeout=30 if tracker.has_scan_work() else None)
        except queue.Empty:
            backoff = 0

if __name__ == "__main__":
    raise SystemExit(main())
