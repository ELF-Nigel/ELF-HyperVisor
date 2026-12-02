#pragma once

#ifndef HV_ENABLE_DEV_MAPPING
#define HV_ENABLE_DEV_MAPPING 0
#endif

#if HV_ENABLE_DEV_MAPPING
#include <stdint.h>
#include <stddef.h>

#define HV_DEV_MAP_CAPACITY 16u
#define HV_DEV_MAP_READ 1u
#define HV_DEV_MAP_WRITE 2u

enum {
    HV_DEV_MAP_OK = 0,
    HV_DEV_MAP_INVALID,
    HV_DEV_MAP_OVERLAP,
    HV_DEV_MAP_FULL,
    HV_DEV_MAP_NOT_FOUND,
    HV_DEV_MAP_ACCESS_DENIED
};

typedef struct hv_dev_region_t {
    uint64_t base;
    size_t size;
    uint8_t* backing;
    uint32_t permissions;
} hv_dev_region_t;

typedef struct hv_dev_map_t {
    uint32_t count;
    hv_dev_region_t regions[HV_DEV_MAP_CAPACITY];
} hv_dev_map_t;

// single-owner test map; backing buffers remain owned by the caller.
void hv_dev_map_init(hv_dev_map_t* map);
int hv_dev_map_register(hv_dev_map_t* map, uint64_t base, void* backing, size_t size, uint32_t permissions);
int hv_dev_map_remove(hv_dev_map_t* map, uint64_t base);
int hv_dev_map_read(const hv_dev_map_t* map, uint64_t address, void* out, size_t size);
int hv_dev_map_write(const hv_dev_map_t* map, uint64_t address, const void* data, size_t size);
#endif
