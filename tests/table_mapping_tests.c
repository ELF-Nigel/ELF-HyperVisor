#include <stdio.h>
#include <string.h>
#include "public/hv_table_snapshot.h"
#include "public/hv_dev_map.h"

#define CHECK(condition) do { if (!(condition)) { \
    printf("failed at line %d: %s\n", __LINE__, #condition); return 1; } } while (0)

static int test_tables(void) {
    hv_io_entry_t io[HV_IO_TABLE_CAPACITY];
    hv_cpuid_entry_t cpuid[HV_CPUID_TABLE_CAPACITY];
    hv_table_snapshot_t snapshot, before;
    uint32_t i;
    CHECK(sizeof(hv_io_entry_t) == 6 && sizeof(hv_cpuid_entry_t) == 12 && sizeof(snapshot) == 3088);
    memset(io, 0xcc, sizeof(io));
    memset(cpuid, 0xcc, sizeof(cpuid));
    for (i = 0; i < HV_IO_TABLE_CAPACITY; ++i) {
        io[i].port = (uint16_t)i; io[i].read = 1; io[i].write = 0; io[i].enabled = 1;
    }
    for (i = 0; i < HV_CPUID_TABLE_CAPACITY; ++i) {
        cpuid[i].leaf = i; cpuid[i].subleaf = i + 1; cpuid[i].enabled = 1;
    }
    CHECK(hv_table_snapshot_export(&snapshot, sizeof(snapshot), io, HV_IO_TABLE_CAPACITY, cpuid, HV_CPUID_TABLE_CAPACITY) == HV_TABLE_OK);
    CHECK(snapshot.version == 1 && snapshot.size == sizeof(snapshot));
    CHECK(snapshot.io_count == 256 && snapshot.cpuid_count == 128);
    for (i = 0; i < 256; ++i) CHECK(snapshot.io[i].port == i && snapshot.io[i].reserved == 0);
    for (i = 0; i < 128; ++i) CHECK(snapshot.cpuid[i].leaf == i && snapshot.cpuid[i].subleaf == i + 1 &&
        !snapshot.cpuid[i].reserved[0] && !snapshot.cpuid[i].reserved[1] && !snapshot.cpuid[i].reserved[2]);
    before = snapshot;
    CHECK(hv_table_snapshot_export(&snapshot, sizeof(snapshot) - 1, io, 1, cpuid, 1) == HV_TABLE_BUFFER_TOO_SMALL);
    CHECK(memcmp(&snapshot, &before, sizeof(snapshot)) == 0);
    CHECK(hv_table_snapshot_export(&snapshot, sizeof(snapshot), io, 257, cpuid, 1) == HV_TABLE_INVALID);
    CHECK(hv_table_snapshot_export(&snapshot, sizeof(snapshot), NULL, 1, cpuid, 1) == HV_TABLE_INVALID);
    io[0].enabled = 2;
    CHECK(hv_table_snapshot_export(&snapshot, sizeof(snapshot), io, 1, cpuid, 1) == HV_TABLE_INVALID);
    CHECK(memcmp(&snapshot, &before, sizeof(snapshot)) == 0);
    CHECK(hv_table_snapshot_export(&snapshot, sizeof(snapshot), NULL, 0, NULL, 0) == HV_TABLE_OK);
    CHECK(snapshot.io_count == 0 && snapshot.cpuid_count == 0 && snapshot.io[255].port == 0 && snapshot.cpuid[127].subleaf == 0);
    CHECK(hv_table_snapshot_export(NULL, sizeof(snapshot), NULL, 0, NULL, 0) == HV_TABLE_INVALID);
    return 0;
}

static int test_mapping(void) {
    hv_dev_map_t map;
    unsigned char backing[32] = {0}, out[8], input[4] = {1,2,3,4};
    uint32_t i;
    hv_dev_map_init(&map);
    CHECK(hv_dev_map_register(&map, 0, backing, 16, 3) == HV_DEV_MAP_OK);
    CHECK(hv_dev_map_register(&map, 16, backing + 16, 16, HV_DEV_MAP_READ) == HV_DEV_MAP_OK);
    CHECK(hv_dev_map_register(&map, 15, backing, 1, 3) == HV_DEV_MAP_OVERLAP);
    CHECK(hv_dev_map_register(&map, UINT64_MAX, backing, 1, 3) == HV_DEV_MAP_INVALID);
    CHECK(hv_dev_map_register(&map, 64, backing, 1, 4) == HV_DEV_MAP_INVALID);
    CHECK(hv_dev_map_write(&map, 12, input, 4) == HV_DEV_MAP_OK);
    CHECK(hv_dev_map_read(&map, 12, out, 4) == HV_DEV_MAP_OK && memcmp(out, input, 4) == 0);
    memset(out, 0xaa, sizeof(out));
    CHECK(hv_dev_map_read(&map, 15, out, 2) == HV_DEV_MAP_NOT_FOUND && out[0] == 0xaa);
    CHECK(hv_dev_map_write(&map, 16, input, 4) == HV_DEV_MAP_ACCESS_DENIED && backing[16] == 0);
    CHECK(hv_dev_map_read(&map, UINT64_MAX, out, 2) == HV_DEV_MAP_INVALID);
    CHECK(hv_dev_map_read(&map, 0, out, 0) == HV_DEV_MAP_INVALID);
    CHECK(hv_dev_map_remove(&map, 0) == HV_DEV_MAP_OK);
    CHECK(hv_dev_map_read(&map, 0, out, 1) == HV_DEV_MAP_NOT_FOUND);
    CHECK(hv_dev_map_remove(&map, 0) == HV_DEV_MAP_NOT_FOUND);
    hv_dev_map_init(&map);
    for (i = 0; i < HV_DEV_MAP_CAPACITY; ++i)
        CHECK(hv_dev_map_register(&map, (uint64_t)i * 16, backing, 8, HV_DEV_MAP_WRITE) == HV_DEV_MAP_OK);
    CHECK(hv_dev_map_register(&map, 1024, backing, 8, 3) == HV_DEV_MAP_FULL);
    CHECK(hv_dev_map_read(&map, 0, out, 1) == HV_DEV_MAP_ACCESS_DENIED);
    CHECK(hv_dev_map_write(&map, 0, input, 4) == HV_DEV_MAP_OK);
    CHECK(hv_dev_map_remove(&map, 0) == HV_DEV_MAP_OK && map.count == 15);
    CHECK(map.regions[15].backing == NULL);
    hv_dev_map_init(&map);
    CHECK(backing[0] == 1 && map.count == 0);
    return 0;
}

int main(void) {
    if (test_tables() || test_mapping()) return 1;
    puts("table snapshots and dev mapping tests passed");
    return 0;
}
