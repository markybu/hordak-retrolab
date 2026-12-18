; HORDAK RETROLAB installer, for Inno Setup 6 (https://jrsoftware.org/isinfo.php).
;
; The Windows job in .github/workflows/build.yml builds this script with the version from
; CMakeLists.txt and this run's number (for example 0.2.0.123), and tests a silent install and
; uninstall on the runner. The defines below can be overridden on the ISCC command line; the
; defaults build from a local "build" folder.
;
; What it installs:
;   - the VST3 plugin, into the system VST3 folder (Common Files\VST3). Always.
;   - the Standalone app, into Program Files\HORDAK RETROLAB, with a Start menu entry. Optional.
;   - HordakUpdate.ps1, the updater (see Installer/README.md). Always. It adds two scheduled tasks,
;     at logon and every 6 hours, that install newer builds from GitHub once a token is saved.
;   - LICENSE.txt, the GNU AGPL v3 licence text, in the install folder. Always.
; The uninstaller is added to "Installed apps" (Settings > Apps), and it can also be run from
; the install folder. It removes the scheduled tasks, the Start menu entries and the saved token.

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
#define MyAppPublisher "Hordak Records"
#define MyAppExe "HORDAK RETROLAB.exe"

[Setup]
; The AppId never changes between versions: that is how a newer installer replaces an older one.
AppId={{BFDC4983-EFB7-45C7-A8BE-293B5F930317}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppCopyright=Copyright (C) 2026 {#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
; A DAW can have the plugin open. Never close applications for an update: the updater waits until the files are free.
CloseApplications=no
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
Source: "HordakUpdate.ps1"; DestDir: "{app}"; Components: plugin; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExe}"; Components: standalone
Name: "{group}\Uninstall {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{group}\Verificar atualizacoes do {#MyAppName}"; Filename: "{sys}\WindowsPowerShell\v1.0\powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{app}\HordakUpdate.ps1"" -Interactive"; WorkingDir: "{app}"; Components: plugin
Name: "{group}\Configurar token de atualizacao"; Filename: "{sys}\WindowsPowerShell\v1.0\powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{app}\HordakUpdate.ps1"" -SetToken"; WorkingDir: "{app}"; Components: plugin

[Run]
; Schedules the update checks. This runs on every install, including the silent installs the updater starts itself.
Filename: "{sys}\WindowsPowerShell\v1.0\powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{app}\HordakUpdate.ps1"" -RegisterTasks"; WorkingDir: "{app}"; Flags: runhidden waituntilterminated; StatusMsg: "Agendando as atualizacoes automaticas..."

[UninstallRun]
Filename: "{sys}\WindowsPowerShell\v1.0\powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{app}\HordakUpdate.ps1"" -UnregisterTasks"; WorkingDir: "{app}"; Flags: runhidden waituntilterminated; RunOnceId: "UnregisterUpdateTasks"

[UninstallDelete]
; The plugin bundle is ours: remove all of it, including anything left behind by an older version.
Type: filesandordirs; Name: "{commoncf64}\VST3\{#MyAppName}.vst3"
; The updater's saved token, its log and its download folder go too. The folder itself goes only if it is
; empty, so anything else the user keeps there stays.
Type: files; Name: "{localappdata}\{#MyAppName}\github-token.dat"
Type: files; Name: "{localappdata}\{#MyAppName}\updates.log"
Type: filesandordirs; Name: "{localappdata}\{#MyAppName}\download"
Type: dirifempty; Name: "{localappdata}\{#MyAppName}"
