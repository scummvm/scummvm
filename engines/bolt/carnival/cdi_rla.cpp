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
#include "common/textconsole.h"

#include "bolt/bolt.h"
#include "bolt/carnival/cdi_display.h"

namespace Bolt {

int32 BoltEngine::initRla(const Common::String &name, uint16 id, int32 record, int16 numStreams, const uint32 *labels, const uint16 *words, int16 mode) {
	DsBuffer *palettes = _rlaBuffers;
	DsBuffer *pictures = _rlaBuffers + 2;
	byte *viewPortA;
	byte *viewPortB;
	byte *pagePic;
	byte *rtrh;
	byte *freeA;
	byte *freeB;
	uint32 sizeA;
	uint32 sizeB;
	int32 fgSize;
	int32 streamSizes[5];
	int16 headerSize;
	int16 mapSize;
	int16 index;
	int16 stream;

	_rlaMode = mode;

	if (numStreams == 0) {
		_rlaHasStreams = 0;
	} else {
		_rlaHasStreams = 1;
		_rlaHeldCount = 0;
		_rlaShown = 0;
	}

	if (mode < 0 || mode > 4) {
		warning("BoltEngine::initRla(): The mode %d is not valid", mode);
		return -1;
	}

	if (numStreams < 0 || numStreams > 4) {
		warning("BoltEngine::initRla(): The number of streams %d is out of range", numStreams);
		return -1;
	}

	viewPortA = getResolvedPtr(_vPort, 0);
	viewPortB = getResolvedPtr(_vPort, 4);

	pagePic = getResolvedPtr(viewPortA, CDI_VIEWPORT_PAGE_PICS + 4 * READ_BE_UINT16(viewPortA + CDI_VIEWPORT_PAGE));
	freeA = getResolvedPtr(pagePic, 0x12);
	sizeA = (uint32)READ_UINT16(pagePic + 0x0A) * READ_UINT16(pagePic + 0x0C);

	pagePic = getResolvedPtr(viewPortB, CDI_VIEWPORT_PAGE_PICS + 4 * READ_BE_UINT16(viewPortB + CDI_VIEWPORT_PAGE));
	freeB = getResolvedPtr(pagePic, 0x12);
	sizeB = (uint32)READ_UINT16(pagePic + 0x0A) * READ_UINT16(pagePic + 0x0C);

	if (dsOpen(&_rlaFile, name, id, freeA, (int16)(sizeA >> 11)) == -1) {
		warning("BoltEngine::initRla(): Cannot open the disc file");
		return -1;
	}

	headerSize = (int16)READ_BE_UINT16(_rlaFile.header + 6);
	freeA += headerSize;
	sizeA -= (uint32)(int32)headerSize;

	if (record == 0) {
		for (index = 0; index < (int16)READ_BE_UINT16(_rlaFile.header + 0x0A); index++) {
			if (dsLoadRtrMap(&_rlaFile, ((int32)id << 16) + index, freeA, (int16)(sizeA >> 11)) == -1) {
				warning("BoltEngine::initRla(): Cannot load the record map %d", index);
				dsClose(&_rlaFile);
				return -1;
			}

			rtrh = _rlaFile.header + READ_BE_UINT32(_rlaFile.header + 0x0C) + 20 * index;
			mapSize = (int16)READ_BE_UINT16(rtrh + 0x0C);
			freeA += mapSize;
			sizeA -= (uint32)(int32)mapSize;
		}
	} else {
		if (dsLoadRtrMap(&_rlaFile, record, freeA, (int16)(sizeA >> 11)) == -1) {
			warning("BoltEngine::initRla(): Cannot load the record map 0x%X", record);
			dsClose(&_rlaFile);
			return -1;
		}

		rtrh = _rlaFile.header + READ_BE_UINT32(_rlaFile.header + 0x0C) + 20 * (uint16)record;
		mapSize = (int16)READ_BE_UINT16(rtrh + 0x0C);
		freeA += mapSize;
		sizeA -= (uint32)(int32)mapSize;
	}

	if (mode != 3) {
		dsBufferInit(&palettes[0], &palettes[1], freeA, 0x800, clutNextCb, 1);
		freeA += 0x800;
		sizeA -= 0x800;

		dsBufferInit(&palettes[1], &palettes[1], freeA, 0x800, clutNextCb, 0);
		freeA += 0x800;
		sizeA -= 0x800;
	} else {
		dsBufferInit(&palettes[0], &palettes[1], freeA, 0x800, clutNextCb, 0);
		dsBufferInit(&palettes[1], &palettes[0], freeB, 0x800, clutNextCb, 1);
	}

	if (mode == 3) {
		fgSize = 0xF51C;

		_rlaDemoRam[0] = (byte *)_xp->tryAllocMem(fgSize);
		if (_rlaDemoRam[0] == nullptr) {
			warning("BoltEngine::initRla(): Not enough memory for the first demo picture");
			dsClose(&_rlaFile);
			return -1;
		}

		_compositor->registerBuffer(_rlaDemoRam[0], fgSize);
		dsBufferInit(&pictures[0], &pictures[1], _rlaDemoRam[0], fgSize, demoRlNextCb, 0);

		_rlaDemoRam[1] = (byte *)_xp->tryAllocMem(fgSize);
		if (_rlaDemoRam[1] == nullptr) {
			warning("BoltEngine::initRla(): Not enough memory for the second demo picture");
			dsClose(&_rlaFile);
			return -1;
		}

		_compositor->registerBuffer(_rlaDemoRam[1], fgSize);
		dsBufferInit(&pictures[1], &pictures[0], _rlaDemoRam[1], fgSize, demoRlNextCb, 1);
	} else {
		for (stream = 1; stream <= numStreams; stream++) {
			streamSizes[stream] = dsBufferSize(&_rlaFile, labels[stream - 1], 1, 0, nullptr);
			if (streamSizes[stream] == -1) {
				warning("BoltEngine::initRla(): Cannot read the size of the picture %d", stream);
				dsClose(&_rlaFile);
				return -1;
			}

			if ((stream == 1 && mode == 1) || (stream == 2 && mode == 4)) {
				_rlaHeldRam = (byte *)_xp->tryAllocMem(streamSizes[stream]);
				if (_rlaHeldRam == nullptr) {
					warning("BoltEngine::initRla(): Not enough memory for the held picture");
					dsClose(&_rlaFile);
					return -1;
				}

				_compositor->registerBuffer(_rlaHeldRam, streamSizes[stream]);
				dsBufferInit(&pictures[stream - 1], &pictures[stream], _rlaHeldRam, streamSizes[stream], rlNextCb, words[stream - 1]);
			} else {
				if (sizeB / CDI_SECTOR_PAYLOAD_SIZE < (uint32)(streamSizes[stream] / CDI_SECTOR_PAYLOAD_SIZE)) {
					warning("BoltEngine::initRla(): Not enough memory for the background");
					dsClose(&_rlaFile);
					return -1;
				}

				dsBufferInit(&pictures[stream - 1], &pictures[stream], freeB, streamSizes[stream], rlNextCb, words[stream - 1]);
				freeB += streamSizes[stream];
				sizeB -= (uint32)streamSizes[stream];
			}
		}

		fgSize = (int32)(((sizeA / 3) / CDI_SECTOR_PAYLOAD_SIZE) * CDI_SECTOR_PAYLOAD_SIZE);
		if (fgSize <= 0)
			warning("BoltEngine::initRla(): Not enough memory for the foreground");

		dsBufferInit(&pictures[numStreams], &pictures[numStreams + 1], freeA, fgSize, rlNextCb, 0);
		dsBufferInit(&pictures[numStreams + 1], &pictures[numStreams + 2], freeA + fgSize, fgSize, rlNextCb, 0);
		dsBufferInit(&pictures[numStreams + 2], &pictures[numStreams], freeA + 2 * fgSize, fgSize, rlNextCb, 0);
	}

	dsBufferSetInit(&_rlaBufferSet, &pictures[0], nullptr, &palettes[0]);

	_dsEorFunction = rlDoneCb;
	_dsAbortFunction = rlDoneCb;
	_dsErrorFunction = rlDoneCb;
	_dsFlags |= 0x100;

	return 0;
}

int16 BoltEngine::doRla(uint32 startLabel, ControllerRecord *record) {
	byte firstHeader[0x18];
	byte secondHeader[0x18];
	byte *viewPortA;
	byte *viewPortB;
	byte *pageA;
	byte *pageB;
	DsBuffer *source;
	byte buttonA;
	byte buttonB;
	bool allowed;
	bool secondBuilt = false;
	uint16 index;

	if (_rlaFile.tag != kDsFileTag) {
		_rlaAborted = 1;
		return _rlaAborted;
	}

	viewPortA = getResolvedPtr(_vPort, 0);
	viewPortB = getResolvedPtr(_vPort, 4);

	WRITE_BE_UINT16(viewPortA, READ_BE_UINT16(viewPortA) & 0xFFFE);
	WRITE_BE_UINT16(viewPortB, READ_BE_UINT16(viewPortB) & 0xFFFE);

	_haveDiscError = 0;
	_rlaHeldShown = 0;
	_rlaFirstShown = 0;
	_rlaAborted = 0;
	_rlaPaletteA = nullptr;
	_rlaPaletteB = nullptr;

	for (index = 0; index < (uint16)ARRAYSIZE(_rlaPictures); index++)
		_rlaPictures[index] = nullptr;

	_rlaPictureCount = 0;

	if (dsSeek(&_rlaFile, 1, &startLabel) == -1) {
		warning("BoltEngine::doRla(): Cannot seek to the start label");
		dsClose(&_rlaFile);
		return _rlaAborted;
	}

	if (dsPlay(&_rlaBufferSet, 1) == -1) {
		warning("BoltEngine::doRla(): Cannot play the disc stream");
		dsClose(&_rlaFile);
		return _rlaAborted;
	}

	_rlaFrames = 0;

	do {
		if (record == nullptr) {
			readController(8, &_rlaController);
			buttonA = _rlaController.buttonA;
			buttonB = _rlaController.buttonB;
		} else {
			buttonA = record->buttonA;
			buttonB = record->buttonB;
		}

		if (((buttonA & 1) || (buttonB & 1)) && _rlaAborted == 0) {
			allowed = true;

			if (_rlaMode == 1 && _rlaFirstShown == 0)
				allowed = false;

			if (_rlaMode == 2 && _rlaFirstShown == 0)
				allowed = false;

			if (_rlaMode == 3 && _rlaFirstShown == 0)
				allowed = false;

			if (_rlaMode == 4 && _rlaHeldCount <= 2)
				allowed = false;

			if (allowed) {
				dsAbort();
				_rlaAborted = 1;
			}
		}

		if (_haveDiscError != 0) {
			_haveDiscError = 0;
			dsAbort();
			_rlaAborted = 1;
		}

		pumpSignals();
	} while (_rlaFrames >= 0 && !shouldQuit());

	if (_rlaFirstShown != 0) {
		WRITE_UINT16(firstHeader, 0x0104);
		firstHeader[2] = 0xFF;
		firstHeader[3] = 0xFF;
		firstHeader[4] = 0;
		firstHeader[5] = 8;
		WRITE_UINT16(firstHeader + 6, 0);
		WRITE_UINT16(firstHeader + 8, 0);
		WRITE_UINT16(firstHeader + 0x0A, 0x180);
		WRITE_UINT16(firstHeader + 0x0C, 0xF0);
		WRITE_UINT32(firstHeader + 0x0E, 0);
		WRITE_UINT16(firstHeader + 0x16, 0);

		if (_rlaMode == 2) {
			if (_rlaAborted != 0)
				source = _rlaPictures[2];
			else
				source = _rlaPictures[3];
		} else if (_rlaMode == 4 && _rlaAborted != 0) {
			source = _rlaPictures[3];
		} else {
			source = _rlaPictures[0];
		}

		if (source == nullptr) {
			warning("BoltEngine::doRla(): The final picture was not received");
			setResolvedPtr(firstHeader, 0x12, nullptr);
		} else {
			setResolvedPtr(firstHeader, 0x12, source->address);
		}

		pageA = getResolvedPtr(viewPortA, CDI_VIEWPORT_PAGE_PICS + 4 * READ_BE_UINT16(viewPortA + CDI_VIEWPORT_SHOWN_PAGE));

		if (_rlaMode == 1 && _rlaAborted != 0) {
			fillPic(pageA, 0);

			_compositor->dcWrli(_vPath, _visibleLctA, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(getResolvedPtr(pageA, 0x12)));
			_compositor->dcWrli(_vPath, _visibleLctA, 0, 3, CDI_DC_NOP);
		} else if (_rlaMode != 3) {
			drawPic(firstHeader, pageA, 0, 0);

			_compositor->dcWrli(_vPath, _visibleLctA, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(getResolvedPtr(pageA, 0x12)));
			_compositor->dcWrli(_vPath, _visibleLctA, 0, 3, CDI_DC_NOP);
		}
	}

	if (_rlaMode == 1) {
		if (_rlaHasStreams != 0) {
			_compositor->dcWrli(_vPath, _visibleLctA, 0, 1, CDI_DC_IMAGE_CODING_CLUT7_DYUV);

			if (_rlaPictures[1] == nullptr)
				warning("BoltEngine::doRla(): The held picture was not received");
			else
				_compositor->dcWrli(_vPath, _visibleLctB, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(_rlaPictures[1]->address));

			setICF(0, 0x3F);
		}
	} else if ((_rlaHasStreams != 0 && _rlaHeldShown != 0) || _rlaMode == 2) {
		secondBuilt = true;

		WRITE_UINT16(secondHeader, 0x0104);
		secondHeader[2] = 0xFF;
		secondHeader[3] = 0xFF;
		secondHeader[4] = 0;
		secondHeader[5] = 8;
		WRITE_UINT16(secondHeader + 6, 0);
		WRITE_UINT16(secondHeader + 8, 0);
		WRITE_UINT16(secondHeader + 0x0A, 0x180);
		WRITE_UINT16(secondHeader + 0x0C, 0xF0);
		WRITE_UINT32(secondHeader + 0x0E, 0);
		WRITE_UINT16(secondHeader + 0x16, 0);

		if (_rlaMode == 2) {
			if (_rlaShown == 0) {
				_compositor->dcWrli(_vPath, _visibleLctA, 0, 1, CDI_DC_IMAGE_CODING_CLUT7);
				_compositor->dcWrli(_vPath, _visibleLctB, 0, 3, CDI_DC_DISPLAY_PARAMS_RUN_LENGTH);

				if (_rlaPaletteB == nullptr) {
					warning("BoltEngine::doRla(): The second palette was not received");
				} else {
					_compositor->dcWrfct(_vPath, _fctA, 0x96, 0x82, _rlaPaletteB->address + 0x400);
					memcpy(_cdiColors + 0x208, _rlaPaletteB->address + 0x400, 0x208);
					_colorChange = 1;
				}
			}

			if (_rlaPictures[2] == nullptr) {
				warning("BoltEngine::doRla(): The second held picture was not received");
				setResolvedPtr(secondHeader, 0x12, nullptr);
			} else {
				setResolvedPtr(secondHeader, 0x12, _rlaPictures[2]->address);
			}

			pageB = getResolvedPtr(viewPortB, CDI_VIEWPORT_PAGE_PICS + 4 * READ_BE_UINT16(viewPortB + CDI_VIEWPORT_SHOWN_PAGE));
			drawPic(secondHeader, pageB, 0, 0);

			_compositor->dcWrli(_vPath, _visibleLctB, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(getResolvedPtr(pageB, 0x12)));
			_compositor->dcWrli(_vPath, _visibleLctB, 0, 3, CDI_DC_NOP);

			setPlaneTransparency(0, 1, 1);
			setICF(0x3F, 0x3F);
		} else if (_rlaMode == 3) {
			if (_rlaShown >= 4 || _rlaPictures[_rlaShown] == nullptr) {
				warning("BoltEngine::doRla(): The picture %u was not received", _rlaShown);
				setResolvedPtr(secondHeader, 0x12, nullptr);
			} else {
				setResolvedPtr(secondHeader, 0x12, _rlaPictures[_rlaShown]->address);
			}
		} else if (_rlaMode != 4) {
			if (_rlaShown >= 4 || _rlaPictures[_rlaShown] == nullptr) {
				warning("BoltEngine::doRla(): The picture %u was not received", _rlaShown);
				setResolvedPtr(secondHeader, 0x12, nullptr);
			} else {
				setResolvedPtr(secondHeader, 0x12, _rlaPictures[_rlaShown]->address);
			}

			pageB = getResolvedPtr(viewPortB, CDI_VIEWPORT_PAGE_PICS + 4 * READ_BE_UINT16(viewPortB + CDI_VIEWPORT_SHOWN_PAGE));
			drawPic(secondHeader, pageB, 0, 0);

			_compositor->dcWrli(_vPath, _visibleLctB, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(getResolvedPtr(pageB, 0x12)));
			_compositor->dcWrli(_vPath, _visibleLctB, 0, 3, CDI_DC_NOP);
		}
	}

	if (_rlaMode == 3) {
		pageA = getResolvedPtr(viewPortA, CDI_VIEWPORT_PAGE_PICS + 4 * READ_BE_UINT16(viewPortA + CDI_VIEWPORT_SHOWN_PAGE));
		pageB = getResolvedPtr(viewPortB, CDI_VIEWPORT_PAGE_PICS + 4 * READ_BE_UINT16(viewPortB + CDI_VIEWPORT_SHOWN_PAGE));

		if (_rlaDemoPhase != 0) {
			drawPic(firstHeader, pageB, 0, 0);
			drawPic(pageB, pageA, 0, 0);
		} else {
			setPackedColor(0, 0xFF00);

			for (index = 1; index <= 0x7F; index++)
				setPackedColor(index, getPackedColor((uint16)(index + 0x80)));

			changeColorsImm();

			if (secondBuilt)
				drawPic(secondHeader, pageA, 0, 0);
			else
				warning("BoltEngine::doRla(): The second demo picture was not received");

			setICF(0x3F, 0);
		}

		_compositor->dcWrli(_vPath, _visibleLctA, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(getResolvedPtr(pageA, 0x12)));
		_compositor->dcWrli(_vPath, _visibleLctA, 0, 3, CDI_DC_NOP);

		_compositor->dcWrli(_vPath, _visibleLctB, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(getResolvedPtr(pageB, 0x12)));
		_compositor->dcWrli(_vPath, _visibleLctB, 0, 3, CDI_DC_NOP);
	}

	WRITE_BE_UINT16(viewPortA, READ_BE_UINT16(viewPortA) | 1);
	WRITE_UINT32(viewPortA + CDI_VIEWPORT_PAGE_PIC, READ_UINT32(viewPortA + CDI_VIEWPORT_PAGE_PICS + READ_BE_UINT16(viewPortA + CDI_VIEWPORT_PAGE) * 4));

	WRITE_BE_UINT16(viewPortB, READ_BE_UINT16(viewPortB) | 1);
	WRITE_UINT32(viewPortB + CDI_VIEWPORT_PAGE_PIC, READ_UINT32(viewPortB + CDI_VIEWPORT_PAGE_PICS + READ_BE_UINT16(viewPortB + CDI_VIEWPORT_PAGE) * 4));

	return _rlaAborted;
}

void BoltEngine::termRla() {
	if (_rlaMode != 1) {
		if (_rlaHeldRam != nullptr) {
			_compositor->unregisterBuffer(_rlaHeldRam);
			_xp->freeMem(_rlaHeldRam);
			_rlaHeldRam = nullptr;
		}

		if (_rlaDemoRam[0] != nullptr) {
			_compositor->unregisterBuffer(_rlaDemoRam[0]);
			_xp->freeMem(_rlaDemoRam[0]);
			_rlaDemoRam[0] = nullptr;
		}

		if (_rlaDemoRam[1] != nullptr) {
			_compositor->unregisterBuffer(_rlaDemoRam[1]);
			_xp->freeMem(_rlaDemoRam[1]);
			_rlaDemoRam[1] = nullptr;
		}
	}

	_dsEorFunction = nullptr;
	_dsAbortFunction = nullptr;
	_dsErrorFunction = nullptr;
	_dsFlags &= ~0x100u;

	dsClose(&_rlaFile);
}

void BoltEngine::demoRlNext(uint32 code, DsBuffer *buffer) {
	bool pressed;
	int16 step;

	if (_rlaFrames < 0)
		return;

	_rlaPictureCount++;
	_rlaFrames++;

	if (buffer->argument == 0) {
		_rlaDemoPhase = 1;
		stopCycle();

		if (_rlaPictureCount == 1) {
			setPlaneTransparency(1, 1, 1);
			setICF(0, 0x3F);
			_compositor->dcWrli(_vPath, _visibleLctA, 0, 3, CDI_DC_DISPLAY_PARAMS_RUN_LENGTH);
		}

		_rlaPictures[0] = buffer;
		waitFrame(-1);

		_compositor->dcWrli(_vPath, _visibleLctA, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(_rlaPictures[0]->address));

		if (_rlaPaletteA == nullptr) {
			warning("BoltEngine::demoRlNext(): The first palette was not received");
		} else {
			_compositor->dcWrfct(_vPath, _fctA, 0x14, 0x82, _rlaPaletteA->address + 0x400);
			memcpy(_cdiColors, _rlaPaletteA->address + 0x400, 0x208);
			_colorChange = 1;
		}

		pressed = false;

		for (step = 0; step <= 0x3F; step = (int16)(step + 6)) {
			setICF(step, 0x3F - step);
			waitFrame(1);
			readController(8, &_rlaController);

			if ((_rlaController.buttonA & 1) || (_rlaController.buttonB & 1))
				pressed = true;
		}

		if (pressed) {
			dsAbort();
			_rlaAborted = 1;
		} else {
			setICF(0x3F, 0);
		}

		_rlaFirstShown = 1;
	} else {
		_rlaDemoPhase = 0;
		stopCycle();

		if (_rlaPictureCount == 2)
			_compositor->dcWrli(_vPath, _visibleLctB, 0, 3, CDI_DC_DISPLAY_PARAMS_RUN_LENGTH);

		_rlaShown = 1;
		_rlaPictures[1] = buffer;
		waitFrame(-1);

		_compositor->dcWrli(_vPath, _visibleLctB, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(_rlaPictures[_rlaShown]->address));

		if (_rlaPaletteB == nullptr) {
			warning("BoltEngine::demoRlNext(): The second palette was not received");
		} else {
			_compositor->dcWrfct(_vPath, _fctA, 0x96, 0x82, _rlaPaletteB->address + 0x400);
			memcpy(_cdiColors + 0x208, _rlaPaletteB->address + 0x400, 0x208);
			_colorChange = 1;
		}

		pressed = false;

		for (step = 0; step <= 0x3F; step = (int16)(step + 6)) {
			setICF(0x3F - step, step);
			waitFrame(1);
			readController(8, &_rlaController);

			if ((_rlaController.buttonA & 1) || (_rlaController.buttonB & 1))
				pressed = true;
		}

		if (pressed) {
			dsAbort();
			_rlaAborted = 1;
		} else {
			setICF(0, 0x3F);
		}

		_rlaHasStreams = 1;
		_rlaHeldShown = 1;
	}
}

void BoltEngine::rlNext(uint32 code, DsBuffer *buffer) {
	DsBuffer *held;
	int16 step;

	if (_rlaFrames < 0)
		return;

	if (buffer->argument != 0) {
		if (1 + _rlaHeldCount < 4)
			_rlaPictures[1 + _rlaHeldCount] = buffer;
		else
			warning("BoltEngine::rlNext(): Too many held pictures");

		_rlaHeldCount++;
		return;
	}

	if (_rlaFirstShown == 0)
		_compositor->dcWrli(_vPath, _visibleLctA, 0, 3, CDI_DC_DISPLAY_PARAMS_RUN_LENGTH);

	if (_rlaPaletteA != nullptr) {
		_compositor->dcWrfct(_vPath, _fctA, 0x14, 0x82, _rlaPaletteA->address + 0x400);
		memcpy(_cdiColors, _rlaPaletteA->address + 0x400, 0x208);
		_colorChange = 1;
		_rlaPaletteA = nullptr;
	}

	_rlaPictures[0] = buffer;
	_compositor->dcWrli(_vPath, _visibleLctA, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(buffer->address));

	if (_rlaMode == 2) {
		setICF(0x3F, 0x3F);
		setPlaneTransparency(0, 1, 1);
	}

	_rlaFirstShown = 1;
	_rlaFrames++;

	if (_rlaShown >= 3)
		return;

	held = _rlaPictures[1 + _rlaShown];
	if (held == nullptr)
		return;

	if ((uint32)_rlaFrames != held->argument)
		return;

	if (_rlaShown == 0) {
		if (_rlaMode == 1) {
			setICF(0x3F, 0);
			waitFrame(1);
			setPlaneTransparency(1, 1, 1);
			_compositor->dcWrli(_vPath, _visibleLctA, 0, 1, CDI_DC_IMAGE_CODING_CLUT7_DYUV);
			_compositor->dcWrli(_vPath, _visibleLctB, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(_rlaPictures[1 + _rlaShown]->address));

			for (step = 0; step <= 0x3F; step++) {
				setICF(0x3F - step, step);
				waitFrame(1);
				readController(8, &_rlaController);

				if ((_rlaController.buttonA & 1) || (_rlaController.buttonB & 1)) {
					dsAbort();
					_rlaAborted = 1;
					break;
				}
			}

			if (_rlaAborted == 0)
				setICF(0, 0x3F);
		} else {
			_compositor->dcWrli(_vPath, _visibleLctB, 0, 3, CDI_DC_DISPLAY_PARAMS_RUN_LENGTH);
		}

		_rlaHeldShown = 1;
	}

	if (_rlaShown == 1 && _rlaMode == 4) {
		_compositor->dcWrli(_vPath, _visibleLctA, 0, 1, CDI_DC_IMAGE_CODING_CLUT7_DYUV);
		_compositor->dcWrli(_vPath, _visibleLctB, 0, 3, CDI_DC_NOP);
	} else {
		if (_rlaPaletteB != nullptr) {
			if (_rlaShown == 0 && _rlaMode == 2) {
				_compositor->dcWrli(_vPath, _visibleLctA, 0, 1, CDI_DC_IMAGE_CODING_CLUT7);
				_compositor->dcWrli(_vPath, _visibleLctB, 0, 3, CDI_DC_DISPLAY_PARAMS_RUN_LENGTH);
			}

			_compositor->dcWrfct(_vPath, _fctA, 0x96, 0x82, _rlaPaletteB->address + 0x400);
			memcpy(_cdiColors + 0x208, _rlaPaletteB->address + 0x400, 0x208);
			_colorChange = 1;
		}

		_rlaPaletteB = nullptr;
	}

	_compositor->dcWrli(_vPath, _visibleLctB, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(_rlaPictures[1 + _rlaShown]->address));
	_rlaShown++;
}

void BoltEngine::rlDone(uint32 code, uint32 value) {
	_rlaFrames = -1;
}

void BoltEngine::clutNext(uint32 code, DsBuffer *buffer) {
	byte *source;
	byte *destination;
	byte red;
	byte green;
	byte blue;
	int16 bank;
	int16 bankOffset;
	int16 index;
	bool toB;

	if (_rlaMode == 1)
		toB = false;
	else if (_rlaMode == 3)
		toB = (buffer->argument != 0);
	else
		toB = (buffer->argument != 0 && _rlaHasStreams != 0);

	if (toB) {
		_rlaPaletteB = buffer;
		bank = 2;
	} else {
		_rlaPaletteA = buffer;
		bank = 0;
	}

	source = buffer->address;
	source[0] = 0;
	source[1] = 0xFF;
	source[2] = 0;

	destination = buffer->address + 0x400;

	for (bankOffset = 0; bankOffset <= 1; bankOffset++) {
		WRITE_BE_UINT32(destination, CDI_DC_CLUT_BANK | (uint32)((bank + bankOffset) & 3));
		destination += 4;

		for (index = 0; index <= 0x3F; index++) {
			red = *source++;
			green = *source++;
			blue = *source++;

			WRITE_BE_UINT32(destination, CDI_DC_CLUT_COLOR | ((uint32)(index & 0x3F) << 24) | ((uint32)red << 16) | ((uint32)green << 8) | blue);
			destination += 4;
		}
	}
}

void BoltEngine::demoRlNextCb(uint32 code, DsBuffer *buffer) {
	((BoltEngine *)g_engine)->demoRlNext(code, buffer);
}

void BoltEngine::rlNextCb(uint32 code, DsBuffer *buffer) {
	((BoltEngine *)g_engine)->rlNext(code, buffer);
}

void BoltEngine::rlDoneCb(uint32 code, uint32 value) {
	((BoltEngine *)g_engine)->rlDone(code, value);
}

void BoltEngine::clutNextCb(uint32 code, DsBuffer *buffer) {
	((BoltEngine *)g_engine)->clutNext(code, buffer);
}

} // End of namespace Bolt
