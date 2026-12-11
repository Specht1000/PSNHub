"""Explicit, single-shot PSN connectivity probe. Never log credentials."""
import json
import os
import sys


def main():
    token = os.environ.get("PSN_NPSSO", "").strip()
    if not token:
        print("PSN_NPSSO is missing. Set it privately in your environment.", file=sys.stderr)
        return 2
    try:
        from psnawp_api import PSNAWP
        summary = PSNAWP(token).me().trophy_summary()
        counts = summary.earned_trophies
        result = {name: getattr(counts, name) for name in ("platinum", "gold", "silver", "bronze")}
    except Exception:
        print("PSN query failed. Check the dependency, authentication and service availability. Credentials omitted.", file=sys.stderr)
        return 1
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
