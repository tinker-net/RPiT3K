# Roadmap — PiSound first

## Product hierarchy
1. TON3K Base: PiSound on Raspberry Pi 5 (ARM64 Cortex-A76), General Linux ARM64 and General Linux x86-64. Headless service, browser UI, Debian packages. PiSound is the canonical implementation and acceptance reference.
2. TON3K Standalone: desktop applications for Windows x64, macOS Universal, Linux x86-64 and Linux ARM64. Full Base feature parity is mandatory.
3. TON3K Native: VST3/AU/LV2 development paused; retain existing source, artifacts and history.

## Convergence contract
- Use the PiSound frontend and behavior as source of truth, not the Native editor.
- Extract shared frontend, API contracts, DSP, library, preset, practice, calibration and backup services. Keep platform adapters separate.
- General and desktop must retain NAM1/2, slimmable and A2 support, dual IR, all effects including optional Hi-Z, precise knob semantics, tuner, startup Audio OFF, four presets, smart library, TONE3000 integration, amplifier artwork, full Practice Mode including scores, persistent preferences, backup/restore and import/export.
- Platform differences are allowed only for audio drivers/routing, hardware button/hotspot, system power, diagnostics and packaging. Do not hardcode the PiSound ADC reference on generic hardware.
- Preserve existing PiSound installation and data. Do not merge unvalidated desktop code into the reference branch.
- Build success is not feature parity. Require API/behavior tests, preset and backup round trips, UI comparison, audio safety tests, and real-device acceptance.
- Prefer a single frontend artifact with capability-specific platform adapters over independently edited copies.

## Execution
1. Inventory current PiSound source and latest validated hardware revision; audit General and desktop differences.
2. Stabilize Base and build the three requested distribution targets from synchronized source. Verify DEB install, upgrade, rollback, startup OFF and persistent data.
3. Converge desktop on the same application services and frontend. Validate four OS/architecture builds, device selection, low-latency audio, practice, tuner, persistence and library operations.
4. Publish named releases only after acceptance; keep experimental CI artifacts separate.
5. Resume Native only after explicit reprioritization.

## Current limitations
Existing branches are divergent. The JUCE desktop preview is not yet feature-equivalent to PiSound. Existing DEB releases are historical snapshots. Native 0.3.1 CI success does not establish host validation. Distribution signing/notarization and license obligations remain to be reviewed.
