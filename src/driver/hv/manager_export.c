#include "driver/core/manager.h"

NTSTATUS hv_manager_export_tables(hv_manager_t* m, hv_table_snapshot_t* out, SIZE_T size) {
    KIRQL old_irql;
    int result;
    if (!m || !out) return STATUS_INVALID_PARAMETER;
    if (!m->initialized) return STATUS_INVALID_DEVICE_STATE;
    // output must be nonpaged; manager lifetime is owned by the caller.
    KeAcquireSpinLock(&m->lock.lock, &old_irql);
    result = hv_table_snapshot_export(out, size, m->io_table, m->io_count, m->cpuid_table, m->cpuid_count);
    KeReleaseSpinLock(&m->lock.lock, old_irql);
    if (result == HV_TABLE_BUFFER_TOO_SMALL) return STATUS_BUFFER_TOO_SMALL;
    return result == HV_TABLE_OK ? STATUS_SUCCESS : STATUS_INVALID_PARAMETER;
}
