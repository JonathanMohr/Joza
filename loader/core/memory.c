#include <memory.h>

#include <base.h>

// TODO: Maybe actually make it dynamically

#define BIG_BUFFER_MAX 16384
#define SMALL_BUFFER_MAX 511

#define BIG_BUFFER_STEP 512
#define SMALL_BUFFER_STEP 16

static uint8_t big_buffer[16384] __attribute__((aligned(16)));
static uint8_t small_buffer[4096] __attribute__((aligned(16)));

static uint32_t big_buffer_map[sizeof(big_buffer) / BIG_BUFFER_STEP / 16] = {0};
static uint32_t small_buffer_map[sizeof(small_buffer) / SMALL_BUFFER_STEP / 16] = {0};

static uintptr_t find_space_in_buffer(uintptr_t buffer_base, size_t buffer_step, uint32_t* buffer_map, size_t map_entries, size_t needed)
{
    size_t i;
    size_t current_run = 0;
    for (i = 0; i < map_entries; i++)
    {
        const uint32_t map_value = buffer_map[i / 16];
        const uint32_t map_mask = (uint32_t)0x03 << ((i % 16) * 2);
        const uint32_t map_entry = map_value & map_mask;

        if (map_entry == 0)
            current_run++;
        else
            current_run = 0;

        if (current_run >= needed)
            break;
    }

    if (current_run < needed)
        return 0;

    size_t start = i + 1 - current_run;
    for (i = 0; i < needed; i++)
    {
        const size_t index = start + i;

        uint32_t* map_value = &buffer_map[index / 16];
        const uint32_t map_bmask = (uint32_t)0x01 << ((index % 16) * 2);
        const uint32_t map_mask = (uint32_t)0x03 << ((index % 16) * 2);

        *map_value &= ~map_mask;
        
        if (i + 1 < needed)
            *map_value |= map_mask;
        else
            *map_value |= map_bmask;
    }

    return buffer_base + start * buffer_step;
}

void* malloc(size_t size)
{
    if (size == 0)
        return NULL;
    if (size <= SMALL_BUFFER_MAX)
        return (void*)find_space_in_buffer((uintptr_t)small_buffer, SMALL_BUFFER_STEP, small_buffer_map, sizeof(small_buffer) / SMALL_BUFFER_STEP, (size + SMALL_BUFFER_STEP - 1) / SMALL_BUFFER_STEP);
    if (size <= BIG_BUFFER_MAX)
        return (void*)find_space_in_buffer((uintptr_t)big_buffer, BIG_BUFFER_STEP, big_buffer_map, sizeof(big_buffer) / BIG_BUFFER_STEP, (size + BIG_BUFFER_STEP - 1) / BIG_BUFFER_STEP);
    return NULL;
}

static void release(uint32_t* map, size_t index)
{
    while (1)
    {
        uint32_t* map_value = &map[index / 16];
        const uint32_t map_shift = (index % 16) * 2;
        const uint32_t map_entry = (*map_value >> map_shift) & 3;
        *map_value &= ~((uint32_t)3 << map_shift);
        if (map_entry != 3) break;
        index++;
    }
}

#define is_in(ptr, buffer, size) ((uintptr_t)ptr >= (uintptr_t)buffer && (uintptr_t)ptr < (uintptr_t)buffer + size)
#define get_index(ptr, buffer, step) (((uintptr_t)ptr - (uintptr_t)buffer) / step)
void free(void* ptr)
{
    if (is_in(ptr, small_buffer, sizeof(small_buffer)))
        release(small_buffer_map, get_index(ptr, small_buffer, SMALL_BUFFER_STEP));
    else if (is_in(ptr, big_buffer, sizeof(big_buffer)))
        release(big_buffer_map, get_index(ptr, big_buffer, BIG_BUFFER_STEP));
}
