<# : OpenVHook install helper. Double-click it, or drag a game or harness folder onto it.
@echo off
setlocal
set "OPENVHOOK_INSTALLER=%~f0"
set "OPENVHOOK_TARGET=%~1"
powershell -NoProfile -ExecutionPolicy Bypass -Command "Invoke-Expression ([IO.File]::ReadAllText($env:OPENVHOOK_INSTALLER))"
set "OPENVHOOK_RESULT=%errorlevel%"
echo.
pause
exit /b %OPENVHOOK_RESULT%
#>

$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $env:OPENVHOOK_INSTALLER
$payload = Join-Path $here 'bin'
$gameExes = 'GTA6.exe', 'GTA5.exe', 'GTA5_Enhanced.exe'
$harnessExes = 'larp.exe', 'larp-znver5.exe'
$dotNetLoaders = 'ScriptHookVDotNet-Loader.asi', 'ScriptHookVDotNet.asi'
$dotNetPage = 'https://github.com/scripthookvdotnet/scripthookvdotnet/releases'

function Say([string]$Text, [string]$Color = 'Gray') {

    Write-Host $Text -ForegroundColor $Color
}

function Ask([string]$Question, [string]$Default = '') {

    $hint = if ($Default) { " [$Default]" } else { '' }
    $answer = Read-Host "$Question$hint"

    if ($answer) { $answer.Trim().Trim('"') } else { $Default }
}

function Ask-Yes([string]$Question, [bool]$Default = $true) {

    $answer = Ask $Question $(if ($Default) { 'Y' } else { 'N' })

    $answer -match '^[Yy]'
}

function Find-File([string]$Folder, [string[]]$Names) {

    foreach ($name in $Names) {
        $path = Join-Path $Folder $name
        if (Test-Path -LiteralPath $path -PathType Leaf) { return $path }
    }
}

