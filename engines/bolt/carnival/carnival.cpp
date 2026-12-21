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

struct LetterCycleRecord {
	uint16 first;
	uint16 last;
	byte delay;
	byte direction;
};

static const LetterCycleRecord kLetterCycleRecords[7] = {
	{ 0xF0, 0xF2, 9, 0 }, { 0xF3, 0xF5, 9, 0 }, { 0xF6, 0xF8, 9, 0 }, { 0xF0, 0xF2, 9, 0 },
	{ 0xF4, 0xF6, 9, 0 }, { 0xF8, 0xFA, 9, 0 }, { 0xFC, 0xFE, 9, 0 }
};

static const uint16 kLetterCycleTypes[2][4] = {
	{ 1, 1, 1, 0 }, { 1, 1, 1, 1 }
};

static const int8 kLetterCycleLinks[2][4] = {
	{ 0, 1, 2, -1 }, { 3, 4, 5, 6 }
};

CarnivalEngine::CarnivalEngine(OSystem *syst, const ADGameDescription *gameDesc)
	: BoltEngine(syst, gameDesc) {
	int32 set;
	int32 slot;

	initCallbacks();

	_boothIntNode.func = boothIntCb;
	_boothIntNode.reload = 1;
	_boothIntNode.flags = 2;

	_yogiIntNode.func = yogiIntCb;
	_yogiIntNode.reload = 3;
	_yogiIntNode.flags = 2;

	_idleIntNode.func = screenSaverIntCb;
	_idleIntNode.reload = 0x3C;
	_idleIntNode.flags = 2;

	_huckIntNode.func = huckIntCb;
	_huckIntNode.reload = 3;
	_huckIntNode.flags = 2;

	for (slot = 0; slot < 7; slot++) {
		WRITE_UINT16(_letterCycleRecords[slot], kLetterCycleRecords[slot].first);
		WRITE_UINT16(_letterCycleRecords[slot] + 2, kLetterCycleRecords[slot].last);
		_letterCycleRecords[slot][4] = kLetterCycleRecords[slot].delay;
		_letterCycleRecords[slot][5] = kLetterCycleRecords[slot].direction;
	}

	for (set = 0; set < 2; set++) {
		for (slot = 0; slot < 4; slot++) {
			WRITE_UINT16(_letterCycleSets[set] + slot * 2, kLetterCycleTypes[set][slot]);

			if (kLetterCycleLinks[set][slot] < 0)
				setResolvedPtr(_letterCycleSets[set], 8 + slot * 4, nullptr);
			else
				setResolvedPtr(_letterCycleSets[set], 8 + slot * 4, _letterCycleRecords[kLetterCycleLinks[set][slot]]);
		}
	}
}

