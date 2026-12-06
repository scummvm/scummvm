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

bool BoltEngine::initGraphicsCDi() {
	Common::String name;
	int32 ptrOrgDiff = 0;

	openVPath();

	name = csdDevname(2, 1);
	if (name.empty())
		return false;

	_aPath = osOpen(name, 3);
	if (_aPath == -1)
		return false;

	scAtten(_aPath, 0xFF00FF00);

	_intStruct.flipReload = 1;
	_saveBack = 1;

	setCompMode(&_palFlag, &ptrOrgDiff);

	_lctLinkSize = 4;
	_lctLinkOffset = 2;
	_lctSize = 0x1E0;
	_ticksPerSec = 0x3C;

	if (_palFlag != 0) {
		_lctLinkSize = 0x2C;
		_lctLinkOffset = 0x2A;
		_ticksPerSec = 0x32;
		_lctSize = 0x208;
	}

	_compositor->gcOrg(_vPath, 0, 0);

	_fctA = _compositor->dcCrfct(_vPath, 0, 0x15E, 0);
	if (_fctA == -1)
		return false;

	_fctB = _compositor->dcCrfct(_vPath, 1, 0x10, 0);
	if (_fctB == -1)
		return false;

	_lctALink = _compositor->dcCrlct(_vPath, 0, _lctLinkSize, 0);
	if (_lctALink == -1)
		return false;

	_lctA1 = _compositor->dcCrlct(_vPath, 0, _lctSize, 0);
	if (_lctA1 == -1)
		return false;

	_lctA2 = _compositor->dcCrlct(_vPath, 0, _lctSize, 0);
	if (_lctA2 == -1)
		return false;

	_lctBLink = _compositor->dcCrlct(_vPath, 1, _lctLinkSize, 0);
	if (_lctBLink == -1)
		return false;

	_lctB1 = _compositor->dcCrlct(_vPath, 1, _lctSize, 0);
	if (_lctB1 == -1)
		return false;

	_lctB2 = _compositor->dcCrlct(_vPath, 1, _lctSize, 0);
	if (_lctB2 == -1)
		return false;

	_vidSignal = addSignal(videoSigCb, 0);

	if (_bumperOn == 0) {
		if (_compositor->dcLlnk(_vPath, _lctALink, _lctLinkOffset, _lctA2, 0) == -1)
			return false;

		if (_compositor->dcLlnk(_vPath, _lctBLink, _lctLinkOffset, _lctB2, 0) == -1)
			return false;

		if (_compositor->dcFlnk(_vPath, _fctA, _lctALink, 0) == -1)
			return false;

		if (_compositor->dcFlnk(_vPath, _fctB, _lctBLink, 0) == -1)
			return false;
	} else {
		if (_compositor->dcFlnk(_vPath, _fctA, _lctA2, 0) == -1)
			return false;

		if (_compositor->dcFlnk(_vPath, _fctB, _lctB2, 0) == -1)
			return false;
	}

	if (_palFlag != 0) {
		if (_compositor->dcWrli(_vPath, _lctA1, 0x1E0, 0, 0xC0041010) == -1)
			return false;

		if (_compositor->dcWrli(_vPath, _lctA2, 0x1E0, 0, 0xC0041010) == -1)
			return false;
	}

	setICF(0, 0);
	_compositor->dcWrfi(_vPath, _fctA, 8, 0xD8000000);
	_compositor->dcExec(_vPath, _fctA, _fctB);

	_curLctA = _lctA1;
	_visibleLctA = _lctA2;
	_curLctB = _lctB1;
	_visibleLctB = _lctB2;

	_compositor->dcIntl(_vPath, _interlace);
	initCursor();

	return true;
}

void BoltEngine::termGraphics() {
	if (_fctA != 0 && _fctA != -1)
		_compositor->dcDlfct(_vPath, _fctA);

	if (_fctB != 0 && _fctB != -1)
		_compositor->dcDlfct(_vPath, _fctB);

	if (_lctALink != 0 && _lctALink != -1)
		_compositor->dcDllct(_vPath, _lctALink);

	if (_lctA1 != 0 && _lctA1 != -1)
		_compositor->dcDllct(_vPath, _lctA1);

	if (_lctA2 != 0 && _lctA2 != -1)
		_compositor->dcDllct(_vPath, _lctA2);

	if (_lctBLink != 0 && _lctBLink != -1)
		_compositor->dcDllct(_vPath, _lctBLink);

	if (_lctB1 != 0 && _lctB1 != -1)
		_compositor->dcDllct(_vPath, _lctB1);

	if (_lctB2 != 0 && _lctB2 != -1)
		_compositor->dcDllct(_vPath, _lctB2);

	if (_vidSignal != 0) {
		removeSignal(_vidSignal);
		_vidSignal = 0;
	}

	osClose(_vPath);
}

bool BoltEngine::openVPath() {
	Common::String name = csdDevname(3, 1);

	if (name.empty())
		return false;

	_vPath = osOpen(name, 3);
	return _vPath != -1;
}

