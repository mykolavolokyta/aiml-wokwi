$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    docker build -t roomlight-idf:5.5.2 docker
    if ($LASTEXITCODE) { throw 'Docker build failed' }
    docker run --rm -v "${PWD}:/workspace" -w /workspace roomlight-idf:5.5.2 idf.py -C firmware build
    if ($LASTEXITCODE) { throw 'ESP-IDF build failed' }
} finally { Pop-Location }
