$ErrorActionPreference = 'Continue'
$src = "d:\Yandex.Disk\NumLock-Calc_Azbuka\src\main.cpp"
$rc = "d:\Yandex.Disk\NumLock-Calc_Azbuka\src\app.rc"
$res = "d:\Yandex.Disk\NumLock-Calc_Azbuka\src\app.res"
$out = "d:\Yandex.Disk\NumLock-Calc_Azbuka\bin\NumLock-Calc.exe"

if (Test-Path $out) { Remove-Item $out -Force -ErrorAction SilentlyContinue }

Write-Host "Searching for MSVC compiler..."
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if ($vsPath) {
        $devCmd = "$vsPath\Common7\Tools\VsDevCmd.bat"
        if (Test-Path $devCmd) {
            $cmd = "`"$devCmd`" -arch=x64 && rc.exe /nologo /fo `"$res`" `"$rc`" && cl.exe /nologo /utf-8 /EHsc /W4 /WX- /O2 /Fe:`"$out`" `"$src`" `"$res`" /link User32.lib Gdi32.lib Gdiplus.lib Comctl32.lib Advapi32.lib Shell32.lib Ole32.lib /SUBSYSTEM:WINDOWS"
            cmd.exe /c $cmd
        }
    }
}

if (-not (Test-Path $out)) {
    Write-Host "FATAL ERROR: Compilation failed."
    exit 1
} else {
    Write-Host "Compilation successful."
    exit 0
}