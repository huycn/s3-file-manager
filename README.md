# S3 File Manager

A dual-panel (Commander-style) file manager for Amazon S3 and S3-compatible storage
(MinIO, Cloudflare R2, Wasabi, Backblaze B2, DigitalOcean Spaces, Ceph RGW…), for Windows,
macOS and Linux. Local folders and buckets side by side, driven from the keyboard, with a
transfer queue that survives restarts. Built with C++20 and Qt 6.

![A local folder and an S3 bucket side by side](docs/screenshots/main.png)

| Compare a folder with a bucket | Quick View, dark colors |
|---|---|
| [![Compare Panels](docs/screenshots/compare.png)](docs/screenshots/compare.png) | [![Quick View](docs/screenshots/quick-view-dark.png)](docs/screenshots/quick-view-dark.png) |
| **Object properties** | **Connections** |
| [![Properties](docs/screenshots/properties.png)](docs/screenshots/properties.png) | [![Connections](docs/screenshots/connections.png)](docs/screenshots/connections.png) |

## Features

### Panels

- Two panels, Commander-style: F3 view, F4 edit, F5 copy, F6 move, F7 new folder, F8 delete,
  Tab (or Left/Right) to switch panels, Insert/Space to select. Every key can be changed (F1); see the
  [keyboard reference](docs/keyboard.md)
- Local disk and S3 in either panel; copy and move in any direction
  (local ↔ S3, S3 ↔ S3 server-side or across connections)
- Tabs on each side (Ctrl+T new, Ctrl+W close, Ctrl+Tab next, Ctrl+Up opens the folder under
  the cursor in a new tab), restored at the next start
- Bookmarks (Ctrl+D to add, Ctrl+Shift+D to manage) and recent locations (Alt+Down), also in
  the Alt+F1 / Alt+F2 places menus
- The address bar accepts `s3://bucket/key` and pasted `https://…amazonaws.com/…` URLs
- Drag and drop between panels (Shift moves) and from the desktop file manager; dragging
  S3 items to another application downloads them to a private temporary folder first
  (up to 1 GB; only when the drag leaves the window)
- Quick View (Ctrl+Shift+Q): a dock that shows the file under the cursor: text, indented
  JSON (keys and numbers as written), CSV/TSV as a table, images and hex. Only the beginning
  is read (an S3 Range GET; Load More reads further), images up to 16 MB whole
- Internal viewer, edit-and-upload with conflict detection, copy S3 URI / HTTP URL / ARN
- Folder sizes on demand: Space on a folder (or Alt+Shift+Enter for the selected or all
  folders) counts everything below it in the background and shows the total in the Size
  column, with running totals; on S3 one flat listing of the prefix, nothing downloaded
- Command palette (Ctrl+Shift+P): type part of any command, bookmark, connection or recent
  folder to run or open it

### Transfers

- Transfer queue (Ctrl+J): several jobs and files in parallel, pause/resume/cancel,
  reorder, retry failed items, bandwidth limit
- Interrupted transfers resume after a restart (even a crash) from the last completed
  multipart part or downloaded byte
- Integrity checks (Content-MD5, ETag/MD5, size); conflict choices (overwrite, skip,
  keep both, if newer, if size differs, apply to all); include/exclude filters
- Large uploads and copies use parallel multipart transfers; paginated listings
  handle big prefixes

### S3

- Connections for Amazon S3, MinIO, Cloudflare R2, Wasabi, Backblaze B2,
  DigitalOcean Spaces or any S3-compatible endpoint; secrets in the OS keychain;
  AWS profiles (SSO, assume-role, credential_process) can be imported from `~/.aws`
- Object properties with tabs to edit metadata, tags, storage class, encryption
  (SSE-S3, SSE-KMS, SSE-C with keys in the keychain), ACLs and Object Lock, and to
  compare stored checksums with a local file; the same changes in bulk (Ctrl+E)
