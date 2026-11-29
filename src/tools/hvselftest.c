#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "public/hv_exit_runtime.h"
#include "public/hv_trace_codec.h"
#include "public/hv_page_audit.h"
#include "public/hv_runtime_checks.h"
#include "public/hv_version.h"

typedef struct check_t { const char* name; int (*run)(void); int passed; } check_t;

static void on_exit(void* context, uint32_t architecture, uint64_t reason) {
    unsigned* calls = (unsigned*)context;
    (void)architecture;
    (void)reason;
    ++*calls;
}

static int check_dispatch(uint32_t architecture, uint64_t reason) {
    hv_exit_policy_t policy;
    hv_exit_cpu_stats_t stats;
    unsigned calls = 0;
    hv_exit_policy_defaults(&policy);
    hv_exit_stats_configure(&stats, 0);
    return hv_exit_process(&policy, &stats, architecture, reason, 1, on_exit, &calls) &&
        calls == 1 && stats.published.observed == 1 && stats.published.last_reason == reason;
}
static int check_vmx(void) { return check_dispatch(HV_EXIT_VMX, 10); }
static int check_svm(void) { return check_dispatch(HV_EXIT_SVM, 0x72); }

static int check_policy(void) {
    hv_exit_policy_t policy;
    hv_exit_policy_defaults(&policy);
    policy.default_action = HV_EXIT_DENY;
    policy.count = 1;
    policy.rules[0].architecture = HV_EXIT_VMX;
    policy.rules[0].reason = 10;
    policy.rules[0].action = HV_EXIT_ALLOW;
    return hv_exit_policy_validate(&policy) && hv_exit_policy_allows(&policy, HV_EXIT_VMX, 10) &&
        !hv_exit_policy_allows(&policy, HV_EXIT_SVM, 10) && !hv_exit_policy_allows(&policy, HV_EXIT_VMX, 16);
}

static int check_sampling(void) {
    hv_exit_policy_t policy;
    hv_exit_cpu_stats_t stats;
    hv_exit_policy_defaults(&policy);
    hv_exit_stats_configure(&stats, 100);
    hv_exit_process(&policy, &stats, HV_EXIT_VMX, 10, 0, NULL, NULL);
    hv_exit_process(&policy, &stats, HV_EXIT_VMX, 10, 999, NULL, NULL);
    if (stats.published.observed != 1) return 0;
    hv_exit_process(&policy, &stats, HV_EXIT_VMX, 10, 1000, NULL, NULL);
    return stats.published.observed == 3 && stats.published.publications == 2;
}

static int check_suppression(void) {
    hv_exit_suppression_t list = {0};
    hv_exit_policy_t policy;
    hv_exit_cpu_stats_t stats;
    unsigned calls = 0;
    list.count = 1;
    list.reasons[0].architecture = HV_EXIT_VMX;
    list.reasons[0].reason = 10;
    hv_exit_policy_defaults(&policy);
    hv_exit_stats_configure(&stats, 0);
    return hv_exit_suppression_validate(&list) && hv_exit_trace_suppressed(&list, HV_EXIT_VMX, 10) &&
        !hv_exit_trace_suppressed(&list, HV_EXIT_SVM, 10) &&
        hv_exit_process(&policy, &stats, HV_EXIT_VMX, 10, 1, on_exit, &calls) && calls == 1;
}

static int check_codec(void) {
    uint8_t data[HV_TRACE_ENCODED_EVENT_MAX];
    uint64_t previous = UINT64_MAX, decoded_previous = UINT64_MAX, tsc, reason;
    uint32_t cpu;
    size_t size = hv_trace_encode_event(data, sizeof(data), &previous, 3, 0x400, 63);
    return size && hv_trace_decode_event(data, size, &decoded_previous, &tsc, &reason, &cpu) == size &&
        tsc == 3 && reason == 0x400 && cpu == 63;
}

