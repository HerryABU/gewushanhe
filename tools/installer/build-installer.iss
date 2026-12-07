; 《格物山河》(Realm of Observation) — Inno Setup 6 installer
; Project codename: gewushanhe   |   Publisher: HerryABU
; License: AGPL-3.0 (see LICENSE shown in the wizard's license page)
;
; Source: Saved/Packages/Windows  (produced by RunUAT BuildCookRun)
; Output: installer/RealmOfObservation-0.1.0-x64.exe
;
; Build (from repo root):
;   "C:\Users\QBZ95\AppData\Local\Programs\Inno Setup 6\ISCC.exe" tools\installer\build-installer.iss
;
; 排除项：*.pdb (356 MB 调试符号，终端用户不需要)、Manifest_*Debug*。

#define MyAppName "格物山河"
#define MyAppEnglish "Realm of Observation"
#define MyAppVersion "0.1.0"
#define MyAppPublisher "HerryABU"
#define MyAppURL "https://github.com/HerryABU/gewushanhe"
#define MyExeName "gewushanhe.exe"
#define StageDir "..\..\Saved\Packages\Windows"

[Setup]
; AppId 一经发布须保持稳定，才能原地升级（同一标识 -> Inno 提示 Update）。
AppId={{B4E9C7A2-5D08-4F31-9E6B-7A2D1F4C8E30}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
VersionInfoVersion={#MyAppVersion}
VersionInfoCompany={#MyAppPublisher}
VersionInfoDescription={#MyAppName} ({#MyAppEnglish}) - Unreal Engine 5.8 astronomy game
VersionInfoProductName={#MyAppName}
VersionInfoProductVersion={#MyAppVersion}
VersionInfoCopyright=Copyright (C) 2026 {#MyAppPublisher} - AGPL-3.0

; UE 5.8 打包产物为 Win64 x64，仅允许 x64 系统安装。
ArchitecturesInstallIn64BitMode=x64os
ArchitecturesAllowed=x64os
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog commandline
MinVersion=10.0.17763
CloseApplications=yes
AppMutex=gewushanheAppMutex

DefaultDirName={autopf}\{#MyAppEnglish}
DefaultGroupName={#MyAppName}
AllowNoIcons=yes
OutputDir=..\..\Saved\Packages\installer
OutputBaseFilename=RealmOfObservation-{#MyAppVersion}-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
LicenseFile=..\..\LICENSE
UninstallDisplayIcon={app}\{#MyExeName},0

[Languages]
Name: "zh"; MessagesFile: "chinese-simplified.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[CustomMessages]
zh.LicenseHeading=许可协议
en.LicenseHeading=License Agreement

[Files]
; UE 启动器（168 KB）：必须放在 {app} 根目录，负责定位 Binaries/Win64 与 Paks。
Source: "{#StageDir}\{#MyExeName}"; DestDir: "{app}"; Flags: ignoreversion
; 引擎运行时（约 75 MB）：Engine\Binaries、Engine\Content、插件等。
Source: "{#StageDir}\Engine\*"; DestDir: "{app}\Engine"; Excludes: "*.pdb"; Flags: ignoreversion recursesubdirs createallsubdirs
; 游戏本体（排除 356 MB PDB 与测试残留的 Saved\Logs / CrashReportClient）：
; Saved\Config\Windows\GameUserSettings.ini 保留（首次启动的用户设置），其余运行缓存不带。
Source: "{#StageDir}\gewushanhe\*"; DestDir: "{app}\gewushanhe"; Excludes: "*.pdb,Saved\Logs\*,Saved\Config\CrashReportClient\*"; Flags: ignoreversion recursesubdirs createallsubdirs
; 清单与声明。
Source: "{#StageDir}\Manifest_UFSFiles_Win64.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\Manifest_NonUFSFiles_Win64.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion
; AGPL-3.0 全文随程序分发（向导许可页亦显示此文件）。
Source: "..\..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE"; Flags: ignoreversion
; MSVC 运行库（UE 5.8 由 VS2022 14.50 工具链构建，目标机必须装同版本 VC++ Redistributable）。
; 打进 {app}\redist 供 PrepareToInstall 静默安装；保留副本便于离线修复。
Source: "vc-redist-x64.exe"; DestDir: "{app}\redist"; Flags: ignoreversion
; 同时在 PrepareToInstall 阶段预提取到 {tmp}（该事件早于文件复制）。
Source: "vc-redist-x64.exe"; DestDir: "{tmp}"; Flags: deleteafterinstall dontcopy

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyExeName}"; WorkingDir: "{app}"; Comment: "{#MyAppEnglish} - Unreal Engine 5.8"
Name: "{group}\许可证 (AGPL-3.0)"; Filename: "{app}\LICENSE"
Name: "{group}\卸载 {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyExeName}"; WorkingDir: "{app}"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Run]
Filename: "{app}\{#MyExeName}"; Description: "{cm:LaunchProgram,{#MyAppName}}"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: filesandordirs; Name: "{app}\Engine"
Type: filesandordirs; Name: "{app}\gewushanhe"

[Code]
// UE 5.8 由 MSVC 14.50 工具链构建，目标机必须安装 VC++ 2022 Redistributable (x64)。
// 先看注册表判断已装版本；未装或版本过低时，静默安装随包携带的 redist。
// 不强制卸载旧版本：redist 自身支持升级安装且会拒绝降级。

function VcRedistInstalled(): Boolean;
var
  Names, Versions: TArrayOfString;
  I: Integer;
  Minor: Integer;
begin
  Result := False;
  // VC++ 2022 x64 redist 在卸载注册表里以 GUID 为子键，DisplayName 含
  // "Visual C++ 2022 X64"，DisplayVersion 形如 '14.52.37029'。
  // 遍历而不是硬编码 GUID：微软每版 GUID 都不同。
  if not RegGetValueNames(HKLM, 'Software\Microsoft\Windows\CurrentVersion\Uninstall', Names) then
    Exit;
  for I := 0 to GetArrayLength(Names) - 1 do
  begin
    if RegQueryStringValue(HKLM,
        'Software\Microsoft\Windows\CurrentVersion\Uninstall\' + Names[I],
        'DisplayName', Versions[0]) = False then
      Continue;
    if Pos('Visual C++ 2022 X64', Versions[0]) = 0 then
      Continue;
    if RegQueryStringValue(HKLM,
        'Software\Microsoft\Windows\CurrentVersion\Uninstall\' + Names[I],
        'DisplayVersion', Versions[0]) = False then
      Continue;
    // 14.30+ 才满足 UE 5.8（VS2022 17.x 工具链）。取 minor 段比较。
    // 形如 '14.52.37029'：去掉 '14.' 后取第一个 '.' 之前的部分。
    Versions[0] := Copy(Versions[0], 4, Length(Versions[0]));
    Minor := StrToIntDef(Copy(Versions[0], 1, Pos('.', Versions[0]) - 1), 0);
    if Minor >= 30 then
    begin
      Result := True;
      Exit;
    end;
  end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  RedistPath: String;
  ResultCode: Integer;
begin
  Result := '';
  if VcRedistInstalled() then
    Exit;

  ExtractTemporaryFile('vc-redist-x64.exe');
  RedistPath := ExpandConstant('{tmp}\vc-redist-x64.exe');
  if not FileExists(RedistPath) then
  begin
    Result := '未找到 VC++ 运行库安装程序（redist\vc-redist-x64.exe），无法继续。' + #13#10 +
              '请重新安装本程序，或手动安装 Visual C++ 2022 Redistributable (x64)。';
    Exit;
  end;

  if not Exec(RedistPath, '/install /quiet /norestart', '', SW_HIDE, ewWaitUntilTerminated, ResultCode) then
  begin
    Result := 'VC++ 运行库安装启动失败，无法继续。';
    Exit;
  end;

  // 0 = 成功, 3010 = 需重启, 1638 = 已装更高版本（同样视为成功）。
  if (ResultCode <> 0) and (ResultCode <> 3010) and (ResultCode <> 1638) then
  begin
    Result := Format('VC++ 运行库安装失败（退出码 %d）。请手动安装 Visual C++ 2022 Redistributable (x64)。', [ResultCode]);
    Exit;
  end;

  if ResultCode = 3010 then
    NeedsRestart := True;
end;
