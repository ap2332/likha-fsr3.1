# ![2332's Likha FSR 3.1](assets/2332s-likha-fsr3-1.svg)

**Italiano**

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Questa patch Vulkan sperimentale per Likha permette di attivare separatamente l'upscaling FSR 3.1 e la generazione dei fotogrammi. Non occorre ricompilare il motore.

Apri PowerShell nella directory principale. Esegui l'installazione. Scegli una sola modalità: nativa, upscaling, generazione dei fotogrammi o entrambe. Premi Esc per uscire.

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
