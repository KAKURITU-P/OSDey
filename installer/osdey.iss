#ifndef Payload
  #error Pass /DPayload with the absolute path of the CMake install tree.
#endif
#ifndef NodeRoot
  #error Pass /DNodeRoot with the official Node.js x64 ZIP contents.
#endif

[Setup]
AppId=OSDey.Windows
AppName=OSDey
AppVersion=0.1.0-Beta2.1
AppVerName=OSDey v0.1.0-Beta2.1
AppPublisher=有限Tok［浪漫きこう］
AppPublisherURL=https://github.com/KAKURITU-P/OSDey
DefaultDirName={localappdata}\Programs\OSDey
DisableDirPage=no
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=OSDey-v0.1.0-Beta2.1-Setup-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
SetupIconFile=..\assets\osdey.ico
UninstallDisplayIcon={app}\OSDey-Manager.exe

[Languages]
Name: "japanese"; MessagesFile: "compiler:Languages\Japanese.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[CustomMessages]
japanese.StartShortcut=スタートメニューにショートカットを作る
japanese.DesktopShortcut=デスクトップにショートカットを作る
japanese.LaunchManager=OSDeyの管理画面を開く
english.StartShortcut=Create a Start menu shortcut
english.DesktopShortcut=Create a desktop shortcut
english.LaunchManager=Open OSDey Manager

[Tasks]
Name: "startmenu"; Description: "{cm:StartShortcut}"
Name: "desktop"; Description: "{cm:DesktopShortcut}"; Flags: unchecked

[Files]
Source: "{#Payload}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#NodeRoot}\node.exe"; DestDir: "{app}\mozc"; Flags: ignoreversion; Check: NeedsBundledNode
Source: "{#NodeRoot}\LICENSE"; DestDir: "{app}\mozc"; DestName: "Node-LICENSE.txt"; Flags: ignoreversion; Check: NeedsBundledNode

[InstallDelete]
Type: files; Name: "{app}\mozc\node.exe"; Check: not NeedsBundledNode
Type: files; Name: "{app}\mozc\Node-LICENSE.txt"; Check: not NeedsBundledNode

[Icons]
Name: "{userprograms}\OSDey"; Filename: "{app}\OSDey-Manager.exe"; WorkingDir: "{app}"; Tasks: startmenu
Name: "{userdesktop}\OSDey"; Filename: "{app}\OSDey-Manager.exe"; WorkingDir: "{app}"; Tasks: desktop

[Run]
Filename: "{app}\OSDey-Manager.exe"; Description: "{cm:LaunchManager}"; Flags: postinstall nowait skipifsilent unchecked

[UninstallRun]
Filename: "{app}\OSDey-Manager.exe"; Parameters: "--disable-vrchat-startup"; Flags: runhidden; RunOnceId: "OSDey.DisableStartup"

[Code]
var
  BundleNode: Boolean;

function NeedsBundledNode: Boolean;
begin
  Result := BundleNode;
end;

function InitializeSetup: Boolean;
var
  VersionMS, VersionLS: Cardinal;
begin
  BundleNode := True;
  if GetVersionNumbers(ExpandConstant('{commonpf64}\nodejs\node.exe'), VersionMS, VersionLS) then
    BundleNode := (VersionMS shr 16) < 24;
  Result := True;
end;
