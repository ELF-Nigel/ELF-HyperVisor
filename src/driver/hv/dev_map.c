#include "public/hv_dev_map.h"
#if HV_ENABLE_DEV_MAPPING
#include <string.h>

void hv_dev_map_init(hv_dev_map_t* map) {
    if (map) memset(map, 0, sizeof(*map));
}

int hv_dev_map_register(hv_dev_map_t* map, uint64_t base, void* backing, size_t size, uint32_t permissions) {
    uint32_t i;
    if (!map || map->count > HV_DEV_MAP_CAPACITY || !backing || !size ||
        size > UINT64_MAX - base || !permissions || (permissions & ~3u)) return HV_DEV_MAP_INVALID;
    for (i = 0; i < map->count; ++i) {
        const hv_dev_region_t* region = &map->regions[i];
        if (base < region->base + region->size && region->base < base + size) return HV_DEV_MAP_OVERLAP;
    }
    if (map->count == HV_DEV_MAP_CAPACITY) return HV_DEV_MAP_FULL;
    map->regions[map->count].base = base;
    map->regions[map->count].size = size;
    map->regions[map->count].backing = (uint8_t*)backing;
    map->regions[map->count].permissions = permissions;
    ++map->count;
    return HV_DEV_MAP_OK;
}

int hv_dev_map_remove(hv_dev_map_t* map, uint64_t base) {
    uint32_t i;
    if (!map || map->count > HV_DEV_MAP_CAPACITY) return HV_DEV_MAP_INVALID;
    for (i = 0; i < map->count; ++i) {
        if (map->regions[i].base == base) {
            memmove(&map->regions[i], &map->regions[i + 1], (map->count - i - 1) * sizeof(map->regions[0]));
            memset(&map->regions[--map->count], 0, sizeof(map->regions[0]));
            return HV_DEV_MAP_OK;
        }
    }
    return HV_DEV_MAP_NOT_FOUND;
}

static int hv_dev_map_copy(const hv_dev_map_t* map, uint64_t address, void* buffer, size_t size, int write) {
    uint32_t i;
    if (!map || map->count > HV_DEV_MAP_CAPACITY || !buffer || !size || size > UINT64_MAX - address)
        return HV_DEV_MAP_INVALID;
    for (i = 0; i < map->count; ++i) {
        const hv_dev_region_t* region = &map->regions[i];
        uint64_t offset;
        if (address < region->base) continue;
        offset = address - region->base;
        if (offset >= region->size || size > region->size - (size_t)offset) continue;
        if (!(region->permissions & (write ? HV_DEV_MAP_WRITE : HV_DEV_MAP_READ))) return HV_DEV_MAP_ACCESS_DENIED;
        if (write) memmove(region->backing + (size_t)offset, buffer, size);
        else memmove(buffer, region->backing + (size_t)offset, size);
        return HV_DEV_MAP_OK;
    }
    return HV_DEV_MAP_NOT_FOUND;
}

int hv_dev_map_read(const hv_dev_map_t* map, uint64_t address, void* out, size_t size) {
    return hv_dev_map_copy(map, address, out, size, 0);
}

int hv_dev_map_write(const hv_dev_map_t* map, uint64_t address, const void* data, size_t size) {
    return hv_dev_map_copy(map, address, (void*)data, size, 1);
}
#endif
