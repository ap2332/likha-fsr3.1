# ![2332's Likha FSR 3.1](assets/2332s-likha-fsr3-1.svg)

**简体中文**

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

这是适用于 Likha 的实验性 Vulkan 补丁。FSR 3.1 超分辨率与帧生成可独立启用。无需重新编译引擎。

在项目根目录打开 PowerShell。执行安装。只选择一种启动方式，依次为原生、超分辨率、帧生成、同时启用两项功能。按 Esc 退出。

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

仅上下 HUD 区域排除帧生成。中央界面仍会被处理。测试不保证稳定 60 FPS。

含 AI 生成内容。AMD 运行库单独下载，请遵守第三方许可和署名要求。

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
