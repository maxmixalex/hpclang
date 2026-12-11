#include "rpl-reference.h"
#include "rpl-backup.h"
#include "rpl-port.h"
#include "rpl-object-store.h"
#include <stddef.h>

struct traversal
{
    hpclang_rpl_reference_visit_fn visit;
    void *context;
};

static int plan_shift(const struct hpclang_rpl_reference *reference, uint32_t first, uint32_t end,
                      int32_t delta, int field_mapping, int target_mapping, int qualified,
                      int32_t field_offset, int32_t target_offset,
                      struct hpclang_rpl_reference_patch *patch)
{
    if (!reference || !patch)
        return HPCLANG_RPL_SPAN_MALFORMED;
    if (first >= end || end > 0x100000u || (int64_t)first + delta < 0 ||
        (int64_t)end + delta > 0x100000)
        return HPCLANG_RPL_SPAN_BOUNDS;
    switch (reference->kind) {
    case HPCLANG_RPL_REFERENCE_INLINE:
    case HPCLANG_RPL_REFERENCE_COMPACT:
    case HPCLANG_RPL_REFERENCE_EMBEDDED_ENTRY:
    case HPCLANG_RPL_REFERENCE_ROMP:
    case HPCLANG_RPL_REFERENCE_FLASHP:
        return 0;
    case HPCLANG_RPL_REFERENCE_OPAQUE:
    case HPCLANG_RPL_REFERENCE_EXECUTION:
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    case HPCLANG_RPL_REFERENCE_ACPTR:
        if (reference->auxiliary && !qualified)
            return HPCLANG_RPL_SPAN_UNSUPPORTED;
        break;
    case HPCLANG_RPL_REFERENCE_DIRECT:
    case HPCLANG_RPL_REFERENCE_ATTACHMENT:
        break;
    default:
        return HPCLANG_RPL_SPAN_MALFORMED;
    }
    uint32_t field = reference->field, target = reference->target;
    if (field > 0xffffbu || target >= 0x100000u)
        return HPCLANG_RPL_SPAN_BOUNDS;
    int64_t located_field = (int64_t)field + field_offset;
    int64_t located_target = (int64_t)target + target_offset;
    int field_moves = field_mapping && located_field >= first && located_field < end;
    if ((field_moves && end - located_field < 5) ||
        (field_mapping && located_field < first && first - located_field < 5))
        return HPCLANG_RPL_SPAN_BOUNDS;
    int target_moves = target_mapping && located_target >= first && located_target < end;
    int64_t next_field = (int64_t)field + (field_moves ? delta : 0);
    int64_t next_target = (int64_t)target + (target_moves ? delta : 0);
    if (next_field < 0 || next_field > 0xffffb || next_target < 0 || next_target > 0xfffff)
        return HPCLANG_RPL_SPAN_BOUNDS;
    uint32_t shifted_field = (uint32_t)next_field;
    uint32_t shifted_target = (uint32_t)next_target;
    int relative = reference->kind == HPCLANG_RPL_REFERENCE_DIRECT && reference->auxiliary;
    uint32_t old_value = relative ? (target - field) & 0xfffffu : target;
    uint32_t value = relative ? (shifted_target - shifted_field) & 0xfffffu : shifted_target;
    if (value == old_value)
        return 0;
    *patch = (struct hpclang_rpl_reference_patch){field, value, old_value};
    return 1;
}

int hpclang_rpl_reference_plan_shift(const struct hpclang_rpl_reference *reference, uint32_t first,
                                     uint32_t end, int32_t delta,
                                     struct hpclang_rpl_reference_patch *patch)
{
    return plan_shift(reference, first, end, delta, 1, 1, 0, 0, 0, patch);
}

int hpclang_rpl_reference_plan_qualified_shift(
    const struct hpclang_rpl_reference *reference,
    const struct hpclang_rpl_reference_mappings *mappings, uint32_t first, uint32_t end,
    int32_t delta, struct hpclang_rpl_reference_patch *patch)
{
    if (!mappings)
        return HPCLANG_RPL_SPAN_MALFORMED;
    return plan_shift(reference, first, end, delta, mappings->field == mappings->moving,
                      mappings->target == mappings->moving, 1, 0, 0, patch);
}

int hpclang_rpl_reference_plan_offset_shift(const struct hpclang_rpl_reference *reference,
                                            const struct hpclang_rpl_reference_mappings *mappings,
                                            int32_t field_offset, int32_t target_offset,
                                            uint32_t first, uint32_t end, int32_t delta,
                                            struct hpclang_rpl_reference_patch *patch)
{
    if (!mappings)
        return HPCLANG_RPL_SPAN_MALFORMED;
    return plan_shift(reference, first, end, delta, mappings->field == mappings->moving,
                      mappings->target == mappings->moving, 1, field_offset, target_offset, patch);
}

static int plan_execution_shift(const struct hpclang_rpl_reference *reference,
                                const struct hpclang_rpl_reference_mappings *mappings,
                                uint32_t first, uint32_t end, int32_t delta, int32_t field_offset,
                                int32_t target_offset, struct hpclang_rpl_reference_patch *patch)
{
    if (!reference || !patch || reference->kind != HPCLANG_RPL_REFERENCE_EXECUTION ||
        reference->extent || reference->auxiliary || !reference->target)
        return HPCLANG_RPL_SPAN_MALFORMED;
    struct hpclang_rpl_reference address = *reference;
    address.kind = HPCLANG_RPL_REFERENCE_DIRECT;
    struct hpclang_rpl_reference_patch next;
    int result = hpclang_rpl_reference_plan_offset_shift(&address, mappings, field_offset,
                                                         target_offset, first, end, delta, &next);
    if (result == 1) {
        if (!next.value)
            return HPCLANG_RPL_SPAN_UNSUPPORTED;
        *patch = next;
    }
    return result;
}

int hpclang_rpl_reference_plan_execution_shift(
    const struct hpclang_rpl_reference *reference,
    const struct hpclang_rpl_reference_mappings *mappings, uint32_t first, uint32_t end,
    int32_t delta, struct hpclang_rpl_reference_patch *patch)
{
    return plan_execution_shift(reference, mappings, first, end, delta, 0, 0, patch);
}

static int emit(struct traversal *walk, enum hpclang_rpl_reference_kind kind, uint32_t field,
                uint32_t target, uint32_t extent, uint32_t auxiliary)
{
    const struct hpclang_rpl_reference edge = {kind, field, target, extent, auxiliary};
    return walk->visit(walk->context, &edge);
}

static int edit_builder_error(struct hpclang_rpl_reference_edit_builder *builder, int error)
{
    builder->count = 0;
    builder->error = error;
    return error;
}

static int edit_metadata(const struct hpclang_rpl_reference_edit *edit)
{
    if (!edit->width || edit->width > 5)
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint32_t limit = 1u << (4 * edit->width);
    if (edit->field > 0x100000u - edit->width || edit->expected >= limit || edit->value >= limit)
        return HPCLANG_RPL_SPAN_BOUNDS;
    return 0;
}

int hpclang_rpl_reference_collect_ram_shift(struct hpclang_rpl_reference_edit_builder *builder,
                                            const struct hpclang_rpl_reference *edge,
                                            uint32_t first, uint32_t end, int32_t delta)
{
    if (!builder)
        return HPCLANG_RPL_SPAN_MALFORMED;
    if (builder->error)
        return builder->error;
    if (!edge)
        return edit_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
    int64_t destination = (int64_t)first + delta;
    if (first < 0x80000u || first >= end || end > 0x100000u || destination < 0x80000 ||
        (int64_t)end + delta > 0x100000)
        return edit_builder_error(builder, HPCLANG_RPL_SPAN_BOUNDS);
    switch (edge->kind) {
    case HPCLANG_RPL_REFERENCE_INLINE:
    case HPCLANG_RPL_REFERENCE_COMPACT:
    case HPCLANG_RPL_REFERENCE_ROMP:
    case HPCLANG_RPL_REFERENCE_FLASHP:
        return 0;
    case HPCLANG_RPL_REFERENCE_OPAQUE:
    case HPCLANG_RPL_REFERENCE_EXECUTION:
    case HPCLANG_RPL_REFERENCE_EMBEDDED_ENTRY:
        return edit_builder_error(builder, HPCLANG_RPL_SPAN_UNSUPPORTED);
    case HPCLANG_RPL_REFERENCE_ACPTR:
        if (edge->auxiliary && (edge->target < 0x40000u || edge->target >= 0x80000u))
            return edit_builder_error(builder, HPCLANG_RPL_SPAN_UNSUPPORTED);
        break;
    case HPCLANG_RPL_REFERENCE_ATTACHMENT:
    case HPCLANG_RPL_REFERENCE_DIRECT:
        break;
    default:
        return edit_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
    }
    if (edge->field < 0x80000u || edge->field > 0xffffbu || edge->target > 0xfffffu)
        return edit_builder_error(builder, HPCLANG_RPL_SPAN_BOUNDS);
    if (delta < 0) {
        uint32_t removed = (uint32_t)destination;
        if (edge->field < first && edge->field + 5u > removed) {
            if (edge->field >= removed && edge->field + 5u <= first)
                return 0; /* This entire field disappears with its record. */
            return edit_builder_error(builder, HPCLANG_RPL_SPAN_BOUNDS);
        }
        if (edge->target >= removed && edge->target < first)
            return edit_builder_error(builder, HPCLANG_RPL_SPAN_UNSUPPORTED);
    }
    const struct hpclang_rpl_reference_mappings maps = {1, edge->target >= 0x80000u, 1};
    struct hpclang_rpl_reference_patch patch;
    int result = hpclang_rpl_reference_plan_qualified_shift(edge, &maps, first, end, delta, &patch);
    if (result < 0)
        return edit_builder_error(builder, result);
    if (!result)
        return 0;
    const struct hpclang_rpl_reference_edit edit = {1, patch.field, patch.expected, patch.value, 5};
    return hpclang_rpl_reference_edits_add(builder, &edit);
}

