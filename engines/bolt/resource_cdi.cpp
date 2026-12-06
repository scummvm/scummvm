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

#include "common/translation.h"

#include "bolt/bolt.h"
#include "bolt/carnival/cdi_display.h"

namespace Bolt {

byte *BoltEngine::decompressCDi(byte *dest, uint32 size, byte flags) {
	byte *addr = dest;
	byte *dst;
	byte *dstEnd;
	byte *src;
	byte *ref = nullptr;
	int32 bytesLeft;
	int32 remaining;
	uint32 count = 0;
	uint32 dist = 0;
	uint32 type;
	uint32 i;
	byte cmd;
	byte repeat = 0;
	byte fillX = 0;
	byte fillY = 0;
	bool failed;

	if (addr == nullptr) {
		addr = (byte *)_xp->allocMem(size);
		if (addr == nullptr)
			return nullptr;
	}

	dst = addr;
	dstEnd = addr + size;
	src = _cdiBufPos;
	bytesLeft = _cdiBytesLeft;

	if (flags & 0x08) {
		remaining = (int32)size;

		while (remaining > bytesLeft) {
			if (bytesLeft > _cdiBufEnd - src) {
				warning("BoltEngine::decompressCDi(): the data runs past the end of the buffer");
				return addr;
			}

			memcpy(dst, src, bytesLeft);
			dst += bytesLeft;
			remaining -= bytesLeft;

			nextBlock();
			src = _cdiBufPos;
			bytesLeft = _cdiBytesLeft + 1;
		}

		if (remaining > _cdiBufEnd - src) {
			warning("BoltEngine::decompressCDi(): the data runs past the end of the buffer");
			return addr;
		}

		memcpy(dst, src, remaining);
		return addr;
	}

	for (;;) {
		if (src >= _cdiBufEnd) {
			warning("BoltEngine::decompressCDi(): the data runs past the end of the buffer");
			return addr;
		}

		cmd = *src++;
		type = cmd >> 5;
		failed = false;

		if (type < 2) {
			if (type == 0) {
				if (cmd & 1)
					failed = true;

				count = 31 - cmd;
			} else if (cmd == 0x3F) {
				count = 1;
			} else {
				count = 0x3F - cmd;
			}

			if (count > (uint32)(_cdiBufEnd - src) || count > (uint32)(dstEnd - dst))
				failed = true;

			if (!failed) {
				memcpy(dst, src, count);
				dst += count;
				src += count;
			}
		} else if (type < 4) {
			if (src >= _cdiBufEnd) {
				failed = true;
			} else {
				count = 35 - (cmd & 0x1F);
				dist = *src++;
				if (type == 3)
					dist += 0x100;

				if (dist == 0 || dist > (uint32)(dst - addr) || count > (uint32)(dstEnd - dst)) {
					failed = true;
				} else {
					ref = dst - dist;
					for (i = 0; i < count; i++)
						*dst++ = *ref++;
				}
			}
		} else if (type < 6) {
			if (src >= _cdiBufEnd) {
				failed = true;
			} else {
				count = (0x20 - (cmd & 0x1F)) * 4;
				if (type == 5)
					count += 2;

				dist = *src++ * 2;

				if (dist < 4 || dist > (uint32)(dst - addr) || count > (uint32)(dstEnd - dst)) {
					failed = true;
				} else {
					ref = dst - dist;
					for (i = 0; i < count; i++)
						*dst++ = *ref++;
				}
			}
		} else if (type == 6) {
			if (_cdiBufEnd - src < 3) {
				failed = true;
			} else {
				repeat = *src++;
				fillX = *src++;
				fillY = *src++;
				count = ((0x20 - (cmd & 0x1F)) + 32 * (uint32)repeat) * 4;

				if (count > (uint32)(dstEnd - dst)) {
					failed = true;
				} else {
					for (i = 0; i < count; i += 2) {
						*dst++ = fillX;
						*dst++ = fillY;
					}
				}
			}
		} else {
			if ((int32)(dst - addr) - (int32)size >= 0)
				return addr;

			if (!(_boltCurrentGroupEntry->flags & 0x01)) {
				nextBlock();
				src = _cdiBufPos;
			}
		}

		if (failed) {
			warning("BoltEngine::decompressCDi(): the data does not fit the buffers");
			return addr;
		}
	}
}

void BoltEngine::initBuffer(BOLTLib *lib, uint32 pos) {
	uint32 sectorPos = pos - pos % CDI_SECTOR_PAYLOAD_SIZE;

	if (!libRead(lib->fileHandle, sectorPos, _cdiSector, CDI_SECTOR_PAYLOAD_SIZE))
		_xp->fileError("Disc error.  The Disc may be dirty.");

	_cdiSectorLib = lib;
	_cdiSectorPos = sectorPos;
}

void BoltEngine::nextBlock() {
	initBuffer(_boltCurrentLib, _cdiSectorPos + CDI_SECTOR_PAYLOAD_SIZE);

	_cdiBufPos = _cdiSector;
	_cdiBufEnd = _cdiSector + CDI_SECTOR_PAYLOAD_SIZE;
	_cdiBytesLeft = CDI_SECTOR_PAYLOAD_SIZE - 1;
}

void BoltEngine::setResolvedPtr(byte *data, int offset, byte *ptr) {
	if (ptr == nullptr) {
		WRITE_UINT32(data + offset, 0);
		return;
	}

	uint32 idx = _resolvedPtrs.size();
	_resolvedPtrs.push_back(ptr);
	WRITE_UINT32(data + offset, idx | 0x80000000);
}

void BoltEngine::resolveFunctionCDi(uint32 *ref) {
	if (*ref == 0xFFFFFFFF) {
		*ref = 0;
		return;
	}

	uint32 index = FROM_BE_32(*ref);
	if (index >= ARRAYSIZE(_cc10GroupFreeCallbacks)) {
		warning("BoltEngine::resolveFunctionCDi(): function index %u is out of range", index);
		*ref = 0;
		return;
	}

	uint32 idx = _resolvedCallbacks.size();
	_resolvedCallbacks.push_back(_boltCurrentLib->callbacks.groupFreeCallbacks[index]);
	*ref = idx | 0x80000000;
}

bool BoltEngine::getBOLTGroupCDi(BOLTLib *lib, int16 groupId, int16 flags) {
	int16 resId = groupId;
	int16 memberCount = 0;
	int16 i;
	bool loaded = false;

	_boltLoadDepth++;

	if (lib != nullptr) {
		_boltCurrentLib = lib;
		_boltCurrentGroupEntry = &lib->groups[(uint16)groupId >> 8];

		memberCount = _boltCurrentGroupEntry->memberCount;
		if (memberCount == 0)
			memberCount = 256;

		loaded = loadGroupDirectory();

		if (loaded && flags != 0) {
			resId = (int16)(groupId & 0xFF00);

			for (i = 0; i < memberCount && loaded; i++) {
				if (getBOLTMemberCDi(lib, resId) == nullptr)
					loaded = false;
				else
					resId++;
			}
		} else if (loaded && !(_boltCurrentGroupEntry->flags & 0x01)) {
			_boltRawMemberData = _boltCurrentGroupEntry->memberData;
			_boltCurrentGroupEntry->groupBlock = (byte *)_xp->allocMem(_boltCurrentGroupEntry->groupDataSize);

			if (_boltCurrentGroupEntry->groupBlock == nullptr) {
				loaded = false;
			} else if (!libRead(lib->fileHandle, _boltCurrentGroupEntry->memberDirOffset + (uint32)memberCount * 16, _boltCurrentGroupEntry->groupBlock, _boltCurrentGroupEntry->groupDataSize)) {
				_xp->freeMem(_boltCurrentGroupEntry->groupBlock);
				_boltCurrentGroupEntry->groupBlock = nullptr;
				loaded = false;
			} else {
				_boltCurrentGroupEntry->flags |= 0x01;
			}
		}

		if (loaded) {
			if (_pendingFixupCount != 0)
				resolvePendingFixups();

			if (_boltCurrentGroupEntry->loadCbIndex != 0)
				lib->callbacks.groupLoadCallbacks[_boltCurrentGroupEntry->loadCbIndex]();

			_boltLoadDepth--;
			return true;
		}
	}

	_boltLoadDepth--;
	freeBOLTGroupCDi(lib, resId, flags);
	return false;
}

bool BoltEngine::freeBOLTGroupCDi(BOLTLib *lib, int16 groupId, int16 flags) {
	int16 resId = groupId;
	int16 i;

	if (lib == nullptr)
		return true;

	_boltCurrentGroupEntry = &lib->groups[(uint16)groupId >> 8];
	_boltRawMemberData = _boltCurrentGroupEntry->memberData;

	if (_boltCurrentGroupEntry->freeCbIndex != 0)
		lib->callbacks.groupFreeCallbacks[_boltCurrentGroupEntry->freeCbIndex]();

	if (_boltRawMemberData == nullptr)
		return true;

	if (flags != 0) {
		resId = (int16)(groupId & 0xFF00);

		for (i = 0; i < _boltCurrentGroupEntry->memberCount; i++) {
			freeBOLTMemberCDi(lib, resId);
			resId++;
		}
	} else if (_boltCurrentGroupEntry->flags & 0x01) {
		_xp->freeMem(_boltCurrentGroupEntry->groupBlock);
		_boltCurrentGroupEntry->groupBlock = nullptr;
		_boltCurrentGroupEntry->flags &= 0xFE;
	}

	return attemptFreeIndexCDi(lib, resId);
}

byte *BoltEngine::getBOLTMemberCDi(BOLTLib *lib, int16 resId) {
	BOLTGroupEntry *group;
	BOLTMemberEntry *member;
	int16 memberCount;
	uint32 blockStart;

	if (lib == nullptr)
		return nullptr;

	_boltCurrentLib = lib;
	_boltCurrentGroupEntry = &lib->groups[(uint16)resId >> 8];
	group = _boltCurrentGroupEntry;

	memberCount = group->memberCount;
	if (memberCount == 0)
		memberCount = 256;

	if (!loadGroupDirectory())
		return nullptr;

	_boltCurrentMemberEntry = &group->members[resId & 0xFF];
	member = _boltCurrentMemberEntry;

	if (member->dataPtr != nullptr)
		return member->dataPtr;

	if (group->flags & 0x01) {
		blockStart = group->memberDirOffset + (uint32)memberCount * 16;

		if (group->groupBlock == nullptr || member->fileOffset < blockStart || member->fileOffset - blockStart >= group->groupDataSize) {
			warning("BoltEngine::getBOLTMemberCDi(): the member is outside of the resident group data");
			return nullptr;
		}

		_cdiBufPos = group->groupBlock + (member->fileOffset - blockStart);
		_cdiBufEnd = group->groupBlock + group->groupDataSize;
		_cdiBytesLeft = (int32)group->groupDataSize;
	} else {
		if (_cdiSectorLib != lib || member->fileOffset < _cdiSectorPos || _cdiSectorPos + CDI_SECTOR_PAYLOAD_SIZE <= member->fileOffset)
			initBuffer(lib, member->fileOffset);

		_cdiBufPos = _cdiSector + (member->fileOffset - _cdiSectorPos);
		_cdiBufEnd = _cdiSector + CDI_SECTOR_PAYLOAD_SIZE;
		_cdiBytesLeft = CDI_SECTOR_PAYLOAD_SIZE - (int32)(_cdiBufPos - _cdiSector);
	}

	lib->callbacks.typeLoadCallbacks[member->typeCbIndex]();

	if (_boltCurrentMemberEntry->preLoadCbIndex != 0)
		lib->callbacks.memberLoadCallbacks[_boltCurrentMemberEntry->preLoadCbIndex]();

	if (_boltLoadDepth == 0 && _pendingFixupCount != 0)
		resolvePendingFixups();

	return _boltCurrentMemberEntry->dataPtr;
}

bool BoltEngine::freeBOLTMemberCDi(BOLTLib *lib, int16 resId) {
	if (lib == nullptr)
		return true;

	_boltCurrentGroupEntry = &lib->groups[(uint16)resId >> 8];
	_boltRawMemberData = _boltCurrentGroupEntry->memberData;

	if (_boltRawMemberData == nullptr)
		return true;

	_boltCurrentMemberEntry = &_boltCurrentGroupEntry->members[resId & 0xFF];

	if (_boltCurrentMemberEntry->preFreeCbIndex != 0)
		lib->callbacks.memberFreeCallbacks[_boltCurrentMemberEntry->preFreeCbIndex]();

	if (_boltCurrentMemberEntry->dataPtr != nullptr)
		lib->callbacks.typeFreeCallbacks[_boltCurrentMemberEntry->typeCbIndex]();

	return true;
}

bool BoltEngine::closeBOLTLibCDi(BOLTLib **libPtr) {
	int16 groupCount;
	int16 i;

	if (*libPtr == nullptr)
		return true;

	if ((*libPtr)->refCount != 0) {
		(*libPtr)->refCount--;
		return true;
	}

	groupCount = (*libPtr)->groupCount;
	if (groupCount == 0)
		groupCount = 256;

	for (i = groupCount - 1; i >= 0; i--) {
		freeBOLTGroupCDi(*libPtr, (int16)(i << 8), 1);
		freeBOLTGroupCDi(*libPtr, (int16)(i << 8), 0);
	}

	_xp->closeFile((*libPtr)->fileHandle);

	if (_cdiSectorLib == *libPtr)
		_cdiSectorLib = nullptr;

	delete *libPtr;
	*libPtr = nullptr;

	return true;
}

bool BoltEngine::attemptFreeIndexCDi(BOLTLib *lib, int16 groupId) {
	BOLTGroupEntry *group = &lib->groups[(uint16)groupId >> 8];
	int16 memberCount;
	int16 i;

	if (group->memberData == nullptr)
		return true;

	if (group->flags & 0x01)
		return false;

	memberCount = group->memberCount;
	if (memberCount == 0)
		memberCount = 256;

	for (i = memberCount - 1; i >= 0; i--) {
		if (group->members[i].dataPtr != nullptr)
			return false;
	}

	_xp->freeMem(group->memberData);
	group->memberData = nullptr;

	return true;
}

void BoltEngine::initDefault() {
	_boltCurrentMemberEntry->dataPtr = decompressCDi(nullptr, _boltCurrentMemberEntry->decompSize, _boltCurrentMemberEntry->flags);
}

void BoltEngine::termDefault() {
	_xp->freeMem(_boltCurrentMemberEntry->dataPtr);
	_boltCurrentMemberEntry->dataPtr = nullptr;
}

void BoltEngine::initPtr() {
	int32 count;
	int32 i;

	initDefault();

	if (_boltCurrentMemberEntry->dataPtr == nullptr)
		return;

	count = (int32)_boltCurrentMemberEntry->decompSize >> 2;
	for (i = 0; i < count; i++)
		resolveIt((uint32 *)(_boltCurrentMemberEntry->dataPtr + i * 4));
}

void BoltEngine::initPic() {
	byte *header;
	byte *source;
	byte *pixels;
	uint32 pixelCount;

	header = decompressCDi(nullptr, _boltCurrentMemberEntry->decompSize, _boltCurrentMemberEntry->flags);
	if (header == nullptr)
		return;

	if (header[1] & 0x10) {
		if (header[1] & 0x20) {
			if (header[1] & 0xC0) {
				source = memberAddrOffset(_boltCurrentLib, READ_BE_UINT32(header + 0x12));
				if (source == nullptr) {
					warning("BoltEngine::initPic(): the source of the mirrored picture is not loaded");
					_xp->freeMem(header);
					return;
				}

				pixelCount = (uint32)READ_BE_UINT16(header + 0x0A) * READ_BE_UINT16(header + 0x0C);
				pixels = (byte *)_xp->allocMem(pixelCount);
				setResolvedPtr(header, 0x12, pixels);

				if (header[1] & 0x40)
					mirrorHorizontal(source, header);
				else
					mirrorVertical(source, header);

				header[1] &= 0x1F;
			} else {
				source = memberAddr(_boltCurrentLib, (int16)READ_BE_UINT16(header + 0x12));
				if (source == nullptr) {
					warning("BoltEngine::initPic(): the picture sharing the pixels is not loaded");
					_xp->freeMem(header);
					return;
				}

				pixels = getResolvedPtr(source, 0x12) + READ_BE_UINT16(header + 0x14);
				setResolvedPtr(header, 0x12, pixels);
			}
		} else {
			pixelCount = (uint32)READ_BE_UINT16(header + 0x0A) * READ_BE_UINT16(header + 0x0C);
			pixels = (byte *)_xp->allocMem(pixelCount);
			setResolvedPtr(header, 0x12, pixels);

			if (_isCDi)
				_compositor->registerBuffer(pixels, pixelCount);
		}
	} else {
		setResolvedPtr(header, 0x12, header + 0x18);
	}

	_boltCurrentMemberEntry->dataPtr = header;
}

void BoltEngine::mirrorHorizontal(byte *source, byte *dest) {
	uint16 width = READ_BE_UINT16(dest + 0x0A);
	uint16 height = READ_BE_UINT16(dest + 0x0C);
	byte *srcPixels = getResolvedPtr(source, 0x12);
	byte *dstPixels = getResolvedPtr(dest, 0x12);
	uint16 x;
	uint16 y;

	if (!(READ_UINT16(source) & 0x0004))
		WRITE_BE_UINT16(dest + 0x06, (uint16)(0 - READ_UINT16(source + 0x06) - width));

	for (y = 0; y < height; y++) {
		for (x = 0; x < width; x++)
			dstPixels[width - 1 - x] = *srcPixels++;

		dstPixels += width;
	}
}

void BoltEngine::mirrorVertical(byte *source, byte *dest) {
	uint16 width = READ_BE_UINT16(dest + 0x0A);
	uint16 height = READ_BE_UINT16(dest + 0x0C);
	byte *srcPixels = getResolvedPtr(source, 0x12);
	byte *dstPixels = getResolvedPtr(dest, 0x12);
	uint16 y;

	if (!(READ_UINT16(source) & 0x0004))
		WRITE_BE_UINT16(dest + 0x08, (uint16)(0 - READ_UINT16(source + 0x08) - height));

	for (y = 0; y < height; y++) {
		memcpy(dstPixels + (uint32)(height - 1 - y) * width, srcPixels, width);
		srcPixels += width;
	}
}

void BoltEngine::termPic() {
	byte *pic = _boltCurrentMemberEntry->dataPtr;

	if ((READ_UINT16(pic) & 0x0010) && !(READ_UINT16(pic) & 0x0020)) {
		if (_isCDi)
			_compositor->unregisterBuffer(getResolvedPtr(pic, 0x12));

		_xp->freeMem(getResolvedPtr(pic, 0x12));
	}

	termDefault();
}

void BoltEngine::initCMap() {
	initDefault();
}

void BoltEngine::initCycl() {
	int16 i;

	initDefault();

	if (_boltCurrentMemberEntry->dataPtr == nullptr)
		return;

	for (i = 0; i <= 3; i++)
		resolveIt((uint32 *)(_boltCurrentMemberEntry->dataPtr + 8 + i * 4));
}

void BoltEngine::termCycl() {
	if (_cyclePtr == _boltCurrentMemberEntry->dataPtr)
		stopCycle();

	termDefault();
}

void BoltEngine::termCyclRot() {
	int16 i;

	if (_cyclePtr != nullptr) {
		for (i = 0; i <= 3; i++) {
			if (getResolvedPtr(_cyclePtr, 8 + i * 4) == _boltCurrentMemberEntry->dataPtr) {
				WRITE_UINT16(_cyclePtr + i * 2, 0);
				WRITE_UINT32(_cyclePtr + 8 + i * 4, 0);
			}
		}
	}

	termDefault();
}

void BoltEngine::stopCycle() {
	_cycleIntNode.flags |= 1;
	_cycleStatus &= 0xFFFE;
	_cyclePtr = nullptr;
}

void BoltEngine::initFredAT() {
	int32 offset;

	initDefault();

	if (_boltCurrentMemberEntry->dataPtr == nullptr) {
		warning("BoltEngine::initFredAT(): the member could not be loaded");
		return;
	}

	for (offset = 0; offset < (int32)_boltCurrentMemberEntry->decompSize; offset += 6)
		resolveIt((uint32 *)(_boltCurrentMemberEntry->dataPtr + offset));
}

void BoltEngine::initFredHO() {
	int32 offset;

	initDefault();

	if (_boltCurrentMemberEntry->dataPtr == nullptr) {
		warning("BoltEngine::initFredHO(): the member could not be loaded");
		return;
	}

	for (offset = 0; offset < (int32)_boltCurrentMemberEntry->decompSize; offset += 0x48)
		resolveIt((uint32 *)(_boltCurrentMemberEntry->dataPtr + offset + 4));
}

void BoltEngine::initGeorgeAT() {
	int32 offset;

	initDefault();

	if (_boltCurrentMemberEntry->dataPtr == nullptr) {
		warning("BoltEngine::initGeorgeAT(): the member could not be loaded");
		return;
	}

	for (offset = 0; offset < (int32)_boltCurrentMemberEntry->decompSize; offset += 6)
		resolveIt((uint32 *)(_boltCurrentMemberEntry->dataPtr + offset));
}

void BoltEngine::initGeorgeHO() {
	int32 offset;

	initDefault();

	if (_boltCurrentMemberEntry->dataPtr == nullptr) {
		warning("BoltEngine::initGeorgeHO(): the member could not be loaded");
		return;
	}

	for (offset = 0; offset < (int32)_boltCurrentMemberEntry->decompSize; offset += 0x4A)
		resolveIt((uint32 *)(_boltCurrentMemberEntry->dataPtr + offset + 4));
}

void BoltEngine::initSoundMap() {
	byte *data;
	uint32 size;

	initDefault();

	data = _boltCurrentMemberEntry->dataPtr;
	if (data == nullptr) {
		warning("BoltEngine::initSoundMap(): the member could not be loaded");
		return;
	}

	size = _boltCurrentMemberEntry->decompSize;
	WRITE_BE_UINT32(data + 4, size - 8);
	WRITE_BE_UINT16(data + 2, (uint16)((size - 8) >> 7));
}

void BoltEngine::initViewPort() {
	byte *data;

	initDefault();

	data = _boltCurrentMemberEntry->dataPtr;
	if (data == nullptr)
		return;

	resolveIt((uint32 *)(data + 0x02));
	resolveIt((uint32 *)(data + 0x20));
	resolveIt((uint32 *)(data + 0x24));
	resolveIt((uint32 *)(data + 0x28));
	resolveIt((uint32 *)(data + 0x2C));
	resolveIt((uint32 *)(data + 0x30));
	resolveIt((uint32 *)(data + 0x34));
	resolveIt((uint32 *)(data + 0x38));
	resolveIt((uint32 *)(data + 0x3C));
	resolveIt((uint32 *)(data + 0x7A));

	resolveFunctionCDi((uint32 *)(data + 0x7E));
	resolveFunctionCDi((uint32 *)(data + 0x82));
	resolveFunctionCDi((uint32 *)(data + 0x86));
	resolveFunctionCDi((uint32 *)(data + 0x8A));

	if (READ_UINT32(data + 0x8A) == 0 && READ_UINT32(data + 0x86) == 0)
		setViewPortAddHook(data, 0x86, addRectNoSaveBackCb);
}

void BoltEngine::initViewPortList() {
	int32 i;

	initDefault();

	_viewPortListPtr = _boltCurrentMemberEntry->dataPtr;
	if (_viewPortListPtr == nullptr)
		return;

	for (i = 0; i < (int32)READ_BE_UINT16(_viewPortListPtr); i++)
		resolveIt((uint32 *)(_viewPortListPtr + 8 + i * 4));

	_vPort = _viewPortListPtr + 8;

	resolveIt((uint32 *)(_viewPortListPtr + 4));
}

void BoltEngine::initDefaultCb() {
	((BoltEngine *)g_engine)->initDefault();
}

void BoltEngine::initDefaultWordsCb() {
	((BoltEngine *)g_engine)->initDefault();
	((BoltEngine *)g_engine)->swapAllWords();
}

void BoltEngine::initDefaultLongsCb() {
	((BoltEngine *)g_engine)->initDefault();
	((BoltEngine *)g_engine)->swapAllLongs();
}

void BoltEngine::initDefaultTwoWordsCb() {
	((BoltEngine *)g_engine)->initDefault();
	((BoltEngine *)g_engine)->swapFirstTwoWords();
}

void BoltEngine::initDefaultFourWordsCb() {
	((BoltEngine *)g_engine)->initDefault();
	((BoltEngine *)g_engine)->swapFirstFourWords();
}

void BoltEngine::termDefaultCb() {
	((BoltEngine *)g_engine)->termDefault();
}

void BoltEngine::initPtrCb() {
	((BoltEngine *)g_engine)->initPtr();
}

void BoltEngine::initPicCb() {
	((BoltEngine *)g_engine)->initPic();
	((BoltEngine *)g_engine)->swapSpriteHeader();
}

void BoltEngine::termPicCb() {
	((BoltEngine *)g_engine)->termPic();
}

void BoltEngine::initCMapCb() {
	((BoltEngine *)g_engine)->initCMap();
	((BoltEngine *)g_engine)->swapPicHeader();
}

void BoltEngine::initCyclCb() {
	((BoltEngine *)g_engine)->initCycl();
	((BoltEngine *)g_engine)->swapFirstFourWords();
}

void BoltEngine::termCyclCb() {
	((BoltEngine *)g_engine)->termCycl();
}

void BoltEngine::termCyclRotCb() {
	((BoltEngine *)g_engine)->termCyclRot();
}

void BoltEngine::initFredATCb() {
	((BoltEngine *)g_engine)->initFredAT();
}

void BoltEngine::initFredHOCb() {
	((BoltEngine *)g_engine)->initFredHO();
}

void BoltEngine::initGeorgeATCb() {
	((BoltEngine *)g_engine)->initGeorgeAT();
}

void BoltEngine::initGeorgeHOCb() {
	((BoltEngine *)g_engine)->initGeorgeHO();
}

void BoltEngine::initSoundMapCb() {
	((BoltEngine *)g_engine)->initSoundMap();
}

void BoltEngine::initViewPortCb() {
	((BoltEngine *)g_engine)->initViewPort();
}

void BoltEngine::initViewPortListCb() {
	((BoltEngine *)g_engine)->initViewPortList();
}

void BoltEngine::initCallbacksCDi() {
	int i;

	for (i = 0; i < ARRAYSIZE(_cc10TypeLoadCallbacks); i++) {
		_cc10TypeLoadCallbacks[i] = initDefaultCb;
		_cc10TypeFreeCallbacks[i] = termDefaultCb;
	}

	_cc10TypeLoadCallbacks[2] = initDefaultWordsCb;
	_cc10TypeLoadCallbacks[8] = initPicCb;
	_cc10TypeLoadCallbacks[10] = initCMapCb;
	_cc10TypeLoadCallbacks[11] = initCyclCb;
	_cc10TypeLoadCallbacks[12] = initDefaultTwoWordsCb;
	_cc10TypeLoadCallbacks[14] = initDefaultFourWordsCb;
	_cc10TypeLoadCallbacks[15] = initViewPortCb;
	_cc10TypeLoadCallbacks[16] = initViewPortListCb;
	_cc10TypeLoadCallbacks[19] = initSoundMapCb;

	_cc10TypeFreeCallbacks[8] = termPicCb;
	_cc10TypeFreeCallbacks[11] = termCyclCb;
	_cc10TypeFreeCallbacks[12] = termCyclRotCb;
	_cc10TypeFreeCallbacks[16] = termViewPortListCb;
	_cc10TypeFreeCallbacks[19] = nullptr;

	_cc10MemberLoadCallbacks[0] = nullptr;
	_cc10MemberFreeCallbacks[0] = nullptr;
	_cc10GroupLoadCallbacks[0] = nullptr;
	_cc10GroupLoadCallbacks[1] = initVPGroupCb;
	_cc10GroupFreeCallbacks[0] = nullptr;
	_cc10GroupFreeCallbacks[1] = termVPGroupCb;

	_cc10Callbacks.typeLoadCallbacks = _cc10TypeLoadCallbacks;
	_cc10Callbacks.typeFreeCallbacks = _cc10TypeFreeCallbacks;
	_cc10Callbacks.memberLoadCallbacks = _cc10MemberLoadCallbacks;
	_cc10Callbacks.memberFreeCallbacks = _cc10MemberFreeCallbacks;
	_cc10Callbacks.groupLoadCallbacks = _cc10GroupLoadCallbacks;
	_cc10Callbacks.groupFreeCallbacks = _cc10GroupFreeCallbacks;

	for (i = 0; i < ARRAYSIZE(_cc20TypeLoadCallbacks); i++) {
		_cc20TypeLoadCallbacks[i] = initDefaultCb;
		_cc20TypeFreeCallbacks[i] = termDefaultCb;
	}

	_cc20TypeLoadCallbacks[2] = initDefaultWordsCb;
	_cc20TypeLoadCallbacks[4] = initDefaultLongsCb;
	_cc20TypeLoadCallbacks[6] = initPtrCb;
	_cc20TypeLoadCallbacks[8] = initPicCb;
	_cc20TypeLoadCallbacks[10] = initCMapCb;
	_cc20TypeLoadCallbacks[11] = initCyclCb;
	_cc20TypeLoadCallbacks[12] = initDefaultTwoWordsCb;
	_cc20TypeLoadCallbacks[14] = initDefaultFourWordsCb;
	_cc20TypeLoadCallbacks[19] = initSoundMapCb;
	_cc20TypeLoadCallbacks[24] = initFredATCb;
	_cc20TypeLoadCallbacks[25] = initFredHOCb;
	_cc20TypeLoadCallbacks[27] = initGeorgeATCb;
	_cc20TypeLoadCallbacks[28] = initGeorgeHOCb;

	_cc20TypeFreeCallbacks[8] = termPicCb;
	_cc20TypeFreeCallbacks[11] = termCyclCb;
	_cc20TypeFreeCallbacks[12] = termCyclRotCb;
	_cc20TypeFreeCallbacks[19] = nullptr;

	_cc20MemberLoadCallbacks[0] = nullptr;
	_cc20MemberFreeCallbacks[0] = nullptr;
	_cc20GroupLoadCallbacks[0] = nullptr;
	_cc20GroupFreeCallbacks[0] = nullptr;

	_cc20Callbacks.typeLoadCallbacks = _cc20TypeLoadCallbacks;
	_cc20Callbacks.typeFreeCallbacks = _cc20TypeFreeCallbacks;
	_cc20Callbacks.memberLoadCallbacks = _cc20MemberLoadCallbacks;
	_cc20Callbacks.memberFreeCallbacks = _cc20MemberFreeCallbacks;
	_cc20Callbacks.groupLoadCallbacks = _cc20GroupLoadCallbacks;
	_cc20Callbacks.groupFreeCallbacks = _cc20GroupFreeCallbacks;
}

bool BoltEngine::checkCDiFiles() {
	static const char *const fileNames[] = { "cc10.blt", "cc20.blt" };
	Common::File file;
	byte sector[12];
	uint32 i;

	for (i = 0; i < ARRAYSIZE(fileNames); i++) {
		if (!file.open(fileNames[i])) {
			GUIErrorMessageFormat(_("The file %s was not found."), fileNames[i]);
			return false;
		}

		if (file.size() % CDI_SECTOR_SIZE != 0 || file.read(sector, sizeof(sector)) != sizeof(sector) ||
			sector[0] != 0x00 || sector[11] != 0x00 || memcmp(sector + 1, "\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF", 10) != 0) {
			GUIErrorMessageFormat(_("%s must be a raw CD-i file with %d bytes per sector, including the sync, header and subheader bytes. Extract it again from the disc image without removing them."), fileNames[i], CDI_SECTOR_SIZE);
			return false;
		}

		file.close();
	}

	return true;
}

} // End of namespace Bolt
