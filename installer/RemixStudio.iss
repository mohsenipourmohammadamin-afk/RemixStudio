#define AppName "Remix Studio"
#define AppVersion "0.1.0"
#define AppPublisher "Remix Studio"

[Setup]
AppId={{B1A2C3D4-E5F6-47A8-9012-ABCDEF012345}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\Remix Studio
DefaultGroupName=Remix Studio
OutputDir=..\release
OutputBaseFilename=RemixStudio-Setup-0.1.0
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
UninstallDisplayIcon={app}\Remix Studio.exe

[Files]
Source: "..\build\RemixStudio_artefacts\Release\Remix Studio.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Remix Studio"; Filename: "{app}\Remix Studio.exe"
Name: "{autodesktop}\Remix Studio"; Filename: "{app}\Remix Studio.exe"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"

[Run]
Filename: "{app}\Remix Studio.exe"; Description: "Launch Remix Studio"; Flags: postinstall nowait skipifsilent
