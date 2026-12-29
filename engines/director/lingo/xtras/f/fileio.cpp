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
#include "common/savefile.h"
#include "common/system.h"
#include "common/formats/winexe.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-bytearray.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras/f/fileio.h"

/**************************************************
 *
 * USED IN:
 * Standard Director Xtra
 * Karma: Curse of the 12 Caves
 *
 **************************************************/

/*
-- xtra fileio
new object me -- create a new child instance
-- FILEIO --
fileName object me -- return fileName string of the open file
status object me -- return the error code of the last method called
error object me, int error -- return the error string of the error
setFilterMask object me, string mask -- set the filter mask for dialogs
openFile object me, string fileName, int mode -- opens named file. valid modes: 0=r/w 1=r 2=w
closeFile object me -- close the file
displayOpen object me -- displays an open dialog and returns the selected fileName to lingo
displaySave object me, string title, string defaultFileName -- displays save dialog and returns selected fileName to lingo
createFile object me, string fileName -- creates a new file called fileName
setPosition object me, int position -- set the file position
getPosition object me -- get the file position
getLength object me -- get the length of the open file
writeChar object me, string theChar -- write a single character (by ASCII code) to the file
writeString object me, string theString -- write a null-terminated string to the file
writeReturn object me, symbol platform -- Inserts #unix, #macintosh or #windows platform line return.
readChar object me -- read the next character of the file and return it as an ASCII code value
readLine object me -- read the next line of the file (including the next RETURN) and return as a string
readFile object me -- read from current position to EOF and return as a string
readWord object me -- read the next word of the file and return it as a string
readToken object me, string skip, string break -- read the next token and return it as a string
getFinderInfo object me -- get the finder info for the open file (Mac Only)
setFinderInfo object me, string attributes -- set the finder info for the open file (Mac Only)
setNewlineConversion object me, integer on -- turn on/off automatic conversion of newline characters (Mac Only)
delete object me -- deletes the open file
+ version xtraRef -- display fileIO version and build information in the message window
* getOSDirectory -- returns the full path to the Mac System Folder or Windows Directory
getCharSet object me -- returns the current charSet that is being used
setCharSet object me, string charSet -- to set the charSet
deleteFile object me -- deletes the open file
readByteArray object me, int intBytes, * -- to read Number of bytes into ByteArray. If an existing ByteArray passed as input read data shall be appended to that byte array starting intoffset position.
writeByteArray object me, ByteArray byteArray, * -- to write byteArray(or part of it) to file.

- Versions: setNewlineConversion since D9, writeReturn since D10, deleteFile since D11, getCharSet, setCharSet, readByteArray
  and writeByteArray since D11.5. All others since D5.
- status: 0 OK, 1 no memory, -33 folder full, -34 volume full, -35 volume not found, -36 I/O error, -37 bad name (also a
  missing file since D7), -38 not open, -42 too many open, -43 not found, -56 no such drive, -65 no disk, -120 folder not
  found, -121 this object has an open file, -122 file exists, -123 read only, -124 write only, -125 unknown character set.
  error(number) is the text for it, always in English.
- setFilterMask: Windows "Text files,*.txt,All files,*.*", names and patterns in turn. Macintosh "TEXTPICT", up to 4 types of
  4 characters. "" shows all files.
- displayOpen and displaySave: the full path, "" after Cancel.
- openFile only opens files which exist, createFile only makes them. Mode 2 keeps the rest of a longer file.
- Finder info is "TYPE CREA", type and creator with a space between them. Without effect on Windows.
- setCharSet: "utf-8" (the default since D11), "windows-1252", "iso-8859-1", "shift_jis" or "macintosh".
- readByteArray(number of bytes, [byte array], [offset]) returns the byte array, writeByteArray(byte array, [offset],
  [number of bytes]).
- Sources of the Xtra also have names which no version offers: a native file name, and setting the end of the file.
Not implemented: setFinderInfo. The dialogs use only the first pattern of the mask.
 */

