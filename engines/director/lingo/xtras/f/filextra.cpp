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

/**************************************************
 *
 * USED IN:
 * I Spy
 * Loewenzahn 2 / 3 / 4 / 5 / 7 / 8 / Adventskalender / Spielebox
 * TKKG 7 / 8 / 9 / 10
 * Oscar the Balloonist Discovers the Sea
 * Ich sehe was...
 *
 **************************************************/

/*
-- xtra FileXtra
-- FileXtra v2.0.4 of 18-Apr-97 by Kent Kersten
-- Copyright (c) 1996-97 Little Planet Publishing
-- For updates see http://www.littleplanet.com/kent/kent.html
-- Contact the author at kent@littleplanet.com
-- This no-charge Xtra may be freely distributed as long as it is
-- accompanied by its documentation and sample movie.
--
-- Drive Functions --
* DriveExists string driveName
* DrivesToList
* DriveFreeSpace string driveName
* DriveIsCDROM string driveName
--
-- File Functions --
* FileOpenDialog string initialDir, string filtStr, string dlogTitle, Boolean createPrompt, Boolean fileMustExist
* FileSaveAsDialog string initialDir, string filename, string dlogTitle, Boolean overwritePrompt
* FileExists string fileName
* RenameFile string oldName, string newName
* DeleteFile string fileName
* CopyFile string fromFName, string toFName
* GetFileModDate string fileName
--
-- Directory Functions --
* DirectoryExists string dirName
* CreateDirectory string dirName
* DeleteDirectory string dirName
* XDeleteDirectory string dirName
* CopyDirectory string fromDirName, string toDirName
* XCopyDirectory string fromDirName, string toDirName
* DirectoryToList string dirName

 */

