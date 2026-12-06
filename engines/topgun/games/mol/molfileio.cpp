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

#include "common/archive.h"
#include "common/endian.h"
#include "common/path.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/ace/fileio.h"
#include "topgun/games/mol/molfileio.h"

namespace Topgun {

enum {
	kMolFileIoFunctionFileOpen,
	kMolFileIoFunctionFileClose,
	kMolFileIoFunctionFileGetC,
	kMolFileIoFunctionFileGetS,
	kMolFileIoFunctionFileGetL,
	kMolFileIoFunctionFilePutC,
	kMolFileIoFunctionFilePutS,
	kMolFileIoFunctionFilePutL,
	kMolFileIoFunctionFileRead,
	kMolFileIoFunctionFileWrite,
	kMolFileIoFunctionFileReadLine,
	kMolFileIoFunctionFileWriteLine,
	kMolFileIoFunctionFileSeek,
	kMolFileIoFunctionFileLength,
	kMolFileIoFunctionFileFindFirst,
	kMolFileIoFunctionFileFindNext,
	kMolFileIoFunctionFileFindClose,
	kMolFileIoFunctionFileSetDataPath,
	kMolFileIoFunctionFileSetDataPathRel,
	kMolFileIoFunctionFileDataOpen,
	kMolFileIoFunctionFileDirCreate,
	kMolFileIoFunctionFileDirCreateRel,
	kMolFileIoFunctionFileDirRemove,
	kMolFileIoFunctionFileDirRemoveRel,
	kMolFileIoFunctionFileGetTempDir,
	kMolFileIoFunctionFileRename,
	kMolFileIoFunctionFileCopy
};

static const char *const kMolFileIoFunctionNames[kMolFileIoFunctionCount] = {
	"FileOpen",
	"FileClose",
	"FileGetC",
	"FileGetS",
	"FileGetL",
	"FilePutC",
	"FilePutS",
	"FilePutL",
	"FileRead",
	"FileWrite",
	"FileReadLine",
	"FileWriteLine",
	"FileSeek",
	"FileLength",
	"FileFindFirst",
	"FileFindNext",
	"FileFindClose",
	"FileSetDataPath",
	"FileSetDataPathRel",
	"FileDataOpen",
	"FileDirCreate",
	"FileDirCreateRel",
	"FileDirRemove",
	"FileDirRemoveRel",
	"FileGetTempDir",
	"FileRename",
	"FileCopy"
};

MolFileIoPlugin::MolFileIoPlugin(PluginServices32 *host) : _host(host) {
}

MolFileIoPlugin::~MolFileIoPlugin() {
	delete _fileIo;
	delete _context;
}

bool MolFileIoPlugin::init() {
	_context = new MolFileIoContext();
	_fileIo = new MolFileIo(_host, *_context);

	if (!initContext()) {
		freeContext();
		return false;
	}

	return true;
}

void MolFileIoPlugin::free() {
	freeContext();
}

int MolFileIoPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kMolFileIoFunctionCount; i++) {
		if (name == kMolFileIoFunctionNames[i])
			return i;
	}

	return -1;
}

