# ![2332's Likha FSR 3.1](assets/2332s-likha-fsr3-1.svg)

**Bahasa Indonesia**

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Ini adalah patch Vulkan eksperimental untuk Likha. Peningkatan resolusi FSR 3.1 dan pembuatan bingkai dapat diaktifkan secara terpisah. Mesin tidak perlu dikompilasi ulang.

Buka PowerShell di direktori utama proyek. Jalankan pemasangan. Pilih satu mode saja: asli, peningkatan resolusi, pembuatan bingkai, atau keduanya. Tekan Esc untuk keluar.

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
