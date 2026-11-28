# TON3K

**One platform, three branches. PiSound is the reference.**

## Download and install

| Edition | Platform | Current download |
|---|---|---|
| Base PiSound | Raspberry Pi 5 + Blokas PiSound | [DEB](https://github.com/tinker-net/RPiT3K/releases/download/ton3k-experimental-8/rpi-ton3k-pisound_0.2.0.practice8_arm64-cortex-a76.deb) |
| Base General | ARM64 | [DEB](https://github.com/tinker-net/RPiT3K/releases/download/ton3k-experimental-8/rpi-ton3k_0.2.0.practice8_arm64.deb) |
| Base General | x86-64 | [DEB](https://github.com/tinker-net/RPiT3K/releases/download/ton3k-experimental-8/rpi-ton3k_0.2.0.practice8_amd64.deb) |
| Standalone | Linux ARM64 | [DEB](https://github.com/tinker-net/RPiT3K/releases/download/desktop-base-preview-4/ton3k-desktop_0.3.0.desktop4_arm64.deb) |
| Standalone | Linux x86-64 | [DEB](https://github.com/tinker-net/RPiT3K/releases/download/desktop-base-preview-4/ton3k-desktop_0.3.0.desktop4_amd64.deb) |
| Standalone | Windows / macOS | Base port pending |
| Native | DAW plugins | Frozen, not a recommended current download |

Base packages are experimental; [release and other CPU targets](https://github.com/tinker-net/RPiT3K/releases/tag/ton3k-experimental-8). The old desktop-preview-0.1 is superseded and not Base-equivalent.

## Development branches

- [base](https://github.com/tinker-net/RPiT3K/tree/base): shared engine, controller and UI. **PiSound first**, General uses the same core without Blokas dependencies.
- [standalone](https://github.com/tinker-net/RPiT3K/tree/standalone): desktop port from Base, not Native. Linux packages published; physical audio validation pending; Windows/macOS portable audio and IPC pending.
- [native](https://github.com/tinker-net/RPiT3K/tree/native): frozen plugin development (0.3.1).

## Base profiles

| | PiSound (reference) | General |
|---|---|---|
| Shared UI, library, DSP, presets, practice | Yes | Yes |
| Audio | PiSound ALSA, Pi 5 A76 | Generic ALSA ARM64 and x86-64 |
| Blokas button, hotspot, setup | Yes | No |
| Package | rpi-ton3k-pisound | rpi-ton3k |

Both are built from the same source commit with separate package profiles. See [Base packaging](https://github.com/tinker-net/RPiT3K/tree/base/packaging) and [Base workflow](https://github.com/tinker-net/RPiT3K/blob/base/.github/workflows/pisound-experimental.yml).

## History and migration

[Legacy recovery index](https://github.com/tinker-net/RPiT3K/blob/base/docs/LEGACY-REFS.md). All 16 old branch tips are preserved by verified archive tags; old branch refs are retained during migration. Existing releases remain available. Existing source installs that track an old branch must be migrated before deleting that branch. No automatic migration or destructive cleanup has been performed.

## Documentation

[PiSound](https://github.com/tinker-net/RPiT3K/blob/base/README-PISOUND.md) · [General](https://github.com/tinker-net/RPiT3K/blob/base/README-GENERAL.md) · [Standalone](https://github.com/tinker-net/RPiT3K/blob/standalone/desktop/README.md) · [Native](https://github.com/tinker-net/RPiT3K/blob/native/vst3/README.md)

## Credits and licensing

Independent open-source project inspired by TONE3000 × Daisy DIY Pedal. See [license](https://github.com/tinker-net/RPiT3K/blob/base/LICENSE). Capture and IR rights remain with their authors.
