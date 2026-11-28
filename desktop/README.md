# TON3K Standalone

Base-derived desktop app, not Native. PiSound is the functional reference; the original HTML, controller behavior and production DSP chain are retained with desktop audio/IPC adaptations.

## Current public previews

- [Windows x64 ZIP and macOS Intel/Apple Silicon DMG](https://github.com/tinker-net/RPiT3K/releases/tag/standalone-portable-preview-4)
- [Linux ARM64 and x86-64 DEBs](https://github.com/tinker-net/RPiT3K/releases/tag/desktop-base-preview-17)

All built from 19bc8ef; CI and offline engine verification passed. Physical audio, browser behavior, device selection and full feature acceptance remain pending. macOS is ad-hoc signed, not notarized. Windows ZIP must be extracted before running TON3K.exe. Linux uses Debian 13 desktop dependencies; launch TON3K from applications menu or ton3k-desktop --device default.

Desktop uses Core currently; Base ARM64 A76 (PiSound and General) uses automatic Embedded/Core. No Blokas provisioning in Standalone. Linux uses ALSA; macOS/Windows use PortAudio with platform pipe adapters. Guitar Pro assets and FFmpeg are packaged. Audio starts OFF. Desktop power and DEB updater operations are intentionally unavailable. Native is frozen.

See [current download index](https://github.com/tinker-net/RPiT3K/blob/base/README.md).
