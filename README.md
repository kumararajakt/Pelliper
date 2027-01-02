<p align="center">
  <img src="packaging/com.pelliper.Pelliper.svg" width="96" height="96" alt="Pelliper Logo" />
</p>

<h1 align="center">Pelliper</h1>

<p align="center">
  A fast, privacy-focused Linux desktop Email, Calendar, and Contacts suite built with <strong>Qt 6 / QML</strong> and backed by an out-of-process <strong>Rust daemon</strong> (<code>pelliper-daemon</code>).
</p>

<p align="center">
  <a href="https://github.com/kumararajakt/Pelliper/releases"><img src="https://img.shields.io/github/v/release/kumararajakt/Pelliper?style=flat-square" alt="Latest Release" /></a>
  <a href="https://github.com/kumararajakt/Pelliper/actions"><img src="https://img.shields.io/github/actions/workflow/status/kumararajakt/Pelliper/ci.yml?style=flat-square&label=CI" alt="CI Status" /></a>
  <img src="https://img.shields.io/badge/license-GPL--3.0--or--later-blue?style=flat-square" alt="License: GPL-3.0-or-later" />
</p>

---

## Suite Applications

Pelliper ships as three lightweight, single-instance desktop applications sharing one background sync engine:

| App | Executable | Highlights |
|---|---|---|
| **Pelliper Mail** | `pelliper` | IMAP, SMTP & JMAP, OAuth2, Thunderbird-style Unified Folders, PGP sign/encrypt/decrypt, rules & Sieve import, snooze, reply reminders, send later, undo send, OTP detection, DKIM/DMARC/SPF/BIMI badges, system tray with unread badge, `mailto:` deep linking |
| **Pelliper Calendar** | `pelliper-calendar` | Local calendars, CalDAV presets, Google Calendar OAuth sync, ICS import & RSVP, reminders, live current-date desktop/window icon |
| **Pelliper Contacts** | `pelliper-contacts` | Local address books, CardDAV, Google Contacts OAuth sync, VCF import, composer autocomplete |

Both **Pure Qt 6** (default) and **KDE / Kirigami** (`-DPELLIPER_USE_KDE=ON`) UI builds are supported from a shared QML component library.

---

## Key Features

- **Thunderbird-Style Unified Folders:** Unified Inbox, Starred, Drafts, Sent, Archive, Spam, and Trash with expandable per-account subfolders (e.g., subfolders under Trash/Inbox), plus non-common custom folders grouped per account below, and full IMAP modified UTF-7 folder name decoding.
- **Privacy & Security First:**
  - Remote images blocked by default with per-sender trust controls (including Gravatar avatar lookups).
  - Sandboxed HTML email rendering (`QtWebEngine` with JavaScript disabled, strict Content Security Policy, no local `file://` access, and an opaque-token `pelliper-cid:` allowlist for inline attachments).
  - Safe batch attachment saving with filename sanitization, directory confinement, and automatic deduplication.
  - Custom TLS certificates, PGP signing/encryption/decryption, and authentication status badges (DKIM / DMARC / SPF / BIMI).
- **Productivity & Ergonomics:**
  - Fast local + server search with search operators (`from:`, `to:`, `in:`, `before:`, `since:`, `is:`, `has:`, `subject:`) and pinned saved searches.
  - Undo send, scheduled send later, snooze, reply reminders, read receipts, automatic replies (Out-of-Office), Hunspell spell check, missing-attachment reminders, and image shrinking.
  - Multiple viewer/message windows, collapsible sidebar, comfortable/compact density, date grouping, configurable mark-as-read delay, 12h/24h clock format, and full keyboard navigation (`J`/`K`, `E`, `S`, `U`, `R`/`A`/`F`, `/`, `F6`).

---

## Installation

Pre-built packages for Linux (`x86_64`) are published on the [GitHub Releases](https://github.com/kumararajakt/Pelliper/releases) page in both **Qt** and **Kirigami** variants:

- **Flatpak:** `Pelliper-Qt-x86_64.flatpak` / `Pelliper-Kirigami-x86_64.flatpak`
  ```bash
  flatpak install --user Pelliper-Qt-x86_64.flatpak
  ```
- **Debian / Ubuntu (`.deb`):**
  ```bash
  sudo apt install ./pelliper_*.deb
  ```
- **Arch Linux (`PKGBUILD`):** See [`packaging/arch/PKGBUILD`](packaging/arch/PKGBUILD).
- **AppImage:** Download, `chmod +x`, and run directly.

---

## Building from Source

### Prerequisites

- CMake ≥ 3.20, Ninja, C++20 compiler (GCC / Clang)
- Qt 6 (`Core`, `Gui`, `Widgets`, `Qml`, `Quick`, `QuickControls2`, `Network`, `DBus`, optional `WebEngineQuick` for rich HTML rendering, optional `Test` for unit tests)
- Rust toolchain (`cargo`, `rustc`) for `pelliper-daemon`
- *(Optional, for KDE/Kirigami build)* Extra CMake Modules (`ECM`) and KDE Frameworks 6 (`Kirigami`, `I18n`, `CoreAddons`, `IconThemes`, `Notifications`, `QQC2DesktopStyle`, `DBusAddons`)

### Clone (including daemon submodule)

```bash
git clone --recursive https://github.com/kumararajakt/Pelliper.git
cd Pelliper
```

*(Optional)* Copy `.env.example` to `.env` if you want to embed Google OAuth credentials into `pelliper-daemon` at build time:

```bash
cp .env.example .env
```

### Build — Pure Qt 6 (default)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
cmake --build build --target pelliper-daemon
```

### Build — KDE / Kirigami

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DPELLIPER_USE_KDE=ON
cmake --build build -j$(nproc)
cmake --build build --target pelliper-daemon
```

### Running Locally

Point the UI at the locally built daemon binary (or place `pelliper-daemon` alongside `build/bin/pelliper`):

```bash
PELLIPER_DAEMON_BIN="$PWD/daemon/target/debug/pelliper-daemon" ./build/bin/pelliper
```

---

## License

Licensed under the **GNU General Public License v3.0 or later** (`GPL-3.0-or-later`).
