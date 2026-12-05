; Installer voor CustomTrainer (GTA V Enhanced, alleen Story Mode).
; Bouwen: .\scripts\package.ps1
;
; Script Hook V mag niet worden meegeleverd (voorwaarden van de maker). De installer
; controleert of het aanwezig is en past bij de game, en installeert anders een zip
; die de speler zelf van de officiele site downloadt.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef Stage
  #define Stage "..\build\package"
#endif

#define AppName "CustomTrainer voor GTA V Enhanced"
#define GameExe "GTA5_Enhanced.exe"
#define ShvUrl "https://www.dev-c.com/gtav/scripthookv/"
#define DataDir "{app}\CustomTrainer"

[Setup]
AppId={{7C0BF340-42AD-45E1-BD9A-614E2A3FF529}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=mvleest-code
AppPublisherURL=https://github.com/mvleest-code/gta5-enhanced-trainer
AppSupportURL=https://github.com/mvleest-code/gta5-enhanced-trainer/issues
VersionInfoVersion={#AppVersion}
DefaultDirName={code:GetDefaultGameDir}
AppendDefaultDirName=no
DirExistsWarning=no
UsePreviousAppDir=yes
DisableProgramGroupPage=yes
UninstallFilesDir={#DataDir}\uninstall
UninstallDisplayName={#AppName}
OutputBaseFilename=CustomTrainer-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
; Voor games buiten Program Files: setup.exe /CURRENTUSER installeert zonder adminrechten.
PrivilegesRequiredOverridesAllowed=commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
CloseApplications=yes
ShowLanguageDialog=auto

[Languages]
Name: "nl"; MessagesFile: "compiler:Languages\Dutch.isl"; InfoBeforeFile: "info-nl.txt"
Name: "en"; MessagesFile: "compiler:Default.isl"; InfoBeforeFile: "info-en.txt"

[CustomMessages]
nl.SelectGameDir=Kies de installatiemap van GTA V Enhanced (de map met GTA5_Enhanced.exe). De installer heeft hem automatisch gezocht.
en.SelectGameDir=Select the GTA V Enhanced install folder (the folder containing GTA5_Enhanced.exe). The installer tried to find it automatically.
nl.NotGameDir=In deze map staat GTA V Enhanced niet.%n%nKies de map waarin GTA5_Enhanced.exe staat.%n%nTip: Steam > rechtsklik op de game > Beheren > Lokale bestanden doorbladeren.
en.NotGameDir=GTA V Enhanced was not found in this folder.%n%nSelect the folder that contains GTA5_Enhanced.exe.%n%nTip: Steam > right-click the game > Manage > Browse local files.
nl.GameRunning=GTA V draait nog. Sluit de game en klik daarna op Volgende.
en.GameRunning=GTA V is still running. Close the game, then click Next.
nl.ShvTitle=Script Hook V
en.ShvTitle=Script Hook V
nl.ShvDesc=De trainer heeft Script Hook V nodig. Dat mag niet worden meegeleverd, dus je downloadt het zelf (gratis, 1 klik).
en.ShvDesc=The trainer needs Script Hook V. It may not be bundled, so you download it yourself (free, one click).
nl.ShvOpen=1. Officiele downloadpagina openen
en.ShvOpen=1. Open official download page
nl.ShvPick=2. Gedownloade zip kiezen...
en.ShvPick=2. Choose downloaded zip...
nl.ShvSteps=Klik op 1, download daar de nieuwste "Script Hook V" (niet de SDK), en klik dan op 2. Staat de zip in je map Downloads, dan vindt de installer hem vanzelf.
en.ShvSteps=Click 1, download the latest "Script Hook V" there (not the SDK), then click 2. If the zip is in your Downloads folder the installer finds it automatically.
nl.ShvOk=Script Hook V is aanwezig (build %1) en past bij je game (build %2).
en.ShvOk=Script Hook V is installed (build %1) and matches your game (build %2).
nl.ShvOld=Script Hook V is aanwezig, maar is voor build %1 en je game is build %2. Download de nieuwste versie en kies de zip. Is er nog geen versie voor jouw build, wacht dan op een update van Script Hook V.
en.ShvOld=Script Hook V is installed, but it is for build %1 and your game is build %2. Download the latest version and choose the zip. If there is no version for your build yet, wait for a Script Hook V update.
nl.ShvMissing=Script Hook V is nog niet geinstalleerd.
en.ShvMissing=Script Hook V is not installed yet.
nl.ShvNoLoader=Let op: de ASI-loader (xinput1_4.dll) ontbreekt. Kies de Script Hook V-zip, dan wordt hij mee geinstalleerd.
en.ShvNoLoader=Note: the ASI loader (xinput1_4.dll) is missing. Choose the Script Hook V zip to install it.
nl.ShvZip=Wordt geinstalleerd uit: %1
en.ShvZip=Will be installed from: %1
nl.ShvNativeTrainer=Tip: NativeTrainer.asi staat ook in je gamemap. Die gebruikt dezelfde toetsen; verwijder hem als je last hebt van conflicten.
en.ShvNativeTrainer=Tip: NativeTrainer.asi is also in your game folder. It uses the same keys; remove it if they conflict.
nl.ShvBadZip=Dit lijkt geen Script Hook V-zip: ScriptHookV.dll staat er niet in.%n%nDownload "Script Hook V" (niet de SDK) van de officiele pagina.
en.ShvBadZip=This does not look like a Script Hook V zip: it does not contain ScriptHookV.dll.%n%nDownload "Script Hook V" (not the SDK) from the official page.
nl.ShvSkip=Zonder Script Hook V werkt de trainer nog niet. Je kunt dit later alsnog doen door de installer opnieuw te starten.%n%nToch doorgaan?
en.ShvSkip=Without Script Hook V the trainer will not work yet. You can do this later by running the installer again.%n%nContinue anyway?
nl.ShvFailed=Script Hook V kon niet worden geinstalleerd (code %1). De trainer zelf is wel geinstalleerd.%n%nPak de zip handmatig uit in de gamemap of start de installer opnieuw.
en.ShvFailed=Script Hook V could not be installed (code %1). The trainer itself was installed.%n%nExtract the zip into the game folder manually or run the installer again.
nl.ZipFilter=Script Hook V-zip (*.zip)|*.zip
en.ZipFilter=Script Hook V zip (*.zip)|*.zip
nl.UninstShv=De installer heeft ook Script Hook V en de ASI-loader geplaatst. Die ook verwijderen?%n%nKies Ja als je weer GTA Online wilt spelen (zet dan ook BattlEye weer aan).
en.UninstShv=The installer also placed Script Hook V and the ASI loader. Remove those too?%n%nChoose Yes if you want to play GTA Online again (also re-enable BattlEye).
nl.Done=Zet BattlEye uit voor Story Mode (Rockstar Games Launcher > Instellingen > GTA V Enhanced), start de game, kies Story Mode en druk op INSERT.
en.Done=Disable BattlEye for Story Mode (Rockstar Games Launcher > Settings > GTA V Enhanced), start the game, choose Story Mode and press INSERT.

[Files]
Source: "shv-helper.ps1"; Flags: dontcopy
Source: "{#Stage}\CustomTrainer.asi"; DestDir: "{app}"; Flags: ignoreversion
; Instellingen en profielen van de speler nooit overschrijven of verwijderen.
Source: "{#Stage}\config\defaults.json"; DestDir: "{#DataDir}"; DestName: "config.json"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "{#Stage}\config\hud.default.json"; DestDir: "{#DataDir}\profiles"; DestName: "Default.json"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "{#Stage}\docs\*"; DestDir: "{#DataDir}\docs"; Flags: recursesubdirs createallsubdirs ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{#DataDir}\docs"

[Code]
var
  ShvPage: TWizardPage;
  ShvStatus: TNewStaticText;
  ShvZipPath: String;
  ShvWasPresent: Boolean;

{ ---------- game zoeken ---------- }

function IsGameDir(Dir: String): Boolean;
begin
  Result := (Dir <> '') and FileExists(AddBackslash(Dir) + '{#GameExe}');
end;

function SteamGameDir(): String;
var
  Root, Line, Lib: String;
  Lines: TArrayOfString;
  I: Integer;
begin
  Result := '';
  if not RegQueryStringValue(HKCU, 'Software\Valve\Steam', 'SteamPath', Root) then
    if not RegQueryStringValue(HKLM, 'SOFTWARE\WOW6432Node\Valve\Steam', 'InstallPath', Root) then
      Exit;
  StringChangeEx(Root, '/', '\', True);
  Lib := AddBackslash(Root) + 'steamapps\common\Grand Theft Auto V Enhanced';
  if IsGameDir(Lib) then begin Result := Lib; Exit; end;
  if not LoadStringsFromFile(AddBackslash(Root) + 'steamapps\libraryfolders.vdf', Lines) then Exit;
  for I := 0 to GetArrayLength(Lines) - 1 do
  begin
    Line := Trim(Lines[I]);
    if Pos('"path"', Line) = 1 then
    begin
      Lib := Trim(Copy(Line, 7, Length(Line)));
      if (Length(Lib) > 2) and (Lib[1] = '"') then
      begin
        Lib := Copy(Lib, 2, Length(Lib) - 2);
        StringChangeEx(Lib, '\\', '\', True);
        Lib := AddBackslash(Lib) + 'steamapps\common\Grand Theft Auto V Enhanced';
        if IsGameDir(Lib) then begin Result := Lib; Exit; end;
      end;
    end;
  end;
end;

function GetDefaultGameDir(Param: String): String;
var
  Dir: String;
begin
  Result := SteamGameDir();
  if Result <> '' then Exit;
  { Rockstar Games Launcher / Epic }
  if RegQueryStringValue(HKLM, 'SOFTWARE\WOW6432Node\Rockstar Games\GTA V Enhanced', 'InstallFolder', Dir) and IsGameDir(Dir) then
  begin
    Result := Dir;
    Exit;
  end;
  Result := ExpandConstant('{commonpf32}\Steam\steamapps\common\Grand Theft Auto V Enhanced');
end;

function GameDir(): String;
begin
  Result := WizardDirValue();
end;

function IsGameRunning(): Boolean;
var
  Code: Integer;
begin
  Result := Exec(ExpandConstant('{cmd}'),
    '/C tasklist /NH /FI "IMAGENAME eq GTA5_Enhanced.exe" | find /I "GTA5_Enhanced.exe" >NUL',
    '', SW_HIDE, ewWaitUntilTerminated, Code) and (Code = 0);
end;

{ ---------- versies ---------- }

{ Derde deel van a.b.c.d (het buildnummer, bv. 1158). }
function BuildOf(FileName: String): String;
var
  S: String;
  P, N: Integer;
begin
  Result := '';
  if not GetVersionNumbersString(FileName, S) then Exit;
  for N := 1 to 2 do
  begin
    P := Pos('.', S);
    if P = 0 then Exit;
    Delete(S, 1, P);
  end;
  P := Pos('.', S);
  if P > 0 then S := Copy(S, 1, P - 1);
  Result := S;
end;

{ ---------- Script Hook V ---------- }

function ShvHelper(Args: String): Integer;
begin
  ExtractTemporaryFile('shv-helper.ps1');
  if not Exec('powershell.exe',
      '-NoProfile -ExecutionPolicy Bypass -File "' + ExpandConstant('{tmp}\shv-helper.ps1') + '" ' + Args,
      '', SW_HIDE, ewWaitUntilTerminated, Result) then
    Result := -1;
end;

function IsShvZip(Zip: String): Boolean;
begin
  Result := ShvHelper('-Mode Validate -Zip "' + Zip + '"') = 0;
end;

function FindDownloadedZip(): String;
var
  Dir: String;
  Rec: TFindRec;
  BestHigh, BestLow: Cardinal;
begin
  Result := '';
  BestHigh := 0;
  BestLow := 0;
  Dir := ExpandConstant('{%USERPROFILE}\Downloads\');
  if FindFirst(Dir + 'ScriptHookV*.zip', Rec) then
  try
    repeat
      if (Pos('SDK', Uppercase(Rec.Name)) = 0) and
         ((Rec.LastWriteTime.dwHighDateTime > BestHigh) or
          ((Rec.LastWriteTime.dwHighDateTime = BestHigh) and (Rec.LastWriteTime.dwLowDateTime > BestLow))) then
      begin
        BestHigh := Rec.LastWriteTime.dwHighDateTime;
        BestLow := Rec.LastWriteTime.dwLowDateTime;
        Result := Dir + Rec.Name;
      end;
    until not FindNext(Rec);
  finally
    FindClose(Rec);
  end;
end;

procedure UpdateShvStatus();
var
  G, GameBuild, ShvBuild, Text: String;
  HasLoader: Boolean;
begin
  G := AddBackslash(GameDir());
  GameBuild := BuildOf(G + '{#GameExe}');
  HasLoader := FileExists(G + 'xinput1_4.dll') or FileExists(G + 'dinput8.dll');

  if FileExists(G + 'ScriptHookV.dll') then
  begin
    ShvBuild := BuildOf(G + 'ScriptHookV.dll');
    if (ShvBuild <> '') and (ShvBuild = GameBuild) then
      Text := FmtMessage(CustomMessage('ShvOk'), [ShvBuild, GameBuild])
    else
      Text := FmtMessage(CustomMessage('ShvOld'), [ShvBuild, GameBuild]);
  end
  else
    Text := CustomMessage('ShvMissing');

  if not HasLoader then
    Text := Text + #13#10#13#10 + CustomMessage('ShvNoLoader');
  if ShvZipPath <> '' then
    Text := Text + #13#10#13#10 + FmtMessage(CustomMessage('ShvZip'), [ShvZipPath]);
  if FileExists(G + 'NativeTrainer.asi') then
    Text := Text + #13#10#13#10 + CustomMessage('ShvNativeTrainer');
  ShvStatus.Caption := Text;
end;

function ShvReady(): Boolean;
var
  G: String;
begin
  G := AddBackslash(GameDir());
  Result := (ShvZipPath <> '') or
    (FileExists(G + 'ScriptHookV.dll') and (BuildOf(G + 'ScriptHookV.dll') = BuildOf(G + '{#GameExe}')) and
     (FileExists(G + 'xinput1_4.dll') or FileExists(G + 'dinput8.dll')));
end;

procedure OpenShvPage(Sender: TObject);
var
  Code: Integer;
begin
  ShellExec('open', '{#ShvUrl}', '', '', SW_SHOWNORMAL, ewNoWait, Code);
end;

procedure PickShvZip(Sender: TObject);
var
  FileName: String;
begin
  FileName := '';
  if GetOpenFileName('', FileName, ExpandConstant('{%USERPROFILE}\Downloads'), CustomMessage('ZipFilter'), 'zip') then
  begin
    if IsShvZip(FileName) then
      ShvZipPath := FileName
    else
      MsgBox(CustomMessage('ShvBadZip'), mbError, MB_OK);
    UpdateShvStatus();
  end;
end;

{ ---------- wizard ---------- }

procedure InitializeWizard();
var
  Steps: TNewStaticText;
  OpenBtn, PickBtn: TNewButton;
begin
  WizardForm.SelectDirLabel.Caption := CustomMessage('SelectGameDir');
  { setup.exe /SHVZIP="pad\naar\ScriptHookV_x.zip" (ook voor stille installaties) }
  ShvZipPath := ExpandConstant('{param:SHVZIP|}');
  if (ShvZipPath <> '') and not IsShvZip(ShvZipPath) then ShvZipPath := '';

  ShvPage := CreateCustomPage(wpSelectDir, CustomMessage('ShvTitle'), CustomMessage('ShvDesc'));

  ShvStatus := TNewStaticText.Create(ShvPage);
  ShvStatus.Parent := ShvPage.Surface;
  ShvStatus.AutoSize := False;
  ShvStatus.WordWrap := True;
  ShvStatus.Width := ShvPage.SurfaceWidth;
  ShvStatus.Height := ScaleY(120);
  ShvStatus.Font.Style := [fsBold];

  Steps := TNewStaticText.Create(ShvPage);
  Steps.Parent := ShvPage.Surface;
  Steps.AutoSize := False;
  Steps.WordWrap := True;
  Steps.Top := ShvStatus.Top + ShvStatus.Height + ScaleY(8);
  Steps.Width := ShvPage.SurfaceWidth;
  Steps.Height := ScaleY(48);
  Steps.Caption := CustomMessage('ShvSteps');

  OpenBtn := TNewButton.Create(ShvPage);
  OpenBtn.Parent := ShvPage.Surface;
  OpenBtn.Top := Steps.Top + Steps.Height + ScaleY(8);
  OpenBtn.Width := ScaleX(230);
  OpenBtn.Height := ScaleY(28);
  OpenBtn.Caption := CustomMessage('ShvOpen');
  OpenBtn.OnClick := @OpenShvPage;

  PickBtn := TNewButton.Create(ShvPage);
  PickBtn.Parent := ShvPage.Surface;
  PickBtn.Top := OpenBtn.Top;
  PickBtn.Left := OpenBtn.Left + OpenBtn.Width + ScaleX(12);
  PickBtn.Width := ScaleX(230);
  PickBtn.Height := ScaleY(28);
  PickBtn.Caption := CustomMessage('ShvPick');
  PickBtn.OnClick := @PickShvZip;
end;

procedure CurPageChanged(CurPageID: Integer);
var
  Found: String;
begin
  if CurPageID = ShvPage.ID then
  begin
    if (ShvZipPath = '') and not ShvReady() then
    begin
      Found := FindDownloadedZip();
      if (Found <> '') and IsShvZip(Found) then ShvZipPath := Found;
    end;
    UpdateShvStatus();
  end;
  if CurPageID = wpFinished then
    WizardForm.FinishedLabel.Caption := WizardForm.FinishedLabel.Caption + #13#10#13#10 + CustomMessage('Done');
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if CurPageID = wpSelectDir then
  begin
    if not IsGameDir(GameDir()) then
    begin
      MsgBox(CustomMessage('NotGameDir'), mbError, MB_OK);
      Result := False;
    end
    else if IsGameRunning() then
    begin
      MsgBox(CustomMessage('GameRunning'), mbError, MB_OK);
      Result := False;
    end;
  end;
  if (CurPageID = ShvPage.ID) and not ShvReady() then
    Result := SuppressibleMsgBox(CustomMessage('ShvSkip'), mbConfirmation, MB_YESNO, IDYES) = IDYES;
end;

function ShvListFile(): String;
begin
  Result := ExpandConstant('{#DataDir}\uninstall\owns-scripthookv.txt');
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Code: Integer;
  ListFile: String;
begin
  if CurStep = ssInstall then
    ShvWasPresent := FileExists(AddBackslash(GameDir()) + 'ScriptHookV.dll');
  if (CurStep = ssPostInstall) and (ShvZipPath <> '') then
  begin
    { Alleen bijhouden dat wij Script Hook V geplaatst hebben als het er nog niet stond. }
    if ShvWasPresent and not FileExists(ShvListFile()) then
      ListFile := ExpandConstant('{tmp}\shv-placed.txt')
    else
      ListFile := ShvListFile();
    Code := ShvHelper('-Mode Install -Zip "' + ShvZipPath + '" -Game "' + GameDir() + '" -ListFile "' + ListFile + '"');
    if Code <> 0 then
      SuppressibleMsgBox(FmtMessage(CustomMessage('ShvFailed'), [IntToStr(Code)]), mbError, MB_OK, IDOK);
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Lines: TArrayOfString;
  I: Integer;
  ListFile: String;
begin
  if CurUninstallStep <> usUninstall then Exit;
  ListFile := ExpandConstant('{app}\CustomTrainer\uninstall\owns-scripthookv.txt');
  if not LoadStringsFromFile(ListFile, Lines) then Exit;
  if SuppressibleMsgBox(CustomMessage('UninstShv'), mbConfirmation, MB_YESNO, IDYES) = IDYES then
    for I := 0 to GetArrayLength(Lines) - 1 do
      if Trim(Lines[I]) <> '' then
        DeleteFile(ExpandConstant('{app}\') + Trim(Lines[I]));
  DeleteFile(ListFile);
end;
