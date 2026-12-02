# runtime diagnostics

## trace compression

`hv_trace_read_encoded` takes `HV_TRACE_ENCODING_RAW` or
`HV_TRACE_ENCODING_DELTA`. stop trace producers before taking a snapshot.
the live ring and version 2 shared trace section keep their existing layout.
compression applies to snapshots, without adding work to the vmexit path.

the output starts with `hv_trace_stream_header_t` (four little-endian uint32s):
version 1, encoding, event count, and payload byte count. raw records use the
existing x64 `hv_trace_event_t` layout (24 bytes). delta records contain three
unsigned leb128 values: timestamp delta, reason, and cpu index. start the
timestamp accumulator at zero and add deltas modulo 2^64; this preserves
out-of-order timestamps and wraparound. `hv_trace_decode_event` reads a record.
the first record in each snapshot is independent of earlier snapshots.

allocate at least `sizeof(hv_trace_stream_header_t) + capacity * 25` bytes for
delta output, checking size arithmetic. worst-case deltas can expand a record.
`written` stays zero on failure; discard partial output. successful snapshots
contain only recorded events, in ring order, including after ring wrap.

## resolver whitelist

`hv_resolver_resolve` hashes the supplied image with sha-256 through windows
cng before scanning any patterns. each `hv_module_signature_t` pins the exact
image bytes plus a pattern and a mask (`x` for exact bytes, `?` for wildcards).
there are no default approved hashes. unknown or modified images are denied;
missing and ambiguous matches return distinct errors. duplicate policy entries
for the same offset do not create an ambiguity. output is a bounded offset,
never an executable pointer. errors clear the offset.

this policy pins image hashes, not authenticode publishers. hashes must match
the supplied representation: disk images and relocated loaded modules differ.
the caller supplies trusted policy and stable, readable image/pattern/mask
buffers; mask and pattern buffers must contain `pattern_size` bytes. keep the
image immutable from hashing through scanning. kernel calls require passive
level and `cng.lib`; usermode tests use `elfhv_usermode` and `bcrypt.lib`.

## cpu checks

vmx initialization validates the vmcs size, write-back memory type, and reserved
revision bit in `IA32_VMX_BASIC`, then checks the saved revision before vmxon
and vmcs loading. svm validates cpuid leaf 0x8000000a, revision 1, usable asids,
and npt support when enabled. a vmcb has no vmcs-style revision header;
the check uses the cpu-reported svm revision instead.

init pins the thread to each processor using windows processor indices before
enabling virtualization. each cpu stores its vendor, feature mask, and xor
difference from cpu 0. the log reports mismatches and the common mask. mixed
vendors or feature masks fail init before any cpu enters virtualization.
ept/vpid come from vmx capability msrs, and npt from amd cpuid.

## shutdown and verification

trace, stats, and gpa-map views are wiped with `RtlSecureZeroMemory` over their
mapped sizes before unmapping and closing. the private trace ring is also wiped.
stop and join all trace/stat/map producers before shutdown; wiping cannot erase
copies a consumer has already made. shutdown of shared sections requires passive
level. repeated section shutdowns are safe.

ci compiles and runs the codec, version checks, feature comparison, and actual
resolver code as usermode tests. it also builds the controller and efi image.
this is not a kernel driver build or a hardware virtualization test. the repo's
driver remains a skeleton and needs a wdk build and dedicated machine validation.

