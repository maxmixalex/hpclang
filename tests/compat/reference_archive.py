"""Read individual files from an HPGCC distribution without extracting its tree."""

import tarfile
import zipfile
from collections.abc import Callable, Iterator
from contextlib import contextmanager
from pathlib import Path


@contextmanager
def open_reference(path: Path) -> Iterator[Callable[[str], bytes]]:
    if path.suffix.lower() == ".zip":
        with zipfile.ZipFile(path) as archive:
            yield archive.read
        return

    with tarfile.open(path) as tar:

        def read(name: str) -> bytes:
            stream = tar.extractfile(name)
            if stream is None:
                raise ValueError(f"{path}: {name} is not a file")
            with stream:
                return stream.read()

        yield read
