# Flo

**F**ile manager, **L**ight, l**O**w memory.

Flo is just a file manager made to my taste. It is an experiment in
**ultra-low resource use**, nothing more: how small and quiet a full,
everyday file manager can be. It is also where I try out my toolkit for
Omarchy apps,
[lib-fltk-omarchy](https://github.com/avillagran/lib-fltk-omarchy).
It isn't a product and doesn't try to replace anything; I use it daily,
and it is here in case it's useful to someone.

### Install

```sh
curl -fsSL https://raw.githubusercontent.com/avillagran/flo/main/install.sh | sh
```

Installs the latest verified release into `~/.local` on Linux (`x86_64` and
`aarch64`, built and attested by GitHub Actions on Ubuntu 24.04 for it and
newer distributions such as Arch) or `/Applications/Flo.app` on macOS. See
[Binaries](#binaries) for runtime dependencies and options.

![A 30 second tour of Flo in a folder of Torres del Paine photos: groups, grid with thumbnails, list, columns, the Space map going into a folder and back, and the commands palette](docs/screenshots/flo-tour.gif)

[![A 25 second video of Flo with live memory figures](docs/video/flo-poster.jpg)](docs/video/flo.mp4)

The sample photos are of Torres del Paine, Chile, from Wikimedia Commons
(CC0, CC BY and CC BY-SA); authors and licenses in
[docs/video/CREDITS.md](docs/video/CREDITS.md).

| | |
|---|---|
| ![Grid with thumbnails](docs/screenshots/grid.png) | ![Space map](docs/screenshots/space.png) |
| ![Dual pane](docs/screenshots/dual.png) | ![Commands palette](docs/screenshots/commands.png) |
| ![Preferences](docs/screenshots/preferences.png) | ![The app icon in six Omarchy themes](docs/screenshots/omarchy-icons.png) |

### What "low" means here

Measured on **v0.0.3** (2026-12-18, Release build, static FLTK 1.4.5), PSS
from `/proc/PID/smaps_rollup` and cgroup v2 peak accounting:

| Where | PSS |
|---|---|
| Private Xvfb, 1× screen, X11: Home / 50 photos / 20k files | ~10.8–11.6 MiB |
| Live Hyprland Wayland (x86_64, 1×): 50 files / 2k cold media / 100k files | 18.2 / 24.6 / 34.1 MiB (0 MiB GPU/VRAM) |
| Live Hyprland Wayland (Apple Silicon M2, 2× Retina, 16 KiB pages): 50 / 2k / 100k | 41.1 / 45.6 / 52.7 MiB (0 MiB GPU/DRM) |
| 1,000,000-file search index (full in-memory index, all 3 hosts) | 24.2–25.0 MiB |
| CPU while idle | ~0.1 % (0.04 s in 30 s) |
| Binaries (stripped, x86_64 / aarch64) | 2.59 MB + 76 KB / 2.90 MB + 128 KB |

At 2× scale on Apple Silicon, most of the Wayland figure is the window
surface itself: each 1100×760 window buffer is about 13 MiB at 2× scale, and
16 KiB pages round allocations up. More detail in
[File Manager Benchmark](#file-manager-benchmark) and [Memory](#memory).

## File Manager Benchmark

![File Manager Benchmark — Flo 0.0.3 vs Linux File Managers](docs/benchmarks/filemanager-benchmark.png)

All direct head-to-head runs compare **Flo 0.0.3** and **Flea 0.5.2** on the
same machines in live Hyprland Wayland sessions, using isolated `HOME`/`XDG_*`
profiles, systemd cgroup v2 memory accounting, 3 interleaved fresh runs per
workload (median reported), and GPU/DRM memory tracking (`nvidia-smi` on
NODE, `/proc/<pid>/fdinfo` DRM allocations on Asahi).

| Host & Workload | First Window (Flo / Flea) | Settled (Flo / Flea) | Total RAM: PSS + GPU (Flo / Flea) | CPU Time (Flo / Flea) |
|---|---:|---:|---:|---:|
| **NODE** (Ryzen 9 5900X · 32 GiB · ext4 · 1×) — 50 files | **88.0 ms** / 418.4 ms | **584.9 ms** / 1,430.6 ms | **18.2 MiB** / 183.8 MiB | **0.096 s** / 0.675 s |
| **NODE** — 100,000 files (List) | **74.6 ms** / 390.0 ms | **569.6 ms** / 1,462.6 ms | **34.1 MiB** / 186.8 MiB | **0.457 s** / 0.725 s |
| **NODE** — 2,000 media (cold thumbnails) | **69.1 ms** / 361.3 ms | **564.3 ms** / 1,380.8 ms | **24.6 MiB** / 189.2 MiB | **0.173 s** / 0.747 s |
| **Mac Lab `m2air15`** (M2 · 8 GiB · btrfs · 2×) — 100,000 files | **84.1 ms** / 132.9 ms | **584.9 ms** / 1,149.7 ms | **52.7 MiB** / 157.9 MiB | **0.218 s** / 0.267 s |
| **Mac Lab `m2air15`** — 2,000 media (cold thumbnails) | **110.3 ms** / 127.4 ms | **585.3 ms** / 1,148.1 ms | **45.6 MiB** / 162.0 MiB | **0.206 s** / 0.321 s |
| **Mac Lab `m2pro14`** (M2 Pro · 16 GiB · btrfs · 2×) — 100,000 files | **72.5 ms** / 137.6 ms | **575.0 ms** / 1,178.6 ms | **54.6 MiB** / 187.6 MiB | **0.287 s** / 0.296 s |
| **Mac Lab `m2pro14`** — 2,000 media (cold thumbnails) | **104.3 ms** / 168.1 ms | **588.2 ms** / 1,175.8 ms | **49.1 MiB** / 187.2 MiB | **0.251 s** / 0.476 s |

**1,000,000-file search** (identical 1,000,000-entry directory tree, 3 interleaved runs per host, median):

| Host | First Result (Flo / Flea) | Full 1M Index (Flo / Flea) | Hot 2nd Keystroke (Flo / Flea) | Indexed PSS (Flo / Flea) |
|---|---:|---:|---:|---:|
| **NODE** (ext4) | **11.4 ms** / 47.5 ms | **45.3 ms** / 186.1 ms | **0.26 ms** / 1.26 ms | **24.2 MiB** / 74.0 MiB |
| **Mac Lab `m2air15`** (btrfs) | **18.8 ms** / 78.0 ms | **21.5 ms** / 153.5 ms | **0.07 ms** / 0.79 ms | **25.0 MiB** / 75.9 MiB |
| **Mac Lab `m2pro14`** (btrfs) | **16.0 ms** / 133.0 ms | **34.2 ms** / 220.1 ms | **0.17 ms** / 1.07 ms | **24.7 MiB** / 75.9 MiB |

*Notes:* Flo allocates **0 MiB GPU/DRM** memory because it renders through CPU Cairo/Wayland surfaces; Flea's GPU-accelerated renderer adds ~32 MiB VRAM on NODE and ~75–104 MiB DRM memory on Asahi Apple Silicon. On NODE with `plocate` available, Flo's trigram literal query returns in **4.4 ms**; streaming walk without building an index uses **2.0–2.7 MiB PSS**. Dashed reference lines in the chart above (`Dolphin`, `Folio`, `Nautilus`, `Nemo`, `PCManFM`, `Strata`, `Thunar`, `nd`, `fff`, `FSearch`, and Flea's Intel UHD 630 baseline) are taken directly from Flea's published 2026-12-18 benchmark report (`docs/bench/0.5.2-20261218.md`).

Flo started as the C++ successor of **Files**
([avillagran/files-rust](https://github.com/avillagran/files-rust)), the
Rust file manager for Omarchy, and keeps Files' identity: its window
(header with path chips and compact view buttons, tab strip, 52 px rail,
inspector, status bar), its views (Groups, List, Grid, Columns and the Space
treemap), its keys and its wording. Flo rebuilds it in plain C++17 on
[FLTK](https://www.fltk.org) 1.4 to start fast, stay small and build in
seconds.

![Files (left) and Flo (right) in the same folder](docs/screenshots/files-vs-flo/groups.png)

## From Rust to C++

Files proved that a full file manager fits in about 19 MiB, but each Rust
project carried gigabytes of build output and long release builds. Flo
keeps the app and drops the weight: CMake, a build folder of a few
megabytes, FLTK linked statically.

Its toolkit moved the same way:
[avillagran/lib-fltk-omarchy](https://github.com/avillagran/lib-fltk-omarchy)
(C++), from
[lib-fltk-omarchy-rust](https://github.com/avillagran/lib-fltk-omarchy-rust),
whose look (Files' look) it carries.

For desktop standards and plumbing (the freedesktop thumbnail cache and
trash, GTK bookmarks, Recents, `org.freedesktop.FileManager1`, GVfs/SFTP and
the tailnet, MTP) Flo follows Omarchy's
[Folio](https://github.com/omacom/folio). One deliberate exception: the
**icons** follow Folio's line (its line glyphs, flat folder and per-type
icons, through the toolkit's Folio icon style; MIT, Copyright (c) 2026
David Heinemeier Hansson). Layout, keys and wording stay Files'.

## Status

Usable, with Files' everyday features; see
[docs/FILES-PARITY.md](docs/FILES-PARITY.md) for what is done, what comes
next and what is left out of this phase.

- **Window** (`src/ui/`, on the
  [lib-fltk-omarchy](https://github.com/avillagran/lib-fltk-omarchy)
  toolkit): Files' header (back/forward/up, path chips, Search, Edit path,
  Groups, List, Grid, Space, Columns, Inspector, Actions, Preferences; a
  label on hover, the shortcut after a rest), tabs (Ctrl+T, Ctrl+W,
  Ctrl+Shift+T, Ctrl+Tab), the expandable rail (Files' places and
  bookmarks, reordered by dragging, Recents, drives with eject, the
  Network section with "Connect…", connected locations and tailnet
  machines, the trash), the views
  (Ctrl+1 Groups, 2 List, 3 Columns, 4 Space, 5 Grid), the inspector
  (Ctrl+Alt+I) with automatic folder sizes (Ctrl+Space recalculates), the
  status bar with live PSS, type-to-filter (`*.pdf`, `ext:md`, `type:dir`,
  `!draft`), the omnibar (Ctrl+L: a path, `>command` or `:place`), the
  commands palette (Ctrl+Shift+P), recursive search (Ctrl+Shift+F), the dual
  pane (F9, F5/F6 to the other pane), Actions (F10) and Preferences
  (Ctrl+,) menus, the context menu, Insert / Ctrl+I / Ctrl+Shift+A
  selection tools, F2 rename, F7 new folder, Ctrl+N new file, drag and
  drop (files dragged out reach other apps as `text/uri-list`), the SFTP password prompt, file operations with progress, conflict
  prompts and undo, and F1 for every shortcut. The live Omarchy theme and
  font apply throughout; the icons are Folio's line icons. Flo's own app
  icon follows the theme too: it ships templates for Omarchy's Papercraft
  and Arcade icon sets and writes them to `~/.config/omarchy/icons` at
  start (a template without its `flo-icon` line is yours and stays).
- **Narrow windows**: the header's buttons fold by priority into one
  button that drops the rest down as a column (hover, click or Preferences
  → View → Change view), the path chips always show the current folder,
  and the status bar gives way by priority without overlapping
  ([screenshots](docs/screenshots/narrow/)).
- **Connect to server** ("Connect…" in the rail): servers found on the
  network (GVfs, Avahi, smbclient, whichever are installed; no root),
  recent servers and an address field, mounted through GVfs.
- **Text previews**: text and code files show their first lines on a small
  page in the thumbnail slot (List, Grid, inspector).
- **File chooser for other programs**: `flo --portal` is an
  xdg-desktop-portal FileChooser backend (Open, Save, Save several), set up
  at user level from Preferences → Default applications; see
  [docs/PORTAL.md](docs/PORTAL.md).
- **Default applications** (Preferences): use Flo as the default file
  manager and as the file chooser, each confirmed and reversible.
- **Preview** (Space) runs as its own process, `flo preview PATH`, so
  decoding a large picture never grows the main window.
- **flo-core** (`src/core/`, no FLTK): folder listing off the UI thread
  with natural order, live reload, Files' name filter, folder sizes without
  following links, search (plocate, then a live walk), the shared
  freedesktop thumbnail cache with sandboxed `flo-thumbnailer` workers, file
  operations that never overwrite (copy, move, paste, duplicate, rename, new
  folder, compress, extract) with undo and redo, the freedesktop trash,
  GNOME/KDE clipboard formats, places (Home and the XDG folders, GTK bookmarks,
  Recents, drives), tailnet machines over SFTP, Dropbox status,
  `org.freedesktop.FileManager1`, and settings.
- **CLI** for scripts and agents, no display needed:
  `flo list|info|thumbnail|trash|restore [--json] PATH`.

See [docs/CORE.md](docs/CORE.md), [docs/THUMBNAILS.md](docs/THUMBNAILS.md)
and [docs/FILES-PARITY.md](docs/FILES-PARITY.md).

Files (left) and Flo (right), from
[docs/screenshots/files-vs-flo/](docs/screenshots/files-vs-flo/):

| | |
|---|---|
| List | ![List](docs/screenshots/files-vs-flo/list.png) |
| Grid | ![Grid](docs/screenshots/files-vs-flo/grid.png) |
| Columns | ![Columns](docs/screenshots/files-vs-flo/columns.png) |
| Space | ![Space](docs/screenshots/files-vs-flo/space.png) |
| Dual pane (F9) | ![Dual pane](docs/screenshots/files-vs-flo/dual.png) |
| Actions (F10) | ![Actions](docs/screenshots/files-vs-flo/actions.png) |
| Rail | ![Rail](docs/screenshots/files-vs-flo/rail.png) |

More of Flo alone in [docs/screenshots/](docs/screenshots/): drives and
network, the SFTP prompt, rename, conflict, trash, undo, empty folder,
shortcuts and the preview; the narrow header at 420, 800 and 1900 px
(`narrow/`), the Connect dialog, Default applications with "Use Flo for
everything" (`preferences-defaults.png`), a filter with no matches and the
same glob searched in the subfolders (`filter-no-matches.png`,
`search-glob.png`), the file chooser (`picker-open.png`, `picker-save.png`),
Folio's icons before and after (`folio-icons/`), and Flo's app icon in six
Omarchy themes, Papercraft and Arcade (`omarchy-icons.png`).

## Memory

PSS and RSS from `/proc/PID/smaps_rollup` (`tools/measure-mem.sh`), release
build, FLTK linked statically, in a private Xvfb (1100x700 window, X11
backend, no session bus), Tokyo Night, with the fixture home of
`tools/gui-session.sh` (a folder of 50 photos, 1600x1200 JPEG). Measured
2026-11-11 before (5b0724c, the Folio-look window) and after the Files
look, in the same session:

| State | before | after |
|---|---|---|
| Home folder, idle | 13.5 MiB | 14.6 MiB |
| Photo folder, first screen of thumbnails (Groups after; grid before) | 15.8 MiB | 15.0 MiB |
| Same folder in the Grid view | — | 16.3 MiB |
| After the Grid and 30 s idle in Groups | — | 16.6 MiB |

Files itself, in the same states and session, shows 19 to 22 MiB in its
own PSS footer. The new window costs about 1 MiB at rest (the tab strip,
rail, inspector, status bar and the folder-size worker) and nothing in a
folder of photos, where the 38 px rows draw smaller thumbnails than the
old grid. Text uses one face of the Nerd Font: a second (bold) face would
add about 0.5 MiB. Scaled thumbnails are capped at 4 MiB (about 115
tiles), so a bigger folder of photos doesn't grow past that.

Reported separately (child processes, gone when idle):

| Process | PSS | RSS |
|---|---|---|
| `flo-thumbnailer` worker, while making thumbnails (up to 4; exit after 20 s idle) | ~1.0 MiB each | ~7.7 MiB each |
| `flo preview` showing a 1600x1200 photo (exits when closed) | 23.7 MiB | 40.5 MiB |

For reference: a bare FLTK window is about 9 MiB.

### Size, PSS and large-folder pass (vs. v0.0.2)

Measured 2026-12-04 on the same x86_64 machine (Release build, static FLTK
1.4.5, private Xvfb 1440×900 via `tools/gui-session.sh`, plus a synthetic
20,000-file folder), comparing v0.0.2 (`ccf2a4b`) against the current build:

| Metric | v0.0.2 (`ccf2a4b`) | Now | Change |
|---|---:|---:|---:|
| `flo` binary (stripped) | 7.0 MB | 2.8 MB | −60% |
| `flo` `.text` / `.rodata` | 4.11 MiB / 2.04 MiB | 1.72 MiB / 0.57 MiB | −58% / −72% |
| `flo-thumbnailer` binary (stripped) | 260 KB | 64 KB | −75% |
| Direct shared libraries (`DT_NEEDED`) | 34 (11 unused) | 23 (0 unused) | −11 libs |
| Home idle PSS (initial / after trim) | 13.5 MiB / 12.8 MiB | 11.4 MiB / 11.1 MiB | −16% / −13% |
| `flo` binary pages in RAM (Home idle) | 4.63 MiB | 2.38 MiB | −49% |
| 50-photo folder PSS (Groups / Grid) | 13.5 MiB / 13.6 MiB | 11.5 MiB / 11.6 MiB | −15% |
| 20,000-file folder PSS (GUI, after 2.5 s) | 13.5 MiB | 10.8 MiB | −20% |
| `sizeof(flo::Entry)` | 104 B | 80 B | −23% |
| `sort_entries(kind)` on 20k files | 20.5 ms | 8.1 ms | 2.5× faster |
| `NameFilter` on 20k files (`item_12*.jpg` / `1234` / `ext:jpg,png`) | 1.05 / 1.37 / 0.91 ms | 0.42 / 0.24 / 0.26 ms | 2.5–5.7× faster |

What drove the numbers down:

- **Compressed i18n catalogs**: all 50 translation JSONs are minified and
  compressed at build time with `zlib` level 9 against a shared English-key
  dictionary (1.92 MiB → 422 KiB in `.rodata`); only English and the active
  language are decompressed on demand.
- **Smaller code and clean links**: `-Os` + `-flto=auto`,
  `-ffunction-sections -fdata-sections -Wl,--gc-sections`,
  `-fno-exceptions -fno-asynchronous-unwind-tables` (with hot listing,
  sorting, filtering and thumbnail loops kept at `-O2`), and
  `-Wl,--as-needed`, which drops unused direct dependencies (`libEGL`,
  `libwayland-egl`, `libGLdispatch`, `libSM`, `libICE`, `libXft`,
  `libpangoxft`, etc.).
- **Allocator and cache bounds**: `M_ARENA_MAX=2` and
  `M_TRIM_THRESHOLD=64 KiB` alongside `M_MMAP_THRESHOLD=64 KiB`, deferred
  initial network polling so startup paints first, startup `trim_soon()`,
  and bounded thumbnail metadata maps.
- **Large-folder fast paths**: an 8-byte `CompactString` for symlink
  targets, a thread-local MIME extension cache, zero-allocation kind
  sorting and name filtering on `std::string_view`, move-only listing
  delivery, and O(N) 4-bucket age grouping in Groups view with a single
  `day_midnight()` call instead of sorting with `localtime_r`/`mktime` per
  comparison.

The tour and the video come from `tools/demo-video.sh COLORS_TOML`: the same
private Xvfb session, recorded with ffmpeg while it samples Flo's PSS every
200 ms into `mem.tsv`. On a real Omarchy desktop at 2× scale (Wayland,
aarch64 with 16 KiB pages) Flo measures about 46 MiB PSS, of which about
24 MiB is anonymous memory, mostly the window buffers at that scale.

## Binaries

Install the latest release (`x86_64` or `aarch64`, built and attested by
GitHub Actions on Ubuntu 24.04 for it and newer distributions such as
Arch):

```sh
curl -fsSL https://raw.githubusercontent.com/avillagran/flo/main/install.sh | sh
```

The script picks your architecture, verifies the `.sha256` checksum (and
GitHub build provenance when `gh` is logged in) and installs into
`~/.local` (override with `FLO_PREFIX`, or pass a tag like `v0.0.3`).

Runtime libraries: GLib, cairo, pango, fontconfig, libdecor, Wayland,
libxkbcommon, X11 (`Xinerama`, `Xcursor`, `Xfixes`), libpng, libjpeg-turbo
and zlib; `bsdtar` for compress and extract. Then Preferences →
Default applications → "Use Flo for everything" makes it the file manager,
the file chooser and, on Omarchy, what Super+Shift+F opens.


## Plugins

Optional integrations live outside the `flo` binary and are downloaded on demand from GitHub Releases (with SHA-256 verification) via **Preferences → Plugins…** or the CLI:

```sh
flo plugin list
flo plugin install timecapsule   # Apple Time Capsule (legacy SMB1/NT1 via FUSE3, no sudo)
flo plugin install gdrive        # Google Drive mount + scheduled folder sync (via rclone)
flo plugin remove <id>
```

## Building

Requires CMake 3.16+, a C++17 compiler, GLib/GIO, libpng and libjpeg-turbo,
plus `bsdtar` (libarchive) at runtime for compress and extract. FLTK 1.4 is
a build-time dependency only: the `flo` binary links `libfltk.a` statically
by default, so the fltk package isn't needed at runtime
(`-DFLO_SHARED_FLTK=ON` links the shared library instead).

```sh
git submodule update --init
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

To install as a package, `cd packaging && makepkg -si` (desktop entry for
`inode/directory`, icon, `flo` and `flo-thumbnailer`, and the file chooser's
`flo.portal` and D-Bus service, used only when a portals.conf names Flo). The package builds
cleanly with `BUILDDIR`, `PKGDEST` and `SRCDEST` pointing into `build/`
(checked 2026-11-11: a 1.5 MiB `flo-0.1.0-1-x86_64.pkg.tar.zst` with all
translations, FLTK
linked statically, every library the binaries load covered by `depends`).

### Checking the window

`tools/gui-session.sh start` runs Flo in a private Xvfb inside bubblewrap
with fixture data (a home with 50 photos) and prints the run directory;
`tools/xdrive.py` sends keys and clicks and takes screenshots there, and
`tools/gui-session.sh stop RUN_DIR` stops it. Nothing touches your home.
`FLO_SESSION_SETUP=tools/session-fixtures.sh` adds a removable drive, an
SFTP stand-in, fake `tailscale`/`dropbox-cli`/`localsend` that only log,
and private applications; `FLO_SESSION_BUS=1` gives the session a private
D-Bus for `org.freedesktop.FileManager1`. `FLO_SESSION_APP` runs another
binary in the same kind of session (Files, for comparisons) and
`FLO_SESSION_THEME` copies an Omarchy `colors.toml` in.
`tools/side-by-side.sh FILES_BINARY COLORS_TOML` takes the Files/Flo pairs
in `docs/screenshots/files-vs-flo/`, `tools/flo-shots.sh COLORS_TOML` the
rest; `tools/narrow-shots.sh` the narrow header, `tools/feature-shots.sh`
the Connect dialog, Default applications and the icons, and
`tools/portal-check.sh` checks the file chooser end to end against the
system's xdg-desktop-portal in a private bus.

Tests run in a fresh private directory under `build/test-runs/` with their
own `HOME`, `TMPDIR` and XDG directories; they never touch your files.

## License

MIT. See [LICENSE](LICENSE). The icons come from the toolkit: Folio's
line icons (MIT, Copyright (c) 2026 David Heinemeier Hansson) and Lucide
(ISC); their notices are in the toolkit's `third_party/`.
