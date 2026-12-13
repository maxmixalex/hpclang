# Check what a calculator can do

Use a capability check before offering an action such as **Save** or **Export to SD**.
Some services also depend on how the program was launched.

| Task | Where to start |
| --- | --- |
| Draw, read keys or play a tone | All six models. Try [Checklist](examples.md) or [Tone](tone.md). |
| Save a note | [Notebook](notebook.md) uses Aplet data on HP 39/40 and a HOME object on HP 48/49/50. |
| Read an SD card | HP 49g+ and 50g. Try [storage-cpp](cpp.md#close-a-file) with a FAT card. |
| Work with a backup or library | Check the [operation mask for the port](ports.md#query-a-port) first. |

## Choose services at runtime

Include `<hpclang/device.h>` and read `hpclang_device_info()` for model and
visible display dimensions. Use `hpclang_device_capability()` to decide whether
to offer an optional service in the current launch context.

```c
int state = hpclang_device_capability(HPCLANG_CAPABILITY_RPL_OBJECT_STORE);
if (state == HPCLANG_CAPABILITY_SUPPORTED) {
    /* Offer the calculator object-store action. */
}
```

Compare with `HPCLANG_CAPABILITY_SUPPORTED` explicitly. A nonzero value can
also mean `HPCLANG_CAPABILITY_CONTEXT_UNAVAILABLE`: the model can provide the
service, but this launch lacks its required native context. `UNSUPPORTED`
means that service is not provided for this model. `-1` reports an invalid
capability ID through `errno`.

Read and mutation capabilities are separate. Availability does not reserve
memory, insert an SD card, validate objects or acquire a display session.
Check each operation's result and follow its documented ownership/cleanup
contract. Model geometry does not expose framebuffer addresses or pixel packing.

## Check the result

Handle errors even when the capability is available. For instance, an HP 50g
can support SD storage while the card slot is empty.
[API conventions](api-conventions.md) cover result codes, error handling and ownership.
