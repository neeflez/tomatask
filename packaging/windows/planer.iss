; Inno Setup script for the Windows installer. Installs per user, so no
; administrator rights are needed, and adds a Start menu entry.

#ifndef Version
  #define Version "dev"
#endif

[Setup]
AppId={{6D1F7A52-3C1B-4E0A-9B7E-5A2C8F1D4E21}
AppName=Planer
AppVersion={#Version}
AppPublisher=Miłosz Polinceusz
AppPublisherURL=https://github.com/neeflez/planer
DefaultDirName={localappdata}\Programs\Planer
DefaultGroupName=Planer
PrivilegesRequired=lowest
DisableProgramGroupPage=yes
OutputBaseFilename=Planer-setup-x64
SetupIconFile=planer.ico
UninstallDisplayIcon={app}\planer.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{group}\Planer"; Filename: "{app}\planer.exe"
Name: "{autodesktop}\Planer"; Filename: "{app}\planer.exe"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked

[Run]
Filename: "{app}\planer.exe"; Description: "Start Planer"; Flags: nowait postinstall skipifsilent
