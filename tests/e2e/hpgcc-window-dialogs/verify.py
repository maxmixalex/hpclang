"""Verify the separate chooser/group-layout payload on every executed model."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "harness"))
from window_frames import main

if __name__ == "__main__":
    main("dialogs")
