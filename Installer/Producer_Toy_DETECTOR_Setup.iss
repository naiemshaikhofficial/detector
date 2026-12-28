; ==============================================================================
; Producer Toy - DETECTOR Audio Plugin Installer
; VST3 (64-bit & 32-bit) + Standalone Application
; ==============================================================================

#define MyAppName "Detector"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "Producer Toy"
#define MyAppURL "https://producertoy.com/product/detector"
#define MyGuid "D37EC70R-1000-4A56-B812-7F3A4BC89D01"

[Setup]
AppId={{{#MyGuid}}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL="https://producertoy.com/support"
AppUpdatesURL={#MyAppURL}

DefaultDirName={commonpf64}\Producer Toy\DETECTOR
DefaultGroupName=Producer Toy\DETECTOR
DisableProgramGroupPage=yes

LicenseFile=EULA.txt
InfoBeforeFile=README.txt

OutputDir=Output
OutputBaseFilename=Producer_Toy_DETECTOR_Installer_v1.0.0
SetupIconFile=Assets\app_icon.ico
WizardImageFile=Assets\wizard_large.bmp
WizardSmallImageFile=Assets\wizard_small.bmp

Compression=lzma2/ultra64
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible

PrivilegesRequired=admin
UsedUserAreasWarning=no
CloseApplications=force
RestartApplications=no
WizardStyle=modern
ShowLanguageDialog=no
DisableWelcomePage=no

UninstallDisplayName={#MyAppPublisher} {#MyAppName}
UninstallDisplayIcon={app}\app_icon.ico

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "full"; Description: "Full Installation (64-bit + 32-bit VST3 & Standalone)"
Name: "custom"; Description: "Custom Installation"; Flags: iscustom

[Components]
Name: "vst3_64"; Description: "DETECTOR VST3 Plugin (64-bit)"; Types: full custom; Check: Is64BitInstallMode
Name: "vst3_32"; Description: "DETECTOR VST3 Plugin (32-bit)"; Types: full
Name: "standalone"; Description: "DETECTOR Standalone Application (64-bit)"; Types: full custom; Check: Is64BitInstallMode

[Files]
Source: "..\build\Detector_artefacts\Release\VST3\Detector.vst3\*"; DestDir: "{commoncf64}\VST3\Detector.vst3"; Components: vst3_64; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build32\Detector_artefacts\Release\VST3\Detector.vst3\*"; DestDir: "{commoncf32}\VST3\Detector.vst3"; Components: vst3_32; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\Detector_artefacts\Release\Standalone\Detector.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion
Source: "Assets\app_icon.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "EULA.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "README.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Producer Toy\Detector"; Filename: "{app}\Detector.exe"; Components: standalone
