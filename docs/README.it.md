# Likha FSR 3.1 · Italiano

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Patch Vulkan sperimentale per Likha. Upscaling FSR 3.1 e generazione dei fotogrammi sono indipendenti e non richiedono la ricompilazione del motore.

Da PowerShell nella radice installa e scegli una modalità. In ordine, nativa, upscaling, generazione o entrambe. Esc per uscire.

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

Solo le fasce superiore e inferiore sono escluse dall’interpolazione. 60 FPS non garantiti.

Include contenuti generati con IA. I binari AMD si scaricano separatamente. Rispetta licenze e attribuzioni di terzi.

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
