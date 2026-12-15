; Instalador Windows de EPMO TUNE PRO (Inno Setup 6)
; Compilar en Windows o en GitHub Actions (windows-latest trae Inno Setup):
;   iscc installer\EPMO-TUNE-PRO.iss
; Espera en dist\ : "EPMO TUNE PRO.vst3" (carpeta) y "EPMO TUNE PRO.exe"
#define AppName "EPMO TUNE PRO"
#define AppVersion "2.0.0"
#define Publisher "EPMO ENTERTAINMENT USA"

[Setup]
AppId={{8F8476B3-D570-406C-8991-34E1A416AD90}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#Publisher}
DefaultDirName={autopf}\EPMO\EPMO TUNE PRO
DefaultGroupName=EPMO
DisableProgramGroupPage=yes
OutputDir=..\dist
OutputBaseFilename=EPMO-TUNE-PRO-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
UninstallDisplayName={#AppName}

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
; VST3 a la carpeta común que leen FL Studio / Cubase / Studio One
Source: "..\dist\EPMO TUNE PRO.vst3\*"; DestDir: "{commoncf64}\VST3\EPMO TUNE PRO.vst3"; Flags: recursesubdirs ignoreversion
; Standalone para probar en tiempo real con micrófono
Source: "..\dist\EPMO TUNE PRO.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\EPMO TUNE PRO (Standalone)"; Filename: "{app}\EPMO TUNE PRO.exe"
Name: "{autodesktop}\EPMO TUNE PRO"; Filename: "{app}\EPMO TUNE PRO.exe"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Crear acceso directo en el escritorio"; GroupDescription: "Accesos directos:"

[Run]
Filename: "{app}\EPMO TUNE PRO.exe"; Description: "Abrir EPMO TUNE PRO ahora (probar con micrófono, usar auriculares)"; Flags: nowait postinstall skipifsilent