void CarnivalEngine::boltMain() {
	byte *testAlloc;
	BarkerTable *barkerTable = nullptr;
	byte *boothSprite;
	byte *viewPortA = nullptr;
	byte *viewPortB;
	uint32 labels[1];
	uint16 words[1];
	int32 framesPerSecond;
	BOLTLib **libraries[2];
	int32 i;
	bool ready = false;
	int16 chosenSpecId = _extendedViewport ? 0 : 1;

	_boothGroupBase = _isCDi ? 0x100 : 0;

	if (_isCDi) {
		initBOLT();
	} else {
		testAlloc = (byte *)_xp->allocMem(0x100000);
		if (!testAlloc)
			return;

		_xp->freeMem(testAlloc);

		_xp->randomize();
	}

	if (allocResourceIndex()) {
		if (_isCDi) {
			initCallbacksCDi();

			_cc10TypeLoadCallbacks[28] = initScoobyHelpEntryCb;

			_cc20TypeLoadCallbacks[24] = swapFredAnimEntryCb;
			_cc20TypeLoadCallbacks[25] = swapFredAnimDescCb;
			_cc20TypeLoadCallbacks[26] = swapFredLevelDescCb;
			_cc20TypeLoadCallbacks[27] = swapGeorgeFrameArrayCb;
			_cc20TypeLoadCallbacks[28] = swapGeorgeHelpEntryCb;
			_cc20TypeLoadCallbacks[29] = swapGeorgeThresholdsCb;
			_cc20TypeLoadCallbacks[30] = swapTopCatHelpEntryCb;

			for (i = 0; i < 3; i++) {
				_topCatPermTableA[i] = (uint32)(CDI_RTF_ID_TOPCAT + i) << 16;
				_topCatPermTableB[i] = (uint32)(CDI_RTF_ID_TOPCAT + 3 + i) << 16;
			}
		}

		_boothsBoltLib = nullptr;

		if (openBOLTLib(&_boothsBoltLib, _isCDi ? &_cc10Callbacks : &_boothsBoltCallbacks, _isCDi ? "cc10.blt" : assetPath("booths.blt").c_str())) {
			if (_isCDi) {
				bool groupLoaded = getBOLTGroup(_boothsBoltLib, 0, 1);

				if (!groupLoaded || _vPort == nullptr) {
					warning("CarnivalEngine::boltMain(): The view ports could not be loaded");
				} else {
					viewPortA = getResolvedPtr(_vPort, 0);
					viewPortB = getResolvedPtr(_vPort, 4);

					fillPic(getResolvedPtr(viewPortA, CDI_VIEWPORT_PAGE_PICS), 0);
					fillPic(getResolvedPtr(viewPortA, CDI_VIEWPORT_PAGE_PICS + 4), 0);
					fillPic(getResolvedPtr(viewPortB, CDI_VIEWPORT_PAGE_PICS), 0);
					fillPic(getResolvedPtr(viewPortB, CDI_VIEWPORT_PAGE_PICS + 4), 0);

					setUpViewPort(viewPortB, nullptr, nullptr, setUpFillRectCb, nullptr, restoreFillRectCb);
					setUpViewPort(viewPortA, nullptr, nullptr, setUpFillRectCb, nullptr, restoreFillRectCb);

					if (dsInit(2, 1, 1) == -1)
						warning("CarnivalEngine::boltMain(): The disc stream could not be initialized");
					else
						_haveFmv = (_dsMpegVideoPath != -1 && _dsMpegAudioPath != -1) ? 1 : 0;

					labels[0] = 0xB99E0000;
					words[0] = 0x2F;
					initRla("bumper.rtf", CDI_RTF_ID_BUMPER, 0, 1, labels, words, 1);
					doRla(0xB99E0000, nullptr);
					termRla();

					if (!openBOLTLib(&_cc20Lib, &_cc20Callbacks, "cc20.blt")) {
						warning("CarnivalEngine::boltMain(): The file cc20.blt could not be opened");
					} else {
						_dsDiscError = discReadErrorCb;

						_intPtr->tickCount = 0;
						_intPtr->tickStep = -1;
						_intPtr->frameCount = 0;
						_intPtr->frameStep = 0xFFFF;

						ready = true;
					}
				}
			} else if (_xp->setDisplaySpec(&_displayMode, &_displaySpecs[chosenSpecId])) {
				assert(_displayMode >= 0);
				_displayWidth = _displaySpecs[_displayMode].width;
				_displayHeight = _displaySpecs[_displayMode].height;

				// Center within 384x240 virtual coordinate space...
				_displayX = (EXTENDED_SCREEN_WIDTH - _displayWidth) / 2;
				_displayY = (EXTENDED_SCREEN_HEIGHT - _displayHeight) / 2;

				_xp->setCoordSpec(_displayX, _displayY, _displayWidth, _displayHeight);
				
				if (_displayMode == 0) {
					_rtfHandle = openRTF(assetPath("cc_og.av").c_str());
				} else {
					_rtfHandle = openRTF(assetPath("cc_cr.av").c_str());
				}

				if (_rtfHandle) {
					int16 boothGroupBase = _isDemo ? 0x0E00 : 0x1700;

					if (!_isDemo) {
						playAV(_rtfHandle, 0, _displayWidth, _displayHeight, _displayX, _displayY);
					}

					boothSprite = getBOLTMember(_boothsBoltLib, (_displayMode != 0) ? (boothGroupBase + 1) : (boothGroupBase + 2));

					_xp->setTransparency(false);

					displayColors(getBOLTMember(_boothsBoltLib, boothGroupBase), stFront, 0);
					displayPic(boothSprite, _displayX, _displayY, stFront);

					_xp->updateDisplay();

					displayColors(getBOLTMember(_boothsBoltLib, boothGroupBase), stBack, 0);
					displayPic(boothSprite, _displayX, _displayY, stBack);

					playAV(_rtfHandle, _isDemo ? 0 : 2, _displayWidth, _displayHeight, _displayX, _displayY);

					freeBOLTGroup(_boothsBoltLib, boothGroupBase, 1);

					ready = true;
				}
			}

			if (ready && !getBOLTGroup(_boothsBoltLib, _boothGroupBase, 1)) {
				warning("CarnivalEngine::boltMain(): The cursor group could not be loaded");
				ready = false;
			}

			if (ready) {
				if (_isCDi) {
					setUpCursor(memberAddr(_boothsBoltLib, _boothGroupBase), viewPortA, 1);
					_currentCursorColor = -1;
					cursorColor(-1, CDI_CURSOR_BLINK);
				} else {
					setCursorPict(memberAddr(_boothsBoltLib, _boothGroupBase));
				}

				if (_isCDi ? initCRS(1500) : initVRam(1500)) {
					barkerTable = createBarker(2, _isDemo ? 19 : 17);
					if (barkerTable) {
						// Register booth handlers...
						registerSideShow(barkerTable, &CarnivalEngine::hucksBooth, 3);
						registerSideShow(barkerTable, &CarnivalEngine::fredsBooth, 4);
						registerSideShow(barkerTable, &CarnivalEngine::scoobysBooth, 5);
						registerSideShow(barkerTable, &CarnivalEngine::yogisBooth, 6);
						registerSideShow(barkerTable, &CarnivalEngine::georgesBooth, 7);
						registerSideShow(barkerTable, &CarnivalEngine::topCatsBooth, 8);
						registerSideShow(barkerTable, &CarnivalEngine::mainEntrance, 9);
						registerSideShow(barkerTable, &CarnivalEngine::huckGame, 10);
						registerSideShow(barkerTable, &CarnivalEngine::fredGame, 11);
						registerSideShow(barkerTable, &CarnivalEngine::scoobyGame, 12);
						registerSideShow(barkerTable, &CarnivalEngine::yogiGame, 13);
						registerSideShow(barkerTable, &CarnivalEngine::georgeGame, 14);
						registerSideShow(barkerTable, &CarnivalEngine::topCatGame, 15);
						registerSideShow(barkerTable, &CarnivalEngine::winALetter, 16);

						if (_isDemo) {
							registerSideShow(barkerTable, &CarnivalEngine::displayDemoPict, 17);
							registerSideShow(barkerTable, &CarnivalEngine::endDemo, 18);
						}

						_lettersWon = 0;

						if (_isCDi) {
							_doTitleOpen = 1;

							framesPerSecond = _palFlag ? 50 : 60;
							_idleLimit = (uint32)(framesPerSecond * 1800000 / 1000);
							addIntNode(&_idleIntNode);
						} else {
							_xp->setScreenSaverTimer(1800);
						}

						// The barker function runs the main loop, starting at mainEntrance()...
						if (!checkError())
							barker(barkerTable, 9);
					}
				}
			}
		} else {
			warning("CarnivalEngine::boltMain(): The booths library could not be opened");
		}
	}

	if (_isCDi) {
		deleteIntNode(&_idleIntNode);
		deleteIntNode(&_cycleIntNode);
		deleteIntNode(&_fadeIntNode);
	}

	freeBarker(barkerTable);

	if (_isCDi) {
		if (_rlaFile.tag == kDsFileTag)
			dsClose(&_rlaFile);

		if (_rlaHeldRam != nullptr) {
			_compositor->unregisterBuffer(_rlaHeldRam);
			_xp->freeMem(_rlaHeldRam);
			_rlaHeldRam = nullptr;
		}

		for (i = 0; i < 2; i++) {
			if (_rlaDemoRam[i] != nullptr) {
				_compositor->unregisterBuffer(_rlaDemoRam[i]);
				_xp->freeMem(_rlaDemoRam[i]);
				_rlaDemoRam[i] = nullptr;
			}
		}

		termCursor();

		termAudio();

		if (_dsInitialized)
			dsTerm();

		termMpeg();

		libraries[0] = &_cc20Lib;
		libraries[1] = &_boothsBoltLib;

		for (i = 0; i < 2; i++)
			closeBOLTLib(libraries[i]);
	} else {
		freeBOLTGroup(_boothsBoltLib, 0, 1);

		if (_boothsBoltLib != 0)
			closeBOLTLib(&_boothsBoltLib);

		if (_rtfHandle != nullptr)
			closeRTF(_rtfHandle);
	}

	freeVRam();
	freeResourceIndex();
}


int16 CarnivalEngine::displayDemoPict(int16 prevBooth) {
	uint32 eventData;

	while (_xp->getEvent(etMouseDown, &eventData) == etMouseDown);

	while (_xp->getEvent(etTimer, &eventData) != etTimer);

	_xp->stopCycle();
	_xp->setTransparency(false);

	int16 memberId = (_displayMode != 0) ? 0x1002 : 0x1001;
	displayPic(getBOLTMember(_boothsBoltLib, memberId), _displayX, _displayY, stFront);
	displayColors(getBOLTMember(_boothsBoltLib, 0x1000), stFront, 0);

	_xp->updateDisplay();

	while (_xp->getEvent(etMouseDown, &eventData) != etMouseDown);

	return prevBooth;
}

} // End of namespace Carnival

} // End of namespace Bolt
