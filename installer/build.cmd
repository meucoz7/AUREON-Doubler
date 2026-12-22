@echo off
setlocal
cd /d "%~dp0.."
set "P=build\Doubler_artefacts\Release\VST3\AUREON Doubler.vst3\Contents"
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /target:winexe /out:AUREON-Doubler-Setup.exe /nologo /platform:x64 /optimize+ /win32icon:installer\Aureon.ico /codepage:65001 "/resource:%P%\x86_64-win\AUREON Doubler.vst3,effect" "/resource:%P%\Resources\moduleinfo.json,metadata" /resource:project.json,project /r:System.Drawing.dll /r:System.Windows.Forms.dll installer\Setup.cs
exit /b %errorlevel%

