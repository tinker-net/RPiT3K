<div align="center">

# TON3K

**Neural Guitar Processing Platform**

Independent, open-source NAM guitar processor for dedicated hardware, Linux and desktop DAWs.

[Downloads](#downloads) · [Documentation](#documentation) · [Roadmap](docs/ROADMAP.md) · [Changelog](CHANGELOG.md)

</div>

---

## Start here — active builds

| Priority | Build | Source | Downloads |
| --- | --- | --- | --- |
| 1 | Base PiSound — Pi 5 ARM64 | [Base reference](https://github.com/tinker-net/RPiT3K/tree/experimental/guitar-pro) | [DEB releases](https://github.com/tinker-net/RPiT3K/releases/tag/ton3k-experimental-7) |
| 1 | Base General — ARM64 | [Unified Base](https://github.com/tinker-net/RPiT3K/tree/experimental/guitar-pro) | [DEB releases](https://github.com/tinker-net/RPiT3K/releases/tag/ton3k-experimental-7) |
| 1 | Base General — x86-64 | [Unified Base](https://github.com/tinker-net/RPiT3K/tree/experimental/guitar-pro) | [DEB releases](https://github.com/tinker-net/RPiT3K/releases/tag/ton3k-experimental-7) |
| 2 | Standalone — Windows x64 | [standalone-base](https://github.com/tinker-net/RPiT3K/tree/standalone-base) | Port pending |
| 2 | Standalone — macOS Universal | same | Port pending |
| 2 | Standalone — Linux x86-64 | same | [Desktop CI](https://github.com/tinker-net/RPiT3K/actions/workflows/base-desktop.yml) |
| 2 | Standalone — Linux ARM64 | same | [Desktop CI](https://github.com/tinker-net/RPiT3K/actions/workflows/base-desktop.yml) |
| Paused | Native — DAW plugins | [native-unified](https://github.com/tinker-net/RPiT3K/tree/native-unified) | [0.3.1 CI](https://github.com/tinker-net/RPiT3K/actions/runs/46129870555) |

The latest unified Base release is `ton3k-experimental-7` from `experimental/guitar-pro`. The older `rpi-ui` and `rpi-general` branches are preserved. The new `standalone-base` branch starts from that exact release; `native-standalone` is a superseded Native-derived prototype. Desktop Linux builds are experimental; Windows/macOS Base-derived builds remain pending. Native is frozen.

## TON3K Base — PiSound (reference)

A dedicated guitar rig for Raspberry Pi 5 and Blokas PiSound. Browser control, physical button gestures, optional hotspot, four presets and offline audio processing. Current PiSound source includes Practice Mode, smart NAM/IR library and offline backup. [Validation and rollback](docs/PROJECT_STATE.md). Published DEBs are older snapshots.

[Installation guide](README-PISOUND.md) · [Debian packages](https://github.com/tinker-net/RPiT3K/releases/tag/ton3k-experimental-7)

## TON3K Base — General Linux

A hardware-independent Linux guitar processor for ARM64 and x86-64, using configurable ALSA input/output. No PiSound driver, button or hotspot dependency. Raspberry Pi 4/5 and compatible 64-bit Linux systems.

[Installation guide](README-GENERAL.md) · [Debian packages](https://github.com/tinker-net/RPiT3K/releases/tag/ton3k-experimental-7)

## TON3K Standalone — desktop

Second development priority: a desktop application for Windows x64, macOS Universal, Linux x86-64 and Linux ARM64. PiSound defines the user interface and functional acceptance criteria. The new desktop implementation reuses the actual Base controller, UI and engine on Linux. The old JUCE/Native-derived preview is superseded. macOS and Windows require portable audio and IPC adapters.

[Desktop source](https://github.com/tinker-net/RPiT3K/tree/standalone-base) · [Desktop CI](https://github.com/tinker-net/RPiT3K/actions/workflows/base-desktop.yml)

## TON3K Native — paused

Development is paused while Base and Standalone converge. Existing plugin work is retained.

The TON3K experience inside a DAW. VST3 for Windows, macOS and Linux; AU for macOS; LV2 for Linux. Native 0.1 was tested in Cubase on Apple Silicon; 0.3.1 has successful CI builds, not yet host-validated.

[Plugin guide](vst3/README.md) · [Native downloads](#native-plugins)

---

**Development order:** Base PiSound → Base General ARM64/x86-64 → desktop Standalone → Native (paused). PiSound defines shared behavior; platform-specific code is limited to hardware/OS integration. Full convergence is a roadmap goal, not yet complete.

## Downloads

### Debian 13 / Raspberry Pi OS Trixie (64-bit)

The current published packages are experimental. Install only one variant; read the [package guide](packaging/README.md) before replacing an existing source installation.

| Edition | Target | Package |
| --- | --- | --- |
| PiSound | Pi 5 | [DEB](https://github.com/tinker-net/RPiT3K/releases/download/ton3k-experimental-7/rpi-ton3k-pisound_0.2.0.practice7_arm64-cortex-a76.deb) |
| Base General | Pi 5 | [DEB](https://github.com/tinker-net/RPiT3K/releases/download/ton3k-experimental-7/rpi-ton3k_0.2.0.practice7_arm64-cortex-a76.deb) |
| Base General | Pi 4 | [DEB](https://github.com/tinker-net/RPiT3K/releases/download/ton3k-experimental-7/rpi-ton3k_0.2.0.practice7_arm64-cortex-a72.deb) |
| Base General | ARM64 | [DEB](https://github.com/tinker-net/RPiT3K/releases/download/ton3k-experimental-7/rpi-ton3k_0.2.0.practice7_arm64.deb) |
| Base General | AMD64 | [DEB](https://github.com/tinker-net/RPiT3K/releases/download/ton3k-experimental-7/rpi-ton3k_0.2.0.practice7_amd64.deb) |

[Release notes and SHA256 sums](https://github.com/tinker-net/RPiT3K/releases/tag/ton3k-experimental-7)

### Native plugins — historical (paused)

| System | Formats | Preview 0.2 CI artifact |
| --- | --- | --- |
| macOS Universal | VST3, AU | [ZIP](https://github.com/tinker-net/RPiT3K/actions/runs/45886130025/artifacts/15149044060) |
| Windows x64 | VST3 | [ZIP](https://github.com/tinker-net/RPiT3K/actions/runs/45886130025/artifacts/15149377294) |
| Linux x86-64 | VST3, LV2 | [ZIP](https://github.com/tinker-net/RPiT3K/actions/runs/45886130090/artifacts/15149417124) |
| Linux ARM64 | VST3, LV2 | [ZIP](https://github.com/tinker-net/RPiT3K/actions/runs/45886130090/artifacts/15150145838) |

These CI artifacts require GitHub login and expire. Native release publication is a separate manual promotion step after license compliance and host validation. macOS is ad-hoc signed, not notarized; AU registration is not yet confirmed. PiPedal does not automatically display the desktop LV2 editor.

## Documentation

- [PiSound](README-PISOUND.md)
- [Base General](README-GENERAL.md)
- [Desktop Standalone](https://github.com/tinker-net/RPiT3K/tree/standalone-base)
- [Native plugins](vst3/README.md)
- [Debian packaging](packaging/README.md)
- [Architecture and source map](docs/ARCHITECTURE.md)
- [Roadmap](docs/ROADMAP.md)
- [Changelog](CHANGELOG.md)
- [Validation evidence](docs/PROJECT_STATE.md)
- [Historical source revisions](docs/SOURCE_HISTORY.md)

## Project status

PiSound is the canonical product and reference implementation. General headless Linux and desktop Standalone must converge on its UI, feature behavior, library and preset semantics. Native is paused. Existing source snapshots remain separate until regression-tested convergence. No personal captures, API credentials or commercial IRs are distributed.

## Credits and licensing

Inspired by [TONE3000 × Daisy DIY Pedal](https://github.com/tone-3000/t3k-diy-pedal). This is an independent project, not an official TONE3000 product. Original firmware, hardware and companion are preserved for provenance; [upstream README](README-DAISY.md). See [LICENSE](LICENSE), [DaisySP notices](rpi/vendor/daisysp/README.md) and [artwork notice](UI-TONE3000-LICENSE.txt). Plugin redistribution requires review of JUCE and LGPL obligations. Capture and IR rights remain with their authors.
