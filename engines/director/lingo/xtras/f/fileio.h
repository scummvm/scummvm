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

#ifndef DIRECTOR_LINGO_XTRAS_F_FILEIO_H
#define DIRECTOR_LINGO_XTRAS_F_FILEIO_H

namespace Director {

enum FileIOXtraError {
	kFileIONone = 0,
	kFileIOMemory = 1,
	kFileIOEndOfFile = -1,
	kFileIODirectoryFull = -33,
	kFileIOVolumeFull = -34,
	kFileIOVolumeNotFound = -35,
	kFileIOError = -36,
	kFileIOBadFileName = -37,
	kFileIOFileNotOpen = -38,
	kFileIOTooManyOpen = -42,
	kFileIOFileNotFound = -43,
	kFileIONoSuchDrive = -56,
	kFileIONoDisk = -65,
	kFileIODirectoryNotFound = -120,
	kFileIOFileIsOpen = -121,
	kFileIOFileExists = -122,
	kFileIOReadOnly = -123,
	kFileIOWriteOnly = -124,
	kFileIOInvalidCharSet = -125
};

enum FileIOXtraMode {
	kFileIOReadWrite = 0,
	kFileIORead = 1,
	kFileIOWrite = 2
};

class FileIOXtraObject : public Object<FileIOXtraObject> {
public:
	FileIOXtraObject(ObjectType objType);
	FileIOXtraObject(const FileIOXtraObject &obj);
	~FileIOXtraObject() override;

	void dispose() override;

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;

	FileIOXtraError open(const Common::String &path, int mode);
	FileIOXtraError close();
	void resetCharSet();
	FileIOXtraError create(const Common::String &path);
	FileIOXtraError remove();

	bool flush(const Common::String &saveName);
	bool startReading();
	Common::String readChar();
	Common::String readToken(const Common::String &skip, const Common::String &stop);
	Common::String readFile();
	void write(const Common::String &text);

	Common::String _fileName;	// As given by the movie
	Common::String _filterMask;
	int _status = kFileIONone;
	int _mode = -1;
	int _position = 0;	// Stays without an open file
	bool _isOpen = false;
	bool _convertNewlines = false;
	Common::CodePage _encoding = Common::kUtf8;	// Of the file
	Common::String _charSet = "utf-8";
	Common::Array<byte> _data;

private:
	Common::String _saveName;
	bool _changed = false;
};

namespace FileIOXtra {

extern const char *const xlibName;

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

extern const BuiltinProto builtins[];

// Files written by movies come before those of the game
Common::SeekableReadStream *openFile(const Common::String &path);
bool writeFile(const Common::String &path, const Common::Array<byte> &data);

// For the other Xtras which work with files. As above, only saved games are ever changed.
bool readFile(const Common::String &path, Common::Array<byte> &data);
bool fileExists(const Common::String &path);
bool folderExists(const Common::String &path);
bool deleteFile(const Common::String &path);
bool copyFile(const Common::String &from, const Common::String &to);
bool moveFile(const Common::String &from, const Common::String &to);
bool createFolder(const Common::String &path);
bool deleteFiles(const Common::String &folder, const Common::String &pattern);
bool deleteFolder(const Common::String &path);
bool moveFolder(const Common::String &from, const Common::String &to);
// Folders which are not in the game list all saved games, as nobody knows what is in them
bool isVirtualFolder(const Common::String &path);
bool copyFolder(const Common::String &from, const Common::String &to, bool recursive = true, const Common::String &pattern = "*");
// Names without the folder. The pattern has the wildcards of Windows.
Common::StringArray listFiles(const Common::String &folder, const Common::String &pattern = "*");
Common::StringArray listFolders(const Common::String &folder, const Common::String &pattern = "*");
// Full paths, folder by folder
Common::StringArray listAllFiles(const Common::String &folder, const Common::String &pattern = "*");
void sortNames(Common::StringArray &names);
Common::String addSeparator(const Common::String &folder);
Common::String getFolderOf(const Common::String &path);

enum DriveType {
	kDriveMissing = 1,	// These are the numbers of Windows
	kDriveFixed = 3,
	kDriveCDROM = 5
};

// Movies are on C:, E: is a CD-ROM, there are no others. Everything after the letter is ignored.
DriveType getDriveType(const Common::String &path);
// In KB. As nobody knows it: there is space on the hard disk, and none on CDs.
int getDriveSize(DriveType type, bool free);

// The folders of Windows 98 by their numbers there (CSIDL), and the two others. Empty if there is no such folder.
enum {
	kFolderTemp = 100,
	kFolderCommonFiles = 101
};
Common::String getSpecialFolder(int id);

// In bytes, -1 without such a file
int64 getFileSize(const Common::String &path);
// Empty for files without one
Common::String getFileVersion(const Common::String &path);

// The endings come from the first "*." of the mask
Common::String selectFile(bool save, const Common::String &name, const Common::String &title, const Common::String &mask);

void m_new(int nargs);
void m_fileName(int nargs);
void m_status(int nargs);
void m_error(int nargs);
void m_setFilterMask(int nargs);
void m_openFile(int nargs);
void m_closeFile(int nargs);
void m_displayOpen(int nargs);
void m_displaySave(int nargs);
void m_createFile(int nargs);
void m_setPosition(int nargs);
void m_getPosition(int nargs);
void m_getLength(int nargs);
void m_writeChar(int nargs);
void m_writeString(int nargs);
void m_writeReturn(int nargs);
void m_readChar(int nargs);
void m_readLine(int nargs);
void m_readFile(int nargs);
void m_readWord(int nargs);
void m_readToken(int nargs);
void m_getFinderInfo(int nargs);
void m_setFinderInfo(int nargs);
void m_setNewlineConversion(int nargs);
void m_delete(int nargs);
void m_version(int nargs);
void m_getOSDirectory(int nargs);
void m_getCharSet(int nargs);
void m_setCharSet(int nargs);
void m_readByteArray(int nargs);
void m_writeByteArray(int nargs);

} // End of namespace FileIOXtra

} // End of namespace Director

#endif
