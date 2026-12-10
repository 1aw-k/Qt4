param(
    [int]$Clients = 3
)

$ErrorActionPreference = "Stop"

$projectRoot = $PSScriptRoot
$buildRoot = "D:\QtProject\build-QtChatRoom4-Desktop_Qt_5_12_11_MinGW_64_bit-Debug"
$qtBin = "D:\Qt\5.12.11\mingw73_64\bin"
$mingwBin = "D:\Qt\Tools\mingw730_64\bin"
$deployQt = Join-Path $qtBin "windeployqt.exe"

$serverExe = Join-Path $buildRoot "chatserver\debug\chatserver.exe"
$clientExe = Join-Path $buildRoot "chatclient\debug\chatclient.exe"

if (!(Test-Path -LiteralPath $serverExe) -or !(Test-Path -LiteralPath $clientExe)) {
    throw "Build both projects in Qt Creator first."
}

$env:Path = "$mingwBin;$qtBin;$env:Path"

if (!(Test-Path -LiteralPath (Join-Path (Split-Path $serverExe) "Qt5Cored.dll"))) {
    & $deployQt --debug --compiler-runtime --no-translations `
        --no-system-d3d-compiler --no-opengl-sw $serverExe | Out-Null
}

if (!(Test-Path -LiteralPath (Join-Path (Split-Path $clientExe) "Qt5Cored.dll"))) {
    & $deployQt --debug --compiler-runtime --no-translations `
        --no-system-d3d-compiler --no-opengl-sw $clientExe | Out-Null
}

$server = Start-Process -FilePath $serverExe -WorkingDirectory $projectRoot -PassThru
Start-Sleep -Milliseconds 600

for ($index = 1; $index -le $Clients; ++$index) {
    Start-Process -FilePath $clientExe -WorkingDirectory $projectRoot | Out-Null
}

Write-Host "Started chatserver (PID $($server.Id)) and $Clients chatclient process(es)."
Write-Host "Click 'Start Server' in the server window, then connect each client to 127.0.0.1:8888."
