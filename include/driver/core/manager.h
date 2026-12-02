// manager.h - api manager (skeleton)
#pragma once
#include <ntddk.h>
#include "driver/hooks/hook.h"
#include "driver/hooks/hook_ext.h"
#include "driver/hooks/hook_more.h"
#include "driver/util/lock.h"
#include "public/hv_table_snapshot.h"

typedef struct hv_manager_t {
    int initialized;
    int policy_strict;
    hv_lock_t lock;
    hv_io_entry_t io_table[HV_IO_TABLE_CAPACITY];
    ULONG io_count;
    hv_cpuid_entry_t cpuid_table[HV_CPUID_TABLE_CAPACITY];
    ULONG cpuid_count;
} hv_manager_t;

void hv_manager_init(hv_manager_t* m);
void hv_manager_shutdown(hv_manager_t* m);
int hv_manager_io_set(hv_manager_t* m, USHORT port, int read, int write);
int hv_manager_io_clear(hv_manager_t* m, USHORT port);
int hv_manager_cpuid_set(hv_manager_t* m, ULONG leaf, ULONG subleaf);
int hv_manager_cpuid_clear(hv_manager_t* m, ULONG leaf, ULONG subleaf);
int hv_manager_io_get(hv_manager_t* m, USHORT port, int* read, int* write);
int hv_manager_cpuid_get(hv_manager_t* m, ULONG leaf, ULONG subleaf);
ULONG hv_manager_io_count(hv_manager_t* m);
ULONG hv_manager_cpuid_count(hv_manager_t* m);
void hv_manager_io_clear_all(hv_manager_t* m);
void hv_manager_cpuid_clear_all(hv_manager_t* m);
NTSTATUS hv_manager_export_tables(hv_manager_t* m, hv_table_snapshot_t* out, SIZE_T size);
