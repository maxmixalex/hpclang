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

            def read_zip(name: str) -> bytes:
                entry = archive.getinfo(name)
                if entry.is_dir():
                    raise ValueError(f"{path}: {name} is not a file")
                return archive.read(entry)

            yield read_zip
        return

    with tarfile.open(path) as tar:

        def read(name: str) -> bytes:
            entry = tar.getmember(name)
            if not entry.isfile():
                raise ValueError(f"{path}: {name} is not a file")
            stream = tar.extractfile(entry)
            if stream is None:
                raise ValueError(f"{path}: {name} is not a file")
            with stream:
                return stream.read()

        yield read