int hpclang_rpl_reference_edits_begin(struct hpclang_rpl_reference_edit_builder *builder,
                                      struct hpclang_rpl_reference_edit *edits, uint32_t capacity)
{
    if (!builder)
        return HPCLANG_RPL_SPAN_MALFORMED;
    *builder = (struct hpclang_rpl_reference_edit_builder){edits, capacity, 0, 0, 0};
    if (capacity && !edits)
        return edit_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
    return 0;
}

int hpclang_rpl_reference_edits_begin_packed(struct hpclang_rpl_reference_edit_builder *builder,
                                             struct hpclang_rpl_reference_edit *edits,
                                             uint32_t capacity)
{
    int result = hpclang_rpl_reference_edits_begin(builder, edits, capacity);
    if (!result)
        builder->packed = 1;
    return result;
}

static int packed_cell(struct hpclang_rpl_reference_edit_builder *builder, uint32_t mapping,
                       uint32_t field, uint32_t expected, uint32_t value)
{
    struct hpclang_rpl_reference_edit *edits = builder->edits;
    uint32_t first = 0, end = builder->count;
    while (first < end) {
        uint32_t middle = first + (end - first) / 2;
        if (edits[middle].mapping < mapping ||
            (edits[middle].mapping == mapping && edits[middle].field <= field))
            first = middle + 1;
        else
            end = middle;
    }
    uint32_t index = first;
    if (index && edits[index - 1].mapping == mapping &&
        field - edits[index - 1].field < edits[index - 1].width) {
        const struct hpclang_rpl_reference_edit *old = &edits[index - 1];
        unsigned shift = 4 * (field - old->field);
        if (((old->expected >> shift) & 15) != expected || ((old->value >> shift) & 15) != value)
            return edit_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
        return 0;
    }
    if (index && edits[index - 1].mapping == mapping && edits[index - 1].width < 5 &&
        edits[index - 1].field + edits[index - 1].width == field) {
        --index;
        unsigned shift = 4 * edits[index].width;
        edits[index].expected |= expected << shift;
        edits[index].value |= value << shift;
        ++edits[index].width;
    } else if (index < builder->count && edits[index].mapping == mapping &&
               edits[index].field == field + 1 && edits[index].width < 5) {
        --edits[index].field;
        edits[index].expected = (edits[index].expected << 4) | expected;
        edits[index].value = (edits[index].value << 4) | value;
        ++edits[index].width;
    } else {
        if (builder->count == builder->capacity)
            return edit_builder_error(builder, HPCLANG_RPL_SPAN_BOUNDS);
        for (uint32_t i = builder->count; i > index; --i)
            edits[i] = edits[i - 1];
        edits[index] = (struct hpclang_rpl_reference_edit){mapping, field, expected, value, 1};
        ++builder->count;
    }
    if (index + 1 < builder->count && edits[index].mapping == edits[index + 1].mapping &&
        edits[index].field + edits[index].width == edits[index + 1].field &&
        edits[index].width + edits[index + 1].width <= 5) {
        unsigned shift = 4 * edits[index].width;
        edits[index].expected |= edits[index + 1].expected << shift;
        edits[index].value |= edits[index + 1].value << shift;
        edits[index].width += edits[index + 1].width;
        for (uint32_t i = index + 1; i + 1 < builder->count; ++i)
            edits[i] = edits[i + 1];
        --builder->count;
    }
    return 0;
}

int hpclang_rpl_reference_edits_add(struct hpclang_rpl_reference_edit_builder *builder,
                                    const struct hpclang_rpl_reference_edit *edit)
{
    if (!builder)
        return HPCLANG_RPL_SPAN_MALFORMED;
    if (builder->error)
        return builder->error;
    if (!edit || builder->packed > 1 || builder->count > builder->capacity ||
        (builder->capacity && !builder->edits))
        return edit_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
    const struct hpclang_rpl_reference_edit next = *edit;
    int result = edit_metadata(&next);
    if (result)
        return edit_builder_error(builder, result);
    if (builder->packed) {
        for (uint32_t i = 0; i < builder->count; ++i) {
            const struct hpclang_rpl_reference_edit *current = &builder->edits[i];
            if (edit_metadata(current))
                return edit_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
            if (i && (builder->edits[i - 1].mapping > current->mapping ||
                      (builder->edits[i - 1].mapping == current->mapping &&
                       builder->edits[i - 1].field + builder->edits[i - 1].width > current->field)))
                return edit_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
        }
        for (uint32_t digit = 0; digit < next.width; ++digit) {
            result =
                packed_cell(builder, next.mapping, next.field + digit,
                            (next.expected >> (4 * digit)) & 15, (next.value >> (4 * digit)) & 15);
            if (result)
                return result;
        }
        return 0;
    }
    struct hpclang_rpl_reference_edit *edits = builder->edits;
    uint32_t first = 0, end = builder->count;
    while (first < end) {
        uint32_t middle = first + (end - first) / 2;
        if (edits[middle].mapping < next.mapping ||
            (edits[middle].mapping == next.mapping && edits[middle].field < next.field))
            first = middle + 1;
        else
            end = middle;
    }
    if (first < builder->count && edits[first].mapping == next.mapping) {
        if (edits[first].field == next.field) {
            if (edits[first].expected != next.expected || edits[first].value != next.value ||
                edits[first].width != next.width)
                return edit_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
            return 0;
        }
        if (edits[first].field - next.field < next.width)
            return edit_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
    }
    if (first && edits[first - 1].mapping == next.mapping &&
        next.field - edits[first - 1].field < edits[first - 1].width)
        return edit_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
    if (builder->count == builder->capacity)
        return edit_builder_error(builder, HPCLANG_RPL_SPAN_BOUNDS);
    for (uint32_t i = builder->count; i > first; --i)
        edits[i] = edits[i - 1];
    edits[first] = next;
    ++builder->count;
    return 0;
}

static int guard_builder_error(struct hpclang_rpl_reference_guard_builder *builder, int error)
{
    builder->count = 0;
    builder->error = error;
    return error;
}

int hpclang_rpl_reference_guards_begin(struct hpclang_rpl_reference_guard_builder *builder,
                                       struct hpclang_rpl_reference_guard *guards,
                                       uint32_t capacity)
{
    if (!builder)
        return HPCLANG_RPL_SPAN_MALFORMED;
    *builder = (struct hpclang_rpl_reference_guard_builder){guards, capacity, 0, 0};
    if (capacity && !guards)
        return guard_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
    return 0;
}

int hpclang_rpl_reference_guards_observe(struct hpclang_rpl_reference_guard_builder *builder,
                                         uint32_t mapping, uint32_t address, uint8_t value)
{
    if (!builder)
        return HPCLANG_RPL_SPAN_MALFORMED;
    if (builder->error)
        return builder->error;
    if (builder->count > builder->capacity || (builder->capacity && !builder->guards))
        return guard_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
    if (address >= 0x100000u || value > 15)
        return guard_builder_error(builder, HPCLANG_RPL_SPAN_BOUNDS);
    struct hpclang_rpl_reference_guard *guards = builder->guards;
    uint32_t first = 0, end = builder->count;
    while (first < end) {
        uint32_t middle = first + (end - first) / 2;
        if (guards[middle].mapping < mapping ||
            (guards[middle].mapping == mapping && guards[middle].field <= address))
            first = middle + 1;
        else
            end = middle;
    }
    uint32_t index = first;
    if (index && guards[index - 1].mapping == mapping &&
        address - guards[index - 1].field < guards[index - 1].width) {
        const struct hpclang_rpl_reference_guard *old = &guards[index - 1];
        if (((old->expected >> (4 * (address - old->field))) & 15u) != value)
            return guard_builder_error(builder, HPCLANG_RPL_SPAN_MALFORMED);
        return 0;
    }
    if (index && guards[index - 1].mapping == mapping && guards[index - 1].width < 8 &&
        guards[index - 1].field + guards[index - 1].width == address) {
        --index;
        guards[index].expected |= (uint32_t)value << (4 * guards[index].width);
        ++guards[index].width;
    } else if (index < builder->count && guards[index].mapping == mapping &&
               guards[index].field == address + 1 && guards[index].width < 8) {
        --guards[index].field;
        guards[index].expected = (guards[index].expected << 4) | value;
        ++guards[index].width;
    } else {
        if (builder->count == builder->capacity)
            return guard_builder_error(builder, HPCLANG_RPL_SPAN_BOUNDS);
        for (uint32_t i = builder->count; i > index; --i)
            guards[i] = guards[i - 1];
        guards[index] = (struct hpclang_rpl_reference_guard){mapping, address, value, 1};
        ++builder->count;
    }
    if (index + 1 < builder->count && guards[index].mapping == guards[index + 1].mapping &&
        guards[index].field + guards[index].width == guards[index + 1].field &&
        guards[index].width + guards[index + 1].width <= 8) {
        guards[index].expected |= guards[index + 1].expected << (4 * guards[index].width);
        guards[index].width += guards[index + 1].width;
        for (uint32_t i = index + 1; i + 1 < builder->count; ++i)
            guards[i] = guards[i + 1];
        --builder->count;
    }
    return 0;
}