bool BoltEngine::setCompMode(int16 *palFlag, int32 *ptrOrgDiff) {
	Common::String name = csdDevname(3, 1);
	Common::String params;
	int32 mode = 1;

	if (name.empty())
		return false;

	params = csdDevparam(name);
	if (params.empty())
		return false;

	if (params.contains("TV"))
		mode = 0;

	if (params.contains("625")) {
		*palFlag = 1;
		mode = 0;
	}

	*ptrOrgDiff = _compositor->dcSetcmp(_vPath, mode);
	return *ptrOrgDiff != -1;
}

bool BoltEngine::initColor() {
	int32 index = 0;
	int32 color;
	uint32 low;

	addIntNode(&_fadeIntNode);
	addIntNode(&_cycleIntNode);

	for (color = 0; color <= 0xFF; color++) {
		low = (uint32)color & 0x3F;

		if (low == 0) {
			WRITE_BE_UINT32(_cdiColors + index * sizeof(uint32), 0xC3000000 | (((uint32)color >> 6) & 3));
			index++;
		}

		WRITE_BE_UINT32(_cdiColors + index * sizeof(uint32), ((low << 24) + 0x80000000) | 0x00101010);
		index++;
	}

	_compositor->dcWrfct(_vPath, _fctA, 0x14, 0x104, _cdiColors);

	_cdiLowColor = 0x100;
	_cdiHighColor = 0;

	return true;
}

void BoltEngine::termColor() {
	_fadeIntNode.flags |= 1;
	_fadeStatus = 0;
	_cycleIntNode.flags |= 1;
	_cycleStatus = 0;
}

void BoltEngine::showBumper() {
	_compositor->setErrno(0);

	setICF(0, 0);

	_compositor->dcLlnk(_vPath, _lctALink, _lctLinkOffset, _lctA2, 0);
	_compositor->dcLlnk(_vPath, _lctBLink, _lctLinkOffset, _lctB2, 0);
	_compositor->dcFlnk(_vPath, _fctA, _lctALink, 0);
	_compositor->dcFlnk(_vPath, _fctB, _lctBLink, 0);
}

void BoltEngine::setICF(int16 a, int16 b) {
	_compositor->dcWrfi(_vPath, _fctA, 4, 0xDB000000 | ((uint16)a & 0x3F));
	_compositor->dcWrfi(_vPath, _fctB, 4, 0xDC000000 | ((uint16)b & 0x3F));
}

void BoltEngine::setPlaneTransparency(int16 mix, int16 a, int16 b) {
	uint32 word;

	word = (uint32)(mix == 0 ? 1 : 0) << 0x17;
	word |= 0xC1000000 | (uint32)(a != 0 ? 1 : 0);
	word |= (uint32)(b != 0 ? 1 : 0) << 8;

	_compositor->dcWrli(_vPath, _curLctA, 0, 2, word);
	_compositor->dcWrli(_vPath, _visibleLctA, 0, 2, word);
}

void BoltEngine::fadeICF(int16 a0, int16 a1, int16 b0, int16 b1, int16 steps) {
	uint16 startA = (uint16)a0;
	uint16 endA = (uint16)a1;
	uint16 startB = (uint16)b0;
	uint16 endB = (uint16)b1;
	int32 divisor = (uint16)steps;
	int16 stepA = 0;
	int16 stepB = 0;
	int16 currentA;
	int16 currentB;
	int16 i;

	if (divisor == 0)
		warning("BoltEngine::fadeICF(): The number of steps is zero");

	if (startA < endA) {
		if (divisor != 0)
			stepA = (int16)(((int32)endA - startA + 1) / divisor);
	} else if (startA != endA) {
		if (divisor != 0)
			stepA = (int16)(-((int32)startA - endA + 1) / divisor);
	}

	if (startB < endB) {
		if (divisor != 0)
			stepB = (int16)(((int32)endB - startB + 1) / divisor);
	} else if (startB != endB) {
		if (divisor != 0)
			stepB = (int16)(-((int32)startB - endB + 1) / divisor);
	}

	currentA = (int16)startA;
	currentB = (int16)startB;

	for (i = 0; divisor > i; i++) {
		setICF(currentA, currentB);
		waitFrame(1);
		currentA = (int16)(currentA + stepA);
		currentB = (int16)(currentB + stepB);
	}

	setICF((int16)endA, (int16)endB);
}

