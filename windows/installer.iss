; Schlichter Windows-Installer fuer alle Plugins. Aufruf: ISCC /DName="CC HERD-AGAIN" /DVersion=1.0.0 /DQuelle=<Ordner mit .vst3> /DKurz=herd-again /DZiel=<Ordner>
[Setup]
AppId=COPYCOW-{#Kurz}
AppName={#Name}
AppVersion={#Version}
AppPublisher=COPYCOW
AppPublisherURL=https://timboletti.github.io/copycow-plugins/
DefaultDirName={commonpf64}\COPYCOW\{#Name}
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir={#Ziel}
OutputBaseFilename={#Name} {#Version} Windows Installer
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
VersionInfoVersion={#Version}
UninstallDisplayName={#Name}
[Messages]
WelcomeLabel2=This installs [name/ver] as a VST3 plugin for 64-bit Windows.%n%nPlease close your DAW first.
FinishedLabelNoIcons=[name] is installed. Open your DAW and rescan your plugins.
FinishedLabel=[name] is installed. Open your DAW and rescan your plugins.
[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\{#Name}.vst3"
[Files]
Source: "{#Quelle}\*"; DestDir: "{commoncf64}\VST3"; Flags: ignoreversion recursesubdirs createallsubdirs
