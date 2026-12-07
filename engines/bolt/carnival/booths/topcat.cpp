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

#include "common/textconsole.h"

#include "bolt/carnival/carnival.h"
#include "bolt/carnival/cdi_display.h"

namespace Bolt {

namespace Carnival {

static const uint16 kTopCatQuestionLabels[3][60] = {
	{
		0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
		0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E,
		0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D,
		0x2E, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D
	},
	{
		0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E,
		0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D,
		0x4E, 0x4F, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D,
		0x7E, 0x7F, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C
	},
	{
		0x5F, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D,
		0x6E, 0x6F, 0x70, 0x8F, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A,
		0x9B, 0x9C, 0x9D, 0x9E, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9,
		0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF, 0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8
	}
};

int16 CarnivalEngine::topCatGame(int16 prevBooth) {
	int16 savedTimer = 0;

	if (!_isCDi)
		savedTimer = _xp->setInactivityTimer(30);

	if (!initTopCat()) {
		if (!_isCDi)
			cleanUpTopCat();

		return 8;
	}

	int16 result = playTopCat();
	cleanUpTopCat();

	if (!_isCDi)
		_xp->setInactivityTimer(savedTimer);

	return result;
}

bool CarnivalEngine::initTopCat() {
	if (_isCDi) {
		byte *frame;
		int16 i;

		_intPtr->flipReload = 1;

		if (!getBOLTGroup(_cc20Lib, 0x2A00, 1)) {
			warning("CarnivalEngine::initTopCat(): The game resources could not be loaded");
			return false;
		}

		_topCatBackgroundPalette = memberAddr(_cc20Lib, 0x2A11);
		_topCatBackground = memberAddr(_cc20Lib, 0x2A12);
		_topCatBackgroundAnimationPalette = memberAddr(_cc20Lib, 0x2A00);
		_topCatGraphicsAssets = memberAddr(_cc20Lib, 0x2A0F);
		_topCatBackgroundAnimFrame = 0;
		_topCatButtonsPalette = memberAddr(_cc20Lib, 0x2A2D);
		_topCatBlinkEntries = memberAddr(_cc20Lib, 0x2A2E);
		_topCatLightsPalette = memberAddr(_cc20Lib, 0x2A21);
		_topCatBlinkSeqPtr = nullptr;
		_topCatSelectedChoiceOverlayGfx = memberAddr(_cc20Lib, 0x2A16);
		_topCatCycleData = memberAddr(_cc20Lib, 0x2A17);
		_topCatShuffledQuestions = memberAddr(_cc20Lib, 0x2A22);
		_topCatShuffledAnswers = memberAddr(_cc20Lib, 0x2A23);
		_topCatAnswersPermutations = memberAddr(_cc20Lib, 0x2A24);
		_topCatAnswers = memberAddr(_cc20Lib, 0x2A25);
		_topCatAnswersScreenPositions = memberAddr(_cc20Lib, 0x2A26);
		_topCatQuestionLabel = 0;

		for (i = 0; (frame = getResolvedPtr(_topCatGraphicsAssets, 4 * i)) != nullptr; i++)
			_compositor->registerBuffer(frame, memberSize(_cc20Lib, 0x2A01 + i));

		_topCatHoveredEntry = nullptr;
		_topCatBlinkEntry = nullptr;
	} else {
		_topCatRtfHandle = openRTF(assetPath(_displayMode != 0 ? "topcatcr.av" : "topcatog.av").c_str());
		if (!_topCatRtfHandle)
			return false;

		_topCatAvHandle = openRTF(assetPath("topcatau.av").c_str());
		if (!_topCatAvHandle)
			return false;

		if (!openBOLTLib(&_topCatBoltLib, &_topCatBoltCallbacks, assetPath("topcat.blt").c_str()))
			return false;

		if (!getBOLTGroup(_topCatBoltLib, 0, 1))
			return false;

		_topCatBackgroundPalette = memberAddr(_topCatBoltLib, 0x20);
		_topCatBackground = memberAddr(_topCatBoltLib, _displayMode != 0 ? 0x22 : 0x21);
		_topCatBackgroundAnimationPalette = memberAddr(_topCatBoltLib, 0x00);
		_topCatGraphicsAssets = memberAddr(_topCatBoltLib, _displayMode != 0 ? 0x1E : 0x1D);

		_topCatBackgroundAnimFrame = 0;

		// Count background anim frames...
		_topCatMaxBackgroundAnimFrames = 0;
		while (getResolvedPtr(_topCatGraphicsAssets, _topCatMaxBackgroundAnimFrames * 4) != 0) {
			_topCatMaxBackgroundAnimFrames++;
		}

		_topCatCurrentAnimType = 0;
		_topCatAnimStateMachineStep = 0;
		_topCatQueuedSoundFrames = 0;
		_topCatAnimQueueSize = 0;

		_topCatButtonsPalette = memberAddr(_topCatBoltLib, 0x3D);
		_topCatBlinkEntries = memberAddr(_topCatBoltLib, 0x3E);

		_topCatLightsPalette = memberAddr(_topCatBoltLib, 0x31);
		_topCatBlinkSeqPtr = nullptr;

		_topCatSelectedChoiceOverlayGfx = memberAddr(_topCatBoltLib, 0x26);
		_topCatCycleData = memberAddr(_topCatBoltLib, 0x27);
		boltCycleToXPCycle(_topCatCycleData, _topCatCycleSpecs);

		_topCatChoiceCycleState->startIndex = 0;
		_topCatChoiceCycleState->endIndex = 0;
		_topCatChoiceCycleState->delay = 0;
		_topCatChoiceCycleState->nextFire = 0;
		_topCatChoiceCycleState->active = false;

		_topCatShuffledQuestions = memberAddr(_topCatBoltLib, 0x32); // [60]
		_topCatShuffledAnswers = memberAddr(_topCatBoltLib, 0x33); // [60]
		_topCatAnswersPermutations = memberAddr(_topCatBoltLib, 0x34); // [60 * 3]
		_topCatAnswers = memberAddr(_topCatBoltLib, 0x35);
		_topCatAnswersScreenPositions = memberAddr(_topCatBoltLib, 0x36);
	}

	if (vLoad(&_topCatSavedScore, "TopCatBF")) {
		_topCatScore = _topCatSavedScore;
	} else {
		_topCatScore = 0;
	}

	if (vLoad(_topCatSaveBuffer, "TopCatBFStatic")) {
		_topCatShuffledQuestionsArrayIdx = READ_BE_INT16(_topCatSaveBuffer);

		int offset;
		for (int i = 0; i < ARRAYSIZE(_topCatSavedShuffledQuestions); i++) {
			offset = sizeof(int16) + i;
			_topCatSavedShuffledQuestions[i] = _topCatSaveBuffer[offset];
		}

		for (int i = 0; i < ARRAYSIZE(_topCatSavedShuffledAnswers); i++) {
			offset = sizeof(_topCatSavedShuffledQuestions) + sizeof(int16) + i;
			_topCatSavedShuffledAnswers[i] = _topCatSaveBuffer[offset];
		}

		for (int i = 0; i < ARRAYSIZE(_topCatSavedAnswersPermutations); i++) {
			offset = sizeof(_topCatSavedShuffledAnswers) + sizeof(_topCatSavedShuffledQuestions) + sizeof(int16) + i;
			_topCatSavedAnswersPermutations[i] = _topCatSaveBuffer[offset];
		}

		int16 answerOff = 0;
		for (int16 i = 0; i < 60; i++) {
			_topCatShuffledQuestions[i] = _topCatSavedShuffledQuestions[i];
			_topCatShuffledAnswers[i] = _topCatSavedShuffledAnswers[i];

			for (int16 j = 0; j < 3; j++) {
				_topCatAnswersPermutations[answerOff + j] = _topCatSavedAnswersPermutations[answerOff + j];
			}

			answerOff += 3;
		}
	} else {
		_topCatShuffledQuestionsArrayIdx = -1;
		shuffleTopCatQuestions();
		shuffleTopCatPermutations();
	}

	if (_isCDi) {
		byte *viewPortA = getResolvedPtr(_vPort, 0);
		byte *viewPortB = getResolvedPtr(_vPort, 4);
		byte *pagePic;
		byte *freeA;
		byte *ringA;
		byte *rtrh;
		byte *entry;
		byte *color;
		byte *frame;
		uint32 sizeA;
		int32 ringSize;
		int32 fgSize;
		int32 framesPerSecond = _palFlag ? 50 : 60;
		int16 headerSize;
		int16 mapSize;
		int16 count;
		int16 first;
		int16 index;
		int16 i;
		int16 k;

		for (i = 0; (entry = getResolvedPtr(_topCatButtonsPalette, 4 * i)) != nullptr; i++) {
			count = (int16)READ_UINT16(entry + 0x10);
			if (count > 7) {
				warning("CarnivalEngine::initTopCat(): The button color count %d is too large", count);
				count = 7;
			}

			first = (int16)READ_UINT16(entry + 0x0E);
			for (k = 0; k < count; k++) {
				index = first + k - 0x80;
				if (index < 0 || index > 0x7F) {
					warning("CarnivalEngine::initTopCat(): The button color %d is outside the color map", first + k);
					continue;
				}

				color = _topCatBackgroundPalette + 6 + 3 * index;
				WRITE_BE_UINT32(entry + 0x2E + 4 * k, (color[0] << 16) | (color[1] << 8) | color[2]);
			}
		}

		_topCatTwoSecondFrames = framesPerSecond * 2;
		_topCatQuestionDelay = -1;
		_topCatBlinkFrames = framesPerSecond / 2;
		_topCatBlinkCounter = 0;
		_topCatIdleFrames = framesPerSecond * 30;
		_topCatIdleCounter = 0;
		_topCatHelpBlinking = 0;

		_topCatIntNode.next = nullptr;
		_topCatIntNode.func = topCatIntCb;
		_topCatIntNode.counter = _palFlag ? 5 : 6;
		_topCatIntNode.reload = _palFlag ? 5 : 6;
		_topCatIntNode.flags = 1;
		addIntNode(&_topCatIntNode);

		getTopCatSoundInfo(_cc20Lib, 0x2A10, &_topCatSoundInfo);
		_topCatSoundRunning = nullptr;
		_topCatSoundLoop = nullptr;
		_topCatSoundPending = nullptr;
		_topCatSoundPendingLoop = nullptr;

		setUpViewPort(viewPortB, nullptr, nullptr, setUpNoSaveBackCb, addRectNoSaveBackCb, restoreNoSaveBackCb);
		setUpViewPort(viewPortA, nullptr, nullptr, setUpFillRectCb, nullptr, restoreFillRectCb);

		_compositor->dcWrli(_vPath, _curLctA, 0, 3, CDI_DC_DISPLAY_PARAMS_RUN_LENGTH);
		WRITE_BE_UINT16(viewPortA, READ_BE_UINT16(viewPortA) & 0xFFFE);

		pagePic = getResolvedPtr(viewPortA, CDI_VIEWPORT_PAGE_PICS + 4 * READ_BE_UINT16(viewPortA + CDI_VIEWPORT_PAGE));
		freeA = getResolvedPtr(pagePic, 0x12);
		sizeA = (uint32)READ_UINT16(pagePic + 0x0A) * READ_UINT16(pagePic + 0x0C);

		pagePic = viewPortPagePic(viewPortA);
		ringA = getResolvedPtr(pagePic, 0x12);
		ringSize = (int32)((uint32)READ_UINT16(pagePic + 0x0A) * READ_UINT16(pagePic + 0x0C));

		_topCatDsReady = _dsInitialized;

		if (!_topCatDsReady) {
			warning("CarnivalEngine::initTopCat(): The disc stream is not available");
		} else if (dsOpen(&_topCatFile, "topcat.rtf", CDI_RTF_ID_TOPCAT, freeA, (int16)(sizeA >> 11)) == -1) {
			warning("CarnivalEngine::initTopCat(): The disc file could not be opened");
			_topCatDsReady = 0;
		} else {
			headerSize = (int16)READ_BE_UINT16(_topCatFile.header + 6);
			freeA += headerSize;
			sizeA -= (uint32)(int32)headerSize;

			for (i = 0; i < (int16)READ_BE_UINT16(_topCatFile.header + 0x0A); i++) {
				if (dsPreloadRtrMap(&_topCatFile, ((uint32)CDI_RTF_ID_TOPCAT << 16) + i, freeA, (int16)(sizeA >> 11)) == -1) {
					warning("CarnivalEngine::initTopCat(): The record map %d could not be loaded", i);
					dsClose(&_topCatFile);
					_topCatDsReady = 0;
					break;
				}

				rtrh = _topCatFile.header + READ_BE_UINT32(_topCatFile.header + 0x0C) + 20 * i;
				mapSize = (int16)READ_BE_UINT16(rtrh + 0x0C);
				freeA += mapSize;
				sizeA -= (uint32)(int32)mapSize;
			}

			if (_topCatDsReady) {
				fgSize = (int32)(((ringSize / 3) / CDI_SECTOR_PAYLOAD_SIZE) * CDI_SECTOR_PAYLOAD_SIZE);

				dsBufferInit(&_topCatBuffers[0], &_topCatBuffers[1], ringA, 0, answerRlNextCb, 0);
				dsBufferInit(&_topCatBuffers[1], &_topCatBuffers[2], ringA + fgSize, 0, answerRlNextCb, 0);
				dsBufferInit(&_topCatBuffers[2], &_topCatBuffers[0], ringA + 2 * fgSize, 0, answerRlNextCb, 0);

				dsBufferInit(&_topCatBuffers[3], &_topCatBuffers[4], freeA, 0x900, playAudioDataCb, 0);
				dsBufferInit(&_topCatBuffers[4], &_topCatBuffers[5], freeA + 0x900, 0x900, playAudioDataCb, 0);
				dsBufferInit(&_topCatBuffers[5], &_topCatBuffers[3], freeA + 0x1200, 0x900, playAudioDataCb, 0);

				freeA += 0x1B00;

				dsBufferSetInit(&_topCatBufferSet, &_topCatBuffers[0], &_topCatBuffers[3], nullptr);

				_dsEorFunction = answerRlDoneCb;
				_dsAbortFunction = answerRlDoneCb;
				_dsErrorFunction = answerRlDoneCb;
				_dsTriggerFunction = lightSeqNextCb;
				_dsFlags |= 0x100;
				_dsFlags |= 0x400;
			}
		}

		_topCatFhReady = fhAudioInit(freeA, 2, 1);

		if (!_topCatFhReady)
			warning("CarnivalEngine::initTopCat(): The audio mixer could not be started");
		else
			fhAudioLevel(3);

		_topCatAudioType = 0;
		_topCatAudioBuffers = -1;

		drawPic(_topCatBackground, viewPortB, 0, 0);

		if (!setupNextQuestion(false))
			warning("CarnivalEngine::initTopCat(): The first question could not be loaded");

		frame = getResolvedPtr(_topCatGraphicsAssets, 4 * _topCatBackgroundAnimFrame);
		_compositor->dcWrli(_vPath, _curLctA, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(getResolvedPtr(frame, 0x12)));

		shiftColorMap(_topCatBackgroundPalette, 0x80);

		color = _topCatBackgroundAnimationPalette + 6;
		color[0] = 0x00;
		color[1] = 0xFF;
		color[2] = 0x00;

		stopCycle();
		installColorMap(_topCatBackgroundAnimationPalette);
		installColorMap(_topCatBackgroundPalette);

		for (i = 0; i <= 2; i++)
			setHiliteFlip(getResolvedPtr(_topCatButtonsPalette, 4 * (i + 3)), 0);

		for (i = 0; i <= 5; i++) {
			entry = getResolvedPtr(_topCatLightsPalette, 4 * i);
			first = (int16)(READ_UINT16(entry) + 0x80);
			count = (int16)READ_UINT16(entry + 4);

			if (count > 5) {
				warning("CarnivalEngine::initTopCat(): The light color count %d is too large", count);
				count = 5;
			}

			for (k = 0; k < count; k++)
				WRITE_UINT32(entry + 8 + 4 * (count + k), getPackedColor(first + k));
		}
	} else {
		_topCatBlinkTimer = 0;

		getTopCatSoundInfo(_topCatBoltLib, 0x1F, &_topCatSoundInfo);

		uint32 dummy;
		while (_xp->getEvent(etTimer, &dummy) != etTimer);

		_xp->stopCycle();
		_xp->setTransparency(false);

		displayColors(_topCatBackgroundPalette, stFront, 0);
		displayPic(_topCatBackground, _displayX, _displayY, stFront);
		_xp->updateDisplay();

		_xp->setTransparency(true);
		displayColors(_topCatBackgroundAnimationPalette, stFront, 0);
		displayPic(_topCatBackground, _displayX, _displayY, stBack);

		byte *firstBackgroundAnimFrame = getResolvedPtr(_topCatGraphicsAssets, 0);
		displayPic(firstBackgroundAnimFrame, _displayX, _displayY, stFront);

		displayColors(_topCatBackgroundPalette, stBack, 0);

		if (!setupNextQuestion(false))
			return false;

		_xp->updateDisplay();

		_topCatHoveredEntry = nullptr;

		// Init button palettes...
		int16 off = 0;
		byte *entry;
		while (true) {
			entry = getResolvedPtr(_topCatButtonsPalette, off);
			if (!entry)
				break;

			if (READ_UINT32(entry) == 1)
				_topCatHelpButton = entry;

			if (READ_UINT32(entry) == 2)
				_topCatBackButton = entry;

			_xp->getPalette(READ_UINT16(entry + 0x0E), READ_UINT16(entry + 0x10), entry + 0x2E);
			unpackColors(READ_UINT16(entry + 0x10), entry + 0x12);

			off += 4;
		}

		// Init light palelttes...
		int16 lightOff = 0;
		for (int16 i = 0; i < 6; i++) {
			byte *lightEntry = getResolvedPtr(_topCatLightsPalette, lightOff);

			int16 colorCount = READ_UINT16(lightEntry + 4);
			int16 palStart = READ_UINT16(lightEntry);
			_xp->getPalette(palStart + 0x80, colorCount, lightEntry + colorCount * 4 + 8);

			for (int16 j = 0; j < colorCount; j++) {
				WRITE_UINT32(lightEntry + j * 4 + 8, READ_BE_UINT32(lightEntry + j * 4 + 8));
			}

			unpackColors(colorCount, lightEntry + 8);

			lightOff += 4;
		}
	}

	if (_topCatScore < 0 || _topCatScore > 6) {
		warning("CarnivalEngine::initTopCat(): The saved score %d is out of range", _topCatScore);
		_topCatScore = 0;
	}

	// Set lights based on saved score...
	int16 litMask = (1 << _topCatScore) - 1;
	setScoreLights(litMask);

	return true;
}

void CarnivalEngine::cleanUpTopCat() {
	if (_isCDi) {
		byte *viewPortA = getResolvedPtr(_vPort, 0);
		byte *frame;
		int16 i;

		if (_topCatDsReady != 0) {
			dsClose(&_topCatFile);
			_dsEorFunction = nullptr;
			_dsAbortFunction = nullptr;
			_dsErrorFunction = nullptr;
			_dsTriggerFunction = nullptr;
			_dsFlags &= 0xFAFF;
			_topCatDsReady = 0;
		}

		if (_topCatFhReady != 0) {
			fhAudioTerm();
			_topCatFhReady = 0;
		}

		_topCatIntNode.flags |= 1;
		deleteIntNode(&_topCatIntNode);

		stopCycle();

		if (_topCatGraphicsAssets == nullptr) {
			warning("CarnivalEngine::cleanUpTopCat(): The animation frames are missing");
		} else {
			frame = getResolvedPtr(_topCatGraphicsAssets, 4 * _topCatBackgroundAnimFrame);
			_compositor->dcWrli(_vPath, _visibleLctA, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(getResolvedPtr(frame, 0x12)));

			waitFrame(1);

			WRITE_BE_UINT16(viewPortA, READ_BE_UINT16(viewPortA) | 1);
			WRITE_UINT32(viewPortA + CDI_VIEWPORT_PAGE_PIC, READ_UINT32(viewPortA + CDI_VIEWPORT_PAGE_PICS + 4 * READ_BE_UINT16(viewPortA + CDI_VIEWPORT_PAGE)));
			drawPic(frame, viewPortA, 0, 0);
			setFlip(viewPortA);
			flipPage();
			waitFlip();

			_compositor->dcWrli(_vPath, _curLctA, 0, 3, CDI_DC_NOP);

			for (i = 0; (frame = getResolvedPtr(_topCatGraphicsAssets, 4 * i)) != nullptr; i++)
				_compositor->unregisterBuffer(frame);
		}
	} else {
		_xp->stopSound();
		_xp->stopCycle();
	}

	if (_topCatScore < 6) {
		byte questionIdx = _topCatShuffledQuestions[_topCatShuffledQuestionsArrayIdx];
		_topCatShuffledAnswers[questionIdx]--;
		_topCatShuffledQuestionsArrayIdx--;
	} else {
		_topCatScore = 0;
	}

	_topCatSavedScore = _topCatScore;
	_topCatSaveHistory = _topCatShuffledQuestionsArrayIdx;

	int16 answerOff = 0;
	for (int16 i = 0; i < 60; i++) {
		_topCatSavedShuffledQuestions[i] = _topCatShuffledQuestions[i];
		_topCatSavedShuffledAnswers[i] = _topCatShuffledAnswers[i];

		for (int16 j = 0; j < 3; j++) {
			_topCatSavedAnswersPermutations[answerOff + j] = _topCatAnswersPermutations[answerOff + j];
		}

		answerOff += 3;
	}

	memset(_topCatSaveBuffer, 0, sizeof(_topCatSaveBuffer));

	WRITE_BE_INT16(_topCatSaveBuffer, _topCatSaveHistory);

	int offset;
	for (int i = 0; i < ARRAYSIZE(_topCatSavedShuffledQuestions); i++) {
		offset = sizeof(int16) + i;
		_topCatSaveBuffer[offset] = _topCatSavedShuffledQuestions[i];
	}

	for (int i = 0; i < ARRAYSIZE(_topCatSavedShuffledAnswers); i++) {
		offset = sizeof(_topCatSavedShuffledQuestions) + sizeof(int16) + i;
		_topCatSaveBuffer[offset] = _topCatSavedShuffledAnswers[i];
	}

	for (int i = 0; i < ARRAYSIZE(_topCatSavedAnswersPermutations); i++) {
		offset = sizeof(_topCatSavedShuffledAnswers) + sizeof(_topCatSavedShuffledQuestions) + sizeof(int16) + i;
		_topCatSaveBuffer[offset] = _topCatSavedAnswersPermutations[i];
	}

	vSave(&_topCatSavedScore, sizeof(_topCatSavedScore), "TopCatBF");
	vSave(_topCatSaveBuffer, sizeof(_topCatSaveBuffer), "TopCatBFStatic");

	if (_isCDi) {
		freeBOLTGroup(_cc20Lib, 0x2A00, 1);

		_topCatBackgroundPalette = nullptr;
		_topCatBackground = nullptr;
		_topCatBackgroundAnimationPalette = nullptr;
		_topCatGraphicsAssets = nullptr;
		_topCatButtonsPalette = nullptr;
		_topCatBlinkEntries = nullptr;
		_topCatLightsPalette = nullptr;
		_topCatBlinkSeqPtr = nullptr;
		_topCatBlinkSeqEnd = nullptr;
		_topCatSelectedChoiceOverlayGfx = nullptr;
		_topCatCycleData = nullptr;
		_topCatShuffledQuestions = nullptr;
		_topCatShuffledAnswers = nullptr;
		_topCatAnswersPermutations = nullptr;
		_topCatAnswers = nullptr;
		_topCatAnswersScreenPositions = nullptr;
		_topCatHoveredEntry = nullptr;
		_topCatBlinkEntry = nullptr;
		_topCatBackButton = nullptr;
		_topCatSoundInfo.data = nullptr;
		_topCatSoundRunning = nullptr;
		_topCatSoundLoop = nullptr;
		_topCatSoundPending = nullptr;
		_topCatSoundPendingLoop = nullptr;
	} else {
		freeBOLTGroup(_topCatBoltLib, 0, 1);
		closeBOLTLib(&_topCatBoltLib);

		if (_topCatRtfHandle) {
			closeRTF(_topCatRtfHandle);
			_topCatRtfHandle = nullptr;
		}

		if (_topCatAvHandle) {
			closeRTF(_topCatAvHandle);
			_topCatAvHandle = nullptr;
		}
	}

	// These currently erroneously clear some graphics while on the "win a letter"
	// animation, unsure why the issue is not on the original...
#if 0
	_xp->fillDisplay(0, stFront);
	_xp->updateDisplay();
#endif
}

int16 CarnivalEngine::playTopCat() {
	if (_isCDi)
		return playTopCatCDi();

	int16 result = 0;
	int16 exitFlag = 0;

	setAnimType(1);
	queueAnim(3, 0); // Play question audio

	int16 cursorX = 120;
	int16 cursorY = 192;
	_xp->setCursorPos(cursorY, cursorX);
	_xp->setCursorColor(0x00, 0xFF, 0xFF);
	_xp->showCursor();

	while (true) {
		uint32 eventData;
		byte *soundDataPtr;
		int16 eventType = _xp->getEvent(etEmpty, &eventData, &soundDataPtr);

		switch (eventType) {
		case etEmpty: {
			if (!maintainAnim(0)) {
				return 8;
			}

			break;
		}

		case etTimer: { // Timer expired
			if (eventData != _topCatBlinkTimer)
				break;

			if (!_topCatBlinkEntry)
				break;

			_topCatBlinkTimer = _xp->startTimer(500);

			// Toggle highlight...
			int16 highlight;
			if (READ_UINT16(_topCatBlinkEntry + 0x0C) & 1) {
				highlight = 0;
			} else {
				highlight = 1;
			}

			highlightObject(_topCatBlinkEntry, highlight);
			break;
		}

		case etMouseMove: {
			cursorY = (int16)(eventData >> 16);
			cursorX = (int16)(eventData & 0xFFFF);

			// Hit-test against buttons...
			byte *entry = nullptr;
			int16 off = 0;

			while (true) {
				entry = getResolvedPtr(_topCatButtonsPalette, off);
				if (!entry)
					break;

				int16 entryY = READ_UINT16(entry + 4);
				int16 entryX = READ_UINT16(entry + 6);
				int16 entryH = READ_UINT16(entry + 8);
				int16 entryW = READ_UINT16(entry + 0x0A);

				if (cursorY > entryY &&
					cursorY < entryY + entryH &&
					cursorX > entryX &&
					cursorX < entryX + entryW)
					break;

				off += 4;
			}

			// Unhighlight previous entry if needed...
			if (_topCatHoveredEntry != entry &&
				_topCatHoveredEntry != nullptr &&
				_topCatHoveredEntry != _topCatBlinkEntry &&
				_topCatHoveredEntry != _topCatBackButton) {

				if (_topCatHoveredEntry == _topCatHelpButton) {
					if (_topCatCurrentAnimType != 2)
						highlightObject(_topCatHoveredEntry, 0);
				} else {
					byte *hovered = _topCatHoveredEntry;
					if (READ_UINT32(hovered) < 3 || READ_UINT32(hovered) >= 6)
						highlightObject(_topCatHoveredEntry, 0);
				}
			}

			_topCatHoveredEntry = entry;

			// Highlight new entry if applicable...
			if (!entry)
				break;

			if (entry == _topCatBlinkEntry)
				break;

			if (entry == _topCatBackButton)
				break;

			if (READ_UINT32(entry) >= 3 && READ_UINT32(entry) < 6)
				break;

			highlightObject(_topCatHoveredEntry, 1);
			break;
		}

		case etMouseDown: {
			if (exitFlag)
				break;

			exitFlag = handleActionButton(&result);
			break;
		}

		case etSound: {
			int16 soundType;
			if (soundDataPtr >= _topCatSoundInfo.data && soundDataPtr < _topCatSoundInfo.data + _topCatSoundInfo.size) {
				soundType = 1;
			} else {
				soundType = 2;
			}

			if (!maintainAnim(soundType)) {
				return 8;
			}

			break;
		}

		case etInactivity: {
			// Toggle blinking highlight...
			int16 highlight;
			if (_topCatBlinkEntry == _topCatHoveredEntry &&
				_topCatBlinkEntry != 0) {
				if (READ_UINT32(_topCatBlinkEntry) < 3 || READ_UINT32(_topCatBlinkEntry) >= 6) {
					highlight = 1;
				} else {
					highlight = 0;
				}
			} else {
				highlight = 0;
			}

			highlightObject(_topCatBlinkEntry, highlight);

			// Set help button as new blinking entry...
			_topCatBlinkEntry = _topCatHelpButton;

			if (_topCatHelpButton != 0) {
				if (READ_UINT32(_topCatBlinkEntry) < 3 || READ_UINT32(_topCatBlinkEntry) >= 6) {
					_topCatBlinkTimer = _xp->startTimer(500);
				} else {
					_topCatBlinkTimer = 0;
				}
			} else {
				_topCatBlinkTimer = 0;
			}

			highlightObject(_topCatBlinkEntry, 1);
			break;
		}

		case etTrigger: { // Palette cycle event
			if (_topCatCurrentAnimType == 2) {
				// Toggle blinking highlight...
				int16 highlight;
				if (_topCatBlinkEntry == _topCatHoveredEntry &&
					_topCatBlinkEntry != 0) {
					if (READ_UINT32(_topCatBlinkEntry) < 3 || READ_UINT32(_topCatBlinkEntry) >= 6) {
						highlight = 1;
					} else {
						highlight = 0;
					}
				} else {
					highlight = 0;
				}

				highlightObject(_topCatBlinkEntry, highlight);

				// Advance to next blinking entry...
				if (_topCatCycleStep & 1) {
					_topCatBlinkEntry = nullptr;
				} else {
					_topCatBlinkEntry = getResolvedPtr(_topCatBlinkEntries, (_topCatCycleStep >> 1) * 4);
				}

				if (_topCatBlinkEntry != 0) {
					if (READ_UINT32(_topCatBlinkEntry) < 3 || READ_UINT32(_topCatBlinkEntry) >= 6) {
						_topCatBlinkTimer = _xp->startTimer(500);
					} else {
						_topCatBlinkTimer = 0;
					}
				} else {
					_topCatBlinkTimer = 0;
				}

				highlightObject(_topCatBlinkEntry, 1);
				_topCatCycleStep++;

			} else if (_topCatCurrentAnimType == 3) {
				// Unhighlight previous...
				if (_topCatCycleStep > 3) {
					byte *prevEntry = getResolvedPtr(_topCatButtonsPalette, (_topCatCycleStep - 1) * 4);
					highlightObject(prevEntry, 0);
				} else {
					highlightObject(_topCatBackButton, 0);
				}

				// Highlight next...
				byte *nextEntry = getResolvedPtr(_topCatButtonsPalette, _topCatCycleStep * 4);
				highlightObject(nextEntry, 1);
				_topCatCycleStep++;
			} else if (_topCatCurrentAnimType == 6) {
				// Light blinking animation...
				int16 mask = READ_UINT16(_topCatBlinkSeqPtr);
				_topCatBlinkSeqPtr++;

				setScoreLights(mask);
			}

			break;
		}

		default:
			break;
		}

		if (exitFlag && _topCatAnimQueueSize == 0 && _topCatCurrentAnimType == 1) {
			if (_topCatScore != 6)
				_xp->hideCursor();

			return result;
		}
	}
}

int16 CarnivalEngine::handleActionButton(int16 *result) {
	int16 prevState = _topCatCurrentAnimType;

	switch (_topCatCurrentAnimType) {
	case 2:
	case 3:
		stopAnimation();
		_xp->stopSound();
		_topCatQueuedSoundFrames = 0;
		setAnimType(1);
		break;

	case 4:
	case 5:
	case 6:
		return 0;
	default:
		break;
	}

	if (_topCatAnimQueueSize != 0 && _topCatHoveredEntry != 0) {
		if (READ_UINT32(_topCatHoveredEntry) != 0)
			return 0;
	}

	if (!_topCatHoveredEntry)
		return 0;

	_xp->setInactivityTimer(30);

	// If blinking entry is the help button, stop blinking...
	if (_topCatBlinkEntry == _topCatHelpButton) {
		int16 highlight;
		if (_topCatBlinkEntry == _topCatHoveredEntry &&
			_topCatBlinkEntry != 0) {
			if (READ_UINT32(_topCatBlinkEntry) < 3 || READ_UINT32(_topCatBlinkEntry) >= 6) {
				highlight = 1;
			} else {
				highlight = 0;
			}
		} else {
			highlight = 0;
		}

		highlightObject(_topCatBlinkEntry, highlight);
		_topCatBlinkEntry = 0;
		_topCatBlinkTimer = 0;
		highlightObject(_topCatBlinkEntry, 1);
	}

	int32 entryType = READ_UINT32(_topCatHoveredEntry);

	if (entryType == 0) {
		*result = 8;
		return 1;
	}

	if (entryType == 1) {
		if (prevState == 2)
			return 0;

		queueAnim(2, 0); // Play help audio
		return 0;
	}

	if (entryType == 2) {
		if (prevState == 3)
			return 0;

		queueAnim(3, 0); // Play question audio
		return 0;
	}

	if (entryType < 3 || entryType >= 6)
		return 0;

	// Answer choice clicked...
	int16 answerSlot = (int16)entryType - 3;

	// Display overlay pic on the answer slot...
	int16 selectedChoiceOverlayX = READ_UINT16(_topCatAnswersScreenPositions + answerSlot * 4);
	int16 selectedChoiceOverlayY = READ_UINT16(_topCatAnswersScreenPositions + answerSlot * 4 + 2);
	byte *selectedChoiceOverlayPic = getResolvedPtr(_topCatSelectedChoiceOverlayGfx, answerSlot * 4);
	displayPic(selectedChoiceOverlayPic, selectedChoiceOverlayX, selectedChoiceOverlayY, stBack);

	_xp->updateDisplay();

	// Start palette cycle on the answer slot overlay...
	_topCatChoiceCycleState[0].startIndex = _topCatCycleSpecs[answerSlot].startIndex;
	_topCatChoiceCycleState[0].endIndex = _topCatCycleSpecs[answerSlot].endIndex;
	_topCatChoiceCycleState[0].delay = _topCatCycleSpecs[answerSlot].delay;
	_topCatChoiceCycleState[0].nextFire = _topCatCycleSpecs[answerSlot].nextFire;
	_topCatChoiceCycleState[0].active = _topCatCycleSpecs[answerSlot].active;

	_xp->startCycle(_topCatChoiceCycleState);

	// Check answer...
	int8 correctAnswer = (int8)_topCatAnswers[_topCatCurrentAnswerIdx * 3];

	if (correctAnswer == answerSlot) {
		// Correct! :-)
		queueAnim(4, 0); // Correct answer animation
		queueAnim(6, 0); // Blink the lights

		_topCatShuffledQuestions[_topCatShuffledQuestionsArrayIdx] |= 0x80; // Answered!
		_topCatScore++;

		if (_topCatScore == 6) {
			queueAnim(6, 0); // Blink the lights
			*result = 0x10;
			return 1;
		}

		queueAnim(3, 1); // Transition to next question
	} else {
		// Wrong... :-(
		queueAnim(5, 0); // Wrong answer animation
		queueAnim(3, 1); // Transition to next question
	}

	return 0;
}

void CarnivalEngine::queueAnim(int16 animType, int16 param) {
	int16 slot = _topCatAnimQueueSize;
	_topCatAnimQueueSize++;

	TopCatAnim *entry = &_topCatAnimQueue[slot];

	if (_topCatAnimQueueSize > 3) {
		_topCatAnimQueueSize--;
		return;
	}

	entry->animType = animType;

	switch (animType) {
	case 2: // Help audio
		entry->animIndex = 0x1F;
		break;

	case 3: // Question audio
		entry->transitionToNextQuestionFlag = param;
		break;

	case 4: // Correct answer
		entry->animIndex = _topCatCorrectAnimIdx;
		_topCatCorrectAnimIdx++;
		_topCatCorrectAnimIdx %= 3;
		break;

	case 5: // Wrong answer
		entry->animIndex = _topCatWrongAnimIdx + 3;
		_topCatWrongAnimIdx++;
		_topCatWrongAnimIdx %= 3;
		break;

	case 6: // Score light
		if (_topCatScore < 6)
			entry->animIndex = _topCatScore + 1;
		else
			entry->animIndex = 0;

		// Store blink sequence pointer from table
		entry->seqPtr = _topCatBlinkSeqTable[_topCatScore];
		break;
	}
}

bool CarnivalEngine::maintainAnim(int16 soundEvent) {
	int16 animDone = 0;

	switch (_topCatAnimStateMachineStep) {
	case 0: // Waiting to start next anim
		if (_topCatAnimQueueSize == 0)
			break;

		if (!startNextAnim(&_topCatShouldPlayAnswerAnim))
			return false;

		_topCatAnimStateMachineStep = 1;
		break;
	case 1: // Filling RTF buffer
		if (fillRTFBuffer()) {
			if (fillRTFBuffer())
				break;
		}

		_topCatAnimStateMachineStep = 2;
		break;
	case 2: // Waiting for sound sync
		if (!soundEvent)
			break;

		if (_topCatMaxBackgroundAnimFrames - _topCatQueuedSoundFrames != _topCatBackgroundAnimFrame)
			break;

		flushRTFSoundQueue();
		_topCatAnimStateMachineStep = 3;
		break;
	case 3: // Waiting for AV end
	case 4: // Playing AV
		if (_topCatAnimStateMachineStep == 3) {
			if (soundEvent != 2)
				break;

			_topCatAnimStateMachineStep = 4;
			_topCatMaintainSoundFlag = 1;
		}

		int16 avResult;
		if (_topCatShouldPlayAnswerAnim != 0)
			avResult = maintainAV(soundEvent == 2 ? 1 : 0);
		else
			avResult = maintainAudioPlay(soundEvent == 2 ? 1 : 0);

		if (!avResult) { // AV finished
			if (_topCatShouldPlayAnswerAnim != 0) {
				// Display background anim frame...
				byte *animFrame = getResolvedPtr(_topCatGraphicsAssets, _topCatBackgroundAnimFrame * 4);
				displayPic(animFrame, _displayX, _displayY, stFront);
			}

			animDone = 1;
		} else {
			// Check if idle sound needs maintaining...
			if (_topCatMaintainSoundFlag != 0) {
				if (!isRTFPlaying()) {
					int16 savedFrame = _topCatBackgroundAnimFrame;
					_topCatBackgroundAnimFrame = 0;
					maintainIdleSound(0);
					_topCatBackgroundAnimFrame = savedFrame;
					_topCatMaintainSoundFlag = 0;
				}
			}
		}

		break;
	}

	// Advance audio and the background animation together...
	if (soundEvent == 1 || (soundEvent == 2 && _topCatShouldPlayAnswerAnim == 0)) {
		_topCatBackgroundAnimFrame++;
		if (_topCatBackgroundAnimFrame >= _topCatMaxBackgroundAnimFrames)
			_topCatBackgroundAnimFrame = 0;

		if (soundEvent == 1) {
			if (_topCatAnimStateMachineStep == 3 || _topCatAnimStateMachineStep == 4) {
				_topCatQueuedSoundFrames--;
			} else {
				maintainIdleSound(1);
			}
		}

		// If no pending sound event, display the next background anim frame...
		uint32 peekData;
		if (_xp->peekEvent(etSound, &peekData) != etSound) {
			byte *backgroundFrame = getResolvedPtr(_topCatGraphicsAssets, _topCatBackgroundAnimFrame * 4);
			displayPic(backgroundFrame, _displayX, _displayY, stFront);
			_xp->updateDisplay();
		}
	}

	if (animDone)
		setAnimType(1);

	return true;
}

void CarnivalEngine::maintainIdleSound(int16 decrement) {
	byte *soundData = _topCatSoundInfo.data;
	int16 chunkSize = (int16)(_topCatSoundInfo.size / _topCatMaxBackgroundAnimFrames);

	if (decrement)
		_topCatQueuedSoundFrames--;

	int16 idx = _topCatBackgroundAnimFrame + _topCatQueuedSoundFrames;

	while (_topCatQueuedSoundFrames < 10) {
		_topCatQueuedSoundFrames++;

		if (idx >= _topCatMaxBackgroundAnimFrames)
			idx -= _topCatMaxBackgroundAnimFrames;

		_xp->playSound(soundData + chunkSize * idx, chunkSize, 22050);
		idx++;
	}
}

bool CarnivalEngine::startNextAnim(int16 *playAnswerAnim) {
	TopCatAnim *entry = &_topCatAnimQueue[0];
	bool startResult = false;

	if (_topCatAnimQueueSize == 0)
		return false;

	// Setup next question, if requested...
	if (entry->animType == 3) {
		if (entry->transitionToNextQuestionFlag != 0) {
			if (!setupNextQuestion(false))
				return false;

			_xp->updateDisplay();
		}

		entry->animIndex = _topCatCurrentAnswerIdx * 60 + _topCatDrawnQuestionId + 7;
	}

	int16 animType = entry->animType;

	if (animType == 6) {
		// Score light animation
		_topCatBlinkSeqPtr = entry->seqPtr;

		*playAnswerAnim = 0;
		startResult = startAnimation(_topCatAvHandle, entry->animIndex);
	} else if (animType == 3) {
		// Question audio
		_topCatCycleStep = 3;

		*playAnswerAnim = 0;
		startResult = startAnimation(_topCatAvHandle, entry->animIndex);
	} else if (animType == 2) {
		// Help audio
		_topCatCycleStep = 0;

		*playAnswerAnim = 0;
		startResult = startAnimation(_rtfHandle, entry->animIndex);
	} else {
		// Correct/wrong answer animations
		*playAnswerAnim = 1;
		setAVBufferSize(0x4B000);
		startResult = prepareAV(_topCatRtfHandle, entry->animIndex,
								_displayWidth, _displayHeight,
								_displayX, _displayY);
	}

	if (startResult) {
		setAnimType(entry->animType);
	} else {
		_topCatCurrentAnimType = 1;
		_topCatAnimStateMachineStep = 0;
		maintainIdleSound(0);
	}

	// Shift queue: copy entries 1..n down to 0..n-1
	for (int16 i = 1; i < _topCatAnimQueueSize; i++) {
		_topCatAnimQueue[i - 1] = _topCatAnimQueue[i];
	}

	_topCatAnimQueueSize--;

	return true;
}

void CarnivalEngine::setAnimType(int16 newType) {
	if (_topCatCurrentAnimType == newType)
		return;

	// Clean-up the previous state...
	switch (_topCatCurrentAnimType) {
	case 2: // Was playing the help audio
		// Stop blinking entry
		int16 highlight;
		if (_topCatBlinkEntry == _topCatHoveredEntry &&
			_topCatBlinkEntry != 0) {
			if (READ_UINT32(_topCatBlinkEntry) < 3 || READ_UINT32(_topCatBlinkEntry) >= 6) {
				highlight = 1;
			} else {
				highlight = 0;
			}
		} else {
			highlight = 0;
		}

		highlightObject(_topCatBlinkEntry, highlight);

		_topCatBlinkEntry = 0;
		_topCatBlinkTimer = 0;
		highlightObject(_topCatBlinkEntry, 1);
		break;

	case 3: // Was playing the question audio
		if (_topCatCycleStep >= 3) {
			byte *prevEntry = getResolvedPtr(_topCatButtonsPalette, (_topCatCycleStep - 1) * 4);
			highlightObject(prevEntry, 0);
		}

		highlightObject(_topCatBackButton, 0);
		break;

	case 4: // Correct answer anim
		break;

	case 5: // Wrong answer anim
	case 6: // Score lights
		if (_topCatScore != 6)
			_xp->showCursor();

		break;

	default:
		break;
	}

	// Setup the next state
	switch (newType) {
	case 1: // Idle
		maintainIdleSound(0);
		break;

	case 2: // Help audio
		break;

	case 3: // Question audio
		highlightObject(_topCatBackButton, 1);
		break;

	case 4: // Correct answer anim
	case 5: // Wrong answer anim
		_xp->hideCursor();
		break;

	default:
		break;
	}

	_topCatCurrentAnimType = newType;
	_topCatAnimStateMachineStep = 0;
}

void CarnivalEngine::highlightObject(byte *entry, int16 highlight) {
	if (!entry)
		return;

	setHelpColors(entry + (highlight ? 0x12 : 0x2E), READ_UINT16(entry + 0x0E), READ_UINT16(entry + 0x10), 7, true);

	if (highlight)
		WRITE_UINT16(entry + 0x0C, READ_UINT16(entry + 0x0C) | 1);
	else
		WRITE_UINT16(entry + 0x0C, READ_UINT16(entry + 0x0C) & ~1);

	if (!_isCDi)
		_system->updateScreen();
}

bool CarnivalEngine::setupNextQuestion(bool updateColors) {
	if (!_isCDi)
		_xp->stopCycle();

	int16 attempts = 0;
	while (attempts < 60) {
		_topCatShuffledQuestionsArrayIdx++;
		if (_topCatShuffledQuestionsArrayIdx >= 60)
			_topCatShuffledQuestionsArrayIdx = 0;

		_topCatDrawnQuestionId = (int8)_topCatShuffledQuestions[_topCatShuffledQuestionsArrayIdx];

		if ((_topCatDrawnQuestionId & 0x80) == 0)
			break; // Found a question which hasn't been answered yet...

		attempts++;
	}

	if (attempts >= 60) {
		_topCatShuffledQuestionsArrayIdx = -1;
		shuffleTopCatQuestions();
		shuffleTopCatPermutations();

		for (int16 i = 0; i < 60; i++) {
			_topCatShuffledQuestions[i] &= 0x7F; // Remove "already answered" flag from all questions...
		}

		return setupNextQuestion(updateColors);
	}

	_topCatShuffledAnswers[_topCatDrawnQuestionId]++;
	if (_topCatShuffledAnswers[_topCatDrawnQuestionId] >= 3)
		_topCatShuffledAnswers[_topCatDrawnQuestionId] = 0;

	int16 qIdx = _topCatDrawnQuestionId;
	int16 permutation = (int8)_topCatShuffledAnswers[_topCatDrawnQuestionId];
	_topCatCurrentAnswerIdx = (int8)_topCatAnswersPermutations[qIdx * 3 + permutation];

	BOLTLib *lib = _isCDi ? _cc20Lib : _topCatBoltLib;
	int16 groupId = _topCatDrawnQuestionId * 0x100 + (_isCDi ? 0x2B00 : 0x100);
	if (!getBOLTGroup(lib, groupId, 1))
		return false;

	byte *questionsAnswersGfxTable = memberAddr(lib, groupId + 4);

	// Display question pic...
	byte *questionPic = getResolvedPtr(questionsAnswersGfxTable, 0);
	if (_isCDi)
		drawPic(questionPic, getResolvedPtr(_vPort, 4), 50, 38);
	else
		displayPic(questionPic, 50, 38, stBack);

	// Display the three answer choices...
	int16 tableOff = 0;
	for (int16 i = 0; i < 3; i++) {
		int8 answerIdx = (int8)_topCatAnswers[_topCatCurrentAnswerIdx * 3 + i];

		int16 x = READ_UINT16(_topCatAnswersScreenPositions + answerIdx * 4);
		int16 y = READ_UINT16(_topCatAnswersScreenPositions + answerIdx * 4 + 2);

		byte *answerPic = getResolvedPtr(questionsAnswersGfxTable, tableOff + 4);

		if (_isCDi) {
			drawPic(answerPic, getResolvedPtr(_vPort, 4), x, y);

			byte *button = getResolvedPtr(_topCatButtonsPalette, 4 * (answerIdx + 3));

			if (button == nullptr) {
				warning("CarnivalEngine::setupNextQuestion(): The button of the answer %d is missing", answerIdx);
				freeBOLTGroup(lib, groupId, 1);
				return false;
			}

			if (updateColors) {
				for (int16 k = 0; k < 3; k++)
					setPackedColor(0x84 + 3 * i + k, READ_BE_UINT32(button + 0x2E + 4 * k));
			}

			WRITE_UINT16(button + 0x0E, 0x84 + 3 * i);
		} else {
			int16 colorShift = (answerIdx - i) * 3;
			adjustColors(answerPic, colorShift);
			displayPic(answerPic, x, y, stBack);
		}

		tableOff += 4;
	}

	if (_isCDi && updateColors)
		_flipColorChange = 1;

	freeBOLTGroup(lib, groupId, 1);

	if (_isCDi) {
		_topCatQuestionLabel = 0x20CF0000 | kTopCatQuestionLabels[_topCatCurrentAnswerIdx][_topCatDrawnQuestionId];
		_topCatQuestionDelay = (_palFlag ? 50 : 60) / 2;
		_topCatQuestionPlays = 0;
	}

	return true;
}

void CarnivalEngine::adjustColors(byte *pic, int8 shift) {
	int16 count = READ_UINT16(pic + 0x0C);
	byte *data = getResolvedPtr(pic, 0x12);

	while (count) {
		byte val = *data;

		if (val & 0x7F) {
			*data += shift;
		}

		data++;

		if (val & 0x80) {
			if (*data == 0)
				count--;
			data++;
		}
	}
}

void CarnivalEngine::shuffleTopCatQuestions() {
	int16 answerOff = 0;

	for (int16 i = 0; i < 60; i++) {
		int16 randIdx = _xp->getRandom(60);

		byte tmp = _topCatShuffledQuestions[i];
		_topCatShuffledQuestions[i] = _topCatShuffledQuestions[randIdx];
		_topCatShuffledQuestions[randIdx] = tmp;

		for (int16 j = 0; j < 3; j++) {
			int16 randJ = _xp->getRandom(3);

			byte aTmp = _topCatAnswersPermutations[answerOff + j];
			_topCatAnswersPermutations[answerOff + j] = _topCatAnswersPermutations[answerOff + randJ];
			_topCatAnswersPermutations[answerOff + randJ] = aTmp;
		}

		answerOff += 3;
	}
}

void CarnivalEngine::shuffleTopCatPermutations() {
	// Shuffle first permutation table...
	for (int16 i = 0; i < 3; i++) {
		int16 randIdx = _xp->getRandom(3);

		uint32 tmp = _topCatPermTableA[i];
		_topCatPermTableA[i] = _topCatPermTableA[randIdx];
		_topCatPermTableA[randIdx] = tmp;
	}

	// Shuffle second permutation table...
	for (int16 i = 0; i < 3; i++) {
		int16 randIdx = _xp->getRandom(3);

		uint32 tmp = _topCatPermTableB[i];
		_topCatPermTableB[i] = _topCatPermTableB[randIdx];
		_topCatPermTableB[randIdx] = tmp;
	}
}

void CarnivalEngine::getTopCatSoundInfo(BOLTLib *lib, int16 memberId, SoundInfo *soundInfo) {
	soundInfo->data = memberAddr(lib, memberId);
	soundInfo->size = memberSize(lib, memberId);
}

void CarnivalEngine::setScoreLights(int16 litMask) {
	int16 lightIdx = 0;
	int16 tableOff = 0;

	while (tableOff < 0x18) {
		byte *lightEntry = getResolvedPtr(_topCatLightsPalette, tableOff);

		int16 palStart = READ_UINT16(lightEntry) + 0x80;
		int16 colorCount = READ_UINT16(lightEntry + 4);

		int16 palDataIdx;
		if (litMask & (1 << lightIdx)) {
			palDataIdx = 0;
		} else {
			palDataIdx = colorCount;
		}

		byte *palData = lightEntry + (palDataIdx + 2) * 4;

		if (_isCDi) {
			if (colorCount > 5) {
				warning("CarnivalEngine::setScoreLights(): The light color count %d is too large", colorCount);
				colorCount = 5;
			}

			for (int16 k = 0; k < colorCount; k++)
				setPackedColor(palStart + k, READ_UINT32(palData + 4 * k));
		} else {
			_xp->setPalette(colorCount, palStart, palData);
		}

		tableOff += 4;
		lightIdx++;
	}

	if (!_isCDi)
		_system->updateScreen();
}

void CarnivalEngine::swapTopCatHelpEntry() {
	if (_isCDi)
		initDefault();

	byte *data = _boltCurrentMemberEntry->dataPtr;
	uint32 decompSize = _boltCurrentMemberEntry->decompSize;
	int16 offset = 0;

	if (data == nullptr) {
		warning("CarnivalEngine::swapTopCatHelpEntry(): The member could not be loaded");
		return;
	}

	while (offset < (int32)decompSize) {
		WRITE_UINT32(data + offset + 0x00, READ_BE_UINT32(data + offset + 0x00));
		WRITE_UINT16(data + offset + 0x04, READ_BE_UINT16(data + offset + 0x04));
		WRITE_UINT16(data + offset + 0x06, READ_BE_UINT16(data + offset + 0x06));
		WRITE_UINT16(data + offset + 0x08, READ_BE_UINT16(data + offset + 0x08));
		WRITE_UINT16(data + offset + 0x0A, READ_BE_UINT16(data + offset + 0x0A));
		WRITE_UINT16(data + offset + 0x0C, READ_BE_UINT16(data + offset + 0x0C));
		WRITE_UINT16(data + offset + 0x0E, READ_BE_UINT16(data + offset + 0x0E));
		WRITE_UINT16(data + offset + 0x10, READ_BE_UINT16(data + offset + 0x10));

		offset += 0x4A;
	}
}

int16 CarnivalEngine::playTopCatCDi() {
	byte *viewPortA = getResolvedPtr(_vPort, 0);
	byte *viewPortB = getResolvedPtr(_vPort, 4);
	byte *helpEntry = nullptr;
	byte *entry;
	byte *hit;
	byte *page;
	int16 result = 0;
	int16 done = 0;
	int16 pendingFlip = 0;
	int16 answeredWrong = 0;
	int16 answeredRight = 0;
	int16 audioType;
	int16 left;
	int16 top;
	int16 width;
	int16 height;
	int16 lit;
	int32 type;
	int16 i;

	for (i = 0; (entry = getResolvedPtr(_topCatButtonsPalette, 4 * i)) != nullptr; i++) {
		if (READ_UINT32(entry) == 1)
			helpEntry = entry;

		if (READ_UINT32(entry) == 2)
			_topCatBackButton = entry;
	}

	setHiliteFlip(_topCatBackButton, 1);
	setFlip(viewPortB);
	WRITE_BE_UINT16(viewPortA, READ_BE_UINT16(viewPortA) | 0x80);
	flipPage();
	waitFlip();
	drawPic(_topCatBackground, viewPortB, 0, 0);

	_topCatIntNode.flags &= 0xFFFE;

	_topCatCursorY = 0x78;
	_topCatCursorX = 0xC0;
	cursorPos(0xC0, 0x78);
	_currentCursorColor = (int32)0xFF00FFFF;
	cursorColor(_currentCursorColor, CDI_CURSOR_BLINK);
	showCursor();

	while (!done && !shouldQuit()) {
		waitFrame(1);
		updateTopCatCursor();

		if (_topCatHelpBlinking == 0 && _topCatAudioType == 0) {
			_topCatIdleCounter++;

			if (_topCatIdleCounter >= _topCatIdleFrames) {
				_topCatHelpBlinking = 1;

				lit = 0;
				if (_topCatBlinkEntry == _topCatHoveredEntry && _topCatBlinkEntry != nullptr) {
					if (READ_UINT32(_topCatBlinkEntry) < 3 || READ_UINT32(_topCatBlinkEntry) > 5)
						lit = 1;
				}

				setHiliteNow(_topCatBlinkEntry, lit);
				_topCatBlinkEntry = helpEntry;
				_topCatBlinkCounter = 0;
				setHiliteNow(helpEntry, 1);
			}
		}

		if (_topCatFhReady != 0 && _topCatAudioType != 0 && _topCatAudioBuffers == -1 && fhAudioStatus(2) == 0)
			_topCatAudioType = 0;

		if (answeredWrong != 0 && _topCatAnswerFrames == -1 && _topCatAudioBuffers == -1) {
			stopCycle();
			answeredWrong = 0;

			if (!setupNextQuestion(true))
				warning("CarnivalEngine::playTopCatCDi(): The next question could not be loaded");

			pendingFlip = 1;
		}

		if (_topCatAudioType == 0 && _topCatQuestionDelay != -1) {
			_topCatQuestionDelay--;

			if (_topCatQuestionDelay == 0) {
				_topCatCursorReturn = 0;
				playTopCatDiscAudio(_topCatQuestionLabel, _topCatQuestionPlays == 0 ? 2 : 3);
				_topCatQuestionPlays++;
				_topCatQuestionDelay = _topCatQuestionPlays > 0 ? -1 : _topCatTwoSecondFrames;

				if (pendingFlip != 0) {
					pendingFlip = 0;
					setHiliteFlip(_topCatBackButton, 1);
					setFlip(viewPortB);
					flipPage();
					waitFlip();
				} else {
					setHiliteNow(_topCatBackButton, 1);
				}
			}
		}

		if (_topCatCursorReturn != 0) {
			_topCatCursorReturn = 0;
			showCursor();
			_topCatInputEnabled = 1;
		}

		for (i = 0; (hit = getResolvedPtr(_topCatButtonsPalette, 4 * i)) != nullptr; i++) {
			left = (int16)READ_UINT16(hit + 4);
			top = (int16)READ_UINT16(hit + 6);
			width = (int16)READ_UINT16(hit + 8);
			height = (int16)READ_UINT16(hit + 0x0A);

			if (left <= _topCatCursorX && left + width > _topCatCursorX && top <= _topCatCursorY && top + height > _topCatCursorY)
				break;
		}

		if (hit != _topCatHoveredEntry && _topCatHoveredEntry != nullptr && _topCatHoveredEntry != _topCatBlinkEntry &&
			helpEntry != _topCatHoveredEntry && _topCatHoveredEntry != _topCatBackButton) {
			if (READ_UINT32(_topCatHoveredEntry) < 3 || READ_UINT32(_topCatHoveredEntry) > 5)
				setHiliteNow(_topCatHoveredEntry, 0);
		}

		_topCatHoveredEntry = hit;

		if (hit != nullptr && hit != _topCatBlinkEntry && hit != _topCatBackButton) {
			if (READ_UINT32(hit) < 3 || READ_UINT32(hit) > 5)
				setHiliteNow(hit, 1);
		}

		if (helpEntry != nullptr && (READ_UINT16(helpEntry + 0x0C) & 1) && _topCatAudioType != 1 &&
			helpEntry != _topCatHoveredEntry && helpEntry != _topCatBlinkEntry)
			setHiliteNow(helpEntry, 0);

		if (_topCatBlinkEntry != nullptr) {
			if (READ_UINT32(_topCatBlinkEntry) < 3 || READ_UINT32(_topCatBlinkEntry) > 5) {
				_topCatBlinkCounter++;

				if (_topCatBlinkCounter >= _topCatBlinkFrames) {
					_topCatBlinkCounter = 0;
					setHiliteNow(_topCatBlinkEntry, (READ_UINT16(_topCatBlinkEntry + 0x0C) & 1) ? 0 : 1);
				}
			}
		}

		if (_topCatAnswerFrames == -1 && answeredRight == 0 && answeredWrong == 0 && _topCatInputEnabled != 0 &&
			((_topCatController.buttonA & 1) || (_topCatController.buttonB & 1))) {
			audioType = _topCatAudioType;

			if (audioType != 0) {
				stopTopCatDiscAudio();
				setHiliteNow(_topCatBackButton, 0);

				if (audioType == 1) {
					lit = 0;
					if (helpEntry == _topCatHoveredEntry && helpEntry != nullptr) {
						if (READ_UINT32(helpEntry) < 3 || READ_UINT32(helpEntry) > 5)
							lit = 1;
					}

					setHiliteNow(helpEntry, lit);
				}
			}

			if (_topCatHoveredEntry != nullptr) {
				_topCatIdleCounter = 0;

				if (_topCatHelpBlinking != 0) {
					_topCatHelpBlinking = 0;

					lit = 0;
					if (_topCatBlinkEntry == _topCatHoveredEntry && _topCatBlinkEntry != nullptr) {
						if (READ_UINT32(_topCatBlinkEntry) < 3 || READ_UINT32(_topCatBlinkEntry) > 5)
							lit = 1;
					}

					setHiliteNow(_topCatBlinkEntry, lit);
					_topCatBlinkEntry = nullptr;
					_topCatBlinkCounter = 0;
					setHiliteNow(nullptr, 1);
				}

				_topCatQuestionDelay = -1;
				_topCatQuestionPlays = 1;

				type = (int32)READ_UINT32(_topCatHoveredEntry);

				if (type == 0) {
					result = 8;
					done = 1;
				} else if (type == 1) {
					if (audioType != 1)
						playTopCatDiscAudio(0x20CF008E, 1);
				} else if (type == 2) {
					if (audioType != 3 && audioType != 2)
						_topCatQuestionDelay = 1;
				} else if (type >= 3 && type <= 5) {
					page = viewPortPagePic(viewPortB);
					drawPic(getResolvedPtr(_topCatSelectedChoiceOverlayGfx, 4 * (type - 3)), page,
						(int16)READ_UINT16(_topCatAnswersScreenPositions + 4 * (type - 3)),
						(int16)READ_UINT16(_topCatAnswersScreenPositions + 4 * (type - 3) + 2));
					startCycleCDi(_topCatCycleData, 0);
					_topCatInputEnabled = 0;
					hideCursor();

					if ((int8)_topCatAnswers[_topCatCurrentAnswerIdx * 3] == type - 3) {
						playAnswerRl(_topCatPermTableA, 3, &_topCatCorrectNext);
						_topCatShuffledQuestions[_topCatShuffledQuestionsArrayIdx] |= 0x80;
						answeredRight = 1;
					} else {
						playAnswerRl(_topCatPermTableB, 3, &_topCatWrongNext);
						answeredWrong = 1;
					}
				} else {
					warning("CarnivalEngine::playTopCatCDi(): The hotspot type %d is not valid", type);
				}
			}
		}

		if (answeredRight != 0 && _topCatAnswerFrames == -1 && _topCatAudioBuffers == -1) {
			if (_topCatBlinkSeqPtr == nullptr) {
				_topCatBlinkSeqPtr = _topCatBlinkSeqTable[_topCatScore];
				_topCatBlinkSeqEnd = _topCatBlinkSeqPtr + (_topCatScore == 6 ? 25 : 5);
				playTopCatDiscAudio(0x20CF00B9 + _topCatScore, 4);
			} else {
				_topCatBlinkSeqPtr = nullptr;
				_topCatBlinkSeqEnd = nullptr;
				_topCatScore++;

				if (_topCatScore > 6) {
					_topCatScore = 6;
					answeredRight = 0;
					result = 0x10;
					done = 1;
				} else if (_topCatScore <= 5) {
					answeredRight = 0;
					answeredWrong = 1;
				}
			}
		}
	}

	hideCursor();
	_topCatIntNode.flags |= 1;

	while (_dsPlayback != 0 && !shouldQuit())
		pumpSignals();

	return result;
}

void CarnivalEngine::updateTopCatCursor() {
	if (!ccReadController(0, &_topCatController))
		warning("CarnivalEngine::updateTopCatCursor(): The controller could not be read");

	if (_topCatInputEnabled != 0) {
		_topCatCursorX = (int16)(_topCatCursorX + _topCatController.deltaX);
		_topCatCursorY = (int16)(_topCatCursorY + _topCatController.deltaY);
		clampCursor(&_topCatCursorX, &_topCatCursorY);
		cursorPos(_topCatCursorX, _topCatCursorY);
	}
}

void CarnivalEngine::playAnswerRl(uint32 *labels, int16 count, int16 *next) {
	if (!_topCatDsReady)
		return;

	while (_topCatBackgroundAnimFrame != 0 && !shouldQuit())
		pumpSignals();

	if (dsSeek(&_topCatFile, 1, &labels[*next]) != -1 && dsPlay(&_topCatBufferSet, 1) != -1) {
		_topCatAnswerFrames = 0;
		_topCatAudioBuffers = 0;

		(*next)++;
		if (count <= *next)
			*next = 0;
	}
}

void CarnivalEngine::playTopCatDiscAudio(uint32 label, int16 type) {
	int32 recordCount;

	if (!_topCatDsReady || label == 0)
		return;

	_topCatAudioStep = 0;
	_topCatAudioBuffers = 0;

	if (dsSeek(&_topCatFile, 1, &label) == -1)
		return;

	if (type == 2 || type == 3)
		recordCount = 5;
	else if (type == 1)
		recordCount = 0xB;
	else
		recordCount = 1;

	if (dsPlay(&_topCatBufferSet, recordCount) == -1)
		return;

	_topCatAudioType = type;
}

void CarnivalEngine::stopTopCatDiscAudio() {
	if (!_topCatDsReady)
		return;

	if (_topCatAudioBuffers != -1) {
		dsAbort();

		while (_topCatAudioBuffers != -1 && !shouldQuit())
			pumpSignals();
	}

	fhAudioStop(2);
	_topCatAudioType = 0;
}

void CarnivalEngine::setHiliteNow(byte *entry, int16 highlight) {
	highlightObject(entry, highlight);
	_colorChange = 1;
}

void CarnivalEngine::setHiliteFlip(byte *entry, int16 highlight) {
	highlightObject(entry, highlight);
	_flipColorChange = 1;
}

void CarnivalEngine::installColorMap(byte *colorMap) {
	int32 first = READ_UINT16(colorMap + 2);
	int32 last = READ_UINT16(colorMap + 4);
	byte *color = colorMap + 6;
	int32 index;

	for (index = first; index <= last; index++, color += 3)
		setPackedColor(index, (color[0] << 16) | (color[1] << 8) | color[2]);
}

void CarnivalEngine::playTopCatSound(SoundInfo *next, SoundInfo *loop) {
	_topCatSoundPending = next;
	_topCatSoundPendingLoop = loop;

	if (_topCatSoundLoop != nullptr || loop == nullptr) {
		_topCatSoundLoop = nullptr;
		_topCatSoundRunning = nullptr;
		fhAudioStop(1);
	}
}

void CarnivalEngine::loopTopCatSound() {
	_topCatSoundRunning = nullptr;
	maintainTopCatSound();
}

void CarnivalEngine::maintainTopCatSound() {
	int16 sectors;

	if (_topCatSoundRunning == nullptr && _topCatSoundLoop != nullptr) {
		_topCatSoundRunning = _topCatSoundLoop;
		sectors = (int16)(READ_BE_UINT32(_topCatSoundLoop->data + 4) / 0x900);
		fhAudioFeed(_topCatSoundLoop->data + 8, sectors, loopTopCatSoundCb, 0, 1);
		fhAudioStart(1);
	}

	if (_topCatSoundRunning == nullptr && _topCatSoundPending != nullptr) {
		_topCatSoundRunning = _topCatSoundPending;
		_topCatSoundLoop = _topCatSoundPendingLoop;
		sectors = (int16)(READ_BE_UINT32(_topCatSoundPending->data + 4) / 0x900);
		fhAudioFeed(_topCatSoundPending->data + 8, sectors, loopTopCatSoundCb, 0, 1);
		fhAudioStart(1);
		_topCatSoundPendingLoop = nullptr;
		_topCatSoundPending = nullptr;
	}
}

void CarnivalEngine::topCatInt() {
	byte *frame;

	if (_topCatAnswerFrames > 0) {
		_topCatBackgroundAnimFrame = 0;
		return;
	}

	_topCatBackgroundAnimFrame++;
	if (getResolvedPtr(_topCatGraphicsAssets, 4 * _topCatBackgroundAnimFrame) == nullptr)
		_topCatBackgroundAnimFrame = 0;

	frame = getResolvedPtr(_topCatGraphicsAssets, 4 * _topCatBackgroundAnimFrame);
	_compositor->dcWrli(_vPath, _visibleLctA, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(getResolvedPtr(frame, 0x12)));

	if (_topCatSoundRunning == nullptr)
		playTopCatSound(&_topCatSoundInfo, &_topCatSoundInfo);

	maintainTopCatSound();
}

void CarnivalEngine::playAudioData(uint32 code, DsBuffer *buffer) {
	int16 mask = _topCatAnswerFrames != -1 ? 1 : 2;

	if (_topCatAudioBuffers == 0 && mask == 1)
		playTopCatSound(nullptr, nullptr);

	fhAudioFeed(buffer->address, 1, nullptr, 0, mask);
	_topCatAudioBuffers++;

	if (_topCatAudioBuffers == 1)
		fhAudioStart(mask);
}

void CarnivalEngine::answerRlNext(uint32 code, DsBuffer *buffer) {
	_compositor->dcWrli(_vPath, _visibleLctA, 0, 0, CDI_DC_LOAD_DISPLAY_START |_compositor->busAddress(buffer->address));
	_topCatAnswerFrames++;
}

void CarnivalEngine::lightSeqNext(uint32 code, uint32 value) {
	if (_topCatBlinkSeqPtr == nullptr)
		return;

	if (_topCatBlinkSeqPtr >= _topCatBlinkSeqEnd) {
		warning("CarnivalEngine::lightSeqNext(): The light sequence is over");
		return;
	}

	int16 mask = *_topCatBlinkSeqPtr;
	_topCatBlinkSeqPtr++;
	setScoreLights(mask);
	changeColorsImm();
}

void CarnivalEngine::answerRlDone(uint32 code, uint32 value) {
	bool endOfRecord = (code & 0x100000) != 0;
	int16 step;
	int16 lit;

	if (_topCatAudioType == 2 || _topCatAudioType == 3) {
		step = _topCatAudioStep;

		if (step >= 0 && step <= 4) {
			if (step == 0 && endOfRecord)
				_topCatCursorReturn = 1;

			if (step == 1 && endOfRecord && _topCatBackButton != nullptr)
				setHiliteNow(_topCatBackButton, 0);

			if (step > 1)
				highlightObject(getResolvedPtr(_topCatButtonsPalette, 4 * (step + 1)), 0);

			if (step <= 3 && endOfRecord) {
				if (step > 0)
					highlightObject(getResolvedPtr(_topCatButtonsPalette, 4 * (step + 2)), 1);

				_topCatAudioStep++;
			}

			changeColorsImm();
		}
	} else if (_topCatAudioType == 1) {
		step = _topCatAudioStep;

		if (step >= 0 && step <= 9) {
			lit = 0;
			if (_topCatBlinkEntry == _topCatHoveredEntry && _topCatBlinkEntry != nullptr) {
				if (READ_UINT32(_topCatBlinkEntry) < 3 || READ_UINT32(_topCatBlinkEntry) > 5)
					lit = 1;
			}

			setHiliteNow(_topCatBlinkEntry, lit);

			if (endOfRecord && !(step & 1))
				_topCatBlinkEntry = getResolvedPtr(_topCatBlinkEntries, 4 * (step >> 1));
			else
				_topCatBlinkEntry = nullptr;

			_topCatBlinkCounter = 0;
			setHiliteNow(_topCatBlinkEntry, 1);
			_topCatAudioStep++;
		}
	}

	if (!endOfRecord || _dsPlayNRecords == 0) {
		_topCatAnswerFrames = -1;
		_topCatAudioBuffers = -1;
		_topCatAudioStep = -1;
	}
}

void CarnivalEngine::topCatIntCb() {
	((CarnivalEngine *)g_engine)->topCatInt();
}

void CarnivalEngine::playAudioDataCb(uint32 code, DsBuffer *buffer) {
	((CarnivalEngine *)g_engine)->playAudioData(code, buffer);
}

void CarnivalEngine::answerRlNextCb(uint32 code, DsBuffer *buffer) {
	((CarnivalEngine *)g_engine)->answerRlNext(code, buffer);
}

void CarnivalEngine::answerRlDoneCb(uint32 code, uint32 value) {
	((CarnivalEngine *)g_engine)->answerRlDone(code, value);
}

void CarnivalEngine::lightSeqNextCb(uint32 code, uint32 value) {
	((CarnivalEngine *)g_engine)->lightSeqNext(code, value);
}

void CarnivalEngine::loopTopCatSoundCb(int32 argument) {
	((CarnivalEngine *)g_engine)->loopTopCatSound();
}

} // End of namespace Carnival

} // End of namespace Bolt
