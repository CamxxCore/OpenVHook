# Run in x64 Developer PowerShell from the repository root with the project's vcpkg packages installed.
$ErrorActionPreference = 'Stop'
$root = (Get-Location).Path
$deps = "$root\vcpkg_installed\x64-windows-static-md\x64-windows-static-md"
$project = [xml](Get-Content -Raw OpenVHook\OpenVHook.vcxproj)
$sources = foreach ($file in $project.Project.ItemGroup.ClCompile.Include) {
    if ($file -and (Split-Path $file -Leaf) -notin 'ScriptEngine_VI.cpp','ScriptEngine.cpp','OpenVHook.cpp','Exports.cpp') {
        "$root\OpenVHook\$file"
    }
}
$dir = New-Item -Force -ItemType Directory Build\VIHost\test
Push-Location $dir
try {
    cl.exe /nologo /EHsc /O2 /GT /MD /Gy /MP4 /std:c++20 /D_CRT_SECURE_NO_WARNINGS "/I$deps\include" "$root\tests\ScriptHostsVI.cpp" @sources /Fe:ScriptHostsVI.exe /link /OPT:REF "/LIBPATH:$deps\lib" minhook.x64.lib user32.lib version.lib ole32.lib gdi32.lib advapi32.lib shell32.lib psapi.lib
    if ($LASTEXITCODE -ne 0) { throw 'Test build failed' }
    .\ScriptHostsVI.exe
    if ($LASTEXITCODE -ne 0) { throw 'VI host tests failed' }
} finally {
    Pop-Location
}
