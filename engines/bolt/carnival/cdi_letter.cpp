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

#include "bolt/carnival/carnival.h"
#include "bolt/carnival/cdi_display.h"

namespace Bolt {

namespace Carnival {

int16 CarnivalEngine::letterFmv(int16 flag, int16 skip) {
	DsBuffer firstPicture;
	DsBuffer firstPalette;
	DsBuffer pictures[4];
	DsBuffer palettes[2];
	DsBuffer clipVideo[2];
	DsBuffer clipAudio[2];
	DsBufferSet set;
	int16 aborted = 0;
	int16 clip;

	clip = letterFmvClip();

	if (clip < 0 || clip > 29) {
		warning("CarnivalEngine::letterFmv(): The clip number %d is out of range", clip);
		clip = 0;
	}

	if (!letterFmvPlayLeadIn(clip, &firstPicture, &firstPalette, &set)) {
		letterFmvTerm(0);
		return 0;
	}

	if (!letterFmvPlayLetter(flag, skip, clip, &firstPicture, &firstPalette, pictures, palettes, &set, &aborted)) {
		letterFmvTerm(0);
		return 0;
	}

	if (!letterFmvPlayClip(clip, clipVideo, clipAudio, &set, &aborted)) {
		letterFmvTerm(0);
		return 0;
	}

	letterFmvTerm(0);

	return aborted == 0 ? 1 : 0;
}

bool CarnivalEngine::letterFmvPlayLeadIn(int16 clip, DsBuffer *firstPicture, DsBuffer *firstPalette, DsBufferSet *set) {
	static const uint32 kLeadInLabels[6] = {
		0xBB9A0003, 0xBB9A0001, 0xBB9A0004, 0xBB9A0006, 0xBB9A0002, 0xBB9A0005
	};

	uint32 labels[2];
	uint32 recordId;
	int32 mapSize;
	int32 size;
	int16 recordIndex;

	if (!_dsInitialized || _dsMpegVideoPath == -1 || _dsMpegAudioPath == -1)
		return false;

	_dsFlags |= 0x100;
	_dsMpegVideoFunction = letterFmvVideoCb;
	dsFmvSetVideoTriggers(2);

	_letterHeader = (byte *)_xp->tryAllocMem(0x800);
	if (_letterHeader == nullptr)
		return false;

	if (dsOpen(&_letterFile, "winfmv.rtf", CDI_RTF_ID_WIN_FMV, _letterHeader, 1) == -1)
		return false;

	labels[0] = kLeadInLabels[clip % 6];
	recordIndex = (int16)((labels[0] >> 16) - CDI_RTF_ID_WIN_FMV);
	recordId = (uint32)recordIndex + ((uint32)CDI_RTF_ID_WIN_FMV << 16);
	mapSize = (int32)(int16)READ_BE_UINT16(_letterHeader + READ_BE_UINT32(_letterHeader + 0x0C) + 20 * recordIndex + 0x0E) * 2048;

	_letterMap = (byte *)_xp->tryAllocMem(mapSize);
	if (_letterMap == nullptr)
		return false;

	if (dsLoadRtrMap(&_letterFile, recordId, _letterMap, (int16)(mapSize >> 11)) == -1)
		return false;

	size = dsBufferSize(&_letterFile, labels[0], 1, 0, nullptr);
	if (size <= 0)
		return false;

	_letterFirstRam = (byte *)_xp->tryAllocMem(size);
	if (_letterFirstRam == nullptr)
		return false;

	_compositor->registerBuffer(_letterFirstRam, size);
	dsBufferInit(firstPicture, nullptr, _letterFirstRam, size, nullptr, 0);

	_letterFirstPaletteRam = (byte *)_xp->tryAllocMem(0x800);
	if (_letterFirstPaletteRam == nullptr)
		return false;

	dsBufferInit(firstPalette, nullptr, _letterFirstPaletteRam, 0x800, letterFmvClutCb, 1);
	dsBufferSetInit(set, firstPicture, nullptr, firstPalette);

	_haveDiscError = 0;

	if (dsSeek(&_letterFile, 1, labels) == -1)
		return false;

	if (dsPlay(set, 1) == -1)
		return false;

	while (_dsPlayback != 0 && _haveDiscError == 0) {
		pumpSignals();

		if (shouldQuit()) {
			dsAbort();
			return false;
		}
	}

	if (_haveDiscError != 0)
		dsAbort();

	_haveDiscError = 0;

	dsDumpRtrMap(&_letterFile, recordId);

	_xp->freeMem(_letterMap);
	_letterMap = nullptr;

	return true;
}

bool CarnivalEngine::letterFmvPlayLetter(int16 flag, int16 skip, int16 clip, DsBuffer *firstPicture, DsBuffer *firstPalette, DsBuffer *pictures, DsBuffer *palettes, DsBufferSet *set, int16 *aborted) {
	static const byte kLeadInCycleSet[6] = { 0, 1, 1, 1, 0, 1 };

	static const uint16 kThresholdsZero[2] = { 0x000A, 0x00E6 };
	static const uint16 kThresholdsOne[2] = { 0x000A, 0x0104 };

	DsDecoder decoder;
	ControllerRecord controller;
	uint32 labels[2];
	uint32 recordId;
	int32 mapSize;
	int32 size;
	int16 recordIndex;
	int16 i;

	labels[0] = flag ? 0xBB9C0000 : 0xBB9B0000;
	labels[1] = flag ? 0xBB9C0002 : 0xBB9B0002;
	recordIndex = (int16)((labels[0] >> 16) - CDI_RTF_ID_WIN_FMV);
	recordId = (uint32)recordIndex + ((uint32)CDI_RTF_ID_WIN_FMV << 16);
	mapSize = (int32)(int16)READ_BE_UINT16(_letterHeader + READ_BE_UINT32(_letterHeader + 0x0C) + 20 * recordIndex + 0x0E) * 2048;

	_letterMap = (byte *)_xp->tryAllocMem(mapSize);
	if (_letterMap == nullptr)
		return false;

	if (dsLoadRtrMap(&_letterFile, recordId, _letterMap, (int16)(mapSize >> 11)) == -1)
		return false;

	for (i = 0; i <= 1; i++) {
		_letterPaletteRam[i] = (byte *)_xp->tryAllocMem(0x800);
		if (_letterPaletteRam[i] == nullptr)
			return false;

		dsBufferInit(&palettes[i], &palettes[1], _letterPaletteRam[i], 0x800, letterFmvClutCb, i == 0 ? 1 : 0);
	}

	size = dsBufferSize(&_letterFile, labels[0], 1, 0, &decoder);
	if (size <= 0)
		return false;

	_letterPictureRam = (byte *)_xp->tryAllocMem(size);
	if (_letterPictureRam == nullptr)
		return false;

	_compositor->registerBuffer(_letterPictureRam, size);
	dsBufferInit(&pictures[0], &pictures[1], _letterPictureRam, size, nullptr, 0);

	i = 0;

	while ((size = dsNextBufferSize(&decoder)) != 0) {
		if (size < 0)
			return false;

		if (size > _letterRingSize[i % 3])
			_letterRingSize[i % 3] = size;

		i++;
	}

	for (i = 0; i <= 2; i++) {
		if (_letterRingSize[i] <= 0)
			break;

		_letterRingRam[i] = (byte *)_xp->tryAllocMem(_letterRingSize[i]);
		if (_letterRingRam[i] == nullptr)
			return false;

		_compositor->registerBuffer(_letterRingRam[i], _letterRingSize[i]);
		dsBufferInit(&pictures[i + 1], &pictures[((i + 1) % 3) + 1], _letterRingRam[i], _letterRingSize[i], letterFmvAnimCb, (uintptr)&palettes[1]);
	}

	dsBufferSetInit(set, &pictures[0], nullptr, &palettes[0]);

	_letterStagePicture[0] = &pictures[0];
	_letterStagePalette[0] = &palettes[0];
	_letterStageCycle[0] = nullptr;
	_letterStagePicture[1] = firstPicture;
	_letterStagePalette[1] = firstPalette;
	_letterStageCycle[1] = _letterCycleSets[kLeadInCycleSet[clip % 6]];
	_letterThresholds = flag ? kThresholdsOne : kThresholdsZero;
	_letterStage = 0;
	_letterShownA = nullptr;
	_letterShownB = nullptr;
	_letterFrames = 0;
	_letterPictures = 0;

	if (skip == 0) {
		if (dsSeek(&_letterFile, 1, labels) != -1 && dsPlay(set, 1) != -1) {
			while (_dsPlayback != 0) {
				if (_haveDiscError != 0)
					break;

				if (readController(8, &controller)) {
					if (((controller.buttonA & 1) || (controller.buttonB & 1)) && _letterFrames != 0) {
						dsAbort();
						*aborted = 1;
					}
				}

				pumpSignals();

				if (shouldQuit()) {
					dsAbort();
					return false;
				}
			}

			if (_haveDiscError != 0) {
				_haveDiscError = 0;
				dsAbort();
				*aborted = 1;
			}
		}
	}

	if (skip != 0 || *aborted != 0) {
		_letterStage = 1;
		_letterFrames = _letterThresholds[1];

		dsBufferSetInit(set, &pictures[1], nullptr, &palettes[1]);

		if (dsSeek(&_letterFile, 1, &labels[1]) != -1 && dsPlay(set, 1) != -1) {
			dsAudioDisable(labels[0]);

			while (_dsPlayback != 0 && _haveDiscError == 0) {
				pumpSignals();

				if (shouldQuit()) {
					dsAbort();
					return false;
				}
			}

			if (_haveDiscError != 0)
				dsAbort();

			_haveDiscError = 0;
		}
	}

	waitFrame(_palFlag ? 50 : 60);
	letterFmvTerm(1);

	return true;
}

bool CarnivalEngine::letterFmvPlayClip(int16 clip, DsBuffer *clipVideo, DsBuffer *clipAudio, DsBufferSet *set, int16 *aborted) {
	static const uint32 kClipLabels[30] = {
		0xB4CA0000, 0xB4CA0001, 0xB4CA0002, 0xB4CA0003, 0xB4CA0004, 0xB4CA0005, 0xB4CA0006, 0xB4CA0007,
		0xB4CA0008, 0xB4CA0009, 0xB4CA000A, 0xB4CA000B, 0xB4CA000C, 0xB4CA000D, 0xB4CA000E,
		0x81CA0000, 0x81CA0001, 0x81CA0002, 0x81CA0003, 0x81CA0004, 0x81CA0005, 0x81CA0006, 0x81CA0007,
		0x81CA0008, 0x81CA0009, 0x81CA000A, 0x81CA000B, 0x81CA000C, 0x81CA000D, 0x81CA000E
	};

	ControllerRecord controller;
	const char *clipName;
	uint32 labels[2];
	uint32 recordId;
	uint16 clipId;
	int32 mapSize;
	int16 recordIndex;
	int16 i;

	if (clip <= 14) {
		clipName = "fmvclips1.rtf";
		clipId = CDI_RTF_ID_FMV_CLIPS_1;
	} else {
		clipName = "fmvclips2.rtf";
		clipId = CDI_RTF_ID_FMV_CLIPS_2;
	}

	_letterHeader = (byte *)_xp->tryAllocMem(0x800);
	if (_letterHeader == nullptr)
		return false;

	if (dsOpen(&_letterFile, clipName, clipId, _letterHeader, 1) == -1)
		return false;

	labels[0] = kClipLabels[clip];
	recordIndex = (int16)((labels[0] >> 16) - clipId);
	recordId = ((uint32)clipId << 16) + (uint16)recordIndex;
	mapSize = (int32)(int16)READ_BE_UINT16(_letterHeader + READ_BE_UINT32(_letterHeader + 0x0C) + 20 * recordIndex + 0x0E) * 2048;

	_letterMap = (byte *)_xp->tryAllocMem(mapSize);
	if (_letterMap == nullptr)
		return false;

	if (dsLoadRtrMap(&_letterFile, recordId, _letterMap, (int16)(mapSize >> 11)) == -1)
		return false;

	for (i = 0; i <= 1; i++) {
		_letterClipVideoRam[i] = (byte *)_xp->tryAllocMem(CDI_SECTOR_PAYLOAD_SIZE);
		if (_letterClipVideoRam[i] == nullptr)
			return false;

		dsBufferInit(&clipVideo[i], &clipVideo[(i + 1) % 2], _letterClipVideoRam[i], CDI_SECTOR_PAYLOAD_SIZE, nullptr, 0);
	}

	for (i = 0; i <= 1; i++) {
		_letterClipAudioRam[i] = (byte *)_xp->tryAllocMem(0x900);
		if (_letterClipAudioRam[i] == nullptr)
			return false;

		dsBufferInit(&clipAudio[i], &clipAudio[(i + 1) % 2], _letterClipAudioRam[i], 0x900, nullptr, 0);
	}

	dsBufferSetInit(set, &clipVideo[0], &clipAudio[0], nullptr);

	if (dsSeek(&_letterFile, 1, labels) != -1 && dsPlay(set, 1) != -1) {
		while (_dsPlayback != 0) {
			if (_haveDiscError != 0)
				break;

			if (readController(8, &controller)) {
				if (((controller.buttonA & 1) || (controller.buttonB & 1)) && _letterPictures != 0) {
					dsAbort();
					*aborted = 1;
				}
			}

			if (_letterPictures != 0 && _letterPictures <= 0x1D)
				letterFmvClear();

			pumpSignals();

			if (shouldQuit()) {
				dsAbort();
				return false;
			}
		}

		if (_haveDiscError != 0) {
			_haveDiscError = 0;
			dsAbort();
			*aborted = 1;
		}
	}

	return true;
}

void CarnivalEngine::letterFmvTerm(int16 keep) {
	int16 i;

	if (keep == 0) {
		letterFmvClear();
		stopCycle();

		_dsFlags &= ~0x100u;
		_dsMpegVideoFunction = nullptr;
		dsFmvSetVideoTriggers(0);
	}

	for (i = 1; i >= 0; i--) {
		if (_letterPaletteRam[i] != nullptr) {
			_xp->freeMem(_letterPaletteRam[i]);
			_letterPaletteRam[i] = nullptr;
		}
	}

	for (i = 2; i >= 0; i--) {
		if (_letterRingRam[i] != nullptr && (keep == 0 || _letterRingRam[i] != _letterShownA)) {
			_compositor->unregisterBuffer(_letterRingRam[i]);
			_xp->freeMem(_letterRingRam[i]);
			_letterRingRam[i] = nullptr;
			_letterRingSize[i] = 0;
		}
	}

	if (_letterPictureRam != nullptr && (keep == 0 || _letterPictureRam != _letterShownB)) {
		_compositor->unregisterBuffer(_letterPictureRam);
		_xp->freeMem(_letterPictureRam);
		_letterPictureRam = nullptr;
	}

	for (i = 1; i >= 0; i--) {
		if (_letterClipAudioRam[i] != nullptr) {
			_xp->freeMem(_letterClipAudioRam[i]);
			_letterClipAudioRam[i] = nullptr;
		}
	}

	for (i = 1; i >= 0; i--) {
		if (_letterClipVideoRam[i] != nullptr) {
			_xp->freeMem(_letterClipVideoRam[i]);
			_letterClipVideoRam[i] = nullptr;
		}
	}

	if (_letterFirstRam != nullptr && (keep == 0 || _letterFirstRam != _letterShownB)) {
		_compositor->unregisterBuffer(_letterFirstRam);
		_xp->freeMem(_letterFirstRam);
		_letterFirstRam = nullptr;
	}

	if (_letterFirstPaletteRam != nullptr) {
		_xp->freeMem(_letterFirstPaletteRam);
		_letterFirstPaletteRam = nullptr;
	}

	if (_letterFile.tag == kDsFileTag)
		dsClose(&_letterFile);

	if (_letterMap != nullptr) {
		_xp->freeMem(_letterMap);
		_letterMap = nullptr;
	}

	if (_letterHeader != nullptr) {
		_xp->freeMem(_letterHeader);
		_letterHeader = nullptr;
	}
}

void CarnivalEngine::letterFmvClear() {
	byte *viewPortA = getResolvedPtr(_vPort, 0);
	byte *viewPortB = getResolvedPtr(_vPort, 4);
	byte *pageA = getResolvedPtr(viewPortA, CDI_VIEWPORT_PAGE_PICS + READ_BE_UINT16(viewPortA + CDI_VIEWPORT_SHOWN_PAGE) * 4);
	byte *pageB = getResolvedPtr(viewPortB, CDI_VIEWPORT_PAGE_PICS + READ_BE_UINT16(viewPortB + CDI_VIEWPORT_SHOWN_PAGE) * 4);

	if (!(READ_BE_UINT16(viewPortA) & 1))
		fillPic(pageA, 0);

	if (!(READ_BE_UINT16(viewPortB) & 1))
		fillPic(pageB, 0);

	if (!(READ_BE_UINT16(viewPortA) & 1)) {
		_compositor->dcWrli(_vPath, _visibleLctA, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(getResolvedPtr(pageA, 0x12)));
		_compositor->dcWrli(_vPath, _visibleLctA, 0, 3, CDI_DC_NOP);

		WRITE_BE_UINT16(viewPortA, READ_BE_UINT16(viewPortA) | 1);
		_letterShownA = nullptr;
	}

	if (!(READ_BE_UINT16(viewPortB) & 1)) {
		_compositor->dcWrli(_vPath, _visibleLctB, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(getResolvedPtr(pageB, 0x12)));
		_compositor->dcWrli(_vPath, _visibleLctB, 0, 3, CDI_DC_NOP);

		WRITE_BE_UINT16(viewPortB, READ_BE_UINT16(viewPortB) | 1);
		_letterShownB = nullptr;
	}
}

void CarnivalEngine::letterFmvAnim(uint32 code, DsBuffer *buffer) {
	DsBuffer *paletteBuffer = (DsBuffer *)buffer->argument;
	byte *viewPortA;
	byte *viewPortB;
	byte *palette;

	if (paletteBuffer == nullptr) {
		warning("CarnivalEngine::letterFmvAnim(): The picture has no palette buffer");
		return;
	}

	if (_letterStage <= 1 && (int32)_letterFrames >= (int32)(int16)_letterThresholds[_letterStage]) {
		viewPortB = getResolvedPtr(_vPort, 4);

		if (READ_BE_UINT16(viewPortB) & 1) {
			_compositor->dcWrli(_vPath, _visibleLctB, 0, 3, CDI_DC_DISPLAY_PARAMS_RUN_LENGTH);
			WRITE_BE_UINT16(viewPortB, READ_BE_UINT16(viewPortB) & 0xFFFE);
		}

		_letterShownB = _letterStagePicture[_letterStage]->address;
		_compositor->dcWrli(_vPath, _visibleLctB, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(_letterShownB));

		palette = _letterStagePalette[_letterStage]->address + 0x400;
		_compositor->dcWrfct(_vPath, _fctA, 0x96, 0x82, palette);
		memcpy(_cdiColors + 0x208, palette, 0x208);

		if (_letterStageCycle[_letterStage] != nullptr)
			startCycleCDi(_letterStageCycle[_letterStage], 0);
		else if (_letterStage > 0 && _letterStageCycle[_letterStage - 1] != nullptr)
			stopCycle();

		_letterStage++;
	}

	viewPortA = getResolvedPtr(_vPort, 0);

	if (READ_BE_UINT16(viewPortA) & 1) {
		_compositor->dcWrli(_vPath, _visibleLctA, 0, 3, CDI_DC_DISPLAY_PARAMS_RUN_LENGTH);
		WRITE_BE_UINT16(viewPortA, READ_BE_UINT16(viewPortA) & 0xFFFE);
	}

	_letterShownA = buffer->address;
	_compositor->dcWrli(_vPath, _visibleLctA, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(_letterShownA));

	if ((uint32)paletteBuffer->argument & 0x100) {
		_compositor->dcWrfct(_vPath, _fctA, 0x14, 0x82, paletteBuffer->address + 0x400);
		paletteBuffer->argument = (uint16)paletteBuffer->argument & 0xFEFF;
		memcpy(_cdiColors, paletteBuffer->address + 0x400, 0x208);
	}

	_letterFrames++;
}

void CarnivalEngine::letterFmvClut(uint32 code, DsBuffer *buffer) {
	byte *source;
	byte *destination;
	byte red;
	byte green;
	byte blue;
	int16 plane;
	int16 bank;
	int16 index;

	buffer->argument = (uint16)buffer->argument | 0x100;
	plane = (int16)(buffer->argument & 1);

	source = buffer->address;
	source[0] = 0;
	source[1] = 0xFF;
	source[2] = 0;

	destination = buffer->address + 0x400;

	for (bank = 0; bank <= 1; bank++) {
		WRITE_BE_UINT32(destination, CDI_DC_CLUT_BANK |(uint32)((plane * 2 + bank) & 3));
		destination += 4;

		for (index = 0; index <= 0x3F; index++) {
			red = *source++;
			green = *source++;
			blue = *source++;

			WRITE_BE_UINT32(destination, CDI_DC_CLUT_COLOR |((uint32)(index & 0x3F) << 24) | ((uint32)red << 16) | ((uint32)green << 8) | blue);
			destination += 4;
		}
	}
}

void CarnivalEngine::letterFmvVideo(uint32 code, uint32 value) {
	if (value & 2)
		_letterPictures++;
}

int16 CarnivalEngine::letterFmvClip() {
	int16 clip;

	if (_clipNum == 0xFF) {
		if (!nvLoad(&_clipNum, "CartoonCarnival", 1))
			_clipNum = (byte)_xp->getRandom(0x1E);

		if (_clipNum > 0x1D) {
			warning("CarnivalEngine::letterFmvClip(): The saved clip number %u is out of range", (uint32)_clipNum);
			_clipNum = (byte)_xp->getRandom(0x1E);
		}
	}

	clip = (int8)_clipNum;

	_clipNum++;
	if ((int8)_clipNum > 0x1D)
		_clipNum = 0;

	nvSave(&_clipNum, "CartoonCarnival", 1);

	return clip;
}

void CarnivalEngine::letterFmvAnimCb(uint32 code, DsBuffer *buffer) {
	((CarnivalEngine *)g_engine)->letterFmvAnim(code, buffer);
}

void CarnivalEngine::letterFmvClutCb(uint32 code, DsBuffer *buffer) {
	((CarnivalEngine *)g_engine)->letterFmvClut(code, buffer);
}

void CarnivalEngine::letterFmvVideoCb(uint32 code, uint32 value) {
	((CarnivalEngine *)g_engine)->letterFmvVideo(code, value);
}

} // End of namespace Carnival

} // End of namespace Bolt
