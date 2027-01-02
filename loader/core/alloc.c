#include <alloc.h>

#include <base.h>
#include <memory.h>


#define ALIGNMENT 16 // TODO
#define ALIGN_UP(value, alignment) (((value) + (alignment) - 1) / (alignment) * (alignment))


#define CLASS_ENTRIES ((size_t)32)


typedef struct Arena
{
    struct Arena* next;
    size_t pages;
    size_t entries;
    size_t used;
    uint8_t* data;
    uint32_t map[];
} Arena;

typedef struct Class
{
    const size_t step;
    Arena* firstArena;
} Class;

typedef struct Large
{
    struct Large* next;
    size_t pages;
} Large;

#define LARGE_DATA_OFFSET ALIGN_UP(sizeof(Large), ALIGNMENT)

#define SMALL_MAX (CLASS_ENTRIES * ALIGNMENT)
static Class Class_Small = { ALIGNMENT, NULL };
#define BIG_MAX (CLASS_ENTRIES * SMALL_MAX)
static Class Class_Big = { SMALL_MAX, NULL };

static Large* larges;


static void* pages_allocate(size_t pages)
{
    return (void*)(uintptr_t)Memory_AllocatePages(pages, PAGE_SIZE, MEMORYMAP_BOOTLOADER);
}

static void pages_free(void* ptr, size_t pages)
{
    Memory_FreePages((uintptr_t)ptr, pages);
}


static Arena* arena_create(size_t step)
{
    size_t pages = 0;
    size_t map_words;
    size_t data_offset;
    size_t entries;

    do
    {
        pages++;
        const size_t bytes = pages * PAGE_SIZE;
        map_words = (bytes / step + 15) / 16;
        data_offset = ALIGN_UP(sizeof(Arena) + map_words * sizeof(uint32_t), ALIGNMENT);
        entries = (bytes > data_offset) ? (bytes - data_offset) / step : 0;
    } while (entries < CLASS_ENTRIES);

    Arena* arena = pages_allocate(pages);
    if (!arena)
        return NULL;

    arena->next = NULL;
    arena->pages = pages;
    arena->entries = entries;
    arena->used = 0;
    arena->data = (uint8_t*)arena + data_offset;
    memset(arena->map, 0, map_words * sizeof(uint32_t));

    return arena;
}

static void* arena_allocate(Arena* arena, size_t step, size_t needed)
{
    if (arena->entries - arena->used < needed)
        return NULL;

    size_t run = 0;
    for (size_t i = 0; i < arena->entries; i++)
    {
        const uint32_t entry = (arena->map[i / 16] >> ((i % 16) * 2)) & 3;
        run = entry ? 0 : (run + 1);
        if (run < needed)
            continue;

        const size_t start = i + 1 - needed;
        for (size_t j = start; j <= i; j++)
            arena->map[j / 16] |= (uint32_t)(j < i ? 3 : 1) << ((j % 16) * 2);

        arena->used += needed;
        return arena->data + start * step;
    }

    return NULL;
}

static void arena_release(Arena* arena, size_t index)
{
    uint32_t entry;
    do
    {
        const uint32_t shift = (index % 16) * 2;
        entry = (arena->map[index / 16] >> shift) & 3;
        if (!entry)
            return;

        arena->map[index / 16] &= ~((uint32_t)3 << shift);
        arena->used--;
        index++;
    } while (entry == 3);
}


static void* class_allocate(Class* class, size_t size)
{
    const size_t needed = (size + class->step - 1) / class->step;

    for (Arena* arena = class->firstArena; arena; arena = arena->next)
    {
        void* ptr = arena_allocate(arena, class->step, needed);
        if (ptr)
            return ptr;
    }

    Arena* arena = arena_create(class->step);
    if (!arena)
        return NULL;

    arena->next = class->firstArena;
    class->firstArena = arena;

    return arena_allocate(arena, class->step, needed);
}

static bool class_free(Class* class, uintptr_t address)
{
    for (Arena** link = &class->firstArena; *link; link = &(*link)->next)
    {
        Arena* arena = *link;
        const uintptr_t data = (uintptr_t)arena->data;
        if (address < data || address >= data + arena->entries * class->step)
            continue;

        arena_release(arena, (address - data) / class->step);

        if (arena->used == 0 && (link != &class->firstArena || arena->next))
        {
            *link = arena->next;
            pages_free(arena, arena->pages);
        }

        return true;
    }

    return false;
}


static void* large_allocate(size_t size)
{
    if (size > SIZE_MAX - LARGE_DATA_OFFSET - (PAGE_SIZE - 1))
        return NULL;

    const size_t pages = (size + LARGE_DATA_OFFSET + PAGE_SIZE - 1) / PAGE_SIZE;
    Large* large = pages_allocate(pages);
    if (!large)
        return NULL;

    large->next = larges;
    large->pages = pages;
    larges = large;

    return (uint8_t*)large + LARGE_DATA_OFFSET;
}

static void large_free(uintptr_t address)
{
    for (Large** link = &larges; *link; link = &(*link)->next)
    {
        Large* large = *link;
        if ((uintptr_t)large + LARGE_DATA_OFFSET != address)
            continue;

        *link = large->next;
        pages_free(large, large->pages);
        return;
    }
}


void* malloc(size_t size)
{
    if (size == 0)
        return NULL;
    if (size <= SMALL_MAX)
        return class_allocate(&Class_Small, size);
    if (size <= BIG_MAX)
        return class_allocate(&Class_Big, size);
    return large_allocate(size);
}

void free(void* ptr)
{
    const uintptr_t address = (uintptr_t)ptr;
    if (!ptr)
        return;
    if (class_free(&Class_Small, address))
        return;
    if (class_free(&Class_Big, address))
        return;
    large_free(address);
}
