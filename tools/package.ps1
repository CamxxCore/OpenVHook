# Builds the two release archives from Build\Release: OpenVHook.zip (runtime) and OpenVHook_SDK.zip.
# Usage: tools\package.ps1 [-Out <folder>]
param([string]$Out = '')

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$bin = Join-Path $repo 'Build\Release'
$texts = Join-Path $PSScriptRoot 'packaging'
if (-not $Out) { $Out = Join-Path $repo 'Build\Packages' }

# The linker records the full path of the .pdb in the binary; only its file name is published.
function Copy-WithoutPdbPath([string]$From, [string]$To) {

    $bytes = [IO.File]::ReadAllBytes($From)
    $text = [Text.Encoding]::GetEncoding(28591).GetString($bytes)

    foreach ($match in [regex]::Matches($text, 'RSDS[\s\S]{20}([A-Za-z]:\\[^\0]*\.pdb)\0')) {
        $path = $match.Groups[1]
        $name = [Text.Encoding]::ASCII.GetBytes((Split-Path -Leaf $path.Value))
        [Array]::Clear($bytes, $path.Index, $path.Length)
        [Array]::Copy($name, 0, $bytes, $path.Index, $name.Length)
    }

    [IO.File]::WriteAllBytes($To, $bytes)
}

function New-Archive([string]$Folder, [string]$Name) {

    $zip = Join-Path $Out $Name
    Remove-Item $zip -ErrorAction SilentlyContinue
    Compress-Archive -Path (Join-Path $Folder '*') -DestinationPath $zip -CompressionLevel Optimal
    "{0}  {1:N1} MB" -f $zip, ((Get-Item $zip).Length / 1MB)
}

$stage = Join-Path $env:TEMP ("openvhook-package-" + [guid]::NewGuid().ToString('N'))
$runtime = Join-Path $stage 'runtime'
$sdk = Join-Path $stage 'sdk'
$sample = Join-Path $sdk 'samples\NativeTrainer'
New-Item -ItemType Directory -Force $Out, "$runtime\bin", "$sdk\lib", "$sample\screenshots" | Out-Null

try {
    foreach ($name in 'ScriptHookV.dll', 'dinput8.dll', 'xinput1_4.dll') { Copy-WithoutPdbPath (Join-Path $bin $name) (Join-Path $runtime "bin\$name") }
    Copy-Item (Join-Path $texts 'readme.txt') $runtime
    Copy-Item (Join-Path $texts 'Install.cmd') $runtime
    Copy-Item (Join-Path $repo 'LICENSE') (Join-Path $runtime 'LICENSE.txt')
    Copy-Item (Join-Path $repo 'CHANGELOG.md') $runtime

    Copy-Item (Join-Path $texts 'readme-sdk.txt') (Join-Path $sdk 'readme.txt')
    Copy-Item (Join-Path $repo 'LICENSE') (Join-Path $sdk 'LICENSE.txt')
    Copy-Item (Join-Path $repo 'SDK\inc') $sdk -Recurse
    Copy-Item (Join-Path $bin 'ScriptHookV.lib') (Join-Path $sdk 'lib')
    [IO.File]::WriteAllText((Join-Path $sdk 'GUIDE.md'),
        [IO.File]::ReadAllText((Join-Path $repo 'SDK\README.md')).Replace('../examples/', 'samples/').Replace('examples/', 'samples/').Replace('`SDK/lib/', '`lib/').Replace('`SDK/inc`', '`inc`'))

    $trainer = Join-Path $repo 'examples\NativeTrainer'
    foreach ($name in 'trainer.cpp', 'natives.h', 'README.md') { Copy-Item (Join-Path $trainer $name) $sample }
    Copy-Item (Join-Path $trainer 'screenshots\*.png') (Join-Path $sample 'screenshots')

    # In the archive the sample builds on its own, outside OpenVHook.sln.
    $project = [IO.File]::ReadAllText((Join-Path $trainer 'NativeTrainer.vcxproj'))
    foreach ($pair in @(
        @('$(SolutionDir)Build\Intermediate\$(Configuration)\$(ProjectName)\', '$(ProjectDir)obj\$(Configuration)\'),
        @('<OutDir>$(SolutionDir)Build\$(Configuration)\', '<OutDir>$(ProjectDir)bin\$(Configuration)\'),
        @('$(SolutionDir)SDK\inc', '$(ProjectDir)..\..\inc'),
        @('$(SolutionDir)Build\$(Configuration)\ScriptHookV.lib', '$(ProjectDir)..\..\lib\ScriptHookV.lib'))) {
        if (-not $project.Contains($pair[0])) { throw "NativeTrainer.vcxproj no longer contains $($pair[0])" }
        $project = $project.Replace($pair[0], $pair[1])
    }
    [IO.File]::WriteAllText((Join-Path $sample 'NativeTrainer.vcxproj'), $project)

    New-Archive $runtime 'OpenVHook.zip'
    New-Archive $sdk 'OpenVHook_SDK.zip'
} finally {
    Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue
}
