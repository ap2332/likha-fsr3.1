param([switch]$FromSource)
$ErrorActionPreference='Stop'
$dir="$PSScriptRoot/runtime"
New-Item -ItemType Directory -Force $dir | Out-Null
function Get-VerifiedFile($url,$path,$sha){
    if((Test-Path -LiteralPath $path) -and (Get-FileHash -LiteralPath $path).Hash -eq $sha){return}
    $tmp="$dir/$([guid]::NewGuid()).part"
    try {
        curl.exe --proto '=https' --proto-redir '=https' -fsSL --retry 3 $url -o $tmp
        if($LASTEXITCODE -or (Get-FileHash $tmp).Hash -ne $sha){throw "Download or SHA256 failed: $url"}
        Copy-Item -LiteralPath $tmp -Destination $path -Force
    } finally {
        if(Test-Path -LiteralPath $tmp){Remove-Item -LiteralPath $tmp}
    }
}
$base='https://raw.githubusercontent.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/7539ae8b6568ad29ed78a753404351daf3b5cca7'
$kit="$base/Kits/FidelityFX"
Get-VerifiedFile "$kit/docs/license.md" "$dir/AMD-LICENSE.md" 32357259B965D6A8001E9E508BA60EDA6034027C5923A7D226FFBAFF813C2BFB
Get-VerifiedFile "$base/3rdpartynotice.md" "$dir/AMD-NOTICES.md" 3B69B1A1011622557A81B55A9A211DD797D01B8160924A5EC51B4C3432D33A4F
$modules=@{
 loader='38A56A01FB3565C0757D9F5C1E4E69DE4B65E5F2E5769B323B200DC1F142BAB9'
 upscaler='4A7E895AF6E0B615D40A84D59EB8C2B1054AD91CDD0C739567940270D51BDAB7'
 framegeneration='D002DABFF8C5E71EAA715FC99438CD4DC81230262A7897B16BC402EFEC3498B4'
}
foreach($key in $modules.Keys){
    $file="amd_fidelityfx_${key}_vk.dll"
    Get-VerifiedFile "$kit/signedbin/$file" "$dir/$file" $modules[$key]
}
$exe='godot.windows.editor.x86_64.exe'
Get-VerifiedFile "https://github.com/shirofuji/godot_RT_WIP/releases/download/v4.8.likha-2026.07.18/$exe" "$dir/$exe" 27EDAFDBE70DA31B4594BA212E7F978A55A8A57DB94E1E6FDEEE2F5DA52D3E8E
if(!$FromSource){
    Get-VerifiedFile 'https://github.com/ap2332/likha-fsr3.1/releases/download/v0.1.0/likha-fsr.dll' "$PSScriptRoot/addons/likha/likha-fsr.dll" AE3B977BCE3BFC7D8B60689A1AB6431ADE9B80A1597B48E53E5DC057A62DC56C
}
