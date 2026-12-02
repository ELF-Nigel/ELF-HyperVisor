#include "public/hv_table_snapshot.h"
#include <string.h>

int hv_table_snapshot_export(hv_table_snapshot_t* out, size_t size,
    const hv_io_entry_t* io, uint32_t io_count,
    const hv_cpuid_entry_t* cpuid, uint32_t cpuid_count) {
    uint32_t i;
    if (!out || io_count > HV_IO_TABLE_CAPACITY || cpuid_count > HV_CPUID_TABLE_CAPACITY ||
        (io_count && !io) || (cpuid_count && !cpuid)) return HV_TABLE_INVALID;
    if (size < sizeof(*out)) return HV_TABLE_BUFFER_TOO_SMALL;
    for (i = 0; i < io_count; ++i) {
        if (io[i].read > 1 || io[i].write > 1 || io[i].enabled > 1) return HV_TABLE_INVALID;
    }
    for (i = 0; i < cpuid_count; ++i) {
        if (cpuid[i].enabled > 1) return HV_TABLE_INVALID;
    }
    memset(out, 0, sizeof(*out));
    out->version = HV_TABLE_SNAPSHOT_VERSION;
    out->size = (uint32_t)sizeof(*out);
    out->io_count = io_count;
    out->cpuid_count = cpuid_count;
    for (i = 0; i < io_count; ++i) {
        out->io[i].port = io[i].port;
        out->io[i].read = io[i].read;
        out->io[i].write = io[i].write;
        out->io[i].enabled = io[i].enabled;
    }
    for (i = 0; i < cpuid_count; ++i) {
        out->cpuid[i].leaf = cpuid[i].leaf;
        out->cpuid[i].subleaf = cpuid[i].subleaf;
        out->cpuid[i].enabled = cpuid[i].enabled;
    }
    return HV_TABLE_OK;
}
