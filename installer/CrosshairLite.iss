#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif

[Setup]
AppId={{C1D7D8A3-5D4C-43E5-9747-431A3196E828}}
AppName=CrosshairLite
AppVersion={#AppVersion}
AppPublisher=pattore1
DefaultDirName={localappdata}\Programs\CrosshairLite
DefaultGroupName=CrosshairLite
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
UninstallFilesDir={app}
UninstallDisplayIcon={app}\CrosshairLite.exe
SetupIconFile=..\assets\CrosshairLite.ico
OutputDir=..\dist
OutputBaseFilename=CrosshairLite-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "Crea un collegamento sul desktop"; GroupDescription: "Collegamenti aggiuntivi:"

[Files]
Source: "..\CrosshairLite.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\CrosshairLite"; Filename: "{app}\CrosshairLite.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\CrosshairLite"; Filename: "{app}\CrosshairLite.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\CrosshairLite.exe"; Description: "Avvia CrosshairLite"; Flags: nowait postinstall skipifsilent
