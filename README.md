# chopin KernelSU Build

Redmi Note 10 Pro 5G (chopin / M2104K10AC) — Linux 4.14.186 non-GKI
SukiSU-Nova integration via GitHub Actions.

Files:
- `.github/workflows/build.yml`  — build pipeline
- `device.config`                — kernel config baseline exported from the device (5628 lines)
- `fs_namespace_append.c`        — path_umount() backport for 4.14
- `anykernel.sh`                 — AnyKernel3 device config for chopin
