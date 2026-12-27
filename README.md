# Jails

Inspect FreeBSD jails, networks, ZFS datasets, resource usage, and processes on the [Freesbee](https://github.com/freesbee-desktop/freesbee) desktop.

![Jails screenshot](docs/screenshots/jails.png)

## Features

This first version is a read-only jail viewer for FreeBSD that never asks for a password:

- **Universal jail discovery:** lists all running jails via `jls -n` regardless of manager, plus stopped jails configured in `/etc/jail.conf`, `/etc/jail.conf.d/*.conf`, **Bastille**, and **AppJail**, clearly labeling each jail's owner.
- **Search & quick filters:** filter by **All**, **Running**, or **Stopped**, or search by name, IP, release, manager, or ZFS dataset (`Ctrl+F`).
- **Network, ZFS, and `rctl` overview:** shows IP / VNET details, FreeBSD release, thin/thick type, autostart status, mapped ZFS dataset (with **Open in Disks**), and live CPU / memory usage: from `rctl` when it can be read (root only), otherwise the sum of the jail's processes from `ps`.
- **Processes & `jail.conf` inspection:** browse processes running inside any active jail (`ps -J <jid>`) and inspect its read-only `jail.conf` block.
- **Direct terminal access (user-policy):** when `doas` or `sudo` is configured by the user, **Open Terminal** launches `freesbee-terminal` running `doas jexec <jail> /bin/sh` (or `sudo`).
- **Desktop integration:** built on `Freesbee.UI`, follows light and dark themes, ships with `pt_BR` translations, and opens integrated `F1` Help documentation.

## Building

### FreeBSD 15

```sh
pkg install cmake ninja git pkgconf qt6-base qt6-declarative qt6-tools
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

To build against local checkouts of Freesbee and Mahina:

```sh
cmake -B build -G Ninja \
  -DFETCHCONTENT_SOURCE_DIR_FREESBEE=/path/to/freesbee \
  -DFETCHCONTENT_SOURCE_DIR_MAHINA=/path/to/mahina
cmake --build build
```

## Usage

```sh
./build/freesbee-jails                       # Inspect local FreeBSD jails
./build/freesbee-jails --demo                # Offline sample Bastille + jail.conf host
./build/freesbee-jails --demo --tab processes # Open directly on the Processes tab
./build/freesbee-jails --demo-empty          # Preview the empty-host onboarding view
```

## Shortcuts

- `Ctrl+F` — Filter jails
- `Ctrl+1` — Overview tab
- `Ctrl+2` — Processes tab
- `Ctrl+3` — `jail.conf` tab
- `Ctrl+R` / `F5` — Refresh
- `F1` — Open Help
- `Ctrl+Q` — Quit

## Changelog

See [CHANGELOG.md](CHANGELOG.md).

## Security

> [!IMPORTANT]
> Please do not report security problems in public issues: email
> security@freesbee.dev instead. See [SECURITY.md](SECURITY.md).

## License

BSD-2-Clause. See [LICENSE](LICENSE).