void BoltEngine::flipPage() {
	int16 mask = 0;
	int16 flipped = 0;
	int16 savedSaveBack;
	int32 i;
	int32 page;
	byte *viewPort;
	byte *pagePic;
	uint16 flags;
	uint32 word;
	int32 lct;

	while (_flipRequest != 0 && !shouldQuit())
		pumpSignals();

	if (_cursorType == 2) {
		viewPort = _cursorViewPort;

		if (READ_BE_UINT16(viewPort) & 0x0008) {
			if (_cursorVisibleFlag != 0) {
				savedSaveBack = _saveBack;
				_saveBack = 0;

				page = READ_BE_UINT16(viewPort + 8);
				pagePic = _cursorBackSavePic[page];

				WRITE_UINT16(pagePic + 6, READ_UINT16(_cursorPicPtr + 6));
				WRITE_UINT16(pagePic + 8, READ_UINT16(_cursorPicPtr + 8));
				WRITE_UINT16(pagePic + 0x0A, READ_UINT16(_cursorPicPtr + 0x0A));
				WRITE_UINT16(pagePic + 0x0C, READ_UINT16(_cursorPicPtr + 0x0C));

				drawPic(viewPort, pagePic, (int16)(-_cursorXPos), (int16)(-_cursorYPos));

				_cursorBackSaveX[page] = (uint16)_cursorXPos;
				_cursorBackSaveY[page] = (uint16)_cursorYPos;

				drawPic(_cursorPicPtr, viewPort, _cursorXPos, _cursorYPos);

				_saveBack = savedSaveBack;
			} else {
				_cursorBackSaveX[READ_BE_UINT16(_cursorViewPort + 8)] = 0x8300;
			}
		}
	}

	for (i = 0; (int32)READ_BE_UINT16(_viewPortListPtr) > i; i++) {
		viewPort = getResolvedPtr(_viewPortListPtr, 8 + i * 4);
		flags = READ_BE_UINT16(viewPort);

		if (flags & 0x0001) {
			if (flags & 0x0020) {
				if (flags & 0x0008) {
					if (flags & 0x0002)
						mask |= 2;
					else
						mask |= 1;

					page = READ_BE_UINT16(viewPort + 8);
					WRITE_BE_UINT16(viewPort + 0x0A, page);

					page++;
					if (!((int32)READ_BE_UINT16(viewPort + 6) > page))
						page = 0;

					WRITE_BE_UINT16(viewPort + 8, page);
					WRITE_UINT32(viewPort + 0x20, READ_UINT32(viewPort + 0x28 + page * 4));

					pagePic = getResolvedPtr(viewPort, 0x28 + READ_BE_UINT16(viewPort + 0x0A) * 4);
					word = _compositor->busAddress(getResolvedPtr(pagePic, 0x12)) | 0x40000000;
					WRITE_BE_UINT32(viewPort + 0x52, word);

					flags = (flags & 0xFFF7) | 0x0010 | 0x0040;
					WRITE_BE_UINT16(viewPort, flags);

					lct = (flags & 0x0002) ? _curLctB : _curLctA;
					_compositor->dcWrli(_vPath, lct, READ_BE_UINT16(viewPort + 0x0E) * 2, 0, word);

					flipped = 1;
				} else if (flags & 0x0010) {
					lct = (flags & 0x0002) ? _curLctB : _curLctA;
					_compositor->dcWrli(_vPath, lct, READ_BE_UINT16(viewPort + 0x0E) * 2, 0, READ_BE_UINT32(viewPort + 0x52));

					flags = (flags & 0xFFEF) | 0x0040;
					WRITE_BE_UINT16(viewPort, flags);

					flipped = 1;
				}
			} else if (flipped != 0) {
				WRITE_BE_UINT16(viewPort + 0x0A, READ_BE_UINT16(viewPort + 8));
				WRITE_BE_UINT16(viewPort + 8, READ_BE_UINT16(viewPort + 8) + 1);

				if (!(READ_BE_UINT16(viewPort + 6) > READ_BE_UINT16(viewPort + 8)))
					WRITE_BE_UINT16(viewPort + 8, 0);

				WRITE_UINT32(viewPort + 0x20, READ_UINT32(viewPort + 0x28 + READ_BE_UINT16(viewPort + 8) * 4));

				flags = (flags & 0xFFF7) | 0x0040;
				WRITE_BE_UINT16(viewPort, flags);
			}
		} else if (flags & 0x0080) {
			if (flags & 0x0002)
				mask |= 2;
			else
				mask |= 1;

			WRITE_BE_UINT16(viewPort, flags & 0xFF7F);
		}
	}

	if (_flipColorChange != 0) {
		_syncFlip = (byte)mask;
		_flipColorChange = 0;
	} else {
		setLCT(mask);

		if (_fadeStatus & 1)
			_fadeStatus &= 0xFFFD;
	}
}

void BoltEngine::setLCT(int16 mask) {
	int32 previous;

	if (mask & 1) {
		previous = _curLctA;
		_curLctA = _visibleLctA;
		_visibleLctA = previous;
		_compositor->dcLlnk(_vPath, _lctALink, _lctLinkOffset, previous, 0);
	}

	if (mask & 2) {
		previous = _curLctB;
		_curLctB = _visibleLctB;
		_visibleLctB = previous;
		_compositor->dcLlnk(_vPath, _lctBLink, _lctLinkOffset, previous, 0);
	}

	if (mask != 0)
		_flipRequest = 1;
}

void BoltEngine::setFlip(byte *viewPort) {
	WRITE_BE_UINT16(viewPort, READ_BE_UINT16(viewPort) | 0x0008);
}

