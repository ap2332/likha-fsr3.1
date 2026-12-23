$ErrorActionPreference='Stop'
foreach($mode in 0,1,2,3){
    $sr=$mode -band 1
    $fg=$mode -shr 1
    $lines = & "$PSScriptRoot/run.ps1" -Smoke -SR:([bool]$sr) -FG:([bool]$fg)
    $lines | Write-Output
    $log=$lines -join "`n"
    if($log -match 'SCRIPT ERROR|failed - bypass|Layer unavailable'){throw "Runtime failure $mode"}
    if($mode -eq 0){
        if($log -match 'AMD .* provider|Likha: pairs'){throw 'Unexpected native provider'}
        continue
    }
    if($log -notmatch "60 submissions SR=$sr FG=$fg"){throw 'Missing submission record'}
    if($sr -and $log -notmatch 'AMD SR provider 3\.1\.6'){throw 'SR provider failed'}
    if($fg -and $log -notmatch 'AMD FG provider 3\.1\.6'){throw 'FG provider failed'}
    if($log -notmatch 'Likha: pairs=(\d+)' -or ([int]$Matches[1] -gt 0) -ne [bool]$fg){throw 'Wrong pair count'}
}
Write-Output 'All four modes passed'
