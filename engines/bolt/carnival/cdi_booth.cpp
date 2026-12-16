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

namespace Bolt {

namespace Carnival {

struct BoothRtfFile {
	const char *name;
	uint16 id;
};

static const BoothRtfFile kBoothRtfFiles[6] = {
	{ "huckbooth.rtf", CDI_RTF_ID_HUCK_BOOTH },
	{ "fredbooth.rtf", CDI_RTF_ID_FRED_BOOTH },
	{ "scoobybooth.rtf", CDI_RTF_ID_SCOOBY_BOOTH },
	{ "yogibooth.rtf", CDI_RTF_ID_YOGI_BOOTH },
	{ "georgebooth.rtf", CDI_RTF_ID_GEORGE_BOOTH },
	{ "topcatbooth.rtf", CDI_RTF_ID_TOPCAT_BOOTH }
};

bool CarnivalEngine::ccReadController(int16 code, ControllerRecord *record) {
	bool result = readController(code, record);

	if (record->direction != -1 || ((record->buttonA | record->buttonB) & 1)) {
		_idleCounter = 0;

		if (_screenSaverOn) {
			_screenSaverOn = 0;
			setICF(0x3F, 0x3F);
			cursorColor(_currentCursorColor, CDI_CURSOR_BLINK);
		}
	}

	return result;
}

byte *CarnivalEngine::viewPortPagePic(byte *viewPort) {
	return getResolvedPtr(viewPort, CDI_VIEWPORT_PAGE_PICS + READ_BE_UINT16(viewPort + CDI_VIEWPORT_SHOWN_PAGE) * 4);
}

void CarnivalEngine::setDsCallbacks(DsEventFunc callback) {
	_dsEorFunction = callback;
	_dsAbortFunction = callback;
	_dsErrorFunction = callback;
}

bool CarnivalEngine::openRtf(DsFile *file, const Common::String &name, uint16 id, byte *header, byte *firstMap, byte *secondMap, DsBufferSet *bufferSet) {
	if (!_dsInitialized) {
		warning("CarnivalEngine::openRtf(): The disc stream is not initialized");
		return false;
	}

	if (dsOpen(file, name, id, header, 1) == -1) {
		warning("CarnivalEngine::openRtf(): The file %s could not be opened", name.c_str());
		return false;
	}

	if (dsPreloadRtrMap(file, (int32)((uint32)id << 16), firstMap, 1) == -1) {
		warning("CarnivalEngine::openRtf(): The first RTR map of %s could not be loaded", name.c_str());
		dsClose(file);
		return false;
	}

	if (secondMap != nullptr && dsPreloadRtrMap(file, (int32)(((uint32)id << 16) + 1), secondMap, 1) == -1) {
		warning("CarnivalEngine::openRtf(): The second RTR map of %s could not be loaded", name.c_str());
		dsClose(file);
		return false;
	}

	dsBufferSetInit(bufferSet, nullptr, nullptr, nullptr);
	return true;
}

void CarnivalEngine::closeRtf(DsFile *file) {
	if (file->tag == kDsFileTag)
		dsClose(file);
}

bool CarnivalEngine::openHelpRtf(DsFile *file, const Common::String &name, uint16 id, byte **header, byte **rtrm, DsBufferSet *bufferSet, DsEventFunc callback) {
	*header = (byte *)_xp->allocMem(0x800);
	*rtrm = (byte *)_xp->allocMem(0x800);

	if (*header == nullptr || *rtrm == nullptr || !openRtf(file, name, id, *header, *rtrm, nullptr, bufferSet)) {
		if (*rtrm != nullptr)
			_xp->freeMem(*rtrm);

		if (*header != nullptr)
			_xp->freeMem(*header);

		*rtrm = nullptr;
		*header = nullptr;
		return false;
	}

	setDsCallbacks(callback);
	return true;
}

void CarnivalEngine::closeHelpRtf(DsFile *file, uint16 id, byte **header, byte **rtrm) {
	if (_dsPlayback)
		dsAbort();

	setDsCallbacks(nullptr);

	dsDumpRtrMap(file, (int32)((uint32)id << 16));
	_xp->freeMem(*rtrm);
	*rtrm = nullptr;

	closeRtf(file);
	_xp->freeMem(*header);
	*header = nullptr;
}

void CarnivalEngine::displayBoothCDi() {
	byte *viewPortA = getResolvedPtr(_vPort, 0);
	byte *viewPortB = getResolvedPtr(_vPort, 4);
	byte *pagePic;
	byte *pagePicB;
	int16 framesPerSecond = _palFlag ? 50 : 60;
	int16 aborted;
	int16 i;

	setUpViewPort(viewPortA, nullptr, nullptr, setUpFillRectCb, nullptr, restoreFillRectCb);
	setUpViewPort(viewPortB, nullptr, nullptr, setUpFillRectCb, nullptr, restoreFillRectCb);

	if (_doTitleOpen) {
		_rlaLabels[0] = 0xBA160002;
		_rlaWords[0] = 7;
		_rlaLabels[1] = 0xBA160003;
		_rlaWords[1] = 0x5E;
		_rlaLabels[2] = 0xBA160004;
		_rlaWords[2] = 0x5E;

		initRla("title.rtf", CDI_RTF_ID_TITLE, 0, 3, _rlaLabels, _rlaWords, 2);
		aborted = doRla(0xBA160000, nullptr);

		if (aborted == 1) {
			termRla();
			fillPic(viewPortA, 0);
			drawPic(_boothPlaneAPic, viewPortA, 0, 0);
			startFade(_boothPlaneAMap);
		} else {
			termRla();
			setICF(0x3F, 0);
			waitFrame(1);
			setPlaneTransparency(1, 1, 1);
			fadeICF(0x3F, 0, 0, 0x3F, framesPerSecond / 2);

			pagePic = viewPortPagePic(viewPortA);
			fillPic(pagePic, 0);
			setICF(0x3F, 0x3F);
			setPlaneTransparency(0, 1, 1);
			fillPic(viewPortA, 0);
			drawPic(_boothPlaneAPic, viewPortA, 0, 0);
			startFade(_boothPlaneAMap);
			startFade(_boothPalCycleData);
		}

		setPackedColor(0, 0xFF00);
		setFlip(viewPortA);
		flipPage();
		waitFlip();
		_doTitleOpen = 0;
	} else if ((uint16)_prevBooth > 2 && (uint16)_prevBooth <= 9) {
		pagePic = viewPortPagePic(viewPortA);
		fillPic(pagePic, 0);
		setPackedColor(0, 0xFF00);

		for (i = 1; i <= 0x7F; i++)
			setPackedColor(i, getPackedColor(i + 0x80));

		changeColorsImm();

		pagePic = viewPortPagePic(viewPortA);
		pagePicB = viewPortPagePic(viewPortB);
		drawPic(pagePicB, pagePic, 0, 0);

		drawPic(_boothPlaneBPic, pagePicB, 0, 0);
		startFade(_boothPalCycleData);
		changeColorsImm();
		setICF(0x3F, 0);
		waitFrame(1);
		setPlaneTransparency(1, 1, 1);
		fadeICF(0x3F, 0, 0, 0x3F, framesPerSecond / 10);

		if (_currentBoothScene == 9) {
			drawPic(_boothPlaneAPic, viewPortA, 0, 0);
		} else {
			pagePic = viewPortPagePic(viewPortA);
			fillPic(pagePic, 0);
		}

		startFade(_boothPlaneAMap);
		setPackedColor(0, 0xFF00);
		setFlip(viewPortA);
		flipPage();
		waitFlip();
		setPlaneTransparency(0, 1, 1);
		setICF(0x3F, 0x3F);
	} else {
		fillPic(viewPortA, 0);
		drawPic(_boothPlaneBPic, viewPortB, 0, 0);
		startFade(_boothPlaneAMap);
		startFade(_boothPalCycleData);
		setPackedColor(0, 0xFF00);
		setFlip(viewPortA);
		setFlip(viewPortB);
		flipPage();
		waitFlip();
	}
}

void CarnivalEngine::boothInt() {
	int16 i;

	ccReadController(8, &_boothPacket);

	if (_boothInputEnabled) {
		_cursorX = (int16)(_cursorX + _boothPacket.deltaX);
		_cursorY = (int16)(_cursorY + _boothPacket.deltaY);
		clampCursor(&_cursorX, &_cursorY);
		cursorPos(_cursorX, _cursorY);

		for (i = 0; i < _boothNumHotspots; i++) {
			if (!pointInRect(&_boothHotspotDescs[i], _cursorX, _cursorY))
				continue;

			if ((i == 1 || i == 0) && _keyLeft)
				continue;

			if (i == 7 && _keyRight)
				continue;

			if (i == 6 && _keyUp)
				continue;

			if (i == 5 && _keyDown)
				continue;

			if (i == 2 && _helpPlaying)
				continue;

			if (i == 3 && _keyEnter)
				continue;

			if (!(i == 2 && _helpFlag))
				setColors(i);

			if (_boothIsHovering && _hoveredHotspot != i) {
				if (!(_hoveredHotspot == 2 && _helpPlaying) && !(_hoveredHotspot == 2 && _helpFlag))
					restoreColors(_hoveredHotspot);
			}

			_hoveredHotspot = i;
			_boothIsHovering = 1;
			break;
		}

		if (_boothIsHovering && !pointInRect(&_boothHotspotDescs[_hoveredHotspot], _cursorX, _cursorY)) {
			_boothIsHovering = 0;

			if (!(_hoveredHotspot == 2 && _helpPlaying) && !(_hoveredHotspot == 2 && _helpFlag))
				restoreColors(_hoveredHotspot);
		}

		if (_keyLeft || _keyRight || _keyUp || _keyDown || _keyEnter) {
			if (_intPtr->tickCount <= 0) {
				if (_keyReleased) {
					_keyReleased = 0;

					if (_keyLeft) {
						restoreColors(0);
						restoreColors(1);
					} else if (_keyRight) {
						restoreColors(7);
					} else if (_keyUp) {
						restoreColors(6);
					} else if (_keyDown) {
						restoreColors(5);
					} else {
						restoreColors(3);
					}
				} else {
					_keyReleased = 1;

					if (_keyLeft) {
						setColors(0);
						setColors(1);
					} else if (_keyRight) {
						setColors(7);
					} else if (_keyUp) {
						setColors(6);
					} else if (_keyDown) {
						setColors(5);
					} else {
						setColors(3);
					}
				}

				_intPtr->tickCount = _boothBlinkFrames;
			}
		}

		if (!_helpPlaying && _intPtr->tickCount <= 0) {
			if (!_helpFlag) {
				_helpFlag = 1;
				_intPtr->frameCount = _boothHelpToSpeechFrames;
				_intPtr->frameStep = 0xFFFF;
			}

			if (_helpBlinkPhase) {
				_helpBlinkPhase = 0;
				restoreColors(2);

				if (_currentBoothScene == 9)
					restoreColors(8);
			} else {
				_helpBlinkPhase = 1;
				setColors(2);

				if (_currentBoothScene == 9)
					setColors(8);
			}

			_intPtr->tickCount = _boothBlinkFrames;
		}
	}

	if ((_boothPacket.buttonA & 1) || (_boothPacket.buttonB & 1)) {
		_boothClick = 1;

		if (_helpPlaying && _hoveredHotspot == 2)
			_boothClick = 0;

		if (_boothIsHovering)
			_boothResult = _hoveredHotspot;
	}
}

void CarnivalEngine::boothEventLoopCDi() {
	_intPtr->tickCount = _boothIdleToHelpFrames;
	_intPtr->tickStep = -1;

	while (!shouldQuit()) {
		pumpSignals();

		if (_boothClick) {
			_boothClick = 0;

			if (_boothIsHovering && handleButtonPressCDi()) {
				hideCursor();
				return;
			}
		}

		if (_helpPlaying || _playingSodAudio)
			continue;

		if (_intPtr->frameCount != 0 || _sodAborted || _firstBoothDone)
			continue;

		_playingSodAudio = 1;
		_firstBoothDone++;

		initRla("mainbooth.rtf", CDI_RTF_ID_MAIN_BOOTH,0xBA79000B, 0, _rlaLabels, _rlaWords, 0);
		doRla(0xBA840000, &_boothPacket);
		termRla();

		_playingSodAudio = 0;
	}
}

int16 CarnivalEngine::handleButtonPressCDi() {
	byte *viewPortA = getResolvedPtr(_vPort, 0);
	byte *viewPortB = getResolvedPtr(_vPort, 4);
	byte *pagePic;
	const BoothRtfFile *rtfFile;
	uint32 doorNav;
	int16 aborted;
	int16 steps;

	if (_currentBoothScene == 9) {
		switch (_boothResult) {
		case 0:
		case 1:
			_helpFlag = 0;
			restoreColors(2);
			restoreColors(8);
			return 1;

		case 2:
			_sodAborted = 1;
			_helpPlaying = 1;
			setColors(2);
			restoreColors(8);

			initRla("mainbooth.rtf", CDI_RTF_ID_MAIN_BOOTH,0xBA790008, 0, _rlaLabels, _rlaWords, 0);
			_tourStep = 0;
			_dsTriggerFunction = mainEntranceHelpBlinkCb;
			doRla(0xBA810000, &_boothPacket);
			_dsTriggerFunction = nullptr;
			termRla();

			if (_boothResult != 0)
				restoreColors(0);

			if (_boothResult != 1)
				restoreColors(1);

			if (_boothResult != 7)
				restoreColors(7);

			if (_boothResult != 2) {
				restoreColors(2);
				restoreColors(8);
			}

			if (_boothResult != 5)
				restoreColors(5);

			if (_boothResult != 6)
				restoreColors(6);

			_keyReleased = 0;
			_keyLeft = 0;
			_keyRight = 0;
			_keyUp = 0;
			_keyDown = 0;
			_helpFlag = 0;
			_helpPlaying = 0;
			restoreColors(2);
			restoreColors(8);
			_intPtr->tickCount = _boothIdleToHelpFrames;
			return 0;

		case 3:
		case 4:
			_sodAborted = 1;
			_boothInputEnabled = 0;
			hideCursor();
			_boothIntNode.flags |= 1;
			restoreColors(2);
			restoreColors(8);

			pagePic = viewPortPagePic(viewPortA);
			fillPic(pagePic, 0);

			doorNav = (_boothResult == 3) ? _leftDoorNavTable[_lettersWon % 3] : _rightDoorNavTable[_lettersWon % 3];

			initRla("mainbooth.rtf", CDI_RTF_ID_MAIN_BOOTH,0xBA790000 | doorNav, 0, _rlaLabels, _rlaWords, 0);
			doRla((CDI_RTF_ID_MAIN_BOOTH + doorNav) << 16, nullptr);

			termRla();
			fillPic(viewPortA, 0);
			drawPic(_boothPlaneAPic, viewPortA, 0, 0);
			startFade(_boothPlaneAMap);
			setPackedColor(0, 0xFF00);
			setFlip(viewPortA);
			flipPage();
			waitFlip();

			_intPtr->tickCount = _boothIdleToHelpFrames;
			_helpFlag = 0;
			_boothIntNode.flags &= 0xFFFE;
			showCursor();
			_boothInputEnabled = 1;
			return 0;

		case 5:
			hideCursor();
			_boothIntNode.flags |= 1;
			restoreColors(2);
			restoreColors(8);

			pagePic = viewPortPagePic(viewPortA);
			fillPic(pagePic, 0);

			_rlaLabels[0] = 0xBA800000;
			_rlaWords[0] = 0x342;
			_rlaLabels[1] = 0xBA800002;
			_rlaWords[1] = 0x378;
			_rlaLabels[2] = 0xBA800003;
			_rlaWords[2] = 0x424;

			initRla("mainbooth.rtf", CDI_RTF_ID_MAIN_BOOTH,0xBA790007, 3, _rlaLabels, _rlaWords, 4);
			aborted = doRla(0xBA800000, nullptr);
			termRla();

			if (aborted) {
				waitFrame(300);
				fadeICF(0x3F, 0, 0, 0, 0x40);
				waitFrame(60);
			}

			_boothIntNode.flags &= 0xFFFE;
			return 1;

		case 6:
			_sodAborted = 1;
			hideCursor();
			_boothIntNode.flags |= 1;
			restoreColors(2);
			restoreColors(8);

			pagePic = viewPortPagePic(viewPortA);
			fillPic(pagePic, 0);

			vDelete("FredBC");
			vDelete("GeorgeBE");
			vDelete("Huck");
			vDelete("Scooby");
			vDelete("TopCatBF");
			vDelete("Yogi");

			_rlaLabels[0] = 0xBA7F0000;
			_rlaWords[0] = 0xF;

			initRla("mainbooth.rtf", CDI_RTF_ID_MAIN_BOOTH,0xBA790006, 1, _rlaLabels, _rlaWords, 0);
			doRla(0xBA7F0000, nullptr);
			termRla();

			if (_lettersWon != 0) {
				freeBOLTGroup(_boothsBoltLib, _boothGroupBase + 0x800 + (_lettersWon << 8), 1);

				if (!getBOLTGroup(_boothsBoltLib, _boothGroupBase + 0x800, 1))
					warning("CarnivalEngine::handleButtonPressCDi(): The group of the letter could not be loaded");

				_boothPlaneBPic = memberAddr(_boothsBoltLib, _boothGroupBase + 0x800);
			}

			fillPic(viewPortA, 0);
			drawPic(_boothPlaneAPic, viewPortA, 0, 0);
			drawPic(_boothPlaneBPic, viewPortB, 0, 0);
			startFade(_boothPalCycleData);
			startFade(_boothPlaneAMap);
			setPackedColor(0, 0xFF00);
			setFlip(viewPortA);
			setFlip(viewPortB);
			flipPage();
			waitFlip();

			_lettersWon = 0;
			_intPtr->tickCount = _boothIdleToHelpFrames;
			_helpFlag = 0;
			_boothIntNode.flags &= 0xFFFE;
			showCursor();
			return 0;

		case 7:
			_sodAborted = 1;
			hideCursor();
			_playingDemo = 1;
			_boothIntNode.flags |= 1;
			restoreColors(2);
			restoreColors(8);

			pagePic = viewPortPagePic(viewPortA);
			fillPic(pagePic, 0);

			if (_haveFmv)
				initRla("mainbooth.rtf", CDI_RTF_ID_MAIN_BOOTH,0xBA790009, 0, _rlaLabels, _rlaWords, 3);
			else
				initRla("mainbooth.rtf", CDI_RTF_ID_MAIN_BOOTH,0xBA79000A, 0, _rlaLabels, _rlaWords, 3);

			_tourStep = 0;
			_dsTriggerFunction = castleTriggerCb;

			if (_haveFmv)
				doRla(0xBA820000, nullptr);
			else
				doRla(0xBA830000, nullptr);

			_dsTriggerFunction = nullptr;
			termRla();
			stopCycle();

			pagePic = viewPortPagePic(viewPortB);
			drawPic(_boothPlaneBPic, pagePic, 0, 0);
			startFade(_boothPalCycleData);
			changeColorsImm();
			setICF(0x3F, 0);
			waitFrame(1);
			setPlaneTransparency(1, 1, 1);

			steps = (_palFlag ? 50 : 60) / 5;
			fadeICF(0x3F, 0, 0, 0x3F, steps);

			pagePic = viewPortPagePic(viewPortA);
			fillPic(pagePic, 0);
			drawPic(_boothPlaneAPic, pagePic, 0, 0);
			startFade(_boothPlaneAMap);
			setPackedColor(0, 0xFF00);
			changeColorsImm();
			setPlaneTransparency(0, 1, 1);
			setICF(0x3F, 0x3F);

			_intPtr->tickCount = _boothIdleToHelpFrames;
			_helpFlag = 0;
			_boothIntNode.flags &= 0xFFFE;
			_playingDemo = 0;
			showCursor();
			return 0;

		default:
			return 0;
		}
	}

	switch (_boothResult) {
	case 0:
	case 1:
		_helpFlag = 0;
		restoreColors(2);
		return 1;

	case 2:
		_helpPlaying = 1;
		setColors(2);
		_tourStep = 0;
		_dsTriggerFunction = boothHelpBlinkCb;

		rtfFile = nullptr;

		if (_currentBoothScene >= 3 && _currentBoothScene <= 8)
			rtfFile = &kBoothRtfFiles[_currentBoothScene - 3];

		if (rtfFile != nullptr) {
			initRla(rtfFile->name, rtfFile->id, 0, 0, _rlaLabels, _rlaWords, 0);
			doRla((uint32)(rtfFile->id + 1) << 16, &_boothPacket);
		}

		_dsTriggerFunction = nullptr;
		termRla();

		if (_boothResult != 0)
			restoreColors(0);

		if (_boothResult != 1)
			restoreColors(1);

		if (_boothResult != 2)
			restoreColors(2);

		if (_boothResult != 3)
			restoreColors(3);

		_keyReleased = 0;
		_keyLeft = 0;
		_keyEnter = 0;
		_helpFlag = 0;
		_helpPlaying = 0;
		restoreColors(2);
		_intPtr->tickCount = _boothIdleToHelpFrames;
		return 0;

	case 3:
		_helpFlag = 0;
		restoreColors(2);
		hideCursor();
		_boothIntNode.flags |= 1;
		startCycleCDi(_boothCycleSet, 0);
		waitMilliseconds(2000);
		_boothIntNode.flags &= 0xFFFE;
		return 1;

	case 4:
		_boothInputEnabled = 0;
		hideCursor();
		restoreColors(2);
		restoreColors(_boothResult);
		doCharacterRla();
		showCursor();
		_boothInputEnabled = 1;
		_intPtr->tickCount = _boothIdleToHelpFrames;
		_helpFlag = 0;
		return 0;

	default:
		return 0;
	}
}

void CarnivalEngine::shiftCycleSpecs(byte *cycleSet, int16 delta) {
	byte *record;
	int16 i;

	if (cycleSet == nullptr) {
		warning("CarnivalEngine::shiftCycleSpecs(): The cycle set is missing");
		return;
	}

	for (i = 0; i <= 3; i++) {
		if (READ_UINT16(cycleSet + i * 2) == 1) {
			record = getResolvedPtr(cycleSet, 8 + i * 4);
			WRITE_UINT16(record, (uint16)(READ_UINT16(record) + delta));
			WRITE_UINT16(record + 2, (uint16)(READ_UINT16(record + 2) + delta));
		}
	}
}

void CarnivalEngine::copyCycleSpecs() {
	byte *record;
	int16 i;

	for (i = 0; i <= 3; i++)
		WRITE_UINT16(_boothCycleSet + i * 2, READ_UINT16(_boothSceneDesc + i * 2));

	for (i = 0; i <= 3; i++) {
		record = getResolvedPtr(_boothSceneDesc, 8 + i * 4);

		if (record != nullptr)
			memcpy(_boothCycleRecords[i], record, 6);

		setResolvedPtr(_boothCycleSet, 8 + i * 4, _boothCycleRecords[i]);
	}
}

void CarnivalEngine::doCharacterRla() {
	byte *viewPortA = getResolvedPtr(_vPort, 0);
	byte *viewPortB = getResolvedPtr(_vPort, 4);
	const BoothRtfFile *rtfFile = nullptr;
	uint32 startLabel;

	_boothIntNode.flags |= 1;

	if (_currentBoothScene >= 3 && _currentBoothScene <= 8)
		rtfFile = &kBoothRtfFiles[_currentBoothScene - 3];

	if (rtfFile != nullptr) {
		startLabel = (uint32)rtfFile->id << 16;
		_rlaLabels[0] = startLabel;
		_rlaWords[0] = 1;

		initRla(rtfFile->name, rtfFile->id, 0, 1, _rlaLabels, _rlaWords, 0);
		doRla(startLabel, nullptr);
		termRla();
	}

	fillPic(viewPortA, 0);
	drawPic(_boothPlaneBPic, viewPortB, 0, 0);
	setFlip(viewPortA);
	setFlip(viewPortB);
	flipPage();
	waitFlip();

	_boothIntNode.flags &= 0xFFFE;
}

void CarnivalEngine::castleTrigger() {
	int16 memberId;

	_tourStep++;

	if (_tourStep == 15)
		memberId = _haveFmv ? 0x745 : 0x700;
	else if (_tourStep == 16)
		memberId = 0x700;
	else if (_tourStep >= 1 && _tourStep <= 14)
		memberId = kTourCycleMembers[_tourStep - 1];
	else
		return;

	if (memberId == -1)
		return;

	startCycleCDi(memberAddr(_boothsBoltLib, _boothGroupBase + memberId), 0);
}

void CarnivalEngine::boothIntCb() {
	((CarnivalEngine *)g_engine)->boothInt();
}

void CarnivalEngine::mainEntranceHelpBlinkCb(uint32 code, uint32 value) {
	((CarnivalEngine *)g_engine)->mainEntranceHelpBlink();
}

void CarnivalEngine::boothHelpBlinkCb(uint32 code, uint32 value) {
	((CarnivalEngine *)g_engine)->boothHelpBlink();
}

void CarnivalEngine::castleTriggerCb(uint32 code, uint32 value) {
	((CarnivalEngine *)g_engine)->castleTrigger();
}

} // End of namespace Carnival

} // End of namespace Bolt
