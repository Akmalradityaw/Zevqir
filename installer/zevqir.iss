#define MyAppName "Zevqir"
#ifndef MyAppVersion
  #define MyAppVersion "2.0.1"
#endif
#define MyAppPublisher "Akmalradityaw"
#define MyAppURL "https://github.com/Akmalradityaw/Zevqir"
#define MyAppExeName "zevqir.exe"

[Setup]
AppId={{B4E7A1D2-9C3F-4E2A-8B51-6D0F9A2C7E11}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}/releases
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog
ChangesEnvironment=yes
ChangesAssociations=yes
SetupIconFile=..\assets\zevqir-icon.ico
UninstallDisplayIcon={app}\zevqir-icon.ico
OutputDir=..\dist
OutputBaseFilename=zevqir-{#MyAppVersion}-setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "addpath"; Description: "Add Zevqir to PATH (recommended)"
Name: "associcon"; Description: "Register .zvk file icon and right-click 'Run with Zevqir'"
Name: "assocrun"; Description: "Run .zvk files on double-click (overrides editor default)"; Flags: unchecked

[Files]
Source: "..\build\zevqir.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\assets\zevqir-icon.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\examples\*"; DestDir: "{app}\examples"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\docs\*"; DestDir: "{app}\docs"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\CHANGELOG.md"; DestDir: "{app}"; Flags: ignoreversion

[Registry]
Root: HKA; Subkey: "Software\Classes\.zvk"; ValueType: string; ValueName: ""; ValueData: "Zevqir.SourceFile"; Flags: uninsdeletevalue; Tasks: associcon
Root: HKA; Subkey: "Software\Classes\Zevqir.SourceFile"; ValueType: string; ValueName: ""; ValueData: "Zevqir Source File"; Flags: uninsdeletekey; Tasks: associcon
Root: HKA; Subkey: "Software\Classes\Zevqir.SourceFile\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\zevqir-icon.ico,0"; Tasks: associcon
Root: HKA; Subkey: "Software\Classes\Zevqir.SourceFile\shell\RunWithZevqir"; ValueType: string; ValueName: ""; ValueData: "Run with Zevqir"; Tasks: associcon
Root: HKA; Subkey: "Software\Classes\Zevqir.SourceFile\shell\RunWithZevqir\command"; ValueType: string; ValueName: ""; ValueData: "cmd.exe /k """"{app}\zevqir.exe"" run ""%1"""""; Tasks: associcon
Root: HKA; Subkey: "Software\Classes\Zevqir.SourceFile\shell\open\command"; ValueType: string; ValueName: ""; ValueData: "cmd.exe /k """"{app}\zevqir.exe"" run ""%1"""""; Tasks: assocrun

[Code]
function EnvRootKey(): Integer;
begin
  if IsAdminInstallMode then
    Result := HKLM
  else
    Result := HKCU;
end;

function EnvSubKey(): string;
begin
  if IsAdminInstallMode then
    Result := 'SYSTEM\CurrentControlSet\Control\Session Manager\Environment'
  else
    Result := 'Environment';
end;

function NormDir(S: string): string;
begin
  Result := Uppercase(Trim(S));
  while (Length(Result) > 1) and (Result[Length(Result)] = '\') do
    Delete(Result, Length(Result), 1);
end;

function PathContains(Paths, Dir: string): Boolean;
var
  P: Integer;
  Entry, Target, Rest: string;
begin
  Result := False;
  Target := NormDir(Dir);
  Rest := Paths;
  while Rest <> '' do
  begin
    P := Pos(';', Rest);
    if P > 0 then
    begin
      Entry := Copy(Rest, 1, P - 1);
      Delete(Rest, 1, P);
    end
    else
    begin
      Entry := Rest;
      Rest := '';
    end;
    if (Entry <> '') and (NormDir(Entry) = Target) then
    begin
      Result := True;
      Exit;
    end;
  end;
end;

procedure AddToPath(Dir: string);
var
  Paths: string;
begin
  if not RegQueryStringValue(EnvRootKey(), EnvSubKey(), 'Path', Paths) then
    Paths := '';
  if PathContains(Paths, Dir) then
    Exit;
  if (Paths <> '') and (Paths[Length(Paths)] <> ';') then
    Paths := Paths + ';';
  Paths := Paths + Dir;
  RegWriteExpandStringValue(EnvRootKey(), EnvSubKey(), 'Path', Paths);
end;

procedure RemoveFromPath(Dir: string);
var
  Paths, Rest, Entry, NewPaths, Target: string;
  P: Integer;
  Changed: Boolean;
begin
  if not RegQueryStringValue(EnvRootKey(), EnvSubKey(), 'Path', Paths) then
    Exit;
  Target := NormDir(Dir);
  Rest := Paths;
  NewPaths := '';
  Changed := False;
  while Rest <> '' do
  begin
    P := Pos(';', Rest);
    if P > 0 then
    begin
      Entry := Copy(Rest, 1, P - 1);
      Delete(Rest, 1, P);
    end
    else
    begin
      Entry := Rest;
      Rest := '';
    end;
    if NormDir(Entry) = Target then
      Changed := True
    else if Entry <> '' then
    begin
      if NewPaths <> '' then
        NewPaths := NewPaths + ';';
      NewPaths := NewPaths + Entry;
    end;
  end;
  if Changed then
    RegWriteExpandStringValue(EnvRootKey(), EnvSubKey(), 'Path', NewPaths);
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if (CurStep = ssPostInstall) and WizardIsTaskSelected('addpath') then
    AddToPath(ExpandConstant('{app}'));
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
    RemoveFromPath(ExpandConstant('{app}'));
end;