namespace Director {

const char *FileXtra::xlibName = "FileXtra";
const XlibFileDesc FileXtra::fileNames[] = {
	{ "filextra",   nullptr },
	{ nullptr,        nullptr },
};

static const MethodProto xlibMethods[] = {

	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "DriveExists", FileXtra::m_DriveExists, 1, 1, 500, HBLTIN },
	{ "DrivesToList", FileXtra::m_DrivesToList, 0, 0, 500, HBLTIN },
	{ "DriveFreeSpace", FileXtra::m_DriveFreeSpace, 1, 1, 500, HBLTIN },
	{ "DriveIsCDROM", FileXtra::m_DriveIsCDROM, 1, 1, 500, HBLTIN },
	{ "FileOpenDialog", FileXtra::m_FileOpenDialog, 5, 5, 500, HBLTIN },
	{ "FileSaveAsDialog", FileXtra::m_FileSaveAsDialog, 4, 4, 500, HBLTIN },
	{ "FileExists", FileXtra::m_FileExists, 1, 1, 500, HBLTIN },
	{ "RenameFile", FileXtra::m_RenameFile, 2, 2, 500, HBLTIN },
	{ "DeleteFile", FileXtra::m_DeleteFile, 1, 1, 500, HBLTIN },
	{ "CopyFile", FileXtra::m_CopyFile, 2, 2, 500, HBLTIN },
	{ "GetFileModDate", FileXtra::m_GetFileModDate, 1, 1, 500, HBLTIN },
	{ "DirectoryExists", FileXtra::m_DirectoryExists, 1, 1, 500, HBLTIN },
	{ "CreateDirectory", FileXtra::m_CreateDirectory, 1, 1, 500, HBLTIN },
	{ "DeleteDirectory", FileXtra::m_DeleteDirectory, 1, 1, 500, HBLTIN },
	{ "XDeleteDirectory", FileXtra::m_XDeleteDirectory, 1, 1, 500, HBLTIN },
	{ "CopyDirectory", FileXtra::m_CopyDirectory, 2, 2, 500, HBLTIN },
	{ "XCopyDirectory", FileXtra::m_XCopyDirectory, 2, 2, 500, HBLTIN },
	{ "DirectoryToList", FileXtra::m_DirectoryToList, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

FileXtraObject::FileXtraObject(ObjectType ObjectType) : Object<FileXtraObject>("FileXtra") {
	_objType = ObjectType;
}

bool FileXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum FileXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(FileXtra::xlibName);
	warning("FileXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void FileXtra::open(ObjectType type, const Common::Path &path) {
	FileXtraObject::initMethods(xlibMethods);
	FileXtraObject *xobj = new FileXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void FileXtra::close(ObjectType type) {
	FileXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void FileXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Paths without a drive are not accepted. On a Mac, they start with the name of a disk.
int FileXtra::checkDrive(const Common::String &path) {
	if (g_director->getPlatform() != Common::kPlatformWindows)
		return path.empty() ? kFXNoVolume : kFXNoError;
	return path.size() < 2 || FileIOXtra::getDriveType(path) == FileIOXtra::kDriveMissing ? kFXNoVolume : kFXNoError;
}

int FileXtra::checkFile(const Common::String &path) {
	const int error = checkDrive(path);
	if (error)
		return error;
	return FileIOXtra::fileExists(path) ? kFXNoError : FileIOXtra::folderExists(path) ? kFXIsFolder : kFXFileNotFound;
}

int FileXtra::checkFolder(const Common::String &path) {
	const int error = checkDrive(path);
	if (error)
		return error;
	return FileIOXtra::folderExists(path) ? kFXNoError : FileIOXtra::fileExists(path) ? kFXIsNoFolder : kFXFolderNotFound;
}

bool FileXtra::hasWildcards(const Common::String &path) {
	return path.contains('*') || path.contains('?');
}

Common::StringArray FileXtra::findFiles(const Common::String &path) {
	const Common::String folder = FileIOXtra::getFolderOf(path);
	return FileIOXtra::listFiles(folder, path.substr(folder.size()));
}

bool FileXtra::copyFile(const Common::String &from, const Common::String &to) {
	const Common::String folder = FileIOXtra::getFolderOf(to);
	return !from.equalsIgnoreCase(to) && !FileIOXtra::folderExists(to) && (folder.empty() || FileIOXtra::folderExists(folder)) &&
			FileIOXtra::copyFile(from, to);
}

int FileXtra::copyFiles(const Common::String &from, const Common::String &to, int failure) {
	int error = checkDrive(from);
	if (!error)
		error = checkDrive(to);
	if (error)
		return error;

	if (!hasWildcards(from)) {
		error = checkFile(from);
		return error ? error : copyFile(from, to) ? kFXNoError : failure;
	}

	const Common::StringArray names = findFiles(from);
	if (names.empty())
		return kFXFileNotFound;
	for (auto &it : names)
		if (!copyFile(FileIOXtra::getFolderOf(from) + it, FileIOXtra::addSeparator(to) + it))
			error = failure;

	return error;
}

int FileXtra::deleteFiles(const Common::String &path) {
	const Common::String folder = FileIOXtra::getFolderOf(path);
	return findFiles(path).empty() ? kFXFileNotFound : FileIOXtra::deleteFiles(folder, path.substr(folder.size())) ? kFXNoError : kFXNotDeleted;
}

// Only the last folder is created, and only without subfolders the other one has to exist
int FileXtra::copyFolder(const Common::String &from, const Common::String &to, bool recursive) {
	int error = checkDrive(from);
	if (!error)
		error = checkDrive(to);
	if (error)
		return error;
	if (!FileIOXtra::folderExists(from))
		return kFXFolderNotFound;

	const Common::String target = FileIOXtra::addSeparator(to);
	if (!FileIOXtra::folderExists(recursive ? FileIOXtra::getFolderOf(target.substr(0, target.size() - 1)) : target))
		return kFXNotCreated;

	return FileIOXtra::copyFolder(from, to, recursive) ? kFXNoError : kFXNotCreated;
}

int FileXtra::listFolder(const Common::String &path, Datum &result) {
	const int error = checkDrive(path);
	if (error)
		return error;

	result = newList();
	const Common::String folder = hasWildcards(path) ? FileIOXtra::getFolderOf(path) : path;
	const Common::String pattern = hasWildcards(path) ? path.substr(folder.size()) : "*";
	if (!FileIOXtra::folderExists(folder))
		return kFXFolderNotFound;

	Common::StringArray names = FileIOXtra::listFiles(folder, pattern);
	for (auto &it : FileIOXtra::listFolders(folder, pattern))
		names.push_back(FileIOXtra::addSeparator(it));
	FileIOXtra::sortNames(names);
	for (auto &it : names)
		result.u.farr->arr.push_back(it);

	return kFXNoError;
}

Datum FileXtra::listDrives(const char *end) {
	Datum list = newList();
	if (g_director->getPlatform() == Common::kPlatformWindows) {
		for (char letter = 'A'; letter <= 'Z'; letter++) {
			const Common::String drive = Common::String(letter) + ":";
			if (FileIOXtra::getDriveType(drive) != FileIOXtra::kDriveMissing)
				list.u.farr->arr.push_back(drive + end);
		}
	} else {
		const Common::String path = g_director->getCurrentAbsolutePath();
		list.u.farr->arr.push_back(path.substr(0, path.findFirstOf(':')) + ":");
	}

	return list;
}

// The date of a file is not known, it is now. "Sun Dec 27 14:05:09 2026" and a new line.
Common::String FileXtra::getDateOf(const Common::String &path) {
	warning("STUB: FileXtra: The date of \"%s\" is not known", path.c_str());
	static const char *const days[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
	static const char *const months[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
	TimeDate now;
	g_system->getTimeAndDate(now);
	return Common::String::format("%s %s %02d %02d:%02d:%02d %d\n", days[now.tm_wday % 7], months[now.tm_mon % 12], now.tm_mday,
			now.tm_hour, now.tm_min, now.tm_sec, now.tm_year + 1900);
}

void FileXtra::m_DriveExists(int nargs) {
	g_lingo->push(checkDrive(g_lingo->pop().asString()));
}

void FileXtra::m_DrivesToList(int nargs) {
	g_lingo->push(listDrives(""));
}

// In bytes
void FileXtra::m_DriveFreeSpace(int nargs) {
	const Common::String path = g_lingo->pop().asString();
	const int error = checkDrive(path);
	g_lingo->push(error ? error : FileIOXtra::getDriveSize(FileIOXtra::getDriveType(path), true) * 1024);
}

void FileXtra::m_DriveIsCDROM(int nargs) {
	const Common::String path = g_lingo->pop().asString();
	const int error = checkDrive(path);
	g_lingo->push(error ? error : FileIOXtra::getDriveType(path) == FileIOXtra::kDriveCDROM ? kFXNoError : kFXNoCDROM);
}

void FileXtra::m_FileOpenDialog(int nargs) {
	g_lingo->dropStack(2);	// If the file has to exist, and what is asked
	const Common::String title = g_lingo->pop().asString();
	const Common::String mask = g_lingo->pop().asString();
	g_lingo->pop();	// The folder
	g_lingo->push(FileIOXtra::selectFile(false, "", title, mask));
}

void FileXtra::m_FileSaveAsDialog(int nargs) {
	g_lingo->pop();	// If it asks before a file is replaced
	const Common::String title = g_lingo->pop().asString();
	const Common::String name = g_lingo->pop().asString();
	g_lingo->pop();	// The folder
	const size_t dot = name.findLastOf('.');
	g_lingo->push(FileIOXtra::selectFile(true, name, title, dot == Common::String::npos ? "" : "*" + name.substr(dot)));
}

void FileXtra::m_FileExists(int nargs) {
	g_lingo->push(checkFile(g_lingo->pop().asString()));
}

// Also for folders
void FileXtra::m_RenameFile(int nargs) {
	const Common::String to = g_lingo->pop().asString();
	const Common::String from = g_lingo->pop().asString();
	int error = checkDrive(from);
	if (!error && (FileIOXtra::fileExists(to) || FileIOXtra::folderExists(to)))
		error = kFXFailure;

	if (!error) {
		if (FileIOXtra::fileExists(from))
			error = FileIOXtra::moveFile(from, to) ? kFXNoError : kFXFailure;
		else
			error = FileIOXtra::moveFolder(from, to) ? kFXNoError : kFXFailure;
	}

	g_lingo->push(error);
}

void FileXtra::m_DeleteFile(int nargs) {
	const Common::String path = g_lingo->pop().asString();
	int error = checkDrive(path);
	if (!error && hasWildcards(path))
		error = deleteFiles(path);
	else if (!error)
		error = !checkFile(path) && FileIOXtra::deleteFile(path) ? kFXNoError : kFXNotDeleted;
	g_lingo->push(error);
}

void FileXtra::m_CopyFile(int nargs) {
	const Common::String to = g_lingo->pop().asString();
	const Common::String from = g_lingo->pop().asString();
	g_lingo->push(copyFiles(from, to, from.equalsIgnoreCase(to) ? kFXNotCreated : kFXFileNotFound));
}

void FileXtra::m_GetFileModDate(int nargs) {
	const Common::String path = g_lingo->pop().asString();
	g_lingo->push(checkFile(path) ? Common::String() : getDateOf(path));
}

void FileXtra::m_DirectoryExists(int nargs) {
	g_lingo->push(checkFolder(g_lingo->pop().asString()));
}

// The other folders have to exist
void FileXtra::m_CreateDirectory(int nargs) {
	const Common::String path = g_lingo->pop().asString();
	int error = checkFolder(path);
	if (error == kFXFolderNotFound) {
		const Common::String parent = FileIOXtra::getFolderOf(path);
		error = FileIOXtra::folderExists(parent) && FileIOXtra::createFolder(path) ? kFXNoError : kFXFolderNotCreated;
	} else if (error != kFXNoVolume) {
		error = kFXFolderNotCreated;
	}

	g_lingo->push(error);
}

// Only without files
void FileXtra::m_DeleteDirectory(int nargs) {
	const Common::String path = g_lingo->pop().asString();
	int error = checkDrive(path);
	if (!error) {
		const bool isEmpty = FileIOXtra::isVirtualFolder(path) ||
				(FileIOXtra::listFiles(path).empty() && FileIOXtra::listFolders(path).empty());
		error = isEmpty && FileIOXtra::deleteFolder(path) ? kFXNoError : kFXFolderNotDeleted;
	}

	g_lingo->push(error);
}

void FileXtra::m_XDeleteDirectory(int nargs) {
	const Common::String path = g_lingo->pop().asString();
	int error = checkDrive(path);
	if (!error)
		error = !FileIOXtra::folderExists(path) ? kFXFolderNotFound : FileIOXtra::deleteFolder(path) ? kFXNoError : kFXFolderNotDeleted;
	g_lingo->push(error);
}

void FileXtra::m_CopyDirectory(int nargs) {
	const Common::String to = g_lingo->pop().asString();
	const Common::String from = g_lingo->pop().asString();
	g_lingo->push(copyFolder(from, to, false));
}

void FileXtra::m_XCopyDirectory(int nargs) {
	const Common::String to = g_lingo->pop().asString();
	const Common::String from = g_lingo->pop().asString();
	g_lingo->push(copyFolder(from, to, true));
}

void FileXtra::m_DirectoryToList(int nargs) {
	Datum result;
	listFolder(g_lingo->pop().asString(), result);
	g_lingo->push(result);
}

} // End of namespace Director
