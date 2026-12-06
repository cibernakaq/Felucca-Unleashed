---
description: Post-test deployment policy for physical Android test tablets (Release-only host APK, firmware .rfm1, and companion packs)
---

# Physical Test Tablet Deployment Policy

Whenever any work or `connectedDebugAndroidTest` run finishes on a connected physical test tablet (e.g., `OPD2514` / `1b0f0788`):

1. **Remove all `debug` and `.test` Android packages** (`org.frankenlucca.studio.test` and any `debug`-signed `org.frankenlucca.studio`) before ending the task so no `DEBUGGABLE` build remains installed.
2. **Install the signed Release APK** (`.\gradlew.bat releaseApk` -> `build/release/FrankenLuccaStudio-<versionName>.apk`) on the test tablet and verify `dumpsys package org.frankenlucca.studio` shows the target `versionName` / `versionCode` without `DEBUGGABLE`.
3. **Push the latest Release `.rfm1` firmware AND all companion packages shipped with the firmware** (such as `frankenlucca_unleashed-<version>.rfm1`, `felucca_unleashed-surge_data_pack.zip`, and any future sample/expansion packs) to both `/sdcard/Documents/felucca_unleashed/` and `/sdcard/Download/` on the tablet without deleting user state folders (`States/`, `RemoteFM1/`), so manual testing always runs on the final Release stack.

# Manuals & Tutorials Craft Policy

1. **Plan Before Writing:** Outline structure, reading scope, and visual assets before editing manuals or tutorials.
2. **Concise, Engaging & Modular:** Write engaging, scannable prose focused on real current capabilities (zero internal batch/lot history). Keep each tutorial concise (~60–140 lines per part); when broad topics require depth, split them cleanly into ordered, cross-linked parts/chapters with clear progression and high-quality screenshots.

# Release Workflow & Metadata Sync Checklist

1. **Synchronize In-App & Dual-Repo `About` Metadata:** Before tagging or cutting any release, run `python tools/sync_github_about.py --target all --sync-in-app` (or `--local-only` when offline/without `gh` auth) so `firmware/src/generated/about_meta.h` (consumed by `firmware/src/ui_menu.c` and `daw/src/fl_android_native.c`) and the GitHub `About` descriptions for both `cibernakaq/Felucca-Unleashed` and `cibernakaq/RemoteFM1Android` stay synchronized with `versions.lock.json` and `core.h`/`fx.c`/`seq.c`.
2. **Verify Monotonic Version Locks:** Run `python tools/check_versions.py --target felucca` (or `--target all` with sibling `RemoteFM1Android`) to confirm `versions.lock.json`, `firmware/src/felucca.c`, and `README.md` match or advance monotonically.
