#pragma once
#include <stddef.h>
#include <stdint.h>

#define HV_TABLE_SNAPSHOT_VERSION 1u
#define HV_IO_TABLE_CAPACITY 256u
#define HV_CPUID_TABLE_CAPACITY 128u

typedef struct hv_io_entry_t {
    uint16_t port;
    uint8_t read, write, enabled, reserved;
} hv_io_entry_t;

typedef struct hv_cpuid_entry_t {
    uint32_t leaf, subleaf;
    uint8_t enabled;
    uint8_t reserved[3];
} hv_cpuid_entry_t;

typedef struct hv_table_snapshot_t {
    uint32_t version, size, io_count, cpuid_count;
    hv_io_entry_t io[HV_IO_TABLE_CAPACITY];
    hv_cpuid_entry_t cpuid[HV_CPUID_TABLE_CAPACITY];
} hv_table_snapshot_t;

enum { HV_TABLE_INVALID = 0, HV_TABLE_OK = 1, HV_TABLE_BUFFER_TOO_SMALL = 2 };

// source tables must stay stable and must not overlap the output.
int hv_table_snapshot_export(hv_table_snapshot_t* out, size_t size,
    const hv_io_entry_t* io, uint32_t io_count,
    const hv_cpuid_entry_t* cpuid, uint32_t cpuid_count);
