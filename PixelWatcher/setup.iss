; PixelWatcher 安装脚本 (Inno Setup)
; ========================================
; 功能：
;   - 一键安装，包含所有 Qt 依赖
;   - 文件关联：.png, .bmp, .jpg, .jpeg, .tif, .tiff
;   - 右键菜单："使用 PixelWatcher 打开"
;   - 干净卸载（移除注册表项和文件关联）

#define MyAppName "PixelWatcher"
#define MyAppVersion "3.0.0"
#define MyAppPublisher "PixelWatcher"
#define MyAppExeName "PixelWatcher.exe"
#define MyAppDescription "PixelWatcher 图像查看器"

[Setup]
AppId={{E090D76C-FDF9-45D1-8235-2BBFAEAA7668}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL=https://github.com/hanhanshangying/PixelWatcher
AppSupportURL=https://github.com/hanhanshangying/PixelWatcher
AppUpdatesURL=https://github.com/hanhanshangying/PixelWatcher
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
AllowNoIcons=yes
OutputDir=..\setup_output
OutputBaseFilename=PixelWatcher_Setup_{#MyAppVersion}
SetupIconFile=resources\app_icon.ico
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
UninstallDisplayName={#MyAppName}
DisableDirPage=no

[Languages]
Name: "chinesesimplified"; MessagesFile: "ChineseSimplified.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"
Name: "associatefiles"; Description: "关联常用图像文件格式（.png、.bmp、.jpg、.tif 等）"; GroupDescription: "文件关联："
Name: "contextmenu"; Description: "添加右键菜单""使用 PixelWatcher 打开"""; GroupDescription: "右键菜单："

[Files]
Source: "deploy\PixelWatcher.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy\Qt5Core.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy\Qt5Gui.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy\Qt5Widgets.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy\Qt5Svg.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy\D3Dcompiler_47.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy\libEGL.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy\libGLESv2.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy\vcruntime140.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy\vcruntime140_1.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy\msvcp140.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy\platforms\*"; DestDir: "{app}\platforms"; Flags: ignoreversion recursesubdirs
Source: "deploy\styles\*"; DestDir: "{app}\styles"; Flags: ignoreversion recursesubdirs
Source: "deploy\imageformats\*"; DestDir: "{app}\imageformats"; Flags: ignoreversion recursesubdirs
Source: "deploy\iconengines\*"; DestDir: "{app}\iconengines"; Flags: ignoreversion recursesubdirs
Source: "deploy\lena.bmp"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent

[Registry]
; 注册应用程序
Root: HKA; Subkey: "Software\{#MyAppName}"; ValueType: string; ValueName: "ApplicationPath"; ValueData: "{app}\{#MyAppExeName}"; Flags: uninsdeletekey

; 注册为 Windows 默认程序
Root: HKA; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "{#MyAppName}"; ValueData: "Software\{#MyAppName}\Capabilities"; Flags: uninsdeletevalue

; 定义应用程序能力
Root: HKA; Subkey: "Software\{#MyAppName}\Capabilities"; ValueType: string; ValueName: "ApplicationName"; ValueData: "{#MyAppName}"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\{#MyAppName}\Capabilities"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "{#MyAppDescription}"
Root: HKA; Subkey: "Software\{#MyAppName}\Capabilities\FileAssociations"; ValueType: string; ValueName: ".png"; ValueData: "PixelWatcher.png"; Tasks: associatefiles
Root: HKA; Subkey: "Software\{#MyAppName}\Capabilities\FileAssociations"; ValueType: string; ValueName: ".bmp"; ValueData: "PixelWatcher.bmp"; Tasks: associatefiles
Root: HKA; Subkey: "Software\{#MyAppName}\Capabilities\FileAssociations"; ValueType: string; ValueName: ".jpg"; ValueData: "PixelWatcher.jpg"; Tasks: associatefiles
Root: HKA; Subkey: "Software\{#MyAppName}\Capabilities\FileAssociations"; ValueType: string; ValueName: ".jpeg"; ValueData: "PixelWatcher.jpeg"; Tasks: associatefiles
Root: HKA; Subkey: "Software\{#MyAppName}\Capabilities\FileAssociations"; ValueType: string; ValueName: ".tif"; ValueData: "PixelWatcher.tif"; Tasks: associatefiles
Root: HKA; Subkey: "Software\{#MyAppName}\Capabilities\FileAssociations"; ValueType: string; ValueName: ".tiff"; ValueData: "PixelWatcher.tiff"; Tasks: associatefiles

; 定义各文件类型的 ProgID（必须放在 Software\Classes 下，即 HKEY_CLASSES_ROOT）
Root: HKA; Subkey: "Software\Classes\PixelWatcher.png"; ValueType: string; ValueData: "PNG 图像"; Flags: uninsdeletekey; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.png\DefaultIcon"; ValueType: string; ValueData: "{app}\{#MyAppExeName},0"; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.png\shell\open\command"; ValueType: string; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.bmp"; ValueType: string; ValueData: "BMP 图像"; Flags: uninsdeletekey; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.bmp\DefaultIcon"; ValueType: string; ValueData: "{app}\{#MyAppExeName},0"; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.bmp\shell\open\command"; ValueType: string; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.jpg"; ValueType: string; ValueData: "JPEG 图像"; Flags: uninsdeletekey; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.jpg\DefaultIcon"; ValueType: string; ValueData: "{app}\{#MyAppExeName},0"; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.jpg\shell\open\command"; ValueType: string; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.jpeg"; ValueType: string; ValueData: "JPEG 图像"; Flags: uninsdeletekey; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.jpeg\DefaultIcon"; ValueType: string; ValueData: "{app}\{#MyAppExeName},0"; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.jpeg\shell\open\command"; ValueType: string; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.tif"; ValueType: string; ValueData: "TIFF 图像"; Flags: uninsdeletekey; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.tif\DefaultIcon"; ValueType: string; ValueData: "{app}\{#MyAppExeName},0"; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.tif\shell\open\command"; ValueType: string; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.tiff"; ValueType: string; ValueData: "TIFF 图像"; Flags: uninsdeletekey; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.tiff\DefaultIcon"; ValueType: string; ValueData: "{app}\{#MyAppExeName},0"; Tasks: associatefiles
Root: HKA; Subkey: "Software\Classes\PixelWatcher.tiff\shell\open\command"; ValueType: string; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associatefiles

; 右键菜单："使用 PixelWatcher 打开"（同样放在 Software\Classes 下）
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\image\shell\PixelWatcher"; ValueType: string; ValueData: "使用 PixelWatcher 打开"; Tasks: contextmenu; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\image\shell\PixelWatcher\command"; ValueType: string; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: contextmenu
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\image\shell\PixelWatcher"; ValueType: string; ValueName: "Icon"; ValueData: "{app}\{#MyAppExeName},0"; Tasks: contextmenu

[Code]
const
  SHCNE_ASSOCCHANGED = $08000000;
  SHCNF_IDLIST = $0000;

procedure SHChangeNotify(wEventId: Longint; uFlags: UINT; dwItem1: Longint; dwItem2: Longint);
external 'SHChangeNotify@shell32.dll stdcall';

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
  begin
    RegWriteStringValue(HKA, 'Software\{#MyAppName}', 'InstallPath', ExpandConstant('{app}'));
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, 0, 0);
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usPostUninstall then
  begin
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, 0, 0);
  end;
end;
