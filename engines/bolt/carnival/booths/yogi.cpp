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

#include "common/memstream.h"
#include "common/textconsole.h"

#include "bolt/carnival/carnival.h"

namespace Bolt {

namespace Carnival {

static const int16 kYogiResolveDelay = 0;

static const uint32 kYogiVoiceLabels[160] = {
	0xBC290001, 0xBC290002, 0xBC290003, 0xBC290004, 0xBC290005, 0xBC290006, 0xBC290007, 0xBC290008, 0xBC290009, 0xBC29000A, 0xBC29000B, 0xBC29000C, 0xBC29000D, 0xBC29000E, 0xBC29000F, 0xBC290010,
	0xBC290011, 0xBC290012, 0xBC290013, 0xBC290014, 0xBC290016, 0xBC290017, 0xBC290018, 0xBC290019, 0xBC29001A, 0xBC29001B, 0xBC29001C, 0xBC29001D, 0xBC29001E, 0xBC29001F, 0xBC290020, 0xBC290021,
	0xBC290022, 0xBC290023, 0xBC290024, 0xBC290025, 0xBC290026, 0xBC290027, 0xBC290028, 0xBC290029, 0xBC29002B, 0xBC29002C, 0xBC29002D, 0xBC29002E, 0xBC29002F, 0xBC290030, 0xBC290031, 0xBC290032,
	0xBC290033, 0xBC290034, 0xBC290035, 0xBC290036, 0xBC290037, 0xBC290038, 0xBC290039, 0xBC29003A, 0xBC29003B, 0xBC29003C, 0xBC29003D, 0xBC29003E, 0xBC290040, 0xBC290041, 0xBC290042, 0xBC290043,
	0xBC290044, 0xBC290045, 0xBC290046, 0xBC290047, 0xBC290048, 0xBC290049, 0xBC29004A, 0xBC29004B, 0xBC29004C, 0xBC29004D, 0xBC29004E, 0xBC29004F, 0xBC290050, 0xBC290051, 0xBC290052, 0xBC290053,
	0xBC290055, 0xBC290056, 0xBC290057, 0xBC290058, 0xBC290059, 0xBC29005A, 0xBC29005B, 0xBC29005C, 0xBC29005D, 0xBC29005E, 0xBC29005F, 0xBC290060, 0xBC290061, 0xBC290062, 0xBC290063, 0xBC290064,
	0xBC290065, 0xBC290066, 0xBC290067, 0xBC290068, 0xBC29006A, 0xBC29006B, 0xBC29006C, 0xBC29006D, 0xBC29006E, 0xBC29006F, 0xBC290070, 0xBC290071, 0xBC290072, 0xBC290073, 0xBC290074, 0xBC290075,
	0xBC290076, 0xBC290077, 0xBC290078, 0xBC290079, 0xBC29007A, 0xBC29007B, 0xBC29007C, 0xBC29007D, 0xBC29007F, 0xBC290080, 0xBC290081, 0xBC290082, 0xBC290083, 0xBC290084, 0xBC290085, 0xBC290086,
	0xBC290087, 0xBC290088, 0xBC290089, 0xBC29008A, 0xBC29008B, 0xBC29008C, 0xBC29008D, 0xBC29008E, 0xBC29008F, 0xBC290090, 0xBC290091, 0xBC290092, 0xBC290094, 0xBC290095, 0xBC290096, 0xBC290097,
	0xBC290098, 0xBC290099, 0xBC29009A, 0xBC29009B, 0xBC29009C, 0xBC29009D, 0xBC29009E, 0xBC29009F, 0xBC2900A0, 0xBC2900A1, 0xBC2900A2, 0xBC2900A3, 0xBC2900A4, 0xBC2900A5, 0xBC2900A6, 0xBC2900A7
};

int32 CarnivalEngine::getYogiSoundFrames(BOLTLib *lib, int16 memberId) {
	return soundMapFrames(memberAddr(lib, memberId));
}

void CarnivalEngine::playYogiRtf(uint32 label) {
	if (_yogiRtfFailed == 0 && label != 0) {
		if (dsSeek(&_yogiRtf, 1, &label) == -1)
			warning("CarnivalEngine::playYogiRtf(): The seek in the real-time file failed");

		if (dsPlay(&_yogiBufferSet, 1) == -1)
			warning("CarnivalEngine::playYogiRtf(): The play of the real-time file failed");
	}
}

void CarnivalEngine::stopYogiRtf() {
	if (_yogiRtfFailed == 0) {
		dsAbort();
		_dsTriggerFunction = nullptr;
	}
}

void CarnivalEngine::updateYogiCursor() {
	ControllerRecord record;
	int16 *entry;

	ccReadController(0, &record);

	_yogiCursorX = (int16)(_yogiCursorX + record.deltaX);
	_yogiCursorY = (int16)(_yogiCursorY + record.deltaY);
	clampCursor(&_yogiCursorX, &_yogiCursorY);

	if (((record.buttonA | record.buttonB) & 1) && (uint16)_yogiQueueCount <= 9) {
		_yogiQueueCount++;
		entry = _yogiQueue[_yogiQueueWrite];
		entry[0] = _yogiCursorX;
		entry[1] = _yogiCursorY;
		entry[2] = (record.buttonA & 1) ? 1 : 2;

		_yogiQueueWrite++;
		if (_yogiQueueWrite == 10)
			_yogiQueueWrite = 0;
	}
}

void CarnivalEngine::yogiInt() {
	updateYogiCursor();
	cursorPos(_yogiCursorX, _yogiCursorY);
}

void CarnivalEngine::yogiIntCb() {
	((CarnivalEngine *)g_engine)->yogiInt();
}

void CarnivalEngine::yogiHandleTimers() {
	Common::Rect helpRect(READ_UINT16(_yogiBasketPic + 0x74), READ_UINT16(_yogiBasketPic + 0x78),
		READ_UINT16(_yogiBasketPic + 0x76), READ_UINT16(_yogiBasketPic + 0x7A));
	Common::Rect exitRect(READ_UINT16(_yogiBasketPic + 0x86), READ_UINT16(_yogiBasketPic + 0x8A),
		READ_UINT16(_yogiBasketPic + 0x88), READ_UINT16(_yogiBasketPic + 0x8C));

	if (_yogiHotSpotCount != 0 && _dsPlayback == 0) {
		_yogiHotSpotCount = 0;
		_dsTriggerFunction = nullptr;
		_yogiBlinkTimer1 = 0;

		if (!pointInRect(&helpRect, _yogiCursorX, _yogiCursorY))
			restoreYogiColors(0);

		_yogiBlinkTimer2 = 0;

		if (!pointInRect(&exitRect, _yogiCursorX, _yogiCursorY))
			restoreYogiColors(1);

		_intPtr->tickCount = _yogiIdleTimeout;
	}

	if (_yogiBlinkTimer1 == 0 && _intPtr->tickCount <= 0 && _yogiHotSpotCount == 0) {
		_yogiBlinkTimer1 = 1;
		_yogiBlinkState1 = 0;
	}

	if (_yogiBlinkTimer1 != 0 && _intPtr->tickCount <= 0) {
		if (_yogiBlinkState1 != 0) {
			_yogiBlinkState1 = 0;
			setYogiColors(0);
		} else {
			_yogiBlinkState1 = 1;
			restoreYogiColors(0);
		}

		_intPtr->tickCount = (int16)READ_UINT16(_yogiBasketPic + 0x84);
	}

	if (_yogiBlinkTimer2 != 0 && _intPtr->tickCount <= 0) {
		if (_yogiBlinkState1 != 0) {
			_yogiBlinkState1 = 0;
			setYogiColors(1);
		} else {
			_yogiBlinkState1 = 1;
			restoreYogiColors(1);
		}

		_intPtr->tickCount = (int16)READ_UINT16(_yogiBasketPic + 0x84);
	}
}

void CarnivalEngine::yogiTrigger() {
	Common::Rect exitRect(READ_UINT16(_yogiBasketPic + 0x86), READ_UINT16(_yogiBasketPic + 0x8A),
		READ_UINT16(_yogiBasketPic + 0x88), READ_UINT16(_yogiBasketPic + 0x8C));

	_yogiAnimActive++;

	if ((uint16)_yogiAnimActive == 1) {
		setYogiColors(1);
		_yogiBlinkTimer2 = 1;
		_yogiBlinkState1 = 0;
		_intPtr->tickCount = (int16)READ_UINT16(_yogiBasketPic + 0x84);
	} else if ((uint16)_yogiAnimActive == 2) {
		_yogiBlinkTimer2 = 0;

		if (!pointInRect(&exitRect, _yogiCursorX, _yogiCursorY))
			restoreYogiColors(1);
	}
}

void CarnivalEngine::yogiTriggerCb(uint32 code, uint32 value) {
	((CarnivalEngine *)g_engine)->yogiTrigger();
}

void CarnivalEngine::playSoundMapYogi(int16 memberId) {
	byte *soundData = getBOLTMember(_yogiBoltLib, memberId);
	int32 soundSize = memberSize(_yogiBoltLib, memberId);
	if (soundData) {
		_xp->playSound(soundData, soundSize, 22050);
		_yogiSoundActive = 1;
		_yogiSoundPlaying++;
	}
}

void CarnivalEngine::waitSoundMapYogi() {
	if (!_yogiSoundPlaying)
		return;

	uint32 dummy;
	while (_xp->getEvent(etSound, &dummy) == etEmpty);

	_yogiSoundActive = 0;
	_yogiSoundPlaying--;
}

void CarnivalEngine::stopSoundYogi() {
	if (_yogiSoundActive) {
		_xp->stopSound();
		_yogiSoundActive = 0;
	}
}

void CarnivalEngine::setYogiColors(int16 which) {
	int16 first;
	int16 count;
	int16 i;
	uint32 *table;

	if (_isCDi) {
		if (which == 0) {
			first = _yogiPalRange[0];
			count = _yogiPalRange[1] - first + 1;
			table = _yogiHighlightColors0;
		} else if (which == 1) {
			first = _yogiPalRange[4];
			count = _yogiPalRange[5] - first + 1;
			table = _yogiHighlightColors1;
		} else {
			return;
		}

		if (count > 5) {
			warning("CarnivalEngine::setYogiColors(): The color range is longer than the saved colors");
			count = 5;
		}

		for (i = 0; i < count; i++)
			setPackedColor(first + i, table[i]);

		_colorChange = 1;
		return;
	}

	if (which == 0)
		_xp->setPalette(_yogiPalRange[1] - _yogiPalRange[0] + 1, _yogiPalRange[0], _yogiPalHighlight0);
	else if (which == 1)
		_xp->setPalette(_yogiPalRange[5] - _yogiPalRange[4] + 1, _yogiPalRange[4], _yogiPalHighlight1);
}

void CarnivalEngine::restoreYogiColors(int16 which) {
	int16 first;
	int16 count;
	int16 i;
	uint32 *table;

	if (_isCDi) {
		if (which == 0) {
			first = _yogiPalRange[0];
			count = _yogiPalRange[1] - first + 1;
			table = _yogiSaveColors0;
		} else if (which == 1) {
			first = _yogiPalRange[4];
			count = _yogiPalRange[5] - first + 1;
			table = _yogiSaveColors1;
		} else {
			return;
		}

		if (count > 5) {
			warning("CarnivalEngine::restoreYogiColors(): The color range is longer than the saved colors");
			count = 5;
		}

		for (i = 0; i < count; i++)
			setPackedColor(first + i, table[i]);

		_colorChange = 1;
		return;
	}

	if (which == 0)
		_xp->setPalette(_yogiPalRange[1] - _yogiPalRange[0] + 1, _yogiPalRange[0], _yogiPalSave0);
	else if (which == 1)
		_xp->setPalette(_yogiPalRange[5] - _yogiPalRange[4] + 1, _yogiPalRange[4], _yogiPalSave1);
}

void CarnivalEngine::drawBasket(int16 slot, byte *basketSprite) {
	int16 sprStride = READ_UINT16(basketSprite + 0x0A);
	int16 sprHeight = READ_UINT16(basketSprite + 0x0C);

	memset(_yogiScratchBuf.pixelData, 0, (int32)sprStride * sprHeight);

	int16 slotY = READ_UINT16(_yogiBasketPic + slot * 2 + 0x42);
	int16 slotX = READ_UINT16(_yogiBasketPic + slot * 2 + 0x12);
	Common::Rect targetRect(slotY, slotX, slotY + sprHeight, slotX + sprStride);

	int16 basketCount = READ_UINT16(_yogiBasketPic);
	for (int16 i = 0; i < basketCount; i++) {
		if (_yogiState.basketState[i] != 0)
			continue;

		byte *otherSprite;
		if (i == _yogiState.selected1Slot || i == _yogiState.selected2Slot)
			otherSprite = _yogiHlSprite;
		else
			otherSprite = _yogiNormalSprite;

		int16 otherStride = READ_UINT16(otherSprite + 0x0A);
		int16 otherHeight = READ_UINT16(otherSprite + 0x0C);
		int16 otherY = READ_UINT16(_yogiBasketPic + i * 2 + 0x42);
		int16 otherX = READ_UINT16(_yogiBasketPic + i * 2 + 0x12);
		Common::Rect otherRect(otherY, otherX, otherY + otherHeight, otherX + otherStride);

		Common::Rect isect;
		if (!intersectRect(&targetRect, &otherRect, &isect))
			continue;

		byte *srcPixels = getResolvedPtr(otherSprite, 0x12);
		byte *src = srcPixels + (isect.left - otherY) * otherStride + (isect.top - otherX);
		byte *dst = _yogiScratchBuf.pixelData + (isect.left - slotY) * sprStride + (isect.top - slotX);

		int16 blitWidth = isect.bottom - isect.top;
		int16 blitHeight = isect.right - isect.left;
		_xp->maskBlit(src, otherStride, dst, sprStride, blitWidth, blitHeight);
	}

	_yogiScratchBuf.width = sprStride;
	_yogiScratchBuf.height = sprHeight;
	_yogiScratchBuf.palette = nullptr;
	_yogiScratchBuf.flags = 0;

	_xp->displayPic(&_yogiScratchBuf, slotX, slotY, stFront);
}

void CarnivalEngine::drawAllBaskets() {
	byte *viewPortA = nullptr;

	if (_isCDi)
		viewPortA = getResolvedPtr(_vPort, 0);
	else
		_xp->fillDisplay(0, stFront);

	int16 basketCount = READ_UINT16(_yogiBasketPic);
	for (int16 i = 0; i < basketCount; i++) {
		if (_yogiState.basketState[i] != 0)
			continue;

		byte *sprite = (i == _yogiState.selected1Slot || i == _yogiState.selected2Slot)
						   ? _yogiHlSprite
						   : _yogiNormalSprite;

		int16 slotY = READ_UINT16(_yogiBasketPic + i * 2 + 0x42);
		int16 slotX = READ_UINT16(_yogiBasketPic + i * 2 + 0x12);

		if (_isCDi)
			drawPic(sprite, viewPortA, slotX, slotY);
		else
			displayPic(sprite, slotX, slotY, stFront);
	}
}

void CarnivalEngine::handleYogiMatch() {
	byte *viewPortA = nullptr;
	byte *viewPortB = nullptr;

	if (_isCDi) {
		viewPortA = getResolvedPtr(_vPort, 0);
		viewPortB = getResolvedPtr(_vPort, 4);
		playSoundMap(memberAddr(_boothsBoltLib, (int16)READ_UINT16(_yogiBasketPic + 0x9E)));
	} else {
		playSoundMapYogi((int16)READ_UINT16(_yogiBasketPic + 0x9E));
	}

	if (_yogiState.basketCount == 2) {
		_yogiExitFlag = 1;
		_yogiState.levelComplete = 1;
		_yogiState.levelNumber++;
		if ((uint16)_yogiState.levelNumber > 10)
			_yogiState.levelNumber = 10;

		if (_isCDi) {
			hideCursor();
			fillPic(viewPortA, 0);
			setFlip(viewPortB);
			setFlip(viewPortA);
			flipPage();
			waitFlip();
		} else {
			_xp->fillDisplay(0, stFront);
		}
	} else if (_isCDi) {
		fillPic(viewPortA, 0);
		drawAllBaskets();
		setFlip(viewPortB);
		setFlip(viewPortA);
		flipPage();
		waitFlip();
		drawPic(viewPortPagePic(viewPortA), viewPortA, 0, 0);
	} else {
		drawBasket(_yogiState.selected1Slot, _yogiHlSprite);
		drawBasket(_yogiState.selected2Slot, _yogiHlSprite);
	}

	_yogiState.selected1Slot = -1;
	_yogiState.selected2Slot = -1;
	_yogiState.basketCount -= 2;

	if (_isCDi) {
		_yogiClickReady = 1;
	} else {
		_xp->updateDisplay();
		waitSoundMapYogi();
	}
}

bool CarnivalEngine::loadYogiBgPic() {
	BOLTLib *lib = _isCDi ? _boothsBoltLib : _yogiBoltLib;
	int16 groupId;

	if (_isCDi) {
		groupId = 0x4D00;
	} else if (_displayMode == 0) {
		groupId = 0x100;
	} else if (_displayMode == 1) {
		groupId = 0x200;
	} else {
		return false;
	}

	if (!getBOLTGroup(lib, groupId, 1))
		return false;

	_yogiBgPic = memberAddr(lib, groupId + 1);

	if (_isCDi) {
		_yogiRtfFailed = openRtf(&_yogiRtf, "yogi.rtf", CDI_RTF_ID_YOGI, _yogiRtfHeader, _yogiRtrMaps[0], _yogiRtrMaps[1], &_yogiBufferSet) ? 0 : 1;

		if (_yogiRtfFailed != 0)
			warning("CarnivalEngine::loadYogiBgPic(): The real-time file could not be opened");
	}

	return true;
}

void CarnivalEngine::unloadYogiBgPic() {
	if (_isCDi) {
		closeRtf(&_yogiRtf);
		freeBOLTGroup(_boothsBoltLib, 0x4D00, 1);
	} else {
		freeBOLTGroup(_yogiBoltLib, 0x100, 1);
	}

	_yogiBgPic = nullptr;
}

void CarnivalEngine::drawYogiLevel() {
	BOLTLib *lib = _isCDi ? _boothsBoltLib : _yogiBoltLib;
	byte *palSprite = memberAddr(lib, READ_UINT16(_yogiBasketPic + 0x72));
	byte *viewPortA = nullptr;
	byte *viewPortB = nullptr;
	uint32 *tables[4] = { _yogiSaveColors0, _yogiHighlightColors0, _yogiSaveColors1, _yogiHighlightColors1 };
	int16 basketCount;
	int16 count;
	int16 i;
	int16 j;

	_yogiSoundActive = 0;
	_yogiHotSpotCount = 0;
	_yogiBlinkTimer1 = 0;
	_yogiBlinkTimer2 = 0;
	_yogiExitFlag = 0;

	_yogiCursorX = 0xC0;
	_yogiCursorY = 0x78;

	if (_isCDi) {
		viewPortA = getResolvedPtr(_vPort, 0);
		viewPortB = getResolvedPtr(_vPort, 4);

		_yogiQueueRead = 0;
		_yogiQueueWrite = 0;
		_yogiQueueCount = 0;
		_yogiClickReady = 1;

		setUpViewPort(viewPortB, _yogiBgPic, nullptr, setUpNoSaveBackCb, addRectNoSaveBackCb, restoreNoSaveBackCb);
		setUpViewPort(viewPortA, nullptr, nullptr, setUpNoSaveBackCb, addRectNoSaveBackCb, restoreNoSaveBackCb);
		fillPic(viewPortA, 0);
		drawAllBaskets();
		stopCycle();
		startFade(palSprite);
		_fadeStatus &= 0xFFFD;

		while (((_fadeStatus & 1) != 0 || _colorChange != 0) && !shouldQuit())
			pumpSignals();

		setPackedColor(0, 0xFF00);
		setFlip(viewPortB);
		setFlip(viewPortA);
		flipPage();
		waitFlip();
		drawPic(viewPortPagePic(viewPortB), viewPortB, 0, 0);
		fillPic(viewPortA, 0);

		basketCount = READ_UINT16(_yogiBasketPic);
		for (i = 0; i < basketCount; i++) {
			if (_yogiState.basketState[i] == 0)
				drawPic(_yogiNormalSprite, viewPortA, (int16)READ_UINT16(_yogiBasketPic + 0x12 + i * 2), (int16)READ_UINT16(_yogiBasketPic + 0x42 + i * 2));
		}

		cursorPos(_yogiCursorX, _yogiCursorY);
		_currentCursorColor = (int32)0xFF0000FF;
		cursorColor(_currentCursorColor, CDI_CURSOR_BLINK);
		showCursor();
		addIntNode(&_yogiIntNode);
	} else {
		uint32 dummy;
		while (_xp->getEvent(etTimer, &dummy) != etTimer);

		_xp->stopCycle();
		_xp->setTransparency(false);
		displayColors(palSprite, stBack, 0);
		displayPic(_yogiBgPic, _displayX, _displayY, stFront);
		_xp->updateDisplay();

		_xp->setTransparency(true);
		displayColors(palSprite, stFront, 0);
		displayColors(palSprite, stBack, 1);
		displayPic(_yogiBgPic, _displayX, _displayY, stBack);

		drawAllBaskets();
		_xp->updateDisplay();

		_xp->setCursorPos(0xC0, 0x78);
		_xp->setCursorColor(0, 0, 0xFF);
		_xp->showCursor();
	}

	_yogiPalRange[0] = READ_UINT16(_yogiBasketPic + 0x7C) + 0x80;
	_yogiPalRange[1] = READ_UINT16(_yogiBasketPic + 0x7E) + 0x80;
	_yogiPalRange[2] = READ_UINT16(_yogiBasketPic + 0x80) + 0x80;
	_yogiPalRange[3] = READ_UINT16(_yogiBasketPic + 0x82) + 0x80;
	_yogiPalRange[4] = READ_UINT16(_yogiBasketPic + 0x8E) + 0x80;
	_yogiPalRange[5] = READ_UINT16(_yogiBasketPic + 0x90) + 0x80;
	_yogiPalRange[6] = READ_UINT16(_yogiBasketPic + 0x92) + 0x80;
	_yogiPalRange[7] = READ_UINT16(_yogiBasketPic + 0x94) + 0x80;

	if (_isCDi) {
		for (i = 0; i < 4; i++) {
			count = _yogiPalRange[i * 2 + 1] - _yogiPalRange[i * 2] + 1;

			if (count > 5) {
				warning("CarnivalEngine::drawYogiLevel(): The color range is longer than the saved colors");
				count = 5;
			}

			for (j = 0; j < count; j++)
				tables[i][j] = getPackedColor(_yogiPalRange[i * 2] + j);
		}

		_intPtr->tickCount = _yogiIdleTimeout;
		_intPtr->tickStep = -1;
	} else {
		_xp->getPalette(_yogiPalRange[0], _yogiPalRange[1] - _yogiPalRange[0] + 1, _yogiPalSave0);
		_xp->getPalette(_yogiPalRange[2], _yogiPalRange[3] - _yogiPalRange[2] + 1, _yogiPalHighlight0);
		_xp->getPalette(_yogiPalRange[4], _yogiPalRange[5] - _yogiPalRange[4] + 1, _yogiPalSave1);
		_xp->getPalette(_yogiPalRange[6], _yogiPalRange[7] - _yogiPalRange[6] + 1, _yogiPalHighlight1);
	}
}

bool CarnivalEngine::loadYogiLevel() {
	BOLTLib *lib = _isCDi ? _boothsBoltLib : _yogiBoltLib;
	int32 maxSize = 0;
	int32 size;
	int16 framesPerSecond;
	int16 i;

	_yogiLevelGroupId = (_yogiState.levelNumber - 1) * 0x100 + (_isCDi ? 0x4E00 : 0x300);

	if (!getBOLTGroup(lib, _yogiLevelGroupId, 1))
		return false;

	_yogiBasketPic = memberAddr(lib, _yogiLevelGroupId);

	if (_isCDi) {
		framesPerSecond = _palFlag ? 50 : 60;
		WRITE_UINT16(_yogiBasketPic + 0x84, (uint16)((int32)(int16)READ_UINT16(_yogiBasketPic + 0x84) * framesPerSecond / 60));
		WRITE_UINT16(_yogiBasketPic + 0x96, (uint16)((int32)(int16)READ_UINT16(_yogiBasketPic + 0x96) * framesPerSecond / 60));
	}

	_yogiNormalSprite = memberAddr(lib, READ_UINT16(_yogiBasketPic + 0x02));
	_yogiHlSprite = memberAddr(lib, READ_UINT16(_yogiBasketPic + 0x04));

	if (_isCDi)
		_yogiSelectSprite = memberAddr(lib, READ_UINT16(_yogiBasketPic + 0x08));

	_yogiAnimSprite = memberAddr(lib, READ_UINT16(_yogiBasketPic + 0x06));

	if (!_isCDi) {
		size = (int32)READ_UINT16(_yogiNormalSprite + 0x0A) * READ_UINT16(_yogiNormalSprite + 0x0C);
		if (size > maxSize)
			maxSize = size;

		size = (int32)READ_UINT16(_yogiHlSprite + 0x0A) * READ_UINT16(_yogiHlSprite + 0x0C);
		if (size > maxSize)
			maxSize = size;

		size = (int32)READ_UINT16(_yogiAnimSprite + 0x0A) * READ_UINT16(_yogiAnimSprite + 0x0C);
		if (size > maxSize)
			maxSize = size;

		_yogiScratchBuf.pixelData = (byte *)_xp->allocMem(maxSize);
		if (!_yogiScratchBuf.pixelData)
			return false;
	}

	_yogiSpriteStride = READ_UINT16(_yogiNormalSprite + 0x0A);
	_yogiSpriteHeight = READ_UINT16(_yogiNormalSprite + 0x0C);

	if (_isCDi) {
		for (i = 0; i < 4; i++)
			_yogiSoundFrames[i] = (int16)getYogiSoundFrames(lib, (int16)READ_UINT16(_yogiBasketPic + 0x98 + i * 2));
	}

	return true;
}

void CarnivalEngine::unloadYogiResources() {
	BOLTLib *lib = _isCDi ? _boothsBoltLib : _yogiBoltLib;

	if (_isCDi) {
		hideCursor();
	} else {
		_xp->hideCursor();
		int16 basketGroupId = (_yogiLevelId << 8) + 0xD00;
		freeBOLTGroup(lib, basketGroupId, 1);
	}

	if (_isCDi && _yogiBasketPic == nullptr)
		warning("CarnivalEngine::unloadYogiResources(): No level is loaded");
	else
		freeBOLTGroup(lib, _yogiLevelGroupId, 1);

	if (_isCDi)
		deleteIntNode(&_yogiIntNode);

	_yogiBasketPic = nullptr;
	_yogiNormalSprite = nullptr;
	_yogiHlSprite = nullptr;
	_yogiAnimSprite = nullptr;
	_yogiSelectSprite = nullptr;
}

bool CarnivalEngine::initYogiLevel() {
	_yogiState.currentSlot++;
	if (_yogiState.currentSlot >= 10)
		_yogiState.currentSlot = 0;

	_yogiLevelId = _yogiState.slotIndex[_yogiState.currentSlot];

	if (!loadYogiLevel())
		return false;

	int16 basketCount = READ_UINT16(_yogiBasketPic);
	_yogiState.basketCount = basketCount;
	_yogiState.levelComplete = 0;
	_yogiState.matchCount = 0;
	_yogiState.selectionPending = 0;
	_yogiState.selected1Slot = -1;
	_yogiState.selected2Slot = -1;

	for (int16 i = 0; i < 0x18; i++) {
		_yogiState.basketSound[i] = 0x10;
		_yogiState.basketState[i] = 0;
	}

	int16 idx = _yogiState.levelIndex[_yogiLevelId];
	int16 snd = _yogiGlobal[_yogiLevelId * 0x10 + idx];
	int16 flag = 0;

	for (int16 var_4 = 0; var_4 < basketCount; var_4++) {
		int16 rnd = _xp->getRandom(basketCount);
		while (_yogiState.basketSound[rnd] != 0x10) {
			rnd++;
			if (rnd >= basketCount)
				rnd = 0;
		}
		_yogiState.basketSound[rnd] = snd;

		if (flag == 0) {
			flag = 1;
		} else {
			flag = 0;
			idx++;
			if (idx == 0x10)
				idx = 0;
			snd = _yogiGlobal[_yogiLevelId * 0x10 + idx];
		}
	}

	_yogiState.levelIndex[_yogiLevelId] = idx;
	drawYogiLevel();
	return true;
}

bool CarnivalEngine::resumeYogiLevel() {
	_yogiLevelId = _yogiState.slotIndex[_yogiState.currentSlot];

	if (!loadYogiLevel())
		return false;

	drawYogiLevel();
	return true;
}

bool CarnivalEngine::initYogi() {
	if (_isCDi) {
		_xp->randomize();
		_intPtr->flipReload = 1;
		_yogiIdleTimeout = (int16)((_palFlag ? 50 : 60) * 30000 / 1000);
	} else {
		_yogiSoundPlaying = 0;
	}

	if (!loadYogiBgPic())
		return false;

	if (!vLoad(&_yogiGlobal, "YogiGlobal")) {
		int16 slotVal = 0;
		int16 globIdx = 0;
		int16 idx = 0;

		while (slotVal < 10) {
			_yogiState.slotIndex[idx] = slotVal;
			_yogiState.levelIndex[idx] = 0;

			for (int16 i = 0; i < 16; i++)
				_yogiGlobal[globIdx + i] = 0x10;

			for (int16 di = 0; di < 16; di++) {
				int16 rnd = _xp->getRandom(16);
				while (_yogiGlobal[globIdx + rnd] != 0x10) {
					rnd++;
					if (rnd >= 16)
						rnd = 0;
				}
				_yogiGlobal[globIdx + rnd] = di;
			}

			globIdx += 0x10;
			idx++;
			slotVal++;
		}
	}

	byte yogiStateBuf[0x9C] = { 0 };

	if (!vLoad(&yogiStateBuf, "Yogi")) {
		_yogiState.levelNumber = 1;
		_yogiState.currentSlot = -1;
		return initYogiLevel();
	}

	Common::SeekableReadStream *yogiStateReadStream = new Common::MemoryReadStream(yogiStateBuf, sizeof(yogiStateBuf), DisposeAfterUse::NO);

	_yogiState.levelNumber = yogiStateReadStream->readSint16BE();
	_yogiState.currentSlot = yogiStateReadStream->readSint16BE();

	for (int i = 0; i < 10; i++)
		_yogiState.levelIndex[i] = yogiStateReadStream->readSint16BE();

	for (int i = 0; i < 10; i++)
		_yogiState.slotIndex[i] = yogiStateReadStream->readSint16BE();

	_yogiState.levelComplete = yogiStateReadStream->readSint16BE();

	for (int i = 0; i < 24; i++)
		_yogiState.basketSound[i] = yogiStateReadStream->readSint16BE();

	for (int i = 0; i < 24; i++)
		_yogiState.basketState[i] = yogiStateReadStream->readSint16BE();

	_yogiState.basketCount = yogiStateReadStream->readSint16BE();
	_yogiState.matchCount = yogiStateReadStream->readSint16BE();
	_yogiState.selectionPending = yogiStateReadStream->readSint16BE();
	_yogiState.selected1Slot = yogiStateReadStream->readSint16BE();
	_yogiState.selected2Slot = yogiStateReadStream->readSint16BE();
	_yogiState.sound1 = yogiStateReadStream->readSint16BE();
	_yogiState.sound2 = yogiStateReadStream->readSint16BE();

	// Sanity check: should be exactly 0x9C
	assert(yogiStateReadStream->pos() == 0x9C);
	delete yogiStateReadStream;

	if (_yogiState.levelComplete)
		return initYogiLevel();
	else
		return resumeYogiLevel();
}

void CarnivalEngine::yogiToggleBlinking(int16 which, int16 *state) {
	*state = (*state == 0) ? 1 : 0;
	if (*state)
		setYogiColors(which);
	else
		restoreYogiColors(which);
}

void CarnivalEngine::yogiUpdateHotSpots(int16 x, int16 y) {
	Common::Rect helpRect(
		READ_UINT16(_yogiBasketPic + 0x74), READ_UINT16(_yogiBasketPic + 0x78),
		READ_UINT16(_yogiBasketPic + 0x76), READ_UINT16(_yogiBasketPic + 0x7A));

	Common::Rect exitRect(
		READ_UINT16(_yogiBasketPic + 0x86), READ_UINT16(_yogiBasketPic + 0x8A),
		READ_UINT16(_yogiBasketPic + 0x88), READ_UINT16(_yogiBasketPic + 0x8C));

	if (pointInRect(&helpRect, x, y)) {
		if (!_yogiBlinkTimer1 && (_isCDi || !_yogiHotSpotCount))
			setYogiColors(0);
	} else {
		if (!_yogiBlinkTimer1 && !_yogiHotSpotCount)
			restoreYogiColors(0);
	}

	if (pointInRect(&exitRect, x, y)) {
		if (!_yogiBlinkTimer2)
			setYogiColors(1);
		return;
	} else {
		if (!_yogiBlinkTimer2)
			restoreYogiColors(1);
	}
}

int16 CarnivalEngine::findBasket(int16 x, int16 y) {
	int16 basketCount = READ_UINT16(_yogiBasketPic);
	for (int16 i = basketCount - 1; i >= 0; i--) {
		if (_yogiState.basketState[i] != 0)
			continue;

		int16 slotX = READ_UINT16(_yogiBasketPic + i * 2 + 0x12);
		int16 slotX2 = slotX + _yogiSpriteStride - 1;
		int16 slotY = READ_UINT16(_yogiBasketPic + i * 2 + 0x42);
		int16 slotY2 = slotY + _yogiSpriteHeight - 1;

		if (x < slotX || x > slotX2 || y < slotY || y > slotY2)
			continue;

		byte *sprite = (i == _yogiState.selected1Slot || i == _yogiState.selected2Slot)
						   ? _yogiHlSprite
						   : _yogiNormalSprite;

		if (_isCDi) {
			if ((int16)readPix(sprite, x - slotX, y - slotY) == 0)
				continue;
		} else if (!getPixel(sprite, x - slotX, y - slotY)) {
			continue;
		}

		return i;
	}

	return -1;
}

void CarnivalEngine::resolveYogiSelection() {
	byte *viewPortA = nullptr;
	byte *pagePic;
	int16 slot;

	if (_isCDi) {
		if (_yogiState.selectionPending == 0)
			return;

		if (_yogiIdleTimeout - kYogiResolveDelay < _intPtr->tickCount)
			return;

		if (_yogiSoundActive != 0)
			return;

		viewPortA = getResolvedPtr(_vPort, 0);
	}

	if (_yogiState.sound1 == _yogiState.sound2) {
		_yogiState.basketState[_yogiState.selected1Slot] = 1;
		_yogiState.basketState[_yogiState.selected2Slot] = 1;
		handleYogiMatch();
		_yogiState.matchCount = 0;
		_yogiState.selectionPending = 0;
	} else if (_isCDi) {
		slot = _yogiState.selected1Slot;
		WRITE_BE_UINT16(_yogiClip + 4, READ_UINT16(_yogiSelectSprite + 0x0A));
		WRITE_BE_UINT16(_yogiClip + 6, READ_UINT16(_yogiSelectSprite + 0x0C));
		WRITE_BE_UINT16(_yogiClip + 0, (uint16)(READ_UINT16(_yogiBasketPic + 0x12 + slot * 2) + READ_UINT16(_yogiBasketPic + 0x0E)));
		WRITE_BE_UINT16(_yogiClip + 2, (uint16)(READ_UINT16(_yogiBasketPic + 0x42 + slot * 2) + READ_UINT16(_yogiBasketPic + 0x10)));
		_clipPtr = _yogiClip;
		pagePic = viewPortPagePic(viewPortA);
		drawPic(viewPortA, pagePic, 0, 0);
		_clipPtr = nullptr;

		playSoundMap(memberAddr(_boothsBoltLib, (int16)READ_UINT16(_yogiBasketPic + 0x9A)));
		waitFrame(_yogiSoundFrames[1] + 5);

		slot = _yogiState.selected2Slot;
		WRITE_BE_UINT16(_yogiClip + 4, READ_UINT16(_yogiSelectSprite + 0x0A));
		WRITE_BE_UINT16(_yogiClip + 6, READ_UINT16(_yogiSelectSprite + 0x0C));
		WRITE_BE_UINT16(_yogiClip + 0, (uint16)(READ_UINT16(_yogiBasketPic + 0x12 + slot * 2) + READ_UINT16(_yogiBasketPic + 0x0E)));
		WRITE_BE_UINT16(_yogiClip + 2, (uint16)(READ_UINT16(_yogiBasketPic + 0x42 + slot * 2) + READ_UINT16(_yogiBasketPic + 0x10)));
		_clipPtr = _yogiClip;
		pagePic = viewPortPagePic(viewPortA);
		drawPic(viewPortA, pagePic, 0, 0);
		_clipPtr = nullptr;

		playSoundMap(memberAddr(_boothsBoltLib, (int16)READ_UINT16(_yogiBasketPic + 0x9C)));
		waitFrame(_yogiSoundFrames[2] + 5);

		_yogiState.matchCount = 0;
		_yogiState.selectionPending = 0;
		_yogiState.selected1Slot = -1;
		_yogiState.selected2Slot = -1;
		_yogiClickReady = 1;
	} else {
		int16 slot1 = _yogiState.selected1Slot;
		_yogiState.matchCount = 0;
		_yogiState.selected1Slot = -1;
		drawBasket(slot1, _yogiNormalSprite);
		_xp->updateDisplay();
		playSoundMapYogi((int32)(int16)READ_UINT16(_yogiBasketPic + 0x9A));
		waitSoundMapYogi();

		int16 slot2 = _yogiState.selected2Slot;
		_yogiState.selectionPending = 0;
		_yogiState.selected2Slot = -1;
		drawBasket(slot2, _yogiNormalSprite);
		_xp->updateDisplay();
		playSoundMapYogi((int32)(int16)READ_UINT16(_yogiBasketPic + 0x9C));
		waitSoundMapYogi();
	}
}

bool CarnivalEngine::handleBasketSelect(int16 x, int16 y) {
	int16 slot = findBasket(x, y);
	if (slot == -1)
		return false;

	if (_yogiState.matchCount == 0) {
		_yogiState.matchCount = 1;
		_yogiState.sound1 = _yogiState.basketSound[slot];
		_yogiState.selected1Slot = slot;

		playSoundMapYogi((int32)(int16)READ_UINT16(_yogiBasketPic + 0x98));
		drawBasket(slot, _yogiHlSprite);
		_xp->updateDisplay();
		waitSoundMapYogi();

		int32 soundId = (int32)((_yogiLevelId << 8) + _yogiState.sound1 + 0xD00);
		playSoundMapYogi(soundId);

	} else {
		if (_yogiState.selectionPending)
			return true;

		if (_yogiState.selected1Slot == slot) {
			// De-select basket...
			_yogiState.matchCount = 0;
			_yogiState.selected1Slot = -1;

			stopSoundYogi();
			playSoundMapYogi((int32)(int16)READ_UINT16(_yogiBasketPic + 0x9A));
			drawBasket(slot, _yogiNormalSprite);
			_xp->updateDisplay();
			waitSoundMapYogi();

		} else {
			_yogiState.selectionPending = 1;
			_yogiState.sound2 = _yogiState.basketSound[slot];
			_yogiState.selected2Slot = slot;

			if (_yogiSoundActive) {
				int16 slotY = READ_UINT16(_yogiBasketPic + slot * 2 + 0x42);
				int16 slotX = READ_UINT16(_yogiBasketPic + slot * 2 + 0x12);
				displayPic(_yogiAnimSprite, slotX + READ_UINT16(_yogiBasketPic + 0x0A), slotY + READ_UINT16(_yogiBasketPic + 0x0C), stFront);
				_xp->updateDisplay();
				waitSoundMapYogi();
			}

			playSoundMapYogi((int32)(int16)READ_UINT16(_yogiBasketPic + 0x98));
			drawBasket(slot, _yogiHlSprite);
			_xp->updateDisplay();
			waitSoundMapYogi();

			int32 soundId = (int32)((_yogiLevelId << 8) + _yogiState.sound2 + 0xD00);
			playSoundMapYogi(soundId);
			waitSoundMapYogi();

			resolveYogiSelection();
		}
	}

	return true;
}

void CarnivalEngine::handleBasketSelectCDi(int16 x, int16 y) {
	byte *viewPortA = getResolvedPtr(_vPort, 0);
	byte *pagePic = viewPortPagePic(viewPortA);
	int16 slot = findBasket(x, y);
	int16 slotX;
	int16 slotY;
	int32 labelIndex;
	uint32 label;

	if (slot == -1) {
		warning("CarnivalEngine::handleBasketSelectCDi(): No basket was found at the click position");
		return;
	}

	slotX = READ_UINT16(_yogiBasketPic + 0x12 + slot * 2);
	slotY = READ_UINT16(_yogiBasketPic + 0x42 + slot * 2);

	if (_yogiState.matchCount == 0) {
		_yogiState.matchCount = 1;
		_yogiState.sound1 = _yogiState.basketSound[slot];
		_yogiState.selected1Slot = slot;

		drawPic(_yogiSelectSprite, pagePic, (int16)(slotX + READ_UINT16(_yogiBasketPic + 0x0E)), (int16)(slotY + READ_UINT16(_yogiBasketPic + 0x10)));
		playSoundMap(memberAddr(_boothsBoltLib, (int16)READ_UINT16(_yogiBasketPic + 0x98)));
		waitFrame(_yogiSoundFrames[0] + 5);

		labelIndex = _yogiLevelId * 16 + _yogiState.sound1;
		if (labelIndex >= 0 && labelIndex < 160) {
			label = kYogiVoiceLabels[labelIndex];
		} else {
			warning("CarnivalEngine::handleBasketSelectCDi(): The voice index is out of range");
			label = 0;
		}

		playYogiRtf(label);
		_yogiSoundActive = 1;
		_yogiClickReady = 1;
		return;
	}

	if (_yogiState.selectionPending != 0)
		return;

	_yogiState.selectionPending = 1;
	_yogiState.sound2 = _yogiState.basketSound[slot];
	_yogiState.selected2Slot = slot;

	if (slot == _yogiState.selected1Slot) {
		if (_yogiSoundActive != 0) {
			if (_dsPlayback != 0)
				stopYogiRtf();

			_yogiSoundActive = 0;
		}

		WRITE_BE_UINT16(_yogiClip + 4, READ_UINT16(_yogiSelectSprite + 0x0A));
		WRITE_BE_UINT16(_yogiClip + 6, READ_UINT16(_yogiSelectSprite + 0x0C));
		WRITE_BE_UINT16(_yogiClip + 0, (uint16)(slotX + READ_UINT16(_yogiBasketPic + 0x0E)));
		WRITE_BE_UINT16(_yogiClip + 2, (uint16)(slotY + READ_UINT16(_yogiBasketPic + 0x10)));
		_clipPtr = _yogiClip;
		drawPic(viewPortA, pagePic, 0, 0);
		_clipPtr = nullptr;

		playSoundMap(memberAddr(_boothsBoltLib, (int16)READ_UINT16(_yogiBasketPic + 0x9A)));
		waitFrame(_yogiSoundFrames[1] + 5);

		_yogiState.matchCount = 0;
		_yogiState.selectionPending = 0;
		_yogiState.selected1Slot = -1;
		_yogiState.selected2Slot = -1;
		_yogiClickReady = 1;
		return;
	}

	if (_yogiSoundActive != 0) {
		drawPic(_yogiAnimSprite, pagePic, (int16)(slotX + READ_UINT16(_yogiBasketPic + 0x0A)), (int16)(slotY + READ_UINT16(_yogiBasketPic + 0x0C)));

		while (_dsPlayback != 0 && !shouldQuit())
			pumpSignals();

		WRITE_BE_UINT16(_yogiClip + 4, READ_UINT16(_yogiAnimSprite + 0x0A));
		WRITE_BE_UINT16(_yogiClip + 6, READ_UINT16(_yogiAnimSprite + 0x0C));
		WRITE_BE_UINT16(_yogiClip + 0, (uint16)(slotX + READ_UINT16(_yogiBasketPic + 0x0A)));
		WRITE_BE_UINT16(_yogiClip + 2, (uint16)(slotY + READ_UINT16(_yogiBasketPic + 0x0C)));
		_clipPtr = _yogiClip;
		drawPic(viewPortA, pagePic, 0, 0);
		_clipPtr = nullptr;
	}

	drawPic(_yogiSelectSprite, pagePic, (int16)(slotX + READ_UINT16(_yogiBasketPic + 0x0E)), (int16)(slotY + READ_UINT16(_yogiBasketPic + 0x10)));
	playSoundMap(memberAddr(_boothsBoltLib, (int16)READ_UINT16(_yogiBasketPic + 0x98)));
	waitFrame(_yogiSoundFrames[0] + 5);

	labelIndex = _yogiLevelId * 16 + _yogiState.sound2;
	if (labelIndex >= 0 && labelIndex < 160) {
		label = kYogiVoiceLabels[labelIndex];
	} else {
		warning("CarnivalEngine::handleBasketSelectCDi(): The voice index is out of range");
		label = 0;
	}

	playYogiRtf(label);
	_yogiSoundActive = 1;
	_intPtr->tickCount = kYogiResolveDelay;
}

void CarnivalEngine::yogiHandleActionButton(int16 x, int16 y) {
	bool didAction = false;
	bool stoppedAnim = false;

	if (_yogiHotSpotCount != 0) {
		_yogiHotSpotCount = 0;
		stoppedAnim = true;
		stopAnimation();
		if (_yogiBlinkTimer2) {
			_xp->killTimer(_yogiBlinkTimer2);
			_yogiBlinkTimer2 = 0;
		}

		yogiUpdateHotSpots(_yogiCursorX, _yogiCursorY);
	}

	Common::Rect helpRect(
		READ_UINT16(_yogiBasketPic + 0x74), READ_UINT16(_yogiBasketPic + 0x78),
		READ_UINT16(_yogiBasketPic + 0x76), READ_UINT16(_yogiBasketPic + 0x7A));

	if (pointInRect(&helpRect, x, y)) {
		didAction = true;
		stopSoundYogi();
		if (_yogiBlinkTimer1) {
			_xp->killTimer(_yogiBlinkTimer1);
			_yogiBlinkTimer1 = 0;
			setYogiColors(0);
		}
		if (!_yogiHotSpotCount && !stoppedAnim) {
			_yogiHotSpotCount = startAnimation(_rtfHandle, _isDemo ? 24 : 29);
			_yogiAnimActive = 0;
		}
	} else {
		Common::Rect exitRect(
			READ_UINT16(_yogiBasketPic + 0x86), READ_UINT16(_yogiBasketPic + 0x8A),
			READ_UINT16(_yogiBasketPic + 0x88), READ_UINT16(_yogiBasketPic + 0x8C));

		if (pointInRect(&exitRect, x, y)) {
			stopSoundYogi();
			setYogiColors(1);
			restoreYogiColors(0);
			_yogiReturnBooth = 6;
			_yogiExitFlag = 1;
		}
	}

	if (handleBasketSelect(x, y))
		didAction = true;

	if (didAction) {
		if (_yogiBlinkTimer1) {
			_xp->killTimer(_yogiBlinkTimer1);
			_yogiBlinkTimer1 = 0;
			restoreYogiColors(0);
		}
		_xp->setInactivityTimer(0x1E);
	}
}

void CarnivalEngine::yogiHandleActionButtonCDi() {
	byte *viewPortA = getResolvedPtr(_vPort, 0);
	int16 didAction = 0;
	int16 x = _yogiQueue[_yogiQueueRead][0];
	int16 y = _yogiQueue[_yogiQueueRead][1];

	Common::Rect helpRect(
		READ_UINT16(_yogiBasketPic + 0x74), READ_UINT16(_yogiBasketPic + 0x78),
		READ_UINT16(_yogiBasketPic + 0x76), READ_UINT16(_yogiBasketPic + 0x7A));

	Common::Rect exitRect(
		READ_UINT16(_yogiBasketPic + 0x86), READ_UINT16(_yogiBasketPic + 0x8A),
		READ_UINT16(_yogiBasketPic + 0x88), READ_UINT16(_yogiBasketPic + 0x8C));

	_yogiQueueCount--;
	_yogiQueueRead++;
	if (_yogiQueueRead == 10)
		_yogiQueueRead = 0;

	if (pointInRect(&helpRect, x, y)) {
		if (_yogiHotSpotCount != 0) {
			stopYogiRtf();
			_yogiHotSpotCount = 0;
			_yogiBlinkTimer1 = 0;
			_yogiBlinkTimer2 = 0;
			_intPtr->tickCount = _yogiIdleTimeout;
		} else {
			didAction = 1;
			_yogiClickReady = 1;

			if (_yogiSoundActive != 0 && _dsPlayback != 0) {
				stopYogiRtf();
				_yogiSoundActive = 0;
			}

			_yogiHotSpotCount = 1;
			_yogiBlinkTimer1 = 0;
			setYogiColors(0);
			_yogiAnimActive = 0;
			_dsTriggerFunction = yogiTriggerCb;
			playYogiRtf(0xBC2A0001);
		}
	} else if (pointInRect(&exitRect, x, y)) {
		if (_yogiHotSpotCount != 0) {
			stopYogiRtf();
		} else if (_yogiSoundActive != 0 && _dsPlayback != 0) {
			stopYogiRtf();
			_yogiSoundActive = 0;
		}

		setYogiColors(1);
		restoreYogiColors(0);
		_yogiReturnBooth = 6;
		_yogiExitFlag = 1;
	} else if (_yogiHotSpotCount != 0) {
		stopYogiRtf();
		_yogiHotSpotCount = 0;
		_yogiBlinkTimer1 = 0;
		_yogiBlinkTimer2 = 0;
		restoreYogiColors(1);
		restoreYogiColors(0);
		_intPtr->tickCount = _yogiIdleTimeout;
	}

	if ((int16)readPix(viewPortPagePic(viewPortA), x, y) != 0) {
		didAction = 1;
		handleBasketSelectCDi(x, y);
	} else {
		_yogiClickReady = 1;
	}

	if (didAction != 0) {
		if (_yogiBlinkTimer1 != 0) {
			_yogiBlinkTimer1 = 0;
			restoreYogiColors(0);
		}

		if (_yogiBlinkTimer2 != 0) {
			_yogiBlinkTimer2 = 0;
			restoreYogiColors(1);
		}

		_intPtr->tickCount = _yogiIdleTimeout;
	}
}

void CarnivalEngine::handleYogiEvent(int16 eventType, uint32 eventData) {
	switch (eventType) {
	case etMouseDown:
		yogiHandleActionButton(_yogiCursorX, _yogiCursorY);
		break;

	case etMouseMove:
		_yogiCursorX = (int16)(eventData >> 16);
		_yogiCursorY = (int16)(eventData & -1);
		yogiUpdateHotSpots(_yogiCursorX, _yogiCursorY);
		break;

	case etTimer: { // 1
		int32 blinkInterval = ((int32)READ_UINT16(_yogiBasketPic + 0x84)) * 1000 / 60;

		if (eventData == _yogiBlinkTimer1) {
			yogiToggleBlinking(0, &_yogiBlinkState1);
			_yogiBlinkTimer1 = _xp->startTimer((int16)blinkInterval);
		} else if (eventData == _yogiBlinkTimer2) {
			yogiToggleBlinking(1, &_yogiBlinkState2);
			_yogiBlinkTimer2 = _xp->startTimer((int16)blinkInterval);
		}

		break;
	}

	case etInactivity:
		if (!_yogiBlinkTimer1) {
			int32 blinkInterval = ((int32)READ_UINT16(_yogiBasketPic + 0x84)) * 1000 / 60;
			_yogiBlinkTimer1 = _xp->startTimer((int16)blinkInterval);
			_yogiBlinkState1 = 0;
			yogiToggleBlinking(0, &_yogiBlinkState1);
		}

		break;

	case etSound:
		if (_yogiHotSpotCount != 0) {
			_yogiHotSpotCount = maintainAudioPlay(1);
			if (_yogiHotSpotCount == 0)
				yogiUpdateHotSpots(_yogiCursorX, _yogiCursorY);
		} else {
			_yogiSoundActive = 0;
		}

		if (_yogiSoundPlaying != 0)
			_yogiSoundPlaying--;

		break;

	case etTrigger:
		_yogiAnimActive++;

		if (_yogiAnimActive == 1) {
			int32 blinkInterval = ((int32)READ_UINT16(_yogiBasketPic + 0x84)) * 1000 / 60;
			_yogiBlinkTimer2 = _xp->startTimer((int16)blinkInterval);
			_yogiBlinkState2 = 0;
			yogiToggleBlinking(1, &_yogiBlinkState2);
		} else if (_yogiAnimActive == 2) {
			_xp->killTimer(_yogiBlinkTimer2);
			_yogiBlinkTimer2 = 0;
			restoreYogiColors(1);
		}

		break;

	default:
		break;
	}
}

void CarnivalEngine::playYogi() {
	_yogiReturnBooth = 16;

	while (!shouldQuit()) {
		if (_isCDi) {
			pumpSignals();
			yogiHandleTimers();
			yogiUpdateHotSpots(_yogiCursorX, _yogiCursorY);

			if (_yogiClickReady != 0 && _yogiQueueCount != 0) {
				_yogiClickReady = 0;
				yogiHandleActionButtonCDi();

				if (_yogiExitFlag != 0)
					break;
			}

			resolveYogiSelection();

			if (_yogiExitFlag != 0)
				break;

			if (_yogiSoundActive != 0 && _dsPlayback == 0)
				_yogiSoundActive = 0;

			continue;
		}

		if (_yogiExitFlag)
			break;

		uint32 eventData = 0;
		int16 eventType = _xp->getEvent(etEmpty, &eventData);

		if (eventType)
			handleYogiEvent(eventType, eventData);

		if (_yogiHotSpotCount != 0) {
			_yogiHotSpotCount = maintainAudioPlay(0);
			if (_yogiHotSpotCount == 0)
				yogiUpdateHotSpots(_yogiCursorX, _yogiCursorY);
		}
	}

	if (shouldQuit())
		_yogiReturnBooth = 0;
}

void CarnivalEngine::cleanUpYogi() {
	if (_yogiScratchBuf.pixelData) {
		_xp->freeMem(_yogiScratchBuf.pixelData);
		_yogiScratchBuf.pixelData = nullptr;
		_yogiScratchBuf.width = 0;
		_yogiScratchBuf.height = 0;
	}

	if (!vSave(&_yogiGlobal, 0x140, "YogiGlobal") && _isCDi)
		warning("CarnivalEngine::cleanUpYogi(): The Yogi global state could not be saved");

	byte yogiSaveBuf[0x9C] = { 0 };
	Common::MemoryWriteStream *yogiStateWriteStream = new Common::MemoryWriteStream(yogiSaveBuf, sizeof(yogiSaveBuf));

	yogiStateWriteStream->writeSint16BE(_yogiState.levelNumber);
	yogiStateWriteStream->writeSint16BE(_yogiState.currentSlot);

	for (int i = 0; i < 10; i++)
		yogiStateWriteStream->writeSint16BE(_yogiState.levelIndex[i]);

	for (int i = 0; i < 10; i++)
		yogiStateWriteStream->writeSint16BE(_yogiState.slotIndex[i]);

	yogiStateWriteStream->writeSint16BE(_yogiState.levelComplete);

	for (int i = 0; i < 24; i++)
		yogiStateWriteStream->writeSint16BE(_yogiState.basketSound[i]);

	for (int i = 0; i < 24; i++)
		yogiStateWriteStream->writeSint16BE(_yogiState.basketState[i]);

	yogiStateWriteStream->writeSint16BE(_yogiState.basketCount);
	yogiStateWriteStream->writeSint16BE(_yogiState.matchCount);
	yogiStateWriteStream->writeSint16BE(_yogiState.selectionPending);
	yogiStateWriteStream->writeSint16BE(_yogiState.selected1Slot);
	yogiStateWriteStream->writeSint16BE(_yogiState.selected2Slot);
	yogiStateWriteStream->writeSint16BE(_yogiState.sound1);
	yogiStateWriteStream->writeSint16BE(_yogiState.sound2);

	// Sanity check: should be exactly 0x9C
	assert(yogiStateWriteStream->pos() == 0x9C);
	delete yogiStateWriteStream;

	if (!vSave(&yogiSaveBuf, 0x9C, "Yogi") && _isCDi)
		warning("CarnivalEngine::cleanUpYogi(): The Yogi state could not be saved");

	unloadYogiResources();
	unloadYogiBgPic();

	if (!_isCDi) {
		_xp->stopCycle();
		_xp->fillDisplay(0, stFront);
		_xp->updateDisplay();
	}
}

int16 CarnivalEngine::yogiGame(int16 prevBooth) {
	int16 savedTimer = 0;

	if (!_isCDi) {
		if (!openBOLTLib(&_yogiBoltLib, &_yogiBoltCallbacks, assetPath("yogi.blt").c_str()))
			return _yogiReturnBooth;

		savedTimer = _xp->setInactivityTimer(30);
	}

	if (initYogi())
		playYogi();

	cleanUpYogi();

	if (!_isCDi) {
		_xp->setInactivityTimer(savedTimer);
		closeBOLTLib(&_yogiBoltLib);
	}

	return _yogiReturnBooth;
}

void CarnivalEngine::swapYogiAllWords() {
	byte *ptr = _boltCurrentMemberEntry->dataPtr;
	if (!ptr)
		return;

	int16 count = (int16)(_boltCurrentMemberEntry->decompSize >> 1);
	for (int16 i = 0; i < count; i++) {
		WRITE_UINT16(ptr, READ_BE_UINT16(ptr));
		ptr += 2;
	}
}

void CarnivalEngine::swapYogiFirstWord() {
	byte *ptr = (byte *)_boltCurrentMemberEntry->dataPtr;
	if (!ptr)
		return;

	WRITE_UINT16(ptr, READ_BE_UINT16(ptr));
}

} // End of namespace Carnival

} // End of namespace Bolt