int hpclang_rpl_reference_guards_validate(const struct hpclang_rpl_reference_reader *reader,
                                          const struct hpclang_rpl_reference_guard *guards,
                                          uint32_t count)
{
    if (!count)
        return HPCLANG_RPL_SPAN_OK;
    if (!reader || !reader->read_nibble || !guards)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    for (uint32_t i = 0; i < count; ++i) {
        const struct hpclang_rpl_reference_guard *guard = &guards[i];
        if (!guard->width || guard->width > 8)
            return HPCLANG_RPL_SPAN_MALFORMED;
        if (guard->field > 0x100000u - guard->width ||
            (guard->width < 8 && guard->expected >= (1u << (4 * guard->width))))
            return HPCLANG_RPL_SPAN_BOUNDS;
    }
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t actual = 0;
        for (uint32_t j = 0; j < guards[i].width; ++j) {
            uint8_t nibble;
            if (!reader->read_nibble(reader->context, guards[i].mapping, guards[i].field + j,
                                     &nibble))
                return HPCLANG_RPL_SPAN_UNAVAILABLE;
            if (nibble > 15)
                return HPCLANG_RPL_SPAN_MALFORMED;
            actual |= (uint32_t)nibble << (4 * j);
        }
        if (actual != guards[i].expected)
            return HPCLANG_RPL_SPAN_MALFORMED;
    }
    return HPCLANG_RPL_SPAN_OK;
}

static int edits_metadata(const struct hpclang_rpl_reference_edit *edits, uint32_t count)
{
    for (uint32_t i = 0; i < count; ++i) {
        const struct hpclang_rpl_reference_edit *edit = &edits[i];
        int result = edit_metadata(edit);
        if (result)
            return result;
        for (uint32_t j = 0; j < i; ++j)
            if (edit->mapping == edits[j].mapping &&
                edit->field < edits[j].field + edits[j].width &&
                edits[j].field < edit->field + edit->width)
                return HPCLANG_RPL_SPAN_MALFORMED;
    }
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_reference_edits_check_aliases(const struct hpclang_rpl_reference_edit *edits,
                                              uint32_t count,
                                              hpclang_rpl_reference_field_location_fn resolve,
                                              void *context)
{
    if (!count)
        return 0;
    if (!edits || !resolve)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    int result = edits_metadata(edits, count);
    if (result)
        return result;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t physical;
        result = resolve(context, edits[i].mapping, edits[i].field, edits[i].width, &physical);
        if (result)
            return result;
        if (physical > UINT32_MAX - (edits[i].width - 1))
            return HPCLANG_RPL_SPAN_BOUNDS;
        for (uint32_t j = 0; j < i; ++j) {
            uint32_t previous;
            result = resolve(context, edits[j].mapping, edits[j].field, edits[j].width, &previous);
            if (result)
                return result;
            if (previous > UINT32_MAX - (edits[j].width - 1))
                return HPCLANG_RPL_SPAN_BOUNDS;
            if ((uint64_t)physical < (uint64_t)previous + edits[j].width &&
                (uint64_t)previous < (uint64_t)physical + edits[i].width)
                return HPCLANG_RPL_SPAN_MALFORMED;
        }
    }
    return 0;
}

int hpclang_rpl_reference_edits_replay_mapped(const struct hpclang_rpl_reference_writer *writer,
                                              const struct hpclang_rpl_reference_edit *edits,
                                              uint32_t count,
                                              hpclang_rpl_reference_field_location_fn resolve,
                                              void *context)
{
    int result = hpclang_rpl_reference_edits_check_aliases(edits, count, resolve, context);
    return result ? result : hpclang_rpl_reference_edits_replay(writer, edits, count);
}

int hpclang_rpl_reference_edits_validate(const struct hpclang_rpl_reference_reader *reader,
                                         const struct hpclang_rpl_reference_edit *edits,
                                         uint32_t count)
{
    if (!count)
        return HPCLANG_RPL_SPAN_OK;
    if (!reader || !reader->read_nibble || !edits)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    int result = edits_metadata(edits, count);
    if (result)
        return result;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t actual = 0;
        for (unsigned j = 0; j < edits[i].width; ++j) {
            uint8_t nibble;
            if (!reader->read_nibble(reader->context, edits[i].mapping, edits[i].field + j,
                                     &nibble))
                return HPCLANG_RPL_SPAN_UNAVAILABLE;
            if (nibble > 15)
                return HPCLANG_RPL_SPAN_MALFORMED;
            actual |= (uint32_t)nibble << (4u * j);
        }
        if (actual != edits[i].expected)
            return HPCLANG_RPL_SPAN_MALFORMED;
    }
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_reference_edits_replay(const struct hpclang_rpl_reference_writer *writer,
                                       const struct hpclang_rpl_reference_edit *edits,
                                       uint32_t count)
{
    if (!count)
        return HPCLANG_RPL_SPAN_OK;
    if (!writer || !writer->reader.read_nibble || !writer->write_nibble || !edits)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    int result = edits_metadata(edits, count);
    if (result)
        return result;
    const struct hpclang_rpl_reference_reader *reader = &writer->reader;
    /* Pass zero preflights the complete batch before any mutation. */
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (uint32_t i = 0; i < count; ++i) {
            for (unsigned j = 0; j < edits[i].width; ++j) {
                uint8_t actual, expected = (uint8_t)((edits[i].expected >> (4u * j)) & 15u);
                uint8_t value = (uint8_t)((edits[i].value >> (4u * j)) & 15u);
                uint32_t at = edits[i].field + j;
                if (!reader->read_nibble(reader->context, edits[i].mapping, at, &actual))
                    return HPCLANG_RPL_SPAN_UNAVAILABLE;
                if (actual != expected && actual != value)
                    return HPCLANG_RPL_SPAN_MALFORMED;
                if (!pass || actual == value)
                    continue;
                if (!writer->write_nibble(reader->context, edits[i].mapping, at, value) ||
                    !reader->read_nibble(reader->context, edits[i].mapping, at, &actual))
                    return HPCLANG_RPL_SPAN_UNAVAILABLE;
                if (actual != value)
                    return HPCLANG_RPL_SPAN_MALFORMED;
            }
        }
    }
    return HPCLANG_RPL_SPAN_OK;
}

static int sequence(void *context, uint32_t field, uint32_t target, uint32_t span)
{
    return emit(context, span ? HPCLANG_RPL_REFERENCE_INLINE : HPCLANG_RPL_REFERENCE_DIRECT, field,
                target, span, 0);
}

static int array(void *context, uint32_t index, uint32_t prologue, uint32_t body, uint32_t span)
{
    (void)index;
    return emit(context, HPCLANG_RPL_REFERENCE_COMPACT, body, body, span, prologue);
}

static int library(void *context, enum hpclang_rpl_library_reference_kind kind, uint32_t field,
                   uint32_t target, uint32_t limit)
{
    return emit(context, HPCLANG_RPL_REFERENCE_DIRECT, field, target, limit, (uint32_t)kind + 1);
}

static int word(const struct hpclang_rpl_reader *reader, uint32_t at, unsigned count,
                uint32_t *value)
{
    uint32_t result = 0;
    for (unsigned i = 0; i < count; ++i) {
        uint8_t nibble;
        if (!reader->read_nibble(reader->context, at + i, &nibble))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        if (nibble > 15)
            return HPCLANG_RPL_SPAN_MALFORMED;
        result |= (uint32_t)nibble << (4 * i);
    }
    *value = result;
    return 0;
}

