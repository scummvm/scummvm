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

#include "common/system.h"

#include "director/director.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/f/filextra.h"
#include "director/lingo/xtras/f/filextra4.h"

/**************************************************
 *
 * USED IN:
 * Loewenzahn 1 (D10, v2.0)
 * TKKG 11 / 13 / 14
 * Oscar the Balloonist Flies into the Mountains
 * barbpauper-demo-win
 *
 **************************************************/

/*
-- xtra FileXtra4
new object me
fx_GetVersion object me
fx_FileOpenDialog object me, string initialFolder, string filtStr, string dlogTitle, Boolean createPrompt, Boolean fileMustExist
fx_FileSaveAsDialog object me, string initialFolder, string filename, string dlogTitle, Boolean overwritePrompt
fx_FileExists object me, string fileName
fx_FileIsLink object me, string fileName
fx_FileRename object me, string oldName, string newName
fx_FileDelete object me, string fileName
fx_FileRecycle object me, string fileName
fx_FileCopy object me, string fromFName, string toFName
fx_FileMove object me, string fromFName, string toFName
fx_FileGetWriteState object me, string fileName
fx_FileSetWriteState object me, string fileName, Boolean writeable
fx_FileGetModDate object me, string fileName
fx_FileGetModNumber object me, string fileName
fx_FileGetSize object me, string fileName
fx_FileGetType object me, string fileName
fx_FileSetType object me, string fileName, string fileType
fx_FileCompare object me, string filename1, string filename2
fx_FileOpenDocument object me, string filename
fx_FilePrintDocument object me, string filename
fx_FileGetAppPath object me, string fileType
fx_FileRunApp object me, string commandLine
fx_LinkCreate object me, string filename, string destPath
fx_LinkResolve object me, string filename
fx_FolderSelectDialog object me, string infoString
fx_FolderGetSpecialPath object me, string folderType
fx_FolderExists object me, string folderName
fx_FolderCreate object me, string folderName
fx_FolderRename object me, string oldFolderName, string newFolderName
fx_FolderDelete object me, string folderName, Boolean recursive
fx_FolderRecycle object me, string folderName
fx_FolderCopy object me, string fromFolderName, string toFolderName, Boolean recursive
fx_FolderMove object me, string fromFolderName, string toFolderName
fx_FolderGetWriteState object me, string folderName
fx_FolderSetWriteState object me, string folderName, Boolean writeable, Boolean recursive
fx_FolderSyncOneWay object me, string fromFolderName, string toFolderName, Boolean recursive, Boolean deleteStrays
fx_FolderSyncBothWays object me, string fromFolderName, string toFolderName, Boolean recursive
fx_FolderToList object me, string folderName
fx_VolumeSelectDialog object me, string infoString
fx_VolumeExists object me, string volumeName
fx_VolumeGetFreeBytes object me, string volumeName
fx_VolumeGetTotalBytes object me, string volumeName
fx_VolumeIsCDROM object me, string volumeName
fx_VolumeIsRemovable object me, string volumeName
fx_VolumeEject object me, string volumeName
fx_VolumesToList object me
fx_ErrorNumber object me
fx_ErrorString object me

 */

