Unicode true
VIProductVersion "${NUMERIC}.0"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "Vibe Pets"
VIAddVersionKey "LegalCopyright" "Vibe Pets"
Name "Vibe Pets"
OutFile "VibePets.exe"
Icon "vibepets.ico"
RequestExecutionLevel user
SilentInstall silent
SetCompressor /SOLID lzma
!include FileFunc.nsh
Section
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File /r "app\*"
  ${GetParameters} $0
  ClearErrors
  ExecWait '"$PLUGINSDIR\vibepets.exe" $0' $1
  IfErrors 0 +2
  StrCpy $1 1
  SetErrorLevel $1
  SetOutPath "$TEMP"
SectionEnd
