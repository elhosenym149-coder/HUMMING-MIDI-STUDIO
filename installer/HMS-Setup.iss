#define MyAppName "HUMMING MIDI STUDIO"
#define MyAppVersion "0.1.0"
#define MyAppPublisher "HUMMING MIDI STUDIO"
#define MyAppExeName "hms_voice_to_midi.vst3"

[Setup]
AppId={{A7B7C5B9-4C19-4C86-9A36-0E9E7D41A1B2}
AppName={#MyAppName} - Voice to MIDI
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={localappdata}\Programs\Common\VST3
DisableDirPage=yes
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
OutputDir=..\dist
OutputBaseFilename=HMS-Voice-to-MIDI-Setup-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
; Per-user installation: avoids elevated setup writing FL Studio files into the
; administrator's profile instead of the account that launches the DAW.
PrivilegesRequired=lowest
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
UninstallDisplayName={#MyAppName} - Voice to MIDI VST3
Uninstallable=yes
CloseApplications=no
SetupLogging=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "flstudiointegration"; Description: "Install FL Studio channel bridge and Piano Roll continuation script (prototype)"; Flags: checkedonce
Name: "cubaseguide"; Description: "Install Cubase AI 16 setup guide"; Flags: checkedonce
Name: "abletonguide"; Description: "Install Ableton Live Lite setup guide"; Flags: checkedonce
Name: "kontaktguide"; Description: "Install Kontakt 8 compatibility guide"; Flags: checkedonce

[Files]
Source: "..\build\VST3\Release\hms_voice_to_midi.vst3\*"; DestDir: "{localappdata}\Programs\Common\VST3\hms_voice_to_midi.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\integrations\fl_studio\midi_controller\device_HMS_Bridge.py"; DestDir: "{userdocs}\Image-Line\FL Studio\Settings\Hardware\HMS Bridge"; Flags: ignoreversion; Tasks: flstudiointegration
Source: "..\integrations\fl_studio\piano_roll_scripts\HMS_Import_Continuation.pyscript"; DestDir: "{userdocs}\Image-Line\FL Studio\Settings\Piano roll scripts\HMS"; Flags: ignoreversion; Tasks: flstudiointegration
Source: "..\integrations\fl_studio\schemas\hms_midi_clip.schema.json"; DestDir: "{userdocs}\Image-Line\FL Studio\Settings\HMS Bridge\schemas"; Flags: ignoreversion; Tasks: flstudiointegration
Source: "..\integrations\fl_studio\schemas\hms_arrangement.schema.json"; DestDir: "{userdocs}\Image-Line\FL Studio\Settings\HMS Bridge\schemas"; Flags: ignoreversion; Tasks: flstudiointegration
Source: "..\integrations\fl_studio\examples\hms_midi_clip.example.json"; DestDir: "{userdocs}\Image-Line\FL Studio\Settings\HMS Bridge\examples"; Flags: ignoreversion; Tasks: flstudiointegration
Source: "..\integrations\fl_studio\README.md"; DestDir: "{userdocs}\Image-Line\FL Studio\Settings\HMS Bridge"; Flags: ignoreversion; Tasks: flstudiointegration
Source: "..\docs\host-guides\Cubase-AI-16.txt"; DestDir: "{userdocs}\HUMMING MIDI STUDIO\DAW Setup Guides"; DestName: "Cubase AI 16.txt"; Flags: ignoreversion; Tasks: cubaseguide
Source: "..\docs\host-guides\Ableton-Live-Lite.txt"; DestDir: "{userdocs}\HUMMING MIDI STUDIO\DAW Setup Guides"; DestName: "Ableton Live Lite.txt"; Flags: ignoreversion; Tasks: abletonguide
Source: "..\docs\host-guides\Kontakt-8.txt"; DestDir: "{userdocs}\HUMMING MIDI STUDIO\DAW Setup Guides"; DestName: "Kontakt 8.txt"; Flags: ignoreversion; Tasks: kontaktguide

[UninstallDelete]
Type: filesandordirs; Name: "{localappdata}\Programs\Common\VST3\hms_voice_to_midi.vst3"

[Code]
function InitializeSetup(): Boolean;
begin
  Result := True;
  if not IsWin64 then
  begin
    MsgBox('HMS Voice to MIDI requires 64-bit Windows.', mbCriticalError, MB_OK);
    Result := False;
  end;
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := False;
end;
