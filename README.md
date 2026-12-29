# Turnip Vulkan for Snapdragon 685 (Adreno 610)

Automated build of **Mesa Turnip** (KGSL backend, ARM64, Android 10+)
for the Snapdragon 685 / Adreno 610, packaged in Adrenotools format
for **Winlator 11.x** and compatible forks. The repository also ships
a Magisk thermal unlocker module, GPU diagnostics, and ready-made
performance presets for 4–8 GB RAM devices.

This is upstream Mesa with no performance patches: Adreno 610 (a6xx
family) support already exists upstream, so do not expect higher FPS
than any other Turnip build of the same Mesa version. See
[`patches/README.md`](patches/README.md) for why no
"extension-unlock" patch is shipped.

## Features

- **Turnip driver package** — `libvulkan_freedreno.so` + `meta.json`,
  verified before release (ARM64, Android HAL entry point `HMI`,
  valid metadata) by `verify_driver.sh`.
- **Winlator `.wcp` package** — `package_wcp.sh` bundles the driver
  into `Turnip-SD685-Winlator11.wcp`, ready to import via Winlator's
  Contents menu. Local builds produce it automatically alongside the
  `.zip` (same contents, Adrenotools/Winlator-compatible layout).
- **Automated CI build** — `.github/workflows/build.yml` builds on
  every push to `main` (Ubuntu 24.04 + Android NDK 27.2, ccache).
  A release is cut automatically once at least 3 commits landed
  since the last `v*` tag, with `SHA256SUMS`. Force one anytime via
  Actions → **Build Turnip driver** → **Run workflow** →
  `force_release`. Before building, CI runs static checks (script
  syntax, workflow config, `meta.json` validation, probe compilation).
- **Latest Mesa preview builds** — the weekly schedule and the
  `latest_mesa` workflow option build upstream `main` and upload an
  Actions artifact without publishing a stable release. Stable
  releases continue to use the exact commit pinned in `MESA_COMMIT`.
  Treat preview builds as experimental and test them on-device first.
- **Patches folder** — `build_turnip.sh` applies `patches/*.patch`
  automatically and fails the build if a patch no longer applies.
  None are shipped by default; see `patches/README.md`.
- **Thermal unlocker** — Magisk module in `thermal-unlocker/`
  (details below).
- **GPU probe** — `vk_adreno610_probe.cpp` diagnostics (below).
- **Performance presets** — copy-paste env/DXVK configs in
  `presets/` for 4 GB and 6–8 GB devices.

## Compatibility

| Component | Supported |
|---|---|
| SoC / GPU | Snapdragon 685 / Adreno 610 (a6xx) |
| Android | 10+ (API 29+, per `meta.json` `minApi`) |
| Winlator | 11.x. Official Winlator builds may not expose a driver-import menu — use a fork with Adrenotools/"Wrapper" graphics-driver support (e.g. Winlator Bionic/Cmod) if yours does not. The same package also loads in other Adrenotools hosts (e.g. Eden). |
| Architecture | ARM64 only (`aarch64`) |

## Install (Winlator 11.x)

1. Download `Turnip-SD685-Winlator11.wcp` (or the `.zip` — identical
   contents) from [Releases](../../releases/latest). **Do not extract
   it**; Winlator imports the archive as-is.
2. In Winlator, open the **Contents** menu and import the file as a
   graphics driver (wording varies slightly by fork).
3. Select the imported "Turnip SD685 (Adreno 610)" driver for your
   container, then start the game.
4. Verify the driver is really in use: set the container environment
   variable `TU_DEBUG=startup`, launch once, and check the log for
   the Turnip startup banner. Remove the variable afterwards — it is
   a diagnostic, not a performance setting.

## Recommended settings for Snapdragon 685

### Environment presets (`presets/`)

Paste the lines from the file matching your RAM (one variable per
line, no `export`, no quotes) into the container's Environment
Variables settings. Remove a line to return to the driver default.

| Preset | File | Highlights |
|---|---|---|
| 4 GB RAM | `presets/env-4gb.txt` | `MESA_VK_WSI_PRESENT_MODE=fifo`, 512 MB shader cache, conservative DXVK thread count |
| 6–8 GB RAM | `presets/env-6-8gb.txt` | `MESA_VK_WSI_PRESENT_MODE=mailbox` (lower latency, may tear), 2 GB shader cache, `DXVK_ASYNC=1` |

