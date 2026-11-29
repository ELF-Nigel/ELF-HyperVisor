# elf hypervisor

Developed by Nigel
See `docs/README.md` for full documentation.

## test a prerelease

download a windows x64 package from [releases](https://github.com/ELF-Nigel/ELF-HyperVisor/releases),
extract it, and run `hvselftest.exe`. use `hvselftest.exe --json` to save a report
for an issue. the package also includes regression tests and `test_release.ps1`.
this is a developer base: the kernel skeleton is preserved, and software test
success does not prove hardware virtualization or efi boot works.

## Temporary Changelog
- added optional noisy-reason trace suppression without disabling exit handlers.
- expanded `hvselftest` with eight software checks, build details, cpu counts, and json output.
- added codec stress tests, suppression tests, and cli report checks.
- added packaged test executables and a release test runner.
- added an opt-in software vmexit smoke test and `hvselftest` tool.
- added a native-reason vmexit allow/deny policy table.
- added per-cpu stats snapshot sampling intervals.
- added debug-only ept/npt permission audit logging.
- per-vcpu initialization now happens before `hv_start`, with hard-fail on any vcpu init failure.
- page-aligned allocation helpers added, plus guards for alignment and zero physical addresses.
- cpu vendor detection (intel/amd) gates vmx/svm paths.
- ioctls removed; hypercore lifecycle is kernel-only.
- added host/guest memory translation helpers (host hva↔hpa, gva→gpa stubs).
- added io/cpuid intercept tables and basic svm npt helpers.
- added spinlock wrapper and guarded manager tables.
- added per-cpu register snapshot (cr0/cr3/cr4/efer).
- enforced per-core svm init checks for npt tables.
- added control register and rflags bitfield unions.
- expanded svm npt tables to build per-range mappings.
- added cr3 union read helper in cpu snapshot.
- added cr3 resolvers and svm guest save-state capture fields.
- enforced passive-level checks in svm npt setup/build (not required for shutdown).
- added npt physical range sync helper.
- ensure npt pt tables are initialized before pte access.
- allocate npt pt entries per physical range and wire them into pdp/pd slots.
- fixed broken hv_log string literals.
- added passive-level assert, page-align helper, zero-struct helper, cpu vendor string, and feature flags.
- added vm-exit handler registry and dispatch table.
- added ring-buffer vm-exit trace helper.
- added ept/npt permission helper stubs.
- added feature flag auto-detection helper.
- added ring-buffer trace read/reset helpers.
- added edk2 bootloader scaffold under efi/edk2.
- added efi handoff variable writer and kernel handoff reader.
- added efi config writer and kernel handoff apply hook.
- added handoff crc32 and size validation.
- added vm-exit histogram stats and top-reasons helper.
- added 15 small helpers (stats reset/snapshot, trace capacity, config defaults/validate, feature checks, manager queries, npt getters, safe memcpy).
- added 15 more helpers (trace count/peek, stats reason get/reset, manager clear-all, npt is_mapped, config flags, min/max, vpid config).
- added ept map/unmap helpers and invept/invvpid stubs.
- expanded hook/ept/npt/vmx/svm stub layouts with parameter validation and clear fill-in steps.
- added per-cpu dpc helper skeletons for init/shutdown sequencing.
- added edk2 cpu vendor and feature detection helpers.
- reorganized `include/driver` into arch/core/util/hooks subfolders and updated includes + vs filters.
- wired vm-exit handler registry into vmx/svm dispatch paths.
- added and marked compatibility layer task for windows + gpu paths.
- added gva->gpa cache with large-page awareness and wired registry-first comments.
- added per-cpu init sequencing with dpc ping + affinity pinning.
- added persistent trace ring export via named shared section for usermode.
- added vm-exit stats export section for per-reason counters.
- added tpm measurement hook for handoff buffer in efi bootloader.
- added simple efi config ui (f1 to toggle options).
- hardened efi ci clone with retries for edk2 submodules.
- limited edk2 ci submodules to required brotli deps to avoid nested openssl failures.
- switched ci to edk2 stable tarball to avoid submodule recursion failures.
- inject brotli sources in ci when using edk2 tarball.
- added ci job to build edk2 efi and upload artifacts.
- added hv control device (\\device\\hvcontrol) with versioned ioctls and staged-only config updates.
- added non-operational feature registry with 20 default feature entries.
- added feature list ioctl and hvctl feature listing.
- added non-operational hv state machine helper.
- added non-operational cpuid/msr/cr monitoring policies with vmexit telemetry counters.
- added hv ring log buffer and ioctls for exit stats + hv log snapshots.
- added unit-test style self-checks for alloc and paging helpers during `hv_init`.
- added guard-backed VMXON/VMCS/VMCB allocations with interior-page placement for overrun isolation.
- added shared vmexit reason name lookup for diagnostic logging paths.
- added trace ring rate limiting and backpressure counters with exported drop metrics.
- added runtime integrity hashing for handoff + active config values.
- added per-cpu vmx/svm launch retry with exponential backoff and failure dump capture.
- added sanitized guest-physical memory map snapshot export section.
- added per-cpu vmexit ring snapshots captured on fatal launch (panic) path.
- added efi init-failure menu timeout with configurable default action.
- added static analyzer annotations for driver entry and npt memory-map helper routines.
- added low-memory fallback path for alloc helpers.

## TODO (Next Code Tasks)
- [x] implement real ept map/unmap helpers and invept/invpid stubs.
- [x] implement npt invalidation (invlpga) and permissions flush flow.
- [x] add version/gpu compatibility layer (signature registry + resolver fallback for windows + gpu swapchain paths).
- [x] wire vm-exit handler registry to actual vmcs/vmcb exit paths.
- [x] finish gva->gpa walkers with caching and large-page handling.
- [x] add per-cpu init sequencing using dpc helpers.
- [x] add persistent ring-buffer logging (export to usermode safely).
- [x] add vm-exit stats per-reason export API.
- [x] add secure boot chain measurement (TPM event log).
- [x] add config UI in EFI (simple key-toggle menu).
- [x] add handoff-to-kernel apply policy (feature gating and logging).
- [x] add EFI config variable sanity checker and recovery defaults.
- [x] add minimal ACPI table handoff (metadata only).
- [x] add per-cpu watchdog for launch failures.
- [x] add unit-test style self-checks for alloc and paging helpers.
- [x] add vmexit reason string table for diagnostics.
- add io/cpuid table export helpers for debugging.
- add vfio-like safe mapping layer for test builds (dev only).
- [x] add guard pages around vmcs/vmcb allocations.
- add per-cpu feature mask to gate mixed vendor scenarios.
- add winload chainload smoke-test harness (dev only, no hooks).
- add vmexit latency histogram and percentile export.
- [x] add trace ring rate limiting and backpressure counters.
- [x] add integrity hash for handoff + config variables at runtime.
- [x] add per-cpu vmx/svm launch retry with exponential backoff.
- [x] add guest-physical memory map snapshot export (sanitized).
- [x] add per-cpu state dump on launch failure (struct + last error).
- [x] add EFI config menu timeout + default action.
- [x] add static analyzer annotations for driver entry and memory map helpers.
- [x] add per-cpu vmexit ring snapshots on panic.
- [x] add low-memory fallback path for alloc helpers.
- [x] add trace ring snapshot compression option (delta-encoded timestamps).
- [x] add module signature whitelist for resolver framework.
- [x] add vmcs/vmcb version detection sanity check.
- [x] add per-cpu feature mismatch report at init.
- [x] add secure wipe for shared sections on shutdown.
- [x] add hv self-test mode (software vmexit smoke test).
- [x] add vmexit reason allow/deny policy table.
- [x] add per-cpu stats sampling interval config.
- [x] add ept/npt page permission audit logger (debug-only).
- [x] add vmexit suppression list for noisy reasons.
- add cpu topology snapshot (group, core, logical mapping).
- add perf counters for ept/npt violations.
- add optional debug pause on bootloader menu.

## Ideas (Future Additions)

see [runtime diagnostics](docs/runtime_diagnostics.md) for the new interfaces,
snapshot format, whitelist policy, and validation limits.
- vmcs/vmcb field dump helpers with typed accessors.
- ept/npt split large-page helpers (2MB/1GB).
- cpuid/msr/io intercept policy tables with allow/deny modes.
- panic-safe shutdown path for failed vmx/svm launch.
- fast path for hot add/remove of npt entries.
- optional secure erase of vmcs/vmcb pages on shutdown.
- minimal perf counters for vmexit latency.
- EFI config UI theme + timeout option.
- config profile presets (safe/perf/debug).
- optional memory map diffing between boots.
- structured log sink to file on EFI system partition.
- usermode dashboard for live trace/stats visualization.
- automated signature update pipeline with CI validation.
- optional fuzz harness for vmexit handler table.
- opt-in secure channel for EFI→kernel handoff attestation.
- per-vcpu performance budget and throttling policy.
- crash dump annotator for vmexit state.
