; The player's installer (docs/LAUNCHER.md "The installer"): tools\package-together.ps1 -Installer compiles it with Inno Setup 6 from the package folder.
;   ISCC.exe /DAppVersion=0.2.0 /DPackage=<folder> /O<out> tools\installer\bf3vr.iss
; For this Windows user only: no administrator rights asked, since the mod writes its settings and logs beside its programs. The player's own files
; (SettingsFiles) are written only where they aren't there yet, so an update keeps them, and uninstalling leaves them and the logs behind.
#ifndef AppVersion
  #error AppVersion is missing
#endif
#ifndef Package
  #error Package is missing
#endif
#define SettingsFiles "bf3vr.ini,aimroute.txt,grip.txt,pistol.txt,m320grip.bin"

[Setup]
AppId={{6E0C7A52-3B5F-4B0E-9D52-BF3A11C2E7D4}
AppName=BF3 VR
AppVersion={#AppVersion}
AppVerName=BF3 VR {#AppVersion}
AppPublisher=DanInDev
AppPublisherURL=https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer
AppSupportURL=https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer/issues
VersionInfoVersion={#AppVersion}
VersionInfoProductName=BF3 VR
DefaultDirName={autopf}\BF3 VR
PrivilegesRequired=lowest
DisableProgramGroupPage=yes
DisableDirPage=auto
DisableReadyPage=yes
UsePreviousAppDir=yes
DirExistsWarning=no
OutputBaseFilename=BF3-VR-Setup
SetupIconFile=..\..\src\launcher\art\launcher.ico
UninstallDisplayIcon={app}\bf3vr_launcher.exe
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
MinVersion=10.0
CloseApplications=yes
RestartApplications=no
#ifdef Sign
SignTool=bf3vr
#endif

[Tasks]
Name: desktopicon; Description: "Put BF3 VR on the desktop"

[Files]
Source: "{#Package}\*"; DestDir: "{app}"; Excludes: "{#SettingsFiles}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Package}\bf3vr.ini"; DestDir: "{app}"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "{#Package}\aimroute.txt"; DestDir: "{app}"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "{#Package}\grip.txt"; DestDir: "{app}"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "{#Package}\pistol.txt"; DestDir: "{app}"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "{#Package}\m320grip.bin"; DestDir: "{app}"; Flags: onlyifdoesntexist uninsneveruninstall

[Icons]
Name: "{autoprograms}\BF3 VR"; Filename: "{app}\bf3vr_launcher.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\BF3 VR"; Filename: "{app}\bf3vr_launcher.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\bf3vr_launcher.exe"; Description: "Open BF3 VR"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent
; (an update from the launcher, /SILENT: it opens again)
Filename: "{app}\bf3vr_launcher.exe"; WorkingDir: "{app}"; Flags: nowait; Check: FromLauncher

[Code]
function FromLauncher: Boolean;
begin
  Result := WizardSilent and (ExpandConstant('{param:REOPEN|0}') = '1');
end;