Notes: `mailbox` trades possible tearing for lower latency — if it
bothers you, use `fifo`. `DXVK_ASYNC=1` only takes effect on
dxvk-async builds; stock DXVK ignores it. The Mesa shader cache
(`MESA_SHADER_CACHE_DISABLE=false`) makes first runs slower and later
runs faster; the build enables it by default. The RAM presets cap its
disk use with `MESA_SHADER_CACHE_MAX_SIZE` (512 MB for 4 GB devices,
2 GB for 6–8 GB). Cache entries can be recompiled if evicted; keep the
Winlator container's home/cache data between sessions to benefit from
warm runs. To use another persistent location, set
`MESA_SHADER_CACHE_DIR` as shown in the 4 GB preset.

### DXVK (`presets/dxvk-sd685.conf`)

Merge the file into the game's `dxvk.conf`. Key line:
`dxvk.enableAsyncPipelineCompile = true` on newer DXVK builds
(older builds use `dxvk.enableAsync`). On 4 GB devices keep
`dxvk.numCompilerThreads = 2`; 6–8 GB can raise it to 4.

### Box64

Winlator's default Box64 profile is a sane starting point. If you
tune it manually, test one change at a time per game:

- 4 GB: avoid aggressive settings that raise RAM use (e.g. large
  `BOX64_DYNAREC_BIGBLOCK`); prefer stability over peak FPS.
- 6–8 GB: the default dynarec is fine for most games; raise
  `BOX64_DYNAREC_BIGBLOCK` only for specific titles that benefit,
  and watch for crashes.
- If a game crashes or renders garbage, first reset Box64 to the
  default preset before blaming the GPU driver.

These presets are starting points, not guarantees — thermals and
per-game behaviour vary. If a container gets killed (low memory),
drop to the 4 GB preset.

## Troubleshooting graphics (`winlator-env.txt`)

Add **one** `TU_DEBUG` line at a time in the container environment,
test, then remove it. All are official Mesa options:

| Variable | Use when |
|---|---|
| `TU_DEBUG=startup` | Confirm Turnip is the active driver |
| `TU_DEBUG=sysmem` | Broken/blocky graphics (render without tiling; may be slower or faster) |
| `TU_DEBUG=noubwc` | Corrupt textures (disables UBWC compression; usually slower) |
| `TU_DEBUG=nolrz` | Missing/flickering objects (disables Low Resolution Z) |
| `TU_DEBUG=flushall` | Random artifacts (flushes caches constantly; slow, test only) |

## GPU diagnostics

`vk_adreno610_probe.cpp` prints GPU name, API/driver version,
subgroup size & operations, buffer-image granularity, queue
families, heaps/memory types, and the extension list — useful to
confirm Turnip is active and matches the Adreno 610 target
(subgroup size 64).

```bash
# needs Vulkan headers (e.g. the libvulkan-dev package)
g++ -std=c++17 vk_adreno610_probe.cpp -lvulkan -o turnip_probe
./turnip_probe
./turnip_probe --json   # JSON output for scripts/diagnostics
```

## Thermal unlocker & CPU clocks (Magisk)

`thermal-unlocker/` is a small Magisk module for SD685/Adreno 610:

- `service.sh` resets every cooling device to state 0
  (`cur_state = 0`), disabling thermal throttling.
- `cpu_clock_limit.conf` caps CPU frequency per policy
  (policy0/policy1 = 2.8 GHz, policy2/policy3 = 1.9 GHz).

Install via Magisk, then reboot.

> **Warning:** disabling thermal throttling removes the device's
> protection against overheating. Sustained use can overheat the
> SoC/battery, throttle harder later, or damage hardware. The CPU
> caps do not make this safe. Use at your own risk, keep an eye on
> temperatures, and uninstall the module if the device gets hot,
> drains unusually fast, or becomes unstable.

## Build it yourself (Arch Linux / Ubuntu)

Requirements: Android NDK, `meson` (>= 1.7), `ninja`, `glslang`,
`pkg-config`, `python-mako`, `python-yaml`, `python-packaging`,
`flex`, `bison`, `zip` (CI uses Ubuntu 24.04 + NDK 27.2.12479018).

```bash
ANDROID_NDK_HOME=/opt/android-ndk ./build_turnip.sh
# produces Turnip-SD685-Winlator11.zip and .wcp (verified, flat layout)
```

The Mesa version is pinned in `MESA_COMMIT`. To try latest Mesa
locally, set `MESA_REF=main ./build_turnip.sh`, or use the
`latest_mesa` option in Actions to get a preview artifact. Preview
builds use an upstream moving branch and are not reproducible. To
package an existing build without rebuilding:

```bash
./package_wcp.sh [stage_dir] [output.wcp]   # defaults: ./stage, ./Turnip-SD685-Winlator11.wcp
```

## How releases work

Every push to `main` is built by GitHub Actions. Once at least
**3 commits** landed since the last tag, a release is created with
the driver (`.zip` + `.wcp`), `SHA256SUMS`, `winlator-env.txt`, and
the `presets/` files. Builds use a ccache cache to speed up
subsequent runs.