int hpclang_rpl_port1_attachment_plan(const struct hpclang_rpl_reader *ram, uint32_t home,
                                      uint32_t home_limit, uint32_t number,
                                      const struct hpclang_rpl_reader *rom, uint32_t flash_table,
                                      uint32_t eram_entry, uint32_t first, uint32_t end,
                                      int32_t delta, uint32_t ram_mapping,
                                      struct hpclang_rpl_reference_edit edits[2])
{
    if (!ram || !ram->read_nibble || !rom || !rom->read_nibble || !edits)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (first >= end || end > 0x40000u || (int64_t)first + delta < 0 ||
        (int64_t)end + delta > 0x40000)
        return HPCLANG_RPL_SPAN_BOUNDS;
    uint32_t record;
    int found = hpclang_rpl_home_library_find(ram, home, home_limit, number, &record);
    if (found <= 0)
        return found < 0 ? found : HPCLANG_RPL_SPAN_UNSUPPORTED;
    uint32_t count;
    int result = word(ram, home + 5, 3, &count);
    if (result)
        return result;
    uint32_t prefix_end = home + 8 + 13 * count;
    struct hpclang_rpl_reference_edit next[2];
    for (unsigned i = 0; i < 2; ++i) {
        uint32_t object;
        result = word(ram, record + 3 + 5 * i, 5, &object);
        if (result)
            return result;
        if (object < 0x80000u || object > 0x100000u - 15 ||
            (object < prefix_end && home < object + 15))
            return HPCLANG_RPL_SPAN_UNSUPPORTED;
        struct hpclang_rpl_banked_target target;
        result = hpclang_rpl_acptr_resolve(ram, object, 15, rom, flash_table, eram_entry, &target);
        if (result < 0)
            return result;
        if (result != 1 || target.bank.kind != HPCLANG_RPL_BANK_ERAM || target.offset < first ||
            target.offset >= end)
            return HPCLANG_RPL_SPAN_UNSUPPORTED;
        next[i].mapping = ram_mapping;
        next[i].width = 5;
        next[i].expected = 0x40000u + target.offset;
        next[i].field = object + 5;
        next[i].value = (uint32_t)(0x40000 + (int64_t)target.offset + delta);
    }
    if (next[0].field < next[1].field + 15 && next[1].field < next[0].field + 15)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    edits[0] = next[0];
    edits[1] = next[1];
    return 0;
}

int hpclang_rpl_dispatch_reference_visit(const struct hpclang_rpl_reader *reader, uint32_t address,
                                         uint32_t limit,
                                         const struct hpclang_rpl_dispatch_descriptor *descriptor,
                                         hpclang_rpl_reference_visit_fn visit, void *context)
{
    if (!reader || !reader->read_nibble || !descriptor || !visit)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (address >= 0x100000u || limit > 0x100000u - address || limit < 5u ||
        descriptor->dispatch >= 0x100000u)
        return HPCLANG_RPL_SPAN_BOUNDS;
    if (hpclang_rpl_object_prologue_known(descriptor->dispatch))
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    unsigned width;
    switch (descriptor->schema) {
    case HPCLANG_RPL_DISPATCH_DUPLICATE_THEN_ENTRY:
        width = 1;
        break;
    case HPCLANG_RPL_DISPATCH_TYPE_PREDICATE:
        width = 5;
        break;
    default:
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    }
    uint32_t dispatch, operand;
    int result = word(reader, address, 5, &dispatch);
    if (result)
        return result;
    if (dispatch != descriptor->dispatch)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    if (limit - 5u < width)
        return HPCLANG_RPL_SPAN_BOUNDS;
    result = word(reader, address + 5u, width, &operand);
    if (result)
        return result;
    struct traversal walk = {visit, context};
    result = emit(&walk, HPCLANG_RPL_REFERENCE_EXECUTION, address, dispatch, 0, 0);
    if (result || descriptor->schema == HPCLANG_RPL_DISPATCH_TYPE_PREDICATE)
        return result;
    return emit(&walk, HPCLANG_RPL_REFERENCE_EMBEDDED_ENTRY, address + 5u, address + 5u, 0, 0);
}