ViewPortHook BoltEngine::getViewPortHook(byte *viewPort, int offset) {
	uint32 slot = READ_UINT32(viewPort + offset);

	if (slot == 0)
		return nullptr;

	if (!(slot & 0x80000000) || (slot & 0x7FFFFFFF) >= _viewPortHooks.size()) {
		warning("BoltEngine::getViewPortHook(): The hook slot at offset 0x%X does not hold a registered hook", offset);
		return nullptr;
	}

	return _viewPortHooks[slot & 0x7FFFFFFF];
}

ViewPortAddHook BoltEngine::getViewPortAddHook(byte *viewPort, int offset) {
	uint32 slot = READ_UINT32(viewPort + offset);

	if (slot == 0)
		return nullptr;

	if (!(slot & 0x80000000) || (slot & 0x7FFFFFFF) >= _viewPortAddHooks.size()) {
		warning("BoltEngine::getViewPortAddHook(): The hook slot at offset 0x%X does not hold a registered hook", offset);
		return nullptr;
	}

	return _viewPortAddHooks[slot & 0x7FFFFFFF];
}

void BoltEngine::setViewPortHook(byte *viewPort, int offset, ViewPortHook hook) {
	uint32 i;

	if (hook == nullptr) {
		WRITE_UINT32(viewPort + offset, 0);
		return;
	}

	for (i = 0; i < _viewPortHooks.size(); i++) {
		if (_viewPortHooks[i] == hook)
			break;
	}

	if (i == _viewPortHooks.size())
		_viewPortHooks.push_back(hook);

	WRITE_UINT32(viewPort + offset, i | 0x80000000);
}

void BoltEngine::setViewPortAddHook(byte *viewPort, int offset, ViewPortAddHook hook) {
	uint32 i;

	if (hook == nullptr) {
		WRITE_UINT32(viewPort + offset, 0);
		return;
	}

	for (i = 0; i < _viewPortAddHooks.size(); i++) {
		if (_viewPortAddHooks[i] == hook)
			break;
	}

	if (i == _viewPortAddHooks.size())
		_viewPortAddHooks.push_back(hook);

	WRITE_UINT32(viewPort + offset, i | 0x80000000);
}

void BoltEngine::waitFlip() {
	uint16 i;
	uint16 page;
	int16 savedSaveBack;
	byte *viewPort;
	byte *savedClipPtr;
	ViewPortHook hook;

	while (_flipRequest != 0 && !shouldQuit())
		pumpSignals();

	if (_cursorViewPort == nullptr) {
		if (!_cursorViewPortWarned) {
			warning("BoltEngine::waitFlip(): The software cursor view port is not set");
			_cursorViewPortWarned = true;
		}
	} else if (READ_BE_UINT16(_cursorViewPort) & 0x0040) {
		page = READ_BE_UINT16(_cursorViewPort + 8);

		if ((int16)_cursorBackSaveX[page] > (int16)0x8300) {
			savedSaveBack = _saveBack;
			_saveBack = 0;

			drawPic(_cursorBackSavePic[page], _cursorViewPort, (int16)_cursorBackSaveX[page], (int16)_cursorBackSaveY[page]);

			_cursorBackSaveX[READ_BE_UINT16(_cursorViewPort + 8)] = 0x8300;
			_saveBack = savedSaveBack;
		}
	}

	for (i = 0; i < READ_BE_UINT16(_viewPortListPtr); i++) {
		viewPort = getResolvedPtr(_vPort, i * 4);

		if (_saveBack != 0 && (READ_BE_UINT16(viewPort) & 0x0040)) {
			savedClipPtr = _clipPtr;
			_clipPtr = viewPort + 0x46;

			hook = getViewPortHook(viewPort, 0x8A);
			if (hook != nullptr)
				hook(viewPort);

			WRITE_BE_UINT16(viewPort + 0x40 + READ_BE_UINT16(viewPort + 8) * 2, 0);
			WRITE_BE_UINT16(viewPort, READ_BE_UINT16(viewPort) & 0xFFBF);

			_clipPtr = savedClipPtr;
		}
	}
}

void BoltEngine::setPackedColor(uint16 index, uint32 rgb) {
	uint16 offset;

	if (index > 0xFF) {
		warning("BoltEngine::setPackedColor(): The color index %u is out of range", index);
		return;
	}

	if (index < _cdiLowColor)
		_cdiLowColor = index;

	if (index > _cdiHighColor)
		_cdiHighColor = index;

	offset = (uint16)((index + ((uint16)(index + 0x40) >> 6)) << 2);

	WRITE_BE_UINT16(_cdiColors + offset + 2, (uint16)rgb);
	_cdiColors[offset + 1] = (byte)(rgb >> 16);
}

uint32 BoltEngine::getPackedColor(uint16 index) {
	uint16 offset;

	if (index > 0xFF) {
		warning("BoltEngine::getPackedColor(): The color index %u is out of range", index);
		return 0;
	}

	offset = (uint16)((index + ((uint16)(index + 0x40) >> 6)) << 2);

	return READ_BE_UINT32(_cdiColors + offset) & 0x00FFFFFF;
}

