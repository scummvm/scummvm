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

#ifndef TOPGUN_GAMES_MOL_MOLFILEIO_H
#define TOPGUN_GAMES_MOL_MOLFILEIO_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str-array.h"
#include "common/str.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kMolFileIoFunctionCount = 27,
	kMolFileIoMaxArguments = 3,
	kMolFileIoNoFindHandle = -1,
	kMolFileIoFindOpen = 1,
	kMolFileIoPathSize = 256,
	kMolFileIoFindPatternSize = 264,
	kMolFileIoStringSlotSize = 513,
	kMolFileIoStringTransferLimit = 512,
	kMolFileIoMaxItemSize = 4,
	kMolFileIoCopyBlockSize = 4096,
	kMolFileIoFindCloseResult = 1
};

struct MolFileIoContext {
	bool ready = false;
	int32 findHandle = kMolFileIoNoFindHandle;
	Common::StringArray findNames;
	uint32 findIndex = 0;
};

class MolFileIo {
public:
	MolFileIo(PluginServices32 *host, MolFileIoContext &context);

	uint32 fileIoOpen(const char *name, uint32 flags);
	uint32 fileIoClose(uint32 handle);
	uint32 fileIoGet(uint32 handle, uint32 itemSize, int32 *cells, uint32 count);
	uint32 fileIoPut(uint32 handle, uint32 itemSize, const int32 *cells, uint32 count);
	int32 fileIoRead(uint32 handle, char *buffer, uint32 count);
	int32 fileIoWrite(uint32 handle, const char *buffer, uint32 count);
	uint32 fileIoReadLine(uint32 handle, char *line, bool hasPreviousByte);
	int32 fileIoWriteLine(uint32 handle, const char *line);
	int32 fileIoSeek(uint32 handle, int32 offset, int32 origin);
	int32 fileIoLength(uint32 handle);
	int32 fileIoFindFirst(const char *pattern, char *result, int32 usePath);
	int32 fileIoFindNext(char *result);
	int32 fileIoFindClose();
	int32 fileIoSetDataPath(const char *path);
	int32 fileIoSetDataPathRel(const char *path);
	uint32 fileIoDataOpen(char *name, uint32 room, uint32 flags);
	int32 fileIoDirCreate(const char *path);
	int32 fileIoDirCreateRel(const char *path);
	int32 fileIoDirRemove(const char *path);
	int32 fileIoDirRemoveRel(const char *path);
	int32 fileIoGetTempDir(char *result);
	int32 fileIoRename(const char *oldName, const char *newName);
	int32 fileIoCopy(const char *existingName, const char *newName, int32 failIfExists);
	int32 fileIoReadBytes(uint32 handle, byte *buffer, int32 count);
	int32 fileIoWriteBytes(uint32 handle, const byte *buffer, int32 count);

	void closeOpenHandles();

private:
	PluginServices32 *_host;
	MolFileIoContext &_context;
	Common::String _dataPath;
	Common::String _findPattern;
	Common::Array<uint32> _openHandles;

	uint32 readItemsToMemory(uint32 handle, int32 *cells, uint32 count, uint32 itemSize);
	uint32 writeItemsFromMemory(uint32 handle, const int32 *cells, uint32 count, uint32 itemSize);
	void limitLength(Common::String &text, uint32 size) const;
};

class MolFileIoPlugin : public Plugin32 {
public:
	MolFileIoPlugin(PluginServices32 *host);
	~MolFileIoPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;

private:
	PluginServices32 *_host;
	MolFileIoContext *_context = nullptr;
	MolFileIo *_fileIo = nullptr;

	// Lifecycle
	bool initContext();
	void freeContext();
	bool markContextReady();
	void closeFindHandle();

	// Functions called by scripts
	int32 scriptFileOpen(int32 nameRef, int32 flags);
	int32 scriptFileClose(int32 handle);
	int32 scriptFileGetC(int32 handle, int32 address, int32 count);
	int32 scriptFileGetS(int32 handle, int32 address, int32 count);
	int32 scriptFileGetL(int32 handle, int32 address, int32 count);
	int32 scriptFilePutC(int32 handle, int32 address, int32 count);
	int32 scriptFilePutS(int32 handle, int32 address, int32 count);
	int32 scriptFilePutL(int32 handle, int32 address, int32 count);
	int32 scriptFileRead(int32 handle, int32 stringRef, int32 count);
	int32 scriptFileWrite(int32 handle, int32 stringRef, int32 count);
	int32 scriptFileReadLine(int32 handle, int32 stringRef);
	int32 scriptFileWriteLine(int32 handle, int32 stringRef);
	int32 scriptFileSeek(int32 handle, int32 offset, int32 origin);
	int32 scriptFileLength(int32 handle);
	int32 scriptFileFindFirst(int32 patternRef, int32 resultRef, int32 usePath);
	int32 scriptFileFindNext(int32 resultRef);
	int32 scriptFileFindClose();
	int32 scriptFileSetDataPath(int32 pathRef);
	int32 scriptFileSetDataPathRel(int32 pathRef);
	int32 scriptFileDataOpen(int32 nameRef, int32 flags);
	int32 scriptFileDirCreate(int32 pathRef);
	int32 scriptFileDirCreateRel(int32 pathRef);
	int32 scriptFileDirRemove(int32 pathRef);
	int32 scriptFileDirRemoveRel(int32 pathRef);
	int32 scriptFileGetTempDir(int32 resultRef);
	int32 scriptFileRename(int32 oldRef, int32 newRef);
	int32 scriptFileCopy(int32 existingRef, int32 newRef, int32 failIfExists);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_MOLFILEIO_H