int32 MolFileIoPlugin::callFunction(int function, const int32 *arguments, uint32 count) {
	if (function < 0 || function >= kMolFileIoFunctionCount) {
		warning("MolFileIoPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	if (!_fileIo) {
		warning("MolFileIoPlugin::callFunction(): the function '%s' is called without a context", kMolFileIoFunctionNames[function]);
		return 0;
	}

	uint32 expected = 0;
	switch (function) {
	case kMolFileIoFunctionFileFindClose:
		expected = 0;
		break;
	case kMolFileIoFunctionFileClose:
	case kMolFileIoFunctionFileLength:
	case kMolFileIoFunctionFileFindNext:
	case kMolFileIoFunctionFileSetDataPath:
	case kMolFileIoFunctionFileSetDataPathRel:
	case kMolFileIoFunctionFileDirCreate:
	case kMolFileIoFunctionFileDirCreateRel:
	case kMolFileIoFunctionFileDirRemove:
	case kMolFileIoFunctionFileDirRemoveRel:
	case kMolFileIoFunctionFileGetTempDir:
		expected = 1;
		break;
	case kMolFileIoFunctionFileOpen:
	case kMolFileIoFunctionFileReadLine:
	case kMolFileIoFunctionFileWriteLine:
	case kMolFileIoFunctionFileDataOpen:
	case kMolFileIoFunctionFileRename:
		expected = 2;
		break;
	case kMolFileIoFunctionFileGetC:
	case kMolFileIoFunctionFileGetS:
	case kMolFileIoFunctionFileGetL:
	case kMolFileIoFunctionFilePutC:
	case kMolFileIoFunctionFilePutS:
	case kMolFileIoFunctionFilePutL:
	case kMolFileIoFunctionFileRead:
	case kMolFileIoFunctionFileWrite:
	case kMolFileIoFunctionFileSeek:
	case kMolFileIoFunctionFileFindFirst:
	case kMolFileIoFunctionFileCopy:
		expected = 3;
		break;
	}

	if (count < expected)
		warning("MolFileIoPlugin::callFunction(): function %d expects %u arguments, got %u", function, expected, count);

	int32 values[kMolFileIoMaxArguments];
	for (uint32 i = 0; i < kMolFileIoMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kMolFileIoFunctionFileOpen:
		return scriptFileOpen(values[0], values[1]);
	case kMolFileIoFunctionFileClose:
		return scriptFileClose(values[0]);
	case kMolFileIoFunctionFileGetC:
		return scriptFileGetC(values[0], values[1], values[2]);
	case kMolFileIoFunctionFileGetS:
		return scriptFileGetS(values[0], values[1], values[2]);
	case kMolFileIoFunctionFileGetL:
		return scriptFileGetL(values[0], values[1], values[2]);
	case kMolFileIoFunctionFilePutC:
		return scriptFilePutC(values[0], values[1], values[2]);
	case kMolFileIoFunctionFilePutS:
		return scriptFilePutS(values[0], values[1], values[2]);
	case kMolFileIoFunctionFilePutL:
		return scriptFilePutL(values[0], values[1], values[2]);
	case kMolFileIoFunctionFileRead:
		return scriptFileRead(values[0], values[1], values[2]);
	case kMolFileIoFunctionFileWrite:
		return scriptFileWrite(values[0], values[1], values[2]);
	case kMolFileIoFunctionFileReadLine:
		return scriptFileReadLine(values[0], values[1]);
	case kMolFileIoFunctionFileWriteLine:
		return scriptFileWriteLine(values[0], values[1]);
	case kMolFileIoFunctionFileSeek:
		return scriptFileSeek(values[0], values[1], values[2]);
	case kMolFileIoFunctionFileLength:
		return scriptFileLength(values[0]);
	case kMolFileIoFunctionFileFindFirst:
		return scriptFileFindFirst(values[0], values[1], values[2]);
	case kMolFileIoFunctionFileFindNext:
		return scriptFileFindNext(values[0]);
	case kMolFileIoFunctionFileFindClose:
		return scriptFileFindClose();
	case kMolFileIoFunctionFileSetDataPath:
		return scriptFileSetDataPath(values[0]);
	case kMolFileIoFunctionFileSetDataPathRel:
		return scriptFileSetDataPathRel(values[0]);
	case kMolFileIoFunctionFileDataOpen:
		return scriptFileDataOpen(values[0], values[1]);
	case kMolFileIoFunctionFileDirCreate:
		return scriptFileDirCreate(values[0]);
	case kMolFileIoFunctionFileDirCreateRel:
		return scriptFileDirCreateRel(values[0]);
	case kMolFileIoFunctionFileDirRemove:
		return scriptFileDirRemove(values[0]);
	case kMolFileIoFunctionFileDirRemoveRel:
		return scriptFileDirRemoveRel(values[0]);
	case kMolFileIoFunctionFileGetTempDir:
		return scriptFileGetTempDir(values[0]);
	case kMolFileIoFunctionFileRename:
		return scriptFileRename(values[0], values[1]);
	case kMolFileIoFunctionFileCopy:
		return scriptFileCopy(values[0], values[1], values[2]);
	}

	return 0;
}

bool MolFileIoPlugin::initContext() {
	_context->ready = false;

	return markContextReady();
}

void MolFileIoPlugin::freeContext() {
	if (!_context)
		return;

	if (_context->ready)
		closeFindHandle();

	if (_fileIo)
		_fileIo->closeOpenHandles();

	delete _fileIo;
	_fileIo = nullptr;

	delete _context;
	_context = nullptr;
}

bool MolFileIoPlugin::markContextReady() {
	if (_context->ready)
		return true;

	_context->findHandle = kMolFileIoNoFindHandle;
	_context->ready = true;

	return _context->ready;
}

void MolFileIoPlugin::closeFindHandle() {
	if (!_context->ready)
		return;

	if (_context->findHandle != kMolFileIoNoFindHandle) {
		_context->findNames.clear();
		_context->findIndex = 0;
	}

	_context->ready = false;
}

int32 MolFileIoPlugin::scriptFileOpen(int32 nameRef, int32 flags) {
	return (int32)_fileIo->fileIoOpen(_host->getString(nameRef), (uint32)flags);
}

int32 MolFileIoPlugin::scriptFileClose(int32 handle) {
	return (int32)_fileIo->fileIoClose((uint32)handle);
}

int32 MolFileIoPlugin::scriptFileGetC(int32 handle, int32 address, int32 count) {
	uint32 items = (uint32)count;
	int32 *cells = _host->variableCells(address, items);

	if (!cells)
		return 0;

	return (int32)_fileIo->fileIoGet((uint32)handle, 1, cells, items);
}

int32 MolFileIoPlugin::scriptFileGetS(int32 handle, int32 address, int32 count) {
	uint32 items = (uint32)count;
	int32 *cells = _host->variableCells(address, items);

	if (!cells)
		return 0;

	return (int32)_fileIo->fileIoGet((uint32)handle, 2, cells, items);
}

int32 MolFileIoPlugin::scriptFileGetL(int32 handle, int32 address, int32 count) {
	uint32 items = (uint32)count;
	int32 *cells = _host->variableCells(address, items);

	if (!cells)
		return 0;

	return (int32)_fileIo->fileIoGet((uint32)handle, 4, cells, items);
}

int32 MolFileIoPlugin::scriptFilePutC(int32 handle, int32 address, int32 count) {
	uint32 items = (uint32)count;
	int32 *cells = _host->variableCells(address, items);

	if (!cells)
		return 0;

	return (int32)_fileIo->fileIoPut((uint32)handle, 1, cells, items);
}

int32 MolFileIoPlugin::scriptFilePutS(int32 handle, int32 address, int32 count) {
	uint32 items = (uint32)count;
	int32 *cells = _host->variableCells(address, items);

	if (!cells)
		return 0;

	return (int32)_fileIo->fileIoPut((uint32)handle, 2, cells, items);
}

int32 MolFileIoPlugin::scriptFilePutL(int32 handle, int32 address, int32 count) {
	uint32 items = (uint32)count;
	int32 *cells = _host->variableCells(address, items);

	if (!cells)
		return 0;

	return (int32)_fileIo->fileIoPut((uint32)handle, 4, cells, items);
}

int32 MolFileIoPlugin::scriptFileRead(int32 handle, int32 stringRef, int32 count) {
	return _fileIo->fileIoRead((uint32)handle, _host->getVariableString(stringRef), (uint32)count);
}

int32 MolFileIoPlugin::scriptFileWrite(int32 handle, int32 stringRef, int32 count) {
	return _fileIo->fileIoWrite((uint32)handle, _host->getVariableString(stringRef), (uint32)count);
}

int32 MolFileIoPlugin::scriptFileReadLine(int32 handle, int32 stringRef) {
	char *line = _host->getVariableString(stringRef);
	bool hasPreviousByte = (line != _host->getVariableString(1));

	return (int32)_fileIo->fileIoReadLine((uint32)handle, line, hasPreviousByte);
}

int32 MolFileIoPlugin::scriptFileWriteLine(int32 handle, int32 stringRef) {
	return _fileIo->fileIoWriteLine((uint32)handle, _host->getVariableString(stringRef));
}

int32 MolFileIoPlugin::scriptFileSeek(int32 handle, int32 offset, int32 origin) {
	return _fileIo->fileIoSeek((uint32)handle, offset, origin);
}

int32 MolFileIoPlugin::scriptFileLength(int32 handle) {
	return _fileIo->fileIoLength((uint32)handle);
}

int32 MolFileIoPlugin::scriptFileFindFirst(int32 patternRef, int32 resultRef, int32 usePath) {
	const char *pattern = _host->getString(patternRef);
	char *result = _host->getVariableString(resultRef);

	return _fileIo->fileIoFindFirst(pattern, result, usePath);
}

int32 MolFileIoPlugin::scriptFileFindNext(int32 resultRef) {
	return _fileIo->fileIoFindNext(_host->getVariableString(resultRef));
}

int32 MolFileIoPlugin::scriptFileFindClose() {
	return _fileIo->fileIoFindClose();
}

int32 MolFileIoPlugin::scriptFileSetDataPath(int32 pathRef) {
	return _fileIo->fileIoSetDataPath(_host->getString(pathRef));
}

int32 MolFileIoPlugin::scriptFileSetDataPathRel(int32 pathRef) {
	return _fileIo->fileIoSetDataPathRel(_host->getString(pathRef));
}

int32 MolFileIoPlugin::scriptFileDataOpen(int32 nameRef, int32 flags) {
	char *name = _host->getString(nameRef);
	uint32 room = name ? _host->getStringRoom(nameRef) : 0;

	return (int32)_fileIo->fileIoDataOpen(name, room, (uint32)flags);
}

int32 MolFileIoPlugin::scriptFileDirCreate(int32 pathRef) {
	return _fileIo->fileIoDirCreate(_host->getString(pathRef));
}

int32 MolFileIoPlugin::scriptFileDirCreateRel(int32 pathRef) {
	return _fileIo->fileIoDirCreateRel(_host->getString(pathRef));
}

int32 MolFileIoPlugin::scriptFileDirRemove(int32 pathRef) {
	return _fileIo->fileIoDirRemove(_host->getString(pathRef));
}

int32 MolFileIoPlugin::scriptFileDirRemoveRel(int32 pathRef) {
	return _fileIo->fileIoDirRemoveRel(_host->getString(pathRef));
}

int32 MolFileIoPlugin::scriptFileGetTempDir(int32 resultRef) {
	return _fileIo->fileIoGetTempDir(_host->getVariableString(resultRef));
}

int32 MolFileIoPlugin::scriptFileRename(int32 oldRef, int32 newRef) {
	char *oldName = _host->getVariableString(oldRef);
	char *newName = _host->getVariableString(newRef);

	return _fileIo->fileIoRename(oldName, newName);
}

int32 MolFileIoPlugin::scriptFileCopy(int32 existingRef, int32 newRef, int32 failIfExists) {
	char *existingName = _host->getVariableString(existingRef);
	char *newName = _host->getVariableString(newRef);

	return _fileIo->fileIoCopy(existingName, newName, failIfExists);
}

MolFileIo::MolFileIo(PluginServices32 *host, MolFileIoContext &context) : _host(host), _context(context) {
}

uint32 MolFileIo::fileIoOpen(const char *name, uint32 flags) {
	if (!name)
		return 0;

	if ((flags & kFileIoOpenDelete) != 0)
		return _host->mmioOpen(name, kMmioDelete);

	uint32 mode = kMmioRead;

	if ((flags & kFileIoOpenRead) != 0 && (flags & kFileIoOpenWrite) != 0)
		mode = kMmioReadWrite;
	else if ((flags & kFileIoOpenWrite) != 0)
		mode = kMmioWrite;

	if ((flags & kFileIoOpenCreateNew) != 0) {
		if (_host->mmioOpen(name, kMmioExist) != 0)
			return 0;

		mode |= kMmioCreate;
	}

	if ((flags & kFileIoOpenCreate) != 0 || (flags & kFileIoOpenCreateAlternate) != 0)
		mode |= kMmioCreate;

	if ((flags & kFileIoOpenMustExist) != 0) {
		if (_host->mmioOpen(name, kMmioExist) == 0)
			return 0;
	}

	if ((flags & (kFileIoOpenUnknown80 | kFileIoOpenMustExist)) != 0 && (flags & (kFileIoOpenRead | kFileIoOpenWrite)) == 0)
		return 0;

	uint32 handle = _host->mmioOpen(name, mode | kMmioDenyNone);

	if (handle != 0)
		_openHandles.push_back(handle);

	return handle;
}

uint32 MolFileIo::fileIoClose(uint32 handle) {
	if (handle == 0)
		return 0;

	uint32 result = _host->mmioClose(handle);

	if (result != 0)
		warning("MolFileIo::fileIoClose(): cannot close the handle %u", handle);

	for (uint32 i = 0; i < _openHandles.size(); i++) {
		if (_openHandles[i] == handle) {
			_openHandles.remove_at(i);
			break;
		}
	}

	return result;
}

uint32 MolFileIo::fileIoGet(uint32 handle, uint32 itemSize, int32 *cells, uint32 count) {
	if (handle == 0)
		return 0;

	return readItemsToMemory(handle, cells, count, itemSize);
}

uint32 MolFileIo::readItemsToMemory(uint32 handle, int32 *cells, uint32 count, uint32 itemSize) {
	if (itemSize == 0 || itemSize > kMolFileIoMaxItemSize) {
		warning("MolFileIo::readItemsToMemory(): the item size %u is not valid", itemSize);
		return 0;
	}

	byte buffer[kMolFileIoMaxItemSize] = {};
	uint32 i = 0;

	while (count > i && _host->mmioRead(handle, buffer, itemSize) == (int32)itemSize) {
		uint32 current = (uint32)cells[i];

		if (itemSize == 1)
			cells[i] = (int32)((current & 0xFFFFFF00) | buffer[0]);
		else if (itemSize == 2)
			cells[i] = (int32)((current & 0xFFFF0000) | READ_LE_UINT16(buffer));
		else
			cells[i] = (int32)READ_LE_UINT32(buffer);

		i++;
	}

	return i;
}

uint32 MolFileIo::fileIoPut(uint32 handle, uint32 itemSize, const int32 *cells, uint32 count) {
	if (handle == 0)
		return 0;

	return writeItemsFromMemory(handle, cells, count, itemSize);
}

uint32 MolFileIo::writeItemsFromMemory(uint32 handle, const int32 *cells, uint32 count, uint32 itemSize) {
	if (itemSize == 0 || itemSize > kMolFileIoMaxItemSize) {
		warning("MolFileIo::writeItemsFromMemory(): the item size %u is not valid", itemSize);
		return 0;
	}

	byte buffer[kMolFileIoMaxItemSize] = {};
	uint32 i = 0;

	while (count > i) {
		uint32 value = (uint32)cells[i];

		if (itemSize == 1)
			buffer[0] = (byte)value;
		else if (itemSize == 2)
			WRITE_LE_UINT16(buffer, (uint16)value);
		else
			WRITE_LE_UINT32(buffer, value);

		if (_host->mmioWrite(handle, buffer, itemSize) != (int32)itemSize)
			break;

		i++;
	}

	return i;
}

int32 MolFileIo::fileIoRead(uint32 handle, char *buffer, uint32 count) {
	if (handle == 0 || !buffer)
		return 0;

	if (count >= kMolFileIoStringTransferLimit)
		count = kMolFileIoStringTransferLimit;

	int32 result = _host->mmioRead(handle, (byte *)buffer, count);

	if (result < 0)
		warning("MolFileIo::fileIoRead(): cannot read from the handle %u", handle);

	return result;
}

int32 MolFileIo::fileIoWrite(uint32 handle, const char *buffer, uint32 count) {
	if (handle == 0 || !buffer)
		return 0;

	if (count >= kMolFileIoStringTransferLimit)
		count = kMolFileIoStringTransferLimit;

	int32 result = _host->mmioWrite(handle, (const byte *)buffer, count);

	if (result < 0)
		warning("MolFileIo::fileIoWrite(): cannot write to the handle %u", handle);

	return result;
}

uint32 MolFileIo::fileIoReadLine(uint32 handle, char *line, bool hasPreviousByte) {
	if (handle == 0 || !line)
		return 0;

	uint32 count = 0;
	char *current = line;

	*current = 0;

	for (;;) {
		char previous = (hasPreviousByte || current != line) ? current[-1] : 0;

		if (previous == 13 || count >= kMolFileIoStringTransferLimit)
			break;

		char *target = current;
		current++;

		if (_host->mmioRead(handle, (byte *)target, 1) == 0)
			break;

		count++;
	}

	char previous = (hasPreviousByte || current != line) ? current[-1] : 0;

	if (previous == 13) {
		current[-1] = 0;

		byte skipped;
		_host->mmioRead(handle, &skipped, 1);
	}

	return count;
}

int32 MolFileIo::fileIoWriteLine(uint32 handle, const char *line) {
	if (handle == 0 || !line)
		return 0;

	if (_host->mmioWrite(handle, (const byte *)line, strlen(line)) == 0)
		return 0;

	return _host->mmioWrite(handle, (const byte *)"\r\n", 2);
}

int32 MolFileIo::fileIoSeek(uint32 handle, int32 offset, int32 origin) {
	if (handle == 0)
		return 0;

	int whence = SEEK_SET;

	switch (origin) {
	case 0:
		whence = SEEK_SET;
		break;
	case 1:
		whence = SEEK_CUR;
		break;
	case 2:
		whence = SEEK_END;
		break;
	default:
		whence = SEEK_SET;
		break;
	}

	int32 result = _host->mmioSeek(handle, offset, whence);

	if (result < 0)
		warning("MolFileIo::fileIoSeek(): cannot seek in the handle %u", handle);

	return result;
}

int32 MolFileIo::fileIoLength(uint32 handle) {
	if (handle == 0)
		return 0;

	int32 position = _host->mmioSeek(handle, 0, SEEK_CUR);
	int32 length = _host->mmioSeek(handle, 0, SEEK_END);

	_host->mmioSeek(handle, position, SEEK_SET);

	if (length < 0)
		warning("MolFileIo::fileIoLength(): cannot seek in the handle %u", handle);

	return length;
}

int32 MolFileIo::fileIoFindFirst(const char *pattern, char *result, int32 usePath) {
	if (!result)
		return 0;

	if (!pattern) {
		warning("MolFileIo::fileIoFindFirst(): there is no pattern");
		return 0;
	}

	if (usePath != 0)
		_findPattern.clear();

	_findPattern += pattern;
	limitLength(_findPattern, kMolFileIoFindPatternSize);

	Common::String filePattern = Common::Path(_findPattern, '\\').getLastComponent().toString();

	Common::ArchiveMemberList members;
	SearchMan.listMatchingMembers(members, Common::Path(filePattern));

	Common::StringArray names;

	for (Common::ArchiveMemberList::const_iterator it = members.begin(); it != members.end(); ++it) {
		Common::String memberName = (*it)->getFileName();

		if (!_host->isSaveFile(memberName))
			names.push_back(memberName);
	}

	Common::StringArray saves = _host->listSaveFiles(filePattern);

	for (uint32 i = 0; i < saves.size(); i++) {
		bool known = false;

		for (uint32 j = 0; j < names.size(); j++) {
			if (names[j].equalsIgnoreCase(saves[i]))
				known = true;
		}

		if (!known)
			names.push_back(saves[i]);
	}

	_context.findNames = names;
	_context.findIndex = 0;

	if (names.empty()) {
		_context.findHandle = kMolFileIoNoFindHandle;
		return 0;
	}

	_context.findHandle = kMolFileIoFindOpen;
	Common::strlcpy(result, names[0].c_str(), kMolFileIoStringSlotSize);

	return names.size();
}

int32 MolFileIo::fileIoFindNext(char *result) {
	if (_context.findHandle == 0)
		return 0;

	if (!result)
		return 0;

	if (_context.findHandle == kMolFileIoNoFindHandle || _context.findIndex + 1 >= _context.findNames.size()) {
		_context.findIndex = _context.findNames.size();
		return 0;
	}

	_context.findIndex++;
	Common::strlcpy(result, _context.findNames[_context.findIndex].c_str(), kMolFileIoStringSlotSize);

	return 1;
}

int32 MolFileIo::fileIoFindClose() {
	_context.findNames.clear();
	_context.findIndex = 0;
	_context.findHandle = kMolFileIoNoFindHandle;

	return kMolFileIoFindCloseResult;
}

int32 MolFileIo::fileIoSetDataPath(const char *path) {
	if (!path)
		return 0;

	_dataPath = path;

	if (_dataPath.empty() || _dataPath.lastChar() != '\\')
		_dataPath += '\\';

	limitLength(_dataPath, kMolFileIoPathSize);

	return 1;
}

int32 MolFileIo::fileIoSetDataPathRel(const char *path) {
	if (!path)
		return 0;

	_dataPath.clear();
	_dataPath += path;

	if (_dataPath.empty() || _dataPath.lastChar() != '\\')
		_dataPath += '\\';

	limitLength(_dataPath, kMolFileIoPathSize);

	return 1;
}

uint32 MolFileIo::fileIoDataOpen(char *name, uint32 room, uint32 flags) {
	if (!name)
		return 0;

	Common::String path = _dataPath;
	path += name;
	limitLength(path, kMolFileIoPathSize);

	if (path.size() + 1 > room) {
		warning("MolFileIo::fileIoDataOpen(): the path '%s' does not fit in the string", path.c_str());
		return 0;
	}

	memcpy(name, path.c_str(), path.size() + 1);

	return fileIoOpen(name, flags);
}

int32 MolFileIo::fileIoDirCreate(const char *path) {
	if (!path)
		return 0;

	warning("MolFileIo::fileIoDirCreate(): cannot create the directory '%s'", path);

	return 0;
}

int32 MolFileIo::fileIoDirCreateRel(const char *path) {
	if (!path)
		return 0;

	warning("MolFileIo::fileIoDirCreateRel(): cannot create the directory '%s'", path);

	return 0;
}

int32 MolFileIo::fileIoDirRemove(const char *path) {
	if (!path)
		return 0;

	warning("MolFileIo::fileIoDirRemove(): cannot remove the directory '%s'", path);

	return 0;
}

int32 MolFileIo::fileIoDirRemoveRel(const char *path) {
	if (!path)
		return 0;

	warning("MolFileIo::fileIoDirRemoveRel(): cannot remove the directory '%s'", path);

	return 0;
}

int32 MolFileIo::fileIoGetTempDir(char *result) {
	if (!result)
		return 0;

	*result = 0;

	warning("MolFileIo::fileIoGetTempDir(): there is no temporary directory");

	return 0;
}

int32 MolFileIo::fileIoRename(const char *oldName, const char *newName) {
	if (!oldName || !newName)
		return 0;

	return _host->mmioRename(oldName, newName) ? 1 : 0;
}

int32 MolFileIo::fileIoCopy(const char *existingName, const char *newName, int32 failIfExists) {
	if (!existingName || !newName)
		return 0;

	if (failIfExists != 0 && _host->mmioOpen(newName, kMmioExist) != 0)
		return 0;

	uint32 source = _host->mmioOpen(existingName, kMmioRead | kMmioDenyNone);

	if (source == 0)
		return 0;

	uint32 destination = _host->mmioOpen(newName, kMmioWrite | kMmioCreate | kMmioDenyNone);

	if (destination == 0) {
		_host->mmioClose(source);
		return 0;
	}

	bool copied = true;
	byte buffer[kMolFileIoCopyBlockSize];
	int32 length = _host->mmioRead(source, buffer, kMolFileIoCopyBlockSize);

	while (length > 0) {
		if (_host->mmioWrite(destination, buffer, length) != length) {
			copied = false;
			break;
		}

		length = _host->mmioRead(source, buffer, kMolFileIoCopyBlockSize);
	}

	_host->mmioClose(source);

	if (_host->mmioClose(destination) != 0)
		copied = false;

	return copied ? 1 : 0;
}

int32 MolFileIo::fileIoReadBytes(uint32 handle, byte *buffer, int32 count) {
	if (handle == 0 || !buffer)
		return 0;

	int32 result = _host->mmioRead(handle, buffer, count);

	if (result < 0)
		warning("MolFileIo::fileIoReadBytes(): cannot read from the handle %u", handle);

	return result;
}

int32 MolFileIo::fileIoWriteBytes(uint32 handle, const byte *buffer, int32 count) {
	if (handle == 0 || !buffer)
		return 0;

	int32 result = _host->mmioWrite(handle, buffer, count);

	if (result < 0)
		warning("MolFileIo::fileIoWriteBytes(): cannot write to the handle %u", handle);

	return result;
}

void MolFileIo::closeOpenHandles() {
	for (uint32 i = 0; i < _openHandles.size(); i++)
		_host->mmioClose(_openHandles[i]);

	_openHandles.clear();
}

void MolFileIo::limitLength(Common::String &text, uint32 size) const {
	if (text.size() < size)
		return;

	warning("MolFileIo::limitLength(): the text '%s' does not fit in a buffer of %u bytes", text.c_str(), size);
	text = text.substr(0, size - 1);
}

} // End of namespace Topgun