namespace Director {

const char *const FileIOXtra::xlibName = "FileIO";

static const MethodProto xlibMethods[] = {
	{ "new",					FileIOXtra::m_new,					0, 0,	500 },
	{ "fileName",				FileIOXtra::m_fileName,				0, 0,	500 },
	{ "status",					FileIOXtra::m_status,				0, 0,	500 },
	{ "error",					FileIOXtra::m_error,				1, 1,	500 },
	{ "setFilterMask",			FileIOXtra::m_setFilterMask,		1, 1,	500 },
	{ "openFile",				FileIOXtra::m_openFile,				2, 2,	500 },
	{ "closeFile",				FileIOXtra::m_closeFile,			0, 0,	500 },
	{ "displayOpen",			FileIOXtra::m_displayOpen,			0, 0,	500 },
	{ "displaySave",			FileIOXtra::m_displaySave,			2, 2,	500 },
	{ "createFile",				FileIOXtra::m_createFile,			1, 1,	500 },
	{ "setPosition",			FileIOXtra::m_setPosition,			1, 1,	500 },
	{ "getPosition",			FileIOXtra::m_getPosition,			0, 0,	500 },
	{ "getLength",				FileIOXtra::m_getLength,			0, 0,	500 },
	{ "writeChar",				FileIOXtra::m_writeChar,			1, 1,	500 },
	{ "writeString",			FileIOXtra::m_writeString,			1, 1,	500 },
	{ "writeReturn",			FileIOXtra::m_writeReturn,			1, 1,	1000 },
	{ "readChar",				FileIOXtra::m_readChar,				0, 0,	500 },
	{ "readLine",				FileIOXtra::m_readLine,				0, 0,	500 },
	{ "readFile",				FileIOXtra::m_readFile,				0, 0,	500 },
	{ "readWord",				FileIOXtra::m_readWord,				0, 0,	500 },
	{ "readToken",				FileIOXtra::m_readToken,			2, 2,	500 },
	{ "getFinderInfo",			FileIOXtra::m_getFinderInfo,		0, 0,	500 },
	{ "setFinderInfo",			FileIOXtra::m_setFinderInfo,		1, 1,	500 },
	{ "setNewlineConversion",	FileIOXtra::m_setNewlineConversion,	1, 1,	900 },
	{ "delete",					FileIOXtra::m_delete,				0, 0,	500 },
	{ "version",				FileIOXtra::m_version,				0, 0,	500 },
	{ "getCharSet",				FileIOXtra::m_getCharSet,			0, 0,	1150 },
	{ "setCharSet",				FileIOXtra::m_setCharSet,			1, 1,	1150 },
	{ "deleteFile",				FileIOXtra::m_delete,				0, 0,	1100 },
	{ "readByteArray",			FileIOXtra::m_readByteArray,		-1, 0,	1150 },
	{ "writeByteArray",			FileIOXtra::m_writeByteArray,		-1, 0,	1150 },
	{ nullptr, nullptr, 0, 0, 0 }
};

const BuiltinProto FileIOXtra::builtins[] = {
	{ "getOSDirectory", FileIOXtra::m_getOSDirectory, 0, 0, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

static Common::Array<FileIOXtraObject *> &getOpenObjects() {
	static Common::Array<FileIOXtraObject *> openObjects;
	return openObjects;
}

FileIOXtraObject::FileIOXtraObject(ObjectType ObjectType) :Object<FileIOXtraObject>("FileIO") {
	_objType = ObjectType;
}

FileIOXtraObject::FileIOXtraObject(const FileIOXtraObject &obj) : Object<FileIOXtraObject>(obj) {
}

FileIOXtraObject::~FileIOXtraObject() {
	close();
}

void FileIOXtraObject::dispose() {
	close();
	_disposed = true;
}

bool FileIOXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum FileIOXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(FileIOXtra::xlibName);
	warning("FileIOXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

// Such a saved game stands for a deleted file of the game, see remove()
static const char *const kDeletedSuffix = ".deleted";

// And such a one for a folder which was created, saved games have no folders
static const char *const kFolderSuffix = ".folder";

// All files are written to the saved games. Their names get the ending which file dialogs look for.
// Folders like ".." have no name there.
static Common::String getSaveName(const Common::String &path) {
	Common::String name = getSavedFileName(path);
	if (name.empty())
		return name;
	if (!name.hasSuffixIgnoreCase(".txt"))
		name += ".txt";
	if (!name.hasPrefixIgnoreCase(savePrefix()))
		name = savePrefix() + name;
	return name;
}

// There are no drives after E:, and E: is a CD-ROM
static bool isOnDrive(const Common::String &path, char first) {
	return path.size() >= 2 && path[1] == ':' && Common::isAlpha(path[0]) && toupper(path[0]) >= first;
}

// Without the saved one, which is found first
static Common::Path findGameFile(const Common::String &path) {
	const Common::String saveName = getSaveName(path);
	SavedArchive *saves = (SavedArchive *)SearchMan.getArchive(kSavedFilesArchive);
	saves->_removeFile(saveName);
	const Common::Path location = findPath(path);
	if (g_system->getSavefileManager()->exists(saveName))
		saves->_addFile(saveName);
	return location;
}

static Common::SeekableReadStream *openGameFile(const Common::String &path) {
	const Common::Path location = findGameFile(path);
	return location.empty() ? nullptr : Common::MacResManager::openFileOrDataFork(location);
}

static bool writeSaveFile(const Common::String &name, const Common::Array<byte> &data) {
	Common::OutSaveFile *file = g_system->getSavefileManager()->openForSaving(name, false);
	if (!file)
		return false;
	if (!data.empty())
		file->write(data.data(), data.size());

	file->finalize();
	const bool written = !file->err();
	delete file;
	((SavedArchive *)SearchMan.getArchive(kSavedFilesArchive))->_addFile(name);

	return written;
}

// Lines of a saved game: the full paths of files, as saved games have no folders
static Common::StringArray readPaths(const Common::String &saveName) {
	Common::StringArray paths;
	Common::SeekableReadStream *file = g_system->getSavefileManager()->openForLoading(saveName);
	while (file && !file->eos() && !file->err()) {
		const Common::String line = file->readLine();
		if (!line.empty())
			paths.push_back(line);
	}

	delete file;
	return paths;
}

static bool writePaths(const Common::String &saveName, const Common::StringArray &paths) {
	Common::String text;
	for (auto &it : paths)
		text += it + "\n";
	return writeSaveFile(saveName, Common::Array<byte>((const byte *)text.c_str(), text.size()));
}

static Common::StringArray readSavedPaths() {
	return readPaths(savePrefix() + kSavedPaths);
}

// The same file has to get the same path, also with "." or ".." in it
static Common::String getAbsolutePath(const Common::String &path) {
	Common::String full = isAbsolutePath(FileIOXtra::addSeparator(path)) ? path : g_director->getCurrentAbsolutePath() + path;
	if (g_director->_dirSeparator != '\\')
		return full;
	Common::replace(full.begin(), full.end(), '/', '\\');
	return Common::Path(full, '\\').normalize().toString('\\');
}

// Several files with one name share a saved game. Tells if there are paths of that saved game.
static bool changeSavedPaths(const Common::String &path, bool add) {
	const Common::String full = getAbsolutePath(path), saveName = getSaveName(path);
	Common::StringArray paths = readSavedPaths();
	bool hasPaths = false;
	for (uint i = 0; i < paths.size();) {
		if (paths[i].equalsIgnoreCase(full)) {
			if (add)
				return true;

			paths.remove_at(i);
			continue;
		}

		hasPaths |= getSaveName(paths[i]) == saveName;
		i++;
	}

	if (add)
		paths.push_back(full);

	writePaths(savePrefix() + kSavedPaths, paths);
	return hasPaths;
}

static bool isInPaths(const Common::String &path, const Common::StringArray &paths) {
	const Common::String full = getAbsolutePath(path);
	for (auto &it : paths)
		if (it.equalsIgnoreCase(full))
			return true;
	return false;
}

static bool addPath(const Common::String &marker, const Common::String &path) {
	Common::StringArray paths = readPaths(marker);
	paths.push_back(getAbsolutePath(path));
	return writePaths(marker, paths);
}

// Of a game file or folder. The saved games of older versions are without a path.
static bool isDeleted(const Common::String &path) {
	const Common::String marker = getSaveName(path) + kDeletedSuffix;
	if (!g_system->getSavefileManager()->exists(marker))
		return false;
	const Common::StringArray paths = readPaths(marker);
	return paths.empty() || isInPaths(path, paths);
}

static bool markDeleted(const Common::String &path) {
	return isDeleted(path) || addPath(getSaveName(path) + kDeletedSuffix, path);
}

static bool isCreatedFolder(const Common::String &folder) {
	const Common::String saveName = getSaveName(folder);
	return !saveName.empty() && isInPaths(folder, readPaths(saveName + kFolderSuffix));
}

// Older saved games have no path
static bool isSavedThere(const Common::String &path) {
	const Common::String full = getAbsolutePath(path), saveName = getSaveName(path);
	if (!g_system->getSavefileManager()->exists(saveName))
		return false;

	bool hasPaths = false;
	for (auto &it : readSavedPaths()) {
		if (it.equalsIgnoreCase(full))
			return true;

		hasPaths |= getSaveName(it) == saveName;
	}

	return !hasPaths;
}

Common::SeekableReadStream *FileIOXtra::openFile(const Common::String &path) {
	const Common::String saveName = getSaveName(path);
	if (saveName.empty())
		return nullptr;

	// What an object has written is there at once
	for (auto &it : getOpenObjects())
		it->flush(saveName);

	Common::SaveFileManager *saves = g_system->getSavefileManager();
	const bool isSaved = isSavedThere(path), isGone = !isSaved && isDeleted(path);
	Common::SeekableReadStream *file = isSaved || isGone ? nullptr : openGameFile(path);

	// Also those which were written to another folder
	if (!file && !isGone && saves->exists(saveName)) {
		// Empty ones are only opened as they are
		file = saves->openForLoading(saveName);
		if (!file)
			file = saves->openRawFile(saveName);
	}

	return file;
}

bool FileIOXtra::writeFile(const Common::String &path, const Common::Array<byte> &data) {
	const Common::String saveName = getSaveName(path);
	if (saveName.empty() || !writeSaveFile(saveName, data))
		return false;
	changeSavedPaths(path, true);
	return true;
}

bool FileIOXtra::readFile(const Common::String &path, Common::Array<byte> &data) {
	data.clear();
	Common::SeekableReadStream *file = isOnDrive(path, 'F') ? nullptr : openFile(path);
	if (!file)
		return false;

	data.resize(file->size());
	if (!data.empty())
		file->read(data.data(), data.size());
	const bool ok = !file->err();
	delete file;

	return ok;
}

bool FileIOXtra::fileExists(const Common::String &path) {
	const Common::String saveName = getSaveName(path);
	if (saveName.empty() || isOnDrive(path, 'F') || path.lastChar() == g_director->_dirSeparator)
		return false;
	return isSavedThere(path) || (!isDeleted(path) && !findGameFile(path).empty());
}

static bool removeSaveFile(const Common::String &saveName) {
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	if (saves->exists(saveName) && !saves->removeSavefile(saveName))
		return false;
	((SavedArchive *)SearchMan.getArchive(kSavedFilesArchive))->_removeFile(saveName);
	return true;
}

// Files of the game stay, but are not found anymore
bool FileIOXtra::deleteFile(const Common::String &path) {
	const Common::String saveName = getSaveName(path);
	if (saveName.empty() || isOnDrive(path, 'F'))
		return false;
	if (isSavedThere(path) && !changeSavedPaths(path, false) && !removeSaveFile(saveName))
		return false;

	// A file of this name in another folder keeps the saved game, but is not found here
	if (findGameFile(path).empty() && !g_system->getSavefileManager()->exists(saveName))
		return true;

	return !isOnDrive(path, 'E') && markDeleted(path);
}

bool FileIOXtra::copyFile(const Common::String &from, const Common::String &to) {
	if (to.empty() || isOnDrive(to, 'E'))
		return false;

	// Saved games have no folders, so it is there already
	if (getSaveName(from) == getSaveName(to) && isSavedThere(from)) {
		changeSavedPaths(to, true);
		return true;
	}

	Common::Array<byte> data;
	return readFile(from, data) && writeFile(to, data);
}

bool FileIOXtra::moveFile(const Common::String &from, const Common::String &to) {
	return from.equalsIgnoreCase(to) || (copyFile(from, to) && deleteFile(from));
}

Common::String FileIOXtra::addSeparator(const Common::String &folder) {
	return folder.empty() || folder.lastChar() == g_director->_dirSeparator ? folder : folder + g_director->_dirSeparator;
}

Common::String FileIOXtra::getFolderOf(const Common::String &path) {
	const size_t end = path.rfind(g_director->_dirSeparator);
	return end == Common::String::npos ? Common::String() : path.substr(0, end + 1);
}

FileIOXtra::DriveType FileIOXtra::getDriveType(const Common::String &path) {
	if (path.empty() || (path.size() > 1 && path[1] != ':'))
		return kDriveMissing;
	const char letter = toupper(path[0]);
	return letter == 'C' ? kDriveFixed : letter == 'E' ? kDriveCDROM : kDriveMissing;
}

int FileIOXtra::getDriveSize(DriveType type, bool free) {
	if (type == kDriveMissing)
		return 0;
	return type == kDriveFixed ? (free ? 1 : 2) * 1000 * 1024 : free ? 0 : 650 * 1024;
}

static const struct {
	int id;
	const char *path;
} specialFolders[] = {
	{ 0,								"C:\\WINDOWS\\Desktop\\" },
	{ 2,								"C:\\WINDOWS\\Start Menu\\Programs\\" },
	{ 5,								"C:\\My Documents\\" },
	{ 6,								"C:\\WINDOWS\\Favorites\\" },
	{ 7,								"C:\\WINDOWS\\Start Menu\\Programs\\StartUp\\" },
	{ 8,								"C:\\WINDOWS\\Recent\\" },
	{ 9,								"C:\\WINDOWS\\SendTo\\" },
	{ 11,								"C:\\WINDOWS\\Start Menu\\" },
	{ 16,								"C:\\WINDOWS\\Desktop\\" },
	{ 19,								"C:\\WINDOWS\\NetHood\\" },
	{ 20,								"C:\\WINDOWS\\Fonts\\" },
	{ 21,								"C:\\WINDOWS\\ShellNew\\" },
	{ 22,								"C:\\WINDOWS\\All Users\\Start Menu\\" },
	{ 23,								"C:\\WINDOWS\\All Users\\Start Menu\\Programs\\" },
	{ 24,								"C:\\WINDOWS\\All Users\\Start Menu\\Programs\\StartUp\\" },
	{ 25,								"C:\\WINDOWS\\All Users\\Desktop\\" },
	{ 26,								"C:\\WINDOWS\\Application Data\\" },
	{ 27,								"C:\\WINDOWS\\PrintHood\\" },
	{ 28,								"C:\\WINDOWS\\Local Settings\\Application Data\\" },
	{ 31,								"C:\\WINDOWS\\All Users\\Favorites\\" },
	{ 32,								"C:\\WINDOWS\\Temporary Internet Files\\" },
	{ 33,								"C:\\WINDOWS\\Cookies\\" },
	{ 34,								"C:\\WINDOWS\\History\\" },
	{ 35,								"C:\\WINDOWS\\All Users\\Application Data\\" },
	{ 36,								"C:\\WINDOWS\\" },
	{ 37,								"C:\\WINDOWS\\SYSTEM\\" },
	{ 38,								"C:\\Program Files\\" },
	{ 39,								"C:\\My Documents\\My Pictures\\" },
	{ 40,								"C:\\WINDOWS\\" },
	{ 45,								"C:\\WINDOWS\\All Users\\Templates\\" },
	{ 46,								"C:\\WINDOWS\\All Users\\Documents\\" },
	{ FileIOXtra::kFolderTemp,			"C:\\WINDOWS\\TEMP\\" },
	{ FileIOXtra::kFolderCommonFiles,	"C:\\Program Files\\Common Files\\" },
};

Common::String FileIOXtra::getSpecialFolder(int id) {
	for (auto &it : specialFolders)
		if (it.id == id)
			return it.path;
	return Common::String();
}

int64 FileIOXtra::getFileSize(const Common::String &path) {
	Common::SeekableReadStream *file = fileExists(path) ? openFile(path) : nullptr;
	const int64 size = file ? file->size() : -1;
	delete file;
	return size;
}

Common::String FileIOXtra::getFileVersion(const Common::String &path) {
	Common::SeekableReadStream *file = fileExists(path) ? openFile(path) : nullptr;
	Common::WinResources *exe = file ? Common::WinResources::createFromEXE(file) : nullptr;
	Common::WinResources::VersionInfo *info = exe ? exe->getVersionResource(1) : nullptr;
	const Common::String version = info ? info->hash.getValOrDefault("FileVersion").encode() : Common::String();
	delete info;
	delete exe;
	delete file;
	return version;
}

static Common::StringArray listNames(const Common::String &path, const Common::String &pattern, bool folders, bool onlyKnown = false);

struct CompareNames {
	bool operator()(const Common::String &a, const Common::String &b) const {
		return a.compareToIgnoreCase(b) < 0;
	}
};

void FileIOXtra::sortNames(Common::StringArray &names) {
	Common::sort(names.begin(), names.end(), CompareNames());
}

// "Macintosh HD:", without the separator it is no path
static bool isMacVolume(const Common::String &path) {
	return g_director->_dirSeparator == ':' && path.size() > 1 && path.findFirstOf(':') == path.size() - 1;
}

static bool isDriveRoot(const Common::String &path) {
	return isMacVolume(path) || (path.size() <= 3 && path.size() >= 2 && path[1] == ':');
}

// Without the separator at the end
static Common::String trimFolder(const Common::String &path) {
	Common::String folder = path;
	while (folder.size() > 1 && folder.lastChar() == g_director->_dirSeparator && !isMacVolume(folder))
		folder.deleteLastChar();
	return folder;
}

// It was created, or belongs to Windows
bool FileIOXtra::isVirtualFolder(const Common::String &path) {
	const Common::String folder = trimFolder(path);
	if (isCreatedFolder(folder))
		return true;
	if (g_director->_dirSeparator == ':')
		return FileIOXtra::addSeparator(folder).hasPrefixIgnoreCase("Macintosh HD:System Folder:");
	for (auto &it : specialFolders)
		if (Common::String(it.path).hasPrefixIgnoreCase(FileIOXtra::addSeparator(folder)))
			return folder.size() > 2;
	return false;
}

bool FileIOXtra::folderExists(const Common::String &path) {
	const Common::String folder = trimFolder(path);
	if (folder.empty() || (isOnDrive(folder, 'A') && isDriveRoot(folder)))
		return getDriveType(folder) != kDriveMissing;
	if (isMacVolume(folder))
		return true;
	if (isOnDrive(folder, 'F'))
		return false;
	if (FileIOXtra::isVirtualFolder(folder))
		return true;

	return !isDeleted(folder) && !findPath(folder, true, true, true).empty();
}

// With all folders above it
bool FileIOXtra::createFolder(const Common::String &path) {
	const Common::String folder = trimFolder(path);
	if (folderExists(folder))
		return true;

	const Common::String saveName = getSaveName(folder);
	if (saveName.empty() || isDriveRoot(folder) || isOnDrive(folder, 'E'))
		return false;

	const Common::String parent = trimFolder(getFolderOf(folder));
	return (parent.empty() || createFolder(parent)) && addPath(saveName + kFolderSuffix, folder);
}

// Only the folder itself is not found anymore
static bool forgetFolder(const Common::String &path) {
	const Common::String folder = trimFolder(path);
	const Common::String saveName = getSaveName(folder);
	if (saveName.empty() || isDriveRoot(folder) || isOnDrive(folder, 'E'))
		return false;

	const Common::String marker = saveName + kFolderSuffix;
	Common::StringArray paths = readPaths(marker);
	for (uint i = 0; i < paths.size(); i++) {
		if (paths[i].equalsIgnoreCase(getAbsolutePath(folder))) {
			paths.remove_at(i);
			return paths.empty() ? removeSaveFile(marker) : writePaths(marker, paths);
		}
	}

	return !FileIOXtra::isVirtualFolder(folder) && markDeleted(folder);
}

// With all that is in it
bool FileIOXtra::deleteFolder(const Common::String &path) {
	const Common::String folder = trimFolder(path);
	if (isDriveRoot(folder) || isOnDrive(folder, 'E') || !folderExists(folder))
		return false;
	if (isVirtualFolder(folder) && !isCreatedFolder(folder))
		return false;	// Of Windows

	bool deleted = deleteFiles(folder, "*");
	for (auto &it : listFolders(folder))
		deleted &= deleteFolder(addSeparator(folder) + it);
	return deleted && forgetFolder(folder);
}

// False if some are left
bool FileIOXtra::deleteFiles(const Common::String &folder, const Common::String &pattern) {
	bool deleted = true;
	for (auto &it : listNames(folder, pattern, false, true))
		deleted &= deleteFile(addSeparator(folder) + it);
	return deleted;
}

bool FileIOXtra::copyFolder(const Common::String &from, const Common::String &to, bool recursive, const Common::String &pattern) {
	if (!folderExists(from) || !createFolder(to))
		return false;

	bool copied = true;
	for (auto &it : listFiles(from, pattern))
		copied &= copyFile(addSeparator(from) + it, addSeparator(to) + it);
	if (recursive) {
		for (auto &it : listFolders(from))
			copied &= copyFolder(addSeparator(from) + it, addSeparator(to) + it, true, pattern);
	}

	return copied;
}

bool FileIOXtra::moveFolder(const Common::String &from, const Common::String &to) {
	return !addSeparator(to).hasPrefixIgnoreCase(addSeparator(from)) && copyFolder(from, to) && deleteFolder(from);
}

// Of some saved games it is not known in which folder they are, these are in the one of the game and in all virtual ones
static Common::StringArray listNames(const Common::String &path, const Common::String &pattern, bool folders, bool onlyKnown) {
	Common::StringArray result, names;
	if (!FileIOXtra::folderExists(path))
		return result;
	const Common::String folder = FileIOXtra::addSeparator(getAbsolutePath(trimFolder(path)));

	Common::SaveFileManager *saves = g_system->getSavefileManager();
	const Common::String prefix = savePrefix();
	const bool isVirtual = FileIOXtra::isVirtualFolder(folder);
	if (!isVirtual)
		names = listFolder(folder, folders ? Common::FSNode::kListDirectoriesOnly : Common::FSNode::kListFilesOnly);

	Common::StringArray paths;
	if (folders) {
		for (auto &it : saves->listSavefiles(prefix + "*" + kFolderSuffix)) {
			for (auto &created : readPaths(it))
				paths.push_back(created);
		}
	} else {
		paths = readSavedPaths();
		if (isVirtual && !onlyKnown)
			for (auto &it : saves->listSavefiles(prefix + "*"))
				names.push_back(it.substr(prefix.size()));
	}

	for (uint i = 0; i < names.size();) {
		Common::String &name = names[i];
		bool isListed = !name.hasSuffixIgnoreCase(kDeletedSuffix) && !name.hasSuffixIgnoreCase(kFolderSuffix) && name != kSavedPaths;
		const Common::String saveName = getSaveName(name), full = folder + name;
		if (!folders && isListed && saves->exists(prefix + name)) {
			for (auto &it : paths)
				isListed &= getSaveName(it) != saveName;

			// The ending of the saved game, see getSaveName()
			const Common::String shorter = name.substr(0, name.size() - 4);
			if (name.hasSuffixIgnoreCase(".txt") && shorter.contains('.'))
				name = shorter;

			// It may be a file of the game, too
			isListed |= !isVirtual && !isDeleted(full) && !findGameFile(full).empty();
		} else if (isDeleted(full)) {
			isListed = false;	// Unless it is in the paths
		}

		if (isListed)
			i++;
		else
			names.remove_at(i);
	}

	for (auto &it : paths)
		if (FileIOXtra::getFolderOf(it).equalsIgnoreCase(folder) && (folders || saves->exists(getSaveName(it))))
			names.push_back(it.substr(folder.size()));

	for (auto &it : names) {
		bool isListed = pattern.empty() || pattern == "*.*" || it.matchString(pattern, true);

		// Changed files of the game are there twice
		for (auto &other : result)
			isListed &= !other.equalsIgnoreCase(it);
		if (isListed)
			result.push_back(it);
	}

	FileIOXtra::sortNames(result);

	return result;
}

Common::StringArray FileIOXtra::listFiles(const Common::String &folder, const Common::String &pattern) {
	return listNames(folder, pattern, false);
}

Common::StringArray FileIOXtra::listFolders(const Common::String &folder, const Common::String &pattern) {
	return listNames(folder, pattern, true);
}

Common::StringArray FileIOXtra::listAllFiles(const Common::String &folder, const Common::String &pattern) {
	Common::StringArray result;
	for (auto &it : listFiles(folder, pattern))
		result.push_back(addSeparator(folder) + it);
	for (auto &it : listFolders(folder))
		result.push_back(listAllFiles(addSeparator(folder) + it, pattern));
	return result;
}

Common::String FileIOXtra::selectFile(bool save, const Common::String &name, const Common::String &title, const Common::String &mask) {
	Common::String ext;
	const size_t start = mask.find("*.");
	if (g_director->getPlatform() == Common::kPlatformWindows && start != Common::String::npos) {
		for (uint i = start + 2; i < mask.size() && Common::isAlnum(mask[i]); i++)
			ext += mask[i];
	}
	return getFileNameFromModal(save, name, title, ext.empty() ? "txt" : ext.c_str());
}

FileIOXtraError FileIOXtraObject::open(const Common::String &path, int mode) {
	if (_isOpen)
		return kFileIOFileIsOpen;

	// Since D7 the path is resolved first, a missing file ends up without a name
	const FileIOXtraError missing = g_director->getVersion() >= 700 ? kFileIOBadFileName : kFileIOFileNotFound;
	if (path.empty())
		return kFileIOBadFileName;
	if (isOnDrive(path, 'F'))
		return missing;

	const Common::String saveName = getSaveName(path);
	Common::SeekableReadStream *file = FileIOXtra::openFile(path);
	if (!file)
		return missing;

	_data.resize(file->size());
	if (!_data.empty())
		file->read(_data.data(), _data.size());
	const bool failed = file->err();
	delete file;

	// A file which another object has open can only be read
	if (g_director->getVersion() < 1100) {
		for (auto &it : getOpenObjects())
			if (it->_saveName == saveName && (mode != kFileIORead || it->_mode != kFileIORead))
				return kFileIOError;
	}

	// The file counts as open even with a wrong mode, but cannot be used
	_fileName = path;
	_saveName = saveName;
	_isOpen = true;
	_mode = -1;
	if (mode < kFileIOReadWrite || mode > kFileIOWrite)
		return kFileIOError;

	if (failed || (mode != kFileIORead && isOnDrive(path, 'E'))) {
		_isOpen = false;
		return kFileIOError;
	}

	_mode = mode;
	_position = 0;
	getOpenObjects().push_back(this);

	return kFileIONone;
}

// Strings are Unicode since D11, and files are UTF-8
void FileIOXtraObject::resetCharSet() {
	_encoding = g_director->getVersion() >= 1100 ? Common::kUtf8 : g_director->getPlatformEncoding();
	_charSet = "utf-8";
}

FileIOXtraError FileIOXtraObject::close() {
	if (!_isOpen)
		return kFileIOFileNotOpen;

	FileIOXtraError result = kFileIONone;
	if (!flush(_saveName)) {
		warning("FileIOXtraObject::close(): Cannot write '%s'", _saveName.c_str());
		result = kFileIOError;
	}

	Common::Array<FileIOXtraObject *> &openObjects = getOpenObjects();
	for (uint i = 0; i < openObjects.size(); i++) {
		if (openObjects[i] == this) {
			openObjects.remove_at(i);
			break;
		}
	}

	_isOpen = false;
	_changed = false;
	_mode = -1;
	_position = 0;
	_fileName.clear();
	resetCharSet();
	_data.clear();

	return result;
}

FileIOXtraError FileIOXtraObject::create(const Common::String &path) {
	if (_isOpen)
		return kFileIOFileIsOpen;
	if (path.empty() || isOnDrive(path, 'E'))
		return kFileIOError;

	const Common::String saveName = getSaveName(path);
	Common::SeekableReadStream *file = FileIOXtra::openFile(path);
	if (file || saveName.empty()) {
		delete file;
		return kFileIOFileExists;
	}

	if (!FileIOXtra::writeFile(path, Common::Array<byte>()))
		return kFileIOError;

	_fileName = path.contains(g_director->_dirSeparator) ? path : g_director->getCurrentAbsolutePath() + path;
	return kFileIONone;
}

FileIOXtraError FileIOXtraObject::remove() {
	if (!_isOpen)
		return kFileIOFileNotOpen;

	const Common::String path = _fileName;
	_changed = false;
	close();
	return FileIOXtra::deleteFile(path) ? kFileIONone : kFileIOError;
}

// Writes the data if this object has changed that file
bool FileIOXtraObject::flush(const Common::String &saveName) {
	if (_changed && _saveName == saveName)
		_changed = !FileIOXtra::writeFile(_fileName, _data);
	return !_changed;
}

bool FileIOXtraObject::startReading() {
	_status = !_isOpen ? kFileIOFileNotOpen : _mode == kFileIOWrite ? kFileIOWriteOnly : _mode < 0 ? kFileIOError : kFileIONone;
	return _status == kFileIONone;
}

void FileIOXtraObject::write(const Common::String &text) {
	_status = !_isOpen ? kFileIOFileNotOpen : _mode == kFileIORead ? kFileIOReadOnly : _mode < 0 ? kFileIOError : kFileIONone;
	if (_status != kFileIONone)
		return;

	if (_position >= 0 && !text.empty()) {
		const uint oldSize = _data.size();
		if (_position + text.size() > oldSize) {
			_data.resize(_position + text.size());
			for (uint i = oldSize; i < _data.size(); i++)
				_data[i] = 0;
		}

		memcpy(&_data[_position], text.c_str(), text.size());
		_changed = true;
	}

	_position += text.size();
}

// The number of bytes of the character at a position. Broken ones count as single bytes
static uint getCharLength(const byte *data, uint size, Common::CodePage encoding) {
	uint length = 1;
	const byte c = data[0];
	switch (encoding) {
	case Common::kUtf8:
		length = isUTF8Char(data, size) ? getUTF8Length(c) : 1;
		break;
	case Common::kWindows932:
		length = (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC) ? 2 : 1;
		break;
	default:
		break;
	}

	return MIN(length, size);
}

static bool containsChar(const Common::String &set, const byte *c, uint length, Common::CodePage encoding) {
	const byte *data = (const byte *)set.c_str();
	for (uint i = 0; i < set.size();) {
		const uint l = getCharLength(data + i, set.size() - i, encoding);
		if (l == length && !memcmp(data + i, c, l))
			return true;

		i += l;
	}

	return false;
}

Common::String FileIOXtraObject::readChar() {
	Common::String result;
	if (_position == (int)_data.size()) {
		_status = kFileIOEndOfFile;
		return result;
	}

	if (_position < 0 || _position > (int)_data.size()) {
		_position++;
		return result;
	}

	const byte *data = &_data[_position];
	if (_encoding == Common::kUtf8 && g_director->getVersion() < 1150) {
		// Bytes, not characters
		result = Common::String((const char *)data, 1).decode(g_director->getPlatformEncoding()).encode(Common::kUtf8);
		_position++;
	} else if (_encoding == Common::kUtf8) {
		const uint length = getUTF8Length(data[0]);
		if (isUTF8Char(data, _data.size() - _position))
			result = Common::String((const char *)data, length);
		_position += length;	// Also beyond the end of the file
	} else {
		const uint length = getCharLength(data, _data.size() - _position, _encoding);
		result = Common::String((const char *)data, length);
		_position += length;
	}

	if (result.hasPrefix("\n") && _convertNewlines)
		result = "\r";

	return result.empty() || result[0] ? result : Common::String();
}

// The character at which reading stops belongs to the result only if nothing is skipped
Common::String FileIOXtraObject::readToken(const Common::String &skip, const Common::String &stop) {
	Common::String result;
	if (_position < 0)
		return result;

	bool skipping = !skip.empty();
	while (_position < (int)_data.size()) {
		const byte *c = &_data[_position];
		const uint length = getCharLength(c, _data.size() - _position, _encoding);

		// The end of a line of Windows belongs together
		if (skipping && *c == '\n' && _position && c[-1] == '\r' && skip.contains('\r')) {
			_position++;
			continue;
		}

		if (skipping && containsChar(skip, c, length, _encoding)) {
			_position += length;
			continue;
		}

		skipping = false;

		const byte converted = (c[0] == '\n' && _convertNewlines) ? '\r' : c[0];
		if (length == 1)
			c = &converted;
		const bool found = containsChar(stop, c, length, _encoding);
		if (found && !skip.empty())
			break;

		result += Common::String((const char *)c, length);
		_position += length;
		if (found)
			break;
	}

	return result;
}

Common::String FileIOXtraObject::readFile() {
	Common::String result;
	if (_position < 0 || _position >= (int)_data.size()) {
		if (_position == (int)_data.size() && g_director->getVersion() >= 1150)
			_status = kFileIOEndOfFile;
		return result;
	}

	uint end = _position;
	const bool stopsAtBroken = _encoding == Common::kUtf8 && g_director->getVersion() >= 1150;
	while (end < _data.size() && _data[end]) {
		if (stopsAtBroken && !isUTF8Char(&_data[end], _data.size() - end))
			break;

		end += stopsAtBroken ? getUTF8Length(_data[end]) : 1;
	}

	result = Common::String((const char *)&_data[_position], end - _position);
	if (_convertNewlines)
		result.replace('\n', '\r');
	_position = _data.size();

	return result;
}

void FileIOXtra::open(ObjectType type, const Common::Path &path) {
	FileIOXtraObject::initMethods(xlibMethods);
	FileIOXtraObject *xobj = new FileIOXtraObject(type);
	g_lingo->_openXtras.push_back(xlibName);
	g_lingo->_openXtraObjects.push_back(xobj);
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(builtins);
}

void FileIOXtra::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
	FileIOXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

static FileIOXtraObject *getMe() {
	return static_cast<FileIOXtraObject *>(g_lingo->_state->me.u.obj);
}

static bool popString(Common::String &text) {
	const Datum d = g_lingo->pop();
	if (d.type != STRING) {
		g_lingo->lingoError("String expected");
		return false;
	}
	text = *d.u.s;
	return true;
}

void FileIOXtra::m_new(int nargs) {
	FileIOXtraObject *me = getMe();
	me->resetCharSet();
	g_lingo->push(g_lingo->_state->me);
}

void FileIOXtra::m_fileName(int nargs) {
	g_lingo->push(getMe()->_fileName);
}

void FileIOXtra::m_status(int nargs) {
	g_lingo->push(getMe()->_status);
}

void FileIOXtra::m_error(int nargs) {
	static const struct {
		int code;
		const char *text;
	} messages[] = {
		{ kFileIONone,				"OK" },
		{ kFileIOMemory,			"Memory allocation failure" },
		{ kFileIODirectoryFull,		"File directory full" },
		{ kFileIOVolumeFull,		"Volume full" },
		{ kFileIOVolumeNotFound,	"Volume not found" },
		{ kFileIOError,				"I/O Error" },
		{ kFileIOBadFileName,		"Bad file name" },
		{ kFileIOFileNotOpen,		"File not open" },
		{ kFileIOTooManyOpen,		"Too many files open" },
		{ kFileIOFileNotFound,		"File not found" },
		{ kFileIONoSuchDrive,		"No such drive" },
		{ kFileIONoDisk,			"No disk in drive" },
		{ kFileIODirectoryNotFound,	"Directory not found" },
		{ kFileIOFileIsOpen,		"Instance has an open file" },
		{ kFileIOFileExists,		"File already exists" },
		{ kFileIOReadOnly,			"File is opened read-only" },
		{ kFileIOWriteOnly,			"File is opened write-only" },
	};

	const Datum d = g_lingo->pop();
	const int code = d.type == STRING ? kFileIONone : d.asInt();
	if (code == kFileIOInvalidCharSet && g_director->getVersion() >= 1150) {
		g_lingo->push(Common::String("Invalid Character Set"));
		return;
	}

	for (uint i = 0; i < ARRAYSIZE(messages); i++) {
		if (messages[i].code == code && (d.type != STRING || g_director->getVersion() < 1100)) {
			g_lingo->push(Common::String(messages[i].text));
			return;
		}
	}

	g_lingo->push(Common::String("Unknown error"));
}

void FileIOXtra::m_setFilterMask(int nargs) {
	Common::String mask;
	if (!popString(mask))
		return;
	getMe()->_filterMask = mask;
	g_lingo->push(Datum());
}

void FileIOXtra::m_openFile(int nargs) {
	FileIOXtraObject *me = getMe();
	const int mode = g_lingo->pop().asInt();
	Common::String path;
	if (!popString(path))
		return;
	me->_status = me->open(path, mode);
	g_lingo->push(Datum());
}

void FileIOXtra::m_closeFile(int nargs) {
	FileIOXtraObject *me = getMe();
	me->_status = me->close();
	g_lingo->push(Datum());
}

static Common::String showDialog(FileIOXtraObject *me, bool save, const Common::String &name, const Common::String &title) {
	me->_status = kFileIONone;
	return FileIOXtra::selectFile(save, name, title, me->_filterMask);
}

void FileIOXtra::m_displayOpen(int nargs) {
	g_lingo->push(showDialog(getMe(), false, Common::String(), Common::String()));
}

void FileIOXtra::m_displaySave(int nargs) {
	Common::String name, title;
	if (!popString(name) || !popString(title))
		return;
	g_lingo->push(showDialog(getMe(), true, name, title));
}

void FileIOXtra::m_createFile(int nargs) {
	FileIOXtraObject *me = getMe();
	Common::String path;
	if (!popString(path))
		return;
	me->_status = me->create(path);
	g_lingo->push(Datum());
}

void FileIOXtra::m_setPosition(int nargs) {
	FileIOXtraObject *me = getMe();
	me->_position = g_lingo->pop().asInt();
	me->_status = kFileIONone;
	g_lingo->push(Datum());
}

void FileIOXtra::m_getPosition(int nargs) {
	FileIOXtraObject *me = getMe();
	me->_status = kFileIONone;
	g_lingo->push(me->_position);
}

void FileIOXtra::m_getLength(int nargs) {
	FileIOXtraObject *me = getMe();
	me->_status = !me->_isOpen ? kFileIOFileNotOpen : me->_mode < 0 ? kFileIOError : kFileIONone;
	g_lingo->push(me->_status == kFileIONone ? Datum((int)me->_data.size()) : Datum());
}

void FileIOXtra::m_writeChar(int nargs) {
	FileIOXtraObject *me = getMe();
	Common::String text;
	if (!popString(text))
		return;

	text = Common::U32String(text, Common::kUtf8).substr(0, 1).encode(me->_encoding);
	if (g_director->getVersion() >= 1100 && g_director->getVersion() < 1150)
		text = text.substr(0, 1);	// One byte

	// Up to D11 an empty string is the character 0
	if (text.empty() && g_director->getVersion() < 1150)
		text = Common::String("\0", 1);
	me->write(text);
	g_lingo->push(Datum());
}

void FileIOXtra::m_writeString(int nargs) {
	FileIOXtraObject *me = getMe();
	Common::String text;
	if (!popString(text))
		return;
	me->write(text.decode(Common::kUtf8).encode(me->_encoding));
	g_lingo->push(Datum());
}

void FileIOXtra::m_writeReturn(int nargs) {
	const Datum platform = g_lingo->pop();
	if (platform.type != SYMBOL) {
		g_lingo->lingoError("Symbol expected");
		return;
	}

	const char *text = g_director->getPlatform() == Common::kPlatformWindows ? "\r\n" : "\r";
	if (platform.u.s->equalsIgnoreCase("unix"))
		text = "\n";
	else if (platform.u.s->equalsIgnoreCase("macintosh"))
		text = "\r";
	else if (platform.u.s->equalsIgnoreCase("windows"))
		text = "\r\n";

	getMe()->write(text);
	g_lingo->push(Datum());
}

static void pushText(const FileIOXtraObject *me, const Common::String &text) {
	g_lingo->push(text.decode(me->_encoding).encode(Common::kUtf8));
}

void FileIOXtra::m_readChar(int nargs) {
	FileIOXtraObject *me = getMe();
	if (me->startReading())
		pushText(me, me->readChar());
	else
		g_lingo->push(Datum());
}

void FileIOXtra::m_readLine(int nargs) {
	FileIOXtraObject *me = getMe();
	if (me->startReading())
		pushText(me, me->readToken("", "\r"));
	else
		g_lingo->push(Datum());
}

void FileIOXtra::m_readFile(int nargs) {
	FileIOXtraObject *me = getMe();
	if (me->startReading())
		pushText(me, me->readFile());
	else
		g_lingo->push(Datum());
}

void FileIOXtra::m_readWord(int nargs) {
	FileIOXtraObject *me = getMe();
	const char *spaces = g_director->getVersion() >= 1100 ? " \t\r" : " ";
	if (me->startReading())
		pushText(me, me->readToken(spaces, spaces));
	else
		g_lingo->push(Datum());
}

void FileIOXtra::m_readToken(int nargs) {
	FileIOXtraObject *me = getMe();
	Common::String skip, stop;
	if (!popString(stop) || !popString(skip))
		return;

	if (me->startReading())
		pushText(me, me->readToken(skip.decode(Common::kUtf8).encode(me->_encoding), stop.decode(Common::kUtf8).encode(me->_encoding)));
	else
		g_lingo->push(Datum());
}

void FileIOXtra::m_getFinderInfo(int nargs) {
	FileIOXtraObject *me = getMe();
	if (g_director->getPlatform() == Common::kPlatformWindows) {
		g_lingo->push(Datum());
		return;
	}

	if (me->_fileName.empty()) {
		me->_status = kFileIOError;
		g_lingo->push(Datum());
		return;
	}

	// Files made by a movie have no type
	Common::MacFinderInfo info;
	if (g_system->getSavefileManager()->exists(getSaveName(me->_fileName)) || !Common::MacResManager::getFileFinderInfo(findPath(me->_fileName), info)) {
		g_lingo->push(Common::String("???? ????"));
		return;
	}

	g_lingo->push(Common::tag2string(info.type) + " " + Common::tag2string(info.creator));
}

void FileIOXtra::m_setFinderInfo(int nargs) {
	Common::String info;
	if (!popString(info))
		return;
	if (g_director->getPlatform() != Common::kPlatformWindows)
		warning("STUB: FileIOXtra::m_setFinderInfo(): saved games cannot keep the type and creator '%s'", info.c_str());
	g_lingo->push(Datum());
}

void FileIOXtra::m_setNewlineConversion(int nargs) {
	const Datum on = g_lingo->pop();
	if (on.type != INT) {
		g_lingo->lingoError("Integer expected");
		return;
	}

	// Does nothing on Windows
	getMe()->_convertNewlines = on.u.i && g_director->getPlatform() != Common::kPlatformWindows;
	g_lingo->push(Datum());
}

void FileIOXtra::m_delete(int nargs) {
	FileIOXtraObject *me = getMe();
	me->_status = me->remove();
	g_lingo->push(Datum());
}

void FileIOXtra::m_version(int nargs) {
	const int version = g_director->getVersion();
	g_lingo->push(Common::String::format("FileIO for Director %d.%d.%d", version / 100, version / 10 % 10, version % 10));
}

void FileIOXtra::m_getOSDirectory(int nargs) {
	g_lingo->push(Common::String(g_director->getPlatform() == Common::kPlatformWindows ? "C:\\WINDOWS" : "Macintosh HD:System Folder:"));
}

// Names of the same encoding which movies may use
static const struct {
	const char *name;
	Common::CodePage encoding;
} charSets[] = {
	{ "utf-8",			Common::kUtf8 },
	{ "windows-1252",	Common::kWindows1252 },
	{ "iso-8859-1",		Common::kISO8859_1 },
	{ "shift_jis",		Common::kWindows932 },
	{ "macintosh",		Common::kMacRoman },
};

void FileIOXtra::m_getCharSet(int nargs) {
	FileIOXtraObject *me = getMe();
	g_lingo->push(me->_charSet);
}

void FileIOXtra::m_setCharSet(int nargs) {
	FileIOXtraObject *me = getMe();
	Common::String name;
	if (!popString(name))
		return;

	for (uint i = 0; i < ARRAYSIZE(charSets); i++) {
		if (name.equalsIgnoreCase(charSets[i].name)) {
			me->_encoding = charSets[i].encoding;
			me->_charSet = charSets[i].name;
			g_lingo->push(Datum());
			return;
		}
	}

	me->_status = kFileIOInvalidCharSet;
	g_lingo->push(Datum());
}

void FileIOXtra::m_readByteArray(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	FileIOXtraObject *me = getMe();
	Datum result;
	if (nargs < 1 || nargs > 3) {
		g_lingo->lingoError("Wrong number of parameters");
	} else if (!args[0].isNumeric() || (nargs > 2 && !args[2].isNumeric())) {
		g_lingo->lingoError("Integer expected");
	} else if (me->startReading()) {
		const int size = args[0].asInt(), left = (int)me->_data.size() - me->_position;
		if (size < 0 || me->_position < 0 || (nargs > 2 && args[2].asInt() < 1)) {
			me->_status = kFileIOError;
		} else if (left <= 0 && size) {
			me->_status = kFileIOEndOfFile;
		} else {
			const int count = MAX(MIN(size, left), 0);
			if (LingoByteArray::putPart(args, 1, me->_data.data() + me->_position, count, result))
				me->_position += count;
		}
	}

	g_lingo->push(result);
}

// Further arguments are ignored
void FileIOXtra::m_writeByteArray(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	FileIOXtraObject *me = getMe();
	const ByteArrayObject *source = nargs ? LingoByteArray::toByteArray(args[0]) : nullptr;
	if (!nargs) {
		g_lingo->lingoError("Wrong number of parameters");
	} else if (!source) {
		g_lingo->lingoError("Wrong type");
	} else if ((nargs > 1 && !args[1].isNumeric()) || (nargs > 2 && !args[2].isNumeric())) {
		me->_status = kFileIOError;
		g_lingo->lingoError("Integer expected");
	} else {
		const int length = source->_data.size(), start = nargs > 1 ? args[1].asInt() : 1, size = nargs > 2 ? args[2].asInt() : length;
		if (start < 1 || start > length || size < 0)
			me->_status = kFileIOError;
		else
			me->write(Common::String((const char *)source->_data.data() + start - 1, MIN(size, length - start + 1)));
	}

	g_lingo->push(Datum());
}

} // End of namespace Director
