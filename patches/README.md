# Patches

`build_turnip.sh` automatically applies every `patches/*.patch` (in glob
order) right after checking out the pinned Mesa commit in `MESA_COMMIT`.
A patch that fails to apply **fails the whole build** on purpose, so a
stale patch can never be silently skipped.

## No extension-bypass patch is shipped (on purpose)

Upstream Mesa Turnip already enables the Vulkan extensions that the
Adreno 610 (a6xx family) hardware actually supports, gating them per GPU
id/chip id. Forcing extensions on by patching those checks would make
the driver *advertise* features the GPU does not have; games that trust
the advertised list then crash or corrupt rendering instead of falling
back to a supported path. That is why this repo does **not** ship an
"unlock all extensions" patch.

The build flags that matter are already set in `build_turnip.sh`:

- `-Dvulkan-drivers=freedreno -Dfreedreno-kmds=kgsl` — Turnip on the
  KGSL kernel driver used by Android/Winlator devices.
- `-Dplatforms=android -Dplatform-sdk-version=29 -Dandroid-stub=true` —
  Android Vulkan HAL entry points (`HMI`) so Adrenotools/Winlator
  loaders can load the library.
- `-Dshader-cache=enabled` — on-disk shader cache (see `presets/`).

Rendering glitches on a610 that have known runtime workarounds are
handled with `TU_DEBUG` flags instead of source patches; see
[`../winlator-env.txt`](../winlator-env.txt) (`sysmem`, `noubwc`,
`nolrz`, `flushall`). Runtime flags are reversible per container,
whereas a source patch would affect every user of the build.

## Adding a patch

1. Make the change in a Mesa checkout at the commit in `MESA_COMMIT`.
2. Export it: `git format-patch -1` (or hand-write a unified diff
   against that commit; keep it minimal and focused).
3. Drop it in this folder as `NNNN-short-name.patch`, rebuild, and
   confirm `./build_turnip.sh` applies it cleanly from scratch.
4. Document in the commit/PR what hardware behaviour it changes and
   how to revert it (delete the file).
