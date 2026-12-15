#ifndef PayloadDir
  #error Specify /DPayloadDir=<absolute path to the Release build directory>
#endif

#define SetupLock "LeonidaCordSetup"

[Setup]
AppId={{703ECB6E-E526-4AE2-A86F-69609C146E65}
AppName=LeonidaCord
AppVersion=1.0.7
DefaultDirName={localappdata}\Programs\LeonidaCord
DefaultGroupName=LeonidaCord
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
OutputDir=..\bin
OutputBaseFilename=LeonidaCord-Setup
Compression=lzma2
SolidCompression=yes
CloseApplications=no
SetupMutex={#SetupLock}
AppMutex=Local\LeonidaCord-1580938487501168728
UninstallDisplayIcon={app}\LeonidaCord.exe
SetupLogging=yes

[Files]
Source: "{#PayloadDir}\LeonidaCord.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PayloadDir}\LeonidaCord.exe"; DestDir: "{app}\repair"; Flags: ignoreversion
Source: "{#PayloadDir}\LeonidaCordPresence.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PayloadDir}\leonidacord-doctor.exe"; Flags: dontcopy
Source: "{#PayloadDir}\leonidacord-doctor.exe"; DestDir: "{app}\repair"; Flags: ignoreversion
Source: "{#PayloadDir}\LeonidaCordVodka.dll"; Flags: dontcopy
Source: "{#PayloadDir}\LeonidaCordVodka.dll"; DestDir: "{app}\repair"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\THIRD_PARTY_NOTICES.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "manage-vodka.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "manage-vodka.ps1"; Flags: dontcopy
Source: "leonidacord.example.ini"; DestDir: "{app}"; Flags: ignoreversion
Source: "leonidacord.example.ini"; Flags: dontcopy
Source: "{#PayloadDir}\LeonidaCordVise.asi"; Flags: dontcopy
Source: "{#PayloadDir}\LeonidaCordVise.asi"; DestDir: "{app}\repair"; Flags: ignoreversion
Source: "..\documentation\VISE.md"; DestDir: "{app}"; Flags: ignoreversion

[InstallDelete]
Type: files; Name: "{app}\discord_partner_sdk.dll"

[UninstallDelete]
Type: files; Name: "{app}\LeonidaCord.log"

[Code]
var
  VodkaPage: TInputDirWizardPage;
  IntegrationError: String;

function QuoteArgument(Value: String): String;
begin
  if Copy(Value, Length(Value), 1) = '\' then Value := Value + '\';
  Result := '"' + Value + '"';
end;

function RunVodkaTool(const Action, Directory: String): String;
var
  Params: String;
  ExitCode, LineIndex: Integer;
  Output: TExecOutput;
begin
  Params := '-NoProfile -NonInteractive -ExecutionPolicy Bypass -File ' +
    QuoteArgument(Directory + '\manage-vodka.ps1') + ' ' + Action + ' ' +
    QuoteArgument(ExpandConstant('{app}'));
  if Action <> 'Remove' then
    Params := Params + ' -VodkaDirectory ' + QuoteArgument(Trim(VodkaPage.Values[0]));
  if not ExecAndCaptureOutput(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
    Params, Directory, SW_HIDE, ewWaitUntilTerminated, ExitCode, Output) then
    Result := 'Could not start the Vodka integration tool. ' + SysErrorMessage(ExitCode)
  else if ExitCode = 0 then begin
    Result := '';
    for LineIndex := 0 to GetArrayLength(Output.StdOut) - 1 do Log(Output.StdOut[LineIndex]);
  end else if GetArrayLength(Output.StdErr) > 0 then
    Result := Output.StdErr[0]
  else
    Result := 'The Vodka integration tool stopped with exit code ' + IntToStr(ExitCode) + '.';
  if Result <> '' then Log(Result);
end;

procedure InitializeWizard;
begin
  VodkaPage := CreateInputDirPage(wpSelectDir, 'Select your Vodka folder',
    'Choose the folder that contains your Vodka installation.',
    'Select the folder containing vodka.exe and vodka-launcher.exe.', False, '');
  VodkaPage.Add('Vodka folder');
  VodkaPage.Values[0] := ExpandConstant('{param:VODKA|}');
  if VodkaPage.Values[0] = '' then VodkaPage.Values[0] := GetPreviousData('VodkaFolder', '');
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := (CurPageID <> VodkaPage.ID) or (Trim(VodkaPage.Values[0]) <> '');
  if not Result then SuppressibleMsgBox('Select the Vodka folder.', mbError, MB_OK, IDOK);
end;

function UpdateReadyMemo(Space, NewLine, MemoUserInfoInfo, MemoDirInfo, MemoTypeInfo,
  MemoComponentsInfo, MemoGroupInfo, MemoTasksInfo: String): String;
begin
  Result := 'Vodka folder' + NewLine + Space + VodkaPage.Values[0];
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if (Trim(VodkaPage.Values[0]) = '') or
    (not FileExists(VodkaPage.Values[0] + '\vodka.exe')) or
    (not FileExists(VodkaPage.Values[0] + '\vodka-launcher.exe')) then begin
    Result := 'Select the Vodka folder containing vodka.exe and vodka-launcher.exe.';
    Exit;
  end;
  ExtractTemporaryFile('manage-vodka.ps1');
  ExtractTemporaryFile('leonidacord.example.ini');
  ExtractTemporaryFile('LeonidaCordVise.asi');
  ExtractTemporaryFile('LeonidaCordVodka.dll');
  ExtractTemporaryFile('leonidacord-doctor.exe');
  Result := RunVodkaTool('Check', ExpandConstant('{tmp}'));
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then begin
    try IntegrationError := RunVodkaTool('Apply', ExpandConstant('{tmp}'));
    except IntegrationError := GetExceptionMessage; Log(IntegrationError); end;
    if IntegrationError <> '' then
      SuppressibleMsgBox('Setup could not update the Vodka integration.' + #13#10#13#10 +
        IntegrationError, mbError, MB_OK, IDOK);
  end;
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if (CurPageID = wpFinished) and (IntegrationError <> '') then begin
    WizardForm.FinishedHeadingLabel.Caption := 'Vodka integration could not be updated';
    WizardForm.FinishedLabel.Caption := IntegrationError + #13#10#13#10 + 'Resolve the error and rerun setup.';
  end else if CurPageID = wpFinished then
    WizardForm.FinishedLabel.Caption := WizardForm.FinishedLabel.Caption + #13#10#13#10 +
      'To customize your Discord card, edit leonidacord.ini in the selected Vodka folder.';
end;

function GetCustomSetupExitCode: Integer;
begin
  Result := 0;
  if IntegrationError <> '' then Result := 9;
end;

procedure RegisterPreviousData(PreviousDataKey: Integer);
begin
  SetPreviousData(PreviousDataKey, 'VodkaFolder', VodkaPage.Values[0]);
end;

function InitializeUninstall: Boolean;
begin
  Result := not CheckForMutexes('{#SetupLock}');
  if Result then CreateMutex('{#SetupLock}')
  else SuppressibleMsgBox('Close LeonidaCord Setup before uninstalling.', mbError, MB_OK, IDOK);
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  ErrorText: String;
begin
  if CurUninstallStep = usUninstall then begin
    ErrorText := RunVodkaTool('Remove', ExpandConstant('{app}'));
    if ErrorText <> '' then RaiseException(ErrorText);
  end;
end;
