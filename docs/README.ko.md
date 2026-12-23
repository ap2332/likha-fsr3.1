# Likha FSR 3.1 · 한국어

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Likha용 실험적 Vulkan 패치입니다. 엔진을 다시 빌드하지 않고 FSR 3.1 업스케일링과 프레임 생성을 따로 선택할 수 있습니다.

루트에서 PowerShell로 설치한 후 하나를 실행합니다. 순서대로 기본, 업스케일링, 프레임 생성, 둘 다입니다. Esc로 종료합니다.

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

상단과 하단 HUD 영역만 보간에서 제외합니다. 60 FPS를 보장하지 않습니다.

AI 생성 콘텐츠를 포함합니다. AMD 바이너리는 별도로 다운로드합니다. 제삼자 라이선스와 저작자 표시 요건을 확인하세요.

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
