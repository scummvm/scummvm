/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/events.h"
#include "common/formats/ini-file.h"
#include "common/memstream.h"
#include "common/savefile.h"
#include "common/system.h"

#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/b/budapi.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/f/filextra.h"

/**************************************************
 *
 * USED IN:
 * I Spy Spooky Mansion
 * Loewenzahn 2 / 3 / 4 / 5 / 6 / 7 / 8 / Adventskalender / Spielebox
 * TKKG 6 / 7 / 8 / 9 / 11 / 13 / 14
 * Oscar the Balloonist Flies into the Mountains
 * Physicus / Physikus (l'Espresso, Italian; Ruske & Pühretmaier)
 * Bioscopia / Biolab
 * Der Regenbogenfisch Junior 2: Kraktors Geburtstag
 *
 **************************************************/

/*
-- xtra BudAPI
new object me

* baVersion string Type -- returns version information
* baSysFolder string FolderType -- returns system folder
* baCpuInfo string InfoType -- returns information about the processor installed
* baDiskInfo string Drive, string InfoType -- returns information about the Drive
* baDiskList -- returns list of available drives
* baMemoryInfo string InfoType -- returns memory information
* baFindApp string Extension -- finds application associated with Extension
* baReadIni string Section, string Keyname, string Default, string IniFile -- reads ini file entry
* baWriteIni string Section, string Keyname, string Default, string IniFile -- writes ini file entry
* baDeleteIniEntry string Section, string Keyname, string IniFile -- deletes ini entry
* baDeleteIniSection string Section, string IniFile -- deletes ini section
* baFlushIni string IniFile -- flushes ini file to disk
* baReadRegString string Keyname, string Value, string Default, string Branch -- returns text from the registry
* baWriteRegString string Keyname, string Value, string NewData, string Branch -- writes a number into the registry
* baReadRegNumber string Keyname, string Value, integer Default, string Branch -- returns a number from the registry
* baWriteRegNumber string Keyname, string Value, integer NewData, string Branch -- writes a number into the registry
* baReadRegBinary string Key, string Value, string Default, string Branch -- reads registry value
* baWriteRegBinary string Key, string Value, list Data, string Branch -- writes registry value
* baReadRegMulti string Key, string Value, string Default, string Branch -- reads registry value
* baWriteRegMulti string Key, string Value, list Data, string Branch -- writes registry value
* baDeleteReg string Keyname, string Value, string Branch -- deletes Keyname/Value from registry
* baRegKeyList string Keyname, string Branch -- returns list of keys in Keyname
* baRegValueList string Keyname, string Branch -- returns list of values in Keyname
* baSoundCard -- returns 1 if a sound card is installed
* baFontInstalled string FontName, string FontStyle -- returns 1 if font is installed
* baFontList string FontType -- returns list of installed FontType fonts
* baFontStyleList string FontName -- returns list of available FontName styles
* baCommandArgs -- returns the arguments the projector was started with
* baPrevious integer Activate -- returns window handle of a previous instance of application
* baScreenInfo string InfoType -- returns information about the screen
* baIsLimited -- returns true if program is being run as a Limited User
* baIsVirtualized -- returns true if the program's file access is virtualized
* baCapsLockOn -- returns true if the Caps Lock key is on
* baNumLockOn -- returns true if the Number Lock key is on
* baDisableDiskErrors integer Disable -- disable/enable disk errors
* baDisableKeys integer Disable, integer WinHandle -- disables key presses in window
* baDisableMouse integer Disable, integer WinHandle -- disables/enables mouse clicks in window
* baDisableSwitching integer Disable -- disables/enables task switching
* baDisableScreenSaver integer Disable -- sets the screen saver on or off
* baScreenSaverTime integer Time -- sets the screen saver time out
* baSetScreenSaver string FileName -- sets FileName as the active screen saver
* baSetWallpaper string FileName, integer Tile -- sets FileName as the desktop wallpaper
* baSetPattern string Name, string Pattern -- sets Pattern as the desktop pattern
* baDesktopColor -- returns the current desktop color
* baSetDesktopColor integer red, integer green, integer blue -- sets desktop color
* baSetDisplay integer Width, integer Height, integer Depth, string Mode, integer Force -- changes the screen display settings
* baSetDisplayEx integer Width, integer Height, integer Depth, integer Frequency, string Mode, integer Force -- changes screen settings
* baSetMultiDisplay string Monitor, integer Width, integer Height, integer Depth, integer Refresh, string Mode, integer Flags -- sets display properties
* baMultiDisplayInfo string Monitor, string Type -- gets monitor info
* baMultiDisplayList -- gets list of all displays
* baExitWindows string Option -- shuts down Windows
* baRunProgram string FileName, string State, integer Wait -- runs external program
* baWinHelp string Command, string FileName, string Data -- shows windows help file
* baMsgBox string Message, string Caption, string Buttons, string Icon, integer DefaultButton -- shows message box
* baMsgBoxEx string Msg, string Caption, string Button1, string Button2, string Button3, string Icon, integer DefButton, string Alignment, string FontName, int FontSize, int FontWeight, int xPos, int yPos -- shows custom message box
* baPrompt string Caption, string Instruction, string DefaultText, integer Flags, integer X, integer Y -- asks for string input
* baLogIn string Caption, string Instruction, string UserName, string Password, integer Flags, string NameCaption, string PasswordCaption, integer X, integer Y -- asks for Log In with user name and password
* baTaskDialog list Options -- show a Vista Task Dialog
* baHideTaskBar integer Hide -- returns whether TaskBar is showing
* baSetCurrentDir string Dir -- sets the current directory to Dir
* baCopyText string Text -- copies Text to the clipboard
* baPasteText -- returns text from clipboard
* baEncryptText string Text, string Key -- encrypt Text with Key
* baDecryptText string Text, string Key -- decrypt Text with Key
* baPlaceCursor integer X, integer Y -- positions the cursor
* baRestrictCursor integer Left, integer Top, integer Right, integer Bottom -- restirct cursor
* baFreeCursor -- allows cursor to move freely
* baSetCursor string Type, string Filename -- loads a system cursor
* baLoadDefaultCursors -- loads system default cursors
* baSetVolume string Type, integer Volume -- sets current volume for wave, cd, midi
* baGetVolume string Type -- gets current volume for wave, cd, midi
* baEnvironment string Environment -- gets Environment variable
* baSetEnvironment string Environment, string Value -- set Environment variable
* baAdministrator -- returns 1 if user is an administrator
* baUserName -- returns the current user log on name
* baComputerName -- returns the computer name
* baLanguage -- returns the current language
* baSubLanguage -- returns the current sub language
* baInstallFont string fontfile, string fontname -- installs the font
* baKeyIsDown integer Key -- returns 1 if Key is down
* baKeyBeenPressed integer Key -- returns 1 if Key has been pressed since the last call to baKeyBeenPressed
* baEjectDisk string Disk -- ejects Disk
* baSleep integer milliSecs -- sleeps for milliSecs
* baSetCapsLock integer On -- sets the Caps Lock key
* baSetNumLock integer On -- sets the Number Lock key
* baCreatePMGroup string Group -- creates Program Manager / Start Menu group
* baCreatePMCommonGroup string Group -- creates Program Manager / Start Menu group
* baDeletePMGroup string Group -- deletes Program Manager / Start Menu group
* baCreatePMIcon string Cmd, string Title, string Icon, integer IconNumber -- creates Program Manager / Start Menu icon
* baDeletePMIcon string Icon -- deletes Program Manager / Start Menu icon
* baPMGroupList -- returns list of Program Manager / Start Menu groups
* baPMIconList string Group -- returns list of icons in Group
* baPMSubGroupList string Group -- returns list of Start Menu groups in Group
* baSystemTime string Format -- gets system date/time
* baSetSystemTime string Format, string Time -- sets system date/time
* baPrinterInfo string InfoType -- gets information about installed printers
* baSetPrinter string InfoType, any Data -- sets printer settings
* baPrintDlg integer Flags -- shows printer dialog
* baPageSetupDlg integer Flags -- shows page setup dialog
* baRefreshDesktop integer Wait -- refreshed the desktop icons
* baCreateGuid -- creates a unique GUID
* baFileAge string FileName -- returns the age of the file
* baFileExists string FileName -- returns 1 if file exists
* baFolderExists string DirName -- returns 1 if directory exists
* baCreateFolder string DirName -- creates directory
* baDeleteFolder string DirName -- deletes dirname if empty
* baRenameFile string FileName, string NewName -- renames filename to NewName
* baDeleteFile string FileName -- deletes filename
* baDeleteXFiles string DirName, string FileSpec -- deletes files matching FileSpec from DirName
* baXDelete string DirName, string FileSpec -- deletes files matching FileSpec from DirName, including sub-directories
* baFileDate string FileName, string dateformat, string timeformat -- returns date of file
* baFileDateEx string FileName, string DateType, string DateFormat, string TimeFormat -- returns date of file
* baSetFileDate string FileName, integer Year, integer Month, integer Day, integer Hour, integer Minute, integer Second -- sets date and time of file
* baFileSize string FileName -- returns size of file in bytes, or -1 if FileName doesn't exist
* baFileSizeEx string FileName -- returns size of file in bytes as a float, or -1 if FileName doesn't exist
* baFileAttributes string FileName -- returns string of set attributes in FileName
* baSetFileAttributes string FileName, string Attributes -- sets Attributes for FileName
* baRecycleFile string Filename -- place filename in Recycle Bin
* baCopyFile string SrcFile, string DestFile, string Overwrite -- copies SrcFile to DestFile
* baCopyXFiles string SrcDir, string DestDir, string FileSpec, string Overwrite -- copies all FileSpec files in SrcDir to DestDir
* baXCopy string SrcDir, string DestDir, string FileSpec, string Overwrite, integer MakeDirs -- copies all FileSpec files in SrcDir to DestDir, including sub-directories
* baCopyFileProgress string SourceFile, string DestFile, string Overwrite, string Title, string ButtonText, integer Flags -- copies file
* baCopyXFilesProgress string SourceDir, string DestDir, string FileSpec, string Overwrite, string Title, string ButtonText, integer Flags -- copies file with progress bar
* baXCopyProgress string SourceDir, string DestDir, string FileSpec, string Overwrite, integer MakeDir, string Title, string ButtonText, integer Flags -- copies all files with progress bar
* baFolderSize string Folder, string FileSpec, integer SubFolders -- returns size of files in folder
* baMoveOnReboot string sourceFile, string destFile -- moves file on system reboot
* baFileList string Folder, string Pattern -- returns list of files in Folder
* baFolderList string Folder -- returns list of folders in Folder
* baFindFirstFile string Dir, string FileSpec -- finds first file matching FileSpec in Src
* baFindNextFile -- finds next file
* baFindClose -- closes a FindFirst/FindNext loop
* baGetFilename string Operation, string StartDir, string Filename, string Filter, integer Flags, string Instruction, integer NoChangeFolder, integer X, integer Y -- shows Open/save file dialog box
* baGetFilenameEx string Operation, string StartDir, string Filename, string Filter, integer Flags, string Instruction, integer View, integer NoChangeFolder, integer X, integer Y -- shows Open/save file dialog box
* baGetFolder string StartDir, string Instruction, integer Flags, string Title, integer X, integer Y -- shows directory selector dialog
* baGetDisk string Disk, string Instruction, integer Flags, integer X, integer Y -- shows disk selector dialog
* baGetFiles string Folder, string FileSpec, string SelectedFile, string Title, string Instruction, integer Flags, integer X, integer Y -- shows file selector dialog
* baFileVersion string FileName -- returns version of FileName
* baEncryptFile string FileName, string Key -- encrypts FileName with Key
* baFindDrive string StartDrive, string FileName -- finds drive containing FileName
* baOpenFile string FileName, string State -- open FileName
* baOpenURL string FileName, string State -- opens the URL
* baPrintFile string FileName -- prints a file
* baShell string Operation, string FileName, string Args, string WorkDir, string State -- executes a file
* baShortFileName string FileName -- returns the DOS short name of FileName
* baLongFileName string FileName -- returns the long name of FileName
* baTempFileName string Prefix -- returns a temporary file name
* baMakeShortcut string Filename, string Path, string Caption -- creates a Win95/NT shortcut
* baMakeShortcutEx string File, string Folder, string Title, string Args, string WorkDir, string Icon, integer IconNumber, integer Hotkey, string State -- creates a Win95/NT Shortcut
* baResolveShortcut string Linkname -- returns file that Linkname points to
* baWindowInfo integer WinHandle, string Info -- gets information about a window
* baFindWindow string Classname, string caption -- finds a window
* baActiveWindow -- returns the active window
* baCloseWindow integer WinHandle -- closes window
* baCloseApp integer WinHandle -- closes application owning window
* baSetWindowState integer WinHandle, string State -- sets state of window
* baActivateWindow integer WinHandle -- activates window
* baSetWindowTitle integer WinHandle, string Title -- sets title of window
* baMoveWindow integer WinHandle, integer x, integer y, integer width, integer height, integer activate -- moves/resizes WinHandle
* baWindowToFront integer WinHandle -- brings window to front
* baWindowToBack integer WinHandle -- sends window to back
* baGetWindow integer WinHandle, string relation -- gets window related to WinHandle
* baWaitTillActive integer WinHandle -- waits till window becomes the active one
* baWaitForWindow integer WinHandle, string State, integer Ticks -- waits till window is State, for maximuum of Ticks (1 tick = 1/60th sec)
* baNextActiveWindow integer secs -- returns the next active window apart from the Director/Authorware window, with a timeout of Ticks (1 tick = 1/60th sec)
* baWindowExists integer WinHandle -- returns 1 if WinHandle is a valid window handle
* baWindowList string Classname, string Caption, integer Match -- returns list of all matching windows
* baChildWindowList integer ParentWnd, string Classname, string Caption, integer Match -- returns list of all matching child windows of ParentWnd
* baWindowDepth integer WinHandle -- returns z-order depth of specified window
* baSetWindowDepth integer WinHandle, integer Depth -- sets WinHandle to z-order Depth
* baSendKeys string Keys -- send Keys to the active window
* baSendMsg integer WinHandle, integer msg, integer wParam, integer lParam, integer wait -- sends msg to window
* baMouseClick string Type -- simulates mouse click
* baAddSysItems integer WinHandle, integer SysMenu, integer MinBox, integer MaxBox -- adds system items
* baRemoveSysItems integer WinHandle, integer SysMenu, integer MinBox, integer MaxBox -- removes system items
* baClipWindow integer WinHandle, integer Left, integer Top, integer Right, integer Bottom, integer Border, integer Remove -- clips WinHandle
* baSetParent integer WinHandle, integer NewParent -- makes WinHandle a child of NewParent
* baWinHandle -- returns the handle of the Director or Authorware window
* baStageHandle -- returns the handle of the Director Stage window
* baAbout -- shows info about Buddy API
* baRegister string UserName, integer Number -- enter your registration information
* baSaveRegistration string UserName, integer RegCode -- saves your registration information
* baGetRegistration -- retrieves your registration information
* baFunctions -- retrieves the number of functions you are licensed to use
* baUsedFunctions -- returns a list of the functions you have used
* baGestalt string Selector -- returns information about MacOS (MacOS only)
* baGestaltExists string Selector -- returns 1 if MacOS knows Selector (MacOS only)
* baFileType string FileName -- returns the type of FileName (MacOS only)
* baFileCreator string FileName -- returns the creator of FileName (MacOS only)
* baSetFileInfo string FileName, string Type, string Creator -- sets type and creator of FileName (MacOS only)
* baReturnUnixNames integer Unix -- whether paths are those of Unix (MacOS only)
* baMsgBoxButtons string OK, string Cancel, string Yes, string No, string Retry, string Ignore, string Abort -- sets the names of the buttons of baMsgBox (MacOS only)

 */