static const uint64_t* map_table(void* context, uint64_t address) {
    return address == 0x1000 ? (const uint64_t*)context : NULL;
}
static int check_audit(void) {
    uint64_t root[512] = {0}, next[512] = {0};
    hv_page_audit_t report;
    root[0] = 0x1007;
    next[0] = 0x40000087;
    return hv_page_audit_walk(HV_EXIT_VMX, root, 0, map_table, next, &report) &&
        report.present && report.page_size == (1ull << 30) && report.permissions == 7 &&
        (report.flags & HV_PAGE_AUDIT_WX);
}
static int check_revisions(void) {
    return hv_vmx_basic_valid(42ull | (4096ull << 32) | (6ull << 50)) &&
        !hv_vmx_basic_valid(0) && hv_svm_revision_valid(1, 2) && !hv_svm_revision_valid(0, 0);
}

int main(int argc, char** argv) {
    check_t checks[] = {
        {"vmx_dispatch", check_vmx, 0}, {"svm_dispatch", check_svm, 0},
        {"exit_policy", check_policy, 0}, {"cpu_sampling", check_sampling, 0},
        {"trace_suppression", check_suppression, 0}, {"trace_codec", check_codec, 0},
        {"page_audit", check_audit, 0}, {"revision_checks", check_revisions, 0}
    };
    const size_t total = sizeof(checks) / sizeof(checks[0]);
    int json = 0, hardware = 0, invalid = 0, i;
    unsigned passed = 0;
    size_t index;
    ULONGLONG start, elapsed;
    const char* status;
    DWORD cpus = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    WORD groups = GetActiveProcessorGroupCount();
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        puts("usage: hvselftest [--json] [--hardware]\nsoftware tests run by default; hardware mode is unsupported");
        return 0;
    }
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--json") == 0 && !json) json = 1;
        else if (strcmp(argv[i], "--hardware") == 0 && !hardware) hardware = 1;
        else invalid = 1;
    }
    start = GetTickCount64();
    if (!invalid && !hardware) {
        for (index = 0; index < total; ++index) {
            checks[index].passed = checks[index].run() != 0;
            passed += checks[index].passed;
        }
    }
    elapsed = GetTickCount64() - start;
    status = invalid ? "invalid_args" : hardware ? "unsupported" : passed == total ? "passed" : "failed";
    if (json) {
        printf("{\"schema_version\":1,\"version\":\"%s\",\"build_sha\":\"%s\",", HV_VERSION, HV_BUILD_SHA);
        printf("\"status\":\"%s\",\"hardware_tested\":false,\"kernel_driver_built\":false,", status);
        printf("\"logical_processors\":%lu,\"processor_groups\":%u,\"duration_ms\":%llu,", cpus, (unsigned)groups, elapsed);
        printf("\"passed\":%u,\"failed\":%u,\"skipped\":%u,\"tests\":[", passed,
            invalid || hardware ? 0 : (unsigned)total - passed, invalid || hardware ? (unsigned)total : 0);
        if (!invalid && !hardware) {
            for (index = 0; index < total; ++index) {
                printf("%s{\"name\":\"%s\",\"passed\":%s}", index ? "," : "", checks[index].name,
                    checks[index].passed ? "true" : "false");
            }
        }
        puts("]}");
    } else {
        printf("elfhv %s | build %s\nlogical processors: %lu | groups: %u\n", HV_VERSION, HV_BUILD_SHA, cpus, (unsigned)groups);
        if (invalid) puts("usage: hvselftest [--json] [--hardware]");
        else if (hardware) puts("hardware smoke test unsupported: supply guest entry/resume in your driver");
        else {
            for (index = 0; index < total; ++index) printf("[%s] %s\n", checks[index].passed ? "pass" : "fail", checks[index].name);
            printf("software checks: %u passed, %u failed | %llu ms\n", passed, (unsigned)total - passed, elapsed);
        }
        puts("hardware not tested; no complete kernel driver is included");
    }
    return invalid || hardware ? 2 : passed == total ? 0 : 1;
}
