; Inno Setup script for Scrint. Built by .github/workflows/release.yml:
;   iscc /DAppVersion=1.2.3 /DSourceDir=<deployed files> /DOutputDir=<out> installer\scrint.iss

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\dist"
#endif
#ifndef OutputDir
  #define OutputDir "..\installer-out"
#endif

[Setup]
AppId={{6F3A1C52-8E4B-4C1D-9B6A-5D2E7F0A3B91}
AppName=Scrint
AppVersion={#AppVersion}
AppVerName=Scrint {#AppVersion}
AppPublisher=Safturento
AppPublisherURL=https://github.com/Safturento/scrint
AppUpdatesURL=https://github.com/Safturento/scrint/releases
; Per-user install: no admin prompt, and the in-app updater can install silently.
PrivilegesRequired=lowest
DefaultDirName={autopf}\Scrint
DefaultGroupName=Scrint
DisableProgramGroupPage=yes
OutputDir={#OutputDir}
OutputBaseFilename=Scrint-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayIcon={app}\scrint.exe
UninstallDisplayName=Scrint
CloseApplications=force
RestartApplications=no

[Tasks]
Name: "startup"; Description: "Start Scrint when I sign in to Windows"; GroupDescription: "Options:"
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Options:"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Scrint"; Filename: "{app}\scrint.exe"
Name: "{group}\Scrint Settings"; Filename: "{app}\scrint.exe"; Parameters: "--settings"
Name: "{group}\Uninstall Scrint"; Filename: "{uninstallexe}"
Name: "{autodesktop}\Scrint"; Filename: "{app}\scrint.exe"; Tasks: desktopicon

[Registry]
; Same value Scrint's own "Start when I sign in" setting writes.
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "Scrint"; \
  ValueData: """{app}\scrint.exe"""; Tasks: startup; Flags: uninsdeletevalue; Check: not WizardSilent
; (Skipped on silent in-app updates, so turning it off in Scrint's settings sticks.)

[Run]
; Interactive install: offer to launch. Silent install (in-app update): always relaunch.
Filename: "{app}\scrint.exe"; Description: "Start Scrint now"; Flags: nowait postinstall skipifsilent
Filename: "{app}\scrint.exe"; Flags: nowait; Check: WizardSilent

[UninstallRun]
Filename: "{cmd}"; Parameters: "/C taskkill /IM scrint.exe /F"; Flags: runhidden; RunOnceId: "KillScrint"

[UninstallDelete]
Type: filesandordirs; Name: "{app}"
