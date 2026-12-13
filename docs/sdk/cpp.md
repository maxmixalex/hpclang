# C++ objects and files

Start with `examples/object-cpp` to work with a copy of a calculator object.
Use `examples/storage-cpp` for files on an SD card. Both use C++17 with
exceptions and RTTI disabled. For display code using `hpclang/display.hpp`,
choose C++20 or later.

## Own calculator objects in C++

`<hpclang/object.hpp>` provides the C++17 `hpclang::owned_object` for independent
calculator-object snapshots. It has no allocation of its own, exceptions or
RTTI. The underlying C operation can allocate and reports errors through its
return value and `errno`.

```cpp
#include <hpclang/object.hpp>
#include <cstdint>

hpclang::owned_object value;
if (value.receive([](auto **out) {
        return hpclang_object_create_integer_i64(42, out);
    }) != 0) {
    return 1;
}
std::int64_t answer = 0;
if (hpclang_object_integer_i64(value.get(), &answer) != 0)
    return 2;
```

The owner automatically releases its snapshot on normal scope exit. Move it to
transfer ownership. Copying is disabled. `get()` borrows the snapshot, `reset()`
releases it, and `release()` transfers responsibility back to a C caller.
An explicit raw-pointer constructor adopts an already-owned C result. Never
adopt a borrowed pointer or put one snapshot in two owners.

`receive()` passes an initially null output pointer to a nonthrowing producer.
On failure, the old snapshot and the producer's `errno` are preserved. On
success, it replaces the old snapshot. The producer must return a new owned
snapshot, not the owner's existing pointer. This works with constructors,
object-store reads, Port reads and composite extraction without duplicating
their C APIs. The producer may read the old snapshot while building the new one.
Native-service availability and numeric/encoding rules remain those of the C
API. Owning a snapshot does not grant access to a native RPL stack on HP39.

See `examples/object-cpp` for a complete C++17 application. Automatic local
cleanup applies to normal returns. `exit()` does not unwind local C++ objects.

## Close a file

For byte streams, `<hpclang/storage.hpp>` supplies move-only `owned_stream`
and `owned_stream_directory` owners. The installed `examples/storage-cpp`
is a standalone C++17 application that opens `README.TXT` on an HP49g+/HP50g
FAT SD card and checks reading and both close results. Cleanup on an early
return preserves `errno`. Call `close()` explicitly when its result matters.
The owners retain the C backend's model and media requirements.

## Own directory handles and iterators

`<hpclang/object-store.hpp>` adds `owned_object_store` and
`owned_object_store_iterator`. They are `std::unique_ptr` aliases with the
matching C close operations, allocate no storage of their own, and preserve
`errno` when closing. The C services still determine model/context availability.

```cpp
#include <hpclang/object-store.hpp>

hpclang::owned_object_store home{hpclang_object_store_home()};
if (!home)
    return 1;
hpclang::owned_object_store_iterator entries{
    hpclang_object_store_iterator_open(home.get())};
if (!entries)
    return 2;
home.reset(); // Entry metadata is an independent snapshot.
```

Use the C iterator/read/write functions with `get()`. Names remain explicit
calculator bytes. These wrappers do not reinterpret them as UTF-8. A child
directory handle also owns its logical path independently of its parent handle.
Move owners to transfer responsibility, or use `release()` to transfer it back
to C. Never adopt a borrowed pointer or call `reset(owner.get())`.

For failure-preserving replacement, construct a temporary owner from the new C
result, check it, then `swap()` it into the old owner. Calling `reset()` with a
failed null result would close the old handle. Local scopes clean up on normal
return. Explicitly reset owners before `exit()` or `_Exit()` if they must close
before termination.
Global-object destruction follows the runtime's ordinary exit handling.

See [API contracts and ownership](api-conventions.md) for borrowed views,
error reporting and language levels.
