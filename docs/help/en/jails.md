# Jails

Jails inspects FreeBSD jails, their networks, ZFS datasets, resource usage, processes, and configurations on Freesbee.

## Overview

- **Sidebar:** lists running jails (`jls -n`) alongside stopped jails configured via `/etc/jail.conf`, `/etc/jail.conf.d/*.conf`, **Bastille**, or **AppJail**. Filter by **All**, **Running**, or **Stopped**, or search with `Ctrl+F`.
- **Summary Cards:** show IP / VNET mode, FreeBSD release and jail type, plus live CPU and memory: from `rctl` when it can be read (it needs administrator rights), otherwise the sum of the jail's processes, marked **(PS)**.
- **Tabs:**
  - **Overview (`Ctrl+1`):** hostname, root path, mapped ZFS dataset, manager & autostart status, IP stack, securelevel, and permissions.
  - **Processes (`Ctrl+2`):** running processes inside the selected jail (`ps -J <jid>`).
  - **jail.conf (`Ctrl+3`):** read-only view of the jail's configuration block when readable.

## Terminal Access & Disks Integration

- **Open Terminal:** launches `freesbee-terminal` running `doas jexec <jail> /bin/sh` (or `sudo`) when configured by the user. Jails never escalates privileges on its own; your `doas.conf` or `sudoers` policy controls access.
- **Open in Disks:** jumps to `freesbee-disks` to inspect the jail's ZFS dataset and snapshots.

## Keyboard Shortcuts

| Shortcut | Action |
| --- | --- |
| `Ctrl+F` | Filter jails |
| `Ctrl+1` | Overview tab |
| `Ctrl+2` | Processes tab |
| `Ctrl+3` | `jail.conf` tab |
| `Ctrl+R` / `F5` | Refresh |
| `F1` | Open Help |
| `Ctrl+Q` | Quit |
