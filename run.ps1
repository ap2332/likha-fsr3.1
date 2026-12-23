param([switch]$SR,[switch]$FG,[switch]$Smoke,[string]$Project=$PSScriptRoot)
$ErrorActionPreference='Stop'
$dir="$PSScriptRoot\runtime"
$start=[Diagnostics.ProcessStartInfo]::new()
$start.UseShellExecute=$false
$start.WorkingDirectory=(Resolve-Path $Project).Path
$start.FileName="$dir/godot.windows.editor.x86_64.exe"
$start.Arguments='--path . --rendering-driver vulkan --rendering-method forward_plus'
if($Smoke){$start.Arguments+=' --quit-after 150'}
$vars=$start.EnvironmentVariables
foreach($key in 'LIKHA_SR','LIKHA_FG','LIKHA_FFX_FRAME','LIKHA_FFX_STATUS','LIKHA_UI_NATIVE'){$vars.Remove($key)}
if($SR -or $FG){
    $name='VK_LAYER_LIKHA_fsr'
    $lib=(Resolve-Path "$PSScriptRoot/addons/likha/likha-fsr.dll").Path
    $layer=@{name=$name;description='Likha FSR 3.1';type='GLOBAL';api_version='1.4.328';implementation_version='1';library_path=$lib.Replace("\","/")}
    $manifest=[ordered]@{file_format_version='1.1.0';layers=@($layer)}|ConvertTo-Json
    [IO.File]::WriteAllText("$dir/layer.json",$manifest)
    $vars['VK_ADD_LAYER_PATH']=$dir
    $vars['VK_INSTANCE_LAYERS']=$name
    $vars['LIKHA_FFX_LOADER']=(Resolve-Path "$dir/amd_fidelityfx_loader_vk.dll").Path
    if($SR){$vars['LIKHA_SR']='1'}
    if($FG){$vars['LIKHA_FG']='1'}
}
$start.RedirectStandardOutput=$true
$start.RedirectStandardError=$true
$proc=[Diagnostics.Process]::Start($start)
$stdout=$proc.StandardOutput.ReadToEndAsync()
while(($line=$proc.StandardError.ReadLine()) -ne $null){Write-Output $line}
$proc.WaitForExit()
Write-Output $stdout.Result
if($proc.ExitCode){throw "Likha exit $($proc.ExitCode)"}
