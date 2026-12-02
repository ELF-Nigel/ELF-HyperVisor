# elf hypervisor

developed by nigel. a windows x64 developer base for intel vt-x and amd-v.
the kernel skeleton and extension points are kept for your own driver integration.

## status

- usermode tools and software tests build and run in ci.
- efi artifacts build in ci; boot and hardware virtualization remain unverified.
- this is not a complete, ready-to-load kernel driver.
- ept/npt mapping, invalidation, guest entry, and resume still have integration stubs.

## try the testing base

download a windows x64 package from [releases](https://github.com/ELF-Nigel/ELF-HyperVisor/releases),
extract it, and run:

```powershell
.\hvselftest.exe
.\hvselftest.exe --json > local-report.json
.\test_release.ps1 -ReportPath local-report.json
```

the current published prerelease is `v0.1.0-alpha.2`. the changes below are on
`main` and are not included in that package. a passing software test does not
validate a driver or efi boot on your hardware.

## changelog

### unreleased - 2026-12-02

- added bounded io/cpuid table snapshots with version and size fields.
- added a manager export helper that copies tables under the manager lock.
- added dev-only buffer mapping with range, overlap, and permission checks.
- added regression tests and a check that dev mapping is disabled by default.
- corrected the work list so stubs are not described as finished hardware logic.

### v0.1.0-alpha.2

- added noisy-reason trace suppression while keeping exit handlers active.
- added eight named software checks, build details, cpu counts, and json reports.
- added codec stress tests, packaged test binaries, and checksums.

### v0.1.0-alpha.1

- published the first developer testing base with tools and an experimental efi image.

[earlier changelog notes](docs/changelog.md)

## completed in this update

- [x] io/cpuid table export helpers for debugging.
- [x] dev-only buffer mapping for test builds; no physical memory access or dma.
- [x] reviewed the existing per-cpu feature masks and mismatch gate before virtualization init.

## continuing work

- [ ] cpu topology snapshots with group, core, and logical processor mapping.
- [ ] vmexit latency histograms and percentile export.
- [ ] separate ept/npt violation counters.
- [ ] typed vmcs/vmcb diagnostic field dumps.
- [ ] optional efi debug pause and clearer boot failure reports.
- [ ] dev-only chainload smoke tests without hooks.
- [ ] more malformed-input and concurrency tests for diagnostics.
- [ ] wdk build coverage and dedicated hardware validation for driver integrations.

future mapping, invalidation, and guest entry/resume work stays explicit and
separate from software diagnostics. planned items are not implemented features.

## developer notes

`hv_manager_export_tables` exports configured tables, not live guest observations.
`hv_table_snapshot_export` is the portable copy routine. unused entries and
reserved bytes are zeroed, and invalid input does not publish a partial snapshot.

`hv_dev_map.h` exposes no mapping api unless `HV_ENABLE_DEV_MAPPING=1` is set.
the test implementation uses caller-owned buffers, has no executable mapping
permission, and is not connected to a control device or production guest memory.

see [runtime diagnostics](docs/runtime_diagnostics.md) for interfaces and limits,
and [project documentation](docs/README.md) for integration context.
