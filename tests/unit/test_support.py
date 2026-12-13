"""Load standalone SDK tools from tests without making them importable packages."""

import importlib.util
import sys
from pathlib import Path
from types import ModuleType


def load_module(name: str, source: Path, *, register: bool = False) -> ModuleType:
    spec = importlib.util.spec_from_file_location(name, source)
    if spec is None or spec.loader is None:
        raise ImportError(f"Cannot load {name} from {source}")
    module = importlib.util.module_from_spec(spec)
    if register:
        # Dataclasses resolve forward references through the defining module.
        sys.modules[name] = module
    spec.loader.exec_module(module)
    return module
