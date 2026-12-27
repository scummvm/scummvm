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

#ifndef DIRECTOR_LINGO_XTRAS_FILEXTRA_H
#define DIRECTOR_LINGO_XTRAS_FILEXTRA_H

namespace Director {

class FileXtraObject : public Object<FileXtraObject> {
public:
	FileXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
};

namespace FileXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

// Results of the functions, and the error numbers of FileXtra4
enum {
	kFXNoError			= 0,
	kFXFailure			= -1,
	kFXNotDeleted		= -5,
	kFXFileNotFound		= -7,
	kFXIsFolder			= -8,
	kFXNotCreated		= -9,
	kFXFolderNotFound	= -15,
	kFXIsNoFolder		= -16,
	kFXFolderNotCreated	= -17,
	kFXFolderNotDeleted	= -18,
	kFXNoVolume			= -51,
	kFXNoCDROM			= -61
};

int checkDrive(const Common::String &path);
int checkFile(const Common::String &path);
int checkFolder(const Common::String &path);
bool hasWildcards(const Common::String &path);
Common::StringArray findFiles(const Common::String &path);
bool copyFile(const Common::String &from, const Common::String &to);
int copyFiles(const Common::String &from, const Common::String &to, int failure);
int deleteFiles(const Common::String &path);
int copyFolder(const Common::String &from, const Common::String &to, bool recursive);
int listFolder(const Common::String &path, Datum &result);
Datum listDrives(const char *end);
Common::String getDateOf(const Common::String &path);

void m_new(int nargs);

void m_DriveExists(int nargs);
void m_DrivesToList(int nargs);
void m_DriveFreeSpace(int nargs);
void m_DriveIsCDROM(int nargs);
void m_FileOpenDialog(int nargs);
void m_FileSaveAsDialog(int nargs);
void m_FileExists(int nargs);
void m_RenameFile(int nargs);
void m_DeleteFile(int nargs);
void m_CopyFile(int nargs);
void m_GetFileModDate(int nargs);
void m_DirectoryExists(int nargs);
void m_CreateDirectory(int nargs);
void m_DeleteDirectory(int nargs);
void m_XDeleteDirectory(int nargs);
void m_CopyDirectory(int nargs);
void m_XCopyDirectory(int nargs);
void m_DirectoryToList(int nargs);

} // End of namespace FileXtra

} // End of namespace Director

#endif
