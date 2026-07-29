Unicode true
ManifestSupportedOS "all"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
SetCompressorDictSize 32
CRCCheck on

!include "LogicLib.nsh"

!ifndef RELEASE_DIR
  !error "RELEASE_DIR must point to release/windows7-x64"
!endif
!ifndef OUTPUT_FILE
  !define OUTPUT_FILE "Apollo-Windows7-x64-Setup.exe"
!endif
!ifndef PORT_VERSION
  !define PORT_VERSION "2026.07.29"
!endif

Name "Apollo for Windows 7"
OutFile "${OUTPUT_FILE}"
InstallDir "$PROGRAMFILES64\Apollo for Windows 7"
InstallDirRegKey HKLM "Software\ApolloWin7" "InstallDir"
BrandingText "Unofficial Apollo Windows 7 port"
ShowInstDetails show
ShowUninstDetails show

VIProductVersion "0.4.8.0"
VIAddVersionKey "ProductName" "Apollo for Windows 7"
VIAddVersionKey "CompanyName" "ClassicOldSong Apollo community port"
VIAddVersionKey "FileDescription" "Unofficial Apollo installer for Windows 7 SP1 x64"
VIAddVersionKey "FileVersion" "${PORT_VERSION}"
VIAddVersionKey "LegalCopyright" "GPL-3.0; unofficial community port"

Page directory
Page instfiles
UninstPage uninstConfirm
UninstPage instfiles

Section "Apollo (required)" SEC_CORE
  SectionIn RO
  SetShellVarContext all
  SetRegView 64
  nsExec::ExecToLog 'sc.exe stop ApolloService'

  SetOutPath "$INSTDIR"
  File /r "${RELEASE_DIR}/*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"

  WriteRegStr HKLM "Software\ApolloWin7" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\ApolloWin7" "DisplayName" "Apollo for Windows 7"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\ApolloWin7" "DisplayVersion" "${PORT_VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\ApolloWin7" "Publisher" "Unofficial Apollo Windows 7 port"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\ApolloWin7" "URLInfoAbout" "https://github.com/argenalmaz00/sunshine-apollo-for-windows-7"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\ApolloWin7" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\ApolloWin7" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\ApolloWin7" "NoRepair" 1

  CreateDirectory "$SMPROGRAMS\Apollo for Windows 7"
  CreateShortcut "$SMPROGRAMS\Apollo for Windows 7\Apollo.lnk" "$INSTDIR\Apollo.exe" "--shortcut" "$INSTDIR\Apollo.exe"
  CreateShortcut "$SMPROGRAMS\Apollo for Windows 7\Open Web UI.lnk" "$INSTDIR\Apollo.exe" "--shortcut" "$INSTDIR\Apollo.exe"
  CreateShortcut "$SMPROGRAMS\Apollo for Windows 7\Uninstall.lnk" "$INSTDIR\Uninstall.exe"

  nsExec::ExecToLog '$\"$INSTDIR\scripts\migrate-config.bat$\"'
  nsExec::ExecToLog '$\"$INSTDIR\scripts\add-firewall-rule.bat$\"'
  nsExec::ExecToLog '$\"$INSTDIR\scripts\install-service.bat$\"'
  Pop $0
  ${If} $0 != 0
    IfSilent +2 0
    MessageBox MB_ICONSTOP|MB_OK "Apollo files were installed, but ApolloService could not be started (exit code $0). Run scripts\install-service.bat as Administrator and check %WINDIR%\Temp\sunshine.log."
  ${EndIf}
  nsExec::ExecToLog '$\"$INSTDIR\scripts\autostart-service.bat$\"'
SectionEnd

Section "Uninstall"
  SetShellVarContext all
  SetRegView 64
  nsExec::ExecToLog '$\"$INSTDIR\scripts\delete-firewall-rule.bat$\"'
  nsExec::ExecToLog '$\"$INSTDIR\scripts\uninstall-service.bat$\"'

  Delete "$SMPROGRAMS\Apollo for Windows 7\Apollo.lnk"
  Delete "$SMPROGRAMS\Apollo for Windows 7\Open Web UI.lnk"
  Delete "$SMPROGRAMS\Apollo for Windows 7\Uninstall.lnk"
  RMDir "$SMPROGRAMS\Apollo for Windows 7"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\ApolloWin7"
  DeleteRegKey HKLM "Software\ApolloWin7"
  RMDir /r "$INSTDIR"
SectionEnd
