# Changelog

## Unreleased

- Build: built as C++20 (C++17 before), the standard Freesbee and its apps
  follow.

## 0.45.0

- New: first public release of Jails (`freesbee-jails`), a read-only view of
  FreeBSD jails:
  - **Universal jail list:** discovers running jails via `jls -n` and stopped jails from `/etc/jail.conf`, `/etc/jail.conf.d/`, Bastille, and AppJail, with instant search and All / Running / Stopped filters.
  - **Details & resources:** shows IP / VNET stack, FreeBSD release, ZFS dataset mapping (with **Open in Disks**), autostart status, live CPU/memory (`rctl` when readable, otherwise the sum of the jail's processes), per-jail processes (`ps -J`), and read-only `jail.conf` preview.
  - **User-policy terminal access:** opens `freesbee-terminal` with `doas`/`sudo` + `jexec` when configured by the user, or displays setup instructions otherwise.
  - **Offline demo & localization:** includes `--demo` and `--demo-empty` modes, Brazilian Portuguese (`pt_BR`) translations, integrated `F1` Help documentation, and core parser/security unit tests.
