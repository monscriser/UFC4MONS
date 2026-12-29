$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 $folder=New-Item -ItemType Directory -Path (Join-Path $env:TEMP ("mons-tests-"+[guid]::NewGuid()))
 & "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /define:TEST /main:Test /r:System.Web.Extensions.dll /r:System.IO.Compression.FileSystem.dll /resource:assets/fight.png,arena /resource:assets/Barlow-ExtraBoldItalic.ttf,title /resource:assets/Barlow-SemiBold.ttf,body "/out:$folder\Test.exe" Launcher.cs SteamIntegration.cs Test.cs
 if($LASTEXITCODE){throw 'Falha na compilação'}
 Copy-Item "$folder\Test.exe" "$folder\Dummy.exe"
 & "$folder\Test.exe"
 if($LASTEXITCODE){throw 'Falha nos testes'}
} finally {Pop-Location}

