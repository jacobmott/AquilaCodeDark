param(
    [ValidateSet('Check','Build','Editor','Prepare','Test','Run','Package')][string]$Action = 'Check',
    [ValidateSet('Win64','Android')][string]$Platform = 'Win64',
    [ValidateSet('Menu','Match','Simulator','Boarding')][string]$Mode = 'Menu',
    [string]$ArchiveDirectory
)
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
$projectPath = Join-Path $repoPath 'native/Aquila/Aquila.uproject'
$engineInfo = & py -3.14 -B -X utf8 "$PSScriptRoot/ship-art-review/aquila_engine.py"
if ($LASTEXITCODE -ne 0) { throw 'Aquila engine verification failed.' }
$installed = $engineInfo | ConvertFrom-Json
$enginePath = Split-Path -Parent $installed.engine
Write-Output "Aquila: Launcher $($installed.version), CL $($installed.changelist) at $enginePath"
Write-Output "Unreal Insights MCP executable present: $($installed.insights)"
Write-Output "Project: $projectPath"
if ($Platform -eq 'Android' -and !(Test-Path -LiteralPath "$enginePath/Engine/Binaries/Android/UnrealGame.target")) {
    throw 'Android target support is missing. Add Android through this engine version in Epic Launcher Options, then verify its SDK.'
}
# Scope the separate Aquila SDK to this process and its children; never change machine/user settings.
$androidSdkPath = Join-Path $repoPath '.runtime/android-sdk'
if (Test-Path -LiteralPath "$androidSdkPath/ndk/27.2.12479018/source.properties") {
    $env:ANDROID_HOME = $androidSdkPath
    $env:ANDROID_SDK_ROOT = $androidSdkPath
    $env:NDKROOT = "$androidSdkPath/ndk/27.2.12479018"
    $env:NDK_ROOT = $env:NDKROOT
    $env:ANDROID_NDK_ROOT = $env:NDKROOT
    $env:JAVA_HOME = 'C:/Program Files/Android/openjdk/jdk-21.0.8'
    $env:ANDROID_USER_HOME = Join-Path $repoPath '.runtime/android-user'
    $env:GRADLE_USER_HOME = Join-Path $repoPath '.runtime/gradle'
}
if ($Platform -eq 'Android') {
    $sdk = Get-Content -LiteralPath "$enginePath/Engine/Config/Android/Android_SDK.json" -Raw | ConvertFrom-Json
    if ($sdk.ndk -ne '27.2.12479018' -or $sdk.platforms -ne 'android-36' -or $sdk.'build-tools' -ne '36.0.0') {
        throw 'Launcher SDK metadata differs from the Aquila Android SDK. Verify the project SDK before continuing.'
    }
    foreach ($requiredPath in @("$env:ANDROID_HOME/platforms/android-36/android.jar", "$env:ANDROID_HOME/build-tools/36.0.0/aapt2.exe",
        "$env:NDKROOT/toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe", "$env:JAVA_HOME/bin/java.exe")) {
        if (!(Test-Path -LiteralPath $requiredPath)) { throw "Android toolchain file missing: $requiredPath" }
    }
    Write-Output 'Android required files present. A successful package and physical-device run remain separate checks.'
}
if ($Action -eq 'Check') { return }
$editorPath = "$enginePath/Engine/Binaries/Win64/UnrealEditor.exe"
if ($Action -in @('Build','Package')) {
    $ours = Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe' OR Name='UnrealEditor-Cmd.exe'" |
        Where-Object { $_.CommandLine -and $_.CommandLine.Replace('\','/').Contains($projectPath.Replace('\','/')) }
    if ($ours) { throw 'Close the Aquila editor before building. Other projects remain untouched.' }
}
switch ($Action) {
    'Build' {
        $targetName = if ($Platform -eq 'Android') { 'Aquila' } else { 'AquilaEditor' }
        & "$enginePath/Engine/Build/BatchFiles/Build.bat" $targetName $Platform Development "-Project=$projectPath" -WaitMutex -NoHotReloadFromIDE
    }
    'Editor' {
        # Keep Aquila separate from other editors and their default MCP port.
        if (Get-NetTCPConnection -State Listen -LocalPort 18953 -ErrorAction SilentlyContinue) {
            throw 'Aquila MCP port 18953 is occupied. Verify the owning editor before connecting.'
        }
        & $editorPath $projectPath -ModelContextProtocolStartServer -ModelContextProtocolPort=18953 -NoSplash
    }
    'Test' {
        # TestExit forces process termination. SoftQuit lets 5.9 flush the report and the agent result.
        & py -3.14 -B -X utf8 "$PSScriptRoot/ship-art-review/aquila_engine.py" --headless -NullRHI -nosound '-ExecCmds=Automation RunTests Aquila.; SoftQuit' "-ReportExportPath=$repoPath/.runtime/native-tests" -stdout -FullStdOutLogOutput
    }
    'Prepare' {
        $blender = Get-Command blender -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty Source
        if (!$blender) { $blender = 'C:/Program Files/Blender Foundation/Blender 5.2/blender.exe' }
        & $blender -b --factory-startup --python-exit-code 1 -P "$PSScriptRoot/glacier-boarding-hull.py" -- "$repoPath/Assets/ShipConcepts/modeling-references-r150/glacier-tongue/blender-guides/proportion-study.blend" "$repoPath/native/Aquila/Saved/Boarding/glacier.obj"
        if ($LASTEXITCODE -ne 0) { throw 'Glacier Tongue mesh preparation failed.' }
        & $blender -b --factory-startup --python-exit-code 1 -P "$PSScriptRoot/glacier-boarding-hull.py" -- "$repoPath/Assets/ShipConcepts/modeling-references-r150/delta-tree/blender-guides/proportion-study.blend" "$repoPath/native/Aquila/Saved/Boarding/delta.obj" --ship delta
        if ($LASTEXITCODE -ne 0) { throw 'Delta Tree mesh preparation failed.' }
        & py -3.14 -B -X utf8 "$PSScriptRoot/ship-art-review/aquila_engine.py" --headless -run=AquilaContent -NullRHI -stdout -FullStdOutLogOutput
        if ($LASTEXITCODE -ne 0) { throw 'Foundation content preparation failed.' }
        & py -3.14 -B -X utf8 "$PSScriptRoot/ship-art-review/hangar_run.py" prepare
        if ($LASTEXITCODE -ne 0) { throw 'Carrier content preparation failed.' }
        if ($Platform -eq 'Win64') {
            & py -3.14 -B -X utf8 "$PSScriptRoot/ship-art-review/cast_intercom.py" prepare --optional
        }
    }
    'Run' {
        & $editorPath $projectPath /Engine/Maps/Entry -game -windowed -ResX=1600 -ResY=900 -NoSplash "-AquilaMode=$Mode"
    }
    'Package' {
        foreach ($asset in 'M_Hull','M_Glow','M_Planet','M_ShieldContact','M_CombatBurst','M_HullShield','M_CarrierEnergy',
            'SM_BurstTurret','SM_KineticCannon','SM_PlasmaCaster','SM_PulseRepeater',
            'SM_LightPlate','SM_ReinforcedPlate','SM_PrismPlate','SM_ShieldEmitter','SM_ReserveCapacitor','SM_EmptyShieldSocket',
            'SM_StandardRound','SM_PiercingRound','SM_PhaseRound','SM_GlacierBoardingHull','SM_DeltaBoardingHull',
            'Ships/M_ShipSurface','Ships/MI_DT_Armor','Ships/MI_GT_Armor','Ships/T_SpaceReflection') {
            if (!(Test-Path -LiteralPath "$repoPath/native/Aquila/Content/Foundation/$asset.uasset")) {
                throw "Missing $asset. Run Build, then Prepare, before packaging."
            }
        }
        [string[]]$platformOptions = if ($Platform -eq 'Android') { @('-cookflavor=ASTC') } else { @() }
        if (!$ArchiveDirectory) { $ArchiveDirectory = "$repoPath/.runtime/native-package/$Platform" }
        # A shader can fail while BuildCookRun still exits successfully.
        $failedMaterial = $null
        & "$enginePath/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$projectPath" -noP4 "-platform=$Platform" @platformOptions -clientconfig=Development -build -cook -stage -pak -package -archive "-archivedirectory=$ArchiveDirectory" -utf8output |
            ForEach-Object {
                if ($_ -match 'Default Material will be used in game|first attempt crashed FXC') { $failedMaterial = $_ }
                $_
            }
        if ($failedMaterial) { throw "Shader compiler failure during cook. $failedMaterial" }
    }
}
if ($LASTEXITCODE -ne 0) { throw "Native $Action failed: $LASTEXITCODE" }
if ($Action -eq 'Package' -and $Platform -eq 'Android') {
    $nativeApkPath = Join-Path $ArchiveDirectory 'Aquila-arm64.apk'
    $nativeApkArchive = [IO.Compression.ZipFile]::OpenRead($nativeApkPath)
    try {
        $nativePayload = $nativeApkArchive.GetEntry('assets/main.obb.png')
        if (!$nativePayload -or $nativePayload.Length -eq 0) { throw 'Android archive lacks embedded cooked game content.' }
    } finally { $nativeApkArchive.Dispose() }
    & "$env:ANDROID_HOME/build-tools/36.0.0/apksigner.bat" verify $nativeApkPath
    if ($LASTEXITCODE -ne 0) { throw 'Android APK signature verification failed.' }
    Write-Output 'Android APK contains cooked game content and its signature verifies. Physical-device validation remains required.'
}