- Share links (presigned GET/PUT URLs, with QR code), requester-pays buckets
- Versioning: show all versions and delete markers, browse a bucket as of a point in
  time, version history (download, make current, delete, undelete); restore from
  Glacier / Deep Archive; find and abort incomplete multipart uploads
- Buckets: create and delete; Bucket Properties (Ctrl+Shift+B) for versioning, default
  encryption, lifecycle rules, CORS, policy, public access block, tags, static website,
  Object Lock and statistics (what the endpoint does not support is disabled)

### Find, compare, synchronize

- Find Files (Alt+F7): recursive search by name (wildcards or regular expression), path,
  size, date and storage class; on S3 a path prefix is filtered by the server. Results open
  in the panel, where every operation works on them (Ctrl+G goes to a file's folder)
- Compare Panels (Shift+F2): marks what is only on one side, newer, older, different or
  identical, and selects what is missing or newer on each side, ready for F5. Content is
  checked by bytes (local), ETag/MD5 and stored checksums (S3), never by downloading
- Synchronize Folders (Ctrl+Shift+S): one-way (optionally mirroring: deletes what the source
  lacks) or two-way between any two folders, local or S3. Shows a dry run first, where each
  row's action can be changed or skipped; include/exclude patterns; runs as resumable jobs
  in the transfer queue

### And also

- Errors say what to do next (expired SSO session, missing permission or KMS access, wrong
  region, clock skew…) and keep the S3 request ids: "Copy Details" in any error box, and
  View > Log (Ctrl+Alt+L) lists recent messages with filters, copy and save
- Settings (Ctrl+,): language, transfer concurrency, part sizes, bandwidth limit and
  retries, and the proxy for all connections (system, none, or manual with optional user
  name; the password is kept in the keychain). Colors follow the system's light or dark scheme
- 17 languages: English, Arabic, Bengali, Chinese (Simplified), Dutch, French, German, Hindi,
  Italian, Japanese, Korean, Malay, Polish, Portuguese, Russian, Spanish, Vietnamese
- Keyboard and screen reader friendly: every control is named and reachable with Tab;
  Ctrl+F6 moves between the panel and the open docks
- Command line: `s3fm [left] [right]` opens local folders or files, `s3://bucket/prefix` or
  S3 URLs in the panels (`s3fm --help` for the options); a file or object opens its folder
  with it selected

## Installing

Each [GitHub release](https://github.com/huycn/s3-file-manager/releases) has:

| System | Package |
|--------|---------|
| Windows 10/11 (x64) | `s3-file-manager-<version>-windows-x64.exe` installer, or the portable `.zip` |
| macOS (Apple silicon) | `s3-file-manager-<version>-macos-arm64.dmg`. Not signed by Apple: the first time, right-click the app → **Open** |
| Linux (glibc ≥ 2.35) | `s3-file-manager-<version>-x86_64.AppImage`: `chmod +x` and run |
| Linux (Flatpak) | `s3-file-manager-<version>-x86_64.flatpak`: `flatpak install --user <file>` (pulls the KDE runtime from Flathub) |
| Arch Linux | AUR: `s3-file-manager-qt6-bin` (prebuilt) or `s3-file-manager-git` (built from source) |

`SHA256SUMS` lists the checksums. The Windows installer is not code-signed either, so
SmartScreen may ask for confirmation.

### Updates

The Windows, macOS and AppImage builds check GitHub for a new release once a week and tell
you when one is out (turn it off under **Settings → General**, or check now with
**Help → Check for Updates…**). They do not update themselves: download the new version from the
release page and install it over the old one. The AUR and Flatpak packages are updated by their
package manager and do not check (built with `-DS3FM_UPDATE_CHECK=OFF`).

## Getting started

1. Start the app and open **Connections → Manage Connections…** (Ctrl+K).
2. Add a connection (pick the provider preset, or **Import AWS Profiles…** to use the
   profiles in `~/.aws`), enter the keys, press **Test Connection**, then **Open**.
3. Press Alt+F1 / Alt+F2 to switch either panel between local places and S3 connections.
4. Select files with Insert or Space and press F5 to copy them to the other panel; Ctrl+J
   shows the transfer queue.

The [keyboard reference](docs/keyboard.md) lists every default key; F1 shows the keys in use
and changes them.

## Building

### Requirements

| Dependency          | Version | Linux (Arch)                                   | Windows                      |
|---------------------|---------|------------------------------------------------|------------------------------|
| C++20 compiler      |         | GCC ≥ 13 or Clang ≥ 17                         | MSVC 2022                    |
| CMake + Ninja       | ≥ 3.25  | `cmake ninja`                                  | bundled with Visual Studio   |
| Qt                  | ≥ 6.8   | `qt6-base qt6-svg`                             | Qt online installer          |
| AWS SDK for C++ (S3)| 1.11    | `aws-sdk-cpp-core aws-sdk-cpp-s3`              | vcpkg (`vcpkg.json`)         |
| QtKeychain          | ≥ 0.14  | `qtkeychain-qt6`                               | fetched automatically        |

On Arch Linux:

```sh
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-svg qtkeychain-qt6 \
    aws-sdk-cpp-core aws-sdk-cpp-s3
```

If QtKeychain is not installed, CMake downloads and builds it (disable with
`-DS3FM_FETCH_QTKEYCHAIN=OFF`).

### Linux

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug          # unit + UI tests (integration tests skip without MinIO)
./build/debug/src/s3fm
```

Other presets: `release`, `asan-ubsan`, `ci` (warnings as errors).

### Windows

From a *x64 Native Tools Command Prompt for VS 2022*, with Qt installed and
`VCPKG_ROOT` pointing to a vcpkg checkout:

```bat
set CMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64
cmake --preset windows-vcpkg
cmake --build --preset windows-vcpkg
ctest --preset windows-vcpkg
```

vcpkg builds the AWS SDK (S3 only) from `vcpkg.json` on the first configure.

### Packages

Pushing a tag `v<version>` (matching `project(VERSION)` in `CMakeLists.txt`) runs
`.github/workflows/release.yml`, which builds every package and creates a draft release;
run the workflow by hand for a dry run. Locally:

- Windows / macOS: after a Release build, `cpack` in the build folder (NSIS installer and
  ZIP, or DMG; `cmake/Packaging.cmake`). The NSIS installer needs `makensis` on the `PATH`.
- AppImage: `packaging/appimage/build-appimage.sh` in an `ubuntu:22.04` container.
- Arch prebuilt archive: `packaging/arch/build-prebuilt.sh` in an `archlinux` container.
- Flatpak: `flatpak-builder --user --install-deps-from=flathub --install --force-clean
  build/flatpak packaging/flatpak/io.github.huycn.s3fm.yml`.

The AppImage, Flatpak and Arch archive link the AWS SDK statically
(`scripts/build-aws-sdk.sh`). App icons for Windows and macOS are generated from
`resources/icons/app.svg` by `scripts/make-icons.py`.

## Development

### Local S3 sandbox

`scripts/dev-minio.sh` runs MinIO in Podman or Docker and seeds test buckets:

```sh
scripts/dev-minio.sh start                 # http://127.0.0.1:9000, console on :9001
eval "$(scripts/dev-minio.sh env)"         # exports S3FM_TEST_* variables
ctest --preset integration                 # integration tests against MinIO
scripts/dev-minio.sh stop
```

Credentials: `s3fmadmin` / `s3fmadmin-secret`. Buckets: `s3fm-test` (sample tree),
`s3fm-versioned` (versioning on), `s3fm-locked` (object lock).

### Performance checks

`tests/perf` runs with small sizes in every test run. For the full benchmark (Release build;
timings are printed at the end):

```sh
S3FM_PERF_ENTRIES=100000 build/ci/tests/perf/tst_perf_listing    # 100k-entry folder in a panel
S3FM_PERF_FILES=10000 build/ci/tests/perf/tst_perf_transfer      # 10k-file upload
```

With the MinIO variables exported, `tst_perf_transfer` also uploads to MinIO, and
`S3FM_PERF_S3_LISTING=1` makes `tst_perf_listing` list that many real objects (uploaded once
under `perf-listing-<n>/` and kept). `S3FM_PERF_STRICT=1` fails a run that exceeds its budgets.

### Screenshots and keyboard reference

`docs/screenshots/` is made by `tests/integration/tst_screenshots.cpp` against MinIO, with
made-up content (`S3FM_SCREENSHOT_WORKDIR` is the local folder that shows in the address bar):

```sh
eval "$(scripts/dev-minio.sh env)"
TZ=UTC S3FM_SCREENSHOT_DIR=$PWD/docs/screenshots S3FM_SCREENSHOT_WORKDIR=/tmp/demo \
    QT_QPA_PLATFORM=offscreen build/debug/tests/integration/tst_screenshots
```

`docs/keyboard.md` is generated from the default shortcuts; `tst_keyboarddoc` fails when it is
out of date, and `S3FM_UPDATE_DOCS=1 build/debug/tests/ui/tst_keyboarddoc` rewrites it.

### Minimum Qt check

Linux CI builds with Arch's current Qt; only the Windows job uses the minimum supported
version (6.8). To catch newer-Qt APIs before pushing, build and run the unit + UI tests
against that version in a container (Podman or Docker; Qt is cached between runs):

```sh
scripts/check-qt-min.sh        # all errors in one pass; logs in build/qt-min/
```

### Code style

```sh
cmake --build --preset debug --target format        # clang-format in place
cmake --build --preset debug --target format-check
cmake --build --preset debug --target tidy          # clang-tidy (needs run-clang-tidy)
```

### Logging

Each module has a Qt logging category (`s3fm.core`, `s3fm.s3`, `s3fm.transfer`,
`s3fm.connections`, `s3fm.ui`). Enable debug output with, for example:

```sh
QT_LOGGING_RULES="s3fm.*.debug=true" ./build/debug/src/s3fm
```

Set `S3FM_AWS_TRACE=1` to enable the AWS SDK's own trace log. It records request headers,
which include signatures, session tokens and SSE-C keys, so it goes to a new private folder
in the temp directory (printed on stderr at startup) and is never deleted by the program:
remove it when you are done.

## Security

- **Secrets** (secret access keys, session tokens, SSE-C keys) are kept in the system keychain
  (Secret Service/KWallet, Windows Credential Manager, macOS Keychain). If the keychain is not
  available, saving fails; they are never written to a file. The settings file holds only
  non-secret connection details (endpoint, region, access key ID, AWS profile name). Profiles
  imported from `~/.aws` refer to the profile by name and copy no keys.
- **Logs** (stderr and View > Log) never contain secrets or presigned URLs. Error details carry
  S3 request ids. The program writes no log files of its own and no crash dumps.
- **Proxy** passwords are kept in the keychain too; the settings file holds only the proxy
  address and user name.
- **TLS** certificates are verified by default; a connection can turn this off or name its own
  CA bundle. The connection editor warns when verification is off or the endpoint uses `http://`,
  and rejects endpoint URLs with a user name or password in them.
- **Temporary files** — copies opened for viewing or editing, drag exports, and files staged for
  copies between connections — are in folders only you can open (0700 on Unix), and copies for
  viewing, editing and staging are 0600. On Windows the per-user `%TEMP%` and `%LOCALAPPDATA%`
  already restrict access. Temporary folders are removed when the program exits; after a
  crash, the next start removes them (copies opened for editing only after a week without
  changes, as they may hold edits that were never uploaded). Unfinished transfer jobs are kept
  in a private folder below the app data directory so that they can resume.
- **Core dumps** made by the operating system may contain secrets held in memory, as for any
  program that uses them; the program does not disable them.

## License

[MIT](LICENSE)
