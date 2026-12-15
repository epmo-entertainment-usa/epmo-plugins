; Instalador Windows x64 de EPMO TUNE PRO (Inno Setup 6)
; Compilar en Windows o en GitHub Actions (windows-latest trae Inno Setup):
;   iscc installer\EPMO-TUNE-PRO.iss
; Espera en dist\ (ya verificado por el workflow): carpeta
; "EPMO TUNE PRO.vst3" de 64 bits y "EPMO TUNE PRO.exe" (Standalone).
; El Setup se escribe en dist\ y el workflow lo mete DENTRO del ZIP
; final de 64 bits (sin ZIP dentro de ZIP). No usar con binarios Win32.
#define AppName "EPMO TUNE PRO"
#define AppVersion "2.0.0"
#define Publisher "EPMO ENTERTAINMENT USA"

[Setup]
AppId={{8F8476B3-D570-406C-8991-34E1A416AD90}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#Publisher}
VersionInfoVersion={#AppVersion}
VersionInfoCompany={#Publisher}
VersionInfoDescription={#AppName} — Instalador Windows 64 bits
DefaultDirName={autopf}\EPMO\EPMO TUNE PRO
DefaultGroupName=EPMO
DisableProgramGroupPage=yes
OutputDir=..\dist
OutputBaseFilename=EPMO-TUNE-PRO-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
; x64 a secas (no x64compatible) para que compile también en Inno Setup
; 6.0-6.2; el plugin es x64 nativo y no debe instalarse en Windows ARM.
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
; Admin: el VST3 va a la carpeta común de Program Files.
PrivilegesRequired=admin
WizardStyle=modern
UninstallDisplayName={#AppName}
UninstallDisplayIcon={app}\EPMO TUNE PRO.exe
CloseApplications=yes

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
; VST3 a la carpeta común que leen FL Studio / Cubase / Studio One
Source: "..\dist\EPMO TUNE PRO.vst3\*"; DestDir: "{commoncf64}\VST3\EPMO TUNE PRO.vst3"; Flags: recursesubdirs ignoreversion
; Standalone para probar en tiempo real con micrófono
Source: "..\dist\EPMO TUNE PRO.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\GUIA-INSTALACION-v2.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\EPMO TUNE PRO (Standalone)"; Filename: "{app}\EPMO TUNE PRO.exe"
Name: "{autodesktop}\EPMO TUNE PRO"; Filename: "{app}\EPMO TUNE PRO.exe"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Crear acceso directo en el escritorio"; GroupDescription: "Accesos directos:"

[Run]
Filename: "{app}\EPMO TUNE PRO.exe"; Description: "Abrir EPMO TUNE PRO ahora (probar con micrófono, usar auriculares)"; Flags: nowait postinstall skipifsilent
