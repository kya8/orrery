# Build the native launcher without evaluating the editable exercises.
$ErrorActionPreference = 'Stop'
$originalPath = $env:PATH
Push-Location -LiteralPath $PSScriptRoot
try {
    cmake -P cmake/Bootstrap.cmake
    if ($LASTEXITCODE) { exit $LASTEXITCODE }

    $qtBin = Get-Content -LiteralPath build/tui/qt-bin.txt -Raw -Encoding UTF8
    $env:PATH = "$qtBin;$originalPath"
    if ($MyInvocation.ExpectingInput) {
        $input | & .\build\tui\bin\workshop.exe @args
    } else {
        & .\build\tui\bin\workshop.exe @args
    }
    exit $LASTEXITCODE
} finally {
    $env:PATH = $originalPath
    Pop-Location
}
