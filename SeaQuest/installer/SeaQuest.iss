; Inno Setup Script for SeaQuest
; Generates a Windows installer (Setup.exe) with full uninstaller support.

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif

#ifndef NumericVersion
  #define NumericVersion "1.0.0.0"
#endif

#ifndef SourceDir
  #define SourceDir "..\dist\SeaQuest"
#endif

#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

#define AppName "SeaQuest"
#define AppPublisher "Thiago Marques"
#define AppURL "https://github.com/thiagocmarques/GEX2023_CapstoneProject"
#define AppExeName "SeaQuest.exe"

[Setup]
; Unique AppId so upgrades overwrite cleanly and Windows Add/Remove Programs tracks it
AppId={{8F6B2C1A-4D3E-4A9B-9E71-5C8D3E2F1A04}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
VersionInfoVersion={#NumericVersion}
VersionInfoTextVersion={#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppURL}
AppSupportURL={#AppURL}
AppUpdatesURL={#AppURL}

DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
AllowNoIcons=yes

; Allow installing for current user (no admin needed) or all users (Program Files)
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog

ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

OutputDir={#OutputDir}
OutputBaseFilename=SeaQuest_Setup_v{#AppVersion}
SetupIconFile=seaquest.ico

; Uninstaller configuration (registers in Windows Installed Apps / Control Panel)
Uninstallable=yes
UninstallDisplayName={#AppName}
UninstallDisplayIcon={app}\{#AppExeName}

Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExeName}"; WorkingDir: "{app}"
Name: "{group}\{cm:UninstallProgram,{#AppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExeName}"; WorkingDir: "{app}"; Description: "{cm:LaunchProgram,{#StringChange(AppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; Clean up saved high scores directory on uninstall
Type: filesandordirs; Name: "{userappdata}\SeaQuest"