int hpclang_rpl_entry_inspect(const struct hpclang_rpl_reader *reader, uint32_t address,
                              uint32_t limit, struct hpclang_rpl_entry *entry)
{
    if (!reader || !reader->read_nibble || !entry)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (address >= 0x100000u || limit > 0x100000u - address || limit < 5u)
        return HPCLANG_RPL_SPAN_BOUNDS;
    struct hpclang_rpl_entry next = {HPCLANG_RPL_ENTRY_OBJECT, 0, 0};
    int result = word(reader, address, 5u, &next.dispatch);
    if (result)
        return result;
    if (hpclang_rpl_object_prologue_known(next.dispatch)) {
        result = hpclang_rpl_object_span(reader, address, limit, &next.span);
        if (result)
            return result;
    } else {
        if (next.dispatch != address + 5u)
            return HPCLANG_RPL_SPAN_UNSUPPORTED;
        if (limit < 6u)
            return HPCLANG_RPL_SPAN_BOUNDS;
        uint32_t first;
        result = word(reader, address + 5u, 1u, &first);
        if (result)
            return result;
        next.kind = HPCLANG_RPL_ENTRY_SELF_DISPATCH;
    }
    *entry = next;
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_cached_program_match(const struct hpclang_rpl_reader *cache, uint32_t address,
                                     uint32_t extent,
                                     const struct hpclang_rpl_command_program *source,
                                     struct hpclang_rpl_cached_program *view)
{
    if (!cache || !cache->read_nibble || !source || !source->reader.read_nibble || !view)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (address >= 0x100000u || extent < 21 || extent > 0x100000u - address ||
        source->address >= 0x100000u || source->limit < 10 ||
        source->limit > 0x100000u - source->address)
        return HPCLANG_RPL_SPAN_BOUNDS;
    if (source->number > 0xfff || source->command > 0xfff)
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint32_t prologue, number, command;
    int result = word(cache, address, 5, &prologue);
    if (result)
        return result;
    if (prologue != 0x2e92)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    if ((result = word(cache, address + 5, 3, &number)) ||
        (result = word(cache, address + 8, 3, &command)))
        return result;
    if (number != source->number || command != source->command)
        return HPCLANG_RPL_SPAN_MALFORMED;
    result = word(&source->reader, source->address, 5, &prologue);
    if (result)
        return result;
    if (prologue != 0x2d9d)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    uint32_t span;
    result = hpclang_rpl_object_span(&source->reader, source->address, source->limit, &span);
    if (result)
        return result;
    if (span != extent - 11)
        return HPCLANG_RPL_SPAN_MALFORMED;
    for (uint32_t i = 0; i < span; ++i) {
        uint8_t original, copied;
        if (!source->reader.read_nibble(source->reader.context, source->address + i, &original) ||
            !cache->read_nibble(cache->context, address + 11 + i, &copied))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        if (original > 15 || copied > 15 || original != copied)
            return HPCLANG_RPL_SPAN_MALFORMED;
    }
    *view = (struct hpclang_rpl_cached_program){number, command, address + 11, span};
    return 0;
}

struct directory_reader
{
    const struct hpclang_rpl_reader *source;
    uint32_t first, end, home;
    int outside;
};

static int directory_read(void *context, uint32_t address, uint8_t *value)
{
    struct directory_reader *view = context;
    /* Cursor validation also reads USEROB and HOME's prologue. These two
     * fixed metadata reads do not authorize following links outside the node. */
    if ((address >= view->first && address < view->end) ||
        (address >= 0x80711 && address < 0x80716) ||
        (address >= view->home && address - view->home < 5))
        return view->source->read_nibble(view->source->context, address, value);
    view->outside = 1;
    return 0;
}

static int directory_error(int result, const struct directory_reader *view)
{
    if (view->outside || result == HPCLANG_RPL_STORE_LIMIT)
        return HPCLANG_RPL_SPAN_BOUNDS;
    return result == HPCLANG_RPL_STORE_UNAVAILABLE ? HPCLANG_RPL_SPAN_UNAVAILABLE
                                                   : HPCLANG_RPL_SPAN_MALFORMED;
}

static int directory(const struct hpclang_rpl_reader *source, uint32_t address, uint32_t span,
                     struct traversal *walk)
{
    uint32_t home, header;
    int result = word(source, 0x80711, 5, &home);
    if (result)
        return result;
    struct directory_reader view = {source, address, address + span, home, 0};
    const struct hpclang_rpl_reader reader = {directory_read, &view};
    struct hpclang_rpl_directory_cursor cursor;
    result = hpclang_rpl_directory_cursor_open(&reader, address, &cursor);
    if (result)
        return directory_error(result, &view);
    result = word(&reader, address + 5, 3, &header);
    if (result)
        return view.outside ? HPCLANG_RPL_SPAN_BOUNDS : result;
    if (address == home) {
        for (uint32_t i = 0; i < header; ++i) {
            uint32_t record = address + 8 + i * 13, number;
            result = word(&reader, record, 3, &number);
            if (result)
                return view.outside ? HPCLANG_RPL_SPAN_BOUNDS : result;
            for (uint32_t offset = 3; offset <= 8; offset += 5) {
                uint32_t target;
                result = word(&reader, record + offset, 5, &target);
                if (result)
                    return view.outside ? HPCLANG_RPL_SPAN_BOUNDS : result;
                if (target) {
                    result = emit(walk, HPCLANG_RPL_REFERENCE_ATTACHMENT, record + offset, target,
                                  0, number);
                    if (result)
                        return result;
                }
            }
        }
    } else if (header && header != 0x7ff) {
        /* HPGCC3's empty-directory constructor writes 7FF here; the native
         * saved subdirectories use the same marker. Other metadata remains
         * explicit pending work, rather than an assumed pointer-free header. */
        result = emit(walk, HPCLANG_RPL_REFERENCE_OPAQUE, address + 5, address + 5, 3, 0x2a96);
        if (result)
            return result;
    }
    uint32_t boundary = address + span;
    while (!cursor.finished) {
        uint32_t item = cursor.item;
        struct hpclang_rpl_directory_entry_view entry;
        result = hpclang_rpl_directory_cursor_next(&reader, &cursor, &entry);
        if (result != 1)
            return directory_error(result, &view);
        if (entry.object_address < address || entry.object_address >= boundary)
            return HPCLANG_RPL_SPAN_BOUNDS;
        uint32_t child_span;
        result = hpclang_rpl_object_span(&reader, entry.object_address,
                                         boundary - entry.object_address, &child_span);
        if (result)
            return view.outside ? HPCLANG_RPL_SPAN_BOUNDS : result;
        result = emit(walk, HPCLANG_RPL_REFERENCE_INLINE, entry.object_address,
                      entry.object_address, child_span, 0);
        if (result)
            return result;
        boundary = item - 5;
    }
    return 0;
}

struct compact_reader
{
    const struct hpclang_rpl_reader *source;
    uint32_t prefix, prologue;
};

static int compact_read(void *context, uint32_t address, uint8_t *value)
{
    const struct compact_reader *body = context;
    if (address >= body->prefix && address - body->prefix < 5) {
        *value = (uint8_t)((body->prologue >> (4 * (address - body->prefix))) & 15);
        return 1;
    }
    return body->source->read_nibble(body->source->context, address, value);
}

int hpclang_rpl_reference_visit(const struct hpclang_rpl_reader *source, uint32_t address,
                                uint32_t limit, uint32_t body_prologue,
                                hpclang_rpl_reference_visit_fn visit, void *context)
{
    if (!source || !source->read_nibble || !visit)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (address >= 0x100000u || limit > 0x100000u - address)
        return HPCLANG_RPL_SPAN_BOUNDS;
    struct compact_reader body = {source, 0, body_prologue};
    struct hpclang_rpl_reader synthetic = {compact_read, &body};
    const struct hpclang_rpl_reader *reader = source;
    if (body_prologue) {
        if (!hpclang_rpl_object_prologue_known(body_prologue) || body_prologue == 0x2a96)
            return HPCLANG_RPL_SPAN_UNSUPPORTED;
        if (address < 5)
            return HPCLANG_RPL_SPAN_BOUNDS;
        body.prefix = address - 5;
        address -= 5;
        limit += 5;
        reader = &synthetic;
    }
    uint32_t span, prologue;
    int result = hpclang_rpl_object_span(reader, address, limit, &span);
    if (result)
        return result;
    result = word(reader, address, 5, &prologue);
    if (result)
        return result;
    struct traversal walk = {visit, context};
    switch (prologue) {
    case 0x2a96:
        return directory(reader, address, span, &walk);
    case 0x2b62: {
        struct hpclang_rpl_backup_view backup;
        result = hpclang_rpl_backup_view(reader, address, span, &backup);
        if (result)
            return result;
        return emit(&walk, HPCLANG_RPL_REFERENCE_INLINE, backup.value_address, backup.value_address,
                    backup.value_span, 0);
    }
    case 0x2b40:
        return hpclang_rpl_library_visit(reader, address, span, library, &walk);
    case 0x2a74: /* list */
    case 0x2ab8: /* symbolic */
    case 0x2ada: /* unit */
    case 0x2d9d: /* program */
    case 0x2686: /* matrix */
        return hpclang_rpl_sequence_visit(reader, address, span, sequence, &walk);
    case 0x2afc:
        return hpclang_rpl_tagged_visit(reader, address, span, sequence, &walk);
    case 0x29e8:
    case 0x2a0a:
        return hpclang_rpl_array_visit(reader, address, span, array, &walk);
    case 0x2baa:
    case 0x2e92:
    case 0x26ac: {
        unsigned width = prologue == 0x2baa ? 5 : 3;
        unsigned second_width = prologue == 0x26ac ? 4 : width;
        uint32_t target, auxiliary;
        result = word(reader, address + 5, width, &target);
        if (result)
            return result;
        result = word(reader, address + 5 + width, second_width, &auxiliary);
        if (result)
            return result;
        enum hpclang_rpl_reference_kind kind = prologue == 0x2baa   ? HPCLANG_RPL_REFERENCE_ACPTR
                                               : prologue == 0x2e92 ? HPCLANG_RPL_REFERENCE_ROMP
                                                                    : HPCLANG_RPL_REFERENCE_FLASHP;
        result = emit(&walk, kind, address + 5, target, 0, auxiliary);
        if (result || kind != HPCLANG_RPL_REFERENCE_ACPTR || !auxiliary)
            return result;
        /* The second ACPTR word is an executable switch function, not merely
         * a bank label. Its mapping and code semantics need independent proof. */
        return emit(&walk, HPCLANG_RPL_REFERENCE_EXECUTION, address + 10, auxiliary, 0, 0);
    }
    case 0x2614: /* integer */
    case 0x263a: /* long real */
    case 0x2660: /* long complex */
    case 0x26fe: /* minifont */
    case 0x2911: /* binary integer */
    case 0x2933: /* real */
    case 0x2955: /* extended real */
    case 0x2977: /* complex */
    case 0x299d: /* extended complex */
    case 0x29bf: /* character */
    case 0x2a2c: /* string */
    case 0x2b1e: /* graphics */
    case 0x2e48: /* global name */
    case 0x2e6d: /* local name */
        return 0;
    default:
        /* In particular, CODE and binary data may encode references not
         * described by ordinary object structure. Do not certify them empty. */
        return emit(&walk, HPCLANG_RPL_REFERENCE_OPAQUE, address + (body_prologue ? 5 : 0),
                    address + (body_prologue ? 5 : 0), span - (body_prologue ? 5 : 0), prologue);
    }
}

struct graph_traversal
{
    const struct hpclang_rpl_reference_reader *reader;
    struct hpclang_rpl_reference_graph_node *workspace;
    struct hpclang_rpl_reference_graph_node current;
    uint32_t capacity, budget, count;
    hpclang_rpl_graph_visit_fn visit;
    hpclang_rpl_graph_resolve_fn resolve;
    hpclang_rpl_graph_dependency_fn dependency;
    void *context;
    int error;
};

static int graph_schedule(struct graph_traversal *walk,
                          const struct hpclang_rpl_reference_graph_node *node)
{
    const struct hpclang_rpl_reference_node *object = &node->object;
    if (!object->limit || object->address >= 0x100000u ||
        object->limit > 0x100000u - object->address || object->body_prologue > 0xfffffu)
        return HPCLANG_RPL_SPAN_BOUNDS;
    for (uint32_t i = 0; i < walk->count; ++i) {
        const struct hpclang_rpl_reference_graph_node *old = &walk->workspace[i];
        if (old->mapping == node->mapping && old->object.address == object->address &&
            old->object.limit == object->limit &&
            old->object.body_prologue == object->body_prologue)
            return 0;
    }
    if (walk->count == walk->capacity || walk->count == walk->budget)
        return HPCLANG_RPL_SPAN_BOUNDS;
    walk->workspace[walk->count++] = *node;
    return 0;
}

static int graph_read(void *context, uint32_t address, uint8_t *value)
{
    struct graph_traversal *walk = context;
    if (walk->error ||
        !walk->reader->read_nibble(walk->reader->context, walk->current.mapping, address, value))
        return 0;
    if (*value <= 15) {
        walk->error = walk->dependency(walk->context, walk->current.mapping, address, *value);
        if (walk->error)
            return 0;
    }
    return 1;
}

static int graph_reference(void *context, const struct hpclang_rpl_reference *edge)
{
    struct graph_traversal *walk = context;
    int result = walk->visit(walk->context, &walk->current, edge);
    if (result)
        return result;
    struct hpclang_rpl_reference_graph_node target = {UINT32_MAX, {UINT32_MAX, 0, 0}};
    if (edge->kind == HPCLANG_RPL_REFERENCE_INLINE || edge->kind == HPCLANG_RPL_REFERENCE_COMPACT) {
        target = (struct hpclang_rpl_reference_graph_node){
            walk->current.mapping,
            {edge->target, edge->extent,
             edge->kind == HPCLANG_RPL_REFERENCE_COMPACT ? edge->auxiliary : 0}};
    } else {
        if (!walk->resolve)
            return HPCLANG_RPL_SPAN_UNSUPPORTED;
        result = walk->resolve(walk->context, &walk->current, edge, &target);
        if (result <= 0)
            return result;
        if (result != 1)
            return HPCLANG_RPL_SPAN_MALFORMED;
    }
    return graph_schedule(walk, &target);
}

int hpclang_rpl_reference_visit_graph(
    const struct hpclang_rpl_reference_reader *reader,
    const struct hpclang_rpl_reference_graph_node *roots, uint32_t root_count,
    struct hpclang_rpl_reference_graph_node *workspace, uint32_t capacity, uint32_t node_budget,
    hpclang_rpl_graph_visit_fn visit, hpclang_rpl_graph_resolve_fn resolve,
    hpclang_rpl_graph_dependency_fn dependency, void *context, uint32_t *visited_count)
{
    if (!reader || !reader->read_nibble || !roots || !workspace || !visit || !dependency ||
        !visited_count)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (!root_count || !capacity || !node_budget)
        return HPCLANG_RPL_SPAN_BOUNDS;
    struct graph_traversal walk = {.reader = reader,
                                   .workspace = workspace,
                                   .capacity = capacity,
                                   .budget = node_budget,
                                   .visit = visit,
                                   .resolve = resolve,
                                   .dependency = dependency,
                                   .context = context};
    for (uint32_t i = 0; i < root_count; ++i) {
        int result = graph_schedule(&walk, &roots[i]);
        if (result)
            return result;
    }
    const struct hpclang_rpl_reader observed = {graph_read, &walk};
    for (uint32_t i = 0; i < walk.count; ++i) {
        walk.current = workspace[i];
        int result = hpclang_rpl_reference_visit(
            &observed, walk.current.object.address, walk.current.object.limit,
            walk.current.object.body_prologue, graph_reference, &walk);
        if (walk.error || result)
            return walk.error ? walk.error : result;
    }
    *visited_count = walk.count;
    return 0;
}

struct nested_traversal
{
    struct hpclang_rpl_reference_node *workspace;
    uint32_t capacity, count, remaining;
    hpclang_rpl_reference_visit_fn visit;
    void *context;
};

static int nested_reference(void *context, const struct hpclang_rpl_reference *edge)
{
    struct nested_traversal *walk = context;
    int result = walk->visit(walk->context, edge);
    if (result)
        return result;
    if (edge->kind != HPCLANG_RPL_REFERENCE_INLINE && edge->kind != HPCLANG_RPL_REFERENCE_COMPACT)
        return 0;
    if (walk->count == walk->capacity || walk->count == walk->remaining)
        return HPCLANG_RPL_SPAN_BOUNDS;
    walk->workspace[walk->count++] = (struct hpclang_rpl_reference_node){
        edge->target, edge->extent,
        edge->kind == HPCLANG_RPL_REFERENCE_COMPACT ? edge->auxiliary : 0};
    return 0;
}

int hpclang_rpl_port1_home_value_overlap(const struct hpclang_rpl_reader *stock, uint32_t first,
                                         uint32_t end)
{
    if (!stock || !stock->read_nibble)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (first >= end || end > 0x40000u)
        return HPCLANG_RPL_SPAN_BOUNDS;
    uint32_t home;
    int result = hpclang_rpl_store_home_object(stock, &home);
    if (result)
        return result == HPCLANG_RPL_STORE_UNAVAILABLE ? HPCLANG_RPL_SPAN_UNAVAILABLE
                                                       : HPCLANG_RPL_SPAN_MALFORMED;
    if (home < 0x80000u)
        return HPCLANG_RPL_SPAN_BOUNDS;
    return hpclang_rpl_reference_composite_overlap(stock, home, 0x2a96u, 0x40000u + first,
                                                   0x40000u + end);
}

static int composite_range_edge(void *context, const struct hpclang_rpl_reference *edge)
{
    const uint32_t *range = context;
    switch (edge->kind) {
    case HPCLANG_RPL_REFERENCE_INLINE:
    case HPCLANG_RPL_REFERENCE_COMPACT:
        return 0;
    case HPCLANG_RPL_REFERENCE_ACPTR:
    case HPCLANG_RPL_REFERENCE_DIRECT:
    case HPCLANG_RPL_REFERENCE_EXECUTION:
    case HPCLANG_RPL_REFERENCE_ATTACHMENT:
        return edge->target >= range[0] && edge->target < range[1];
    default:
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    }
}

struct composite_range_search
{
    uint32_t range[2];
    int unresolved;
};

static int search_composite_range(void *context, const struct hpclang_rpl_reference *edge)
{
    struct composite_range_search *search = context;
    int result = composite_range_edge(search->range, edge);
    if (result == HPCLANG_RPL_SPAN_UNSUPPORTED) {
        search->unresolved = 1;
        return 0;
    }
    return result;
}

struct port_program_search
{
    const struct hpclang_rpl_reader *reader;
    struct hpclang_rpl_reference_node *workspace;
    struct composite_range_search *search;
};

static int search_library_program(void *context, enum hpclang_rpl_library_reference_kind kind,
                                  uint32_t field, uint32_t target, uint32_t limit)
{
    (void)field;
    struct port_program_search *program = context;
    uint32_t prologue;
    if (limit < 5)
        return HPCLANG_RPL_SPAN_BOUNDS;
    int result = word(program->reader, target, 5, &prologue);
    if (result)
        return result;
    /* A function link can export any RPL object. Only a program is recognized
     * as a configuration entry; other execution bodies remain unresolved. */
    if (prologue == 0x2d9du ||
        (kind == HPCLANG_RPL_LIBRARY_FUNCTION && hpclang_rpl_object_prologue_known(prologue))) {
        const struct hpclang_rpl_reference_node root = {target, limit, 0};
        result = hpclang_rpl_reference_visit_nested(program->reader, &root, program->workspace, 32,
                                                    128, search_composite_range, program->search);
        /* Stock library exports can exceed the bounded program walk. The link
         * table still locates the next export independently of this body. */
        if (result != HPCLANG_RPL_SPAN_UNSUPPORTED &&
            !(kind == HPCLANG_RPL_LIBRARY_FUNCTION && result == HPCLANG_RPL_SPAN_BOUNDS))
            return result;
    }
    program->search->unresolved = 1;
    return 0;
}

static int search_stack_library(void *context, enum hpclang_rpl_library_reference_kind kind,
                                uint32_t field, uint32_t target, uint32_t limit)
{
    struct port_program_search *program = context;
    const uint32_t *range = program->search->range;
    if (target >= range[0] && target < range[1])
        return 1;
    if (kind == HPCLANG_RPL_LIBRARY_CONFIG || kind == HPCLANG_RPL_LIBRARY_FUNCTION)
        return search_library_program(context, kind, field, target, limit);
    /* The library visitor enumerates links independently. Hash and message
     * table contents have not been classified by this scan. */
    if (kind != HPCLANG_RPL_LIBRARY_LINKS)
        program->search->unresolved = 1;
    return 0;
}

int hpclang_rpl_reference_composite_overlap(const struct hpclang_rpl_reader *reader,
                                            uint32_t address, uint32_t prologue, uint32_t first,
                                            uint32_t end)
{
    switch (prologue) {
    case 0x29e8: /* array */
    case 0x2a0a: /* linked array */
    case 0x2a96: /* directory */
    case 0x2afc: /* tagged object */
    case 0x2b62: /* backup */
    case 0x2b40: /* library */
    case 0x2e92: /* ROMPTR */
    case 0x26ac: /* FLASHPTR */
    case 0x2a4e: /* binary data */
    case 0x2b88: /* extension data */
    case 0x2bcc: /* extension data */
    case 0x2dcc: /* CODE */
        break;
    default:
        if (!hpclang_rpl_sequence_prologue(prologue))
            return 0;
    }
    if (address >= 0x100000u || first >= end || end > 0x100000u)
        return HPCLANG_RPL_SPAN_MALFORMED;
    struct hpclang_rpl_reference_node work[32];
    const struct hpclang_rpl_reference_node root = {address, 0x100000u - address, 0};
    struct composite_range_search search = {{first, end}, 0};
    int result;
    if (prologue == 0x2b40u) {
        struct port_program_search program = {reader, work, &search};
        result =
            hpclang_rpl_library_visit(reader, address, root.limit, search_stack_library, &program);
    } else {
        result = hpclang_rpl_reference_visit_nested(reader, &root, work, 32, 128,
                                                    search_composite_range, &search);
    }
    if (!result && search.unresolved)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    return result;
}

static int port_chain_overlap(const struct hpclang_rpl_reader *reader,
                              struct hpclang_rpl_port_cursor cursor, int flash, uint32_t first,
                              uint32_t end, uint32_t skip)
{
    if (!reader || !reader->read_nibble)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (first >= end || end > 0x100000u)
        return HPCLANG_RPL_SPAN_BOUNDS;
    int result;
    struct hpclang_rpl_port_entry entry;
    struct hpclang_rpl_reference_node workspace[32];
    struct composite_range_search search = {{first, end}, 0};
    int hit = 0;
    while ((result = flash ? hpclang_rpl_flash_next(reader, &cursor, &entry)
                           : hpclang_rpl_port_next(reader, &cursor, &entry)) > 0) {
        if (entry.address == skip)
            continue;
        int overlap = 0;
        if (entry.prologue == 0x2b62u) {
            const struct hpclang_rpl_reference_node root = {entry.value_address, entry.value_span,
                                                            0};
            overlap = hpclang_rpl_reference_visit_nested(reader, &root, workspace, 32, 128,
                                                         search_composite_range, &search);
        } else if (entry.prologue == 0x2b40u) {
            struct port_program_search program = {reader, workspace, &search};
            overlap = hpclang_rpl_library_visit_programs(reader, &entry, search_library_program,
                                                         &program);
        }
        /* A validated record extent lets us continue past an unknown payload. */
        if (overlap == HPCLANG_RPL_SPAN_UNSUPPORTED)
            search.unresolved = 1;
        else if (overlap < 0)
            return overlap;
        else
            hit |= overlap;
    }
    if (result < 0)
        return result;
    if (!hit && search.unresolved)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    return hit;
}

int hpclang_rpl_port0_record_overlap(const struct hpclang_rpl_reader *reader, uint32_t first,
                                     uint32_t end)
{
    if (!reader || !reader->read_nibble)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (first >= end || end > 0x100000u)
        return HPCLANG_RPL_SPAN_BOUNDS;
    uint32_t start;
    int result = word(reader, 0x80716u, 5, &start);
    if (result)
        return result;
    if (start < 0x80000u || start > 0xffffbu)
        return HPCLANG_RPL_SPAN_BOUNDS;
    return port_chain_overlap(reader, (struct hpclang_rpl_port_cursor){start, 0x100000u, 0}, 0,
                              first, end, UINT32_MAX);
}

int hpclang_rpl_banked_backup_read(void *context, uint32_t address, uint8_t *value)
{
    const struct hpclang_rpl_banked_backup_view *view = context;
    /* Directory cursors validate USEROB and its DORRP prologue. Supply an
     * empty HOME identity outside the backup; every directory stored in a backup
     * is a subdirectory. Neither metadata field aliases the bank window. */
    if (address < 5u) {
        *value = (0x2a96u >> (4u * address)) & 15u;
        return 1;
    }
    if (address >= 0x80711u && address < 0x80716u) {
        *value = 0;
        return 1;
    }
    if (address < view->native || address - view->native >= view->span)
        return 0;
    return view->reader->read_nibble(view->reader->context, view->source + (address - view->native),
                                     value);
}

int hpclang_rpl_port1_record_overlap(const struct hpclang_rpl_reader *reader, uint32_t first,
                                     uint32_t end)
{
    struct hpclang_rpl_banked_backup_view view = {reader, 0x40000u, 0, 0x40000u};
    const struct hpclang_rpl_reader bank = {hpclang_rpl_banked_backup_read, &view};
    return port_chain_overlap(&bank, (struct hpclang_rpl_port_cursor){0x40000u, 0x80000u, 0}, 0,
                              0x40000u + first, 0x40000u + end, 0x40000u + first);
}

int hpclang_rpl_flash_record_overlap(const struct hpclang_rpl_reader *reader, uint32_t first,
                                     uint32_t end)
{
    if (!reader || !reader->read_nibble)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    const uint32_t start = 0x20au, limit = 0x40000u;
    struct hpclang_rpl_banked_backup_view view = {reader, start, start, limit - start};
    const struct hpclang_rpl_reader bank = {hpclang_rpl_banked_backup_read, &view};
    return port_chain_overlap(&bank, (struct hpclang_rpl_port_cursor){start, limit, 0}, 1, first,
                              end, UINT32_MAX);
}

static int visit_nested_root(const struct hpclang_rpl_reader *reader,
                             const struct hpclang_rpl_reference_node *root,
                             struct nested_traversal *walk)
{
    if (!walk->remaining)
        return HPCLANG_RPL_SPAN_BOUNDS;
    walk->count = 1;
    walk->workspace[0] = *root;
    while (walk->count) {
        struct hpclang_rpl_reference_node node = walk->workspace[--walk->count];
        --walk->remaining;
        int result = hpclang_rpl_reference_visit(reader, node.address, node.limit,
                                                 node.body_prologue, nested_reference, walk);
        if (result)
            return result;
    }
    return 0;
}

int hpclang_rpl_reference_visit_nested(const struct hpclang_rpl_reader *reader,
                                       const struct hpclang_rpl_reference_node *root,
                                       struct hpclang_rpl_reference_node *workspace,
                                       uint32_t capacity, uint32_t node_budget,
                                       hpclang_rpl_reference_visit_fn visit, void *context)
{
    if (!reader || !reader->read_nibble || !visit || !root || !workspace)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (!capacity || !node_budget)
        return HPCLANG_RPL_SPAN_BOUNDS;
    struct nested_traversal walk = {workspace, capacity, 0, node_budget, visit, context};
    return visit_nested_root(reader, root, &walk);
}

struct guarded_reference_scan
{
    const struct hpclang_rpl_reader *reader;
    hpclang_rpl_reference_dependency_fn dependency;
    void *context;
    int error;
};

static int guarded_reference_read(void *context, uint32_t address, uint8_t *value)
{
    struct guarded_reference_scan *scan = context;
    if (scan->error || !scan->reader->read_nibble(scan->reader->context, address, value))
        return 0;
    if (*value <= 15) {
        scan->error = scan->dependency(scan->context, address, *value);
        if (scan->error)
            return 0;
    }
    return 1;
}

int hpclang_rpl_reference_visit_guarded_nested(const struct hpclang_rpl_reader *reader,
                                               const struct hpclang_rpl_reference_node *root,
                                               struct hpclang_rpl_reference_node *workspace,
                                               uint32_t capacity, uint32_t node_budget,
                                               hpclang_rpl_reference_visit_fn visit,
                                               hpclang_rpl_reference_dependency_fn dependency,
                                               void *context)
{
    if (!reader || !reader->read_nibble || !dependency)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    struct guarded_reference_scan scan = {reader, dependency, context, 0};
    const struct hpclang_rpl_reader observed = {guarded_reference_read, &scan};
    int result = hpclang_rpl_reference_visit_nested(&observed, root, workspace, capacity,
                                                    node_budget, visit, context);
    return scan.error ? scan.error : result;
}

static int visit_object_sequence(const struct hpclang_rpl_reader *reader, uint32_t first,
                                 uint32_t length, struct nested_traversal *walk)
{
    while (length) {
        if (!walk->remaining)
            return HPCLANG_RPL_SPAN_BOUNDS;
        uint32_t span;
        int result = hpclang_rpl_object_span(reader, first, length, &span);
        if (!result) {
            if (!span || span > length)
                return HPCLANG_RPL_SPAN_BOUNDS;
            const struct hpclang_rpl_reference_node root = {first, span, 0};
            result = visit_nested_root(reader, &root, walk);
        }
        if (result)
            return result;
        first += span;
        length -= span;
    }
    return 0;
}

int hpclang_rpl_reference_payload_overlap(const struct hpclang_rpl_reader *reader, uint32_t address,
                                          uint32_t length, uint32_t first, uint32_t end)
{
    if (!reader || !reader->read_nibble)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (address >= 0x100000u || length > 0x100000u - address || first >= end || end > 0x100000u)
        return HPCLANG_RPL_SPAN_BOUNDS;
    struct hpclang_rpl_reference_node workspace[32];
    struct composite_range_search search = {{first, end}, 0};
    struct nested_traversal walk = {workspace, 32, 0, 128, search_composite_range, &search};
    int result = visit_object_sequence(reader, address, length, &walk);
    return !result && search.unresolved ? HPCLANG_RPL_SPAN_UNSUPPORTED : result;
}

int hpclang_rpl_reference_visit_guarded_objects(const struct hpclang_rpl_reader *reader,
                                                uint32_t first, uint32_t length,
                                                struct hpclang_rpl_reference_node *workspace,
                                                uint32_t capacity, uint32_t node_budget,
                                                hpclang_rpl_reference_visit_fn visit,
                                                hpclang_rpl_reference_dependency_fn dependency,
                                                void *context)
{
    if (!reader || !reader->read_nibble || !visit || !dependency || !workspace)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (first >= 0x100000u || length > 0x100000u - first || !capacity)
        return HPCLANG_RPL_SPAN_BOUNDS;
    struct guarded_reference_scan scan = {reader, dependency, context, 0};
    const struct hpclang_rpl_reader observed = {guarded_reference_read, &scan};
    struct nested_traversal walk = {workspace, capacity, 0, node_budget, visit, context};
    int result = visit_object_sequence(&observed, first, length, &walk);
    return scan.error ? scan.error : result;
}

int hpclang_rpl_dispatch_reference_visit_guarded(
    const struct hpclang_rpl_reader *reader, uint32_t address, uint32_t limit,
    const struct hpclang_rpl_dispatch_descriptor *descriptor, hpclang_rpl_reference_visit_fn visit,
    hpclang_rpl_reference_dependency_fn dependency, void *context)
{
    if (!reader || !reader->read_nibble || !dependency)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    struct guarded_reference_scan scan = {reader, dependency, context, 0};
    const struct hpclang_rpl_reader observed = {guarded_reference_read, &scan};
    int result =
        hpclang_rpl_dispatch_reference_visit(&observed, address, limit, descriptor, visit, context);
    return scan.error ? scan.error : result;
}

int hpclang_rpl_dispatch_reference_visit_identified(
    const struct hpclang_rpl_reader *reader, uint32_t address, uint32_t limit,
    const struct hpclang_rpl_dispatch_descriptor *descriptor,
    const struct hpclang_rpl_dispatch_identity_range *ranges, uint32_t range_count,
    hpclang_rpl_reference_visit_fn visit, hpclang_rpl_reference_dependency_fn dependency,
    void *context)
{
    if (!reader || !reader->read_nibble || !descriptor || !ranges || !range_count || !visit ||
        !dependency)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    int contains_entry = 0;
    for (uint32_t i = 0; i < range_count; ++i) {
        const struct hpclang_rpl_dispatch_identity_range *range = &ranges[i];
        if (!range->nibbles)
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        if (!range->length || range->address >= 0x100000u ||
            range->length > 0x100000u - range->address)
            return HPCLANG_RPL_SPAN_BOUNDS;
        if (descriptor->dispatch >= range->address &&
            descriptor->dispatch - range->address < range->length)
            contains_entry = 1;
        for (uint32_t j = 0; j < range->length; ++j)
            if (range->nibbles[j] > 15u)
                return HPCLANG_RPL_SPAN_MALFORMED;
    }
    if (!contains_entry)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    for (uint32_t i = 0; i < range_count; ++i) {
        const struct hpclang_rpl_dispatch_identity_range *range = &ranges[i];
        for (uint32_t j = 0; j < range->length; ++j) {
            uint8_t value;
            if (!reader->read_nibble(reader->context, range->address + j, &value))
                return HPCLANG_RPL_SPAN_UNAVAILABLE;
            if (value > 15u)
                return HPCLANG_RPL_SPAN_MALFORMED;
            if (value != range->nibbles[j])
                return HPCLANG_RPL_SPAN_UNSUPPORTED;
            int result = dependency(context, range->address + j, value);
            if (result)
                return result;
        }
    }
    return hpclang_rpl_dispatch_reference_visit_guarded(reader, address, limit, descriptor, visit,
                                                        dependency, context);
}

struct catalog_plan_state
{
    const struct hpclang_rpl_catalog_move *move;
    hpclang_rpl_catalog_mapping_fn resolve;
    void *context;
    struct hpclang_rpl_catalog_reference_plan *plan;
    uint32_t count, visited;
    hpclang_rpl_catalog_location_fn locate;
    int32_t catalog_offset;
};

static int catalog_plan_visit(void *context, uint32_t record, uint32_t number,
                              const struct hpclang_rpl_library_binding *binding)
{
    struct catalog_plan_state *state = context;
    if (state->visited >= state->count)
        return HPCLANG_RPL_SPAN_MALFORMED;
    struct hpclang_rpl_catalog_locations locations = {0};
    int result = state->locate ? state->locate(state->context, binding, &locations)
                               : state->resolve(state->context, binding, &locations.mappings);
    if (result)
        return result;
    const struct hpclang_rpl_catalog_move *move = state->move;
    const struct hpclang_rpl_reference edge = {HPCLANG_RPL_REFERENCE_DIRECT, record + 3,
                                               binding->address, 0, 0};
    const struct hpclang_rpl_reference_mappings maps = {
        move->catalog_mapping, locations.mappings.payload, move->moving_mapping};
    struct hpclang_rpl_reference_patch patch;
    result = hpclang_rpl_reference_plan_offset_shift(&edge, &maps, state->catalog_offset,
                                                     locations.payload_offset, move->first,
                                                     move->end, move->delta, &patch);
    if (result < 0)
        return result;
    uint32_t index = 2 * state->visited;
    state->plan->edits[index] =
        (struct hpclang_rpl_reference_edit){move->catalog_mapping, record + 3, binding->address,
                                            result ? patch.value : binding->address, 5};
    uint32_t bank_switch = binding->bank_switch;
    if (bank_switch) {
        const struct hpclang_rpl_reference switch_edge = {HPCLANG_RPL_REFERENCE_EXECUTION,
                                                          record + 8, bank_switch, 0, 0};
        const struct hpclang_rpl_reference_mappings switch_maps = {
            move->catalog_mapping, locations.mappings.bank_switch, move->moving_mapping};
        result =
            plan_execution_shift(&switch_edge, &switch_maps, move->first, move->end, move->delta,
                                 state->catalog_offset, locations.bank_switch_offset, &patch);
        if (result < 0)
            return result;
        if (result == 1)
            bank_switch = patch.value;
    }
    state->plan->edits[index + 1] = (struct hpclang_rpl_reference_edit){
        move->catalog_mapping, record + 8, binding->bank_switch, bank_switch, 5};
    state->plan->guards[index + 1] =
        (struct hpclang_rpl_reference_guard){move->catalog_mapping, record, number, 3};
    state->plan->guards[index + 2] =
        (struct hpclang_rpl_reference_guard){move->catalog_mapping, record + 13, binding->flags, 3};
    ++state->visited;
    return 0;
}

static int catalog_plan_relocation(const struct hpclang_rpl_reader *reader, uint32_t address,
                                   uint32_t limit, const struct hpclang_rpl_catalog_move *move,
                                   hpclang_rpl_catalog_mapping_fn resolve, void *context,
                                   struct hpclang_rpl_catalog_reference_plan *plan,
                                   hpclang_rpl_catalog_location_fn locate, int32_t catalog_offset)
{
    if (!plan)
        return HPCLANG_RPL_SPAN_MALFORMED;
    plan->edit_count = plan->guard_count = 0;
    if (!reader || !reader->read_nibble)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (!move || move->first >= move->end || move->end > 0x100000u ||
        (int64_t)move->first + move->delta < 0 || (int64_t)move->end + move->delta > 0x100000)
        return HPCLANG_RPL_SPAN_MALFORMED;
    if (address >= 0x100000u || limit < 3 || limit > 0x100000u - address)
        return HPCLANG_RPL_SPAN_BOUNDS;
    uint32_t count;
    int result = word(reader, address, 3, &count);
    if (result)
        return result;
    if (count > (limit - 3) / 16 || plan->edit_capacity < 2 * count ||
        plan->guard_capacity < 1 + 2 * count)
        return HPCLANG_RPL_SPAN_BOUNDS;
    if (!plan->guards || (count && (!plan->edits || (!resolve && !locate))))
        return HPCLANG_RPL_SPAN_MALFORMED;
    struct catalog_plan_state state = {move,  resolve, context, plan,
                                       count, 0,       locate,  catalog_offset};
    plan->guards[0] =
        (struct hpclang_rpl_reference_guard){move->catalog_mapping, address, count, 3};
    result = hpclang_rpl_catalog_visit(reader, address, limit, catalog_plan_visit, &state);
    if (result)
        return result;
    if (state.visited != count)
        return HPCLANG_RPL_SPAN_MALFORMED;
    plan->edit_count = 2 * count;
    plan->guard_count = 1 + 2 * count;
    return 0;
}

int hpclang_rpl_catalog_plan_relocation(const struct hpclang_rpl_reader *reader, uint32_t address,
                                        uint32_t limit, const struct hpclang_rpl_catalog_move *move,
                                        hpclang_rpl_catalog_mapping_fn resolve, void *context,
                                        struct hpclang_rpl_catalog_reference_plan *plan)
{
    return catalog_plan_relocation(reader, address, limit, move, resolve, context, plan, NULL, 0);
}

int hpclang_rpl_catalog_plan_relocation_offsets(const struct hpclang_rpl_reader *reader,
                                                uint32_t address, uint32_t limit,
                                                const struct hpclang_rpl_catalog_move *move,
                                                int32_t catalog_offset,
                                                hpclang_rpl_catalog_location_fn resolve,
                                                void *context,
                                                struct hpclang_rpl_catalog_reference_plan *plan)
{
    return catalog_plan_relocation(reader, address, limit, move, NULL, context, plan, resolve,
                                   catalog_offset);
}
