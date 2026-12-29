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

#include "common/macresman.h"
#include "common/system.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/b/budapi.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/f/filextra.h"
#include "director/lingo/xtras/o/osutil.h"

/**************************************************
 *
 * USED IN:
 * Mission: Planet X
 * Starship Creator Warp II
 *
 **************************************************/

/*
-- xtra OSUtil
new object me
-- OSUtil --
* OSUtil * -- Displays this message.
* OSFileCreate string src -- return the creation date of a file
* OSFileModify string src -- return the modification date of a file
* OSFileBackup * -- Macintosh only
* OSResourceForkSize * --Macintosh only
* OSDataForkSize * -- Returns the Size of a File (on a Mac, there are Two parts to a file.)
* OSVolumeCreate string src --return the creation date of a volume using the ConstDate format
* OSVolumeModify string src --return the modification date of a volume using the ConstDate format
* OSVolumeBackup * -- Macintosh Only
* OSVolumeSize * -- Returns the Total Space on the Volume Selected.
* OSVolumeFree * -- Returns the Free space on the Volume Selected
* OSVolumeFiles string DrivePath -- Returns the Number of files contained on the Volume
* OSVolumeFolders string DrivePath -- Returns the Number of folders contained on the Volume
* OSVolumeList * -- Returns a list of the available Devices
* OSSpecialPath * -- Simulates some of the Special Paths available on the Macintosh with Windows equivilants
* OSRename string src,string newname -- Rename the Src to the NewName (src is a fullpath to a file/directory)
* OSDelete string srcFile -- Delete a file or EMPTY directory
* OSMove string srcpath,string dstpath-- Move a file/directory from the source path to the destination(Directories cannot be moved across volumes)
* OSGetFileInfo string aPath,* -- Returns the file type and the path to the application, which opens the specified file
* OSSetFileInfo * -- Macintosh Only, Windows this is accomplished by Renaming the file.
* OSGetFileFlags string fname,* -- Returns the attributes of a file as a string, if #list is passed as the second parameter, they are returned as a list
* OSSetFileFlagBundle * -- Macintosh Only
* OSSetFileFlagInvisible * -- PC =hidden
* OSSetFileFlagNameLocked * -- Macintosh Only
* OSSetFileFlagCustomIcon * -- Macintosh Only
* OSSetFileFlagBeenInited * -- Macintosh Only
* OSSetFileFlagArchive * -- PC Only
* OSSetFileFlagReadOnly * -- PC Only
* OSSetFileFlagSystem * -- PC Only
* OSGetComment * -- Macintosh Only (these are the comment window)
* OSSetComment * -- Macintosh Only (these are the comment window)
* OSCreateDir string src,string newname -- Create a new directory in the specified Directory
* OSIsDirectory string src -- Return true if the specified path is a Directory
* OSGetFileNamesinFolder string src,integer flag -- Return the files in a Directory, if flag=true show hidden files.
* OSResourceCopy string src ,string dst -- Copy the resource fork of a Macintosh file
* OSDataCopy string src,string dst -- Copy the data fork of a Macintosh file
* OSFileCopy string src, string dst -- Copy a file
* OSFlattenMovie * -- Macintosh Only
* OSIsPowerPC * -- Macintosh Only
* OSGestalt * -- Macintosh Only
* OSConstDate * -- Return the time and date in ConstDate Format.
* OSOwnerName * -- Get the name of the currently logged on User.
* OSMachineName * -- Get the name of the Computer.
* OSSelectVolume * -- Display a Dialog, to allow the user to Select a Volume
* OSSelectFolder * -- Display a Dialog, to allow the user to Select a Folder
* OSQTVersion * -- Return the Current Version of Quicktime Installed (< QT3.0)
* OSSMVersion * -- Macintosh Only
* OSUtilVersion * -- Returns the Current Version of OSUtil
* OSSelectFile * -- ([ListofExtensions], [ListofDescriptions]). Allows the User to Select a File, may be shortened using an Extension list PAIRED with a Description List.
* OSFlushEvents * -- Macintosh Only
* OSFlushEventsMask * -- Macintosh Only
* OSSetEventMask * -- Macintosh Only
* OSClearEventMask * -- Macintosh Only
* OSSetFileCreate * -- dstFile, (None,srcFile,[yyyy,mm,dd,hh,mm,ss) None with set the DestFile to the Current date and time
-- Specify a SrcFile will set the DstFile to the date and time of the SrcFile
-- Specifying YYYY,MM etc will set the details to those specified by the user.
* OSSetFileModify * -- dstFile, (None,srcFile,[yyyy,mm,dd,hh,mm,ss) None with set the DestFile to the Current date and time
-- Specify a SrcFile will set the DstFile to the date and time of the SrcFile
-- Specifying YYYY,MM etc will set the details to those specified by the user.
* OSSetFileBackup * -- Macintosh Only
* OSFontList * -- Returns the list of all fonts available
* OSSetScreenDump * -- Macintosh Only
* OSSearchTypeCreator * -- Macintosh Only
* OSSearchFileName * -- string StartPath,string Filename,integer partial,integer maxtofind,integer newsearch -- Search for files with Filename on volume, newsearch=true for a newsearch or false to continue.
* OSEject string DriveLetter -- Attempts to Eject the Specified drive
* OSGetDriverName string RootPath -- Returns the Type of Drive that is specified in Param1.
* OSStripDataFork * -- Macintosh Only, PC use OSDelete.
* OSStripResourceFork * -- Macintosh Only
* OSSetFileLock * -- Macintosh Only
* OSGetProcess * -- Returns the Process ID and Name of the current Application
* OSGetProcessList * -- Returns the Process ID and Name of all Current Applications
* OSKillProcess list ProcessInfo--Pass the 1st Item from the OSGetProcessList element you want to Kill
* OSPowerKey * -- Macintosh only
* OSVolumeSerialNumber * --Returns the Serial number from a Formatted Hard Disk
* OSToRegister *
* OSRegister *
 */

