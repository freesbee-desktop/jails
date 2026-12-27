# Security

## Reporting a problem

Please do not report security problems in public issues or pull requests.
Write to **security@freesbee.dev** instead, with what you found, how to
reproduce it, and the Jails version or commit. You will get an answer within
a week. Once a fix is out, the problem is described in the release notes, with
credit to you if you want it.

Freesbee is a one-person project for now: there is no bug bounty.

## Supported versions

Only the latest release, and the `main` branch, get security fixes.

## Threat model and boundaries

This version of `freesbee-jails` is strictly read-only and runs as an unprivileged
user process with no network access, no shell invocation, and no built-in
privilege escalation.

- **No shell invocation or PATH reliance for inspection:** on FreeBSD, jail
  state is collected using fixed absolute paths (`/usr/sbin/jls`, `/bin/ps`,
  `/usr/bin/rctl`, `/sbin/zfs`, `/usr/sbin/sysrc`) via `QProcess` with
  explicit argument lists.
- **Strict jail name validation:** every jail name is validated against
  `^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$` (rejecting leading hyphens, `..`,
  slashes, whitespace, and shell metacharacters) before use in `rctl` or
  `jexec` arguments.
- **Confined read-only config inspection:** configuration reads are capped at
  64 KiB, refuse symbolic links, and are restricted to an allowlist of
  standard FreeBSD jail directories (`/etc/jail.conf`, `/etc/jail.conf.d/`,
  `/usr/local/bastille/jails/`, `/usr/local/appjail/jails/`).
- **User-controlled terminal policy:** `freesbee-jails` does not grant root
  access inside a jail. **Open Terminal** only launches `freesbee-terminal`
  with `/usr/local/bin/doas /usr/sbin/jexec <jail> /bin/sh` (or `sudo`) when
  the user has already configured `doas` or `sudo`; otherwise the button is
  hidden and configuration instructions are shown.
- **Plain-text rendering and input sanitization:** jail names, hostnames,
  process command lines, and `jail.conf` contents are treated as untrusted,
  stripped of control and bidirectional override characters, and rendered
  exclusively with `Text.PlainText`.
- **External links:** `freesbee-jails` makes no network requests of its own.
  Documentation and About links accept only `https://` URLs with a non-empty
  host, no embedded credentials, and no control characters.
- **Future write operations:** lifecycle actions (`start`, `stop`,
  `restart`, `autostart`, `create`, `destroy`) will be routed through
  `freesbee-helperd` using each jail's owning manager rather than running
  `freesbee-jails` as root.
