"""Use Unicorn's public API at runtime and its Python 3 definitions for typing."""

from typing import TYPE_CHECKING

# Unicorn 2.1.4 exports both Python 2 and Python 3 implementations through
# conditional wildcard imports. Only the Python 3 implementation is annotated.
if TYPE_CHECKING:
    from unicorn.unicorn_py3.unicorn import Uc, UcError
else:
    from unicorn import Uc, UcError

__all__ = ["Uc", "UcError"]
