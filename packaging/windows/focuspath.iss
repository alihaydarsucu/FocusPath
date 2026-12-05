; Per-user installer for FocusPath. Built by package.ps1:
;   ISCC /DAppVersion=0.3.0 /DSourceDir=dist\FocusPath /DOutputDir=dist focuspath.iss
; Installs to %LOCALAPPDATA%\Programs\FocusPath without asking for admin
; rights. Uninstalling keeps your sessions (they live in %LOCALAPPDATA%\FocusPath).

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif

[Setup]
AppId={{8C1E3A57-3F7B-4C55-9E2B-0F6C1D4A9B21}
AppName=FocusPath
AppVersion={#AppVersion}
AppVerName=FocusPath {#AppVersion}
AppPublisher=FocusPath
AppPublisherURL=https://github.com/alihaydarsucu/FocusPath
AppSupportURL=https://github.com/alihaydarsucu/FocusPath/issues
DefaultDirName={autopf}\FocusPath
DefaultGroupName=FocusPath
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutputDir}
OutputBaseFilename=FocusPath-{#AppVersion}-windows-x64-setup
SetupIconFile=focuspath.ico
UninstallDisplayIcon={app}\FocusPath.exe
LicenseFile={#SourceDir}\LICENSE.txt
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "turkish"; MessagesFile: "compiler:Languages\Turkish.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{autoprograms}\FocusPath"; Filename: "{app}\FocusPath.exe"
Name: "{autodesktop}\FocusPath"; Filename: "{app}\FocusPath.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\FocusPath.exe"; Description: "{cm:LaunchProgram,FocusPath}"; Flags: nowait postinstall skipifsilent
