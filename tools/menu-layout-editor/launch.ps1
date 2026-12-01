param([switch]$NoOpen)
$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$statePath = Join-Path $repo 'work/menu-layout-editor/server.json'
if (Test-Path -LiteralPath $statePath) {
    try {
        $state = Get-Content -LiteralPath $statePath -Raw | ConvertFrom-Json
        $process = Get-CimInstance Win32_Process -Filter ('ProcessId=' + $state.pid)
        if ($process.CommandLine -match 'menu-layout-editor[/\\]server.py') {
            $catalog = Invoke-RestMethod -Uri ($state.url + 'api/catalog') -TimeoutSec 3
            if ($catalog.profile.schema -eq 'outrun.pause-layout.v1') {
                if (-not $NoOpen) { Start-Process $state.url }
                Write-Output $state.url
                exit 0
            }
        }
    } catch { }
}
$preview = Join-Path $repo 'work/arcade-report/lasv-dev-build/Release/menu_layout_preview.exe'
if (-not (Test-Path -LiteralPath $preview)) {
    throw 'Build the menu_layout_preview CMake target first. See tools/menu-layout-editor/README.md.'
}
$python = (Get-Command python -ErrorAction Stop).Source
$server = Join-Path $PSScriptRoot 'server.py'
Start-Process -FilePath $python -ArgumentList @(('"' + $server + '"'), '--no-open', '--port', '59106') -WindowStyle Hidden
for ($attempt = 0; $attempt -lt 60; $attempt++) {
    Start-Sleep -Milliseconds 200
    try {
        $catalog = Invoke-RestMethod -Uri 'http://127.0.0.1:59106/api/catalog' -TimeoutSec 1
        if ($catalog.profile.schema -eq 'outrun.pause-layout.v1') {
            if (-not $NoOpen) { Start-Process 'http://127.0.0.1:59106/' }
            Write-Output 'http://127.0.0.1:59106/'
            exit 0
        }
    } catch { }
}
throw 'The native menu preview did not start. Check work/menu-layout-editor/native.log.'
