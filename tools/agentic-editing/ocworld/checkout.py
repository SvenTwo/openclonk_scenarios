"""Locate the adjacent OpenClonk engine and game data checkout."""
import os
from pathlib import Path


def engine_checkout():
    configured = os.environ.get("OPENCLONK_REPO")
    if configured:
        return Path(configured).expanduser().resolve()
    return Path(__file__).resolve().parents[4] / "openclonk"