void BoltEngine::startFade(byte *colorMap) {
	uint16 savedCycleFlags;
	uint16 count;
	uint16 first;
	uint16 last;
	uint16 color;
	uint16 offset;
	uint16 current;
	uint16 target;
	byte *source;
	byte *work;
	int32 component;

	_fadeStatus &= 0xFFFD;

	while ((_fadeStatus & 1) && !shouldQuit())
		pumpSignals();

	while ((_colorChange & 1) && !shouldQuit())
		pumpSignals();

	savedCycleFlags = _cycleIntNode.flags;
	_cycleIntNode.flags = 1;
	_fadeIntNode.flags = 1;

	count = (uint16)(colorMap[0] >> _fadeShift);
	first = READ_UINT16(colorMap + 2);
	last = READ_UINT16(colorMap + 4);

	if (first > 0xFF || last > 0xFF) {
		warning("BoltEngine::startFade(): The color range %u to %u is out of range", first, last);
		first = MIN<uint16>(first, 0xFF);
		last = MIN<uint16>(last, 0xFF);
	}

	source = colorMap + 6;

	if (count < 2) {
		color = first;

		do {
			offset = (uint16)((color + ((uint16)(color + 0x40) >> 6)) << 2);

			_cdiColors[offset + 1] = source[0];
			_cdiColors[offset + 2] = source[1];
			_cdiColors[offset + 3] = source[2];

			color++;

			if (!(colorMap[1] & 4))
				source += 3;
		} while (color <= last);

		_fadeIntNode.flags = 1;
		_fadeCount = 0;
		_fadeStatus = 0;

		if (first < _cdiLowColor)
			_cdiLowColor = first;

		if (last > _cdiHighColor)
			_cdiHighColor = last;

		if (colorMap[1] & 2)
			_flipColorChange |= 1;
		else
			_colorChange |= 1;
	} else {
		_fadeFirstCol = first;
		_fadeLastCol = last;
		_fadeCount = count;
		_fadeStatus = colorMap[1] | 1;

		work = getResolvedPtr(_viewPortListPtr, 4) + (uint16)(first << 4);
		color = first;

		do {
			offset = (uint16)((color + ((uint16)(color + 0x40) >> 6)) << 2);

			for (component = 0; component < 3; component++) {
				current = (uint16)(_cdiColors[offset + 1 + component] << 8);
				WRITE_UINT16(work + component * 2, current);

				target = (uint16)((source[component] << 8) | 0x80);
				WRITE_UINT16(work + 6 + component * 2, (uint16)(int16)(((int32)target - (int32)current) / (int16)count));
			}

			source += 3;
			WRITE_UINT16(work + 0x0C, color);
			work += 0x10;

			if (colorMap[1] & 4)
				source -= 3;

			color++;
		} while ((int16)color <= (int16)last);

		_fadeIntNode.flags &= 0xFFFE;
	}

	_cycleIntNode.flags = savedCycleFlags;
}

void BoltEngine::doFadeInt() {
	byte *work;
	uint16 color;
	uint16 red;
	uint16 green;
	uint16 blue;
	uint32 rgb;
	int16 index;
	uint16 offset;

	if (_fadeStatus & 2)
		return;

	work = getResolvedPtr(_viewPortListPtr, 4);
	color = _fadeFirstCol;
	work += (uint16)(_fadeFirstCol << 4);

	do {
		red = (uint16)(READ_UINT16(work) + READ_UINT16(work + 6));
		WRITE_UINT16(work, red);
		green = (uint16)(READ_UINT16(work + 2) + READ_UINT16(work + 8));
		WRITE_UINT16(work + 2, green);
		blue = (uint16)(READ_UINT16(work + 4) + READ_UINT16(work + 0x0A));
		WRITE_UINT16(work + 4, blue);

		rgb = ((uint32)(red & 0xFF00) << 8) | (green & 0xFF00) | ((blue >> 8) & 0xFF);

		index = (int16)READ_UINT16(work + 0x0C);
		if (index > 0xFF)
			return;

		if (index < 0) {
			warning("BoltEngine::doFadeInt(): The color index %d is negative", index);
			return;
		}

		offset = (uint16)((index + ((uint16)(index + 0x40) >> 6)) << 2);
		WRITE_BE_UINT16(_cdiColors + offset + 2, (uint16)rgb);
		_cdiColors[offset + 1] = (byte)(rgb >> 16);

		work += 0x10;
		color++;
	} while ((int16)color <= (int16)_fadeLastCol);

	if (_fadeFirstCol < _cdiLowColor)
		_cdiLowColor = _fadeFirstCol;

	if (_fadeLastCol > _cdiHighColor)
		_cdiHighColor = _fadeLastCol;

	_colorChange |= 1;

	_fadeCount--;
	if (_fadeCount == 0) {
		_fadeIntNode.flags |= 1;
		_fadeStatus &= 0xFFFE;
	}
}