namespace Director {

const char *BudAPIXtra::xlibName = "BudAPI";
const XlibFileDesc BudAPIXtra::fileNames[] = {
	{ "budapi",   nullptr },
	{ "Buddy API Xtra", nullptr },
	{ "budapi32", nullptr },
	{ nullptr,        nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				BudAPIXtra::m_new,		 0, 0,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "baVersion", BudAPIXtra::m_baVersion, 1, 1, 500, HBLTIN },
	{ "baSysFolder", BudAPIXtra::m_baSysFolder, 1, 1, 500, HBLTIN },
	{ "baCpuInfo", BudAPIXtra::m_baCpuInfo, 1, 1, 500, HBLTIN },
	{ "baDiskInfo", BudAPIXtra::m_baDiskInfo, 2, 2, 500, HBLTIN },
	{ "baDiskList", BudAPIXtra::m_baDiskList, 0, 0, 500, HBLTIN },
	{ "baMemoryInfo", BudAPIXtra::m_baMemoryInfo, 1, 1, 500, HBLTIN },
	{ "baFindApp", BudAPIXtra::m_baFindApp, 1, 1, 500, HBLTIN },
	{ "baReadIni", BudAPIXtra::m_baReadIni, 4, 4, 500, HBLTIN },
	{ "baWriteIni", BudAPIXtra::m_baWriteIni, 4, 4, 500, HBLTIN },
	{ "baDeleteIniEntry", BudAPIXtra::m_baDeleteIniEntry, 3, 3, 500, HBLTIN },
	{ "baDeleteIniSection", BudAPIXtra::m_baDeleteIniSection, 2, 2, 500, HBLTIN },
	{ "baFlushIni", BudAPIXtra::m_baFlushIni, 1, 1, 500, HBLTIN },
	{ "baReadRegString", BudAPIXtra::m_baReadRegString, 4, 4, 500, HBLTIN },
	{ "baWriteRegString", BudAPIXtra::m_baWriteRegString, 4, 4, 500, HBLTIN },
	{ "baReadRegNumber", BudAPIXtra::m_baReadRegNumber, 4, 4, 500, HBLTIN },
	{ "baWriteRegNumber", BudAPIXtra::m_baWriteRegNumber, 4, 4, 500, HBLTIN },
	{ "baReadRegBinary", BudAPIXtra::m_baReadRegBinary, 4, 4, 500, HBLTIN },
	{ "baWriteRegBinary", BudAPIXtra::m_baWriteRegBinary, 4, 4, 500, HBLTIN },
	{ "baReadRegMulti", BudAPIXtra::m_baReadRegMulti, 4, 4, 500, HBLTIN },
	{ "baWriteRegMulti", BudAPIXtra::m_baWriteRegMulti, 4, 4, 500, HBLTIN },
	{ "baDeleteReg", BudAPIXtra::m_baDeleteReg, 3, 3, 500, HBLTIN },
	{ "baRegKeyList", BudAPIXtra::m_baRegKeyList, 2, 2, 500, HBLTIN },
	{ "baRegValueList", BudAPIXtra::m_baRegValueList, 2, 2, 500, HBLTIN },
	{ "baSoundCard", BudAPIXtra::m_baSoundCard, 0, 0, 500, HBLTIN },
	{ "baFontInstalled", BudAPIXtra::m_baFontInstalled, 2, 2, 500, HBLTIN },
	{ "baFontList", BudAPIXtra::m_baFontList, 1, 1, 500, HBLTIN },
	{ "baFontStyleList", BudAPIXtra::m_baFontStyleList, 1, 1, 500, HBLTIN },
	{ "baCommandArgs", BudAPIXtra::m_baCommandArgs, 0, 0, 500, HBLTIN },
	{ "baPrevious", BudAPIXtra::m_baPrevious, 1, 1, 500, HBLTIN },
	{ "baScreenInfo", BudAPIXtra::m_baScreenInfo, 1, 1, 500, HBLTIN },
	{ "baIsLimited", BudAPIXtra::m_baIsLimited, 0, 0, 500, HBLTIN },
	{ "baIsVirtualized", BudAPIXtra::m_baIsVirtualized, 0, 0, 500, HBLTIN },
	{ "baCapsLockOn", BudAPIXtra::m_baCapsLockOn, 0, 0, 500, HBLTIN },
	{ "baNumLockOn", BudAPIXtra::m_baNumLockOn, 0, 0, 500, HBLTIN },
	{ "baDisableDiskErrors", BudAPIXtra::m_baDisableDiskErrors, 1, 1, 500, HBLTIN },
	{ "baDisableKeys", BudAPIXtra::m_baDisableKeys, 2, 2, 500, HBLTIN },
	{ "baDisableMouse", BudAPIXtra::m_baDisableMouse, 2, 2, 500, HBLTIN },
	{ "baDisableSwitching", BudAPIXtra::m_baDisableSwitching, 1, 1, 500, HBLTIN },
	{ "baDisableScreenSaver", BudAPIXtra::m_baDisableScreenSaver, 1, 1, 500, HBLTIN },
	{ "baScreenSaverTime", BudAPIXtra::m_baScreenSaverTime, 1, 1, 500, HBLTIN },
	{ "baSetScreenSaver", BudAPIXtra::m_baSetScreenSaver, 1, 1, 500, HBLTIN },
	{ "baSetWallpaper", BudAPIXtra::m_baSetWallpaper, 2, 2, 500, HBLTIN },
	{ "baSetPattern", BudAPIXtra::m_baSetPattern, 2, 2, 500, HBLTIN },
	{ "baDesktopColor", BudAPIXtra::m_baDesktopColor, 0, 0, 500, HBLTIN },
	{ "baSetDesktopColor", BudAPIXtra::m_baSetDesktopColor, 3, 3, 500, HBLTIN },
	{ "baSetDisplay", BudAPIXtra::m_baSetDisplay, 5, 5, 500, HBLTIN },
	{ "baSetDisplayEx", BudAPIXtra::m_baSetDisplayEx, 6, 6, 500, HBLTIN },
	{ "baSetMultiDisplay", BudAPIXtra::m_baSetMultiDisplay, 7, 7, 500, HBLTIN },
	{ "baMultiDisplayInfo", BudAPIXtra::m_baMultiDisplayInfo, 2, 2, 500, HBLTIN },
	{ "baMultiDisplayList", BudAPIXtra::m_baMultiDisplayList, 0, 0, 500, HBLTIN },
	{ "baExitWindows", BudAPIXtra::m_baExitWindows, 1, 1, 500, HBLTIN },
	{ "baRunProgram", BudAPIXtra::m_baRunProgram, 3, 3, 500, HBLTIN },
	{ "baWinHelp", BudAPIXtra::m_baWinHelp, 3, 3, 500, HBLTIN },
	{ "baMsgBox", BudAPIXtra::m_baMsgBox, 5, 5, 500, HBLTIN },
	{ "baMsgBoxEx", BudAPIXtra::m_baMsgBoxEx, 13, 13, 500, HBLTIN },
	{ "baPrompt", BudAPIXtra::m_baPrompt, 6, 6, 500, HBLTIN },
	{ "baLogIn", BudAPIXtra::m_baLogIn, 9, 9, 500, HBLTIN },
	{ "baTaskDialog", BudAPIXtra::m_baTaskDialog, 1, 1, 500, HBLTIN },
	{ "baHideTaskBar", BudAPIXtra::m_baHideTaskBar, 1, 1, 500, HBLTIN },
	{ "baSetCurrentDir", BudAPIXtra::m_baSetCurrentDir, 1, 1, 500, HBLTIN },
	{ "baCopyText", BudAPIXtra::m_baCopyText, 1, 1, 500, HBLTIN },
	{ "baPasteText", BudAPIXtra::m_baPasteText, 0, 0, 500, HBLTIN },
	{ "baEncryptText", BudAPIXtra::m_baEncryptText, 2, 2, 500, HBLTIN },
	{ "baDecryptText", BudAPIXtra::m_baDecryptText, 2, 2, 500, HBLTIN },
	{ "baPlaceCursor", BudAPIXtra::m_baPlaceCursor, 2, 2, 500, HBLTIN },
	{ "baRestrictCursor", BudAPIXtra::m_baRestrictCursor, 4, 4, 500, HBLTIN },
	{ "baFreeCursor", BudAPIXtra::m_baFreeCursor, 0, 0, 500, HBLTIN },
	{ "baSetCursor", BudAPIXtra::m_baSetCursor, 2, 2, 500, HBLTIN },
	{ "baLoadDefaultCursors", BudAPIXtra::m_baLoadDefaultCursors, 0, 0, 500, HBLTIN },
	{ "baSetVolume", BudAPIXtra::m_baSetVolume, 2, 2, 500, HBLTIN },
	{ "baGetVolume", BudAPIXtra::m_baGetVolume, 1, 1, 500, HBLTIN },
	{ "baEnvironment", BudAPIXtra::m_baEnvironment, 1, 1, 500, HBLTIN },
	{ "baSetEnvironment", BudAPIXtra::m_baSetEnvironment, 2, 2, 500, HBLTIN },
	{ "baAdministrator", BudAPIXtra::m_baAdministrator, 0, 0, 500, HBLTIN },
	{ "baUserName", BudAPIXtra::m_baUserName, 0, 0, 500, HBLTIN },
	{ "baComputerName", BudAPIXtra::m_baComputerName, 0, 0, 500, HBLTIN },
	{ "baLanguage", BudAPIXtra::m_baLanguage, 0, 0, 500, HBLTIN },
	{ "baSubLanguage", BudAPIXtra::m_baSubLanguage, 0, 0, 500, HBLTIN },
	{ "baInstallFont", BudAPIXtra::m_baInstallFont, 2, 2, 500, HBLTIN },
	{ "baKeyIsDown", BudAPIXtra::m_baKeyIsDown, 1, 1, 500, HBLTIN },
	{ "baKeyBeenPressed", BudAPIXtra::m_baKeyBeenPressed, 1, 1, 500, HBLTIN },
	{ "baEjectDisk", BudAPIXtra::m_baEjectDisk, 1, 1, 500, HBLTIN },
	{ "baSleep", BudAPIXtra::m_baSleep, 1, 1, 500, HBLTIN },
	{ "baSetCapsLock", BudAPIXtra::m_baSetCapsLock, 1, 1, 500, HBLTIN },
	{ "baSetNumLock", BudAPIXtra::m_baSetNumLock, 1, 1, 500, HBLTIN },
	{ "baCreatePMGroup", BudAPIXtra::m_baCreatePMGroup, 1, 1, 500, HBLTIN },
	{ "baCreatePMCommonGroup", BudAPIXtra::m_baCreatePMCommonGroup, 1, 1, 500, HBLTIN },
	{ "baDeletePMGroup", BudAPIXtra::m_baDeletePMGroup, 1, 1, 500, HBLTIN },
	{ "baCreatePMIcon", BudAPIXtra::m_baCreatePMIcon, 4, 4, 500, HBLTIN },
	{ "baDeletePMIcon", BudAPIXtra::m_baDeletePMIcon, 1, 1, 500, HBLTIN },
	{ "baPMGroupList", BudAPIXtra::m_baPMGroupList, 0, 0, 500, HBLTIN },
	{ "baPMIconList", BudAPIXtra::m_baPMIconList, 1, 1, 500, HBLTIN },
	{ "baPMSubGroupList", BudAPIXtra::m_baPMSubGroupList, 1, 1, 500, HBLTIN },
	{ "baSystemTime", BudAPIXtra::m_baSystemTime, 1, 1, 500, HBLTIN },
	{ "baSetSystemTime", BudAPIXtra::m_baSetSystemTime, 2, 2, 500, HBLTIN },
	{ "baPrinterInfo", BudAPIXtra::m_baPrinterInfo, 1, 1, 500, HBLTIN },
	{ "baSetPrinter", BudAPIXtra::m_baSetPrinter, 2, 2, 500, HBLTIN },
	{ "baPrintDlg", BudAPIXtra::m_baPrintDlg, 1, 1, 500, HBLTIN },
	{ "baPageSetupDlg", BudAPIXtra::m_baPageSetupDlg, 1, 1, 500, HBLTIN },
	{ "baRefreshDesktop", BudAPIXtra::m_baRefreshDesktop, 1, 1, 500, HBLTIN },
	{ "baCreateGuid", BudAPIXtra::m_baCreateGuid, 0, 0, 500, HBLTIN },
	{ "baFileAge", BudAPIXtra::m_baFileAge, 1, 1, 500, HBLTIN },
	{ "baFileExists", BudAPIXtra::m_baFileExists, 1, 1, 500, HBLTIN },
	{ "baFolderExists", BudAPIXtra::m_baFolderExists, 1, 1, 500, HBLTIN },
	{ "baCreateFolder", BudAPIXtra::m_baCreateFolder, 1, 1, 500, HBLTIN },
	{ "baDeleteFolder", BudAPIXtra::m_baDeleteFolder, 1, 1, 500, HBLTIN },
	{ "baRenameFile", BudAPIXtra::m_baRenameFile, 2, 2, 500, HBLTIN },
	{ "baDeleteFile", BudAPIXtra::m_baDeleteFile, 1, 1, 500, HBLTIN },
	{ "baDeleteXFiles", BudAPIXtra::m_baDeleteXFiles, 2, 2, 500, HBLTIN },
	{ "baXDelete", BudAPIXtra::m_baXDelete, 2, 2, 500, HBLTIN },
	{ "baFileDate", BudAPIXtra::m_baFileDate, 3, 3, 500, HBLTIN },
	{ "baFileDateEx", BudAPIXtra::m_baFileDateEx, 4, 4, 500, HBLTIN },
	{ "baSetFileDate", BudAPIXtra::m_baSetFileDate, 7, 7, 500, HBLTIN },
	{ "baFileSize", BudAPIXtra::m_baFileSize, 1, 1, 500, HBLTIN },
	{ "baFileSizeEx", BudAPIXtra::m_baFileSizeEx, 1, 1, 500, HBLTIN },
	{ "baFileAttributes", BudAPIXtra::m_baFileAttributes, 1, 1, 500, HBLTIN },
	{ "baSetFileAttributes", BudAPIXtra::m_baSetFileAttributes, 2, 2, 500, HBLTIN },
	{ "baRecycleFile", BudAPIXtra::m_baRecycleFile, 1, 1, 500, HBLTIN },
	{ "baCopyFile", BudAPIXtra::m_baCopyFile, 3, 3, 500, HBLTIN },
	{ "baCopyXFiles", BudAPIXtra::m_baCopyXFiles, 4, 4, 500, HBLTIN },
	{ "baXCopy", BudAPIXtra::m_baXCopy, 5, 5, 500, HBLTIN },
	{ "baCopyFileProgress", BudAPIXtra::m_baCopyFileProgress, 6, 6, 500, HBLTIN },
	{ "baCopyXFilesProgress", BudAPIXtra::m_baCopyXFilesProgress, 7, 7, 500, HBLTIN },
	{ "baXCopyProgress", BudAPIXtra::m_baXCopyProgress, 8, 8, 500, HBLTIN },
	{ "baFolderSize", BudAPIXtra::m_baFolderSize, 3, 3, 500, HBLTIN },
	{ "baMoveOnReboot", BudAPIXtra::m_baMoveOnReboot, 2, 2, 500, HBLTIN },
	{ "baFileList", BudAPIXtra::m_baFileList, 2, 2, 500, HBLTIN },
	{ "baFolderList", BudAPIXtra::m_baFolderList, 1, 1, 500, HBLTIN },
	{ "baFindFirstFile", BudAPIXtra::m_baFindFirstFile, 2, 2, 500, HBLTIN },
	{ "baFindNextFile", BudAPIXtra::m_baFindNextFile, 0, 0, 500, HBLTIN },
	{ "baFindClose", BudAPIXtra::m_baFindClose, 0, 0, 500, HBLTIN },
	{ "baGetFilename", BudAPIXtra::m_baGetFilename, 9, 9, 500, HBLTIN },
	{ "baGetFilenameEx", BudAPIXtra::m_baGetFilenameEx, 10, 10, 500, HBLTIN },
	{ "baGetFolder", BudAPIXtra::m_baGetFolder, 6, 6, 500, HBLTIN },
	{ "baGetDisk", BudAPIXtra::m_baGetDisk, 5, 5, 500, HBLTIN },
	{ "baGetFiles", BudAPIXtra::m_baGetFiles, 8, 8, 500, HBLTIN },
	{ "baFileVersion", BudAPIXtra::m_baFileVersion, 1, 1, 500, HBLTIN },
	{ "baEncryptFile", BudAPIXtra::m_baEncryptFile, 2, 2, 500, HBLTIN },
	{ "baFindDrive", BudAPIXtra::m_baFindDrive, 2, 2, 500, HBLTIN },
	{ "baOpenFile", BudAPIXtra::m_baOpenFile, 2, 2, 500, HBLTIN },
	{ "baOpenURL", BudAPIXtra::m_baOpenURL, 2, 2, 500, HBLTIN },
	{ "baPrintFile", BudAPIXtra::m_baPrintFile, 1, 1, 500, HBLTIN },
	{ "baShell", BudAPIXtra::m_baShell, 5, 5, 500, HBLTIN },
	{ "baShortFileName", BudAPIXtra::m_baShortFileName, 1, 1, 500, HBLTIN },
	{ "baLongFileName", BudAPIXtra::m_baLongFileName, 1, 1, 500, HBLTIN },
	{ "baTempFileName", BudAPIXtra::m_baTempFileName, 1, 1, 500, HBLTIN },
	{ "baMakeShortcut", BudAPIXtra::m_baMakeShortcut, 3, 3, 500, HBLTIN },
	{ "baMakeShortcutEx", BudAPIXtra::m_baMakeShortcutEx, 3, 9, 500, HBLTIN },
	{ "baResolveShortcut", BudAPIXtra::m_baResolveShortcut, 1, 1, 500, HBLTIN },
	{ "baWindowInfo", BudAPIXtra::m_baWindowInfo, 2, 2, 500, HBLTIN },
	{ "baFindWindow", BudAPIXtra::m_baFindWindow, 2, 2, 500, HBLTIN },
	{ "baActiveWindow", BudAPIXtra::m_baActiveWindow, 0, 0, 500, HBLTIN },
	{ "baCloseWindow", BudAPIXtra::m_baCloseWindow, 1, 1, 500, HBLTIN },
	{ "baCloseApp", BudAPIXtra::m_baCloseApp, 1, 1, 500, HBLTIN },
	{ "baSetWindowState", BudAPIXtra::m_baSetWindowState, 2, 2, 500, HBLTIN },
	{ "baActivateWindow", BudAPIXtra::m_baActivateWindow, 1, 1, 500, HBLTIN },
	{ "baSetWindowTitle", BudAPIXtra::m_baSetWindowTitle, 2, 2, 500, HBLTIN },
	{ "baMoveWindow", BudAPIXtra::m_baMoveWindow, 6, 6, 500, HBLTIN },
	{ "baWindowToFront", BudAPIXtra::m_baWindowToFront, 1, 1, 500, HBLTIN },
	{ "baWindowToBack", BudAPIXtra::m_baWindowToBack, 1, 1, 500, HBLTIN },
	{ "baGetWindow", BudAPIXtra::m_baGetWindow, 2, 2, 500, HBLTIN },
	{ "baWaitTillActive", BudAPIXtra::m_baWaitTillActive, 1, 1, 500, HBLTIN },
	{ "baWaitForWindow", BudAPIXtra::m_baWaitForWindow, 3, 3, 500, HBLTIN },
	{ "baNextActiveWindow", BudAPIXtra::m_baNextActiveWindow, 1, 1, 500, HBLTIN },
	{ "baWindowExists", BudAPIXtra::m_baWindowExists, 1, 1, 500, HBLTIN },
	{ "baWindowList", BudAPIXtra::m_baWindowList, 3, 3, 500, HBLTIN },
	{ "baChildWindowList", BudAPIXtra::m_baChildWindowList, 4, 4, 500, HBLTIN },
	{ "baWindowDepth", BudAPIXtra::m_baWindowDepth, 1, 1, 500, HBLTIN },
	{ "baSetWindowDepth", BudAPIXtra::m_baSetWindowDepth, 2, 2, 500, HBLTIN },
	{ "baSendKeys", BudAPIXtra::m_baSendKeys, 1, 1, 500, HBLTIN },
	{ "baSendMsg", BudAPIXtra::m_baSendMsg, 5, 5, 500, HBLTIN },
	{ "baMouseClick", BudAPIXtra::m_baMouseClick, 1, 1, 500, HBLTIN },
	{ "baAddSysItems", BudAPIXtra::m_baAddSysItems, 4, 4, 500, HBLTIN },
	{ "baRemoveSysItems", BudAPIXtra::m_baRemoveSysItems, 4, 4, 500, HBLTIN },
	{ "baClipWindow", BudAPIXtra::m_baClipWindow, 7, 7, 500, HBLTIN },
	{ "baSetParent", BudAPIXtra::m_baSetParent, 2, 2, 500, HBLTIN },
	{ "baWinHandle", BudAPIXtra::m_baWinHandle, 0, 0, 500, HBLTIN },
	{ "baStageHandle", BudAPIXtra::m_baStageHandle, 0, 0, 500, HBLTIN },
	{ "baAbout", BudAPIXtra::m_baAbout, 0, 0, 500, HBLTIN },
	{ "baRegister", BudAPIXtra::m_baRegister, 2, 2, 500, HBLTIN },
	{ "baSaveRegistration", BudAPIXtra::m_baSaveRegistration, 2, 2, 500, HBLTIN },
	{ "baGetRegistration", BudAPIXtra::m_baGetRegistration, 0, 0, 500, HBLTIN },
	{ "baFunctions", BudAPIXtra::m_baFunctions, 0, 0, 500, HBLTIN },
	{ "baUsedFunctions", BudAPIXtra::m_baUsedFunctions, 0, 0, 500, HBLTIN },
	{ "baGestalt", BudAPIXtra::m_baGestalt, 1, 1, 500, HBLTIN },
	{ "baGestaltExists", BudAPIXtra::m_baGestaltExists, 1, 1, 500, HBLTIN },
	{ "baFileType", BudAPIXtra::m_baFileType, 1, 1, 500, HBLTIN },
	{ "baFileCreator", BudAPIXtra::m_baFileCreator, 1, 1, 500, HBLTIN },
	{ "baSetFileInfo", BudAPIXtra::m_baSetFileInfo, 3, 3, 500, HBLTIN },
	{ "baReturnUnixNames", BudAPIXtra::m_baReturnUnixNames, 1, 1, 500, HBLTIN },
	{ "baMsgBoxButtons", BudAPIXtra::m_baMsgBoxButtons, 7, 7, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

// Lasts until the Xtra is opened again, as its functions stay after it is closed
struct BudAPIState {
	int volumes[12];
	Common::String currentFolder;
	Common::StringArray found;	// Of baFindFirstFile
	uint nextFound = 0;
	Common::StringMap variables;
	bool keysDown[256];

	BudAPIState() {
		for (int i = 0; i < ARRAYSIZE(volumes); i++)
			volumes[i] = 100;
		for (int i = 0; i < ARRAYSIZE(keysDown); i++)
			keysDown[i] = false;
	}
};
static BudAPIState *state = nullptr;

BudAPIXtraObject::BudAPIXtraObject(ObjectType ObjectType) : Object<BudAPIXtraObject>("BudAPI") {
	_objType = ObjectType;
}

bool BudAPIXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum BudAPIXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(BudAPIXtra::xlibName);
	warning("BudAPIXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void BudAPIXtra::open(ObjectType type, const Common::Path &path) {
	delete state;
	state = new BudAPIState();
	BudAPIXtraObject::initMethods(xlibMethods);
	BudAPIXtraObject *xobj = new BudAPIXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void BudAPIXtra::close(ObjectType type) {
	BudAPIXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void BudAPIXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// The versions of Windows 98
void BudAPIXtra::m_baVersion(int nargs) {
	Common::String type = g_lingo->pop().asString();
	Common::String version;

	if (type.equalsIgnoreCase("os"))
		version = g_director->getPlatform() == Common::kPlatformWindows ? "Win98" : "Mac8";
	else if (type.equalsIgnoreCase("windows"))
		version = "4.10";
	else if (type.equalsIgnoreCase("mac"))
		version = g_director->getPlatform() == Common::kPlatformWindows ? "" : "8.1";
	else if (type.equalsIgnoreCase("nt") || type.equalsIgnoreCase("dos") || type.equalsIgnoreCase("qt"))
		version = "0";
	else if (type.equalsIgnoreCase("vfw"))
		version = "1.1";
	else if (type.equalsIgnoreCase("qt3"))
		version = "6.0";

	g_lingo->push(Datum(version));
}

void BudAPIXtra::m_baSysFolder(int nargs) {
	static const struct {
		const char *type;
		int id;
	} folders[] = {
		{ "desktop",			0 },
		{ "groups",				2 },
		{ "personal",			5 },
		{ "documents",			5 },
		{ "favorites",			6 },
		{ "startup",			7 },
		{ "recent",				8 },
		{ "sendto",				9 },
		{ "start menu",			11 },
		{ "network",			19 },
		{ "neighborhood",		19 },
		{ "fonts",				20 },
		{ "shellnew",			21 },
		{ "common start menu",	22 },
		{ "common groups",		23 },
		{ "common startup",		24 },
		{ "common desktop",		25 },
		{ "appdata",			26 },
		{ "local appdata",		28 },
		{ "program data",		35 },
		{ "windows",			36 },
		{ "prefs",				36 },
		{ "system",				37 },
		{ "system16",			37 },
		{ "system32",			37 },
		{ "program files",		38 },
		{ "pictures",			39 },
		{ "profile",			40 },
		{ "temp",				FileIOXtra::kFolderTemp },
		{ "common files",		FileIOXtra::kFolderCommonFiles }
	};

	Common::String type = g_lingo->pop().asString();

	for (auto &it : folders) {
		if (type.equalsIgnoreCase(it.type)) {
			g_lingo->push(FileIOXtra::getSpecialFolder(it.id));
			return;
		}
	}

	if (type.equalsIgnoreCase("current")) {
		g_lingo->push(state->currentFolder.empty() ? g_director->getCurrentAbsolutePath() : state->currentFolder);
		return;
	}

	warning("BudAPIXtra::m_baSysFolder: unknown folder '%s'", type.c_str());
	g_lingo->push(Datum(""));
}

static Common::String popText() {
	return g_lingo->pop().asString();
}

// "@" is the folder of the movie, and other paths may start in the current folder
Common::String BudAPIXtra::popPath() {
	Common::String path = popText();
	for (uint i = 0; i < path.size(); i++)
		if (path[i] == '/' || (path[i] == ':' && i != 1))
			path.setChar('\\', i);

	if (path.hasPrefix("@")) {
		path.deleteChar(0);
		if (path.hasPrefix("\\"))
			path.deleteChar(0);
		return g_director->getCurrentAbsolutePath() + path;
	}

	const bool isFull = path.empty() || path.hasPrefix("\\") || path.contains(':');

	return isFull ? path : state->currentFolder + path;
}

// Older versions saved these files with another name, and only what the movie wrote
static Common::String getOldIniName(const Common::String &path) {
	const Common::String name = savePrefix() + getSavedFileName(path);
	return name.hasSuffixIgnoreCase(".txt") || !g_system->getSavefileManager()->exists(name) ? Common::String() : name;
}

void BudAPIXtra::loadIni(Common::INIFile &ini, const Common::String &path) {
	ini.allowNonEnglishCharacters();
	ini.suppressValuelessLineWarning();
	Common::Array<byte> data;
	if (FileIOXtra::readFile(path, data)) {
		Common::MemoryReadStream stream(data.data(), data.size());
		ini.loadFromStream(stream);
	}

	const Common::String oldName = getOldIniName(path);
	Common::INIFile old;
	old.allowNonEnglishCharacters();
	if (oldName.empty() || !old.loadFromSaveFile(oldName))
		return;
	for (auto &section : old.getSections())
		for (auto &it : section.getKeys())
			ini.setKey(it.key, section.name, it.value);
}

bool BudAPIXtra::saveIni(Common::INIFile &ini, const Common::String &path) {
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	if (!ini.saveToStream(stream) || !FileIOXtra::writeFile(path, Common::Array<byte>(stream.getData(), stream.size())))
		return false;
	const Common::String oldName = getOldIniName(path);
	if (!oldName.empty())
		g_system->getSavefileManager()->removeSavefile(oldName);
	return true;
}

void BudAPIXtra::m_baReadIni(int nargs) {
	ARGNUMCHECK(4);
	const Common::String iniFile = popPath();
	Common::String defaultVal = g_lingo->pop().asString();
	Common::String key = g_lingo->pop().asString();
	Common::String section = g_lingo->pop().asString();

	Common::INIFile ini;
	loadIni(ini, iniFile);
	Common::String value;
	g_lingo->push(ini.getKey(key, section, value) ? value : defaultVal);
}

void BudAPIXtra::m_baWriteIni(int nargs) {
	ARGNUMCHECK(4);
	const Common::String iniFile = popPath();
	Common::String value = g_lingo->pop().asString();
	Common::String key = g_lingo->pop().asString();
	Common::String section = g_lingo->pop().asString();

	Common::INIFile ini;
	loadIni(ini, iniFile);
	ini.setKey(key, section, value);
	g_lingo->push(Datum(saveIni(ini, iniFile) ? 1 : 0));
}

void BudAPIXtra::m_baScreenInfo(int nargs) {
	Common::String type = g_lingo->pop().asString();
	Common::Rect screen = g_director->_wm->getScreenBounds();
	int info = 0;

	if (type.equalsIgnoreCase("height"))
		info = screen.height();
	else if (type.equalsIgnoreCase("width"))
		info = screen.width();
	else if (type.equalsIgnoreCase("depth"))
		info = g_director->_colorDepth;
	else if (type.equalsIgnoreCase("fontheight"))
		info = 13;

	g_lingo->push(Datum(info));
}

void BudAPIXtra::m_baMsgBox(int nargs) {
	g_lingo->dropStack(2);	// The icon and the default button
	Common::String type = g_lingo->pop().asString();
	g_lingo->pop();			// The caption
	Common::String message = g_lingo->pop().asString();

	Common::StringArray buttons;
	if (type.equalsIgnoreCase("AbortRetryIgnore")) {
		buttons.push_back("Abort");
		buttons.push_back("Retry");
		buttons.push_back("Ignore");
	} else if (type.equalsIgnoreCase("RetryCancel")) {
		buttons.push_back("Retry");
	} else if (type.hasPrefixIgnoreCase("YesNo")) {
		buttons.push_back("Yes");
		buttons.push_back("No");
	} else {
		buttons.push_back("OK");
	}

	if (type.hasSuffixIgnoreCase("Cancel"))
		buttons.push_back("Cancel");
	g_lingo->push(buttons[showMessageBox(message, buttons)]);
}

// Message, caption, three names of buttons, and how it looks
void BudAPIXtra::m_baMsgBoxEx(int nargs) {
	g_lingo->dropStack(8);
	Common::StringArray buttons;
	for (int i = 0; i < 3; i++) {
		Common::String name = g_lingo->pop().asString();
		if (!name.empty())
			buttons.insert_at(0, name);
	}

	if (buttons.empty())
		buttons.push_back("OK");
	g_lingo->pop();			// The caption
	const Common::String message = g_lingo->pop().asString();
	g_lingo->push(buttons[showMessageBox(message, buttons)]);
}

// Replaces the names and numbers of a date, "%0" gives leading zeros
void BudAPIXtra::m_baSystemTime(int nargs) {
	static const char *const days[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
	static const char *const months[] = { "January", "February", "March", "April", "May", "June",
		"July", "August", "September", "October", "November", "December" };
	static const int daysBefore[] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };

	Common::String format = g_lingo->pop().asString();
	if (format.equalsIgnoreCase("time"))
		format = "%0H%0M%0S";
	else if (format.equalsIgnoreCase("date"))
		format = "%Y%0m%0d";

	TimeDate td;
	g_system->getTimeAndDate(td);
	const int year = td.tm_year + 1900;
	const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;

	Common::String res;
	for (uint i = 0; i < format.size(); i++) {
		const bool zero = format[i] == '%' && i + 2 < format.size() && format[i + 1] == '0';
		const uint pos = i + (zero ? 2 : 1);
		int number, digits = 2;

		switch (format[i] == '%' && pos < format.size() ? format[pos] : 0) {
		case 'a':
			res += Common::String(days[td.tm_wday], 3);
			i = pos;
			continue;

		case 'A':
			res += days[td.tm_wday];
			i = pos;
			continue;

		case 'b':
			res += Common::String(months[td.tm_mon], 3);
			i = pos;
			continue;

		case 'B':
			res += months[td.tm_mon];
			i = pos;
			continue;

		case 'd':
			number = td.tm_mday;
			break;

		case 'H':
			number = td.tm_hour;
			break;

		case 'j':
			number = daysBefore[td.tm_mon] + td.tm_mday + (leap && td.tm_mon > 1 ? 1 : 0);
			digits = 3;
			break;

		case 'm':
			number = td.tm_mon + 1;
			break;

		case 'M':
			number = td.tm_min;
			break;

		case 'S':
			number = td.tm_sec;
			break;

		case 'w':
			number = td.tm_wday;
			break;

		case 'y':
			res += Common::String::format("%02d", year % 100);
			i = pos;
			continue;

		case 'Y':
			number = year;
			break;

		case 0:
			res += format[i];
			continue;

		default:	// Unknown letters give nothing
			if (format[pos] == '%')
				res += '%';
			i = pos;
			continue;
		}

		res += zero ? Common::String::format("%0*d", digits, number) : Common::String::format("%d", number);
		i = pos;
	}

	g_lingo->push(Datum(res));
}

static Datum makeList(const Common::StringArray &names) {
	Datum list = newList();
	for (auto &it : names)
		list.u.farr->arr.push_back(it);
	return list;
}

// Always the same answer
#define BASTUB(name, description, value) \
	void BudAPIXtra::name(int nargs) { \
		g_lingo->printSTUBWithArglist("BudAPIXtra::" #name, nargs); \
		warning("STUB: BudAPIXtra::" #name ": " description); \
		g_lingo->dropStack(nargs); \
		g_lingo->push(value); \
	}

///////////////////
// Information
///////////////////
void BudAPIXtra::m_baCpuInfo(int nargs) {
	const Common::String type = popText();
	if (type.equalsIgnoreCase("vendor"))
		g_lingo->push(Common::String("GenuineIntel"));
	else
		g_lingo->push(type.equalsIgnoreCase("speed") ? 1000 : type.equalsIgnoreCase("type") ? 6 : type.equalsIgnoreCase("model") ? 8 : 0);
}

void BudAPIXtra::m_baDiskInfo(int nargs) {
	const Common::String info = popText();
	const Common::String disk = popText();
	// Without a separator the letter alone is enough
	const FileIOXtra::DriveType type = FileIOXtra::getDriveType(disk.size() == 1 ? disk + ":" : disk);

	if (info.equalsIgnoreCase("type"))
		g_lingo->push(Common::String(type == FileIOXtra::kDriveFixed ? "Hard" : type == FileIOXtra::kDriveCDROM ? "CD-ROM" : "Invalid"));
	else if (info.equalsIgnoreCase("size") || info.equalsIgnoreCase("free"))	// In 1000 bytes
		g_lingo->push((int)(FileIOXtra::getDriveSize(type, info.equalsIgnoreCase("free")) * 1.024));
	else if (info.equalsIgnoreCase("number"))
		g_lingo->push(0.0);
	else
		g_lingo->push(Common::String());
}

void BudAPIXtra::m_baDiskList(int nargs) {
	g_lingo->push(FileXtra::listDrives("\\"));
}

// Of a computer with 256 MB, in bytes
void BudAPIXtra::m_baMemoryInfo(int nargs) {
	static const struct {
		const char *type;
		double value;
	} infos[] = {
		{ "ram",			256.0 * 1024 * 1024 },
		{ "free ram",		128.0 * 1024 * 1024 },
		{ "swap",			512.0 * 1024 * 1024 },
		{ "free swap",		384.0 * 1024 * 1024 },
		{ "virtual",		2047.0 * 1024 * 1024 },
		{ "free virtual",	1920.0 * 1024 * 1024 },
		{ "load",			50.0 }
	};

	const Common::String type = popText();
	double value = 0;
	for (auto &it : infos)
		if (type.equalsIgnoreCase(it.type))
			value = it.value;

	g_lingo->push(value);
}

BASTUB(m_baFindApp, "There are no other programs", Common::String())

void BudAPIXtra::m_baDeleteIniEntry(int nargs) {
	const Common::String iniFile = popPath();
	const Common::String key = popText();
	const Common::String section = popText();
	Common::INIFile ini;
	loadIni(ini, iniFile);

	if (ini.hasKey(key, section)) {
		ini.removeKey(key, section);
		saveIni(ini, iniFile);
	}

	g_lingo->pushVoid();
}

void BudAPIXtra::m_baDeleteIniSection(int nargs) {
	const Common::String iniFile = popPath();
	const Common::String section = popText();
	Common::INIFile ini;
	loadIni(ini, iniFile);
	if (ini.hasSection(section)) {
		ini.removeSection(section);
		saveIni(ini, iniFile);
	}

	g_lingo->pushVoid();
}

// Files are always written at once
void BudAPIXtra::m_baFlushIni(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
}

// The registry is empty, so there are only the default values
static void readRegistry(bool isList) {
	g_lingo->pop();	// The branch
	const Datum value = g_lingo->pop();
	const Common::String name = popText();
	const Common::String key = popText();
	debugC(5, kDebugLingoExec, "BudAPIXtra: no value \"%s\" of the registry key \"%s\"", name.c_str(), key.c_str());

	if (isList) {
		Datum list = newList();
		list.u.farr->arr.push_back(value);
		g_lingo->push(list);
	} else {
		g_lingo->push(value);
	}
}

void BudAPIXtra::m_baReadRegString(int nargs) {
	readRegistry(false);
}

void BudAPIXtra::m_baReadRegNumber(int nargs) {
	readRegistry(false);
}

void BudAPIXtra::m_baReadRegBinary(int nargs) {
	readRegistry(true);
}

void BudAPIXtra::m_baReadRegMulti(int nargs) {
	readRegistry(true);
}

BASTUB(m_baWriteRegString, "The registry is not written", 0)
BASTUB(m_baWriteRegNumber, "The registry is not written", 0)
BASTUB(m_baWriteRegBinary, "The registry is not written", 0)
BASTUB(m_baWriteRegMulti, "The registry is not written", 0)
BASTUB(m_baDeleteReg, "The registry is not written", 0)
BASTUB(m_baRegKeyList, "The registry is empty", newList())
BASTUB(m_baRegValueList, "The registry is empty", newList())

void BudAPIXtra::m_baSoundCard(int nargs) {
	g_lingo->push(1);
}

// Those of Windows 98
static const char *const windowsFonts[] = {
	"Arial", "Arial Black", "Comic Sans MS", "Courier New", "Impact", "Lucida Console", "Marlett", "Symbol",
	"Tahoma", "Times New Roman", "Verdana", "Webdings", "Wingdings"
};
static const char *const windowsFontStyles[] = { "Regular", "Italic", "Bold", "Bold Italic" };

void BudAPIXtra::m_baFontInstalled(int nargs) {
	const Common::String style = popText();
	const Common::String font = popText();
	bool hasFont = false, hasStyle = style.empty();
	for (auto &it : windowsFonts)
		hasFont |= font.equalsIgnoreCase(it);
	for (auto &it : windowsFontStyles)
		hasStyle |= style.equalsIgnoreCase(it);
	g_lingo->push(hasFont && hasStyle ? 1 : 0);
}

void BudAPIXtra::m_baFontList(int nargs) {
	g_lingo->dropStack(nargs);
	Datum list = newList();
	for (auto &it : windowsFonts)
		list.u.farr->arr.push_back(Common::String(it));
	g_lingo->push(list);
}

void BudAPIXtra::m_baFontStyleList(int nargs) {
	const Common::String font = popText();
	Datum list = newList();
	for (auto &it : windowsFonts)
		if (font.equalsIgnoreCase(it))
			for (auto &style : windowsFontStyles)
				list.u.farr->arr.push_back(Common::String(style));
	g_lingo->push(list);
}

void BudAPIXtra::m_baCommandArgs(int nargs) {
	g_lingo->push(Common::String());
}

// There is no other instance
void BudAPIXtra::m_baPrevious(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(0);
}

void BudAPIXtra::m_baIsLimited(int nargs) {
	g_lingo->push(0);
}

void BudAPIXtra::m_baIsVirtualized(int nargs) {
	g_lingo->push(0);
}

void BudAPIXtra::m_baCapsLockOn(int nargs) {
	g_lingo->push(g_system->getEventManager()->getModifierState() & Common::KBD_CAPS ? 1 : 0);
}

void BudAPIXtra::m_baNumLockOn(int nargs) {
	g_lingo->push(g_system->getEventManager()->getModifierState() & Common::KBD_NUM ? 1 : 0);
}

///////////////////
// System
///////////////////
BASTUB(m_baDisableDiskErrors, "There are no messages of the system", Datum())
BASTUB(m_baDisableKeys, "The keys always work", 1)
BASTUB(m_baDisableMouse, "The mouse always works", 1)
BASTUB(m_baDisableSwitching, "The keys of the system always work", Datum())
BASTUB(m_baDisableScreenSaver, "The screen saver is not changed", 0)
BASTUB(m_baScreenSaverTime, "The screen saver is not changed", 0)
BASTUB(m_baSetScreenSaver, "The screen saver is not changed", Common::String())
BASTUB(m_baSetWallpaper, "The desktop is not changed", Common::String())
BASTUB(m_baSetPattern, "The desktop is not changed", Common::String())
BASTUB(m_baSetDesktopColor, "The desktop is not changed", Datum())

// The usual one of Windows 98
void BudAPIXtra::m_baDesktopColor(int nargs) {
	Datum color = newPropList();
	addSymbolProp(color, "red", 0);
	addSymbolProp(color, "green", 128);
	addSymbolProp(color, "blue", 128);
	g_lingo->push(color);
}

static bool hasDisplayMode(int width, int height, int depth) {
	int modeWidth, modeHeight, modeDepth;
	for (uint i = 0; getDisplayMode(i, modeWidth, modeHeight, modeDepth); i++)
		if (modeWidth == width && modeHeight == height && (!depth || modeDepth == depth))
			return true;
	return false;
}

// Known modes are accepted, 0 is success and -2 a mode which the screen does not have.
// Only the depth is remembered, as with "set the colorDepth".
static void setDisplay(const char *name, int nargs, int first, int mode) {
	const bool isTest = g_lingo->peek(nargs - mode - 1).asString().equalsIgnoreCase("test");
	const int depth = g_lingo->peek(nargs - first - 3).asInt();
	const int height = g_lingo->peek(nargs - first - 2).asInt();
	const int width = g_lingo->peek(nargs - first - 1).asInt();
	g_lingo->dropStack(nargs);
	warning("STUB: BudAPIXtra::%s: The screen is not set to %dx%d with %d bits", name, width, height, depth);

	const bool found = hasDisplayMode(width, height, depth);
	if (found && depth && !isTest)
		g_director->_colorDepth = depth;
	g_lingo->push(found ? 0 : -2);
}

void BudAPIXtra::m_baSetDisplay(int nargs) {
	setDisplay("m_baSetDisplay", nargs, 0, 3);
}

void BudAPIXtra::m_baSetDisplayEx(int nargs) {
	setDisplay("m_baSetDisplayEx", nargs, 0, 4);
}

void BudAPIXtra::m_baSetMultiDisplay(int nargs) {
	setDisplay("m_baSetMultiDisplay", nargs, 1, 5);
}

static const char *const displayName = "\\\\.\\DISPLAY1";

void BudAPIXtra::m_baMultiDisplayInfo(int nargs) {
	const Common::String type = popText();
	const Common::String monitor = popText();
	const bool isPrimary = monitor.equalsIgnoreCase("primary") || monitor.equalsIgnoreCase(displayName) || monitor == "1";
	const Common::Rect screen = g_director->_wm->getScreenBounds();

	if (type.equalsIgnoreCase("modes")) {
		Datum list = newList();
		int width, height, depth;
		for (uint i = 0; isPrimary && getDisplayMode(i, width, height, depth); i++) {
			Datum mode = newList();
			mode.u.farr->arr.push_back(width);
			mode.u.farr->arr.push_back(height);
			mode.u.farr->arr.push_back(depth);
			mode.u.farr->arr.push_back(60);
			list.u.farr->arr.push_back(mode);
		}

		g_lingo->push(list);
	} else if (type.equalsIgnoreCase("number")) {
		g_lingo->push(1);
	} else if (type.equalsIgnoreCase("primary") || type.equalsIgnoreCase("list")) {
		g_lingo->push(Common::String(displayName));
	} else if (type.equalsIgnoreCase("card")) {
		g_lingo->push(Common::String(isPrimary ? "ScummVM" : ""));
	} else if (type.equalsIgnoreCase("width")) {
		g_lingo->push(isPrimary ? screen.width() : 0);
	} else if (type.equalsIgnoreCase("height")) {
		g_lingo->push(isPrimary ? screen.height() : 0);
	} else if (type.equalsIgnoreCase("depth")) {
		g_lingo->push(isPrimary ? (int)g_director->_colorDepth : 0);
	} else if (type.equalsIgnoreCase("refresh")) {
		g_lingo->push(isPrimary ? 60 : 0);
	} else if (type.equalsIgnoreCase("xpos") || type.equalsIgnoreCase("ypos")) {
		g_lingo->push(0);
	} else {
		g_lingo->push(Common::String());	// Also the second screen
	}
}

void BudAPIXtra::m_baMultiDisplayList(int nargs) {
	Datum list = newList();
	list.u.farr->arr.push_back(Common::String(displayName));
	g_lingo->push(list);
}

BASTUB(m_baExitWindows, "The computer is not switched off", Datum())
BASTUB(m_baRunProgram, "Other programs are not started", 2)	// Not found
BASTUB(m_baWinHelp, "Help files are not shown", 0)
BASTUB(m_baPrompt, "There is no dialog for a text, as if the user cancelled it", Common::String())
BASTUB(m_baLogIn, "There is no dialog for names, as if the user cancelled it", newList())
BASTUB(m_baHideTaskBar, "There is no task bar", 0)

// Shows the texts and the names of the buttons, the rest is how it looks
void BudAPIXtra::m_baTaskDialog(int nargs) {
	const Datum options = g_lingo->pop();
	Common::String text;
	Common::StringArray buttons;
	if (options.type == PARRAY) {
		for (auto &it : options.u.parr->arr) {
			const Common::String name = it.p.asString();
			if (name.equalsIgnoreCase("Message") || name.equalsIgnoreCase("Content"))
				text += (text.empty() ? "" : "\n") + it.v.asString();
			else if (name.size() == 7 && name.hasPrefixIgnoreCase("Button") && !it.v.asString().empty())
				buttons.push_back(it.v.asString());
		}
	}

	if (buttons.empty())
		buttons.push_back("OK");
	warning("STUB: BudAPIXtra::m_baTaskDialog: Shown as a simple message");
	Datum result = newPropList();
	addSymbolProp(result, "button", (int)showMessageBox(text, buttons) + 1);
	g_lingo->push(result);
}

void BudAPIXtra::m_baSetCurrentDir(int nargs) {
	const Common::String folder = popPath();
	const bool found = FileIOXtra::folderExists(folder);
	if (found)
		state->currentFolder = FileIOXtra::addSeparator(folder);
	g_lingo->push(found ? 1 : 0);
}

void BudAPIXtra::m_baCopyText(int nargs) {
	g_lingo->push(g_system->setTextInClipboard(Common::U32String(popText())) ? 1 : 0);
}

void BudAPIXtra::m_baPasteText(int nargs) {
	g_lingo->push(g_system->hasTextInClipboard() ? g_system->getTextFromClipboard().encode() : Common::String());
}

// The key of the user is mixed with a fixed one, and ends at the first zero
static Common::Array<byte> makeKey(const Common::String &text) {
	static const byte fixed[] = {
		0x8C, 0x94, 0x84, 0x98, 0x90, 0xA1, 0x8B, 0x8C, 0x8E, 0xA5, 0x83, 0x6D, 0x94, 0x97, 0x81, 0x93,
		0x89, 0x9B, 0x80, 0x85, 0xA1
	};

	Common::Array<byte> key;
	for (uint i = 0; i < text.size(); i++) {
		const byte value = (byte)text[i] ^ fixed[i % ARRAYSIZE(fixed)];
		if (!value)
			break;

		key.push_back(value);
	}

	return key;
}

// A byte which is the same as the one of the key would become the end of the text, and stays
static Common::String cipherText(const Common::String &text, const Common::Array<byte> &key) {
	Common::String result;
	for (uint i = 0; i < text.size(); i++) {
		const byte value = (byte)text[i] ^ (key.empty() ? 0 : key[i % key.size()]);
		result += (char)(value ? value : text[i]);
	}
	return result;
}

// The result is uuencoded without a length
void BudAPIXtra::m_baEncryptText(int nargs) {
	const Common::Array<byte> key = makeKey(popText());
	const Common::String text = cipherText(popText(), key);
	Common::String result;
	for (uint i = 0; i < text.size() / 3 * 3 + 3; i += 3) {
		const byte a = i < text.size() ? text[i] : 0, b = i + 1 < text.size() ? text[i + 1] : 0, c = i + 2 < text.size() ? text[i + 2] : 0;
		const byte values[] = { (byte)(a >> 2), (byte)((a & 3) << 4 | b >> 4), (byte)((b & 0xF) << 2 | c >> 6), (byte)(c & 0x3F) };
		for (auto &it : values)
			result += (char)((it ? it : 64) + 32);
	}

	g_lingo->push(result);
}

void BudAPIXtra::m_baDecryptText(int nargs) {
	const Common::Array<byte> key = makeKey(popText());
	const Common::String text = popText();
	Common::String result;

	for (uint i = 0; i + 3 < text.size(); i += 4) {
		const byte a = text[i] - 32, b = text[i + 1] - 32, c = text[i + 2] - 32, d = text[i + 3] - 32;
		const byte values[] = { (byte)(a << 2 | (b >> 4 & 3)), (byte)(b << 4 ^ (c >> 2 & 0xF)), (byte)(c << 6 ^ (d & 0x3F)) };
		for (auto &it : values) {
			if (!it) {
				i = text.size();	// The end of the text
				break;
			}

			result += (char)it;
		}
	}

	g_lingo->push(cipherText(result, key));
}

void BudAPIXtra::m_baPlaceCursor(int nargs) {
	const int y = g_lingo->pop().asInt();
	const int x = g_lingo->pop().asInt();
	g_system->warpMouse(x, y);
	g_lingo->pushVoid();
}

BASTUB(m_baRestrictCursor, "The mouse is not restricted", Datum())

void BudAPIXtra::m_baFreeCursor(int nargs) {
	g_lingo->pushVoid();
}

BASTUB(m_baSetCursor, "The cursors of the system are not changed", 0)

void BudAPIXtra::m_baLoadDefaultCursors(int nargs) {
	g_lingo->push(1);
}

// Of a channel, left and right have the same volume. The 6 after them are whether it is mute.
static int *getVolume(Common::String name) {
	static const char *const channels[] = { "master", "speaker", "wave", "cd", "synth", "midi" };
	name.toLowercase();

	for (uint i = 0; i < ARRAYSIZE(channels); i++) {
		const Common::String channel(channels[i]);
		const uint number = i == 1 ? 0 : i;	// The speaker is the master
		if (name == channel || name == channel + " left" || name == channel + " right")
			return &state->volumes[number];
		if (name == channel + " mute")
			return &state->volumes[number + 6];
	}

	return nullptr;
}

void BudAPIXtra::m_baSetVolume(int nargs) {
	const int value = g_lingo->pop().asInt();
	const Common::String name = popText();
	int *volume = getVolume(name);
	warning("STUB: BudAPIXtra::m_baSetVolume(\"%s\", %d): The volume of the computer is not changed", name.c_str(), value);
	if (volume)
		*volume = value;
	g_lingo->push(volume ? 1 : 0);
}

void BudAPIXtra::m_baGetVolume(int nargs) {
	const int *volume = getVolume(popText());
	g_lingo->push(volume ? *volume : -1);
}

void BudAPIXtra::m_baEnvironment(int nargs) {
	const Common::String name = popText();
	Common::String value;
	if (state->variables.contains(name))
		value = state->variables[name];
	else if (name.equalsIgnoreCase("TEMP") || name.equalsIgnoreCase("TMP"))
		value = "C:\\WINDOWS\\TEMP";
	else if (name.equalsIgnoreCase("WINDIR"))
		value = "C:\\WINDOWS";

	g_lingo->push(value);
}

// Only the movie sees them
void BudAPIXtra::m_baSetEnvironment(int nargs) {
	const Common::String value = popText();
	state->variables[popText()] = value;
	g_lingo->push(1);
}

void BudAPIXtra::m_baAdministrator(int nargs) {
	g_lingo->push(1);
}

void BudAPIXtra::m_baUserName(int nargs) {
	g_lingo->push(Common::String("ScummVM"));
}

void BudAPIXtra::m_baComputerName(int nargs) {
	g_lingo->push(Common::String("SCUMMVM"));
}

// The numbers of Windows, by the language which was chosen for the game
void BudAPIXtra::m_baLanguage(int nargs) {
	static const struct {
		Common::Language language;
		int number;
	} languages[] = {
		{ Common::ZH_CHN, 4 }, { Common::ZH_TWN, 4 }, { Common::CS_CZE, 5 }, { Common::DA_DNK, 6 }, { Common::DE_DEU, 7 },
		{ Common::ES_ESP, 10 }, { Common::FI_FIN, 11 }, { Common::FR_FRA, 12 }, { Common::HE_ISR, 13 }, { Common::HU_HUN, 14 },
		{ Common::IT_ITA, 16 }, { Common::JA_JPN, 17 }, { Common::KO_KOR, 18 }, { Common::NL_NLD, 19 }, { Common::NB_NOR, 20 },
		{ Common::PL_POL, 21 }, { Common::PT_BRA, 22 }, { Common::RU_RUS, 25 }, { Common::SV_SWE, 29 }
	};

	int number = 9;	// English
	for (auto &it : languages)
		if (it.language == g_director->getLanguage())
			number = it.number;

	g_lingo->push(number);
}

void BudAPIXtra::m_baSubLanguage(int nargs) {
	g_lingo->push(1);
}

// 2: no such file, 5: not a font
void BudAPIXtra::m_baInstallFont(int nargs) {
	const Common::String name = popText();
	const Common::String path = popPath();
	const bool isFont = path.hasSuffixIgnoreCase(".ttf") || path.hasSuffixIgnoreCase(".ttc") || path.hasSuffixIgnoreCase(".fon");
	const int result = !FileIOXtra::fileExists(path) ? 2 : !isFont ? 5 : 0;
	if (!result)
		warning("STUB: BudAPIXtra::m_baInstallFont: \"%s\" of \"%s\" is not used", name.c_str(), path.c_str());
	g_lingo->push(result);
}

void BudAPIXtra::m_baKeyIsDown(int nargs) {
	g_lingo->push(isWindowsKeyDown(g_lingo->pop().asInt()) ? 1 : 0);
}

// Since the last call, 0 is any key
// shortcut: keys which were released before the call are missed, collect the events if a game needs them
void BudAPIXtra::m_baKeyBeenPressed(int nargs) {
	const int key = g_lingo->pop().asInt();
	bool isPressed = false;
	for (int i = key ? key : 1; i < ARRAYSIZE(state->keysDown) && i > 0 && (!key || i == key); i++) {
		const bool isDown = isWindowsKeyDown(i);
		isPressed |= isDown && !state->keysDown[i];
		state->keysDown[i] = isDown;
	}

	g_lingo->push(isPressed ? 1 : 0);
}

BASTUB(m_baEjectDisk, "CDs stay in their drive", 0)

void BudAPIXtra::m_baSleep(int nargs) {
	const int time = CLIP<int>(g_lingo->pop().asInt(), 0, 60000);
	g_director->delayMillis(time);
	g_lingo->pushVoid();
}

BASTUB(m_baSetCapsLock, "The keys are not changed", Datum())
BASTUB(m_baSetNumLock, "The keys are not changed", Datum())

BASTUB(m_baCreatePMGroup, "The start menu is not changed", 0)
BASTUB(m_baCreatePMCommonGroup, "The start menu is not changed", 0)
BASTUB(m_baDeletePMGroup, "The start menu is not changed", 0)
BASTUB(m_baCreatePMIcon, "The start menu is not changed", 0)
BASTUB(m_baDeletePMIcon, "The start menu is not changed", 0)
BASTUB(m_baPMGroupList, "The start menu is empty", newList())
BASTUB(m_baPMIconList, "The start menu is empty", newList())
BASTUB(m_baPMSubGroupList, "The start menu is empty", newList())
BASTUB(m_baSetSystemTime, "The clock is not changed", 0)

void BudAPIXtra::m_baPrinterInfo(int nargs) {
	const Common::String type = popText();
	warning("STUB: BudAPIXtra::m_baPrinterInfo(\"%s\"): There is no printer", type.c_str());
	if (type.equalsIgnoreCase("installed") || type.equalsIgnoreCase("list") || type.equalsIgnoreCase("papers") || type.equalsIgnoreCase("papernames"))
		g_lingo->push(newList());
	else if (type.equalsIgnoreCase("paperlength") || type.equalsIgnoreCase("paperwidth") || type.equalsIgnoreCase("copies"))
		g_lingo->push(0);
	else
		g_lingo->push(Common::String(type.equalsIgnoreCase("orientation") ? "portrait" : ""));
}

BASTUB(m_baSetPrinter, "There is no printer", 0)
BASTUB(m_baPrintDlg, "There is no printer", 0)
BASTUB(m_baPageSetupDlg, "There is no printer", 0)

void BudAPIXtra::m_baRefreshDesktop(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
}

void BudAPIXtra::m_baCreateGuid(int nargs) {
	int values[8];
	for (auto &it : values)
		it = g_director->_rnd.getRandom(0x10000);
	g_lingo->push(Common::String::format("{%04X%04X-%04X-4%03X-%04X-%04X%04X%04X}", values[0], values[1], values[2], values[3] & 0xFFF,
		(values[4] & 0x3FFF) | 0x8000, values[5], values[6], values[7]));
}

///////////////////
// Files
///////////////////
void BudAPIXtra::m_baFileExists(int nargs) {
	g_lingo->push(FileIOXtra::fileExists(popPath()) ? 1 : 0);
}

void BudAPIXtra::m_baFolderExists(int nargs) {
	g_lingo->push(FileIOXtra::folderExists(popPath()) ? 1 : 0);
}

// With all folders above it. It may exist.
void BudAPIXtra::m_baCreateFolder(int nargs) {
	const Common::String path = popPath();
	g_lingo->push(FileIOXtra::folderExists(path) || FileIOXtra::createFolder(path) ? 1 : 0);
}

// Only empty ones. All of these functions tell if the file or folder is gone, also if there was none.
void BudAPIXtra::m_baDeleteFolder(int nargs) {
	const Common::String path = popPath();
	if (FileIOXtra::folderExists(path) && FileIOXtra::listFiles(path).empty() && FileIOXtra::listFolders(path).empty())
		FileIOXtra::deleteFolder(path);
	g_lingo->push(FileIOXtra::folderExists(path) ? 0 : 1);
}

void BudAPIXtra::m_baRenameFile(int nargs) {
	const Common::String to = popPath();
	const Common::String from = popPath();
	const bool isFree = !FileIOXtra::fileExists(to) && !FileIOXtra::folderExists(to) && FileIOXtra::folderExists(FileIOXtra::getFolderOf(to));
	bool done = false;
	if (isFree && FileIOXtra::fileExists(from))
		done = FileIOXtra::moveFile(from, to);
	else if (isFree && FileIOXtra::folderExists(from))
		done = FileIOXtra::moveFolder(from, to);

	g_lingo->push(done ? 1 : 0);
}

static void deleteFile() {
	const Common::String path = BudAPIXtra::popPath();
	if (FileIOXtra::fileExists(path))
		FileIOXtra::deleteFile(path);
	g_lingo->push(FileIOXtra::fileExists(path) ? 0 : 1);
}

void BudAPIXtra::m_baDeleteFile(int nargs) {
	deleteFile();
}

// There is no recycle bin
void BudAPIXtra::m_baRecycleFile(int nargs) {
	deleteFile();
}

void BudAPIXtra::m_baDeleteXFiles(int nargs) {
	const Common::String pattern = popText();
	const Common::String folder = popPath();
	g_lingo->push(!FileIOXtra::folderExists(folder) || FileIOXtra::deleteFiles(folder, pattern) ? 1 : 0);
}

// Folders are deleted if nothing is left in them
static void deleteTree(const Common::String &folder, const Common::String &pattern) {
	for (auto &it : FileIOXtra::listFolders(folder))
		deleteTree(FileIOXtra::addSeparator(folder) + it, pattern);
	FileIOXtra::deleteFiles(folder, pattern);
	if (FileIOXtra::listFiles(folder).empty() && FileIOXtra::listFolders(folder).empty())
		FileIOXtra::deleteFolder(folder);
}

void BudAPIXtra::m_baXDelete(int nargs) {
	const Common::String pattern = popText();
	const Common::String folder = popPath();
	if (FileIOXtra::folderExists(folder))
		deleteTree(folder, pattern);
	g_lingo->push(FileIOXtra::folderExists(folder) ? 0 : 1);
}

// The letters of the formats are those of Windows, only minutes are "n"
static Common::String formatDate(const Common::String &format, const TimeDate &date, bool isTime) {
	static const char *const days[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
	static const char *const months[] = { "January", "February", "March", "April", "May", "June",
		"July", "August", "September", "October", "November", "December" };
	Common::String result;
	for (uint i = 0; i < format.size();) {
		const char letter = tolower(format[i]);
		uint count = 1;

		if (!strchr(isTime ? "hns" : "dmy", letter)) {
			result += format[i++];
			continue;
		}

		while (i + count < format.size() && tolower(format[i + count]) == letter)
			count++;
		i += count;

		const char *name = letter == 'd' ? days[date.tm_wday] : letter == 'm' ? months[date.tm_mon] : nullptr;
		int number = 0;
		switch (letter) {
		case 'd':
			number = date.tm_mday;
			break;

		case 'm':
			number = date.tm_mon + 1;
			break;

		case 'y':
			number = count > 2 ? date.tm_year + 1900 : date.tm_year % 100;
			break;

		case 'h':
			number = date.tm_hour;
			break;

		case 'n':
			number = date.tm_min;
			break;

		default:
			number = date.tm_sec;
			break;
		}

		if (name && count > 2)
			result += count == 3 ? Common::String(name, 3) : Common::String(name);
		else
			result += Common::String::format(count > 1 ? "%02d" : "%d", number);
	}

	return result;
}

static TimeDate getFileDate(const Common::String &path) {
	TimeDate date;
	warning("STUB: BudAPIXtra: The date of \"%s\" is not known, it is now", path.c_str());
	g_system->getTimeAndDate(date);
	return date;
}

static void pushFileDate(bool hasType) {
	const Common::String timeFormat = popText();
	const Common::String dateFormat = popText();
	if (hasType)
		g_lingo->pop();

	const Common::String path = BudAPIXtra::popPath();
	if (!FileIOXtra::fileExists(path)) {
		g_lingo->push(Common::String());
		return;
	}

	const TimeDate date = getFileDate(path);
	g_lingo->push(formatDate(dateFormat, date, false) + formatDate(timeFormat, date, true));
}

void BudAPIXtra::m_baFileDate(int nargs) {
	pushFileDate(false);
}

void BudAPIXtra::m_baFileDateEx(int nargs) {
	pushFileDate(true);
}

// Date and time as DOS has them
void BudAPIXtra::m_baFileAge(int nargs) {
	const Common::String path = popPath();
	uint32 age = 0;
	if (FileIOXtra::fileExists(path)) {
		const TimeDate date = getFileDate(path);
		age = (uint32)(date.tm_year - 80) << 25 | (date.tm_mon + 1) << 21 | date.tm_mday << 16 | date.tm_hour << 11 | date.tm_min << 5 | date.tm_sec / 2;
	}
	g_lingo->push((int)age);
}

BASTUB(m_baSetFileDate, "The dates of files are not changed", 0)

void BudAPIXtra::m_baFileSize(int nargs) {
	const Common::String path = popPath();
	const bool isFolder = !path.hasSuffix("\\") && FileIOXtra::folderExists(path);
	g_lingo->push(isFolder ? 0 : (int)FileIOXtra::getFileSize(path));
}

void BudAPIXtra::m_baFileSizeEx(int nargs) {
	const Common::String path = popPath();
	const bool isFolder = !path.hasSuffix("\\") && FileIOXtra::folderExists(path);
	g_lingo->push(isFolder ? 0.0 : (double)FileIOXtra::getFileSize(path));
}

// In 1000 bytes
void BudAPIXtra::m_baFolderSize(int nargs) {
	const bool recursive = g_lingo->pop().asInt();
	const Common::String pattern = popText();
	const Common::String folder = popPath();
	int64 size = 0;
	if (recursive) {
		for (auto &it : FileIOXtra::listAllFiles(folder, pattern))
			size += MAX<int64>(FileIOXtra::getFileSize(it), 0);
	} else {
		for (auto &it : FileIOXtra::listFiles(folder, pattern))
			size += MAX<int64>(FileIOXtra::getFileSize(FileIOXtra::addSeparator(folder) + it), 0);
	}

	g_lingo->push((int)(size / 1000));
}

// Files on CDs are read-only
void BudAPIXtra::m_baFileAttributes(int nargs) {
	const Common::String path = popPath();
	const bool isCD = FileIOXtra::getDriveType(path) == FileIOXtra::kDriveCDROM;
	g_lingo->push(Common::String(!FileIOXtra::fileExists(path) ? "" : isCD ? "r" : "a"));
}

void BudAPIXtra::m_baSetFileAttributes(int nargs) {
	const Common::String attributes = popText();
	const Common::String path = popPath();
	warning("STUB: BudAPIXtra::m_baSetFileAttributes: \"%s\" does not get \"%s\"", path.c_str(), attributes.c_str());
	g_lingo->push(FileIOXtra::fileExists(path) ? 1 : 0);
}

enum CopyResult {
	kCopied = 0,
	kCopyNoSource = 1,	// Or an unknown option
	kCopyFailed = 4,
	kCopyNoFolder = 5,
	kCopyExists = 6,
	kCopyNotNewer = 7,
	kCopyNoMatch = 8
};

// shortcut: dates of files are not known, so files of another size count as newer
static int copyFile(const Common::String &from, const Common::String &to, const Common::String &option) {
	const bool isNewer = option.equalsIgnoreCase("IfNewer") || option.equalsIgnoreCase("IfNewer+");
	const bool isNew = option.equalsIgnoreCase("IfNotExist");
	if (!FileIOXtra::fileExists(from) || (!isNewer && !isNew && !option.equalsIgnoreCase("Always") && !option.equalsIgnoreCase("Always+")))
		return kCopyNoSource;

	if (FileIOXtra::fileExists(to)) {
		if (isNew)
			return kCopyExists;
		if (isNewer && FileIOXtra::getFileSize(from) == FileIOXtra::getFileSize(to))
			return kCopyNotNewer;
	}

	const Common::String folder = FileIOXtra::getFolderOf(to);
	if (!FileIOXtra::folderExists(folder) && !FileIOXtra::createFolder(folder))
		return kCopyNoFolder;
	if (from.equalsIgnoreCase(to) || FileIOXtra::folderExists(to))
		return kCopyFailed;

	return FileIOXtra::copyFile(from, to) ? kCopied : kCopyFailed;
}

// Files which are not replaced do not stop it
static int copyFiles(const Common::String &from, const Common::String &to, const Common::String &pattern, const Common::String &option) {
	if (!FileIOXtra::folderExists(from))
		return kCopyNoSource;

	const Common::StringArray files = FileIOXtra::listFiles(from, pattern.empty() ? "*.*" : pattern);
	int result = files.empty() ? kCopyNoMatch : kCopied;
	for (auto &it : files) {
		const int copied = copyFile(FileIOXtra::addSeparator(from) + it, FileIOXtra::addSeparator(to) + it, option);
		if (copied)
			result = copied;
		if (copied && copied != kCopyExists && copied != kCopyNotNewer)
			break;
	}

	return result;
}

// Folders without files are only made if the movie wants it
static int copyTree(const Common::String &from, const Common::String &to, const Common::String &pattern, const Common::String &option, bool makeFolders) {
	if (!FileIOXtra::folderExists(from))
		return kCopyNoSource;
	if (makeFolders)
		FileIOXtra::createFolder(to);
	const Common::StringArray folders = FileIOXtra::listFolders(from);	// Before one is copied into it
	int result = copyFiles(from, to, pattern, option);
	if (result == kCopyNoMatch)
		result = kCopied;

	for (auto &it : folders) {
		const int copied = copyTree(FileIOXtra::addSeparator(from) + it, FileIOXtra::addSeparator(to) + it, pattern, option, makeFolders);
		if (copied)
			result = copied;
	}

	return result;
}

// The others show a window meanwhile, here it is always finished at once
static void copyOne(int extra) {
	g_lingo->dropStack(extra);
	const Common::String option = popText();
	const Common::String to = BudAPIXtra::popPath();
	g_lingo->push(copyFile(BudAPIXtra::popPath(), to, option));
}

static void copyFolder(int extra) {
	g_lingo->dropStack(extra);
	const Common::String option = popText();
	const Common::String pattern = popText();
	const Common::String to = BudAPIXtra::popPath();
	g_lingo->push(copyFiles(BudAPIXtra::popPath(), to, pattern, option));
}

static void copyFolders(int extra) {
	g_lingo->dropStack(extra);
	const bool makeFolders = g_lingo->pop().asInt();
	const Common::String option = popText();
	const Common::String pattern = popText();
	const Common::String to = BudAPIXtra::popPath();
	const Common::String from = BudAPIXtra::popPath();
	if (FileIOXtra::addSeparator(to).hasPrefixIgnoreCase(FileIOXtra::addSeparator(from))) {
		warning("BudAPIXtra: \"%s\" is not copied into itself", from.c_str());
		g_lingo->push(kCopyFailed);
		return;
	}

	g_lingo->push(copyTree(from, to, pattern, option, makeFolders));
}

void BudAPIXtra::m_baCopyFile(int nargs) {
	copyOne(0);
}

void BudAPIXtra::m_baCopyXFiles(int nargs) {
	copyFolder(0);
}

void BudAPIXtra::m_baXCopy(int nargs) {
	copyFolders(0);
}

void BudAPIXtra::m_baCopyFileProgress(int nargs) {
	copyOne(3);
}

void BudAPIXtra::m_baCopyXFilesProgress(int nargs) {
	copyFolder(3);
}

void BudAPIXtra::m_baXCopyProgress(int nargs) {
	copyFolders(3);
}

BASTUB(m_baMoveOnReboot, "Windows is not started again", 0)

void BudAPIXtra::m_baFileList(int nargs) {
	const Common::String pattern = popText();
	Common::StringArray files = FileIOXtra::listFiles(popPath(), pattern.empty() ? "*.*" : pattern);
	FileIOXtra::sortNames(files);
	g_lingo->push(makeList(files));
}

void BudAPIXtra::m_baFolderList(int nargs) {
	Common::StringArray folders = FileIOXtra::listFolders(popPath());
	FileIOXtra::sortNames(folders);
	g_lingo->push(makeList(folders));
}

static void pushNextFile() {
	g_lingo->push(state->nextFound < state->found.size() ? state->found[state->nextFound++] : Common::String());
}

// Also in the folders below it
void BudAPIXtra::m_baFindFirstFile(int nargs) {
	const Common::String pattern = popText();
	state->found = FileIOXtra::listAllFiles(popPath(), pattern.empty() ? "*.*" : pattern);
	state->nextFound = 0;
	pushNextFile();
}

void BudAPIXtra::m_baFindNextFile(int nargs) {
	pushNextFile();
}

void BudAPIXtra::m_baFindClose(int nargs) {
	state->found.clear();
	state->nextFound = 0;
	g_lingo->pushVoid();
}

// Operation, folder, name, filter, flags and instruction. The rest is how it looks.
static void selectFile(int extra) {
	g_lingo->dropStack(extra);
	const Common::String title = popText();
	g_lingo->pop();	// The flags

	const Common::String filter = popText();
	const Common::String name = popText();
	const Common::String folder = BudAPIXtra::popPath();
	const bool save = popText().equalsIgnoreCase("save");
	debugC(5, kDebugLingoExec, "BudAPIXtra: selects a file of \"%s\"", folder.c_str());
	g_lingo->push(FileIOXtra::selectFile(save, name, title, filter));
}

void BudAPIXtra::m_baGetFilename(int nargs) {
	selectFile(3);
}

void BudAPIXtra::m_baGetFilenameEx(int nargs) {
	selectFile(4);
}

BASTUB(m_baGetFolder, "There is no dialog for folders, as if the user cancelled it", Common::String())
BASTUB(m_baGetDisk, "There is no dialog for drives, as if the user cancelled it", Common::String())
BASTUB(m_baGetFiles, "There is no dialog for several files, as if the user cancelled it", newList())

void BudAPIXtra::m_baFileVersion(int nargs) {
	const Common::String version = FileIOXtra::getFileVersion(popPath());
	g_lingo->push(version.empty() ? Common::String("0") : version);
}

// The same again decrypts it. The key starts again every 2000 bytes.
void BudAPIXtra::m_baEncryptFile(int nargs) {
	const Common::Array<byte> key = makeKey(popText());
	const Common::String path = popPath();
	Common::Array<byte> data;
	bool done = FileIOXtra::readFile(path, data);
	if (done && !key.empty()) {
		for (uint i = 0; i < data.size(); i++)
			data[i] ^= key[i % 2000 % key.size()];
		done = FileIOXtra::writeFile(path, data);
	}

	g_lingo->push(done ? 1 : 0);
}

// The letter of the first drive from this one on
void BudAPIXtra::m_baFindDrive(int nargs) {
	const Common::String path = popText();
	const Common::String start = popText();
	Common::String result;
	for (char drive = start.empty() ? 'Z' + 1 : MAX<char>(toupper(start[0]), 'A'); drive <= 'Z' && result.empty(); drive++) {
		const Common::String root = Common::String::format("%c:\\", drive);
		if (FileIOXtra::getDriveType(root) != FileIOXtra::kDriveMissing && FileIOXtra::fileExists(root + path))
			result += drive;
	}

	g_lingo->push(result);
}

BASTUB(m_baOpenFile, "Other programs are not started", 31)	// No program for it
BASTUB(m_baOpenURL, "The browser is not started", 0)
BASTUB(m_baPrintFile, "There is no printer", 31)
BASTUB(m_baShell, "Other programs are not started", 31)

// Files have only one name, but have to exist
static void pushFullName() {
	const Common::String path = BudAPIXtra::popPath();
	g_lingo->push(FileIOXtra::fileExists(path) || FileIOXtra::folderExists(path) ? path : Common::String());
}

void BudAPIXtra::m_baShortFileName(int nargs) {
	pushFullName();
}

void BudAPIXtra::m_baLongFileName(int nargs) {
	pushFullName();
}

void BudAPIXtra::m_baTempFileName(int nargs) {
	const Common::String prefix = FileIOXtra::getSpecialFolder(FileIOXtra::kFolderTemp) + Common::String(popText().substr(0, 3));
	Common::String path;
	uint number = 0;
	do {
		path = prefix + Common::String::format("%04x.tmp", ++number);
	} while (FileIOXtra::fileExists(path));
	g_lingo->push(path);
}

BASTUB(m_baMakeShortcut, "Links are not written", 0)
BASTUB(m_baMakeShortcutEx, "Links are not written", 0)
BASTUB(m_baResolveShortcut, "Links are not read", Common::String())

///////////////////
// Windows
///////////////////
static const int kWindowID = 1;	// The only window is the stage

static bool popWindow() {
	return g_lingo->pop().asInt() == kWindowID;
}

void BudAPIXtra::m_baWindowInfo(int nargs) {
	const Common::String info = popText();
	const bool exists = popWindow();
	const Common::Rect screen = g_director->_wm->getScreenBounds();
	if (!exists)
		g_lingo->push(Common::String("Invalid"));
	else if (info.equalsIgnoreCase("title") || info.equalsIgnoreCase("name") || info.equalsIgnoreCase("caption") || info.equalsIgnoreCase("text"))
		g_lingo->push(g_director->getEXEName());
	else if (info.equalsIgnoreCase("app") || info.equalsIgnoreCase("filepath"))
		g_lingo->push(g_director->getCurrentAbsolutePath() + g_director->getEXEName());
	else if (info.equalsIgnoreCase("class"))
		g_lingo->push(Common::String("ImlWinCls"));
	else if (info.equalsIgnoreCase("state"))
		g_lingo->push(Common::String("normal"));
	else if (info.hasSuffixIgnoreCase("left") || info.hasSuffixIgnoreCase("top"))
		g_lingo->push(0);
	else if (info.hasSuffixIgnoreCase("width") || info.equalsIgnoreCase("right"))
		g_lingo->push(screen.width());
	else if (info.hasSuffixIgnoreCase("height") || info.equalsIgnoreCase("bottom"))
		g_lingo->push(screen.height());
	else
		g_lingo->push(Common::String("Invalid"));
}

void BudAPIXtra::m_baActiveWindow(int nargs) {
	g_lingo->push(kWindowID);
}

void BudAPIXtra::m_baWinHandle(int nargs) {
	g_lingo->push(kWindowID);
}

void BudAPIXtra::m_baStageHandle(int nargs) {
	g_lingo->push(kWindowID);
}

void BudAPIXtra::m_baWindowExists(int nargs) {
	g_lingo->push(popWindow() ? 1 : 0);
}

// It is always active, and the first one
void BudAPIXtra::m_baActivateWindow(int nargs) {
	g_lingo->push(popWindow() ? 1 : 0);
}

void BudAPIXtra::m_baWindowToFront(int nargs) {
	g_lingo->push(popWindow() ? 1 : 0);
}

void BudAPIXtra::m_baWindowDepth(int nargs) {
	g_lingo->push(popWindow() ? 1 : 0);
}

void BudAPIXtra::m_baWaitTillActive(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
}

void BudAPIXtra::m_baWaitForWindow(int nargs) {
	g_lingo->pop();
	const bool isActive = popText().equalsIgnoreCase("active");
	g_lingo->push(popWindow() && isActive ? 1 : 0);
}

BASTUB(m_baFindWindow, "There are no other windows", 0)
BASTUB(m_baGetWindow, "There are no other windows", 0)
BASTUB(m_baNextActiveWindow, "There are no other windows", 0)
BASTUB(m_baWindowList, "There are no other windows", newList())
BASTUB(m_baChildWindowList, "There are no other windows", newList())
BASTUB(m_baCloseWindow, "The window stays", 0)
BASTUB(m_baCloseApp, "The window stays", 0)
BASTUB(m_baSetWindowState, "The window is not changed", Datum())
BASTUB(m_baSetWindowTitle, "The window is not changed", Datum())
BASTUB(m_baMoveWindow, "The window is not changed", Datum())
BASTUB(m_baWindowToBack, "The window is not changed", 0)
BASTUB(m_baSetWindowDepth, "The window is not changed", Datum())
BASTUB(m_baSendMsg, "Windows get no messages", 0)
BASTUB(m_baAddSysItems, "The window is not changed", Datum())
BASTUB(m_baRemoveSysItems, "The window is not changed", Datum())
BASTUB(m_baClipWindow, "The window is not changed", Datum())
BASTUB(m_baSetParent, "The window is not changed", Datum())
BASTUB(m_baSendKeys, "The keys are not sent", 2)	// No window for them

void BudAPIXtra::m_baMouseClick(int nargs) {
	static const struct {
		const char *name;
		Common::EventType down, up;
	} buttons[] = {
		{ "left",	Common::EVENT_LBUTTONDOWN, Common::EVENT_LBUTTONUP },
		{ "right",	Common::EVENT_RBUTTONDOWN, Common::EVENT_RBUTTONUP },
		{ "middle",	Common::EVENT_MBUTTONDOWN, Common::EVENT_MBUTTONUP }
	};

	const Common::String type = popText();
	for (auto &it : buttons) {
		if (type.equalsIgnoreCase(it.name) || type.equalsIgnoreCase(Common::String(it.name) + " down"))
			injectMouse(it.down);
		if (type.equalsIgnoreCase(it.name) || type.equalsIgnoreCase(Common::String(it.name) + " up"))
			injectMouse(it.up);
	}

	g_lingo->pushVoid();
}

///////////////////
// Buddy API
///////////////////
BASTUB(m_baAbout, "There is no window about the Xtra", Datum())

// Everything is accepted, and the arguments are not shown
void BudAPIXtra::m_baRegister(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(1);
}

void BudAPIXtra::m_baSaveRegistration(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(1);
}

void BudAPIXtra::m_baGetRegistration(int nargs) {
	g_lingo->push(Common::String());
}

// All of them
void BudAPIXtra::m_baFunctions(int nargs) {
	g_lingo->push(ARRAYSIZE(xlibBuiltins) - 1);
}

BASTUB(m_baUsedFunctions, "The calls are not counted", newList())

///////////////////
// MacOS
///////////////////
BASTUB(m_baGestalt, "Nothing is known about MacOS", 0)
BASTUB(m_baGestaltExists, "Nothing is known about MacOS", 0)
BASTUB(m_baFileType, "The types of files are not known", Common::String())
BASTUB(m_baFileCreator, "The creators of files are not known", Common::String())
BASTUB(m_baSetFileInfo, "The types of files are not changed", 0)
BASTUB(m_baReturnUnixNames, "Paths stay as they are", Datum())
BASTUB(m_baMsgBoxButtons, "The buttons keep their names", Datum())

} // End of namespace Director
