# DEAD ZONE: ORIGIN - local build diagnostics for Windows / UE5.8
# Does not remove project files, upload private data, or install dependencies.
$ErrorActionPreference = 'Continue'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$project = Join-Path $root 'HorrorGame.uproject'
$log = Join-Path $root 'BUILD_FULL_LOG.txt'
$errorsFile = Join-Path $root 'BUILD_ERRORS.txt'
$preflight = New-Object System.Collections.Generic.List[string]
$preflight.Add('DEAD ZONE Unreal Engine 5.8 build diagnostics')
$preflight.Add('Project: ' + $project)
$preflight.Add('Generated on Windows: ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'))
$preflight.Add('OS: ' + [Environment]::OSVersion.VersionString)
$preflight.Add('')
if ($root -match '(?i)OneDrive') {
  $preflight.Add('UPOZORNENI: Projekt je v OneDrive. Presun jej radeji do C:\UnrealProjects\DeadZone\HorrorGame')
}
if (-not (Test-Path $project)) {
  $preflight.Add('CHYBA: HorrorGame.uproject nenalezen.')
  $preflight | Set-Content -Path $errorsFile -Encoding UTF8
  Write-Host ($preflight -join "`n")
  exit 1
}
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (Test-Path $vswhere) {
  $vsPath = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null | Select-Object -First 1
  if ($vsPath) { $preflight.Add('Visual Studio with MSVC C++: ' + $vsPath) }
  else { $preflight.Add('CHYBA: Visual Studio C++ toolchain MSVC nebyl nalezen. Doinstaluj Desktop development with C++.') }
} else {
  $preflight.Add('UPOZORNENI: vswhere.exe nebyl nalezen. Zkontroluj Visual Studio 2022/2026 a C++ build tools.')
}
$sdkPath = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\Lib'
if (-not (Test-Path $sdkPath)) {
  $preflight.Add('UPOZORNENI: Windows SDK slozka nebyla nalezena. Zkontroluj instalaci Windows 10/11 SDK.')
}
$engineCandidates = New-Object System.Collections.Generic.List[string]
if ($env:UE_ROOT) { $engineCandidates.Add($env:UE_ROOT) }
$engineCandidates.Add('C:\Program Files\Epic Games\UE_5.8')
$engineCandidates.Add('D:\Epic Games\UE_5.8')
$engineCandidates.Add('E:\Epic Games\UE_5.8')
try {
  $registry = (Get-ItemProperty 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.8' -ErrorAction SilentlyContinue).InstalledDirectory
  if ($registry) { $engineCandidates.Add($registry) }
} catch {}
try {
  $registry = (Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue)
  if ($registry) { foreach ($prop in $registry.PSObject.Properties) { if ($prop.Value -like '*UE_5.8*') {$engineCandidates.Add([string]$prop.Value)} } }
} catch {}
$buildBat = $null
foreach ($e in $engineCandidates) {
  $candidate = Join-Path $e 'Engine\Build\BatchFiles\Build.bat'
  if (Test-Path $candidate) { $buildBat = $candidate; break }
}
if (-not $buildBat) {
  $preflight.Add('CHYBA: Nenalezen Engine\Build\BatchFiles\Build.bat pro UE5.8.')
  $preflight.Add('Pokud je engine jinde, nastav promennou UE_ROOT na jeho slozku (napr. C:\Program Files\Epic Games\UE_5.8).')
  $preflight | Set-Content -Path $errorsFile -Encoding UTF8
  Write-Host ($preflight -join "`n")
  exit 2
}
$preflight.Add('UE Build.bat: ' + $buildBat)
$preflight.Add('')
$preflight.Add('Spoustim: HorrorGameEditor Win64 Development')
$preflight | Set-Content -Path $log -Encoding UTF8
Write-Host ($preflight -join "`n")
try {
  & $buildBat 'HorrorGameEditor' 'Win64' 'Development' "-Project=$project" '-WaitMutex' '-NoHotReloadFromIDE' 2>&1 |
    ForEach-Object { $_.ToString() } | Tee-Object -FilePath $log -Append | Out-Host
  $exitCode = $LASTEXITCODE
} catch {
  "Build process exception: $($_.Exception.Message)" | Tee-Object -FilePath $log -Append | Out-Host
  $exitCode = 10
}
$full = @(Get-Content -Path $log -ErrorAction SilentlyContinue)
$matches = @($full | Select-String -Pattern 'error C\d{4}|error LNK\d{4}|fatal error|\berror\s*:|ERROR:|Exception:|Expecting|Unable to|unable to|Missing|Cannot open include|Could not find|requires|MSVC|Windows SDK|Visual Studio' -CaseSensitive:$false | Select-Object -Last 110 | ForEach-Object { $_.Line })
$summary = New-Object System.Collections.Generic.List[string]
foreach($line in $preflight){ $summary.Add($line) }
$summary.Add('')
$summary.Add('Build exit code: ' + $exitCode)
if($exitCode -eq 0) { $summary.Add('SESTAVENI: USPESNE') }
else { $summary.Add('SESTAVENI SELHALO - posli mi BUILD_ERRORS.txt, pripadne BUILD_FULL_LOG.txt') }
$summary.Add('')
$summary.Add('Prvni relevantni chybove radky (v poradi z vypisu):')
if($matches.Count -eq 0){ $summary.Add('(Zadne presne chybove radky nenalezeny. Posli BUILD_FULL_LOG.txt.)') }
else { foreach($line in $matches) { $summary.Add($line) } }
$summary | Set-Content -Path $errorsFile -Encoding UTF8
Write-Host ('Hotovo. Vypisy: ' + $errorsFile)
exit $exitCode
