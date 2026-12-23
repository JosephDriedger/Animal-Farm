; Windows installer for the packaged game. Needs Inno Setup 6 and a Shipping build in Build\Release\Windows.
;   "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" Scripts\installer\AnimalFarm.iss
; Output: Build\AnimalFarm-Setup-<version>.exe
#define AppVersion "1.1.0"
#define Build "..\..\Build\Release\Windows"

[Setup]
; Never change AppId: it is how an update finds the installed game.
AppId={{37E5C6CF-F84B-4323-9FAE-01226F9B15A2}
AppName=Animal Farm
AppVersion={#AppVersion}
AppPublisher=Joey Driedger
AppPublisherURL=https://joeydriedger.ca/projects/animal-farm
VersionInfoVersion={#AppVersion}
DefaultDirName={autopf}\Animal Farm
DisableProgramGroupPage=yes
; For this user only unless they choose otherwise, so no administrator prompt.
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
OutputDir=..\..\Build
OutputBaseFilename=AnimalFarm-Setup-{#AppVersion}
Compression=lzma2/normal
SolidCompression=no
WizardStyle=modern
UninstallDisplayIcon={app}\AnimalFarm.exe

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

[Files]
Source: "{#Build}\*"; DestDir: "{app}"; Excludes: "Manifest_*.txt,*.pdb"; Flags: recursesubdirs createallsubdirs ignoreversion

[Icons]
Name: "{autoprograms}\Animal Farm"; Filename: "{app}\AnimalFarm.exe"
Name: "{autodesktop}\Animal Farm"; Filename: "{app}\AnimalFarm.exe"; Tasks: desktopicon

; Saved farms are in %LOCALAPPDATA%\AnimalFarm and are kept when the game is uninstalled.
[Run]
Filename: "{app}\AnimalFarm.exe"; Description: "{cm:LaunchProgram,Animal Farm}"; Flags: nowait postinstall skipifsilent
