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

#include "common/endian.h"
#include "common/memstream.h"
#include "common/textconsole.h"
#include "twine/debugger/debug_state.h"
#include "twine/input.h"
#include "twine/menu/interface.h"
#include "twine/parser/blocklibrary.h"
#include "twine/renderer/redraw.h"
#include "twine/renderer/renderer.h"
#include "twine/renderer/screens.h"
#include "twine/resources/resources.h"
#include "twine/scene/actor.h"
#include "twine/scene/collision.h"
#include "twine/scene/graph.h"
#include "twine/scene/grid.h"
#include "twine/scene/scene.h"
#include "twine/shared.h"
#include "twine/twine.h"

#define CELLING_GRIDS_START_INDEX 120

namespace TwinE {

Grid::Grid(TwinEEngine *engine) : _engine(engine) {
	_blockBufferSize = SIZE_CUBE_X * SIZE_CUBE_Z * SIZE_CUBE_Y * sizeof(BlockEntry);
	_bufCube = (uint8 *)malloc(_blockBufferSize);
	resizeBrickTables(NUM_BRICKS);
}

Grid::~Grid() {
	free(_bufCube);
	for (uint32 i = 0; i < _brickMaskTable.size(); i++) {
		free(_brickMaskTable[i]);
	}
	for (uint32 i = 0; i < _bufferBrick.size(); i++) {
		free(_bufferBrick[i]);
	}
	free(_currentGrid);
	free(_nbBrickColon);
	free(_listBrickColon);
}

void Grid::resizeBrickTables(uint32 count) {
	const uint32 oldCount = _bufferBrick.size();
	if (count <= oldCount) {
		return;
	}
	_bufferBrick.resize(count, nullptr);
	_brickMaskTable.resize(count, nullptr);
	_brickSizeTable.resize(count, 0);
	_brickUsageTable.resize(count, 0);
}

void Grid::init(int32 w, int32 h) {
	const int32 numbrickentries = (1 + (w + 24) / 24);
	const size_t brickDataBufferSize = numbrickentries * MAX_BRICKS * sizeof(BrickEntry);
	_listBrickColon = (BrickEntry *)malloc(brickDataBufferSize);
	_brickInfoBufferSize = numbrickentries * sizeof(int16);
	_nbBrickColon = (int16 *)malloc(_brickInfoBufferSize);
}

void Grid::copyMask(int32 index, int32 x, int32 y, const Graphics::ManagedSurface &buffer) {
	if (_engine->_debugState->_disableGridRendering) {
		return;
	}
	if (index < 0 || index >= (int32)_brickMaskTable.size() || !_brickMaskTable[index]) {
		return;
	}
	const uint8 *ptr = _brickMaskTable[index];
	const Common::Rect &clip = _engine->_interface->_clip;
	const int32 left = x + ptr[2];
	const int32 top = y + ptr[3];
	const int32 right = left + ptr[0] - 1;
	const int32 bottom = top + ptr[1] - 1;
	if (left > clip.right || right < clip.left || bottom < clip.top || top > clip.bottom) {
		return;
	}

	RendererInterface *renderer = _engine->_renderer->rasterizer();
	if (renderer->inScene()) {
		renderer->restoreBackground(Common::Rect(clip.left, clip.top, clip.right + 1, clip.bottom + 1), ptr, left, top);
		return;
	}
	ptr += 4;
	const int32 firstRow = MAX<int32>(top, clip.top);
	const int32 lastRow = MIN<int32>(bottom, clip.bottom);
	for (int32 row = top; row < firstRow; ++row) {
		ptr += 1 + *ptr;
	}
	for (int32 row = firstRow; row <= lastRow; ++row) {
		const int runs = *ptr++;
		int32 runX = left;
		for (int run = 0; run < runs; ++run) {
			const int32 end = runX + *ptr++;
			if (run & 1) {
				const int32 copyLeft = MAX<int32>(runX, clip.left);
				const int32 copyRight = MIN<int32>(end, clip.right + 1);
				if (copyLeft < copyRight) {
					memcpy(_engine->_frontVideoBuffer.getBasePtr(copyLeft, row), buffer.getBasePtr(copyLeft, row), copyRight - copyLeft);
				}
			}
			runX = end;
		}
	}
}

const BrickEntry *Grid::getBrickEntry(int32 j, int32 i) const {
	return &_listBrickColon[j * MAX_BRICKS + i];
}

void Grid::drawOverBrick(int32 x, int32 y, int32 z) {
	const bool lba2 = _engine->isLBA2();
	const Common::Rect &clip = _engine->_interface->_clip;
	const int32 startCol = MAX<int32>(0, (clip.left + 24) / 24 - (lba2 ? 2 : 1));
	const int32 endCol = (clip.right + 24) / 24;

	for (int32 col = startCol; col <= endCol; col++) {
		for (int32 i = 0; i < _nbBrickColon[col]; i++) {
			const BrickEntry &brick = *getBrickEntry(col, i);
			if (brick.posY + 38 <= clip.top || brick.posY > clip.bottom || brick.y < y) {
				continue;
			}

			if (lba2) {
				if (brick.shape > 1 && brick.y == y) {
					continue;
				}
				const bool coversActor = (brick.x >= x && brick.z >= z) ||
					(brick.x > x && getBrickShape(brick.x - 1, brick.y, brick.z) != ShapeType::kSolid &&
					 getBrickShape(brick.x, brick.y, brick.z + 1) >= ShapeType::kSolid) ||
					(brick.z > z && getBrickShape(brick.x, brick.y, brick.z - 1) != ShapeType::kSolid &&
					 getBrickShape(brick.x + 1, brick.y, brick.z) >= ShapeType::kSolid);
				if (coversActor) {
					copyMask(brick.index, brick.posX, brick.posY, _engine->_workVideoBuffer);
				}
			} else if (brick.x + brick.z > x + z) {
				copyMask(brick.index, col * 24 - 24, brick.posY, _engine->_workVideoBuffer);
			}
		}
	}
	_engine->_renderer->rasterizer()->endBrickMasks();
}

void Grid::drawOverBrick3(int32 x, int32 y, int32 z, int32 ymax, bool cage) {
	const bool lba2 = _engine->isLBA2();
	const Common::Rect &clip = _engine->_interface->_clip;
	const int32 startCol = MAX<int32>(0, (clip.left + 24) / 24 - (lba2 ? 2 : 1));
	const int32 endCol = (clip.right + 24) / 24;

	for (int32 col = startCol; col <= endCol; col++) {
		for (int32 i = 0; i < _nbBrickColon[col]; i++) {
			const BrickEntry &brick = *getBrickEntry(col, i);
			if (brick.posY + 38 <= clip.top || brick.posY > clip.bottom || (cage && brick.y <= 0)) {
				continue;
			}
			if (lba2 && !cage && brick.y > ymax) {
				if (brick.x >= x || brick.z >= z) {
					copyMask(brick.index, brick.posX, brick.posY, _engine->_workVideoBuffer);
				}
			} else if (brick.y >= y && ((brick.x == x && brick.z == z) || brick.x > x || brick.z > z)) {
				copyMask(brick.index, lba2 ? brick.posX : col * 24 - 24, brick.posY, _engine->_workVideoBuffer);
			}
		}
	}
	_engine->_renderer->rasterizer()->endBrickMasks();
}

void Grid::processGridMask(const uint8 *buffer, uint8 *ptr) {
	const uint8 width = *buffer++;
	uint8 height = *buffer++;
	const uint8 offsetX = *buffer++;
	const uint8 offsetY = *buffer++;
	const int32 maxY = offsetY + height;

	*ptr++ = width;
	*ptr++ = height;
	*ptr++ = offsetX;
	*ptr++ = offsetY;

	uint8 *targetPtrPos = ptr;

	for (int32 y = offsetY; y < maxY; ++y) {
		uint8 numOfBlock = 0;
		uint8 opaquePixels = 0;
		uint8 *numOfBlockTargetPtr = targetPtrPos;

		targetPtrPos++;

		const uint8 numRuns = *buffer++;

		// the first time isn't skip. the skip size is 0 in that case
		if (bits(*buffer, 6, 2) != 0) {
			*targetPtrPos++ = 0;
			numOfBlock++;
		}

		for (uint8 run = 0; run < numRuns; ++run) {
			const uint8 runSpec = *buffer++;
			const uint8 runLength = bits(runSpec, 0, 6) + 1;
			const uint8 type = bits(runSpec, 6, 2);
			if (type == 2) {
				opaquePixels += runLength;
				buffer++;
			} else if (type == 1) { // 0x40
				opaquePixels += runLength;
				buffer += runLength;
			} else { // skip (type 3)
				if (opaquePixels) {
					*targetPtrPos++ = opaquePixels; // write down the number of pixel passed so far
					numOfBlock++;
					opaquePixels = 0;
				}
				*targetPtrPos++ = runLength; // write skip
				numOfBlock++;
			}
		}

		if (opaquePixels) {
			*targetPtrPos++ = opaquePixels;
			numOfBlock++;

			opaquePixels = 0;
		}

		*numOfBlockTargetPtr = numOfBlock;
	}
}

void Grid::createGridMask() {
	for (uint32 b = 0; b < _brickUsageTable.size(); b++) {
		if (!_brickUsageTable[b] || !_bufferBrick[b] || _brickSizeTable[b] == 0) {
			continue;
		}
		if (_brickMaskTable[b]) {
			free(_brickMaskTable[b]);
		}
		_brickMaskTable[b] = (uint8 *)malloc(_brickSizeTable[b]);
		processGridMask(_bufferBrick[b], _brickMaskTable[b]);
	}
}

void Grid::getSpriteSize(int32 offset, int32 *width, int32 *height, const uint8 *spritePtr) {
	spritePtr += READ_LE_INT32(spritePtr + offset * 4);

	*width = *spritePtr;
	*height = *(spritePtr + 1);
}

void Grid::loadGridBricks() {
	const uint32 numBricks = _brickUsageTable.size();
	uint32 firstBrick = numBricks;
	uint32 lastBrick = 0;
	uint32 currentBllEntryIdx = 1;

	Common::fill(_brickSizeTable.begin(), _brickSizeTable.end(), 0);
	Common::fill(_brickUsageTable.begin(), _brickUsageTable.end(), 0);

	// get block libraries usage bits: in LBA2 at start of grid header (byte 2..33), in LBA1 at end of grid
	const uint8 *ptrToBllBits = _engine->isLBA2() ? (_currentGrid + 2) : (_currentGrid + (_currentGridSize - 32));

	// for all bits under the 32bytes (256bits)
	for (uint32 i = 1; i < 256; i++) {
		const uint8 currentBitByte = *(ptrToBllBits + (i / 8));
		const uint8 currentBitMask = 1 << (7 - (i & 7));

		if (currentBitByte & currentBitMask) {
			const BlockData *currentBllPtr = getBlockLibrary(currentBllEntryIdx);
			for (const BlockDataEntry &entry : currentBllPtr->entries) {
				uint16 brickIdx = entry.brickIdx;
				if (!brickIdx) {
					continue;
				}
				brickIdx--;
				if (brickIdx >= numBricks) {
					warning("Brick index %i exceeds brick table size %u", brickIdx, numBricks);
					continue;
				}
				if (brickIdx <= firstBrick) {
					firstBrick = brickIdx;
				}

				if (brickIdx > lastBrick) {
					lastBrick = brickIdx;
				}

				_brickUsageTable[brickIdx] = 1;
			}
		}
		++currentBllEntryIdx;
	}

	if (firstBrick > lastBrick) {
		return;
	}

	const char *brkFile = _engine->isLBA2() ? Resources::HQR_LBA_BKG_FILE : Resources::HQR_LBA_BRK_FILE;
	const int32 brkBase = _engine->isLBA2() ? _bkgHeader.brkStart : 0;

	for (uint32 i = firstBrick; i <= lastBrick; i++) {
		free(_bufferBrick[i]);
		_bufferBrick[i] = nullptr;
		if (!_brickUsageTable[i]) {
			continue;
		}
		_brickSizeTable[i] = HQR::getAllocEntry(&_bufferBrick[i], brkFile, brkBase + i);
		if (_brickSizeTable[i] == 0) {
			warning("Failed to load isometric brick index %i", i);
		}
	}
}

void Grid::decompColumn(const uint8 *gridEntry, uint32 gridEntrySize, uint8 *dest, uint32 destSize) { // DecompColonne
	Common::MemoryReadStream stream(gridEntry, gridEntrySize);
	Common::MemoryWriteStream outstream(dest, destSize);
	int32 brickCount = stream.readByte();

	do {
		const int32 flag = stream.readByte();
		const int32 blockCount = bits(flag, 0, 6) + 1;
		const int32 type = bits(flag, 6, 2);
		if (type == 0) {
			for (int32 i = 0; i < blockCount; i++) {
				outstream.writeUint16LE(0);
			}
		} else if (type == 1) { // 0x40
			for (int32 i = 0; i < blockCount; i++) {
				outstream.writeUint16LE(stream.readUint16LE());
			}
		} else {
			const uint16 gridIdx = stream.readUint16LE();
			for (int32 i = 0; i < blockCount; i++) {
				outstream.writeUint16LE(gridIdx);
			}
		}
		assert(!outstream.err());
		assert(!stream.err());
	} while (--brickCount);
}

void Grid::calcGraphMsk(const uint8 *gridEntry, uint32 gridEntrySize, uint8 *dest, uint32 destSize) {
	Common::MemoryReadStream stream(gridEntry, gridEntrySize);
	Common::SeekableMemoryWriteStream outstream(dest, destSize);
	int32 brickCount = stream.readByte();

	do {
		const int32 flag = stream.readByte();
		const int32 blockCount = bits(flag, 0, 6) + 1;
		const int32 type = bits(flag, 6, 2);

		if (type == 0) {
			for (int32 i = 0; i < blockCount; i++) {
				outstream.seek(outstream.pos() + 2);
			}
		} else if (type == 1) {
			for (int32 i = 0; i < blockCount; i++) {
				outstream.writeUint16LE(stream.readUint16LE());
			}
		} else {
			const uint16 gridIdx = stream.readUint16LE();
			for (int32 i = 0; i < blockCount; i++) {
				outstream.writeUint16LE(gridIdx);
			}
		}
		assert(!outstream.err());
		assert(!stream.err());
	} while (--brickCount);
}

void Grid::copyMapToCube() {
	const int32 headerOffset = _engine->isLBA2() ? 34 : 0;
	const uint8 *gridBase = _currentGrid + headerOffset;
	const int32 gridBaseSize = _currentGridSize - headerOffset;
	int32 blockOffset = 0;

	for (int32 z = 0; z < SIZE_CUBE_Z; z++) {
		const int32 gridIdx = z * SIZE_CUBE_X;

		for (int32 x = 0; x < SIZE_CUBE_X; x++) {
			const int32 gridOffset = READ_LE_UINT16(gridBase + 2 * (x + gridIdx));
			decompColumn(gridBase + gridOffset, gridBaseSize - gridOffset, _bufCube + blockOffset, _blockBufferSize - blockOffset);
			blockOffset += 2 * SIZE_CUBE_Y;
		}
	}
}

void Grid::createCellingGridMap(const uint8 *gridPtr, int32 gridPtrSize) { // MixteMapToCube
	int32 currGridOffset = 0;
	int32 blockOffset = 0;

	for (int32 z = 0; z < SIZE_CUBE_Z; z++) {
		const uint8 *tempGridPtr = gridPtr + currGridOffset;

		for (int32 x = 0; x < SIZE_CUBE_X; x++) {
			const int gridOffset = READ_LE_UINT16(tempGridPtr);
			tempGridPtr += 2;
			calcGraphMsk(gridPtr + gridOffset, gridPtrSize - gridOffset, _bufCube + blockOffset, _blockBufferSize - blockOffset);
			blockOffset += 2 * SIZE_CUBE_Y;
		}
		currGridOffset += SIZE_CUBE_X + SIZE_CUBE_Z;
	}
}

bool Grid::initLba2BkgHeader() {
	if (_bkgHeaderLoaded) {
		return true;
	}

	uint8 *headerBuf = nullptr;
	const int32 headerSize = HQR::getAllocEntry(&headerBuf, Resources::HQR_LBA_BKG_FILE, 0);
	if (headerSize < (_engine->isLBA2Demo1996() ? 14 : 28) || headerBuf == nullptr) {
		free(headerBuf);
		warning("Failed to load LBA_BKG.HQR header");
		return false;
	}

	Common::MemoryReadStream stream(headerBuf, headerSize);
	_bkgHeader.griStart = stream.readUint16LE();
	_bkgHeader.grmStart = stream.readUint16LE();
	_bkgHeader.bllStart = stream.readUint16LE();
	_bkgHeader.brkStart = stream.readUint16LE();
	_bkgHeader.maxBrk = stream.readUint16LE();
	_bkgHeader.forbidenBrick = stream.readUint16LE();
	free(headerBuf);

	uint8 *tabBuf = nullptr;
	const int32 tabEntry = _bkgHeader.brkStart + _bkgHeader.maxBrk;
	const int32 tabSize = HQR::getAllocEntry(&tabBuf, Resources::HQR_LBA_BKG_FILE, tabEntry);
	if (tabSize <= 0 || tabBuf == nullptr) {
		free(tabBuf);
		warning("Failed to load TabAllCube from LBA_BKG.HQR entry %i", tabEntry);
		return false;
	}

	const uint32 count = tabSize / 2;
	_tabAllCube.resize(count);
	for (uint32 i = 0; i < count; ++i) {
		_tabAllCube[i].type = tabBuf[i * 2];
		_tabAllCube[i].num = tabBuf[i * 2 + 1];
	}
	free(tabBuf);

	resizeBrickTables(MAX<uint32>(NUM_BRICKS, _bkgHeader.maxBrk));
	_bkgHeaderLoaded = true;
	return true;
}

bool Grid::isExteriorCube(int32 index) {
	return initLba2BkgHeader() && index >= 0 && index < (int32)_tabAllCube.size() && _tabAllCube[index].type == 2;
}

bool Grid::incrustGrm(const ZoneStruct *zone) {
	if (!zone) {
		return false;
	}
	uint8 *grmData = nullptr;
	const int32 numGrm = zone->infoData.generic.info0;
	const int32 grmSize = HQR::getAllocEntry(&grmData, Resources::HQR_LBA_BKG_FILE, _bkgHeader.grmStart + _currentMyGrm + numGrm);
	if (grmSize < 3 || grmData == nullptr) {
		free(grmData);
		warning("Failed to load LBA2 GRM index %i", numGrm);
		return false;
	}

	const int32 xo = zone->mins.x / SIZE_BRICK_XZ;
	const int32 yo = (zone->mins.y / SIZE_BRICK_Y) * 2;
	const int32 zo = zone->mins.z / SIZE_BRICK_XZ;

	const uint8 dx = grmData[0];
	const int32 dy = grmData[1] * 2;
	const uint8 dz = grmData[2];
	const uint8 *pts = grmData + 3;

	for (int32 z = zo; z < zo + dz; ++z) {
		for (int32 x = xo; x < xo + dx; ++x) {
			if (x >= 0 && x < SIZE_CUBE_X && z >= 0 && z < SIZE_CUBE_Z && yo >= 0 && yo + dy <= SIZE_CUBE_Y * 2) {
				uint8 *ptd = _bufCube + (x * SIZE_CUBE_Y * 2) + (z * SIZE_CUBE_X * SIZE_CUBE_Y * 2) + yo;
				memcpy(ptd, pts, dy);
			}
			pts += dy;
		}
	}

	free(grmData);
	_engine->_redraw->_firstTime = true;
	return true;
}

void Grid::desIncrustGrm(const ZoneStruct *zone) {
	if (!zone || !_currentGrid || _currentGridSize <= 34) {
		return;
	}
	const int32 x0 = CLIP<int32>(zone->mins.x / SIZE_BRICK_XZ, 0, SIZE_CUBE_X - 1);
	const int32 x1 = CLIP<int32>(zone->maxs.x / SIZE_BRICK_XZ, 0, SIZE_CUBE_X - 1);
	const int32 y0 = CLIP<int32>(zone->mins.y / SIZE_BRICK_Y, 0, SIZE_CUBE_Y - 1);
	const int32 y1 = CLIP<int32>(zone->maxs.y / SIZE_BRICK_Y, 0, SIZE_CUBE_Y - 1);
	const int32 z0 = CLIP<int32>(zone->mins.z / SIZE_BRICK_XZ, 0, SIZE_CUBE_Z - 1);
	const int32 z1 = CLIP<int32>(zone->maxs.z / SIZE_BRICK_XZ, 0, SIZE_CUBE_Z - 1);

	const int32 yByte = y0 * 2;
	const int32 dyBytes = ((y1 - y0) + 1) * 2;
	const uint8 *gridBase = _currentGrid + 34;
	const int32 gridBaseSize = _currentGridSize - 34;
	uint8 col[SIZE_CUBE_Y * 2];

	for (int32 z = z0; z <= z1; ++z) {
		for (int32 x = x0; x <= x1; ++x) {
			const int32 gridOffset = READ_LE_UINT16(gridBase + 2 * (x + z * SIZE_CUBE_X));
			decompColumn(gridBase + gridOffset, gridBaseSize - gridOffset, col, sizeof(col));
			uint8 *ptd = _bufCube + (x * SIZE_CUBE_Y * 2) + (z * SIZE_CUBE_X * SIZE_CUBE_Y * 2);
			memcpy(ptd + yByte, col + yByte, dyBytes);
		}
	}
	_engine->_redraw->_firstTime = true;
}

bool Grid::initGrid(int32 index) {
	if (_engine->isLBA2()) {
		if (_engine->_scene->isOutsideScene()) {
			memset(_bufCube, 0, _blockBufferSize);
			_currentGridSize = 0;
			free(_currentGrid);
			_currentGrid = nullptr;
			return _exterior.load(_engine, index);
		}
		if (!initLba2BkgHeader()) {
			return false;
		}
		if (index < 0 || index >= (int32)_tabAllCube.size()) {
			warning("LBA2 grid cube index %i out of range (max %u)", index, _tabAllCube.size());
			return false;
		}
		if (_tabAllCube[index].type == 0) {
			return true;
		}

		const int32 gridEntryIdx = _bkgHeader.griStart + _tabAllCube[index].num;
		free(_currentGrid);
		_currentGrid = nullptr;
		_currentGridSize = HQR::getAllocEntry(&_currentGrid, Resources::HQR_LBA_BKG_FILE, gridEntryIdx);
		if (_currentGridSize < 34 || _currentGrid == nullptr) {
			warning("Failed to load LBA2 grid entry %i (cube %i)", gridEntryIdx, index);
			return false;
		}

		const uint8 myBll = _currentGrid[0];
		_currentMyGrm = _currentGrid[1];

		if (!_currentBlockLibrary.loadFromHQR(Resources::HQR_LBA_BKG_FILE, _bkgHeader.bllStart + myBll, false)) {
			warning("Failed to load LBA2 block library entry %i", _bkgHeader.bllStart + myBll);
			return false;
		}

		loadGridBricks();
		createGridMask();
		copyMapToCube();

		for (int32 n = 0; n < _engine->_scene->_sceneNumZones; ++n) {
			const ZoneStruct *zone = &_engine->_scene->_sceneZones[n];
			if (zone->type == ZoneType::kGrid && zone->infoData.generic.info2) {
				incrustGrm(zone);
			}
		}
		return true;
	}

	// load grids from file
	free(_currentGrid);
	_currentGrid = nullptr;
	_currentGridSize = HQR::getAllocEntry(&_currentGrid, Resources::HQR_LBA_GRI_FILE, index);
	if (_currentGridSize == 0) {
		warning("Failed to load grid index: %i", index);
		return false;
	}

	// load layouts from file
	if (!_currentBlockLibrary.loadFromHQR(Resources::HQR_LBA_BLL_FILE, index, _engine->isLBA1())) {
		warning("Failed to load block library index: %i", index);
		return false;
	}

	loadGridBricks();

	createGridMask();

	copyMapToCube();

	return true;
}

bool Grid::initCellingGrid(int32 index) { // IncrustGrm
	if (_engine->isLBA2()) {
		if (_indexGrm >= 0 && _indexGrm < _engine->_scene->_sceneNumZones) {
			const ZoneStruct *zone = &_engine->_scene->_sceneZones[_indexGrm];
			if (zone->type == ZoneType::kGrid && (zone->num == index || zone->infoData.generic.info0 == index)) {
				return incrustGrm(zone);
			}
		}
		for (int32 n = 0; n < _engine->_scene->_sceneNumZones; ++n) {
			const ZoneStruct *zone = &_engine->_scene->_sceneZones[n];
			if (zone->type == ZoneType::kGrid && (zone->num == index || zone->infoData.generic.info0 == index)) {
				return incrustGrm(zone);
			}
		}
		warning("Failed to find LBA2 GRM zone for index %i", index);
		return false;
	}

	uint8 *gridPtr = nullptr;

	// load grids from file
	const int realIndex = index + CELLING_GRIDS_START_INDEX;
	const int32 gridSize = HQR::getAllocEntry(&gridPtr, Resources::HQR_LBA_GRI_FILE, realIndex);
	if (gridSize == 0) {
		warning("Failed to load grid index %i", realIndex);
		return false;
	}

	createCellingGridMap(gridPtr, gridSize);
	free(gridPtr);
	_engine->_redraw->_firstTime = true;
	return true;
}

bool Grid::drawGraph(int32 index, int32 posX, int32 posY) { // AffGraph
	if (index < 0 || index >= (int32)_bufferBrick.size() || !_bufferBrick[index]) {
		return false;
	}
	return drawGraph(posX, posY, _bufferBrick[index], false);
}

bool Grid::drawGraph(int32 index, int32 posX, int32 posY, const uint8 *ptr) { // AffGraph
	ptr = ptr + READ_LE_INT32(ptr + index * 4);                               // GetGraph, GetMask
	return drawGraph(posX, posY, ptr, true);
}

bool Grid::drawSprite(int32 posX, int32 posY, const SpriteData &ptr, int spriteIndex) {
	const int32 left = posX + ptr.offsetX(spriteIndex);
	if (left >= _engine->_interface->_clip.right) {
		return false;
	}
	const int32 right = ptr.surface(spriteIndex).w + left;
	if (right < _engine->_interface->_clip.left) {
		return false;
	}
	const int32 top = posY + ptr.offsetY(spriteIndex);
	if (top >= _engine->_interface->_clip.bottom) {
		return false;
	}
	const int32 bottom = ptr.surface(spriteIndex).h + top;
	if (bottom < _engine->_interface->_clip.top) {
		return false;
	}

	const Common::Point pos(left, top);
	RendererInterface *renderer = _engine->_renderer->rasterizer();
	if (renderer->inScene())
		renderer->drawSprite(left, top, ptr.surface(spriteIndex));
	else
		_engine->_frontVideoBuffer.transBlitFrom(ptr.surface(spriteIndex), pos);
	return true;
}

bool Grid::drawGraph(int32 posX, int32 posY, const uint8 *pGraph, bool isSprite) {
	if (_engine->_debugState->_disableGridRendering) {
		return false;
	}
	const Common::Rect &clip = _engine->_interface->_clip;
	RendererInterface *renderer = _engine->_renderer->rasterizer();
	if (renderer->inScene()) {
		renderer->drawGraph(posX + pGraph[2], posY + pGraph[3], pGraph, clip);
		return true;
	}
	TwineScreen &frontVideoBuffer = _engine->_frontVideoBuffer;
	return TwinE::drawGraph(posX, posY, pGraph, isSprite, frontVideoBuffer, clip);
}

const uint8 *Grid::getBlockBufferGround(const IVec3 &pos, int32 &ground) {
	IVec3 &collision = _engine->_collision->_collision;
	if (_engine->isLBA2()) {
		collision.x = CLIP<int32>(pos.x / SIZE_BRICK_XZ, 0, SIZE_CUBE_X - 1);
		collision.y = CLIP<int32>(pos.y / SIZE_BRICK_Y, 0, SIZE_CUBE_Y - 1);
		collision.z = CLIP<int32>(pos.z / SIZE_BRICK_XZ, 0, SIZE_CUBE_Z - 1);
	} else {
		updateCollisionCoordinates(pos.x, pos.y, pos.z);
	}
	const uint8 *ptr = _bufCube + collision.y * 2 + collision.x * SIZE_CUBE_Y * 2 + collision.z * SIZE_CUBE_X * SIZE_CUBE_Y * 2;

	int32 collisionY = collision.y;
	while (collisionY) {
		if (_engine->isLBA2() ? *ptr != 0 : READ_LE_INT16(ptr) != 0) {
			break;
		}
		collisionY--;
		ptr -= sizeof(int16);
	}

	_engine->_collision->_collision.y = collisionY;
	ground = (int16)((collisionY + 1) * SIZE_BRICK_Y);

	return ptr;
}

const BlockDataEntry *Grid::getAdrBlock(int32 blockIdx, int32 brickIdx) const {
	const BlockData *blockPtr = getBlockLibrary(blockIdx);
	return &blockPtr->entries[brickIdx];
}

const BlockData *Grid::getBlockLibrary(int32 blockIdx) const {
	return _currentBlockLibrary.getLayout(blockIdx - 1);
}

void Grid::map2Screen(int32 x, int32 y, int32 z, int32 &posx, int32 &posy) const {
	const int32 yShim = _engine->isLBA2() ? 14 : SIZE_CUBE_Y;
	posx = (x - z) * 24 + _engine->width() / 2 - SIZE_CUBE_X / 2;
	posy = ((x + z) * 12) - (y * 15) + _engine->height() / 2 - yShim;
}

void Grid::drawBrickBlock(int32 blockIdx, int32 brickBlockIdx, int32 x, int32 y, int32 z) { // AffBrickBlock
	const BlockDataEntry *blockPtr = getAdrBlock(blockIdx, brickBlockIdx);
	const uint8 brickShape = blockPtr->brickShape;
	const uint8 brickSound = blockPtr->brickType;
	const uint16 numBrick = blockPtr->brickIdx;
	if (!numBrick) {
		return;
	}

	int32 brickPixelPosX = 0;
	int32 brickPixelPosY = 0;

	map2Screen(x - _startCube.x, y - _startCube.y, z - _startCube.z, brickPixelPosX, brickPixelPosY);

	if (brickPixelPosX < (_engine->isLBA2() ? -47 : -24)) {
		return;
	}
	if (brickPixelPosX >= _engine->width()) {
		return;
	}
	if (brickPixelPosY < -38) {
		return;
	}
	if (brickPixelPosY >= _engine->height()) {
		return;
	}

	// draw the background brick
	drawGraph(numBrick - 1, brickPixelPosX, brickPixelPosY);

	int32 col = (brickPixelPosX + 24) / 24;

	if (_nbBrickColon[col] >= MAX_BRICKS) {
		warning("GRID: brick buffer exceeded");
		return;
	}

	BrickEntry *pColonBrick = &_listBrickColon[col * MAX_BRICKS + _nbBrickColon[col]];

	pColonBrick->x = x;
	pColonBrick->y = y;
	pColonBrick->z = z;
	pColonBrick->posX = brickPixelPosX;
	pColonBrick->posY = brickPixelPosY;
	pColonBrick->index = numBrick - 1;
	pColonBrick->shape = brickShape;
	pColonBrick->sound = brickSound;

	_nbBrickColon[col]++;
}

void Grid::redrawGrid() { // AffGrille
	memset(_nbBrickColon, 0, _brickInfoBufferSize);
	if (_engine->_scene->isOutsideScene()) {
		_worldCube = IVec3();
		setExteriorView();
		if (_engine->_scene->_flagRenderGrid) {
			_exterior.drawTerrain(_engine);
		}
		return;
	}

	_worldCube.x = _startCube.x * SIZE_BRICK_XZ;
	_worldCube.y = _startCube.y * SIZE_BRICK_Y;
	_worldCube.z = _startCube.z * SIZE_BRICK_XZ;

	const IVec3 &projPos = _engine->_renderer->projectPoint(-_worldCube);
	_engine->_redraw->_projPosScreen.x = projPos.x;
	_engine->_redraw->_projPosScreen.y = projPos.y;

	if (!_engine->_scene->_flagRenderGrid) {
		return;
	}

	RendererInterface *renderer = _engine->_renderer->rasterizer();
	renderer->beginScene(_engine->_workVideoBuffer, true);
	if (!renderer->inScene())
		_engine->_screens->clearScreen();

	for (int32 z = 0; z < SIZE_CUBE_Z; z++) {
		for (int32 x = 0; x < SIZE_CUBE_X; x++) {
			for (int32 y = 0; y < SIZE_CUBE_Y; y++) {
				const BlockEntry entry = getBlockEntry(x, y, z);
				if (entry.blockIdx) {
					drawBrickBlock(entry.blockIdx, entry.brickBlockIdx, x, y, z);
				}
			}
		}
	}
	renderer->endGrid();
}

BlockEntry Grid::getBlockEntry(int32 xmap, int32 ymap, int32 zmap) const {
	const uint8 *pCube = _bufCube;
	const int32 size = 2; // sizeof(BlockEntry);
	pCube += xmap * SIZE_CUBE_Y * size;
	pCube += ymap * size;
	pCube += zmap * (SIZE_CUBE_X * SIZE_CUBE_Y * size);

	BlockEntry entry;
	entry.blockIdx = *pCube;
	entry.brickBlockIdx = *(pCube + 1);
	return entry;
}

int32 Grid::getBlockIndex(int32 x, int32 y, int32 z) const {
	x >>= 9;
	y >>= 8;
	z >>= 9;
	if (x < 0 || x >= SIZE_CUBE_X || z < 0 || z >= SIZE_CUBE_Z || y >= SIZE_CUBE_Y) {
		return 0;
	}
	return y < 0 ? 1 : getBlockEntry(x, y, z).blockIdx;
}

ShapeType Grid::worldColBrick(int32 x, int32 y, int32 z) {
	const IVec3 &collision = updateCollisionCoordinates(x, y, z);
	return getBrickShape(collision.x, collision.y, collision.z);
}

ShapeType Grid::getBrickShape(int32 x, int32 y, int32 z) const {

	if (x < 0 || x >= SIZE_CUBE_X || z < 0 || z >= SIZE_CUBE_Z) {
		return ShapeType::kNone;
	}

	if (y <= -1) {
		return ShapeType::kSolid;
	}

	if (y >= SIZE_CUBE_Y) {
		return ShapeType::kNone;
	}

	const BlockEntry entry = getBlockEntry(x, y, z);
	if (entry.blockIdx) {
		const BlockDataEntry *blockPtr = getAdrBlock(entry.blockIdx, entry.brickBlockIdx);
		return (ShapeType)blockPtr->brickShape;
	}
	return (ShapeType)entry.brickBlockIdx; // eventually transparent color
}

const IVec3 &Grid::updateCollisionCoordinates(int32 x, int32 y, int32 z) {
	const int offset = _engine->isLBA2() ? 0 : DEMI_BRICK_XZ;
	_engine->_collision->_collision.x = (x + offset) >> 9;
	_engine->_collision->_collision.y = _engine->isLBA2() && !_engine->isLBA2Demo1996() ? (int32)((uint32)y >> 8) : y >> 8;
	_engine->_collision->_collision.z = (z + offset) >> 9;
	return _engine->_collision->_collision;
}

bool Grid::shouldCheckWaterCol(int32 actorIdx) const {
	if (actorIdx == OWN_ACTOR_SCENE_INDEX) {
		ActorStruct *ptrobj = _engine->_scene->getActor(actorIdx);
		if (_engine->_actor->_heroBehaviour != HeroBehaviourType::kProtoPack
		 && ptrobj->_flags.bComputeCollisionWithFloor
		 && !ptrobj->_flags.bIsInvisible
		 && !ptrobj->_workFlags.bIsFalling
		 && ptrobj->_carryBy == -1) {
			return true;
		}
	}

	return false;
}

ShapeType Grid::worldColBrickFull(int32 x, int32 y, int32 z, int32 y2, int32 actorIdx) {
	const IVec3 &collision = updateCollisionCoordinates(x, y, z);

	if (collision.x < 0 || collision.x >= SIZE_CUBE_X || collision.z < 0 || collision.z >= SIZE_CUBE_Z) {
		return ShapeType::kNone;
	}

	if (collision.y <= -1) {
		return ShapeType::kSolid;
	}
	if (collision.y >= SIZE_CUBE_Y) {
		return ShapeType::kNone;
	}

	const bool checkWater = _engine->isLBA1() && shouldCheckWaterCol(actorIdx);
	uint8 *pCube = _bufCube;
	pCube += collision.x * SIZE_CUBE_Y * 2;
	pCube += collision.y * 2;
	pCube += collision.z * (SIZE_CUBE_X * SIZE_CUBE_Y * 2);

	uint8 block = *pCube;

	ShapeType brickShape;
	const uint8 tmpBrickIdx = *(pCube + 1);
	if (block) {
		const BlockDataEntry *blockPtr = getAdrBlock(block, tmpBrickIdx);
		if (checkWater && blockPtr->brickType == WATER_BRICK) {
			brickShape = ShapeType::kSolid; // full collision
		} else {
			brickShape = (ShapeType)blockPtr->brickShape;
		}
	} else {
		brickShape = (ShapeType)tmpBrickIdx; // maybe transparency
		if (checkWater) {
			uint8 *pCode = pCube;
			for (y = collision.y - 1; y >= 0; y--) {
				pCode -= 2;
				uint8 code = *pCode;
				if (code) {
					const BlockDataEntry *blockPtr = getAdrBlock(block, 0);
					if (blockPtr->brickType == WATER_BRICK) {
						// Special check mount funfrock
						if (_engine->_scene->_numCube != LBA1SceneId::Polar_Island_on_the_rocky_peak) {
							// full collision
							return ShapeType::kSolid;
						}
					}
					break; // stop parsing at first encountered brick
				}
			}
		}
	}

	int32 ymax = (y2 + (SIZE_BRICK_Y - 1)) / SIZE_BRICK_Y;
	// check full height
	for (y = collision.y; ymax > 0 && y < (SIZE_CUBE_Y - 1); --ymax, y++) {
		pCube += 2;
		if (READ_LE_INT16(pCube)) {
			return ShapeType::kSolid;
		}
	}

	return brickShape;
}

uint8 Grid::worldCodeBrick(int32 x, int32 y, int32 z) {
	if (_engine->isLBA2()) {
		if (_engine->_scene->isOutsideScene()) {
			return _exterior.terrainCode(x, y, z);
		}
		if (x < 0 || y < 0 || z < 0 ||
		    x >= SIZE_CUBE_X * SIZE_BRICK_XZ || y >= SIZE_CUBE_Y * SIZE_BRICK_Y || z >= SIZE_CUBE_Z * SIZE_BRICK_XZ) {
			return 0;
		}
		const BlockEntry entry = getBlockEntry(x / SIZE_BRICK_XZ, y / SIZE_BRICK_Y, z / SIZE_BRICK_XZ);
		return entry.blockIdx ? getAdrBlock(entry.blockIdx, 0)->brickType : 0;
	}
	uint8 code = 0xF0U;
	if (y > -1) {
		const IVec3 &collision = updateCollisionCoordinates(x, y, z);

		const BlockEntry entry = getBlockEntry(collision.x, collision.y, collision.z);
		if (entry.blockIdx) {
			const BlockDataEntry *blockPtr = getAdrBlock(entry.blockIdx, entry.brickBlockIdx);
			code = blockPtr->brickType;
		}
	}

	return code;
}

uint8 Grid::lba2FloorCode(const ActorStruct &actor, const IVec3 &position) {
	if (actor._workFlags.bDONT_PICK_CODE_JEU) {
		return actor._brickSound;
	}
	if (_engine->_scene->isOutsideScene()) {
		if (actor._carryBy != -1) {
			return actor._carryBy & CARRY_BY_DECORS ? _exterior.decorCode(actor._carryBy & ~CARRY_BY_DECORS) : 0;
		}
		if (actor._workFlags.bIsFalling || !actor._flags.bObjFallable) {
			return 0;
		}
	}
	return worldCodeBrick(position.x, position.y - 1, position.z);
}

void Grid::resetExteriorView() {
	_exteriorAngles.x = _wideExteriorView ? 530 : 300;
	_exteriorAngles.z = 0;
	_exteriorDistance = _wideExteriorView ? 17000 : 10500;
}

void Grid::aimExteriorCamera(const ActorStruct *actor, int32 betaOffset) {
	_addBetaCam = ClampAngle(betaOffset);
	const int32 beta = ClampAngle(actor->_beta + _addBetaCam);
	const IVec2 ahead = _engine->_renderer->rotate(0, 2500, beta);
	const IVec3 offset = actor->posObj() + IVec3(ahead.x, 0, ahead.y);
	const int32 angle = ClampAngle(LBAAngles::ANGLE_180 - beta);
	if (_exteriorAngles.y != angle || _exteriorOffset.x != offset.x || _exteriorOffset.y != offset.y || _exteriorOffset.z != offset.z) {
		_engine->_redraw->_firstTime = true;
	}
	_exteriorOffset = offset;
	_startCube = IVec3(offset.x / SIZE_BRICK_XZ, offset.y / SIZE_BRICK_Y, offset.z / SIZE_BRICK_XZ);
	_exteriorAngles.y = angle;
	_exteriorCameraForced = false;
}

void Grid::centerOnActor(const ActorStruct *actor, bool resetExteriorCamera, int32 betaOffset) {
	if (_engine->_scene->isOutsideScene()) {
		if (resetExteriorCamera) {
			resetExteriorView();
			aimExteriorCamera(actor, betaOffset);
		} else {
			// CameraCenter(0) repositions the camera without resetting its angles or distance.
			const IVec3 &pos = actor->posObj();
			_startCube = IVec3(pos.x / SIZE_BRICK_XZ, (pos.y + SIZE_BRICK_Y) / SIZE_BRICK_Y, pos.z / SIZE_BRICK_XZ);
			_exteriorOffset = IVec3(_startCube.x * SIZE_BRICK_XZ, _startCube.y * SIZE_BRICK_Y, _startCube.z * SIZE_BRICK_XZ);
			_exteriorCameraForced = false;
		}
		setExteriorView();
		_engine->_redraw->_firstTime = true;
		return;
	}
	_startCube.x = (actor->_posObj.x + SIZE_BRICK_Y) / SIZE_BRICK_XZ;
	_startCube.y = (actor->_posObj.y + SIZE_BRICK_Y) / SIZE_BRICK_Y;
	_startCube.z = (actor->_posObj.z + SIZE_BRICK_Y) / SIZE_BRICK_XZ;
	_engine->_redraw->_firstTime = true;
}

void Grid::setExteriorView() {
	_engine->_renderer->setProjection(_engine->width() / 2, _engine->height() / 2, 0, 600, 600, Exterior::nearClip(_engine->height()));
	_engine->_renderer->setFollowCamera(_exteriorOffset.x, _exteriorOffset.y, _exteriorOffset.z,
		_exteriorAngles.x, _exteriorAngles.y, _exteriorAngles.z, _exteriorDistance);
	_engine->_renderer->setLightVector(_engine->_scene->_alphaLight, _engine->_scene->_betaLight, LBAAngles::ANGLE_0);
}

void Grid::updateExteriorCamera(const ActorStruct *actor) {
	Input &input = *_engine->_input;
	const bool turn = input.toggleActionIfActive(TwinEActionType::CameraTurn);
	if (!_engine->_cfgfile.FollowCamera) {
		const bool wide = input.toggleActionIfActive(TwinEActionType::CameraUp);
		const bool close = input.toggleActionIfActive(TwinEActionType::CameraDown);
		const int32 pan = input.toggleActionIfActive(TwinEActionType::CameraRight) - input.toggleActionIfActive(TwinEActionType::CameraLeft);
		if (turn || pan || (wide && !_wideExteriorView) || (close && _wideExteriorView)) {
			if (wide || close)
				_wideExteriorView = wide;
			resetExteriorView();
			aimExteriorCamera(actor, _addBetaCam + (turn + pan) * LBAAngles::ANGLE_90);
			_engine->_redraw->_firstTime = true;
		}
		return;
	}

	if (_exteriorCameraForced) {
		resetExteriorView();
		_engine->_redraw->_firstTime = true;
	}
	const Common::Point drag = input.cameraDrag();
	const int32 pan = input.isActionActive(TwinEActionType::CameraRight) - input.isActionActive(TwinEActionType::CameraLeft);
	const int32 tilt = input.isActionActive(TwinEActionType::CameraUp) - input.isActionActive(TwinEActionType::CameraDown);
	const int32 zoom = input.isActionActive(TwinEActionType::CameraZoomOut) - input.isActionActive(TwinEActionType::CameraZoomIn);
	const int32 alpha = CLIP(_exteriorAngles.x + tilt * 5 + drag.y, 150, 600);
	const int32 distance = CLIP(_exteriorDistance + zoom * 200, 7000, 20000);
	if (alpha != _exteriorAngles.x || distance != _exteriorDistance) {
		_exteriorAngles.x = alpha;
		_exteriorDistance = distance;
		_engine->_redraw->_firstTime = true;
	}
	aimExteriorCamera(actor, _addBetaCam + (turn ? LBAAngles::ANGLE_90 : 0) + pan * 30 - drag.x);
}

void Grid::centerScreenOnActor() {
	if (_engine->_cameraZone) {
		return;
	}
	if (_engine->_debugState->_useFreeCamera) {
		return;
	}

	ActorStruct *actor = _engine->_scene->getActor(_engine->_scene->_numObjFollow);
	if (_engine->_scene->isOutsideScene()) {
		if (!_engine->_scene->_cinemaMode) {
			updateExteriorCamera(actor);
		}
		if (_engine->_redraw->_firstTime) {
			return;
		}
		const IVec3 projected = _engine->_renderer->projectScenePoint(actor->posObj());
		const int cinema = _engine->_scene->_cinemaHeight;
		if (!projected.z || projected.x < 80 || projected.x > _engine->width() - 101 ||
		    projected.y < 80 + cinema || projected.y > _engine->height() - 51 - cinema) {
			const IVec2 ahead = _engine->_renderer->rotate(0, 2500, actor->_beta);
			_startCube.x = MIN<int32>((actor->_posObj.x + ahead.x) / SIZE_BRICK_XZ, SIZE_CUBE_X - 1);
			_startCube.y = actor->_posObj.y / SIZE_BRICK_Y;
			_startCube.z = MIN<int32>((actor->_posObj.z + ahead.y) / SIZE_BRICK_XZ, SIZE_CUBE_Z - 1);
			_exteriorOffset = IVec3(_startCube.x * SIZE_BRICK_XZ, _startCube.y * SIZE_BRICK_Y, _startCube.z * SIZE_BRICK_XZ);
			if (_exteriorCameraForced) {
				_exteriorCameraForced = false;
				resetExteriorView();
			}
			_engine->_redraw->_firstTime = true;
		}
		return;
	}
	const IVec3 projPos = _engine->_renderer->projectPoint(actor->_posObj.x - (_startCube.x * SIZE_BRICK_XZ),
	                                   actor->_posObj.y - (_startCube.y * SIZE_BRICK_Y),
	                                   actor->_posObj.z - (_startCube.z * SIZE_BRICK_XZ));
	// TODO: these border values should get scaled for higher resolutions
	if (projPos.x < 80 || projPos.x >= _engine->width() - 60 || projPos.y < 80 || projPos.y >= _engine->height() - 50) {
		_startCube.x = ((actor->_posObj.x + SIZE_BRICK_Y) / SIZE_BRICK_XZ) + (((actor->_posObj.x + SIZE_BRICK_Y) / SIZE_BRICK_XZ) - _startCube.x) / 2;
		_startCube.y = actor->_posObj.y / SIZE_BRICK_Y;
		_startCube.z = ((actor->_posObj.z + SIZE_BRICK_Y) / SIZE_BRICK_XZ) + (((actor->_posObj.z + SIZE_BRICK_Y) / SIZE_BRICK_XZ) - _startCube.z) / 2;

		if (_startCube.x >= SIZE_CUBE_X) {
			_startCube.x = SIZE_CUBE_X - 1;
		}

		if (_startCube.z >= SIZE_CUBE_Z) {
			_startCube.z = SIZE_CUBE_Z - 1;
		}

		_engine->_redraw->_firstTime = true;
	}
}

} // namespace TwinE