namespace Director {

const char *const OSUtilXtra::xlibName = "OSUtil";
const XlibFileDesc OSUtilXtra::fileNames[] = {
	{ "osutil",	nullptr },
	{ "osutilfat",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",	OSUtilXtra::m_new,	0, 0,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "OSUtil", OSUtilXtra::m_OSUtil, -1, 0, 500, HBLTIN },
	{ "OSFileCreate", OSUtilXtra::m_OSFileCreate, 1, 1, 500, HBLTIN },
	{ "OSFileModify", OSUtilXtra::m_OSFileModify, 1, 1, 500, HBLTIN },
	{ "OSFileBackup", OSUtilXtra::m_OSFileBackup, -1, 0, 500, HBLTIN },
	{ "OSResourceForkSize", OSUtilXtra::m_OSResourceForkSize, -1, 0, 500, HBLTIN },
	{ "OSDataForkSize", OSUtilXtra::m_OSDataForkSize, -1, 0, 500, HBLTIN },
	{ "OSVolumeCreate", OSUtilXtra::m_OSVolumeCreate, 1, 1, 500, HBLTIN },
	{ "OSVolumeModify", OSUtilXtra::m_OSVolumeModify, 1, 1, 500, HBLTIN },
	{ "OSVolumeBackup", OSUtilXtra::m_OSVolumeBackup, -1, 0, 500, HBLTIN },
	{ "OSVolumeSize", OSUtilXtra::m_OSVolumeSize, -1, 0, 500, HBLTIN },
	{ "OSVolumeFree", OSUtilXtra::m_OSVolumeFree, -1, 0, 500, HBLTIN },
	{ "OSVolumeFiles", OSUtilXtra::m_OSVolumeFiles, 1, 1, 500, HBLTIN },
	{ "OSVolumeFolders", OSUtilXtra::m_OSVolumeFolders, 1, 1, 500, HBLTIN },
	{ "OSVolumeList", OSUtilXtra::m_OSVolumeList, -1, 0, 500, HBLTIN },
	{ "OSSpecialPath", OSUtilXtra::m_OSSpecialPath, -1, 0, 500, HBLTIN },
	{ "OSRename", OSUtilXtra::m_OSRename, 2, 2, 500, HBLTIN },
	{ "OSDelete", OSUtilXtra::m_OSDelete, 1, 1, 500, HBLTIN },
	{ "OSMove", OSUtilXtra::m_OSMove, 2, 2, 500, HBLTIN },
	{ "OSGetFileInfo", OSUtilXtra::m_OSGetFileInfo, -1, 0, 500, HBLTIN },
	{ "OSSetFileInfo", OSUtilXtra::m_OSSetFileInfo, -1, 0, 500, HBLTIN },
	{ "OSGetFileFlags", OSUtilXtra::m_OSGetFileFlags, -1, 0, 500, HBLTIN },
	{ "OSSetFileFlagBundle", OSUtilXtra::m_OSSetFileFlagBundle, -1, 0, 500, HBLTIN },
	{ "OSSetFileFlagInvisible", OSUtilXtra::m_OSSetFileFlagInvisible, -1, 0, 500, HBLTIN },
	{ "OSSetFileFlagNameLocked", OSUtilXtra::m_OSSetFileFlagNameLocked, -1, 0, 500, HBLTIN },
	{ "OSSetFileFlagCustomIcon", OSUtilXtra::m_OSSetFileFlagCustomIcon, -1, 0, 500, HBLTIN },
	{ "OSSetFileFlagBeenInited", OSUtilXtra::m_OSSetFileFlagBeenInited, -1, 0, 500, HBLTIN },
	{ "OSSetFileFlagArchive", OSUtilXtra::m_OSSetFileFlagArchive, -1, 0, 500, HBLTIN },
	{ "OSSetFileFlagReadOnly", OSUtilXtra::m_OSSetFileFlagReadOnly, -1, 0, 500, HBLTIN },
	{ "OSSetFileFlagSystem", OSUtilXtra::m_OSSetFileFlagSystem, -1, 0, 500, HBLTIN },
	{ "OSGetComment", OSUtilXtra::m_OSGetComment, -1, 0, 500, HBLTIN },
	{ "OSSetComment", OSUtilXtra::m_OSSetComment, -1, 0, 500, HBLTIN },
	{ "OSCreateDir", OSUtilXtra::m_OSCreateDir, 2, 2, 500, HBLTIN },
	{ "OSIsDirectory", OSUtilXtra::m_OSIsDirectory, 1, 1, 500, HBLTIN },
	{ "OSGetFileNamesinFolder", OSUtilXtra::m_OSGetFileNamesinFolder, 2, 2, 500, HBLTIN },
	{ "OSResourceCopy", OSUtilXtra::m_OSResourceCopy, 2, 2, 500, HBLTIN },
	{ "OSDataCopy", OSUtilXtra::m_OSDataCopy, 2, 2, 500, HBLTIN },
	{ "OSFileCopy", OSUtilXtra::m_OSFileCopy, 2, 2, 500, HBLTIN },
	{ "OSFlattenMovie", OSUtilXtra::m_OSFlattenMovie, -1, 0, 500, HBLTIN },
	{ "OSIsPowerPC", OSUtilXtra::m_OSIsPowerPC, -1, 0, 500, HBLTIN },
	{ "OSGestalt", OSUtilXtra::m_OSGestalt, -1, 0, 500, HBLTIN },
	{ "OSConstDate", OSUtilXtra::m_OSConstDate, -1, 0, 500, HBLTIN },
	{ "OSOwnerName", OSUtilXtra::m_OSOwnerName, -1, 0, 500, HBLTIN },
	{ "OSMachineName", OSUtilXtra::m_OSMachineName, -1, 0, 500, HBLTIN },
	{ "OSSelectVolume", OSUtilXtra::m_OSSelectVolume, -1, 0, 500, HBLTIN },
	{ "OSSelectFolder", OSUtilXtra::m_OSSelectFolder, -1, 0, 500, HBLTIN },
	{ "OSQTVersion", OSUtilXtra::m_OSQTVersion, -1, 0, 500, HBLTIN },
	{ "OSSMVersion", OSUtilXtra::m_OSSMVersion, -1, 0, 500, HBLTIN },
	{ "OSUtilVersion", OSUtilXtra::m_OSUtilVersion, -1, 0, 500, HBLTIN },
	{ "OSSelectFile", OSUtilXtra::m_OSSelectFile, -1, 0, 500, HBLTIN },
	{ "OSFlushEvents", OSUtilXtra::m_OSFlushEvents, -1, 0, 500, HBLTIN },
	{ "OSFlushEventsMask", OSUtilXtra::m_OSFlushEventsMask, -1, 0, 500, HBLTIN },
	{ "OSSetEventMask", OSUtilXtra::m_OSSetEventMask, -1, 0, 500, HBLTIN },
	{ "OSClearEventMask", OSUtilXtra::m_OSClearEventMask, -1, 0, 500, HBLTIN },
	{ "OSSetFileCreate", OSUtilXtra::m_OSSetFileCreate, -1, 0, 500, HBLTIN },
	{ "OSSetFileModify", OSUtilXtra::m_OSSetFileModify, -1, 0, 500, HBLTIN },
	{ "OSSetFileBackup", OSUtilXtra::m_OSSetFileBackup, -1, 0, 500, HBLTIN },
	{ "OSFontList", OSUtilXtra::m_OSFontList, -1, 0, 500, HBLTIN },
	{ "OSSetScreenDump", OSUtilXtra::m_OSSetScreenDump, -1, 0, 500, HBLTIN },
	{ "OSSearchTypeCreator", OSUtilXtra::m_OSSearchTypeCreator, -1, 0, 500, HBLTIN },
	{ "OSSearchFileName", OSUtilXtra::m_OSSearchFileName, -1, 0, 500, HBLTIN },
	{ "OSEject", OSUtilXtra::m_OSEject, 1, 1, 500, HBLTIN },
	{ "OSGetDriverName", OSUtilXtra::m_OSGetDriverName, 1, 1, 500, HBLTIN },
	{ "OSStripDataFork", OSUtilXtra::m_OSStripDataFork, -1, 0, 500, HBLTIN },
	{ "OSStripResourceFork", OSUtilXtra::m_OSStripResourceFork, -1, 0, 500, HBLTIN },
	{ "OSSetFileLock", OSUtilXtra::m_OSSetFileLock, -1, 0, 500, HBLTIN },
	{ "OSGetProcess", OSUtilXtra::m_OSGetProcess, -1, 0, 500, HBLTIN },
	{ "OSGetProcessList", OSUtilXtra::m_OSGetProcessList, -1, 0, 500, HBLTIN },
	{ "OSKillProcess", OSUtilXtra::m_OSKillProcess, 1, 1, 500, HBLTIN },
	{ "OSPowerKey", OSUtilXtra::m_OSPowerKey, -1, 0, 500, HBLTIN },
	{ "OSVolumeSerialNumber", OSUtilXtra::m_OSVolumeSerialNumber, -1, 0, 500, HBLTIN },
	{ "OSToRegister", OSUtilXtra::m_OSToRegister, -1, 0, 500, HBLTIN },
	{ "OSRegister", OSUtilXtra::m_OSRegister, -1, 0, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

// Results on a Macintosh are its error numbers
enum {
	kNoError = 0,
	kNoSuchVolume = -35,
	kNoSuchFile = -43,
	kFolderNotEmpty = -47,
	kDuplicateName = -48,
	kLocked = -44,
	kNoFork = -39,
	kUnknownSelector = -5551,
	kMacintoshOnly = -99999
};

static uint searchPosition = 0;

OSUtilXtraObject::OSUtilXtraObject(ObjectType objType) : Object<OSUtilXtraObject>("OSUtil") {
	_objType = objType;
}

bool OSUtilXtraObject::hasProp(const Common::String &propName) {
	return propName == "name";
}

Datum OSUtilXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(OSUtilXtra::xlibName);
	warning("OSUtilXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void OSUtilXtra::open(ObjectType type, const Common::Path &path) {
	OSUtilXtraObject::initMethods(xlibMethods);
	OSUtilXtraObject *xobj = new OSUtilXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
	searchPosition = 0;
}

void OSUtilXtra::close(ObjectType type) {
	OSUtilXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void OSUtilXtra::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

static bool isWindows() {
	return g_director->getPlatform() == Common::kPlatformWindows;
}

// Arguments which are not given are void
static Common::Array<Datum> popArgs(int nargs, int count) {
	Common::Array<Datum> args(MAX(nargs, count));
	while (nargs--)
		args[nargs] = g_lingo->pop();
	return args;
}

static Common::String popPath(int nargs) {
	return popArgs(nargs, 1)[0].asString();
}

static int checkPath(const Common::String &path) {
	return FileIOXtra::fileExists(path) || FileIOXtra::folderExists(path) ? kNoError : kNoSuchFile;
}

static Common::String getName(const Common::String &path) {
	Common::String name = path;
	if (name.hasSuffix(Common::String(g_director->_dirSeparator)))
		name.deleteLastChar();
	return name.substr(FileIOXtra::getFolderOf(name).size());
}

#define OSSTUB(name, description, windowsValue, macValue) \
	void OSUtilXtra::name(int nargs) { \
		g_lingo->printSTUBWithArglist("OSUtilXtra::" #name, nargs); \
		warning("STUB: OSUtilXtra::" #name ": " description); \
		g_lingo->dropStack(nargs); \
		g_lingo->push(isWindows() ? Datum(windowsValue) : Datum(macValue)); \
	}

// Nothing is missing on Windows, where these return only an error
#define OSMACSTUB(name, description, macValue) \
	void OSUtilXtra::name(int nargs) { \
		if (!isWindows()) \
			warning("STUB: OSUtilXtra::" #name ": " description); \
		g_lingo->dropStack(nargs); \
		g_lingo->push(isWindows() ? Datum(kMacintoshOnly) : Datum(macValue)); \
	}

// The same for changes of an existing file
#define OSMACFILESTUB(name, description) \
	void OSUtilXtra::name(int nargs) { \
		const Common::String path = popPath(nargs); \
		if (!isWindows()) \
			warning("STUB: OSUtilXtra::" #name "(\"%s\"): " description, path.c_str()); \
		g_lingo->push(isWindows() ? (int)kMacintoshOnly : checkPath(path)); \
	}

OSSTUB(m_OSUtil, "The list of handlers is not shown", Datum(), Datum())

static Common::String formatDate(const TimeDate &date) {
	return Common::String::format("%04d/%02d/%02d,%02d:%02d:%02d", date.tm_year + 1900, date.tm_mon + 1, date.tm_mday,
			date.tm_hour, date.tm_min, date.tm_sec);
}

static Common::String getNow() {
	TimeDate now;
	g_system->getTimeAndDate(now);
	return formatDate(now);
}

static void pushFileDate(int nargs) {
	const Common::String path = popPath(nargs);
	const int error = isWindows() ? (int)kNoError : checkPath(path);
	if (!error)
		warning("STUB: OSUtilXtra: The date of \"%s\" is not known, it is now", path.c_str());
	g_lingo->push(error ? Datum(error) : Datum(getNow()));
}

void OSUtilXtra::m_OSFileCreate(int nargs) {
	pushFileDate(nargs);
}

void OSUtilXtra::m_OSFileModify(int nargs) {
	pushFileDate(nargs);
}

// This is how a Macintosh says never
static void pushBackupDate(int nargs) {
	const Common::String path = popPath(nargs);
	const int error = isWindows() ? (int)kMacintoshOnly : checkPath(path);
	g_lingo->push(error ? Datum(error) : Datum(Common::String("1904/01/01,00:00:00")));
}

void OSUtilXtra::m_OSFileBackup(int nargs) {
	pushBackupDate(nargs);
}

void OSUtilXtra::m_OSResourceForkSize(int nargs) {
	const Common::String path = popPath(nargs);
	Common::MacResManager resFork;
	int size = 0;
	if (!isWindows() && FileIOXtra::fileExists(path) && resFork.open(findPath(path)) && resFork.hasResFork())
		size = resFork.getResForkDataSize();
	g_lingo->push(size);
}

void OSUtilXtra::m_OSDataForkSize(int nargs) {
	const int size = FileIOXtra::getFileSize(popPath(nargs));
	g_lingo->push(isWindows() ? size : MAX(size, 0));
}

OSMACSTUB(m_OSVolumeCreate, "The date of the disk is not known, it is now", getNow())
OSMACSTUB(m_OSVolumeModify, "The date of the disk is not known, it is now", getNow())

void OSUtilXtra::m_OSVolumeBackup(int nargs) {
	pushBackupDate(nargs);
}

// "C:\" of all what is on the drive
static Common::String popDrive(int nargs) {
	const Common::String path = popPath(nargs);
	return isWindows() ? FileIOXtra::addSeparator(path.substr(0, 3)) : path;
}

static void pushVolumeSize(int nargs, bool free) {
	const Common::String drive = popDrive(nargs);
	if (isWindows())
		g_lingo->push(FileIOXtra::getDriveSize(FileIOXtra::getDriveType(drive), free) * 1024);
	else
		g_lingo->push(FileXtra::checkDrive(drive) ? (int)kNoSuchVolume : FileIOXtra::getDriveSize(FileIOXtra::kDriveFixed, free) * 1024);
}

void OSUtilXtra::m_OSVolumeSize(int nargs) {
	pushVolumeSize(nargs, false);
}

void OSUtilXtra::m_OSVolumeFree(int nargs) {
	pushVolumeSize(nargs, true);
}

void OSUtilXtra::m_OSVolumeFiles(int nargs) {
	g_lingo->push((int)FileIOXtra::listAllFiles(popDrive(nargs)).size());
}

static int countFolders(const Common::String &folder) {
	int count = 0;
	for (auto &it : FileIOXtra::listFolders(folder))
		count += 1 + countFolders(FileIOXtra::addSeparator(folder) + it);
	return count;
}

void OSUtilXtra::m_OSVolumeFolders(int nargs) {
	g_lingo->push(countFolders(popDrive(nargs)));
}

void OSUtilXtra::m_OSVolumeList(int nargs) {
	g_lingo->dropStack(nargs);
	Common::String result;
	const Datum drives = FileXtra::listDrives("");
	for (auto &it : drives.u.farr->arr)
		result += it.asString() + "\r";
	g_lingo->push(result);
}

void OSUtilXtra::m_OSSpecialPath(int nargs) {
	static const struct {
		const char *selector;
		int windowsFolder;	// CSIDL, -1 without one
		const char *macFolder;
	} folders[] = {
		{ "desk",	0,	"Desktop Folder" },
		{ "font",	20,	"System Folder:Fonts" },
		{ "amnu",	11,	"System Folder:Apple Menu Items" },
		{ "strt",	7,	"System Folder:Startup Items" },
		{ "macs",	36,	"System Folder" },
		{ "extn",	37,	"System Folder:Extensions" },
		{ "pref",	37,	"System Folder:Preferences" },
		{ "ctrl",	-1,	"System Folder:Control Panels" },
		{ "shdf",	-1,	"System Folder:Shutdown Items" },
		{ "prnt",	-1,	"System Folder:PrintMonitor Documents" },
		{ "temp",	-1,	"Temporary Items" },
		{ "trsh",	-1,	"Trash" }
	};

	const Common::String selector = popPath(nargs).substr(0, 4);
	for (auto &it : folders) {
		if (selector != it.selector)
			continue;

		Common::String path = isWindows() ? FileIOXtra::getSpecialFolder(it.windowsFolder) : Common::String("Macintosh HD:") + it.macFolder;
		if (path.hasSuffix("\\"))
			path.deleteLastChar();
		g_lingo->push(path);
		return;
	}

	g_lingo->push(isWindows() ? Datum(Common::String()) : Datum(kNoSuchFile));
}

static int movePath(const Common::String &from, const Common::String &to) {
	const int error = checkPath(from);
	if (error || from.equalsIgnoreCase(to))
		return error;
	if (!checkPath(to))
		return kDuplicateName;
	const bool moved = FileIOXtra::fileExists(from) ? FileIOXtra::moveFile(from, to) : FileIOXtra::moveFolder(from, to);
	return moved ? kNoError : kLocked;
}

void OSUtilXtra::m_OSRename(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	const Common::String path = g_lingo->pop().asString();
	const Common::String folder = path.substr(0, path.size() - MIN<size_t>(path.size(), getName(path).size() + (path.lastChar() == g_director->_dirSeparator ? 1 : 0)));
	const int error = name.empty() ? (int)kNoSuchFile : movePath(path, folder + name);
	g_lingo->push(isWindows() && error ? 1 : error);
}

void OSUtilXtra::m_OSDelete(int nargs) {
	const Common::String path = popPath(nargs);
	int error = checkPath(path);
	if (!error && FileIOXtra::fileExists(path))
		error = FileIOXtra::deleteFile(path) ? kNoError : kLocked;
	else if (!error && (!FileIOXtra::listFiles(path).empty() || !FileIOXtra::listFolders(path).empty()))
		error = kFolderNotEmpty;
	else if (!error)
		error = FileIOXtra::deleteFolder(path) ? kNoError : kLocked;

	g_lingo->push(isWindows() ? (error ? 0 : 1) : error);
}

void OSUtilXtra::m_OSMove(int nargs) {
	const Common::String folder = g_lingo->pop().asString();
	const Common::String path = g_lingo->pop().asString();
	const int error = FileIOXtra::folderExists(folder) ? movePath(path, FileIOXtra::addSeparator(folder) + getName(path)) : (int)kNoSuchFile;
	g_lingo->push(isWindows() && error ? 1 : error);
}

// Files made by a movie have none
static bool getFinderInfo(const Common::String &path, Common::MacFinderInfo &info) {
	return FileIOXtra::fileExists(path) && Common::MacResManager::getFileFinderInfo(findPath(path), info);
}

// The type and the creator, on Windows the type and the program which opens it
void OSUtilXtra::m_OSGetFileInfo(int nargs) {
	const Common::String path = popPath(nargs);
	if (isWindows()) {
		warning("STUB: OSUtilXtra::m_OSGetFileInfo(\"%s\"): There are no other programs", path.c_str());
		g_lingo->push(Common::String());
		return;
	}

	if (!FileIOXtra::fileExists(path)) {
		g_lingo->push(kNoSuchFile);
		return;
	}

	Common::MacFinderInfo info;
	const bool hasInfo = getFinderInfo(path, info);
	g_lingo->push(hasInfo ? Common::tag2string(info.type) + "," + Common::tag2string(info.creator) : Common::String("????,????"));
}

OSMACFILESTUB(m_OSSetFileInfo, "The type is not changed")

void OSUtilXtra::m_OSGetFileFlags(int nargs) {
	static const struct {
		int flag;
		const char *name;
	} finderFlags[] = {
		{ Common::MacFinderInfo::kFinderFlagAlias,		"IsAlias" },
		{ Common::MacFinderInfo::kFinderFlagInvisible,	"Invisible" },
		{ Common::MacFinderInfo::kFinderFlagBundle,		"HasBundle" },
		{ Common::MacFinderInfo::kFinderFlagNameLocked,	"NameLocked" },
		{ Common::MacFinderInfo::kFinderFlagStationery,	"IsStationery" },
		{ Common::MacFinderInfo::kFinderFlagCustomIcon,	"HasCustomIcon" },
		{ Common::MacFinderInfo::kFinderFlagInited,		"HasBeenInited" },
		{ Common::MacFinderInfo::kFinderFlagShared,		"IsShared" },
		{ 1,											"IsOnDesk" }
	};

	const Common::Array<Datum> args = popArgs(nargs, 2);
	const Common::String path = args[0].asString();
	const int error = checkPath(path);
	if (error) {
		g_lingo->push(error);
		return;
	}

	Datum list = newList();
	Common::Array<Datum> &flags = list.u.farr->arr;
	Common::MacFinderInfo info;
	if (isWindows()) {
		// What the files of a hard disk and of a CD usually have
		if (FileIOXtra::fileExists(path))
			flags.push_back(Common::String(FileIOXtra::getDriveType(path) == FileIOXtra::kDriveCDROM ? "ReadOnly" : "Archive"));
		if (args[1].type == SYMBOL && args[1].u.s->equalsIgnoreCase("list")) {
			g_lingo->push(list);
			return;
		}
	} else if (getFinderInfo(path, info)) {
		for (auto &it : finderFlags)
			if (info.flags & it.flag)
				flags.push_back(Common::String(it.name));
	}

	Common::String result;
	for (auto &it : flags)
		result += (result.empty() ? "" : ",") + it.asString();
	g_lingo->push(result);
}

OSMACFILESTUB(m_OSSetFileFlagBundle, "The flag is not changed")
OSMACFILESTUB(m_OSSetFileFlagNameLocked, "The flag is not changed")
OSMACFILESTUB(m_OSSetFileFlagCustomIcon, "The flag is not changed")
OSMACFILESTUB(m_OSSetFileFlagBeenInited, "The flag is not changed")

// Without a result on Windows if the file is there
static void setFlag(int nargs, const char *flag) {
	const Common::String path = popPath(nargs);
	const int error = checkPath(path);
	warning("STUB: OSUtilXtra: The flag %s of \"%s\" is not changed", flag, path.c_str());
	g_lingo->push(isWindows() && !error ? Datum() : Datum(error));
}

void OSUtilXtra::m_OSSetFileFlagInvisible(int nargs) {
	setFlag(nargs, "Invisible");
}

void OSUtilXtra::m_OSSetFileFlagArchive(int nargs) {
	setFlag(nargs, "Archive");
}

void OSUtilXtra::m_OSSetFileFlagReadOnly(int nargs) {
	setFlag(nargs, "ReadOnly");
}

void OSUtilXtra::m_OSSetFileFlagSystem(int nargs) {
	setFlag(nargs, "System");
}

OSMACSTUB(m_OSGetComment, "The comments of files are not known", Common::String())
OSMACFILESTUB(m_OSSetComment, "The comment is not changed")

void OSUtilXtra::m_OSCreateDir(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	const Common::String folder = g_lingo->pop().asString();
	const bool created = FileIOXtra::createFolder(FileIOXtra::addSeparator(folder) + name);
	g_lingo->push(created || isWindows() ? kNoError : kLocked);
}

void OSUtilXtra::m_OSIsDirectory(int nargs) {
	const Common::String path = popPath(nargs);
	if (checkPath(path))
		g_lingo->push(isWindows() ? -1 : (int)kNoSuchFile);
	else
		g_lingo->push(FileIOXtra::fileExists(path) ? 0 : 1);
}

// The second argument asks for hidden files, too
void OSUtilXtra::m_OSGetFileNamesinFolder(int nargs) {
	g_lingo->pop();
	const Common::String folder = g_lingo->pop().asString();
	if (!isWindows() && !FileIOXtra::folderExists(folder)) {
		g_lingo->push(kNoSuchFile);
		return;
	}

	Common::StringArray names;
	for (auto &it : FileIOXtra::listFolders(folder))
		names.push_back(it + g_director->_dirSeparator);
	names.push_back(FileIOXtra::listFiles(folder));
	FileIOXtra::sortNames(names);
	Common::String result;
	for (auto &it : names)
		result += it + "\r";

	// Only a Macintosh has one after the last name
	if (isWindows() && !result.empty())
		result.deleteLastChar();
	g_lingo->push(result);
}

static void copyPath(int nargs) {
	const Common::String to = g_lingo->pop().asString();
	const Common::String from = g_lingo->pop().asString();
	int error = kNoSuchFile;
	if (FileIOXtra::fileExists(from))
		error = FileIOXtra::copyFile(from, to) ? kNoError : kLocked;
	if (error)
		warning("OSUtilXtra: Cannot copy \"%s\" to \"%s\"", from.c_str(), to.c_str());
	g_lingo->push(isWindows() ? Datum() : Datum(error));
}

// Files have no forks on Windows
void OSUtilXtra::m_OSResourceCopy(int nargs) {
	if (isWindows()) {
		copyPath(nargs);
		return;
	}
	warning("STUB: OSUtilXtra::m_OSResourceCopy: Saved files have no resource fork");
	g_lingo->dropStack(nargs);
	g_lingo->push(kNoFork);
}

void OSUtilXtra::m_OSDataCopy(int nargs) {
	copyPath(nargs);
}

void OSUtilXtra::m_OSFileCopy(int nargs) {
	copyPath(nargs);
}

OSMACFILESTUB(m_OSFlattenMovie, "QuickTime movies are not written")

void OSUtilXtra::m_OSIsPowerPC(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(isWindows() ? (int)kMacintoshOnly : 1);
}

// The selectors which tell about the computer
void OSUtilXtra::m_OSGestalt(int nargs) {
	const Common::String selector = popPath(nargs);
	if (isWindows()) {
		g_lingo->push(kMacintoshOnly);
	} else if (selector == "sysv") {
		g_lingo->push(0x0760);
	} else if (selector == "sysa") {
		g_lingo->push(2);	// PowerPC
	} else if (selector == "mach") {
		g_lingo->push(g_director->_machineType);
	} else if (selector == "qtim") {
		g_lingo->push(0x04008000);
	} else if (selector == "ram ") {
		g_lingo->push(64 * 1024 * 1024);
	} else {
		warning("STUB: OSUtilXtra::m_OSGestalt: Unknown selector '%s'", selector.c_str());
		g_lingo->push(kUnknownSelector);
	}
}

void OSUtilXtra::m_OSConstDate(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(getNow());
}

void OSUtilXtra::m_OSOwnerName(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Common::String("ScummVM"));
}

void OSUtilXtra::m_OSMachineName(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Common::String("SCUMMVM"));
}

// As if they were cancelled
OSSTUB(m_OSSelectVolume, "There is no dialog for disks", Common::String(), 0)
OSSTUB(m_OSSelectFolder, "There is no dialog for folders", Common::String("\\"), 0)

// 4.0.0, as QTSupport
void OSUtilXtra::m_OSQTVersion(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Common::String(isWindows() ? "4.000" : "4.00"));
}

void OSUtilXtra::m_OSSMVersion(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(isWindows() ? Datum(kMacintoshOnly) : Datum(Common::String("3.3")));
}

void OSUtilXtra::m_OSUtilVersion(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Common::String(isWindows() ? "2.5.0.32.6" : "2.15"));
}

// Lists of endings and of their descriptions, on a Macintosh of file types
void OSUtilXtra::m_OSSelectFile(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs, 2);
	Common::String mask;
	if (isWindows() && args[0].type == ARRAY) {
		if (args[1].type == ARRAY && args[1].u.farr->arr.size() != args[0].u.farr->arr.size()) {
			g_lingo->push(Common::String("Invalid Argument count"));
			return;
		}

		for (auto &it : args[0].u.farr->arr) {
			const Common::String ending = it.asString();
			mask += "*." + ending.substr(ending.rfind('.') + 1) + "|";
		}
	}

	const Common::String path = FileIOXtra::selectFile(false, "", "", mask);
	g_lingo->push(path.empty() && !isWindows() ? Datum(0) : Datum(path));
}

static void flushEvents(int nargs) {
	g_lingo->dropStack(nargs);
	if (!isWindows())
		g_director->flushInputEvents();
	g_lingo->push(isWindows() ? Datum(kMacintoshOnly) : Datum());
}

void OSUtilXtra::m_OSFlushEvents(int nargs) {
	flushEvents(nargs);
}

// shortcut: takes all events, not only those of the mask, no known movie calls it
void OSUtilXtra::m_OSFlushEventsMask(int nargs) {
	flushEvents(nargs);
}

OSMACSTUB(m_OSSetEventMask, "All events arrive", Datum())
OSMACSTUB(m_OSClearEventMask, "All events arrive", Datum())

static void setFileDate(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs, 2);
	const Common::String path = args[0].asString();
	if (isWindows() && args[1].type == ARRAY && args[1].u.farr->arr.size() != 6)
		warning("OSUtilXtra: A date needs six numbers");
	warning("STUB: OSUtilXtra: The date of \"%s\" is not changed", path.c_str());
	g_lingo->push(isWindows() ? Datum() : Datum(checkPath(path)));
}

void OSUtilXtra::m_OSSetFileCreate(int nargs) {
	setFileDate(nargs);
}

void OSUtilXtra::m_OSSetFileModify(int nargs) {
	setFileDate(nargs);
}

OSMACFILESTUB(m_OSSetFileBackup, "The date is not changed")

void OSUtilXtra::m_OSFontList(int nargs) {
	static const char *const macFonts[] = { "Chicago", "Courier", "Geneva", "Helvetica", "Monaco", "New York", "Palatino", "Symbol", "Times" };
	if (isWindows()) {
		BudAPIXtra::m_baFontList(nargs);
		return;
	}

	g_lingo->dropStack(nargs);
	Datum list = newList();
	for (auto &it : macFonts)
		list.u.farr->arr.push_back(Common::String(it));
	g_lingo->push(list);
}

OSMACSTUB(m_OSSetScreenDump, "There are no pictures of the screen by keys", Datum())

// Full paths. Without a new search it goes on after the last file which was found.
template<class T>
static void searchFiles(const Common::Array<Datum> &args, T matches) {
	const int count = args[3].asInt();
	if (args[4].asInt())
		searchPosition = 0;
	Datum list = newList();
	const Common::StringArray files = FileIOXtra::listAllFiles(args[0].asString());
	for (; searchPosition < files.size() && (int)list.u.farr->arr.size() < count; searchPosition++)
		if (matches(files[searchPosition]))
			list.u.farr->arr.push_back(files[searchPosition]);

	g_lingo->push(list);
}

// Folder, type, creator, maximum and if it is a new search. Other than four characters fit everything.
void OSUtilXtra::m_OSSearchTypeCreator(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs, 5);
	if (isWindows()) {
		g_lingo->push(kMacintoshOnly);
		return;
	}

	const Common::String type = args[1].asString(), creator = args[2].asString();
	searchFiles(args, [&](const Common::String &path) {
		Common::MacFinderInfo info;
		return getFinderInfo(path, info) && (type.size() != 4 || type == Common::tag2string(info.type)) &&
				(creator.size() != 4 || creator == Common::tag2string(info.creator));
	});
}

// Folder, name, if a part of the name is enough, maximum and if it is a new search
void OSUtilXtra::m_OSSearchFileName(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs, 5);
	Common::String name = args[1].asString();
	name.toLowercase();

	const bool isPart = args[2].asInt() != 0;
	searchFiles(args, [&](const Common::String &path) {
		Common::String found = getName(path);
		found.toLowercase();
		return isPart ? found.contains(name) : found == name;
	});
}

OSSTUB(m_OSEject, "CDs stay in their drive", Datum(), Datum())

void OSUtilXtra::m_OSGetDriverName(int nargs) {
	const Common::String path = popDrive(nargs);

	// The disk of a movie is its CD on a Macintosh, as there is only one
	if (!isWindows()) {
		g_lingo->push(Common::String(".AppleCD"));
		return;
	}

	const FileIOXtra::DriveType type = FileIOXtra::getDriveType(path);
	g_lingo->push(Common::String(type == FileIOXtra::kDriveFixed ? "FIXED: The disk cannot be removed from the drive." :
			type == FileIOXtra::kDriveCDROM ? "CDROM: The drive is a CD-ROM drive." : "NOROOT: The root directory does not exist."));
}

OSMACFILESTUB(m_OSStripDataFork, "The file is not changed")
OSMACFILESTUB(m_OSStripResourceFork, "The file is not changed")
OSMACFILESTUB(m_OSSetFileLock, "The file is not changed")

// The movie is the only program: its number, name and path, on a Macintosh its name
static Datum getProcess() {
	const Common::String name = "ScummVM";
	if (!isWindows())
		return Datum(name);

	Datum number = newList(), process = newList();
	number.u.farr->arr.push_back(0);
	number.u.farr->arr.push_back(1);
	process.u.farr->arr.push_back(number);
	process.u.farr->arr.push_back(name);
	process.u.farr->arr.push_back(g_director->getCurrentAbsolutePath());

	return process;
}

void OSUtilXtra::m_OSGetProcess(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(getProcess());
}

void OSUtilXtra::m_OSGetProcessList(int nargs) {
	g_lingo->dropStack(nargs);
	Datum list = newList();
	list.u.farr->arr.push_back(getProcess());
	g_lingo->push(list);
}

OSSTUB(m_OSKillProcess, "Other programs are not stopped", Datum(), Datum())

void OSUtilXtra::m_OSPowerKey(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(isWindows() ? (int)kMacintoshOnly : 1);
}

OSSTUB(m_OSVolumeSerialNumber, "The number of the disk is not known", 0, 0)

void OSUtilXtra::m_OSToRegister(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(1);
}

void OSUtilXtra::m_OSRegister(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(1);
}

} // End of namespace Director
