# Likha FSR 3.1 · Deutsch

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Experimenteller Vulkan-Patch für Likha. FSR 3.1 Upscaling und Frame Generation sind ohne Neukompilierung getrennt wählbar.

In PowerShell im Projektordner installieren und einen Modus wählen. Reihenfolge ist nativ, Upscaling, Frame Generation, beides. Esc zum Beenden.

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

Nur der obere und untere HUD-Streifen bleiben unverändert. Keine Garantie für 60 FPS.

Enthält KI-generierte Inhalte. AMD-Binärdateien werden separat geladen. Lizenzen und Namensnennung Dritter beachten.

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
