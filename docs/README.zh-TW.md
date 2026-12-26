# ![2332's Likha FSR 3.1](assets/2332s-likha-fsr3-1.svg)

**繁體中文**

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

這是適用於 Likha 的實驗性 Vulkan 補丁。FSR 3.1 升頻與補幀可獨立啟用，無須重新編譯引擎。

在專案根目錄開啟 PowerShell。執行安裝。僅選擇一種啟動模式，依序為原生、升頻、補幀及兩者並用。按 Esc 離開。

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

只有上下 HUD 區域排除補幀。中央 UI 仍會被處理。這個測試無法保證穩定 60 FPS。

含 AI 生成內容。AMD 執行檔另行下載，請遵守第三方授權與署名要求。

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
