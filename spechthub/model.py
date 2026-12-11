"""Hardware-independent demonstration data."""

def demo_profile():
    return {
        "onlineId": "DemoPlayer",
        "level": 342,
        "trophies": [
            {"label": "PLATINUM", "count": 48, "accent": "#a8ddff"},
            {"label": "GOLD", "count": 215, "accent": "#e8c775"},
            {"label": "SILVER", "count": 480, "accent": "#c2ccda"},
            {"label": "BRONZE", "count": 1820, "accent": "#cd987e"},
        ],
        "games": [
            {"title": "Ghost of Tsushima", "progress": 78},
            {"title": "ASTRO BOT", "progress": 100},
            {"title": "Returnal", "progress": 42},
        ],
    }
