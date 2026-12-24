param([switch]$ConnectionOnly)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$portable=Join-Path $root 'work/obs-portable'
if(!(Test-Path -LiteralPath (Join-Path $portable 'bin/64bit/obs64.exe'))){Copy-Item -LiteralPath 'C:/Program Files/obs-studio' -Destination $portable -Recurse}
$configuration=Join-Path $portable 'config/obs-studio'
$profile=Join-Path $configuration 'basic/profiles/ResonvellaVerification'
$scenes=Join-Path $configuration 'basic/scenes'
$plugin=Join-Path $configuration 'plugin_config/obs-websocket'
New-Item -ItemType Directory -Force -Path $profile,$scenes,$plugin | Out-Null
@'
[General]
FirstRun=true
LastVersion=536936960

[Basic]
Profile=Resonvella Verification
ProfileDir=ResonvellaVerification
SceneCollection=ResonvellaVerification
SceneCollectionFile=ResonvellaVerification

[BasicWindow]
WarnBeforeStartingStream=true
WarnBeforeStartingRecording=true
ShowWhatsNew=false
'@ | Set-Content -LiteralPath (Join-Path $configuration 'global.ini') -Encoding utf8
@'
[General]
Name=Resonvella Verification

[Audio]
SampleRate=48000
ChannelSetup=Stereo

[Video]
BaseCX=1280
BaseCY=720
OutputCX=1280
OutputCY=720
FPSType=0
FPSCommon=30
'@ | Set-Content -LiteralPath (Join-Path $profile 'basic.ini') -Encoding utf8
@{name='ResonvellaVerification';current_scene='Resonvella verification';current_program_scene='Resonvella verification';sources=@(@{name='Resonvella verification';id='scene';versioned_id='scene';settings=@{items=@()};mixers=0});scene_order=@(@{name='Resonvella verification'});groups=@();quick_transitions=@();saved_projectors=@()} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $scenes 'ResonvellaVerification.json') -Encoding utf8
@{first_load=$false;server_enabled=$true;server_port=4456;alerts_enabled=$false;auth_required=$true;server_password=[Convert]::ToHexString([Security.Cryptography.RandomNumberGenerator]::GetBytes(24))} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $plugin 'config.json') -Encoding utf8
$env:TEMP=Join-Path $root 'work/tmp'
$env:TMP=$env:TEMP
$obs=Start-Process -FilePath (Join-Path $portable 'bin/64bit/obs64.exe') -ArgumentList @('--portable','--multi','--disable-updater','--only-bundled-plugins','--disable-missing-files-check') -WorkingDirectory (Join-Path $portable 'bin/64bit') -WindowStyle Hidden -PassThru
try{
    $arguments=@((Join-Path $root 'scripts/verify-obs-route.mjs'))
    if($ConnectionOnly){$arguments+='--connection-only'}
    & node.exe @arguments
    if($LASTEXITCODE -ne 0){throw 'OBS route verification failed; see work/verification/phase4/obs-route-report.json'}
}finally{
    $obs.Refresh()
    if(!$obs.HasExited){$obs.CloseMainWindow() | Out-Null;if(!$obs.WaitForExit(6000)){Stop-Process -Id $obs.Id}}
}
