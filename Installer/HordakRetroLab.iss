; HORDAK RETROLAB installer, for Inno Setup 6 (https://jrsoftware.org/isinfo.php).
;
; The Windows job in .github/workflows/build.yml builds this script with the version from
; CMakeLists.txt, and tests a silent install and uninstall on the runner. The defines below can
; be overridden on the ISCC command line; the defaults build from a local "build" folder.
;
; What it installs:
;   - the VST3 plugin, into the system VST3 folder (Common Files\VST3). Always.
;   - the Standalone app, into Program Files\HORDAK RETROLAB, with a Start menu entry. Optional.
; The uninstaller is added to "Installed apps" (Settings > Apps), and it can also be run from
; the install folder.

#ifndef MyAppVersion
  #define MyAppVersion "0.2.0"
#endif
#ifndef PluginSource
  #define PluginSource "..\build\HordakRetroLab_artefacts\Release\VST3\HORDAK RETROLAB.vst3"
#endif
#ifndef StandaloneSource
  #define StandaloneSource "..\build\HordakRetroLab_artefacts\Release\Standalone\HORDAK RETROLAB.exe"
#endif
#ifndef OutputDir
  #define OutputDir "..\build\installer"
#endif

#define MyAppName "HORDAK RETROLAB"
#define MyAppPublisher "Hordak"
#define MyAppExe "HORDAK RETROLAB.exe"

[Setup]
; The AppId never changes between versions: that is how a newer installer replaces an older one.
AppId={{BFDC4983-EFB7-45C7-A8BE-293B5F930317}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutputDir}
OutputBaseFilename=HORDAK-RETROLAB-{#MyAppVersion}-setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName={#MyAppName} {#MyAppVersion}

[Types]
Name: "full"; Description: "Plugin and Standalone app"
Name: "custom"; Description: "Custom"; Flags: iscustom

[Components]
Name: "plugin"; Description: "VST3 plugin, for your DAW (always installed)"; Types: full custom; Flags: fixed
Name: "standalone"; Description: "Standalone app, which runs without a DAW"; Types: full custom

[Files]
Source: "{#PluginSource}\*"; DestDir: "{commoncf64}\VST3\{#MyAppName}.vst3"; Components: plugin; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#StandaloneSource}"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExe}"; Components: standalone
Name: "{group}\Uninstall {#MyAppName}"; Filename: "{uninstallexe}"

[UninstallDelete]
; The plugin bundle is ours: remove all of it, including anything left behind by an older version.
Type: filesandordirs; Name: "{commoncf64}\VST3\{#MyAppName}.vst3"
