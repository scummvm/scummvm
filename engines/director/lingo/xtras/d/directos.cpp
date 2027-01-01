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
#include "common/system.h"

#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/util.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/d/directos.h"
#include "director/lingo/xtras/f/fileio.h"

/**************************************************
 *
 * USED IN:
 * tokimemotypegs-demo-win
 *
 **************************************************/

/*
-- xtra DirectOS
--
-- DirectOS Xtra(TM) version 3.50
--
-- Developed by Tomer Berda, Omri Kalinsky and Arnon Ziklik, DirectXtras Inc.
-- Copyright 1997-2003.
--
new object me
--
-- General Functions
--
* dosRegister string serialNumber
* dosGetLastError
--
-- System Functions
--
* dosGetVersion
* dosSetSystemDate string NewDate
* dosSetSystemTime string NewTime
* dosGetSystemTimeZone
* dosSetSystemTimeZone integer NewTimeZone, integer ChangeTime
* dosIsSoundCardInstalled
* dosGetDisplay
* dosGetDisplayMode integer DisplayModeNumber
* dosSetDisplay integer Width, integer Height, integer Depth, integer RefreshRate, string Mode
* dosGetPrinter string Info
* dosExitSystem string Action
* dosGetProcessorSpeed
* dosGetVolume string SoundChannel
* dosSetVolume string SoundChannel, integer Volume
* dosRefreshDesktop
* dosEncryptText string Text, string Key
* dosDecryptText string Text, string Key
* dosLaunchApp string App, string State, integer Wait
* dosFindApp string FileType
* dosGetDrives
* dosGetDriveInfo string Drive, string Info
* dosEject string Drive
--
-- User Interface Functions
--
* dosSetCursorPos integer XPos, integer YPos
* dosMouseClick string Type
* dosKeyPress integer KeyCode, integer KeyState
* dosBlockInput integer State
* dosGetKeyState integer KeyCode
* dosGetDoubleClickTime
* dosMessageBox string Text, string Caption, string Buttons, string Icon, string DefaultButton
* dosGetWallpaper
* dosSetWallpaper string FileName, string DisplayMode
--
--
-- File and Folder Functions
--
* dosSelectFile string Op, string StartFolder, string FileName, any FileTypes, string Msg
* dosSelectFolder
* dosGetCurrentFolder
* dosSetCurrentFolder string PathName
* dosIsFileExist string FileName
* dosIsFolderExist string FolderName
* dosGetFileDate string FileName, string Info
* dosSetFileDate string FileName, string Info, string Date
* dosGetFileTime string FileName, string Info
* dosSetFileTime string FileName, string Info, string Time
* dosGetFileAttribute string FileName, string Attribute
* dosSetFileAttribute string FileName, string Attribute, integer State
* dosGetFileSize string FileName
* dosGetFileVersion string FileName
* dosMoveFile string SourceFile, string DestFile
* dosCopyFile string SourceFile, string DestFile
* dosDeleteFile string FileName
* dosTrashFile string FileName
* dosCreateFolder string PathName
* dosDeleteFolder string PathName
* dosMoveFolder string SourceFolder, string DestFolder
* dosCopyFolder string SourceFolder, string DestFolder
* dosGetSpecialFolder string Folder
* dosOpenFile string FileName, string State
* dosPrintFile string FileName
* dosEncryptFile string FileName, string EncryptedFileName, string Key
* dosDecryptFile string FileName, string DecryptedFileName, string Key
* dosGetTempFileName
* dosGetFilesInFolder string PathName
* dosGetFoldersInFolder string PathName
* dosSearchFiles string PathName
* dosCreateLink string LinkAt, string LinkTo, string Args, string Folder, string IconLocation, integer HotKey, string State
* dosResolveLink string FileName
* dosReadINI string FileName, string SectionName, string KeyName
* dosWriteINI string FileName, string SectionName, string KeyName, string DataString
* dosDeleteINI string FileName, string SectionName, string KeyName
* dosListSectionsINI string FileName
* dosListKeysINI string FileName, string SectionName
--
-- Windowing Functions
--
* dosGetTopWindowIDs
* dosGetAppWindowID
* dosGetWindowName integer WindowID
* dosGetFrontWindowID
* dosSetFrontWindow integer WindowID
* dosIsWindowExist integer WindowID
* dosCloseWindow integer WindowID
* dosGetWindowState integer WindowID, string State
* dosSetWindowState integer WindowID, string State
* dosGetWindowClassName integer WindowID
--
-- Windowing Functions for Windows Only
--
* dosGetChildWindowIDs integer WindowID
* dosGetParentWindowID integer WindowID
* dosSetWindowName integer WindowID, string NewName
* dosGetWindowRect integer WindowID
* dosSetWindowRect integer WindowID, integer Left, integer Top, integer Right, integer Bottom
* dosSetWindowZOrderPos integer WindowID, integer InsertAfterWindowID
* dosDisableWindowInput integer WindowID, integer State
* dosIsWindowInputDisabled integer WindowID
--
-- Windows Only Functions
--
* dosReadReg string key, string SubKey, string ValueName
* dosWriteReg string key, string SubKey, string ValueName, any Value
* dosDeleteReg string key, string SubKey, string ValueName
* dosKeyListReg string key, string SubKey
* dosValueListReg string key, string SubKey
* dosSetPattern any Pattern
* dosGetScreenSaver
* dosSetScreenSaver string FileName
* dosGetScreenSaverTimeOut
* dosSetScreenSaverTimeOut integer Seconds
* dosGetScreenSaverActive
* dosSetScreenSaverActive integer Active
* dosClipCursor integer Left, integer Top, integer Right, integer Bottom
* dosReleaseCursor
* dosDisableSystemKeys integer State
* dosSetPrinter string Info, any Setting
* dosGetCommandLine
* dosGetShortFileName string FileName
* dosGetLongFileName string FileName
* dosWinHelp string FileName, string Command, string Info
* dosGetEnvironmentVariable string EnvVarName, string Scope
* dosSetEnvironmentVariable string EnvVarName, string Scope, any Values
--
-- MacOS Only Functions
--
* dosGetFileType string FileName
* dosSetFileType string FileName, string FileType
* dosGetFileCreator string FileName
* dosSetFileCreator string FileName, string FileCreator
* dosGetGestaltValue string Selector, integer SubInfo
 */

