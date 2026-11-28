# TON3K Standalone — Base-derived

This branch starts from the actual unified Base release `ton3k-experimental-7` (a5d276c), not Native. The Linux desktop package reuses the original Base engine, controller, HTML, practice decoder, score assets, library and backup services. No second frontend or plugin DSP chain is used.

## Linux (AMD64 / ARM64)
Debian 13 desktop package, independent of the headless service. Install the matching `ton3k-desktop_*.deb` with apt and launch TON3K from the applications menu or run `ton3k-desktop --device default`. For another ALSA duplex device use `--device hw:CARD=...,DEV=0`. Data defaults to ~/.local/share/ton3k-standalone. The browser window is embedded, with authenticated loopback HTTP only; no external browser is required. Audio starts OFF. ADC calibration starts unknown rather than inheriting the PiSound estimate.

PiSound hardware button, hotspot and system power operations are intentionally unavailable. System DEB updater is replaced by package manager updates. The original Base UI is served byte-for-byte. Browser compatibility and real audio acceptance are still pending; the CI tests do not establish full runtime parity.

## Windows and macOS
The same frontend and controller are the required baseline. The Base engine currently uses ALSA and POSIX file descriptors; the controller uses pass_fds, nonblocking pipes and Linux-specific scheduling. These must be abstracted with a portable audio/IPC backend (CoreAudio on macOS, ASIO/WASAPI on Windows) before those applications can be released as Base-equivalent. Do not promote the previous Native-derived preview as the new Standalone.

## Acceptance
Test every Base API/feature, including library import/move/rename, presets, tuner, Hi-Z, practice transport and score rendering, backup round trip, TONE3000 and audio device handling. Check desktop rendering and file dialogs; verify audio starts off and closes cleanly. Do not change the operational PiSound branch to satisfy desktop constraints.