references: [intel vmx architecture](https://cdrdv2-public.intel.com/843859/332831-sdm-vol-3d-dec-24.pdf),
[secure zeroing](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-rtlsecurezeromemory).

## optional exit controls

the existing kernel skeleton and handler extension points remain in place.
`hv_init_ex` accepts a separate `hv_runtime_config_t`; `hv_init` uses defaults.
the efi handoff format has not changed. configuration and policy are copied at
init; changes require stopping producers, shutting down, and initializing again.
the current backend is a single hypervisor instance.

```c
hv_runtime_config_t config;
hv_exit_policy_t policy;
hv_runtime_config_defaults(&config);
hv_exit_policy_defaults(&policy);
config.selftest_mode = HV_SELFTEST_DISPATCH;
config.stats_interval_us = 1000;
policy.rules[0] = (hv_exit_rule_t){ HV_EXIT_VMX, 10, HV_EXIT_DENY };
policy.count = 1;
config.exit_policy = &policy;
/* call hv_init_ex with this config from your driver. */
```

policy entries use native reasons with an explicit vmx/svm architecture, and
deny skips both registered handlers and fallback routing at the architecture
entry points. this filters dispatch, not hardware interception: a denied exit
still happened. driver authors must decide whether to stop the guest, inject a
fault, or emulate it; blindly resuming can repeat the exit. direct calls to the
old routing helpers do not pass through the architecture-entry policy gate.
duplicate rules and invalid configuration are rejected. the default allows
ordinary reasons; vmx entry failures and oversized native reason values fail
closed. the existing skeleton's reason constants and handlers are preserved.

`stats_interval_us` defaults to 1000; zero publishes on every exit. an optional
`cpu_stats_intervals_us` array must have one entry per windows processor index.
the upper limit is 60 seconds. each cpu counts every exit, including denials,
and publishes cumulative counters on its first exit and on the first exit after
the interval. idle cpus have no timer-driven publications. `hv_vmexit_cpu_sample`
reads a published snapshot after the caller quiesces producers. the existing
aggregate statistics and shared section layout are unchanged.

`hvselftest.exe` runs eight software checks covering both dispatch architectures,
policy, sampling, trace suppression, codec, page audits, and revision validation.
dispatch checks use the same policy/sampling code as the driver, with a test callback.
it does not execute a guest or touch live policy/counters. `--hardware`, or
`HV_SELFTEST_HARDWARE` at init, reports unsupported rather than claiming a
hardware vmexit. a driver must supply real guest entry/resume to support that.

debug builds (`DBG=1`) audit existing ept tables on permission requests and npt
tables after permission updates. `hv_debug_audit_page` can also be called by
driver code while tables are stable. the read-only walker supports 4 kb, 2 mb,
and 1 gb leaves, combines parent permissions, and flags writable/executable
pages and invalid entry combinations. it assumes four-level tables and readable
page-table mappings; it is a diagnostic, not a hardware validation substitute.
release builds omit the kernel logger and its automatic table walks. no ept/npt
mapping, invalidation, guest-entry, or guest-resume stubs have been replaced.

ci builds the existing usermode/efi targets, runs the new production core tests
in debug and release modes, and uploads `hvselftest.exe` with the tools artifact.
kernel glue and hardware behavior still require the driver's own wdk and machine
tests. the tests do not claim a complete kernel driver build.

## alpha.2 reports and suppression

`hvselftest.exe` prints each check, passed/failed totals, elapsed time, version,
build revision, and windows logical processor/group counts. these counts describe
the host; they do not prove virtualization is available. `--json` emits one
schema-version-1 report for issue reports or automation. `--hardware --json`
returns status `unsupported`, no executed tests, and exit code 2. invalid arguments
also return 2, with status `invalid_args`. software failures return 1.

```powershell
.\hvselftest.exe
.\hvselftest.exe --json > selftest.json
.\test_release.ps1 -ReportPath .\local-report.json
```

the release runner checks the packaged regression executables and compares the
self-test build revision with `build-info.json`. `reports/ci-selftest.json` is
the ci runner's report; generate your own report to capture your host's counts.
`kernel_driver_built` and `hardware_tested` remain false. local manual builds
without `HV_BUILD_REVISION` identify their source revision as `unknown`.

set `hv_runtime_config_t.trace_suppression` to an `hv_exit_suppression_t` with
up to 64 unique architecture/native-reason pairs. a null pointer or empty list
disables suppression. configuration is validated and copied at init. the list
is checked immediately before adding a trace entry; registered handlers,
fallback handlers, and stats remain on their existing paths. allow/deny policy
still takes priority. suppression does not alter intercept controls or guest
behavior and is separate from the trace rate limiter and backpressure counters.

```c
hv_exit_suppression_t quiet = {0};
quiet.count = 1;
quiet.reasons[0].architecture = HV_EXIT_VMX;
quiet.reasons[0].reason = 10;
config.trace_suppression = &quiet;
```

`hv_vmexit_suppressed_count()` reports the atomic total of intentionally skipped
trace entries since runtime init. init and shutdown reset it. software tests cover
both reason namespaces, the full 16-bit matching range, invalid lists, and handler
execution with suppression configured. codec stress tests use 5,000 deterministic
64-bit samples and test every truncation of each encoded record.

## table exports and dev mapping (unreleased)

`hv_manager_export_tables(manager, out, size)` copies the configured io and cpuid
tables while holding the manager's spinlock. the caller owns the manager lifetime
and supplies a nonpaged output buffer of at least `sizeof(hv_table_snapshot_t)`.
this is an explicit snapshot helper, not a new ioctl or shared-memory channel.

the portable `hv_table_snapshot_export` checks counts, pointers, buffer size, and
boolean flags before writing. source buffers must stay stable and not overlap the
output. version 1 is a 3,088-byte little-endian windows x64 layout: a 16-byte header,
256 six-byte io entries, and 128 twelve-byte cpuid entries. reserved bytes and unused
entries are zeroed. a rejected request leaves the output unchanged. exports describe
configuration, not whether hardware interception is active.

dev mapping requires `HV_ENABLE_DEV_MAPPING=1` when compiling both the caller and
`src/driver/hv/dev_map.c`. it is absent from ordinary builds. register a caller-owned
buffer with a guest-style base address and read/write flags, then use
`hv_dev_map_read` or `hv_dev_map_write`. requests must fit entirely in one region;
overflow, overlap, unmapped ranges, and forbidden access are rejected before copying.
there is no execute permission, physical mapping, dma, or guest page-table mutation.

maps are single-owner test objects. synchronize access externally, keep backing
buffers alive, and do not modify map metadata directly. removing a region or resetting
the map clears metadata only; it does not free or wipe caller-owned backing memory.
the implementation has 16 slots and allocates no memory.

`table_mapping_tests.exe` covers full and empty snapshots, reserved-byte clearing,
unchanged output on errors, boundary and overlap handling, permission failures, and
table capacity. ci separately compiles a default-disabled mapping test. the kernel
spinlock wrapper still needs a wdk build and driver integration testing.
