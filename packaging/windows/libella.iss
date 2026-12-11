; Inno Setup script for the LIBELLA Windows installer (64-bit).
;   iscc /DMyAppVersion=0.5.1 /DBuildDir=C:\path\to\build packaging\windows\libella.iss
#ifndef MyAppVersion
  #define MyAppVersion "0.0.0"
#endif
#ifndef BuildDir
  #define BuildDir "..\..\build"
#endif
#define Art BuildDir + "\Libella_artefacts\Release"

[Setup]
AppId={{8F3B1C52-4E1A-4C7B-9D2E-51F0A3E3A1B1}
AppName=Libella
AppVersion={#MyAppVersion}
AppVerName=Libella {#MyAppVersion}
AppPublisher=fiftyONE3
DefaultDirName={autopf}\fiftyONE3\Libella
DefaultGroupName=fiftyONE3
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir={#BuildDir}\installer
OutputBaseFilename=Libella-{#MyAppVersion}-Windows-x64-Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=Libella {#MyAppVersion}
UninstallDisplayIcon={app}\Libella.exe

[Types]
Name: "full";   Description: "VST3 plug-in and standalone application"
Name: "custom"; Description: "Custom"; Flags: iscustom

[Components]
Name: "vst3";       Description: "VST3 plug-in  (C:\Program Files\Common Files\VST3)"; Types: full custom
Name: "standalone"; Description: "Standalone application";                         Types: full custom

[Files]
Source: "{#Art}\VST3\Libella.vst3\*"; DestDir: "{commoncf64}\VST3\Libella.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: vst3
Source: "{#Art}\Standalone\Libella.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: standalone

[Icons]
Name: "{autoprograms}\Libella"; Filename: "{app}\Libella.exe"; Components: standalone
Name: "{autodesktop}\Libella";  Filename: "{app}\Libella.exe"; Components: standalone; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Components: standalone; Flags: unchecked

[Run]
Filename: "{app}\Libella.exe"; Description: "Start Libella"; Flags: nowait postinstall skipifsilent; Components: standalone

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Libella.vst3"