void BoltEngine::changeColorsImm() {
	uint16 start;
	uint16 end;

	if (_cdiHighColor >= _cdiLowColor) {
		start = (uint16)((_cdiLowColor >> 6) + 1 + _cdiLowColor);
		end = (uint16)((_cdiHighColor >> 6) + 1 + _cdiHighColor);

		_compositor->dcWrfct(_vPath, _fctA, start + 0x14, end - start + 1, _cdiColors + start * sizeof(uint32));

		_cdiLowColor = 0x100;
		_cdiHighColor = 0;
	}
}

void BoltEngine::startCycleCDi(byte *cycleSet, int16 flag) {
	int32 i;

	if (cycleSet == nullptr) {
		warning("BoltEngine::startCycleCDi(): The cycle set is missing");
		return;
	}

	_cycleIntNode.flags |= 1;
	_cyclePtr = cycleSet;

	for (i = 0; i <= 3; i++) {
		if (READ_UINT16(_cyclePtr + i * 2) != 0)
			_cycleNext[i] = getResolvedPtr(_cyclePtr, 8 + i * 4);

		_cycleTime[i] = 0;
	}

	_cycleStatus = (uint16)(flag | 1);
	_cycleIntNode.flags &= 0xFFFE;
}

void BoltEngine::doCycleInt() {
	byte *record;
	byte *entry;
	byte *workTable;
	byte carry[4];
	byte previous[4];
	uint16 status;
	uint16 first;
	uint16 last;
	uint16 color;
	uint16 count;
	int16 slot;
	int16 k;
	int16 e;
	int16 index;

	for (slot = 0; slot < 4; slot++) {
		if (_cyclePtr == nullptr)
			return;

		status = READ_UINT16(_cyclePtr + slot * 2);
		if (status == 0)
			continue;

		_cycleTime[slot]--;
		if (_cycleTime[slot] > 0)
			continue;

		record = _cycleNext[slot];
		if (record == nullptr) {
			warning("BoltEngine::doCycleInt(): The cycle slot %d has no record", slot);
			continue;
		}

		if (status == 1) {
			_cycleTime[slot] = (int16)((uint16)record[4] >> _fadeShift);

			first = READ_UINT16(record);
			last = READ_UINT16(record + 2);

			if (first > 0xFF || last > 0xFF) {
				warning("BoltEngine::doCycleInt(): The color range %u to %u is out of range", first, last);
				continue;
			}

			if (record[5] != 0) {
				if (first < _cdiLowColor)
					_cdiLowColor = first;

				memcpy(carry, _cdiColors + (first + ((uint16)(first + 0x40) >> 6)) * 4, 4);

				if (last > _cdiHighColor)
					_cdiHighColor = last;

				for (k = (int16)last; k >= (int16)first; k--) {
					entry = _cdiColors + (k + ((uint16)(k + 0x40) >> 6)) * 4;
					memcpy(previous, entry, 4);
					memcpy(entry + 1, carry + 1, 3);
					memcpy(carry, previous, 4);
				}

				_colorChange |= 1;

				if (_fadeStatus & 1) {
					workTable = getResolvedPtr(_viewPortListPtr, 4);
					count = READ_BE_UINT16(_viewPortListPtr + 2);

					for (e = 0; e < (int16)count; e++) {
						index = (int16)READ_UINT16(workTable + 0x0C);

						if (index >= (int16)first && index <= (int16)last) {
							index--;
							if (index < (int16)first)
								index = (int16)last;

							WRITE_UINT16(workTable + 0x0C, (uint16)index);
						}

						workTable += 0x10;
					}
				}
			} else {
				if (last > _cdiHighColor)
					_cdiHighColor = last;

				memcpy(carry, _cdiColors + (last + ((uint16)(last + 0x40) >> 6)) * 4, 4);

				if (first < _cdiLowColor)
					_cdiLowColor = first;

				for (k = (int16)first; k <= (int16)last; k++) {
					entry = _cdiColors + (k + ((uint16)(k + 0x40) >> 6)) * 4;
					memcpy(previous, entry, 4);
					memcpy(entry + 1, carry + 1, 3);
					memcpy(carry, previous, 4);
				}

				_colorChange |= 1;

				if (_fadeStatus & 1) {
					workTable = getResolvedPtr(_viewPortListPtr, 4);
					count = READ_BE_UINT16(_viewPortListPtr + 2);

					for (e = 0; e < (int16)count; e++) {
						index = (int16)READ_UINT16(workTable + 0x0C);

						if (index >= (int16)first && index <= (int16)last) {
							index++;
							if (index > (int16)last)
								index = (int16)first;

							WRITE_UINT16(workTable + 0x0C, (uint16)index);
						}

						workTable += 0x10;
					}
				}
			}
		} else if (status == 2) {
			for (;;) {
				color = READ_UINT16(record);

				if (color > 0xFF) {
					warning("BoltEngine::doCycleInt(): The color index %u is out of range", color);
				} else {
					entry = _cdiColors + (color + ((uint16)(color + 0x40) >> 6)) * 4;
					entry[1] = record[3];
					entry[2] = record[4];
					entry[3] = record[5];

					if (color < _cdiLowColor)
						_cdiLowColor = color;

					if (color > _cdiHighColor)
						_cdiHighColor = color;
				}

				record += 6;

				if ((int16)READ_UINT16(record) < 0) {
					record = getResolvedPtr(_cyclePtr, 8 + slot * 4);

					if (record == nullptr) {
						warning("BoltEngine::doCycleInt(): The cycle slot %d has no first record", slot);
						return;
					}

					break;
				}

				if (record[2] != 0)
					break;
			}

			_cycleNext[slot] = record;
			_cycleTime[slot] = (int16)(int8)record[2];
			_colorChange |= 1;
		}
	}
}