namespace Director {

const char *DirectOSXtra::xlibName = "DirectOS";
const XlibFileDesc DirectOSXtra::fileNames[] = {
	{ "directos",   nullptr },
	{ nullptr,        nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				DirectOSXtra::m_new,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "dosRegister", DirectOSXtra::m_dosRegister, 1, 1, 500, HBLTIN },
	{ "dosGetLastError", DirectOSXtra::m_dosGetLastError, 0, 0, 500, HBLTIN },
	{ "dosGetVersion", DirectOSXtra::m_dosGetVersion, 0, 0, 500, HBLTIN },
	{ "dosSetSystemDate", DirectOSXtra::m_dosSetSystemDate, 1, 1, 500, HBLTIN },
	{ "dosSetSystemTime", DirectOSXtra::m_dosSetSystemTime, 1, 1, 500, HBLTIN },
	{ "dosGetSystemTimeZone", DirectOSXtra::m_dosGetSystemTimeZone, 0, 0, 500, HBLTIN },
	{ "dosSetSystemTimeZone", DirectOSXtra::m_dosSetSystemTimeZone, 2, 2, 500, HBLTIN },
	{ "dosIsSoundCardInstalled", DirectOSXtra::m_dosIsSoundCardInstalled, 0, 0, 500, HBLTIN },
	{ "dosGetDisplay", DirectOSXtra::m_dosGetDisplay, 0, 0, 500, HBLTIN },
	{ "dosGetDisplayMode", DirectOSXtra::m_dosGetDisplayMode, 1, 1, 500, HBLTIN },
	{ "dosSetDisplay", DirectOSXtra::m_dosSetDisplay, 5, 5, 500, HBLTIN },
	{ "dosGetPrinter", DirectOSXtra::m_dosGetPrinter, 1, 1, 500, HBLTIN },
	{ "dosExitSystem", DirectOSXtra::m_dosExitSystem, 1, 1, 500, HBLTIN },
	{ "dosGetProcessorSpeed", DirectOSXtra::m_dosGetProcessorSpeed, 0, 0, 500, HBLTIN },
	{ "dosGetVolume", DirectOSXtra::m_dosGetVolume, 1, 1, 500, HBLTIN },
	{ "dosSetVolume", DirectOSXtra::m_dosSetVolume, 2, 2, 500, HBLTIN },
	{ "dosRefreshDesktop", DirectOSXtra::m_dosRefreshDesktop, 0, 0, 500, HBLTIN },
	{ "dosEncryptText", DirectOSXtra::m_dosEncryptText, 2, 2, 500, HBLTIN },
	{ "dosDecryptText", DirectOSXtra::m_dosDecryptText, 2, 2, 500, HBLTIN },
	{ "dosLaunchApp", DirectOSXtra::m_dosLaunchApp, 3, 3, 500, HBLTIN },
	{ "dosFindApp", DirectOSXtra::m_dosFindApp, 1, 1, 500, HBLTIN },
	{ "dosGetDrives", DirectOSXtra::m_dosGetDrives, 0, 0, 500, HBLTIN },
	{ "dosGetDriveInfo", DirectOSXtra::m_dosGetDriveInfo, 2, 2, 500, HBLTIN },
	{ "dosEject", DirectOSXtra::m_dosEject, 1, 1, 500, HBLTIN },
	{ "dosSetCursorPos", DirectOSXtra::m_dosSetCursorPos, 2, 2, 500, HBLTIN },
	{ "dosMouseClick", DirectOSXtra::m_dosMouseClick, 1, 1, 500, HBLTIN },
	{ "dosKeyPress", DirectOSXtra::m_dosKeyPress, 2, 2, 500, HBLTIN },
	{ "dosBlockInput", DirectOSXtra::m_dosBlockInput, 1, 1, 500, HBLTIN },
	{ "dosGetKeyState", DirectOSXtra::m_dosGetKeyState, 1, 1, 500, HBLTIN },
	{ "dosGetDoubleClickTime", DirectOSXtra::m_dosGetDoubleClickTime, 0, 0, 500, HBLTIN },
	{ "dosMessageBox", DirectOSXtra::m_dosMessageBox, 5, 5, 500, HBLTIN },
	{ "dosGetWallpaper", DirectOSXtra::m_dosGetWallpaper, 0, 0, 500, HBLTIN },
	{ "dosSetWallpaper", DirectOSXtra::m_dosSetWallpaper, 2, 2, 500, HBLTIN },
	{ "dosSelectFile", DirectOSXtra::m_dosSelectFile, 5, 5, 500, HBLTIN },
	{ "dosSelectFolder", DirectOSXtra::m_dosSelectFolder, 0, 0, 500, HBLTIN },
	{ "dosGetCurrentFolder", DirectOSXtra::m_dosGetCurrentFolder, 0, 0, 500, HBLTIN },
	{ "dosSetCurrentFolder", DirectOSXtra::m_dosSetCurrentFolder, 1, 1, 500, HBLTIN },
	{ "dosIsFileExist", DirectOSXtra::m_dosIsFileExist, 1, 1, 500, HBLTIN },
	{ "dosIsFolderExist", DirectOSXtra::m_dosIsFolderExist, 1, 1, 500, HBLTIN },
	{ "dosGetFileDate", DirectOSXtra::m_dosGetFileDate, 2, 2, 500, HBLTIN },
	{ "dosSetFileDate", DirectOSXtra::m_dosSetFileDate, 3, 3, 500, HBLTIN },
	{ "dosGetFileTime", DirectOSXtra::m_dosGetFileTime, 2, 2, 500, HBLTIN },
	{ "dosSetFileTime", DirectOSXtra::m_dosSetFileTime, 3, 3, 500, HBLTIN },
	{ "dosGetFileAttribute", DirectOSXtra::m_dosGetFileAttribute, 2, 2, 500, HBLTIN },
	{ "dosSetFileAttribute", DirectOSXtra::m_dosSetFileAttribute, 3, 3, 500, HBLTIN },
	{ "dosGetFileSize", DirectOSXtra::m_dosGetFileSize, 1, 1, 500, HBLTIN },
	{ "dosGetFileVersion", DirectOSXtra::m_dosGetFileVersion, 1, 1, 500, HBLTIN },
	{ "dosMoveFile", DirectOSXtra::m_dosMoveFile, 2, 2, 500, HBLTIN },
	{ "dosCopyFile", DirectOSXtra::m_dosCopyFile, 2, 2, 500, HBLTIN },
	{ "dosDeleteFile", DirectOSXtra::m_dosDeleteFile, 1, 1, 500, HBLTIN },
	{ "dosTrashFile", DirectOSXtra::m_dosTrashFile, 1, 1, 500, HBLTIN },
	{ "dosCreateFolder", DirectOSXtra::m_dosCreateFolder, 1, 1, 500, HBLTIN },
	{ "dosDeleteFolder", DirectOSXtra::m_dosDeleteFolder, 1, 1, 500, HBLTIN },
	{ "dosMoveFolder", DirectOSXtra::m_dosMoveFolder, 2, 2, 500, HBLTIN },
	{ "dosCopyFolder", DirectOSXtra::m_dosCopyFolder, 2, 2, 500, HBLTIN },
	{ "dosGetSpecialFolder", DirectOSXtra::m_dosGetSpecialFolder, 1, 1, 500, HBLTIN },
	{ "dosOpenFile", DirectOSXtra::m_dosOpenFile, 2, 2, 500, HBLTIN },
	{ "dosPrintFile", DirectOSXtra::m_dosPrintFile, 1, 1, 500, HBLTIN },
	{ "dosEncryptFile", DirectOSXtra::m_dosEncryptFile, 3, 3, 500, HBLTIN },
	{ "dosDecryptFile", DirectOSXtra::m_dosDecryptFile, 3, 3, 500, HBLTIN },
	{ "dosGetTempFileName", DirectOSXtra::m_dosGetTempFileName, 0, 0, 500, HBLTIN },
	{ "dosGetFilesInFolder", DirectOSXtra::m_dosGetFilesInFolder, 1, 1, 500, HBLTIN },
	{ "dosGetFoldersInFolder", DirectOSXtra::m_dosGetFoldersInFolder, 1, 1, 500, HBLTIN },
	{ "dosSearchFiles", DirectOSXtra::m_dosSearchFiles, 1, 1, 500, HBLTIN },
	{ "dosCreateLink", DirectOSXtra::m_dosCreateLink, 7, 7, 500, HBLTIN },
	{ "dosResolveLink", DirectOSXtra::m_dosResolveLink, 1, 1, 500, HBLTIN },
	{ "dosReadINI", DirectOSXtra::m_dosReadINI, 3, 3, 500, HBLTIN },
	{ "dosWriteINI", DirectOSXtra::m_dosWriteINI, 4, 4, 500, HBLTIN },
	{ "dosDeleteINI", DirectOSXtra::m_dosDeleteINI, 3, 3, 500, HBLTIN },
	{ "dosListSectionsINI", DirectOSXtra::m_dosListSectionsINI, 1, 1, 500, HBLTIN },
	{ "dosListKeysINI", DirectOSXtra::m_dosListKeysINI, 2, 2, 500, HBLTIN },
	{ "dosGetTopWindowIDs", DirectOSXtra::m_dosGetTopWindowIDs, 0, 0, 500, HBLTIN },
	{ "dosGetAppWindowID", DirectOSXtra::m_dosGetAppWindowID, 0, 0, 500, HBLTIN },
	{ "dosGetWindowName", DirectOSXtra::m_dosGetWindowName, 1, 1, 500, HBLTIN },
	{ "dosGetFrontWindowID", DirectOSXtra::m_dosGetFrontWindowID, 0, 0, 500, HBLTIN },
	{ "dosSetFrontWindow", DirectOSXtra::m_dosSetFrontWindow, 1, 1, 500, HBLTIN },
	{ "dosIsWindowExist", DirectOSXtra::m_dosIsWindowExist, 1, 1, 500, HBLTIN },
	{ "dosCloseWindow", DirectOSXtra::m_dosCloseWindow, 1, 1, 500, HBLTIN },
	{ "dosGetWindowState", DirectOSXtra::m_dosGetWindowState, 2, 2, 500, HBLTIN },
	{ "dosSetWindowState", DirectOSXtra::m_dosSetWindowState, 2, 2, 500, HBLTIN },
	{ "dosGetWindowClassName", DirectOSXtra::m_dosGetWindowClassName, 1, 1, 500, HBLTIN },
	{ "dosGetChildWindowIDs", DirectOSXtra::m_dosGetChildWindowIDs, 1, 1, 500, HBLTIN },
	{ "dosGetParentWindowID", DirectOSXtra::m_dosGetParentWindowID, 1, 1, 500, HBLTIN },
	{ "dosSetWindowName", DirectOSXtra::m_dosSetWindowName, 2, 2, 500, HBLTIN },
	{ "dosGetWindowRect", DirectOSXtra::m_dosGetWindowRect, 1, 1, 500, HBLTIN },
	{ "dosSetWindowRect", DirectOSXtra::m_dosSetWindowRect, 5, 5, 500, HBLTIN },
	{ "dosSetWindowZOrderPos", DirectOSXtra::m_dosSetWindowZOrderPos, 2, 2, 500, HBLTIN },
	{ "dosDisableWindowInput", DirectOSXtra::m_dosDisableWindowInput, 2, 2, 500, HBLTIN },
	{ "dosIsWindowInputDisabled", DirectOSXtra::m_dosIsWindowInputDisabled, 1, 1, 500, HBLTIN },
	{ "dosReadReg", DirectOSXtra::m_dosReadReg, 3, 3, 500, HBLTIN },
	{ "dosWriteReg", DirectOSXtra::m_dosWriteReg, 4, 4, 500, HBLTIN },
	{ "dosDeleteReg", DirectOSXtra::m_dosDeleteReg, 3, 3, 500, HBLTIN },
	{ "dosKeyListReg", DirectOSXtra::m_dosKeyListReg, 2, 2, 500, HBLTIN },
	{ "dosValueListReg", DirectOSXtra::m_dosValueListReg, 2, 2, 500, HBLTIN },
	{ "dosSetPattern", DirectOSXtra::m_dosSetPattern, 1, 1, 500, HBLTIN },
	{ "dosGetScreenSaver", DirectOSXtra::m_dosGetScreenSaver, 0, 0, 500, HBLTIN },
	{ "dosSetScreenSaver", DirectOSXtra::m_dosSetScreenSaver, 1, 1, 500, HBLTIN },
	{ "dosGetScreenSaverTimeOut", DirectOSXtra::m_dosGetScreenSaverTimeOut, 0, 0, 500, HBLTIN },
	{ "dosSetScreenSaverTimeOut", DirectOSXtra::m_dosSetScreenSaverTimeOut, 1, 1, 500, HBLTIN },
	{ "dosGetScreenSaverActive", DirectOSXtra::m_dosGetScreenSaverActive, 0, 0, 500, HBLTIN },
	{ "dosSetScreenSaverActive", DirectOSXtra::m_dosSetScreenSaverActive, 1, 1, 500, HBLTIN },
	{ "dosClipCursor", DirectOSXtra::m_dosClipCursor, 4, 4, 500, HBLTIN },
	{ "dosReleaseCursor", DirectOSXtra::m_dosReleaseCursor, 0, 0, 500, HBLTIN },
	{ "dosDisableSystemKeys", DirectOSXtra::m_dosDisableSystemKeys, 1, 1, 500, HBLTIN },
	{ "dosSetPrinter", DirectOSXtra::m_dosSetPrinter, 2, 2, 500, HBLTIN },
	{ "dosGetCommandLine", DirectOSXtra::m_dosGetCommandLine, 0, 0, 500, HBLTIN },
	{ "dosGetShortFileName", DirectOSXtra::m_dosGetShortFileName, 1, 1, 500, HBLTIN },
	{ "dosGetLongFileName", DirectOSXtra::m_dosGetLongFileName, 1, 1, 500, HBLTIN },
	{ "dosWinHelp", DirectOSXtra::m_dosWinHelp, 3, 3, 500, HBLTIN },
	{ "dosGetEnvironmentVariable", DirectOSXtra::m_dosGetEnvironmentVariable, 2, 2, 500, HBLTIN },
	{ "dosSetEnvironmentVariable", DirectOSXtra::m_dosSetEnvironmentVariable, 3, 3, 500, HBLTIN },
	{ "dosGetFileType", DirectOSXtra::m_dosGetFileType, 1, 1, 500, HBLTIN },
	{ "dosSetFileType", DirectOSXtra::m_dosSetFileType, 2, 2, 500, HBLTIN },
	{ "dosGetFileCreator", DirectOSXtra::m_dosGetFileCreator, 1, 1, 500, HBLTIN },
	{ "dosSetFileCreator", DirectOSXtra::m_dosSetFileCreator, 2, 2, 500, HBLTIN },
	{ "dosGetGestaltValue", DirectOSXtra::m_dosGetGestaltValue, 2, 2, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

enum {
	kNoError			= 0,
	kBadArgument1		= 10001,
	kBadArgument2		= 10002,
	kBadArgument3		= 10003,
	kBadArgument4		= 10004,
	kBadArgument5		= 10005,
	kBadMonth			= 10007,
	kBadDay				= 10008,
	kBadHour			= 10010,
	kBadMinute			= 10011,
	kBadSecond			= 10012,
	kBadDrive			= 10013,
	kIsFolder			= 10014,
	kIsNoFolder			= 10015,
	kFileNotFound		= 10016,
	kBadDisplay			= 10018,
	kAccessDenied		= 10020,
	kFolderExists		= 10021,
	kUnsupported		= 10022,
	kNoAssociation		= 10023,
	kINISyntax			= 10024,
	kNoSection			= 10025,
	kNoKey				= 10026,
	kNoPrinter			= 10027,
	kBadWindow			= 10029,
	kFolderNotFound		= 10031,
	kCreateFailed		= 10032,
	kTargetInside		= 10034,
	kNoVariable			= 10038,
	kNoDisplayMode		= 10040,
	kCancelled			= 10048,
	kEjectFailed		= 10050,
	kNoRegistryEntry	= 11000,
	kININotOpened		= 14000
};

static const char *const driveInfos[] = { "TYPE", "NAME", "SIZE", "FREE SPACE", "SERIAL NUMBER", nullptr };
static const char *const fileDates[] = { "CREATED", "MODIFIED", "LAST ACCESSED", nullptr };
static const char *const fileAttributes[] = { "READ ONLY", "HIDDEN", "ARCHIVE", "SYSTEM", "TEMP", nullptr };
static const char *const printerInfos[] = { "AVAILABLE PRINTERS", "DEFAULT PRINTER", "ORIENTATION", "PAPER SIZE", "PAPER TYPE",
	"COPIES", "RESOLUTION", nullptr };
static const char *const variableScopes[] = { "LOCAL", "SYSTEM", nullptr };
static const char *const volumeChannels[] = {
	"Master Out Volume", "Master Out Mute", "Wave Out Volume", "Wave Out Mute", "Synthesizer Out Volume", "Synthesizer Out Mute",
	"PhoneLine Out Volume", "PhoneLine Out Mute", "PhoneLine In Volume", "Aux Out Volume", "Aux Out Mute", "Aux In Volume",
	"TV Out Volume", "TV Out Mute", "TV In Volume", "Microphone Out Volume", "Microphone Out Mute", "Microphone In Volume",
	"Line Out Volume", "Line Out Mute", "Line In Volume", "CD Out Volume", "CD Out Mute", "CD In Volume",
	"Master In Volume", "Wave In Volume", "Synthesizer In Volume", nullptr
};

// Lasts until the Xtra is opened again, as its functions stay after it is closed
struct DirectOSState {
	int lastError = kNoError;
	int volumes[ARRAYSIZE(volumeChannels) - 1];
	Common::String currentFolder;
	Common::HashMap<Common::String, Common::StringArray, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> variables;

	DirectOSState() {
		for (uint i = 0; i < ARRAYSIZE(volumes); i++)
			volumes[i] = Common::String(volumeChannels[i]).hasSuffix("Mute") ? 0 : 65535;
	}
};
static DirectOSState *state = nullptr;

static void pushValue(int error, const Datum &value) {
	state->lastError = error;
	g_lingo->push(value);
}

// Functions which do something tell if it worked
static void pushResult(int error) {
	pushValue(error, error ? 0 : 1);
}

static void pushNames(int error, const Common::StringArray &names) {
	Datum list = newList();
	for (auto &it : names)
		list.u.farr->arr.push_back(it);
	pushValue(error, list);
}

// From 1, or 0 for other names. The case does not matter.
static int getIndex(const Common::String &name, const char *const *names) {
	for (int i = 0; names[i]; i++)
		if (name.equalsIgnoreCase(names[i]))
			return i + 1;
	return 0;
}

static Common::String toPlatform(const Datum &text) {
	return text.asString().decode().encode(g_director->getPlatformEncoding());
}

static Common::String getFullPath(const Datum &path) {
	const Common::String name = path.asString();
	return name.empty() || state->currentFolder.empty() || name.contains(':') ? name : state->currentFolder + name;
}

static int checkFile(const Common::String &path) {
	return FileIOXtra::fileExists(path) ? kNoError : FileIOXtra::folderExists(path) ? kIsFolder : kFileNotFound;
}

// Always the same answer
#define DOSSTUB(name, description, error, value) \
	void DirectOSXtra::name(int nargs) { \
		g_lingo->printSTUBWithArglist("DirectOSXtra::" #name, nargs); \
		warning("STUB: DirectOSXtra::" #name ": " description); \
		g_lingo->dropStack(nargs); \
		pushValue(error, value); \
	}

#define DOSUNSUPPORTED(name, value) \
	void DirectOSXtra::name(int nargs) { \
		g_lingo->dropStack(nargs); \
		pushValue(kUnsupported, value); \
	}

DirectOSXtraObject::DirectOSXtraObject(ObjectType ObjectType) : Object<DirectOSXtraObject>("DirectOS") {
	_objType = ObjectType;
}

bool DirectOSXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DirectOSXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DirectOSXtra::xlibName);
	warning("DirectOSXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DirectOSXtra::open(ObjectType type, const Common::Path &path) {
	delete state;
	state = new DirectOSState();
	DirectOSXtraObject::initMethods(xlibMethods);
	DirectOSXtraObject *xobj = new DirectOSXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DirectOSXtra::close(ObjectType type) {
	DirectOSXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DirectOSXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Accepts everything, there is no difference
void DirectOSXtra::m_dosRegister(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void DirectOSXtra::m_dosGetLastError(int nargs) {
	g_lingo->push(state->lastError);
}

void DirectOSXtra::m_dosGetVersion(int nargs) {
	pushValue(kNoError, Common::String("Windows 98, version 4.10"));
}

// Reads three numbers which are not negative
static bool readNumbers(const Common::String &text, char separator, int *numbers) {
	const char *s = text.c_str();
	for (int i = 0; i < 3; i++) {
		if (!Common::isDigit(*s))
			return false;

		numbers[i] = 0;
		for (; Common::isDigit(*s); s++)
			numbers[i] = MIN(numbers[i] * 10 + *s - '0', 99999);
		if (*s != (i < 2 ? separator : '\0'))
			return false;

		s++;
	}

	return true;
}

static int checkDate(const int *date) {
	return date[0] < 1 || date[0] > 12 ? kBadMonth : date[1] < 1 || date[1] > 31 ? kBadDay : kNoError;
}

static int checkTime(const int *time) {
	return time[0] > 23 ? kBadHour : time[1] > 59 ? kBadMinute : time[2] > 59 ? kBadSecond : kNoError;
}

// "month/day/year"
void DirectOSXtra::m_dosSetSystemDate(int nargs) {
	int date[3];
	const Common::String text = g_lingo->pop().asString();
	warning("STUB: DirectOSXtra::m_dosSetSystemDate(\"%s\"): The date of the computer is not changed", text.c_str());
	pushResult(readNumbers(text, '/', date) ? checkDate(date) : kBadArgument1);
}

// "hour:minute:second"
void DirectOSXtra::m_dosSetSystemTime(int nargs) {
	int time[3];
	const Common::String text = g_lingo->pop().asString();
	warning("STUB: DirectOSXtra::m_dosSetSystemTime(\"%s\"): The time of the computer is not changed", text.c_str());
	pushResult(readNumbers(text, ':', time) ? checkTime(time) : kBadArgument1);
}

// Hours * 100 from GMT
DOSSTUB(m_dosGetSystemTimeZone, "The time zone is not known", kNoError, 0)
DOSSTUB(m_dosSetSystemTimeZone, "The time zone of the computer is not changed", kNoError, 1)

void DirectOSXtra::m_dosIsSoundCardInstalled(int nargs) {
	pushValue(kNoError, 1);
}

static Datum makeDisplay(int width, int height, int depth) {
	Datum list = newList();
	list.u.farr->arr.push_back(width);
	list.u.farr->arr.push_back(height);
	list.u.farr->arr.push_back(depth);
	list.u.farr->arr.push_back(60);
	return list;
}

void DirectOSXtra::m_dosGetDisplay(int nargs) {
	const Common::Rect screen = g_director->_wm->getScreenBounds();
	pushValue(kNoError, makeDisplay(screen.width(), screen.height(), g_director->_colorDepth));
}

void DirectOSXtra::m_dosGetDisplayMode(int nargs) {
	int width = 0, height = 0, depth = 0;
	const int number = g_lingo->pop().asInt();
	const bool found = number > 0 && getDisplayMode(number - 1, width, height, depth);
	pushValue(found ? kNoError : kNoDisplayMode, found ? makeDisplay(width, height, depth) : newList());
}

void DirectOSXtra::m_dosSetDisplay(int nargs) {
	const Common::String how = g_lingo->pop().asString();
	g_lingo->pop();	// The refresh rate
	const int depth = g_lingo->pop().asInt();
	const int height = g_lingo->pop().asInt();
	const int width = g_lingo->pop().asInt();
	int error = kBadDisplay;
	int modeWidth, modeHeight, modeDepth;
	for (uint i = 0; getDisplayMode(i, modeWidth, modeHeight, modeDepth); i++)
		if (width == modeWidth && height == modeHeight && depth == modeDepth)
			error = kNoError;
	if (!how.equalsIgnoreCase("TEST"))
		warning("STUB: DirectOSXtra::m_dosSetDisplay(%d, %d, %d): The screen stays as it is", width, height, depth);
	pushResult(error);
}

void DirectOSXtra::m_dosGetPrinter(int nargs) {
	const Common::String info = g_lingo->pop().asString();
	debugC(5, kDebugLingoExec, "DirectOSXtra::m_dosGetPrinter(\"%s\"): There is no printer", info.c_str());
	if (info.equalsIgnoreCase("AVAILABLE PRINTERS"))
		pushValue(kNoPrinter, newList());
	else if (info.equalsIgnoreCase("COPIES"))
		pushValue(kNoPrinter, 0);
	else
		pushValue(getIndex(info, printerInfos) ? kNoPrinter : kBadArgument1, Common::String());
}

DOSSTUB(m_dosExitSystem, "The computer is not switched off", kAccessDenied, 0)

void DirectOSXtra::m_dosGetProcessorSpeed(int nargs) {
	pushValue(kNoError, 1000);
}

void DirectOSXtra::m_dosGetVolume(int nargs) {
	const int channel = getIndex(g_lingo->pop().asString(), volumeChannels);
	pushValue(channel ? kNoError : kBadArgument1, channel ? state->volumes[channel - 1] : 0);
}

void DirectOSXtra::m_dosSetVolume(int nargs) {
	const int volume = g_lingo->pop().asInt();
	const Common::String name = g_lingo->pop().asString();
	const int channel = getIndex(name, volumeChannels);
	warning("STUB: DirectOSXtra::m_dosSetVolume(\"%s\", %d): The volume of the computer is not changed", name.c_str(), volume);
	if (channel)
		state->volumes[channel - 1] = volume;
	pushResult(channel ? kNoError : kBadArgument1);
}

void DirectOSXtra::m_dosRefreshDesktop(int nargs) {
	pushResult(kNoError);
}

// A byte of the text never becomes 0
// shortcut: results are kept as text of the platform, bytes which are no characters there get lost
static void cipherText(bool encrypt) {
	const Common::String key = toPlatform(g_lingo->pop());
	Common::String text = toPlatform(g_lingo->pop());
	for (uint i = 0; i < text.size() && !key.empty(); i++) {
		const int k = (byte)key[key.size() - 1 - i % key.size()];
		const int c = (byte)text[i];
		text.setChar((encrypt ? (c + k + 49) % 255 : (c - k - 51 + 510) % 255) + 1, i);
	}

	pushValue(kNoError, decodePlatformEncoding(text));
}

void DirectOSXtra::m_dosEncryptText(int nargs) {
	cipherText(true);
}

void DirectOSXtra::m_dosDecryptText(int nargs) {
	cipherText(false);
}

DOSSTUB(m_dosLaunchApp, "Other programs are not started", kFileNotFound, 0)
DOSSTUB(m_dosFindApp, "There are no other programs", kNoAssociation, Common::String())

void DirectOSXtra::m_dosGetDrives(int nargs) {
	Datum list = newList();
	for (char letter = 'A'; letter <= 'Z'; letter++) {
		const Common::String drive = Common::String(letter) + ":";
		if (FileIOXtra::getDriveType(drive) != FileIOXtra::kDriveMissing)
			list.u.farr->arr.push_back(drive);
	}
	pushValue(kNoError, list);
}

void DirectOSXtra::m_dosGetDriveInfo(int nargs) {
	const Common::String info = g_lingo->pop().asString();
	const FileIOXtra::DriveType type = FileIOXtra::getDriveType(g_lingo->pop().asString());
	const bool isCD = type == FileIOXtra::kDriveCDROM;
	const int number = getIndex(info, driveInfos);
	if (!number)
		pushValue(kBadArgument2, Common::String());
	else if (type == FileIOXtra::kDriveMissing)
		pushValue(kBadDrive, Common::String());
	else if (number == 1)
		pushValue(kNoError, Common::String(isCD ? "CD ROM" : "Fixed"));
	else if (number == 3 || number == 4)
		pushValue(kNoError, FileIOXtra::getDriveSize(type, number == 4));
	else {
		warning("STUB: DirectOSXtra::m_dosGetDriveInfo: The %s of a drive is not known", info.c_str());
		pushValue(kNoError, Common::String());
	}
}

void DirectOSXtra::m_dosEject(int nargs) {
	const FileIOXtra::DriveType type = FileIOXtra::getDriveType(g_lingo->pop().asString());
	warning("STUB: DirectOSXtra::m_dosEject: CDs stay in their drive");
	pushResult(type == FileIOXtra::kDriveMissing ? kBadDrive : type == FileIOXtra::kDriveCDROM ? kNoError : kEjectFailed);
}

void DirectOSXtra::m_dosSetCursorPos(int nargs) {
	const int y = g_lingo->pop().asInt();
	const int x = g_lingo->pop().asInt();
	g_system->warpMouse(x, y);
	pushResult(kNoError);
}

void DirectOSXtra::m_dosMouseClick(int nargs) {
	static const Common::EventType events[] = { Common::EVENT_LBUTTONUP, Common::EVENT_LBUTTONDOWN, Common::EVENT_RBUTTONUP,
		Common::EVENT_RBUTTONDOWN, Common::EVENT_MBUTTONUP, Common::EVENT_MBUTTONDOWN, Common::EVENT_MOUSEMOVE };
	static const char *const names[] = { "LEFT UP", "LEFT DOWN", "RIGHT UP", "RIGHT DOWN", "MIDDLE UP", "MIDDLE DOWN", "MOVE", nullptr };
	const int number = getIndex(g_lingo->pop().asString(), names);
	if (number)
		injectMouse(events[number - 1]);
	pushResult(number ? kNoError : kBadArgument1);
}

// The state has a bit for a pressed key, and others for keys which are held with it
void DirectOSXtra::m_dosKeyPress(int nargs) {
	static const int others[] = { 0x11, 0x12, 0x10, 0x14, 0x5B };
	const int flags = g_lingo->pop().asInt();
	const int key = g_lingo->pop().asInt();
	if (flags & 1) {
		for (uint i = 0; i < ARRAYSIZE(others); i++)
			if (flags & (2 << i))
				injectWindowsKey(others[i], true);

		injectWindowsKey(key, true);
		for (uint i = 0; i < ARRAYSIZE(others); i++)
			if (flags & (2 << i))
				injectWindowsKey(others[i], false);
	} else {
		injectWindowsKey(key, false);
	}

	pushResult(kNoError);
}

DOSSTUB(m_dosBlockInput, "Mouse and keys always work", kNoError, 1)

void DirectOSXtra::m_dosGetKeyState(int nargs) {
	const int key = g_lingo->pop().asInt();
	if (key == 0x14)	// Caps lock
		pushValue(kNoError, g_system->getEventManager()->getModifierState() & Common::KBD_CAPS ? 1 : 0);
	else
		pushValue(kNoError, isWindowsKeyDown(key) ? 1 : 0);
}

void DirectOSXtra::m_dosGetDoubleClickTime(int nargs) {
	pushValue(kNoError, 500);
}

void DirectOSXtra::m_dosMessageBox(int nargs) {
	static const char *const icons[] = { "warning", "note", "question", "stop", nullptr };
	static const char *const sets[] = { "abort retry ignore", "ok", "ok cancel", "retry cancel", "yes no", "yes no cancel", nullptr };
	static const char *const names[][4] = { { "Abort", "Retry", "Ignore", nullptr }, { "Ok", nullptr }, { "Ok", "Cancel", nullptr },
		{ "Retry", "Cancel", nullptr }, { "Yes", "No", nullptr }, { "Yes", "No", "Cancel", nullptr } };
	const Common::String defaultButton = g_lingo->pop().asString();
	const Common::String icon = g_lingo->pop().asString();
	const int set = getIndex(g_lingo->pop().asString(), sets);
	g_lingo->pop();	// The caption
	const Common::String text = g_lingo->pop().asString();

	const int error = !set ? kBadArgument3 : !getIndex(icon, icons) ? kBadArgument4 :
			!getIndex(defaultButton, names[set - 1]) ? kBadArgument5 : kNoError;
	Common::String result;
	if (!error) {
		Common::StringArray buttons;
		for (int i = 0; names[set - 1][i]; i++)
			buttons.push_back(names[set - 1][i]);
		result = buttons[showMessageBox(text, buttons)];
	}

	pushValue(error, result);
}

DOSSTUB(m_dosGetWallpaper, "There is no desktop", kNoError, Common::String())

void DirectOSXtra::m_dosSetWallpaper(int nargs) {
	g_lingo->pop();	// CENTERED, TILED or STRETCHED
	const Common::String path = getFullPath(g_lingo->pop());
	warning("STUB: DirectOSXtra::m_dosSetWallpaper(\"%s\"): The wallpaper of the computer is not changed", path.c_str());
	pushResult(path.empty() ? kNoError : checkFile(path));
}

void DirectOSXtra::m_dosSelectFile(int nargs) {
	static const char *const operations[] = { "OPEN", "SAVE", "OPEN MULTIPLE", nullptr };
	const Common::String title = g_lingo->pop().asString();
	const Datum types = g_lingo->pop();
	const Common::String name = g_lingo->pop().asString();
	const Common::String folder = g_lingo->pop().asString();
	const int operation = getIndex(g_lingo->pop().asString(), operations);

	Common::String path, mask;
	const int error = !operation ? kBadArgument1 : types.type != ARRAY ? kBadArgument4 : kNoError;
	if (!error) {
		for (auto &it : types.u.farr->arr)
			mask += it.asString() + "|";
		debugC(5, kDebugLingoExec, "DirectOSXtra::m_dosSelectFile: \"%s\", files \"%s\"", folder.c_str(), mask.c_str());
		path = FileIOXtra::selectFile(operation == 2, name, title, mask);
	}

	if (operation != 3) {
		pushValue(error, path);
		return;
	}

	// shortcut: the dialog gives one file only, also here
	Datum list = newList();
	if (!path.empty())
		list.u.farr->arr.push_back(path);
	pushValue(error, list);
}

DOSSTUB(m_dosSelectFolder, "There is no dialog for folders", kCancelled, Common::String())

void DirectOSXtra::m_dosGetCurrentFolder(int nargs) {
	pushValue(kNoError, state->currentFolder.empty() ? g_director->getCurrentAbsolutePath() : state->currentFolder);
}

void DirectOSXtra::m_dosSetCurrentFolder(int nargs) {
	const Common::String folder = getFullPath(g_lingo->pop());
	const bool found = FileIOXtra::folderExists(folder);
	if (found)
		state->currentFolder = FileIOXtra::addSeparator(folder);
	pushResult(found ? kNoError : kFolderNotFound);
}

// Folders are no files here, and the other way round
void DirectOSXtra::m_dosIsFileExist(int nargs) {
	const int error = checkFile(getFullPath(g_lingo->pop()));
	pushValue(error == kIsFolder ? kIsFolder : kNoError, error ? 0 : 1);
}

void DirectOSXtra::m_dosIsFolderExist(int nargs) {
	const Common::String path = getFullPath(g_lingo->pop());
	const bool found = FileIOXtra::folderExists(path);
	pushValue(!found && FileIOXtra::fileExists(path) ? kIsNoFolder : kNoError, found ? 1 : 0);
}

static void pushFileTime(bool isDate) {
	const int info = getIndex(g_lingo->pop().asString(), fileDates);
	const Common::String path = getFullPath(g_lingo->pop());
	const int error = info ? checkFile(path) : kBadArgument2;
	Common::String result;
	if (!error) {
		warning("STUB: DirectOSXtra: The date of \"%s\" is not known, it is now", path.c_str());
		TimeDate now;
		g_system->getTimeAndDate(now);
		result = isDate ? Common::String::format("%d/%d/%d", now.tm_mon + 1, now.tm_mday, now.tm_year + 1900) :
				Common::String::format("%d:%02d:%02d", now.tm_hour, now.tm_min, now.tm_sec);
	}

	pushValue(error, result);
}

static void setFileTime(bool isDate) {
	int numbers[3];
	const Common::String text = g_lingo->pop().asString();
	const int info = getIndex(g_lingo->pop().asString(), fileDates);
	const Common::String path = getFullPath(g_lingo->pop());
	int error = !info ? kBadArgument2 : !readNumbers(text, isDate ? '/' : ':', numbers) ? kBadArgument3 :
			isDate ? checkDate(numbers) : checkTime(numbers);
	if (!error)
		error = checkFile(path);
	if (!error)
		warning("STUB: DirectOSXtra: The date of \"%s\" is not changed", path.c_str());
	pushResult(error);
}

void DirectOSXtra::m_dosGetFileDate(int nargs) {
	pushFileTime(true);
}

void DirectOSXtra::m_dosSetFileDate(int nargs) {
	setFileTime(true);
}

void DirectOSXtra::m_dosGetFileTime(int nargs) {
	pushFileTime(false);
}

void DirectOSXtra::m_dosSetFileTime(int nargs) {
	setFileTime(false);
}

void DirectOSXtra::m_dosGetFileAttribute(int nargs) {
	const int attribute = getIndex(g_lingo->pop().asString(), fileAttributes);
	const Common::String path = getFullPath(g_lingo->pop());
	const int found = checkFile(path);
	const bool isCD = FileIOXtra::getDriveType(path) == FileIOXtra::kDriveCDROM;
	const bool isSet = !found && (isCD ? attribute == 1 : attribute == 3);
	pushValue(found == kFileNotFound ? kFileNotFound : attribute ? kNoError : kBadArgument2, isSet ? 1 : 0);
}

void DirectOSXtra::m_dosSetFileAttribute(int nargs) {
	g_lingo->pop();
	const int attribute = getIndex(g_lingo->pop().asString(), fileAttributes);
	const Common::String path = getFullPath(g_lingo->pop());
	const int found = checkFile(path);
	warning("STUB: DirectOSXtra::m_dosSetFileAttribute: The attributes of \"%s\" are not changed", path.c_str());
	pushResult(found == kFileNotFound ? kFileNotFound : attribute ? kNoError : kBadArgument2);
}

// In KB
void DirectOSXtra::m_dosGetFileSize(int nargs) {
	const Common::String path = getFullPath(g_lingo->pop());
	const int error = checkFile(path);
	pushValue(error, error ? 0 : (int)(FileIOXtra::getFileSize(path) >> 10));
}

void DirectOSXtra::m_dosGetFileVersion(int nargs) {
	const Common::String path = getFullPath(g_lingo->pop());
	const int error = checkFile(path);
	pushValue(error, error ? Common::String() : FileIOXtra::getFileVersion(path));
}

static void copyFile(bool move) {
	const Common::String to = getFullPath(g_lingo->pop());
	const Common::String from = getFullPath(g_lingo->pop());
	int error = checkFile(from);
	if (!error && FileIOXtra::folderExists(to))
		error = kIsFolder;
	if (!error && !(move ? FileIOXtra::moveFile(from, to) : FileIOXtra::copyFile(from, to)))
		error = kAccessDenied;
	pushResult(error);
}

void DirectOSXtra::m_dosMoveFile(int nargs) {
	copyFile(true);
}

void DirectOSXtra::m_dosCopyFile(int nargs) {
	copyFile(false);
}

void DirectOSXtra::m_dosDeleteFile(int nargs) {
	const Common::String path = getFullPath(g_lingo->pop());
	const int error = checkFile(path);
	pushResult(error ? error : FileIOXtra::deleteFile(path) ? kNoError : kAccessDenied);
}

// There is no recycle bin
void DirectOSXtra::m_dosTrashFile(int nargs) {
	m_dosDeleteFile(nargs);
}

void DirectOSXtra::m_dosCreateFolder(int nargs) {
	const Common::String path = getFullPath(g_lingo->pop());
	pushResult(FileIOXtra::getDriveType(path) == FileIOXtra::kDriveMissing ? kBadDrive : FileIOXtra::folderExists(path) ? kFolderExists :
			FileIOXtra::createFolder(path) ? kNoError : kCreateFailed);
}

void DirectOSXtra::m_dosDeleteFolder(int nargs) {
	const Common::String path = getFullPath(g_lingo->pop());
	pushResult(!FileIOXtra::folderExists(path) ? kFolderNotFound : FileIOXtra::deleteFolder(path) ? kNoError : kAccessDenied);
}

static void copyFolder(bool move) {
	const Common::String to = getFullPath(g_lingo->pop());
	const Common::String from = getFullPath(g_lingo->pop());
	int error = kNoError;
	if (!FileIOXtra::folderExists(from))
		error = kFolderNotFound;
	else if (FileIOXtra::addSeparator(to).hasPrefixIgnoreCase(FileIOXtra::addSeparator(from)))
		error = kTargetInside;
	else if (!(move ? FileIOXtra::moveFolder(from, to) : FileIOXtra::copyFolder(from, to)))
		error = kAccessDenied;

	pushResult(error);
}

void DirectOSXtra::m_dosMoveFolder(int nargs) {
	copyFolder(true);
}

void DirectOSXtra::m_dosCopyFolder(int nargs) {
	copyFolder(false);
}

void DirectOSXtra::m_dosGetSpecialFolder(int nargs) {
	static const struct {
		const char *name;
		int id;
	} folders[] = {
		{ "OS",							36 },
		{ "SYSTEM",						37 },
		{ "TEMP",						FileIOXtra::kFolderTemp },
		{ "DESKTOP",					16 },
		{ "FONTS",						20 },
		{ "STARTUP",					7 },
		{ "RECENT",						8 },
		{ "PERSONAL",					5 },
		{ "DOCUMENTS",					5 },
		{ "PROGRAM FILES",				38 },
		{ "APPLICATIONS",				38 },
		{ "PRINTER DESCRIPTIONS",		27 },
		{ "APPLICATION SUPPORT",		26 },
		{ "START MENU",					11 },
		{ "APPLE",						11 },
		{ "GROUPS",						2 },
		{ "FAVORITES",					6 },
		{ "SENDTO",						9 },
		{ "TEMPLATES",					21 },
		{ "SHELLNEW",					21 },
		{ "COMMON DESKTOP",				25 },
		{ "COMMON GROUPS",				23 },
		{ "COMMON FILES",				23 },
		{ "COMMON START MENU",			22 },
		{ "NETHOOD",					19 },
		{ "COMMON APPLICATION SUPPORT",	35 },
		{ "COMMON DOCUMENTS",			46 },
		{ "COMMON FAVORITES",			31 },
		{ "COMMON STARTUP",				24 },
		{ "COMMON TEMPLATES",			45 },
		{ "COMMON PROGRAM FILES",		FileIOXtra::kFolderCommonFiles },
		{ "COOKIES",					33 },
		{ "MY PICTURES",				39 }
	};

	const Common::String name = g_lingo->pop().asString();
	int error = kBadArgument1;
	Common::String folder;
	for (auto &it : folders) {
		if (name.equalsIgnoreCase(it.name)) {
			folder = FileIOXtra::getSpecialFolder(it.id);
			error = folder.empty() ? kFolderNotFound : kNoError;
		}
	}

	pushValue(error, folder);
}

DOSSTUB(m_dosOpenFile, "Other programs are not started", kNoAssociation, 0)
DOSSTUB(m_dosPrintFile, "There is no printer", kNoAssociation, 0)

static byte rotateLeft(byte value, int count) {
	return value << count | value >> (8 - count);
}

// Bits are rotated by the last bits of a letter of the key, which is used from its end. An empty key only copies.
static void cipherFile(bool encrypt) {
	const Common::String key = toPlatform(g_lingo->pop());
	const Common::String to = getFullPath(g_lingo->pop());
	const Common::String from = getFullPath(g_lingo->pop());
	Common::Array<byte> data;
	int error = checkFile(from);
	if (!error && !FileIOXtra::readFile(from, data))
		error = kAccessDenied;

	if (!error) {
		for (uint i = 0; i < data.size() && !key.empty(); i++) {
			const int count = (key[key.size() - 1 - i % key.size()] & 7) + 1;
			if (count == 8)
				data[i] = ~data[i];
			else
				data[i] = rotateLeft(data[i], encrypt ? 8 - count : count);
		}

		if (FileIOXtra::getDriveType(to) == FileIOXtra::kDriveCDROM || !FileIOXtra::writeFile(to, data))
			error = kAccessDenied;
	}

	pushResult(error);
}

void DirectOSXtra::m_dosEncryptFile(int nargs) {
	cipherFile(true);
}

void DirectOSXtra::m_dosDecryptFile(int nargs) {
	cipherFile(false);
}

// The name of a file which does not exist
void DirectOSXtra::m_dosGetTempFileName(int nargs) {
	static uint number = 0;
	Common::String path;
	do {
		path = Common::String::format("%s%X.TMP", FileIOXtra::getSpecialFolder(FileIOXtra::kFolderTemp).c_str(), ++number);
	} while (FileIOXtra::fileExists(path));
	pushValue(kNoError, path);
}

enum ListKind {
	kListFiles,
	kListFolders,
	kListAllFiles
};

// The path may have wildcards after the folder
static void pushFileList(ListKind kind) {
	const Common::String path = g_lingo->pop().asString();
	Common::String folder = getFullPath(path);
	Common::String pattern = "*";
	int error = kNoError;
	Common::StringArray names;

	if (!path.contains(':') && !path.contains('\\')) {
		error = kBadArgument1;
	} else {
		if (kind != kListFolders && !FileIOXtra::folderExists(folder)) {
			pattern = folder.substr(FileIOXtra::getFolderOf(folder).size());
			folder = FileIOXtra::getFolderOf(folder);
		}

		if (!FileIOXtra::folderExists(folder))
			error = kFolderNotFound;
		else
			names = kind == kListFiles ? FileIOXtra::listFiles(folder, pattern) :
					kind == kListFolders ? FileIOXtra::listFolders(folder) : FileIOXtra::listAllFiles(folder, pattern);
	}

	pushNames(error, names);
}

void DirectOSXtra::m_dosGetFilesInFolder(int nargs) {
	pushFileList(kListFiles);
}

void DirectOSXtra::m_dosGetFoldersInFolder(int nargs) {
	pushFileList(kListFolders);
}

void DirectOSXtra::m_dosSearchFiles(int nargs) {
	pushFileList(kListAllFiles);
}

DOSSTUB(m_dosCreateLink, "Links are not written", kAccessDenied, 0)
DOSSTUB(m_dosResolveLink, "Links are not read", kFileNotFound, newList())

// The files are read and written completely. Comments and empty lines get lost, as in the original.
struct INISection {
	Common::String name;
	Common::StringArray keys;
	Common::StringArray values;

	int find(const Common::String &key) const {
		for (uint i = 0; i < keys.size(); i++)
			if (keys[i].equalsIgnoreCase(key))
				return i;
		return -1;
	}
};
typedef Common::Array<INISection> INIData;

static int findSection(const INIData &ini, const Common::String &name) {
	for (uint i = 0; i < ini.size(); i++)
		if (ini[i].name.equalsIgnoreCase(name))
			return i;
	return -1;
}

static int readINI(const Common::String &path, INIData &ini) {
	Common::Array<byte> data;
	const int error = checkFile(path);
	if (error)
		return error;
	if (!FileIOXtra::readFile(path, data))
		return kININotOpened;

	for (uint i = 0; i < data.size(); i++) {
		Common::String line;
		for (; i < data.size() && data[i] && data[i] != '\n' && data[i] != '\r'; i++)
			line += (char)data[i];
		line.trim();
		if (line.empty() || line[0] == ';')
			continue;

		line = decodePlatformEncoding(line);

		const size_t end = line[0] == '[' ? line.find(']') : line.find('=');
		if (end == Common::String::npos || end == 0 || (line[0] != '[' && ini.empty()))
			return kINISyntax;

		Common::String name = line[0] == '[' ? line.substr(1, end - 1) : line.substr(0, end);
		name.trim();

		if (line[0] == '[') {
			ini.push_back(INISection());
			ini.back().name = name;
		} else {
			Common::String value = line.substr(end + 1);
			value.trim();
			ini.back().keys.push_back(name);
			ini.back().values.push_back(value);
		}
	}

	return kNoError;
}

static int writeINI(const Common::String &path, const INIData &ini) {
	Common::String text;
	for (auto &section : ini) {
		text += "[" + section.name + "]\r\n";
		for (uint i = 0; i < section.keys.size(); i++)
			text += section.keys[i] + "=" + section.values[i] + "\r\n";
	}

	const Common::String data = toPlatform(text);
	if (FileIOXtra::getDriveType(path) == FileIOXtra::kDriveCDROM ||
			!FileIOXtra::writeFile(path, Common::Array<byte>((const byte *)data.c_str(), data.size())))
		return kININotOpened;

	return kNoError;
}

static int checkSectionName(const Common::String &section) {
	return section.empty() || section.contains(']') || section.contains('\n') ? kBadArgument2 : kNoError;
}

static int checkKeyName(const Common::String &key) {
	return key.empty() || key[0] == '[' || key.contains('=') || key.contains('\n') ? kBadArgument3 : kNoError;
}

void DirectOSXtra::m_dosReadINI(int nargs) {
	const Common::String key = g_lingo->pop().asString();
	const Common::String section = g_lingo->pop().asString();
	const Common::String path = getFullPath(g_lingo->pop());

	INIData ini;
	Common::String value;
	int error = checkSectionName(section);
	if (!error)
		error = checkKeyName(key);
	if (!error)
		error = readINI(path, ini);

	if (!error) {
		const int s = findSection(ini, section);
		const int k = s < 0 ? -1 : ini[s].find(key);
		if (k >= 0)
			value = ini[s].values[k];
		else
			error = s < 0 ? kNoSection : kNoKey;
	}

	pushValue(error, value);
}

void DirectOSXtra::m_dosWriteINI(int nargs) {
	const Common::String value = g_lingo->pop().asString();
	const Common::String key = g_lingo->pop().asString();
	const Common::String section = g_lingo->pop().asString();
	const Common::String path = getFullPath(g_lingo->pop());

	INIData ini;
	int error = checkSectionName(section);
	if (!error)
		error = checkKeyName(key);
	if (!error && value.contains('\n'))
		error = kBadArgument4;

	if (!error) {
		error = readINI(path, ini);
		if (error == kFileNotFound)
			error = kNoError;
	}

	if (!error) {
		int s = findSection(ini, section);
		if (s < 0) {
			s = ini.size();
			ini.push_back(INISection());
			ini[s].name = section;
		}

		const int k = ini[s].find(key);
		if (k >= 0) {
			ini[s].values[k] = value;
		} else {
			ini[s].keys.push_back(key);
			ini[s].values.push_back(value);
		}

		error = writeINI(path, ini);
	}

	pushResult(error);
}

// Without a key the whole section goes
void DirectOSXtra::m_dosDeleteINI(int nargs) {
	const Common::String key = g_lingo->pop().asString();
	const Common::String section = g_lingo->pop().asString();
	const Common::String path = getFullPath(g_lingo->pop());

	INIData ini;
	int error = checkSectionName(section);
	if (!error && !key.empty())
		error = checkKeyName(key);
	if (!error)
		error = readINI(path, ini);

	if (!error) {
		const int s = findSection(ini, section);
		const int k = s < 0 || key.empty() ? -1 : ini[s].find(key);
		if (s < 0) {
			error = kNoSection;
		} else if (k < 0 && !key.empty()) {
			error = kNoKey;
		} else {
			if (k >= 0) {
				ini[s].keys.remove_at(k);
				ini[s].values.remove_at(k);
			}

			if (k < 0 || ini[s].keys.empty())
				ini.remove_at(s);
			error = writeINI(path, ini);
		}
	}

	pushResult(error);
}

void DirectOSXtra::m_dosListSectionsINI(int nargs) {
	INIData ini;
	const int error = readINI(getFullPath(g_lingo->pop()), ini);
	Common::StringArray names;
	if (!error)
		for (auto &it : ini)
			names.push_back(it.name);
	pushNames(error, names);
}

void DirectOSXtra::m_dosListKeysINI(int nargs) {
	const Common::String section = g_lingo->pop().asString();
	const Common::String path = getFullPath(g_lingo->pop());
	INIData ini;
	int error = checkSectionName(section);
	if (!error)
		error = readINI(path, ini);

	const int s = error ? -1 : findSection(ini, section);
	if (!error && s < 0)
		error = kNoSection;
	pushNames(error, s < 0 ? Common::StringArray() : ini[s].keys);
}

// The window of the movie is the only one, it is always open and in front
static const int kWindowID = 1;

static void pushWindows(int error, bool hasWindow) {
	Datum list = newList();
	if (hasWindow)
		list.u.farr->arr.push_back(kWindowID);
	pushValue(error, list);
}

void DirectOSXtra::m_dosGetTopWindowIDs(int nargs) {
	pushWindows(kNoError, true);
}

void DirectOSXtra::m_dosGetAppWindowID(int nargs) {
	pushValue(kNoError, kWindowID);
}

void DirectOSXtra::m_dosGetWindowName(int nargs) {
	const bool found = g_lingo->pop().asInt() == kWindowID;
	pushValue(found ? kNoError : kBadWindow, found ? g_director->getStage()->getName() : Common::String());
}

void DirectOSXtra::m_dosGetFrontWindowID(int nargs) {
	pushValue(kNoError, kWindowID);
}

void DirectOSXtra::m_dosSetFrontWindow(int nargs) {
	pushResult(g_lingo->pop().asInt() == kWindowID ? kNoError : kBadWindow);
}

void DirectOSXtra::m_dosIsWindowExist(int nargs) {
	pushValue(kNoError, g_lingo->pop().asInt() == kWindowID ? 1 : 0);
}

DOSSTUB(m_dosCloseWindow, "The window stays open", kAccessDenied, 0)

void DirectOSXtra::m_dosGetWindowState(int nargs) {
	static const char *const states[] = { "NORMAL", "MAXIMIZED", "MINIMIZED", "HIDDEN", nullptr };
	const int number = getIndex(g_lingo->pop().asString(), states);
	const bool found = g_lingo->pop().asInt() == kWindowID;
	pushValue(!found ? kBadWindow : !number ? kBadArgument2 : kNoError, found && number == 1 ? 1 : 0);
}

void DirectOSXtra::m_dosSetWindowState(int nargs) {
	static const char *const states[] = { "NORMAL", "MAXIMIZED", "MINIMIZED", "HIDDEN", "RESTORED", "RESTORED INACTIVE", "MINIMIZED ACTIVE",
		"ALWAYS ON TOP", "NOT ALWAYS ON TOP", "MINIMIZED INACTIVE", "MINIMIZED FORCED", "ACTIVATED", "INACTIVATED", nullptr };
	const Common::String newState = g_lingo->pop().asString();
	const bool found = g_lingo->pop().asInt() == kWindowID;
	warning("STUB: DirectOSXtra::m_dosSetWindowState(\"%s\"): The window stays as it is", newState.c_str());
	pushResult(!found ? kBadWindow : !getIndex(newState, states) ? kBadArgument2 : kNoError);
}

void DirectOSXtra::m_dosGetWindowClassName(int nargs) {
	const bool found = g_lingo->pop().asInt() == kWindowID;
	pushValue(found ? kNoError : kBadWindow, Common::String(found ? "ImlWinCls" : ""));
}

void DirectOSXtra::m_dosGetChildWindowIDs(int nargs) {
	pushWindows(g_lingo->pop().asInt() == kWindowID ? kNoError : kBadWindow, false);
}

void DirectOSXtra::m_dosGetParentWindowID(int nargs) {
	pushValue(g_lingo->pop().asInt() == kWindowID ? kNoError : kBadWindow, 0);
}

DOSSTUB(m_dosSetWindowName, "The window keeps its name", kNoError, 1)

void DirectOSXtra::m_dosGetWindowRect(int nargs) {
	const bool found = g_lingo->pop().asInt() == kWindowID;
	const Common::Rect rect = found ? g_director->_wm->getScreenBounds() : Common::Rect();
	Datum list = newList();
	list.u.farr->arr.push_back(rect.left);
	list.u.farr->arr.push_back(rect.top);
	list.u.farr->arr.push_back(rect.right);
	list.u.farr->arr.push_back(rect.bottom);
	pushValue(found ? kNoError : kBadWindow, list);
}

DOSSTUB(m_dosSetWindowRect, "The window keeps its place", kNoError, 1)
DOSSTUB(m_dosSetWindowZOrderPos, "There is only one window", kNoError, 1)
DOSSTUB(m_dosDisableWindowInput, "The window always gets mouse and keys", kNoError, 1)

void DirectOSXtra::m_dosIsWindowInputDisabled(int nargs) {
	pushValue(g_lingo->pop().asInt() == kWindowID ? kNoError : kBadWindow, 0);
}

DOSSTUB(m_dosReadReg, "There is no registry", kNoRegistryEntry, Common::String())
DOSSTUB(m_dosWriteReg, "There is no registry", kNoError, 1)
DOSSTUB(m_dosDeleteReg, "There is no registry", kNoRegistryEntry, 0)
DOSSTUB(m_dosKeyListReg, "There is no registry", kNoRegistryEntry, newList())
DOSSTUB(m_dosValueListReg, "There is no registry", kNoRegistryEntry, newList())
DOSSTUB(m_dosSetPattern, "The desktop of the computer is not changed", kNoError, 1)

// There is none
void DirectOSXtra::m_dosGetScreenSaver(int nargs) {
	pushValue(kNoError, Common::String());
}

DOSSTUB(m_dosSetScreenSaver, "The screen saver of the computer is not changed", kNoError, 1)

void DirectOSXtra::m_dosGetScreenSaverTimeOut(int nargs) {
	pushValue(kNoError, 0);
}

DOSSTUB(m_dosSetScreenSaverTimeOut, "The screen saver of the computer is not changed", kNoError, 1)

void DirectOSXtra::m_dosGetScreenSaverActive(int nargs) {
	pushValue(kNoError, 0);
}

DOSSTUB(m_dosSetScreenSaverActive, "The screen saver of the computer is not changed", kNoError, 1)
DOSSTUB(m_dosClipCursor, "The mouse can go everywhere", kNoError, 1)

void DirectOSXtra::m_dosReleaseCursor(int nargs) {
	pushResult(kNoError);
}

DOSSTUB(m_dosDisableSystemKeys, "The keys of the system always work", kNoError, 1)
DOSSTUB(m_dosSetPrinter, "There is no printer", kNoPrinter, 0)

void DirectOSXtra::m_dosGetCommandLine(int nargs) {
	pushValue(kNoError, "\"" + g_director->getCurrentAbsolutePath() + g_director->getEXEName() + "\"");
}

void DirectOSXtra::m_dosGetShortFileName(int nargs) {
	const Common::String path = getFullPath(g_lingo->pop());
	const int error = checkFile(path) == kFileNotFound ? kFileNotFound : kNoError;
	if (!error)
		warning("STUB: DirectOSXtra::m_dosGetShortFileName: Files have only one name, \"%s\"", path.c_str());
	pushValue(error, error ? Common::String() : path);
}

void DirectOSXtra::m_dosGetLongFileName(int nargs) {
	const Common::String path = getFullPath(g_lingo->pop());
	const int error = checkFile(path) == kFileNotFound ? kFileNotFound : kNoError;
	pushValue(error, error ? Common::String() : path);
}

DOSSTUB(m_dosWinHelp, "Help files are not shown", kAccessDenied, 0)

// Values are lists of texts which have ";" after them
void DirectOSXtra::m_dosGetEnvironmentVariable(int nargs) {
	const int scope = getIndex(g_lingo->pop().asString(), variableScopes);
	const Common::String name = g_lingo->pop().asString();
	Common::StringArray values;
	if (scope && state->variables.contains(name)) {
		values = state->variables[name];
	} else if (scope) {
		if (name.equalsIgnoreCase("TEMP") || name.equalsIgnoreCase("TMP"))
			values.push_back("C:\\WINDOWS\\TEMP");
		else if (name.equalsIgnoreCase("WINDIR"))
			values.push_back("C:\\WINDOWS");
	}

	pushNames(!scope ? kBadArgument2 : values.empty() ? kNoVariable : kNoError, values);
}

// Only the movie sees them
void DirectOSXtra::m_dosSetEnvironmentVariable(int nargs) {
	const Datum values = g_lingo->pop();
	const int scope = getIndex(g_lingo->pop().asString(), variableScopes);
	const Common::String name = g_lingo->pop().asString();
	const bool isValid = scope && values.type == ARRAY;
	if (isValid) {
		Common::StringArray texts;
		for (auto &it : values.u.farr->arr)
			texts.push_back(it.asString());
		state->variables[name] = texts;
	}

	pushResult(isValid ? kNoError : kBadArgument2);
}

// These exist on MacOS only
DOSUNSUPPORTED(m_dosGetFileType, Common::String())
DOSUNSUPPORTED(m_dosSetFileType, 0)
DOSUNSUPPORTED(m_dosGetFileCreator, Common::String())
DOSUNSUPPORTED(m_dosSetFileCreator, 0)
DOSUNSUPPORTED(m_dosGetGestaltValue, 0)

} // End of namespace Director
