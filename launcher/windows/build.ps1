$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 $compiler="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
 & $compiler /nologo /target:winexe /optimize+ /r:System.Web.Extensions.dll /r:System.IO.Compression.FileSystem.dll /resource:assets/fight.png,arena /resource:assets/Barlow-ExtraBoldItalic.ttf,title /resource:assets/Barlow-SemiBold.ttf,body /win32icon:mons.ico /out:../UFC4MONS-Launcher.exe Launcher.cs SteamIntegration.cs
 if($LASTEXITCODE){throw 'Falha na compilação'}
} finally {Pop-Location}