void BoltEngine::doCycleIntCb() {
	((BoltEngine *)g_engine)->doCycleInt();
}

void BoltEngine::shiftColorMapCDi(byte *colorMap, int16 delta) {
	WRITE_UINT16(colorMap + 2, (uint16)(READ_UINT16(colorMap + 2) + delta));
	WRITE_UINT16(colorMap + 4, (uint16)(READ_UINT16(colorMap + 4) + delta));
}

void BoltEngine::initVPGroup() {
	int32 i;
	byte *viewPort;
	byte *pagePic;
	uint32 word;
	int32 lct;

	for (i = 0; (int32)READ_BE_UINT16(_viewPortListPtr) > i; i++) {
		viewPort = getResolvedPtr(_viewPortListPtr, 8 + i * 4);

		if (READ_BE_UINT16(viewPort) & 0x0020) {
			pagePic = getResolvedPtr(viewPort, 0x28 + READ_BE_UINT16(viewPort + 0x0A) * 4);
			word = _compositor->busAddress(getResolvedPtr(pagePic, 0x12)) | 0x40000000;
			WRITE_BE_UINT32(viewPort + 0x52, word);

			lct = (READ_BE_UINT16(viewPort) & 0x0002) ? _curLctB : _curLctA;
			_compositor->dcPwrlct(_vPath, lct, READ_BE_UINT16(viewPort + 0x0E), 0, 1, 8, viewPort + 0x52);

			lct = (READ_BE_UINT16(viewPort) & 0x0002) ? _visibleLctB : _visibleLctA;
			_compositor->dcPwrlct(_vPath, lct, READ_BE_UINT16(viewPort + 0x0E), 0, 1, 8, viewPort + 0x52);
		}
	}

	_compositor->dcWrfct(_vPath, _fctA, 0, 0x10, _viewPortListPtr + 0x28);
	_compositor->dcWrfct(_vPath, _fctB, 0, 0x10, _viewPortListPtr + 0x68);
	_compositor->dcWrli(_vPath, _lctA1, 0, 6, 0x60000000);
	_compositor->dcWrli(_vPath, _lctA2, 0, 6, 0x60000000);
	_compositor->dcSsig(_vPath, _vidSignal, 0);
}

void BoltEngine::termVPGroup() {
}

void BoltEngine::termViewPortList() {
	_fadeIntNode.flags |= 1;
	_fadeStatus = 0;
	_cycleIntNode.flags |= 1;
	_cycleStatus = 0;
	_viewPortListPtr = nullptr;
	_vPort = nullptr;

	termDefault();
}

void BoltEngine::initVPGroupCb() {
	((BoltEngine *)g_engine)->initVPGroup();
}

void BoltEngine::termVPGroupCb() {
	((BoltEngine *)g_engine)->termVPGroup();
}

void BoltEngine::termViewPortListCb() {
	((BoltEngine *)g_engine)->termViewPortList();
}

void BoltEngine::doFadeIntCb() {
	((BoltEngine *)g_engine)->doFadeInt();
}

bool BoltEngine::initCursor() {
	int32 i;

	if (_compositor->gcHide(_vPath) == -1)
		return false;

	if (_compositor->gcOrg(_vPath, 0, 0) == -1)
		return false;

	if (_compositor->gcPos(_vPath, -100, -100) == -1)
		return false;

	if (_compositor->gcBlnk(_vPath, 0x70) == -1)
		return false;

	if (_compositor->gcCol(_vPath, 0xFFFFFFFF) == -1)
		return false;

	_cursorXPos = 0;
	_cursorYPos = 0;

	for (i = 0; i <= 2; i++)
		_cursorBackSaveX[i] = 0x8300;

	_cursorType = 0;
	_cursorVisibleFlag = 0;

	return true;
}

void BoltEngine::termCursor() {
	int32 i;

	_compositor->gcHide(_vPath);

	for (i = 0; i <= 2; i++) {
		if (_cursorBackSavePic[i] != nullptr) {
			WRITE_UINT16(_cursorBackSavePic[i] + 0x0A, kMaxCursorWidth);
			WRITE_UINT16(_cursorBackSavePic[i] + 0x0C, kMaxCursorHeight);
			freePic(_cursorBackSavePic[i]);
			_cursorBackSavePic[i] = nullptr;
		}
	}

	_cursorType = 0;
}

