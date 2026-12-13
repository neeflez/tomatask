; Inno Setup script for the Windows installer. Installs per user, so no
; administrator rights are needed, and adds a Start menu entry.

#ifndef Version
  #define Version "dev"
#endif

[Setup]
AppId={{6D1F7A52-3C1B-4E0A-9B7E-5A2C8F1D4E21}
AppName=Tomatask
AppVersion={#Version}
AppPublisher=Miłosz Polinceusz
AppPublisherURL=https://github.com/neeflez/tomatask
DefaultDirName={localappdata}\Programs\Tomatask
DefaultGroupName=Tomatask
PrivilegesRequired=lowest
DisableProgramGroupPage=yes
OutputBaseFilename=Tomatask-setup-x64
SetupIconFile=tomatask.ico
UninstallDisplayIcon={app}\tomatask.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{group}\Tomatask"; Filename: "{app}\tomatask.exe"
Name: "{autodesktop}\Tomatask"; Filename: "{app}\tomatask.exe"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked

[Run]
Filename: "{app}\tomatask.exe"; Description: "Start Tomatask"; Flags: nowait postinstall skipifsilent
