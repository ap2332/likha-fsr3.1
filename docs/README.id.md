# Likha FSR 3.1 · Bahasa Indonesia

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Patch Vulkan eksperimental untuk Likha. Peningkatan resolusi FSR 3.1 dan pembuatan bingkai dapat dipilih terpisah tanpa mengompilasi ulang mesin.

Buka PowerShell di direktori utama, pasang lalu pilih satu mode. Urutannya asli, peningkatan resolusi, pembuatan bingkai, dan keduanya. Esc untuk keluar.

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

Hanya bilah atas dan bawah yang bebas interpolasi. Tidak ada jaminan 60 FPS.

Memuat konten buatan AI. Biner AMD diunduh terpisah. Patuhi lisensi dan atribusi pihak ketiga.

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