namespace Director {

const char *FileXtra4Xtra::xlibName = "FileXtra4";
const XlibFileDesc FileXtra4Xtra::fileNames[] = {
	{ "filextra4",   nullptr },
	{ nullptr,        nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				FileXtra4Xtra::m_new,		 0, 0,	500 },
	{ "fx_GetVersion",				FileXtra4Xtra::m_fx_GetVersion,		 0, 0,	500 },
	{ "fx_FileOpenDialog",				FileXtra4Xtra::m_fx_FileOpenDialog,		 5, 5,	500 },
	{ "fx_FileSaveAsDialog",				FileXtra4Xtra::m_fx_FileSaveAsDialog,		 4, 4,	500 },
	{ "fx_FileExists",				FileXtra4Xtra::m_fx_FileExists,		 1, 1,	500 },
	{ "fx_FileIsLink",				FileXtra4Xtra::m_fx_FileIsLink,		 1, 1,	500 },
	{ "fx_FileRename",				FileXtra4Xtra::m_fx_FileRename,		 2, 2,	500 },
	{ "fx_FileDelete",				FileXtra4Xtra::m_fx_FileDelete,		 1, 1,	500 },
	{ "fx_FileRecycle",				FileXtra4Xtra::m_fx_FileRecycle,		 1, 1,	500 },
	{ "fx_FileCopy",				FileXtra4Xtra::m_fx_FileCopy,		 2, 2,	500 },
	{ "fx_FileMove",				FileXtra4Xtra::m_fx_FileMove,		 2, 2,	500 },
	{ "fx_FileGetWriteState",				FileXtra4Xtra::m_fx_FileGetWriteState,		 1, 1,	500 },
	{ "fx_FileSetWriteState",				FileXtra4Xtra::m_fx_FileSetWriteState,		 2, 2,	500 },
	{ "fx_FileGetModDate",				FileXtra4Xtra::m_fx_FileGetModDate,		 1, 1,	500 },
	{ "fx_FileGetModNumber",				FileXtra4Xtra::m_fx_FileGetModNumber,		 1, 1,	500 },
	{ "fx_FileGetSize",				FileXtra4Xtra::m_fx_FileGetSize,		 1, 1,	500 },
	{ "fx_FileGetType",				FileXtra4Xtra::m_fx_FileGetType,		 1, 1,	500 },
	{ "fx_FileSetType",				FileXtra4Xtra::m_fx_FileSetType,		 2, 2,	500 },
	{ "fx_FileCompare",				FileXtra4Xtra::m_fx_FileCompare,		 2, 2,	500 },
	{ "fx_FileOpenDocument",				FileXtra4Xtra::m_fx_FileOpenDocument,		 1, 1,	500 },
	{ "fx_FilePrintDocument",				FileXtra4Xtra::m_fx_FilePrintDocument,		 1, 1,	500 },
	{ "fx_FileGetAppPath",				FileXtra4Xtra::m_fx_FileGetAppPath,		 1, 1,	500 },
	{ "fx_FileRunApp",				FileXtra4Xtra::m_fx_FileRunApp,		 1, 1,	500 },
	{ "fx_LinkCreate",				FileXtra4Xtra::m_fx_LinkCreate,		 2, 2,	500 },
	{ "fx_LinkResolve",				FileXtra4Xtra::m_fx_LinkResolve,		 1, 1,	500 },
	{ "fx_FolderSelectDialog",				FileXtra4Xtra::m_fx_FolderSelectDialog,		 1, 1,	500 },
	{ "fx_FolderGetSpecialPath",				FileXtra4Xtra::m_fx_FolderGetSpecialPath,		 1, 1,	500 },
	{ "fx_FolderExists",				FileXtra4Xtra::m_fx_FolderExists,		 1, 1,	500 },
	{ "fx_FolderCreate",				FileXtra4Xtra::m_fx_FolderCreate,		 1, 1,	500 },
	{ "fx_FolderRename",				FileXtra4Xtra::m_fx_FolderRename,		 2, 2,	500 },
	{ "fx_FolderDelete",				FileXtra4Xtra::m_fx_FolderDelete,		 2, 2,	500 },
	{ "fx_FolderRecycle",				FileXtra4Xtra::m_fx_FolderRecycle,		 1, 1,	500 },
	{ "fx_FolderCopy",				FileXtra4Xtra::m_fx_FolderCopy,		 3, 3,	500 },
	{ "fx_FolderMove",				FileXtra4Xtra::m_fx_FolderMove,		 2, 2,	500 },
	{ "fx_FolderGetWriteState",				FileXtra4Xtra::m_fx_FolderGetWriteState,		 1, 1,	500 },
	{ "fx_FolderSetWriteState",				FileXtra4Xtra::m_fx_FolderSetWriteState,		 3, 3,	500 },
	{ "fx_FolderSyncOneWay",				FileXtra4Xtra::m_fx_FolderSyncOneWay,		 4, 4,	500 },
	{ "fx_FolderSyncBothWays",				FileXtra4Xtra::m_fx_FolderSyncBothWays,		 3, 3,	500 },
	{ "fx_FolderToList",				FileXtra4Xtra::m_fx_FolderToList,		 1, 1,	500 },
	{ "fx_VolumeSelectDialog",				FileXtra4Xtra::m_fx_VolumeSelectDialog,		 1, 1,	500 },
	{ "fx_VolumeExists",				FileXtra4Xtra::m_fx_VolumeExists,		 1, 1,	500 },
	{ "fx_VolumeGetFreeBytes",				FileXtra4Xtra::m_fx_VolumeGetFreeBytes,		 1, 1,	500 },
	{ "fx_VolumeGetTotalBytes",				FileXtra4Xtra::m_fx_VolumeGetTotalBytes,		 1, 1,	500 },
	{ "fx_VolumeIsCDROM",				FileXtra4Xtra::m_fx_VolumeIsCDROM,		 1, 1,	500 },
	{ "fx_VolumeIsRemovable",				FileXtra4Xtra::m_fx_VolumeIsRemovable,		 1, 1,	500 },
	{ "fx_VolumeEject",				FileXtra4Xtra::m_fx_VolumeEject,		 1, 1,	500 },
	{ "fx_VolumesToList",				FileXtra4Xtra::m_fx_VolumesToList,		 0, 0,	500 },
	{ "fx_ErrorNumber",				FileXtra4Xtra::m_fx_ErrorNumber,		 0, 0,	500 },
	{ "fx_ErrorString",				FileXtra4Xtra::m_fx_ErrorString,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

FileXtra4XtraObject::FileXtra4XtraObject(ObjectType ObjectType) : Object<FileXtra4XtraObject>("FileXtra4") {
	_objType = ObjectType;
}

bool FileXtra4XtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum FileXtra4XtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(FileXtra4Xtra::xlibName);
	warning("FileXtra4Xtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void FileXtra4Xtra::open(ObjectType type, const Common::Path &path) {
	FileXtra4XtraObject::initMethods(xlibMethods);
	FileXtra4XtraObject *xobj = new FileXtra4XtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void FileXtra4Xtra::close(ObjectType type) {
	FileXtra4XtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void FileXtra4Xtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Of the last function, see also FileXtra
enum {
	kNotRenamed			= -6,
	kSameFile			= -26,
	kNoSpecialFolder	= -30,
	kNotRemovable		= -62,
	kNoType				= -71,
	kNoApplication		= -73,
	kNotStarted			= -81,
	kNotEjected			= -83,
	kTargetExists		= -91,
	kNotMoved			= -92,
	kNotRecycled		= -93,
	kTargetFolderExists	= -96,
	kFolderNotMoved		= -97,
	kFolderNotRenamed	= -99,
	kSizesDiffer		= -101,
	kNoLink				= -150,
	kLinkNotResolved	= -155,
	kLinkNotSaved		= -163,
	kNewNameExists		= -210
};

static const struct {
	int number;
	const char *text;
} errorTexts[] = {
	{ 0,		"Successful completion" },
	{ -1,	"General error of unknown origin" },
	{ -2,	"AppleEvents conniption" },
	{ -3,	"Navigation Services failure" },
	{ -4,	"Navigation Services failure" },
	{ -5,	"File deletion failure" },
	{ -6,	"File rename failure" },
	{ -7,	"File not found" },
	{ -8,	"Specified file is actually a folder" },
	{ -9,	"File creation failure" },
	{ -10,	"File open failure" },
	{ -11,	"File write failure" },
	{ -13,	"File read failure" },
	{ -14,	"Destination volume full" },
	{ -15,	"Folder not found" },
	{ -16,	"Specified folder is actually a file" },
	{ -17,	"Folder creation failure" },
	{ -18,	"Could not delete specified folder" },
	{ -19,	"Could not retrieve directory ID number" },
	{ -20,	"I/O error" },
	{ -21,	"Hardware volume lock" },
	{ -22,	"Software volume lock" },
	{ -23,	"Target directory is locked" },
	{ -26,	"Cannot copy a file onto itself" },
	{ -30,	"SHGetSpecialFolderLocation() call failed (bummer)" },
	{ -40,	"Could not allocate memory for file copy" },
	{ -42,	"Could not obtain Finder information for file" },
	{ -44,	"Not enough memory to launch application" },
	{ -51,	"Specified volume does not exist" },
	{ -52,	"Specified volume exists but is not mounted" },
	{ -56,	"SHBrowseForFolder failed" },
	{ -57,	"SHGetPathFromIDList failed" },
	{ -61,	"Specified volume is not a CD-ROM" },
	{ -62,	"Specified volume is not removable" },
	{ -63,	"Specified volume has open files on it" },
	{ -64,	"Problems with Eject() call" },
	{ -65,	"Problems with UnmountVol() call" },
	{ -71,	"No file type found for specified file" },
	{ -73,	"No application associated with specified file type" },
	{ -74,	"No \\shell\\open\\command key found for specified file type" },
	{ -75,	"No \\shell\\print\\command key found for specified file type" },
	{ -77,	"Problems reading desktop database" },
	{ -78,	"Unable to find match for specified file type" },
	{ -81,	"Specified application was not found; process not created" },
	{ -82,	"Cannot unlock media" },
	{ -83,	"Cannot eject media" },
	{ -84,	"Cannot eject volume" },
	{ -91,	"Destination file already exists" },
	{ -92,	"FileMove failed" },
	{ -93,	"FileRecycle failed" },
	{ -94,	"Source and Destination volumes must be the same" },
	{ -95,	"Attempt to move into offspring" },
	{ -96,	"Destination folder already exists" },
	{ -97,	"FolderMove failed" },
	{ -98,	"FolderRecycle failed" },
	{ -99,	"FolderRename failed" },
	{ -101,	"File sizes are different" },
	{ -103,	"File two's mod date is newer than file one's" },
	{ -105,	"File one's mod date is newer than file two's" },
	{ -122,	"Could not create FSSpec record" },
	{ -123,	"Could not create FSSpec record" },
	{ -124,	"NewAlias() toolbox call failed" },
	{ -125,	"NewAlias() toolbox call returned nil" },
	{ -126,	"Creating resource fork of alias file failed" },
	{ -127,	"Opening resource fork of alias file failed" },
	{ -128,	"AddResource() on alias file failed" },
	{ -129,	"WriteResource() on alias file failed" },
	{ -130,	"CloseResFile() on alias file failed" },
	{ -140,	"Special folder type specified is unknown" },
	{ -141,	"FindFolder() system call failed" },
	{ -150,	"Specified link file is actually a normal file" },
	{ -152,	"Could not read the alias resource" },
	{ -154,	"ResolveAlias() failed" },
	{ -155,	"Could not resolve alias path" },
	{ -161,	"SetPath system call failed" },
	{ -162,	"SetDescription system call failed" },
	{ -163,	"IPersistFile::Save system call failed" },
	{ -210,	"New filename already exists or two paths are different" },
};

static int lastError = FileXtra::kFXNoError;

static void pushValue(int error, const Datum &value) {
	lastError = error;
	g_lingo->push(value);
}

static void pushResult(int error) {
	pushValue(error, error ? 0 : 1);
}

static Common::String popPath() {
	return g_lingo->pop().asString();
}

#define FX4STUB(name, description, error, value) \
	void FileXtra4Xtra::name(int nargs) { \
		g_lingo->printSTUBWithArglist("FileXtra4Xtra::" #name, nargs); \
		warning("STUB: FileXtra4Xtra::" #name ": " description); \
		g_lingo->dropStack(nargs); \
		pushValue(error, value); \
	}

void FileXtra4Xtra::m_fx_GetVersion(int nargs) {
	g_lingo->push(Common::String("4.0.2 FileXtra of 17-Apr-2003 (c) 1996-2003 by Kent Kersten"));
}

void FileXtra4Xtra::m_fx_FileOpenDialog(int nargs) {
	lastError = FileXtra::kFXNoError;
	FileXtra::m_FileOpenDialog(nargs);
}

void FileXtra4Xtra::m_fx_FileSaveAsDialog(int nargs) {
	lastError = FileXtra::kFXNoError;
	FileXtra::m_FileSaveAsDialog(nargs);
}

void FileXtra4Xtra::m_fx_FileExists(int nargs) {
	pushResult(FileXtra::checkFile(popPath()));
}

void FileXtra4Xtra::m_fx_FileIsLink(int nargs) {
	const Common::String path = popPath();
	const int error = FileXtra::checkFile(path);
	pushResult(error ? error : path.contains(".lnk") ? (int)FileXtra::kFXNoError : kNoLink);
}

static int renameFile(const Common::String &from, const Common::String &to) {
	int error = FileXtra::checkFile(from);
	if (!error)
		error = FileXtra::checkDrive(to) ? FileXtra::kFXFileNotFound : FileXtra::kFXNoError;
	if (!error && FileIOXtra::fileExists(to))
		error = kNewNameExists;
	return error ? error : FileIOXtra::moveFile(from, to) ? (int)FileXtra::kFXNoError : kNotRenamed;
}

void FileXtra4Xtra::m_fx_FileRename(int nargs) {
	const Common::String to = popPath();
	pushResult(renameFile(popPath(), to));
}

// Folders are skipped
static int deleteFiles(const Common::String &path) {
	int error = FileXtra::checkDrive(path);
	if (!error && FileXtra::hasWildcards(path))
		return FileXtra::deleteFiles(path);
	if (!error)
		error = FileXtra::checkFile(path);
	if (error == FileXtra::kFXIsFolder)
		return FileXtra::kFXNoError;

	return error ? error : FileIOXtra::deleteFile(path) ? FileXtra::kFXNoError : FileXtra::kFXNotDeleted;
}

void FileXtra4Xtra::m_fx_FileDelete(int nargs) {
	pushResult(deleteFiles(popPath()));
}

// There is no recycle bin
void FileXtra4Xtra::m_fx_FileRecycle(int nargs) {
	const int error = deleteFiles(popPath());
	pushResult(error == FileXtra::kFXNotDeleted ? kNotRecycled : error);
}

// Only failures change the error number
void FileXtra4Xtra::m_fx_FileCopy(int nargs) {
	const Common::String to = popPath();
	const Common::String from = popPath();
	const int error = FileXtra::copyFiles(from, to, from.equalsIgnoreCase(to) ? kSameFile : (int)FileXtra::kFXNotCreated);
	pushValue(error ? error : lastError, error ? 0 : 1);
}

void FileXtra4Xtra::m_fx_FileMove(int nargs) {
	const Common::String to = popPath();
	const Common::String from = popPath();
	int error = FileXtra::checkFile(from);
	if (!error)
		error = FileXtra::checkDrive(to);
	if (!error && FileIOXtra::fileExists(to))
		error = kTargetExists;
	if (!error)
		error = FileXtra::copyFile(from, to) && FileIOXtra::deleteFile(from) ? (int)FileXtra::kFXNoError : kNotMoved;
	pushResult(error);
}

// Files on CDs are write-protected, all others not
void FileXtra4Xtra::m_fx_FileGetWriteState(int nargs) {
	const Common::String path = popPath();
	const int error = FileXtra::checkFile(path);
	pushValue(error, !error && FileIOXtra::getDriveType(path) != FileIOXtra::kDriveCDROM ? 1 : 0);
}

void FileXtra4Xtra::m_fx_FileSetWriteState(int nargs) {
	g_lingo->pop();
	const Common::String path = popPath();
	warning("STUB: FileXtra4Xtra::m_fx_FileSetWriteState: \"%s\" is not changed", path.c_str());
	pushResult(FileXtra::checkFile(path));
}

void FileXtra4Xtra::m_fx_FileGetModDate(int nargs) {
	const Common::String path = popPath();
	const int error = FileXtra::checkFile(path);
	pushValue(error, error ? Common::String() : FileXtra::getDateOf(path));
}

// Seconds since 1970
void FileXtra4Xtra::m_fx_FileGetModNumber(int nargs) {
	static const int daysBefore[] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
	const Common::String path = popPath();
	const int error = FileXtra::checkFile(path);
	double seconds = 0;
	if (!error) {
		warning("STUB: FileXtra4Xtra::m_fx_FileGetModNumber: The date of \"%s\" is not known, it is now", path.c_str());

		TimeDate now;
		g_system->getTimeAndDate(now);
		const int years = now.tm_year - 70;
		const bool isLeapYear = now.tm_year % 4 == 0;	// Until 2099
		const int days = years * 365 + (years + 1) / 4 + daysBefore[now.tm_mon % 12] + (isLeapYear && now.tm_mon > 1 ? 1 : 0) + now.tm_mday - 1;
		seconds = days * 86400.0 + now.tm_hour * 3600 + now.tm_min * 60 + now.tm_sec;
	}

	pushValue(error, seconds);
}

void FileXtra4Xtra::m_fx_FileGetSize(int nargs) {
	const Common::String path = popPath();
	const int error = FileXtra::checkFile(path);
	pushValue(error, error ? 0.0 : (double)FileIOXtra::getFileSize(path));
}

// With the dot. The file does not have to exist, and the dot may be in the name of a folder.
static Common::String getType(const Common::String &path) {
	const size_t dot = path.rfind('.');
	Common::String type = dot == Common::String::npos ? Common::String() : path.substr(dot);
	while (type.hasSuffix("\""))
		type.deleteLastChar();
	return type;
}

void FileXtra4Xtra::m_fx_FileGetType(int nargs) {
	const Common::String type = getType(popPath());
	pushValue(type.empty() ? kNoType : (int)FileXtra::kFXNoError, type);
}

void FileXtra4Xtra::m_fx_FileSetType(int nargs) {
	const Common::String type = popPath();
	const Common::String path = popPath();
	const Common::String oldType = getType(path);
	int error = FileXtra::checkFile(path);
	if (!error && oldType.empty())
		error = kNoType;
	if (!error)
		error = renameFile(path, path.substr(0, path.rfind('.')) + (type.hasPrefix(".") ? "" : ".") + type);
	pushResult(error);
}

// By the sizes, and by dates which are not known
void FileXtra4Xtra::m_fx_FileCompare(int nargs) {
	const Common::String path2 = popPath();
	const Common::String path1 = popPath();
	int error = FileXtra::checkFile(path1);
	if (!error)
		error = FileXtra::checkFile(path2);
	if (!error && FileIOXtra::getFileSize(path1) != FileIOXtra::getFileSize(path2))
		error = kSizesDiffer;
	pushResult(error);
}

FX4STUB(m_fx_FileOpenDocument, "Other programs are not started", kNoApplication, 0)
FX4STUB(m_fx_FilePrintDocument, "There is no printer", kNoApplication, 0)
FX4STUB(m_fx_FileGetAppPath, "There are no other programs", kNoApplication, Common::String())
FX4STUB(m_fx_FileRunApp, "Other programs are not started", kNotStarted, 0)
FX4STUB(m_fx_LinkCreate, "Links are not written", kLinkNotSaved, 0)
FX4STUB(m_fx_LinkResolve, "Links are not read", kLinkNotResolved, Common::String())
FX4STUB(m_fx_FolderSelectDialog, "There is no dialog for folders", FileXtra::kFXNoError, Common::String())

void FileXtra4Xtra::m_fx_FolderGetSpecialPath(int nargs) {
	static const struct {
		const char *name;
		int id;
	} folders[] = {
		{ "CSIDL_APPDATA",				26 },
		{ "CSIDL_COMMON_APPDATA",		35 },
		{ "CSIDL_COMMON_DESKTOPDIRECTORY",	25 },
		{ "CSIDL_COMMON_FAVORITES",		31 },
		{ "CSIDL_COMMON_PROGRAMS",		23 },
		{ "CSIDL_COMMON_STARTMENU",		22 },
		{ "CSIDL_COMMON_STARTUP",		24 },
		{ "CSIDL_COOKIES",				33 },
		{ "CSIDL_DESKTOPDIRECTORY",		16 },
		{ "CSIDL_FAVORITES",				6 },
		{ "CSIDL_HISTORY",				34 },
		{ "CSIDL_INTERNET_CACHE",		32 },
		{ "CSIDL_LOCAL_APPDATA",			28 },
		{ "CSIDL_MYPICTURES",			39 },
		{ "CSIDL_NETHOOD",				19 },
		{ "CSIDL_PERSONAL",				5 },
		{ "CSIDL_PRINTHOOD",				27 },
		{ "CSIDL_PROFILE",				40 },
		{ "CSIDL_PROGRAM_FILES",			38 },
		{ "CSIDL_PROGRAMS",				2 },
		{ "CSIDL_RECENT",				8 },
		{ "CSIDL_SENDTO",				9 },
		{ "CSIDL_STARTMENU",				11 },
		{ "CSIDL_STARTUP",				7 },
		{ "CSIDL_SYSTEM",				37 },
		{ "CSIDL_TEMPLATES",				21 },
		{ "CSIDL_WINDOWS",				36 },
	};

	const Common::String name = g_lingo->pop().asString();
	Common::String path;
	for (auto &it : folders)
		if (name.equalsIgnoreCase(it.name))
			path = FileIOXtra::getSpecialFolder(it.id);

	pushValue(path.empty() ? kNoSpecialFolder : (int)FileXtra::kFXNoError, path);
}

void FileXtra4Xtra::m_fx_FolderExists(int nargs) {
	pushResult(FileXtra::checkFolder(popPath()));
}

// With all folders above it. It may exist.
void FileXtra4Xtra::m_fx_FolderCreate(int nargs) {
	const Common::String path = popPath();
	int error = FileXtra::checkFolder(path);
	if (error == FileXtra::kFXFolderNotFound)
		error = FileIOXtra::createFolder(path) ? FileXtra::kFXNoError : FileXtra::kFXFolderNotCreated;
	else if (error == FileXtra::kFXIsNoFolder)
		error = FileXtra::kFXFolderNotCreated;
	pushResult(error);
}

static void moveFolder(int failure) {
	const Common::String to = popPath();
	const Common::String from = popPath();
	int error = FileXtra::checkFolder(from);
	if (!error)
		error = FileXtra::checkDrive(to);
	if (!error && FileIOXtra::folderExists(to))
		error = kTargetFolderExists;
	pushResult(error ? error : FileIOXtra::moveFolder(from, to) ? FileXtra::kFXNoError : failure);
}

void FileXtra4Xtra::m_fx_FolderRename(int nargs) {
	moveFolder(kFolderNotRenamed);
}

// Without subfolders only the files are deleted
static int deleteFolder(const Common::String &path, bool recursive) {
	int error = FileXtra::checkDrive(path);
	if (!error && !FileIOXtra::folderExists(path))
		error = FileXtra::kFXFolderNotFound;
	if (!error && !(recursive ? FileIOXtra::deleteFolder(path) : FileIOXtra::deleteFiles(path, "*")))
		error = FileXtra::kFXFolderNotDeleted;
	return error;
}

void FileXtra4Xtra::m_fx_FolderDelete(int nargs) {
	const bool recursive = g_lingo->pop().asInt();
	pushResult(deleteFolder(popPath(), recursive));
}

// There is no recycle bin
void FileXtra4Xtra::m_fx_FolderRecycle(int nargs) {
	pushResult(deleteFolder(popPath(), true));
}

void FileXtra4Xtra::m_fx_FolderCopy(int nargs) {
	const bool recursive = g_lingo->pop().asInt();
	const Common::String to = popPath();
	pushResult(FileXtra::copyFolder(popPath(), to, recursive));
}

void FileXtra4Xtra::m_fx_FolderMove(int nargs) {
	moveFolder(kFolderNotMoved);
}

void FileXtra4Xtra::m_fx_FolderGetWriteState(int nargs) {
	const Common::String path = popPath();
	const int error = FileXtra::checkFolder(path);
	pushValue(error, !error && FileIOXtra::getDriveType(path) != FileIOXtra::kDriveCDROM ? 1 : 0);
}

void FileXtra4Xtra::m_fx_FolderSetWriteState(int nargs) {
	g_lingo->dropStack(2);
	const Common::String path = popPath();
	warning("STUB: FileXtra4Xtra::m_fx_FolderSetWriteState: \"%s\" is not changed", path.c_str());
	pushResult(FileXtra::checkFolder(path));
}

// shortcut: dates of files are not known, so files of another size count as newer. Use dates when saved games have them.
static bool syncFolder(const Common::String &from, const Common::String &to, bool recursive, bool replace) {
	const Common::String source = FileIOXtra::addSeparator(from), target = FileIOXtra::addSeparator(to);
	if (!FileIOXtra::createFolder(to))
		return false;

	bool copied = true;
	for (auto &it : FileIOXtra::listFiles(from))
		if (!FileIOXtra::fileExists(target + it) || (replace && FileIOXtra::getFileSize(source + it) != FileIOXtra::getFileSize(target + it)))
			copied &= FileIOXtra::copyFile(source + it, target + it);
	if (recursive)
		for (auto &it : FileIOXtra::listFolders(from))
			copied &= syncFolder(source + it, target + it, true, replace);

	return copied;
}

static bool deleteStrays(const Common::String &from, const Common::String &to, bool recursive) {
	const Common::String source = FileIOXtra::addSeparator(from), target = FileIOXtra::addSeparator(to);
	bool deleted = true;
	for (auto &it : FileIOXtra::listFiles(to))
		if (!FileIOXtra::fileExists(source + it))
			deleted &= FileIOXtra::deleteFile(target + it);
	if (recursive) {
		for (auto &it : FileIOXtra::listFolders(to))
			deleted &= FileIOXtra::folderExists(source + it) ? deleteStrays(source + it, target + it, true) : FileIOXtra::deleteFolder(target + it);
	}

	return deleted;
}

void FileXtra4Xtra::m_fx_FolderSyncOneWay(int nargs) {
	const bool strays = g_lingo->pop().asInt();
	const bool recursive = g_lingo->pop().asInt();
	const Common::String to = popPath();
	const Common::String from = popPath();
	int error = FileXtra::checkFolder(from);
	if (!error)
		error = FileXtra::checkDrive(to);
	if (!error && (!syncFolder(from, to, recursive, true) || (strays && !deleteStrays(from, to, recursive))))
		error = FileXtra::kFXFailure;
	pushResult(error);
}

void FileXtra4Xtra::m_fx_FolderSyncBothWays(int nargs) {
	const bool recursive = g_lingo->pop().asInt();
	const Common::String to = popPath();
	const Common::String from = popPath();
	int error = FileXtra::checkFolder(from);
	if (!error)
		error = FileXtra::checkDrive(to);
	if (!error && (!syncFolder(from, to, recursive, false) || !syncFolder(to, from, recursive, false)))
		error = FileXtra::kFXFailure;
	pushResult(error);
}

void FileXtra4Xtra::m_fx_FolderToList(int nargs) {
	Datum result;
	const int error = FileXtra::listFolder(popPath(), result);
	pushValue(error, result);
}

FX4STUB(m_fx_VolumeSelectDialog, "There is no dialog for drives", FileXtra::kFXNoError, Common::String())

void FileXtra4Xtra::m_fx_VolumeExists(int nargs) {
	pushResult(FileXtra::checkDrive(popPath()));
}

static void pushSize(bool free) {
	const Common::String path = popPath();
	const int error = FileXtra::checkDrive(path);
	pushValue(error, error ? 0.0 : FileIOXtra::getDriveSize(FileIOXtra::getDriveType(path), free) * 1024.0);
}

void FileXtra4Xtra::m_fx_VolumeGetFreeBytes(int nargs) {
	pushSize(true);
}

void FileXtra4Xtra::m_fx_VolumeGetTotalBytes(int nargs) {
	pushSize(false);
}

static void checkCDROM(int failure) {
	const Common::String path = popPath();
	const int error = FileXtra::checkDrive(path);
	pushResult(error ? error : FileIOXtra::getDriveType(path) == FileIOXtra::kDriveCDROM ? FileXtra::kFXNoError : failure);
}

void FileXtra4Xtra::m_fx_VolumeIsCDROM(int nargs) {
	checkCDROM(FileXtra::kFXNoCDROM);
}

void FileXtra4Xtra::m_fx_VolumeIsRemovable(int nargs) {
	checkCDROM(kNotRemovable);
}

FX4STUB(m_fx_VolumeEject, "CDs stay in their drive", kNotEjected, 0)

void FileXtra4Xtra::m_fx_VolumesToList(int nargs) {
	pushValue(FileXtra::kFXNoError, FileXtra::listDrives("\\"));
}

void FileXtra4Xtra::m_fx_ErrorNumber(int nargs) {
	g_lingo->push(lastError);
}

void FileXtra4Xtra::m_fx_ErrorString(int nargs) {
	Common::String text = "Undetermined error";
	for (auto &it : errorTexts)
		if (it.number == lastError)
			text = it.text;
	g_lingo->push(text);
}

} // End of namespace Director
