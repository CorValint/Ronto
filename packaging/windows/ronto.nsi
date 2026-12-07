; Ronto installer. Per-user install, no admin rights needed.
; Usage: makensis /DSTAGE=<folder with ronto.exe and Qt files> /DVERSION=1.0.0 ronto.nsi
Unicode true
!include "MUI2.nsh"
!ifndef VERSION
  !define VERSION "1.0.0"
!endif
!define APP "Ronto"
!define UNKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Ronto"

Name "${APP}"
OutFile "Ronto-${VERSION}-setup.exe"
InstallDir "$LOCALAPPDATA\Programs\${APP}"
RequestExecutionLevel user
SetCompressor /SOLID lzma

!define MUI_ICON "ronto.ico"
!define MUI_UNICON "ronto.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\ronto.exe"
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_INSTFILES
; English first: it is the fallback when the system language is not in the list
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Hungarian"
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "Italian"
!insertmacro MUI_LANGUAGE "Portuguese"
!insertmacro MUI_LANGUAGE "Polish"

; Text of the right-click menu entry
LangString CtxMenu ${LANG_ENGLISH} "Convert with Ronto"
LangString CtxMenu ${LANG_HUNGARIAN} "Konvertálás Rontoval"
LangString CtxMenu ${LANG_GERMAN} "Mit Ronto konvertieren"
LangString CtxMenu ${LANG_FRENCH} "Convertir avec Ronto"
LangString CtxMenu ${LANG_SPANISH} "Convertir con Ronto"
LangString CtxMenu ${LANG_ITALIAN} "Converti con Ronto"
LangString CtxMenu ${LANG_PORTUGUESE} "Converter com o Ronto"
LangString CtxMenu ${LANG_POLISH} "Konwertuj za pomocą Ronto"

; Right-click entry ("Convert with Ronto") for one file association key
!macro WriteCtx BASE
  WriteRegStr HKCU "${BASE}" "" "$(CtxMenu)"
  WriteRegStr HKCU "${BASE}" "MUIVerb" "$(CtxMenu)"
  WriteRegStr HKCU "${BASE}" "Icon" "$INSTDIR\ronto.exe"
  WriteRegStr HKCU "${BASE}\command" "" '"$INSTDIR\ronto.exe" "%1"'
!macroend

Section "Install"
  SetOutPath "$INSTDIR"
  File /r "${STAGE}\*.*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$DESKTOP\Ronto.lnk" "$INSTDIR\ronto.exe"
  CreateDirectory "$SMPROGRAMS\Ronto"
  CreateShortcut "$SMPROGRAMS\Ronto\Ronto.lnk" "$INSTDIR\ronto.exe"
  ; Explorer context menu: generic "image" type plus explicit extensions
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\image\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.jpg\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.jpeg\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.png\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.webp\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.gif\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.bmp\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.tif\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.tiff\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.avif\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.heic\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.heif\shell\Ronto"
  !insertmacro WriteCtx "Software\Classes\SystemFileAssociations\.svg\shell\Ronto"
  ; Programs and Features entry
  WriteRegStr HKCU "${UNKEY}" "DisplayName" "Ronto"
  WriteRegStr HKCU "${UNKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UNKEY}" "DisplayIcon" "$INSTDIR\ronto.exe"
  WriteRegStr HKCU "${UNKEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKCU "${UNKEY}" "NoModify" 1
SectionEnd

Section "Uninstall"
  Delete "$DESKTOP\Ronto.lnk"
  RMDir /r "$SMPROGRAMS\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\image\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.jpg\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.jpeg\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.png\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.webp\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.gif\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.bmp\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.tif\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.tiff\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.avif\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.heic\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.heif\shell\Ronto"
  DeleteRegKey HKCU "Software\Classes\SystemFileAssociations\.svg\shell\Ronto"
  DeleteRegKey HKCU "${UNKEY}"
  RMDir /r "$INSTDIR"
SectionEnd
