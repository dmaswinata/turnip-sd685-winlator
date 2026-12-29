# Turnip Vulkan untuk Snapdragon 685 (Adreno 610)

Build otomatis **Mesa Turnip** (backend KGSL, ARM64, Android 10+) yang dikemas dalam format Adrenotools.

Ini Mesa upstream tanpa patch performa. Dukungan Adreno 610 sudah ada di Mesa, jadi jangan berharap FPS lebih tinggi dari build Turnip lain dengan versi Mesa yang sama.

## Pasang
1. Unduh `Turnip-SD685-Winlator11.zip` dari [Releases](../../releases/latest). Jangan diekstrak.
2. Impor di aplikasi yang mendukung driver Adrenotools (mis. Eden, atau fork Winlator Bionic/Cmod dengan driver "Wrapper"). Winlator resmi tidak selalu menyediakan menu impor.
3. Pilih driver tersebut. Untuk memastikan terpakai, set `TU_DEBUG=startup` dan cek log.

Ada masalah grafik? Lihat [`winlator-env.txt`](winlator-env.txt).

## Build sendiri (Arch Linux)
Butuh Android NDK, `meson` (>= 1.7), `ninja`, `glslang`, `pkgconf`, `python-mako`, `python-yaml`, `python-packaging`, `flex`, `bison`, `zip`.

```bash
ANDROID_NDK_HOME=/opt/android-ndk ./build_turnip.sh
```

Versi Mesa dikunci di `MESA_COMMIT`. Untuk mencoba Mesa terbaru: `MESA_REF=main ./build_turnip.sh`.

## Rilis otomatis
Setiap push ke `main` dibangun oleh GitHub Actions. Jika sudah ada **minimal 3 commit** sejak tag terakhir, release baru dibuat beserta `SHA256SUMS`.
