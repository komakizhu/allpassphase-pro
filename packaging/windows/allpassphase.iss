#ifndef AppVersion
  #define AppVersion "2.1.0"
#endif

#ifndef PluginSource
  #define PluginSource "..\..\build\AllPassPhase_artefacts\Release\VST3\allpassphase.vst3"
#endif

#ifndef OutputDir
  #define OutputDir "..\..\dist"
#endif

[Setup]
AppId={{D79DB2E4-770A-4C32-A1E4-FA5958AD96C5}
AppName=allpassphase pro
AppVersion={#AppVersion}
AppPublisher=komakizhu
AppPublisherURL=https://github.com/komakizhu/allpassphase-pro
AppSupportURL=https://github.com/komakizhu/allpassphase-pro/issues
AppUpdatesURL=https://github.com/komakizhu/allpassphase-pro/releases
DefaultDirName={commoncf64}\VST3
DisableDirPage=no
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutputDir}
OutputBaseFilename=allpassphase-v{#AppVersion}-Windows-x64-Setup
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=allpassphase pro VST3 {#AppVersion}
UninstallFilesDir={commonappdata}\allpassphase\Uninstall
CreateUninstallRegKey=yes
SetupLogging=yes
CloseApplications=no
RestartApplications=no

[Files]
Source: "{#PluginSource}\*"; DestDir: "{app}\allpassphase.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{app}\allpassphase.vst3"

[Code]
function InitializeSetup(): Boolean;
begin
  Result := IsWin64;
  if not Result then
    MsgBox('allpassphase requires 64-bit Windows.', mbError, MB_OK);
end;