bool BoltEngine::setUpCursor(byte *pic, byte *viewPort, int16 type) {
	byte *page;
	byte *pixels;
	byte pattern[16 * sizeof(uint16)];
	uint16 row;
	uint16 mask;
	uint16 bits;
	int32 i;
	int32 j;

	if (pic == nullptr || viewPort == nullptr)
		return false;

	if (type == 1) {
		_cursorXOff = 0;
		_cursorYOff = (_palFlag != 0) ? 0x15 : 1;

		page = getResolvedPtr(viewPort, 0x20);
		_cursorXOff = (int16)(_cursorXOff - (int16)READ_UINT16(page + 6));
		_cursorYOff = (int16)(_cursorYOff - (int16)READ_UINT16(page + 8));

		pixels = getResolvedPtr(pic, 0x12);

		for (row = 0; row < 16; row++) {
			bits = 0;
			mask = 0x8000;

			do {
				if (*pixels++ != 0)
					bits |= mask;

				mask >>= 1;
			} while (mask != 0);

			WRITE_BE_UINT16(pattern + row * 2, bits);
			pixels += READ_UINT16(pic + 0x0A) - 16;
		}

		if (_compositor->gcPtn(_vPath, -2 * (int16)READ_UINT16(pic + 6), -2 * (int16)READ_UINT16(pic + 8), 0x20, 0x20, 0, pattern) == -1)
			return false;

		cursorPos(_cursorXPos, _cursorYPos);

		if (_cursorVisibleFlag != 0)
			_compositor->gcShow(_vPath);

		_cursorType = 1;
		return false;
	}

	if (_cursorType == 1 && _cursorVisibleFlag != 0)
		_compositor->gcHide(_vPath);

	if (kMaxCursorWidth < READ_UINT16(pic + 0x0A))
		return false;

	if (kMaxCursorHeight < READ_UINT16(pic + 0x0C))
		return false;

	if (READ_BE_UINT16(viewPort + 6) > ARRAYSIZE(_cursorBackSavePic)) {
		warning("BoltEngine::setUpCursor(): The view port has %u pages", READ_BE_UINT16(viewPort + 6));
		return false;
	}

	for (i = 0; (int32)READ_BE_UINT16(viewPort + 6) > i; i++) {
		if (_cursorBackSavePic[i] == nullptr) {
			_cursorBackSavePic[i] = allocPic(kMaxCursorWidth, kMaxCursorHeight, 1);

			if (_cursorBackSavePic[i] == nullptr) {
				for (j = 0; j <= 2; j++) {
					if (_cursorBackSavePic[j] != nullptr) {
						freePic(_cursorBackSavePic[j]);
						_cursorBackSavePic[j] = nullptr;
					}
				}

				return false;
			}
		}
	}

	_cursorViewPort = viewPort;
	_cursorPicPtr = pic;
	WRITE_UINT16(pic, READ_UINT16(pic) | 0x0001);
	_cursorType = 2;

	return true;
}

byte *BoltEngine::allocPic(int16 width, int16 height, int16 flags) {
	byte *pic = (byte *)_xp->allocMem(0x18 + (uint32)(uint16)width * (uint16)height);

	if (pic == nullptr)
		return nullptr;

	WRITE_UINT16(pic, (uint16)flags);
	pic[2] = 0xFF;
	pic[3] = 0xFF;
	pic[4] = 0;
	pic[5] = 8;
	WRITE_UINT16(pic + 6, 0);
	WRITE_UINT16(pic + 8, 0);
	WRITE_UINT16(pic + 0x0A, (uint16)width);
	WRITE_UINT16(pic + 0x0C, (uint16)height);
	WRITE_UINT32(pic + 0x0E, 0);
	setResolvedPtr(pic, 0x12, pic + 0x18);
	WRITE_UINT16(pic + 0x16, 0);

	return pic;
}

void BoltEngine::freePic(byte *pic) {
	if (pic != nullptr)
		_xp->freeMem(pic);
}

bool BoltEngine::cursorColor(int32 color, int32 blink) {
	if (_compositor->gcBlnk(_vPath, blink) == -1)
		return false;

	if (_compositor->gcCol(_vPath, (uint32)color) == -1)
		return false;

	return true;
}

bool BoltEngine::cursorPos(int16 x, int16 y) {
	if (_cursorType == 1) {
		if (_compositor->gcPos(_vPath, 2 * (_cursorXOff + x), 2 * (_cursorYOff + y)) == -1)
			return false;
	}

	_cursorXPos = x;
	_cursorYPos = y;

	return true;
}

bool BoltEngine::hideCursor() {
	if (_cursorType == 1) {
		if (_compositor->gcHide(_vPath) == -1)
			return false;
	}

	_cursorVisibleFlag = 0;
	return true;
}

bool BoltEngine::showCursor() {
	if (_cursorType == 1) {
		if (_compositor->gcShow(_vPath) == -1)
			return false;
	}

	_cursorVisibleFlag = 1;
	return true;
}

} // End of namespace Bolt
