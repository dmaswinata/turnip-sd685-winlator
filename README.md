# Turnip Vulkan untuk Snapdragon 685 (Adreno 610)

Build otomatis **Mesa Turnip** (backend KGSL, ARM64, Android 10+) yang dikemas dalam format Adrenotools.

Ini Mesa upstream tanpa patch performa. Dukungan Adreno 610 sudah ada di Mesa, jadi jangan berharap FPS lebih tinggi dari build Turnip lain dengan versi Mesa yang sama.

## Pasang
1. Unduh `Turnip-SD685-Winlator11.zip` dari [Releases](../../releases/latest). Jangan diekstrak.
2. Impor di aplikasi yang mendukung driver Adrenotools (mis. Eden, atau fork Winlator Bionic/Cmod dengan driver "Wrapper"). Winlator resmi tidak selalu menyediakan menu impor.
3. Pilih driver tersebut. Untuk memastikan terpakai, set `TU_DEBUG=startup` dan cek log.

Ada masalah grafik? Lihat [`winlator-env.txt`](winlator-env.txt).

## Diagnosa GPU
`vk_adreno610_probe.cpp` menampilkan nama GPU, versi API/driver, ukuran & operasi subgroup, granularity buffer-image, queue family, heap/memory type, dan daftar extension. Berguna untuk memastikan driver Turnip benar-benar aktif dan sesuai target Adreno 610 (subgroup 64).

```bash
# butuh header Vulkan (mis. paket libvulkan-dev)
g++ -std=c++17 vk_adreno610_probe.cpp -lvulkan -o turnip_probe
./turnip_probe
./turnip_probe --json   # output JSON untuk skrip/diagnosa
```

## Build sendiri (Arch Linux)
Butuh Android NDK, `meson` (>= 1.7), `ninja`, `glslang`, `pkgconf`, `python-mako`, `python-yaml`, `python-packaging`, `flex`, `bison`, `zip`.

```bash
ANDROID_NDK_HOME=/opt/android-ndk ./build_turnip.sh
```

Versi Mesa dikunci di `MESA_COMMIT`. Untuk mencoba Mesa terbaru: `MESA_REF=main ./build_turnip.sh`.

## Thermal Unlocker & CPU Clock
Repo ini juga menyertakan modul Magisk ringkas `thermal-unlocker/` untuk Snapdragon 685 / Adreno 610:
- `service.sh` membersihkan state cooling device (`cur_state = 0`) untuk mematikan thermal throttling.
- `cpu_clock_limit.conf` menetapkan limit max CPU (policy0/policy1 = 2.8 GHz, policy2/policy3 = 1.9 GHz).
Pasang modul ini lewat Magisk, lalu reboot.

## Rilis otomatis
Setiap push ke `main` dibangun oleh GitHub Actions. Jika sudah ada **minimal 3 commit** sejak tag terakhir, release baru dibuat beserta `SHA256SUMS`. Build memakai cache `ccache` agar build berikutnya lebih cepat.

Rilis juga bisa dipaksa lewat tab Actions → **Build Turnip driver** → **Run workflow** dengan opsi `force_release` dicentang. Sebelum build, workflow menjalankan pemeriksaan statis (sintaks skrip, validasi `meta.json`, dan kompilasi probe).