# A setup is where the files go for one game or harness folder; $null when the folder is neither.
function Get-Setup([string]$Folder) {

    if (-not $Folder -or -not (Test-Path -LiteralPath $Folder -PathType Container)) { return $null }
    $Folder = (Resolve-Path -LiteralPath $Folder).ProviderPath.TrimEnd('\')

    $inBin = Find-File (Join-Path $Folder 'bin') $harnessExes
    if (-not $inBin -and (Find-File $Folder $harnessExes)) {
        $Folder = Split-Path -Parent $Folder
        $inBin = Find-File (Join-Path $Folder 'bin') $harnessExes
    }

    if ($inBin) {
        if (Find-File $Folder 'lmb.toml', 'larp-launcher.exe') {
            $hook = Join-Path $Folder 'mods'
            return [pscustomobject]@{
                Kind = 'LarpMoreBetter harness'; Root = $Folder; Hook = $hook; Loader = $null
                Asi = Join-Path $hook 'asi'; Data = Join-Path $Folder 'bin'
                DotNet = Join-Path $hook 'asi'; Scripts = Join-Path $hook 'asi\scripts'; Harness = $true
                Running = $harnessExes
            }
        }

        $hook = Join-Path $Folder 'bin'
        return [pscustomobject]@{
            Kind = 'LarpCity harness'; Root = $Folder; Hook = $hook; Loader = $hook
            Asi = Join-Path $hook 'asi'; Data = $hook
            DotNet = Join-Path $hook 'asi'; Scripts = Join-Path $hook 'asi\scripts'; Harness = $true
            Running = $harnessExes
        }
    }

    $exe = Find-File $Folder $gameExes
    if ($exe) {
        $name = if (Find-File $Folder 'GTA6.exe', 'game_scarlett_master.exe') { 'Grand Theft Auto VI' } else { 'Grand Theft Auto V' }
        return [pscustomobject]@{
            Kind = $name; Root = $Folder; Hook = $Folder; Loader = $Folder
            Asi = Join-Path $Folder 'asi'; Data = $Folder
            DotNet = $Folder; Scripts = Join-Path $Folder 'scripts'; Harness = $false
            Running = $gameExes
        }
    }
}

function Get-RegistryFolders {

    $found = @()
    $roots = 'HKLM:\SOFTWARE\WOW6432Node\Rockstar Games', 'HKLM:\SOFTWARE\Rockstar Games'

    foreach ($root in $roots) {
        foreach ($key in Get-ChildItem $root -ErrorAction SilentlyContinue) {
            if ($key.PSChildName -notmatch 'Grand Theft Auto (V|VI)\b') { continue }
            $found += (Get-ItemProperty $key.PSPath -ErrorAction SilentlyContinue).InstallFolder
        }
    }

    $uninstall = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*',
        'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\*',
        'HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*'
    foreach ($entry in Get-ItemProperty $uninstall -ErrorAction SilentlyContinue) {
        if ($entry.DisplayName -match 'Grand Theft Auto (V|VI)\b' -and $entry.InstallLocation) { $found += $entry.InstallLocation }
    }

    $found
}

function Get-StoreFolders {

    $found = @()

    $steam = (Get-ItemProperty 'HKCU:\SOFTWARE\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath
    $libraries = if ($steam) { Join-Path $steam 'steamapps\libraryfolders.vdf' }
    if ($libraries -and (Test-Path -LiteralPath $libraries)) {
        foreach ($match in [regex]::Matches([IO.File]::ReadAllText($libraries), '"path"\s+"([^"]+)"')) {
            $common = Join-Path ($match.Groups[1].Value -replace '\\\\', '\') 'steamapps\common'
            $found += (Get-ChildItem -LiteralPath $common -Directory -Filter 'Grand Theft Auto*' -ErrorAction SilentlyContinue).FullName
        }
    }

    $manifests = Join-Path $env:ProgramData 'Epic\EpicGamesLauncher\Data\Manifests'
    foreach ($item in Get-ChildItem -LiteralPath $manifests -Filter '*.item' -ErrorAction SilentlyContinue) {
        try { $manifest = [IO.File]::ReadAllText($item.FullName) | ConvertFrom-Json } catch { continue }
        if ($manifest.DisplayName -match 'Grand Theft Auto') { $found += $manifest.InstallLocation }
    }

    foreach ($base in $env:ProgramFiles, ${env:ProgramFiles(x86)}) {
        if ($base) { $found += (Get-ChildItem -LiteralPath (Join-Path $base 'Rockstar Games') -Directory -Filter 'Grand Theft Auto*' -ErrorAction SilentlyContinue).FullName }
    }

    $found
}

# Harnesses are unpacked wherever the player chose, so the usual places are walked a few levels deep.
function Get-HarnessFolders {

    $found = @()

    foreach ($process in Get-Process ($harnessExes -replace '\.exe$', '') -ErrorAction SilentlyContinue) {
        if ($process.Path) { $found += Split-Path -Parent $process.Path }
    }

    $starts = @($here, (Split-Path -Parent $here))
    $starts += 'Downloads', 'Desktop', 'Documents', 'Games' | ForEach-Object { Join-Path $env:USERPROFILE $_ }
    $starts += [IO.DriveInfo]::GetDrives() | Where-Object { $_.DriveType -eq 'Fixed' -and $_.IsReady } | ForEach-Object { $_.RootDirectory.FullName }

    foreach ($start in $starts | Select-Object -Unique) {
        if (-not (Test-Path -LiteralPath $start)) { continue }
        $depth = if ($start.Length -le 3) { 3 } else { 4 }
        foreach ($name in $harnessExes) {
            $found += (Get-ChildItem -LiteralPath $start -Filter $name -File -Recurse -Depth $depth -ErrorAction SilentlyContinue).DirectoryName
        }
    }

    $found
}

function Find-Setups {

    $setups = @()
    $seen = @{}

    foreach ($folder in @(Get-RegistryFolders) + @(Get-StoreFolders) + @(Get-HarnessFolders)) {
        $setup = Get-Setup $folder
        if ($setup -and -not $seen.ContainsKey($setup.Root.ToLower())) {
            $seen[$setup.Root.ToLower()] = $true
            $setups += $setup
        }
    }

    $setups
}

function Pick-Folder([string]$Title) {

    Add-Type -AssemblyName System.Windows.Forms
    $dialog = New-Object System.Windows.Forms.FolderBrowserDialog
    $dialog.Description = $Title
    $dialog.ShowNewFolderButton = $false

    if ($dialog.ShowDialog() -eq 'OK') { $dialog.SelectedPath }
}

function Choose-Setup($Setups) {

    while ($true) {
        Say ''
        if ($Setups.Count) {
            Say 'Found on this computer:' 'White'
            for ($i = 0; $i -lt $Setups.Count; $i++) { Say ("  {0}. {1}`n     {2}" -f ($i + 1), $Setups[$i].Kind, $Setups[$i].Root) }
        } else {
            Say 'No game or harness folder was found automatically.' 'Yellow'
        }
        Say '  B. Browse for another folder'
        Say '  Q. Quit'

        $answer = Ask 'Install to' $(if ($Setups.Count) { '1' } else { 'B' })
        if ($answer -match '^[Qq]$') { return $null }

        $number = 0
        if ([int]::TryParse($answer, [ref]$number) -and $number -ge 1 -and $number -le $Setups.Count) { return $Setups[$number - 1] }

        $folder = if ($answer -match '^[Bb]$') { Pick-Folder 'Pick the game folder (with the game''s .exe) or the harness folder' } else { $answer }
        $setup = Get-Setup $folder
        if ($setup) { return $setup }

        Say "That folder has no game .exe ($($gameExes -join ', ')) and no harness (bin\$($harnessExes[0])) in it." 'Yellow'
    }
}

function Test-GameRunning($Setup) {

    foreach ($process in Get-Process ($Setup.Running -replace '\.exe$', '') -ErrorAction SilentlyContinue) {
        if (-not $process.Path -or $process.Path.StartsWith($Setup.Root, [StringComparison]::OrdinalIgnoreCase)) { return $true }
    }

    $false
}

function Test-SameFile([string]$A, [string]$B) {

    if ((Get-Item -LiteralPath $A).Length -ne (Get-Item -LiteralPath $B).Length) { return $false }

    [Linq.Enumerable]::SequenceEqual([IO.File]::ReadAllBytes($A), [IO.File]::ReadAllBytes($B))
}

# The first file that is replaced by a different one is kept as <name>.previous; later replacements leave that copy.
function Install-File([string]$From, [string]$Folder) {

    $to = Join-Path $Folder (Split-Path -Leaf $From)

    if (Test-Path -LiteralPath $to) {
        if (Test-SameFile $From $to) { Say "  up to date  $to"; return }
        if (-not (Test-Path -LiteralPath "$to.previous")) { Copy-Item -LiteralPath $to -Destination "$to.previous" }
    }

    Copy-Item -LiteralPath $From -Destination $to -Force
    Say "  installed   $to" 'Green'
}

function Install-Hook($Setup) {

    New-Item -ItemType Directory -Force $Setup.Hook, $Setup.Asi | Out-Null
    Install-File (Join-Path $payload 'ScriptHookV.dll') $Setup.Hook

    if (-not $Setup.Loader) {
        Say '  The harness loads ScriptHookV.dll itself, so no asi loader is needed.'
        return
    }

    $loaders = 'dinput8.dll', 'xinput1_4.dll'
    $present = @($loaders | Where-Object { Test-Path -LiteralPath (Join-Path $Setup.Loader $_) })
    $ours = @($present | Where-Object { Test-SameFile (Join-Path $payload $_) (Join-Path $Setup.Loader $_) })

    if ($present -and -not $ours) {
        Say "  $($present -join ' and ') is already in that folder and is not OpenVHook's asi loader." 'Yellow'
        if (-not (Ask-Yes "  Replace $($present[0]) with OpenVHook's? The old one is kept as $($present[0]).previous")) {
            Say '  Left as it is. Your mods load only if that file is an asi loader.' 'Yellow'
            return
        }
        Install-File (Join-Path $payload $present[0]) $Setup.Loader
        return
    }

    Install-File (Join-Path $payload $(if ($ours) { $ours[0] } else { 'dinput8.dll' })) $Setup.Loader
}

function Find-DotNetSource {

    $places = @($here, (Split-Path -Parent $here), (Join-Path $env:USERPROFILE 'Downloads'))

    foreach ($place in $places) {
        foreach ($folder in @($place) + @((Get-ChildItem -LiteralPath $place -Directory -Filter 'ScriptHookVDotNet*' -ErrorAction SilentlyContinue).FullName)) {
            if ($folder -and (Find-File $folder $dotNetLoaders)) { return $folder }
        }
        $zip = Get-ChildItem -LiteralPath $place -File -Filter 'ScriptHookVDotNet*.zip' -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1
        if ($zip) { return $zip.FullName }
    }
}

function Open-DotNetSource([string]$Source) {

    if ((Test-Path -LiteralPath $Source -PathType Leaf) -and $Source -match '\.zip$') {
        $folder = Join-Path $env:TEMP ('openvhook-shvdn-' + [guid]::NewGuid().ToString('N'))
        Expand-Archive -LiteralPath $Source -DestinationPath $folder
        $Source = $folder
    }

    $loader = Get-ChildItem -LiteralPath $Source -File -Recurse -Depth 2 -ErrorAction SilentlyContinue |
        Where-Object { $dotNetLoaders -contains $_.Name } | Select-Object -First 1

    if ($loader) { $loader.DirectoryName }
}

function Install-DotNet($Setup) {

    Say ''
    Say 'Script Hook V .NET runs mods written in C# or Visual Basic (.cs, .vb and .dll files in a scripts folder).' 'White'
    if (-not (Ask-Yes 'Install Script Hook V .NET as well?' $false)) { return $false }

    $source = Find-DotNetSource
    if ($source) {
        Say "Found it at $source"
        if (-not (Ask-Yes 'Use this copy?')) { $source = $null }
    }
    if (-not $source) {
        Say 'Download Script Hook V .NET first if you do not have it:'
        Say "  $dotNetPage"
        Say 'Grand Theft Auto VI and every harness need a build made for Grand Theft Auto VI.'
        $source = Ask 'Path of its .zip or its unpacked folder (Enter to skip)'
        if (-not $source) { return $false }
    }

    $files = if (Test-Path -LiteralPath $source) { Open-DotNetSource $source }
    $loader = if ($files) { Find-File $files $dotNetLoaders }
    if (-not $loader) {
        Say "Neither $($dotNetLoaders -join ' nor ') is in there. Script Hook V .NET was not installed." 'Yellow'
        return $false
    }
    if ($Setup.Harness -and (Split-Path -Leaf $loader) -ne 'ScriptHookVDotNet-Loader.asi') {
        Say 'That copy is the Grand Theft Auto V build. A harness needs the Grand Theft Auto VI build, which' 'Yellow'
        Say 'has ScriptHookVDotNet-Loader.asi in it. Script Hook V .NET was not installed.' 'Yellow'
        return $false
    }

    New-Item -ItemType Directory -Force $Setup.DotNet, $Setup.Scripts | Out-Null
    foreach ($file in Get-ChildItem -LiteralPath $files -File -Filter 'ScriptHookVDotNet*') {
        if ($file.Extension -notin '.asi', '.dll', '.ini') { continue }
        if ($file.Extension -eq '.ini' -and (Test-Path -LiteralPath (Join-Path $Setup.DotNet $file.Name))) {
            Say "  kept yours  $(Join-Path $Setup.DotNet $file.Name)"
            continue
        }
        Install-File $file.FullName $Setup.DotNet
    }

    $release = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\NET Framework Setup\NDP\v4\Full' -ErrorAction SilentlyContinue).Release
    if (-not $release -or $release -lt 528040) {
        Say '  Script Hook V .NET needs the .NET Framework 4.8, which is not on this computer:' 'Yellow'
        Say '  https://dotnet.microsoft.com/download/dotnet-framework/net48' 'Yellow'
    }

    $true
}

function Show-Summary($Setup, [bool]$WithDotNet) {

    Say ''
    Say 'Done. Where things go:' 'White'
    Say "  .asi mods            $($Setup.Asi)" 'Cyan'
    if ($Setup.Data -ne $Setup.Asi) {
        Say "  a mod's data folder  $($Setup.Data)" 'Cyan'
        Say '                       (a folder that ships with a mod, such as menyooStuff, unless the mod says otherwise)'
    }
    if ($WithDotNet) {
        Say "  .NET mods            $($Setup.Scripts)" 'Cyan'
        Say '                       (.cs, .vb and .dll script files)'
    }
    Say "  log files            $(Join-Path $Setup.Hook 'OpenVHook.log')"
    Say ''
    Say 'Start the game as you always do. OpenVHook.log is written when it loads; a line'
    Say 'Loaded "YourMod.asi" in it means a mod was found.'

    if (-not (Test-Path -LiteralPath (Join-Path $env:SystemRoot 'System32\vcruntime140_1.dll'))) {
        Say ''
        Say 'The Microsoft Visual C++ Redistributable (x64) is missing; ScriptHookV.dll needs it:' 'Yellow'
        Say 'https://aka.ms/vs/17/release/vc_redist.x64.exe' 'Yellow'
    }

    if (Ask-Yes 'Open the mods folder now?') { Start-Process explorer.exe $Setup.Asi }
    if ($WithDotNet -and (Ask-Yes 'Open the .NET mods folder too?' $false)) { Start-Process explorer.exe $Setup.Scripts }
}

try {
    Say 'OpenVHook install helper' 'White'
    Say '========================'

    foreach ($name in 'ScriptHookV.dll', 'dinput8.dll', 'xinput1_4.dll') {
        if (-not (Test-Path -LiteralPath (Join-Path $payload $name))) {
            Say "bin\$name is missing beside this file. Unpack the whole OpenVHook.zip and run Install.cmd from there." 'Red'
            exit 1
        }
    }

    $setup = Get-Setup $env:OPENVHOOK_TARGET
    if ($env:OPENVHOOK_TARGET -and -not $setup) { Say "No game or harness in $($env:OPENVHOOK_TARGET)." 'Yellow' }
    if (-not $setup) {
        Say 'Looking for the game and for harnesses...'
        $setup = Choose-Setup @(Find-Setups)
    }
    if (-not $setup) { exit 0 }

    Say ''
    Say "Installing to: $($setup.Kind)" 'White'
    Say "  $($setup.Root)"

    while (Test-GameRunning $setup) {
        Say 'The game is running. Close it first.' 'Yellow'
        if (-not (Ask-Yes 'Closed it?')) { exit 1 }
    }

    Install-Hook $setup
    $withDotNet = Install-DotNet $setup
    Show-Summary $setup $withDotNet
    exit 0
} catch [UnauthorizedAccessException] {
    Say ''
    Say "Windows refused to write there: $($_.Exception.Message)" 'Red'
    Say 'Right-click Install.cmd, choose "Run as administrator" and try again.' 'Red'
    exit 1
} catch {
    Say ''
    Say "Something went wrong: $($_.Exception.Message)" 'Red'
    exit 1
}
