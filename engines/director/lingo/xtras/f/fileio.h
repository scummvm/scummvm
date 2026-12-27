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
