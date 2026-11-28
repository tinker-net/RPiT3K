# TON3K Base General — ALSA

General is the same Base application as PiSound, without Blokas provisioning. Supported targets: ARM64 Cortex-A76 (Embedded/Core automatic selection) and x86-64 (Core). Use Debian 13 / Raspberry Pi OS Trixie 64-bit. Install the matching package from [current downloads](README.md#download-and-install).

    sudo apt install ./rpi-ton3k_*.deb

Select one package only. Stop and disable a previous source service before migrating. Default web address http://localhost:8080; use SSH forwarding or configure trusted LAN access explicitly. Never expose unauthenticated controls to the Internet. Configure PCM in /etc/default/rpi-ton3k (PCM=default initially); restart rpi-ton3k.service after changes. Audio starts OFF. General has no Blokas driver, button, hotspot or power provisioning. All shared guitar functions, practice/GP reader, library and backups are retained. Input calibration must use your interface's actual ADC reference.

Data: /var/lib/rpi-ton3k/data. Use Settings backup/restore with Audio OFF. Preserve old data until physical tests pass. See [packaging guide](packaging/README.md) and [engine guide](rpi/README.md). ARM64 A76 supports Embedded v2.0.0 compatible A2 models with automatic Core fallback; slots select independently. x86 uses NAM Core. Force Core via RPIT3K_NAM_ENGINE=core if needed. Physical audio acceptance pending.
