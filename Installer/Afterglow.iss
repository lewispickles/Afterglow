; Builds the Windows installer. Run Installer\package.ps1 rather than compiling this directly.

#ifndef AppVersion
  #error Run Installer\package.ps1, which passes in the version
#endif

#define AppName "AFTERGLOW"
#define AppExe "AFTERGLOW.exe"
#define Artefacts "..\build\Afterglow_artefacts"

[Setup]
; Identifies the app to Windows. Never change it, or upgrades will install a second copy.
AppId={{7E0B2C5A-4C1D-4E0B-9B57-3A61F0D2C8E4}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=lewispickles
AppPublisherURL=https://github.com/lewispickles/Afterglow
VersionInfoVersion={#AppVersion}
DefaultDirName={autopf}\{#AppName}
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\{#AppExe}
SetupIconFile={#Artefacts}\JuceLibraryCode\icon.ico
WizardStyle=modern
; Installs for the current user, so it needs no administrator password.
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
CloseApplications=yes
OutputDir=..\dist
OutputBaseFilename=AFTERGLOW-{#AppVersion}-Setup
SolidCompression=yes

[Tasks]
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#Artefacts}\Release\{#AppExe}"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Artefacts}\Release\AFTERGLOW Link.vst3\*"; DestDir: "{app}\AFTERGLOW Link.vst3"; Flags: ignoreversion recursesubdirs
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent
; The updater asks for this when someone chooses to restart.
Filename: "{app}\{#AppExe}"; Flags: nowait; Check: ShouldRelaunch

[Code]
function ShouldRelaunch: Boolean;
begin
  Result := ExpandConstant('{param:RELAUNCH|0}') = '1';
end;

{ The updater starts this just before the app has finished closing. }
function InitializeSetup: Boolean;
var
  Attempts: Integer;
begin
  if WizardSilent then
    for Attempts := 1 to 150 do
    begin
      if not CheckForMutexes('AFTERGLOW-Running') then
        Break;
      Sleep(100);
    end;

  Result := True;
end;
