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
#include "bolt/carnival/cdi_pointer.h"

namespace Bolt {

namespace Carnival {

static const int16 kScoobyWallSoundWords[10] = { 0x27C, 0x27E, 0x278, 0x27A, 0x284, 0x286, 0x280, 0x282, 0x288, 0x28A };

int16 CarnivalEngine::scoobyLevelWord(int16 engineOffset) {
	if (_isCDi && engineOffset >= 6)
		engineOffset -= 2;

	return (int16)READ_UINT16(_scoobyLevelData + engineOffset);
}

bool CarnivalEngine::loadScoobyBaseAssets() {
	if (!getBOLTGroup(_scoobyBoltLib, _scoobyGroupBase, 1)) {
		if (_isCDi)
			warning("CarnivalEngine::loadScoobyBaseAssets(): The base group could not be loaded");

		return false;
	}

	_scoobyBaseData = memberAddr(_scoobyBoltLib, _scoobyGroupBase);

	if (_isCDi) {
		_scoobyRtfOpen = openRtf(&_scoobyFile, "scooby.rtf", CDI_RTF_ID_SCOOBY, _scoobyHeaderBuffer, _scoobyMapBuffer, nullptr, &_scoobyBufferSet) ? 1 : 0;

		if (_scoobyRtfOpen)
			setDsCallbacks(flashScoobyHelpObjectCb);
		else
			warning("CarnivalEngine::loadScoobyBaseAssets(): The real-time file could not be opened");
	}

	return true;
}

void CarnivalEngine::cleanUpScoobyBaseAssets() {
	if (_isCDi) {
		setDsCallbacks(nullptr);
		closeRtf(&_scoobyFile);
	}

	freeBOLTGroup(_scoobyBoltLib, _scoobyGroupBase, 1);
	_scoobyBaseData = nullptr;
}

void CarnivalEngine::displayPicClipHack(byte *pic, int16 offsetX, int16 offsetY, int16 *clipRect, int16 displayMode) {
	int16 clipW = clipRect[2];
	int16 clipH = clipRect[3];

	int16 picWidth = READ_UINT16(pic + 0x0A);
	byte *pixelData = getResolvedPtr(pic, 0x12);

	int32 srcOffset = (clipRect[0] - _displayX) + picWidth * (clipRect[1] - _displayY);

	_xp->blit(pixelData + srcOffset, picWidth, _scoobyTempPic.pixelData, clipW, clipW, clipH);

	_scoobyTempPic.width = clipW;
	_scoobyTempPic.height = clipH;
	_scoobyTempPic.palette = nullptr;
	_scoobyTempPic.paletteStart = 0;
	_scoobyTempPic.paletteCount = 0;
	_scoobyTempPic.flags = 0;

	if (READ_UINT16(pic) & 0x0002)
		_scoobyTempPic.flags |= 2;

	_xp->displayPic(&_scoobyTempPic,
					READ_UINT16(pic + 6) + offsetX + clipRect[0],
					READ_UINT16(pic + 8) + offsetY + clipRect[1],
					displayMode);
}

void CarnivalEngine::drawMovingWalls(int16 cellIdx, int16 direction, int16 picFrame, int16 bgFrame) {
	// Clamp frames to valid range
	if (picFrame > 5)
		picFrame = 5;

	if (bgFrame > 4)
		bgFrame = 4;

	if (picFrame < 0)
		picFrame = 0;

	if (bgFrame < 0)
		bgFrame = 0;

	int16 wallMarginX = scoobyLevelWord(0x0E);
	int16 wallMarginY = scoobyLevelWord(0x10);

	int16 posX = 0, posY = 0;
	int16 clipRect[4];
	byte **wallPics = nullptr;
	int16 wallFrame = 0;

	// Compute position along wall's primary axis
	switch (direction) {
	case 0: // up wall
		posY = _scoobyCellBounds[cellIdx].top - 1 - wallMarginY;
		break;
	case 1: // right wall
		posX = _scoobyCellBounds[cellIdx].right - wallMarginX;
		break;
	case 2: // down wall
		posY = _scoobyCellBounds[cellIdx].bottom - wallMarginY;
		break;
	case 3: // left wall
		posX = _scoobyCellBounds[cellIdx].left - 1 - wallMarginX;
		break;
	default:
		break;
	}

	// Draw wall based on orientation
	switch (direction) {
	case 1: // right wall (vertical)
	case 3: // left wall (vertical)
	{
		posY = _scoobyCellBounds[cellIdx].top + wallMarginY + 1;

		byte *basePic = _scoobyWallPicsA[3];
		int16 picW = READ_UINT16(basePic + 0x0A);
		int16 picH = READ_UINT16(basePic + 0x0C);

		clipRect[0] = posX;
		clipRect[1] = posY;
		clipRect[2] = picW;
		clipRect[3] = picH;

		wallPics = _scoobyWallPicsA;
		wallFrame = bgFrame;
		break;
	}

	case 0: // up wall (horizontal)
	case 2: // down wall (horizontal)
	{
		posX = _scoobyCellBounds[cellIdx].left + wallMarginX + 1;

		byte *basePic = _scoobyWallPicsB[4];
		int16 picW = READ_UINT16(basePic + 0x0A);
		int16 picH = READ_UINT16(basePic + 0x0C);

		clipRect[0] = posX;
		clipRect[1] = posY;
		clipRect[2] = picW;
		clipRect[3] = picH;

		wallPics = _scoobyWallPicsB;
		wallFrame = picFrame;
		break;
	}

	default:
		return;
	}

	if (_isCDi) {
		byte clip[8];
		WRITE_BE_UINT16(clip, clipRect[0]);
		WRITE_BE_UINT16(clip + 2, clipRect[1]);
		WRITE_BE_UINT16(clip + 4, clipRect[2]);
		WRITE_BE_UINT16(clip + 6, clipRect[3]);

		_clipPtr = clip;
		drawPic(_scoobyBgPic, getResolvedPtr(_vPort, 4), 0, 0);
		_clipPtr = nullptr;

		if (wallFrame != 0)
			drawPic(wallPics[wallFrame - 1], getResolvedPtr(_vPort, 4), posX, posY);
	} else {
		displayPicClipHack(_scoobyBgPic, 0, 0, clipRect, 1);

		if (wallFrame != 0)
			displayPic(wallPics[wallFrame - 1], posX, posY, 1);
	}
}

void CarnivalEngine::drawAllMovingWalls() {
	ScoobyState *state = &_scoobyGameState;

	// Phase 1: Draw open passages between adjacent cells (both sides state 2)
	for (int16 i = 0; i < 25; i++) {
		int16 col = i % 5;

		// Left wall: this cell's left and left neighbor's right both open
		if (col != 0) {
			if (state->wallStates[i][3] == 2 &&
				state->wallStates[i - 1][1] == 2) {
				drawMovingWalls(i, 3, 5, 4);
			}
		}

		// Right wall: this cell's right and right neighbor's left both open
		if (col != 4) {
			if (state->wallStates[i][1] == 2 &&
				state->wallStates[i + 1][3] == 2) {
				drawMovingWalls(i, 1, 5, 4);
			}
		}

		// Up wall: this cell's up and upper neighbor's down both open
		if (i > 4) {
			if (state->wallStates[i][0] == 2 &&
				state->wallStates[i - 5][2] == 2) {
				drawMovingWalls(i, 0, 5, 4);
			}
		}

		// Down wall: this cell's down and lower neighbor's up both open
		if (i < 20) {
			if (state->wallStates[i][2] == 2 &&
				state->wallStates[i + 5][0] == 2) {
				drawMovingWalls(i, 2, 5, 4);
			}
		}
	}

	// Phase 2: For non-current cells, draw closed moveable walls (state 1)
	// Skip if wall connects to current cell and matching border is also 1
	for (int16 i = 0; i < 25; i++) {
		if (i == state->scoobyCell)
			continue;

		for (int16 dir = 0; dir < 4; dir++) {
			if (state->wallStates[i][dir] != 1)
				continue;

			bool shouldDraw = true;

			if (i == state->leftNeighbor && dir == 1) {
				if (state->wallStates[state->scoobyCell][3] == 1)
					shouldDraw = false;
			} else if (i == state->rightNeighbor && dir == 3) {
				if (state->wallStates[state->scoobyCell][1] == 1)
					shouldDraw = false;
			} else if (i == state->upNeighbor && dir == 2) {
				if (state->wallStates[state->scoobyCell][0] == 1)
					shouldDraw = false;
			} else if (i == state->downNeighbor && dir == 0) {
				if (state->wallStates[state->scoobyCell][2] == 1)
					shouldDraw = false;
			}

			if (shouldDraw)
				drawMovingWalls(i, dir, 5, 4);
		}
	}

	// Phase 3: Draw dynamic walls (state 3) for the current cell
	for (int16 dir = 0; dir < 4; dir++) {
		if (state->wallStates[state->scoobyCell][dir] == 3) {
			drawMovingWalls(state->scoobyCell, dir, 5, 4);
		}
	}
}

void CarnivalEngine::animateTransition(int16 memberIdx) {
	_scoobyGameState.spriteFrameCount = 1;

	_scoobyGameState.frameData[0] = memberAddr(_scoobyBoltLib, _scoobyGroupBase + memberIdx - 1);

	setSSpriteFrames(&_scoobySprite, _scoobyGameState.spriteFrameCount, _scoobyGameState.frameData, 1);

	_scoobyGameState.velocityX = 0;
	_scoobyGameState.velocityY = 0;
}

void CarnivalEngine::clearPictMSb(byte *pic) {
	// Check if bit 8 of flags word at pic+0 is set (byte at pic+1, bit 0)
	if (READ_UINT16(pic) & 0x100)
		return;

	byte *pixelData = getResolvedPtr(pic, 0x12);
	uint32 size = (uint32)READ_UINT16(pic + 0x0A) * (uint32)READ_UINT16(pic + 0x0C);

	for (uint32 i = 0; i < size; i++) {
		pixelData[i] &= 0x7F;
	}
}

void CarnivalEngine::initScoobyLevelGraphics() {
	// Get palette from level data
	byte *palette = memberAddr(_scoobyBoltLib, scoobyLevelWord(0));
	byte *viewPortA = nullptr;
	byte *viewPortB = nullptr;

	// Get background pic based on display mode
	int16 picMember;
	if (_displayMode != 0) {
		picMember = scoobyLevelWord(4);
	} else {
		picMember = scoobyLevelWord(2);
	}

	_scoobyBgPic = memberAddr(_scoobyBoltLib, picMember);

	if (_isCDi) {
		viewPortA = getResolvedPtr(_vPort, 0);
		viewPortB = getResolvedPtr(_vPort, 4);

		setUpViewPort(viewPortB, _scoobyBgPic, nullptr, setUpNoSaveBackCb, addRectNoSaveBackCb, restoreNoSaveBackCb);
		setUpViewPort(viewPortA, nullptr, nullptr, setUpFillRectCb, nullptr, restoreFillRectCb);
	} else {
		clearPictMSb(_scoobyBgPic);

		// Drain non-timer events
		uint32 dummy;
		while (_xp->getEvent(etTimer, &dummy) != etTimer);

		_xp->stopCycle();
		_xp->setTransparency(false);

		// Display palette to front surface
		displayColors(palette, stBack, 0);

		// Display background to front surface
		displayPic(_scoobyBgPic, _displayX, _displayY, stFront);
		_xp->updateDisplay();

		_xp->setTransparency(true);

		// Display palette to both back surfaces
		displayColors(palette, stFront, 0);
		displayColors(palette, stBack, 1);

		// Display background to back surface
		displayPic(_scoobyBgPic, _displayX, _displayY, stBack);
	}

	drawAllMovingWalls();

	// Setup Scooby sprite
	_scoobyGameState.spriteFrameCount = 1;

	int16 spriteMember;
	if (_scoobyGameState.direction == 6) {
		spriteMember = _scoobyGroupBase + 0x23;
	} else {
		spriteMember = _scoobyGroupBase + 0x22;
	}

	_scoobyGameState.frameData[0] = memberAddr(_scoobyBoltLib, spriteMember);

	setUpSSprite(&_scoobySprite, _scoobyGameState.spriteFrameCount, _scoobyGameState.frameData, 1, 0, 0);
	setSSpriteFrames(&_scoobySprite, _scoobyGameState.spriteFrameCount, _scoobyGameState.frameData, 1);
	setSSpriteVelocity(&_scoobySprite, _scoobyGameState.velocityX, _scoobyGameState.velocityY);
	displaySSprite(&_scoobySprite, _scoobyGameState.scoobyX, _scoobyGameState.scoobyY);
	animateSSprite(&_scoobySprite, 0);

	if (_isCDi) {
		stopCycle();
		startFade(palette);
		_fadeStatus &= 0xFFFD;

		while (((_fadeStatus & 1) || _colorChange != 0) && !shouldQuit())
			pumpSignals();

		setPackedColor(0, 0xFF00);
		setPackedColor(0x80, 0xFF00);

		startCycleCDi(memberAddr(_scoobyBoltLib, scoobyLevelWord(0x0A)), 0);

		setFlip(viewPortB);
		setFlip(viewPortA);
		flipPage();
		waitFlip();

		setUpViewPort(viewPortB, _scoobyBgPic, nullptr, setUpNoSaveBackCb, addRectNoSaveBackCb, restoreNoSaveBackCb);
		drawAllMovingWalls();
	} else {
		// Setup palette cycle
		XPCycleState cycleData[4];
		byte *cycleMember = memberAddr(_scoobyBoltLib, scoobyLevelWord(0x0A));
		boltCycleToXPCycle(cycleMember, cycleData);
		_xp->startCycle(cycleData);

		_xp->updateDisplay();
	}
}

bool CarnivalEngine::initScoobyLevelAssets() {
	uint32 maxPicSize = 0;

	// Compute graphics group index from level number
	_scoobySelectedGraphicsGroup = _scoobyGroupBase + (_scoobyGameState.levelNumber - 1) * 0x100 + 0x100;

	if (!getBOLTGroup(_scoobyBoltLib, _scoobySelectedGraphicsGroup, 1)) {
		warning("CarnivalEngine::initScoobyLevelAssets(): The level group could not be loaded");
		return false;
	}

	_scoobyLevelData = memberAddr(_scoobyBoltLib, _scoobySelectedGraphicsGroup);

	// Load wall pic set A (4 pics at level data offset +6)
	for (int16 i = 0; i < 4; i++) {
		int16 memberIdx = scoobyLevelWord(6) + i;
		_scoobyWallPicsA[i] = memberAddr(_scoobyBoltLib, memberIdx);

		if (!_isCDi) {
			clearPictMSb(_scoobyWallPicsA[i]);

			uint32 picSize = (uint32)READ_UINT16(_scoobyWallPicsA[i] + 0x0A) *
							 (uint32)READ_UINT16(_scoobyWallPicsA[i] + 0x0C);
			if (picSize > maxPicSize)
				maxPicSize = picSize;
		}
	}

	// Load wall pic set B (5 pics at level data offset +8)
	for (int16 i = 0; i < 5; i++) {
		int16 memberIdx = scoobyLevelWord(8) + i;
		_scoobyWallPicsB[i] = memberAddr(_scoobyBoltLib, memberIdx);

		if (!_isCDi) {
			clearPictMSb(_scoobyWallPicsB[i]);

			uint32 picSize = (uint32)READ_UINT16(_scoobyWallPicsB[i] + 0x0A) *
							 (uint32)READ_UINT16(_scoobyWallPicsB[i] + 0x0C);
			if (picSize > maxPicSize)
				maxPicSize = picSize;
		}
	}

	if (_isCDi) {
		for (int16 i = 0; i < 3; i++) {
			_scoobyHelpEntries[i] = memberAddr(_scoobyBoltLib, scoobyLevelWord(0x0C) + i);

			if (_scoobyHelpEntries[i] == nullptr) {
				warning("CarnivalEngine::initScoobyLevelAssets(): The help object %d is missing", i);
				return false;
			}

			_scoobyHelpPics[i] = memberAddr(_scoobyBoltLib, (int16)READ_UINT16(_scoobyHelpEntries[i] + 4));

			if (_scoobyHelpPics[i] == nullptr) {
				warning("CarnivalEngine::initScoobyLevelAssets(): The picture of the help object %d is missing", i);
				return false;
			}
		}
	} else {
		// Allocate temp buffer for largest pic
		_scoobyTempPic.pixelData = (byte *)_xp->allocMem(maxPicSize);
		if (!_scoobyTempPic.pixelData)
			return false;
	}

	// Determine effective level count (capped at 10)
	if (_scoobyGameState.levelNumber > 10) {
		_scoobyLevelCount = 10;
	} else {
		_scoobyLevelCount = _scoobyGameState.levelNumber;
	}

	// Look up difficulty from global save data
	int16 levelIdx = _scoobyLevelCount - 1;
	int16 globalOffset = levelIdx * 6;
	int16 saveSlot = _scoobyGameState.slotIndex[levelIdx];
	_scoobyDifficulty = _scoobyGlobalSaveData[globalOffset + saveSlot * 2];

	// Load wall states for all 25 cells based on difficulty
	for (int16 i = 0; i < 25; i++) {
		int16 srcOffset;
		switch (_scoobyDifficulty) {
		case 0:
			srcOffset = 0x1C;
			break;
		case 1:
			srcOffset = 0xE6;
			break;
		case 2:
			srcOffset = 0x1B0;
			break;
		default:
			continue;
		}

		for (int16 j = 0; j < 4; j++) {
			_scoobyGameState.wallStates[i][j] =
				scoobyLevelWord(i * 8 + j * 2 + srcOffset);
		}
	}

	// Compute cell bounds and start positions for 5x5 grid
	int16 cellW = scoobyLevelWord(0x16);
	int16 cellH = scoobyLevelWord(0x18);

	int16 yPos = scoobyLevelWord(0x14);
	for (int16 row = 0; row < 5; row++) {
		int16 xPos = scoobyLevelWord(0x12);

		for (int16 col = 0; col < 5; col++) {
			int16 cellIdx = row * 5 + col;

			_scoobyCellBounds[cellIdx].left = xPos;
			_scoobyCellBounds[cellIdx].right = xPos + cellW - 1;
			_scoobyCellBounds[cellIdx].top = yPos;
			_scoobyCellBounds[cellIdx].bottom = yPos + cellH - 1;

			_scoobyLevelStartXY[cellIdx].x = xPos + ((uint16)cellW >> 1);
			_scoobyLevelStartXY[cellIdx].y = yPos + ((uint16)cellH >> 1);

			xPos += cellW;
		}

		yPos += cellH;
	}

	if (_isCDi) {
		for (int16 i = 0; i < 10; i++)
			_scoobyWallSoundLen[i + 1] = getScoobySoundInfo(scoobyLevelWord(kScoobyWallSoundWords[i]));

		_scoobyAmbientSoundLen[1] = getScoobySoundInfo(_scoobyGroupBase + 0x24);
		_scoobyAmbientSoundLen[2] = getScoobySoundInfo(_scoobyGroupBase + 0x25);
	}

	return true;
}

void CarnivalEngine::cleanUpScoobyLevelGraphics() {
	if (_isCDi)
		stopCycle();
	else
		_xp->stopCycle();

	freeBOLTGroup(_scoobyBoltLib, _scoobySelectedGraphicsGroup, 1);

	_scoobyLevelData = nullptr;
	_scoobyBgPic = nullptr;

	for (int16 i = 0; i < 4; i++)
		_scoobyWallPicsA[i] = nullptr;

	for (int16 i = 0; i < 5; i++)
		_scoobyWallPicsB[i] = nullptr;

	for (int16 i = 0; i < 3; i++) {
		_scoobyHelpEntries[i] = nullptr;
		_scoobyHelpPics[i] = nullptr;
	}

	_scoobyBlinkEntry = nullptr;
	_scoobyHoveredEntry = nullptr;

	for (int16 i = 0; i < 6; i++)
		_scoobyGameState.frameData[i] = nullptr;
}

void CarnivalEngine::setScoobySpriteDirection(int16 startMember) {
	_scoobyGameState.spriteFrameCount = 6;

	int16 memberIdx = _scoobyGroupBase + startMember;
	for (int16 i = 0; i < 6; i++) {
		_scoobyGameState.frameData[i] = memberAddr(_scoobyBoltLib, memberIdx + i);
	}

	setSSpriteFrames(&_scoobySprite, _scoobyGameState.spriteFrameCount, _scoobyGameState.frameData, 1);
}

void CarnivalEngine::playSoundMapScooby(int16 memberIdx) {
	if (_isCDi) {
		playSoundMap(memberAddr(_scoobyBoltLib, memberIdx));
		return;
	}

	byte *soundData = getBOLTMember(_scoobyBoltLib, memberIdx);
	uint32 soundSize = memberSize(_scoobyBoltLib, memberIdx);

	if (soundData) {
		_xp->playSound(soundData, soundSize, 22050);
	}
}

void CarnivalEngine::playWallSound() {
	if (_scoobySoundPlaying == 0)
		return;

	if (!_isCDi)
		_xp->stopSound();

	if (_scoobySoundPlaying < 1 || _scoobySoundPlaying > 10)
		return;

	playSoundMapScooby(scoobyLevelWord(kScoobyWallSoundWords[_scoobySoundPlaying - 1]));
}

void CarnivalEngine::maintainScoobySound() {
	if (_scoobySoundPlaying != 0) {
		if (_scoobySoundPlaying < 1 || _scoobySoundPlaying > 10) {
			warning("CarnivalEngine::maintainScoobySound(): The sound id %d is out of range", _scoobySoundPlaying);
			return;
		}

		_scoobySoundTimer = _scoobyWallSoundLen[_scoobySoundPlaying];
		playWallSound();
		return;
	}

	_scoobySoundTimer--;
	if (_scoobySoundTimer > 0)
		return;

	if (_scoobySoundMode != 0 && _scoobyAmbientTimer <= 0) {
		if (_scoobySoundMode > 2) {
			warning("CarnivalEngine::maintainScoobySound(): The sound mode %d is out of range", _scoobySoundMode);
			return;
		}

		_scoobyAmbientTimer = _scoobyAmbientSoundLen[_scoobySoundMode];
		updateScoobySound();
		return;
	}

	_scoobyAmbientTimer--;
}

int16 CarnivalEngine::getScoobySoundInfo(int16 memberId) {
	return (int16)soundMapFrames(memberAddr(_scoobyBoltLib, memberId));
}

void CarnivalEngine::animateWalls() {
	// Phase 1: Animate current cell's walls
	int16 curCell = _scoobyGameState.scoobyCell;

	for (int16 dir = 0; dir < 4; dir++) {
		if (_scoobyGameState.wallStates[curCell][dir] == 1) {
			// Closed wall, opening animation
			bool shouldDraw = true;

			switch (dir) {
			case 0: // up neighbor
				if (curCell - 5 == _scoobyGameState.scoobySavedCell) {
					if (_scoobyGameState.wallStates[_scoobyGameState.scoobySavedCell][2] == 1)
						shouldDraw = false;
				}

				if (shouldDraw)
					_scoobySoundPlaying = 5;

				break;
			case 1: // right neighbor
				if (curCell + 1 == _scoobyGameState.scoobySavedCell) {
					if (_scoobyGameState.wallStates[_scoobyGameState.scoobySavedCell][3] == 1)
						shouldDraw = false;
				}

				if (shouldDraw)
					_scoobySoundPlaying = 1;

				break;
			case 2: // down neighbor
				if (curCell + 5 == _scoobyGameState.scoobySavedCell) {
					if (_scoobyGameState.wallStates[_scoobyGameState.scoobySavedCell][0] == 1)
						shouldDraw = false;
				}

				if (shouldDraw)
					_scoobySoundPlaying = 5;

				break;
			case 3: // left neighbor
				if (curCell - 1 == _scoobyGameState.scoobySavedCell) {
					if (_scoobyGameState.wallStates[_scoobyGameState.scoobySavedCell][1] == 1)
						shouldDraw = false;
				}

				if (shouldDraw)
					_scoobySoundPlaying = 1;

				break;
			}

			if (shouldDraw) {
				drawMovingWalls(curCell, dir, 5 - _scoobyWallAnimStep, 4 - _scoobyWallAnimStep);
			}
		} else if (_scoobyGameState.wallStates[curCell][dir] == 3) {
			// Dynamic wall, closing animation
			if (dir == 3 || dir == 1) {
				_scoobySoundPlaying = 4;
			} else {
				_scoobySoundPlaying = 8;
			}

			drawMovingWalls(curCell, dir, _scoobyWallAnimStep, _scoobyWallAnimStep);
		}
	}

	// Phase 2: Animate saved cell's walls
	int16 savedCell = _scoobyGameState.scoobySavedCell;

	for (int16 dir = 0; dir < 4; dir++) {
		if (_scoobyGameState.wallStates[savedCell][dir] == 1) {
			// Closed wall in saved cell, closing animation
			bool shouldDraw = true;

			switch (dir) {
			case 0: // up neighbor
				if (savedCell - 5 == _scoobyGameState.scoobyCell) {
					if (_scoobyGameState.wallStates[_scoobyGameState.scoobyCell][2] == 1)
						shouldDraw = false;
				}

				if (shouldDraw)
					_scoobySoundPlaying = 6;

				break;
			case 1: // right neighbor
				if (savedCell + 1 == _scoobyGameState.scoobyCell) {
					if (_scoobyGameState.wallStates[_scoobyGameState.scoobyCell][3] == 1)
						shouldDraw = false;
				}

				if (shouldDraw)
					_scoobySoundPlaying = 2;

				break;
			case 2: // down neighbor
				if (savedCell + 5 == _scoobyGameState.scoobyCell) {
					if (_scoobyGameState.wallStates[_scoobyGameState.scoobyCell][0] == 1)
						shouldDraw = false;
				}

				if (shouldDraw)
					_scoobySoundPlaying = 6;

				break;
			case 3: // left neighbor
				if (savedCell - 1 == _scoobyGameState.scoobyCell) {
					if (_scoobyGameState.wallStates[_scoobyGameState.scoobyCell][1] == 1)
						shouldDraw = false;
				}

				if (shouldDraw)
					_scoobySoundPlaying = 2;

				break;
			}

			if (shouldDraw) {
				drawMovingWalls(savedCell, dir, _scoobyWallAnimStep, _scoobyWallAnimStep);
			}
		} else if (_scoobyGameState.wallStates[savedCell][dir] == 3) {
			// Dynamic wall in saved cell, opening animation
			if (dir == 3 || dir == 1) {
				_scoobySoundPlaying = 3;
			} else {
				_scoobySoundPlaying = 7;
			}

			drawMovingWalls(savedCell, dir, 5 - _scoobyWallAnimStep, 4 - _scoobyWallAnimStep);
		}
	}

	// Determine combined sound on first step
	if (_scoobyWallAnimStep == 1) {
		if (_scoobyWallsToClose == 0 && _scoobyWallsToOpen > 1) {
			_scoobySoundPlaying = 9;
		} else if (_scoobyWallsToClose > 1 || (_scoobyWallsToClose == 1 && _scoobyWallsToOpen >= 1)) {
			_scoobySoundPlaying = 10;
		}

		if (!_isCDi)
			playWallSound();
	} else if (_isCDi) {
		_scoobySoundPlaying = 0;
	}

	if (_isCDi)
		setFlip(getResolvedPtr(_vPort, 4));
}

void CarnivalEngine::decideDirection() {
	int16 cell = _scoobyGameState.scoobyCell;
	int16 targetDir = _scoobyGameState.transitionTarget;

	int16 primaryPos, secondaryPos, primaryCenter, secondaryCenter;
	int16 wallDir;

	switch (targetDir) {
	case 2: // right
	case 6: // left
		primaryPos = _scoobyGameState.scoobyX;
		secondaryPos = _scoobyGameState.scoobyY;
		primaryCenter = _scoobyLevelStartXY[cell].x;
		secondaryCenter = _scoobyLevelStartXY[cell].y;
		wallDir = (targetDir == 6) ? 3 : 1;

		break;
	case 0: // up
	case 4: // down
		primaryPos = _scoobyGameState.scoobyY;
		secondaryPos = _scoobyGameState.scoobyX;
		primaryCenter = _scoobyLevelStartXY[cell].y;
		secondaryCenter = _scoobyLevelStartXY[cell].x;
		wallDir = (targetDir == 0) ? 0 : 2;

		break;
	default:
		return;
	}

	if (secondaryPos == secondaryCenter) {
		// Aligned on secondary axis, can move in target direction
		_scoobyMoveRequested = 1;

		if (primaryPos == primaryCenter) {
			// At cell center, check wall
			if (_scoobyGameState.wallStates[cell][wallDir] == 2 ||
				_scoobyGameState.wallStates[cell][wallDir] == 3) {
				// Open passage or dynamic wall, stop
				_scoobyGameState.targetVelocityX = 0;
				_scoobyGameState.targetVelocityY = 0;
				return;
			}
		}

		// Wall closed, set velocity in target direction
		switch (targetDir) {
		case 0: // up
			_scoobyGameState.targetVelocityX = 0;
			_scoobyGameState.targetVelocityY = -3;
			return;
		case 2: // right
			_scoobyGameState.targetVelocityX = 3;
			_scoobyGameState.targetVelocityY = 0;
			return;
		case 4: // down
			_scoobyGameState.targetVelocityX = 0;
			_scoobyGameState.targetVelocityY = 3;
			return;
		case 6: // left
			_scoobyGameState.targetVelocityX = -3;
			_scoobyGameState.targetVelocityY = 0;
			return;
		default:
			return;
		}
	} else {
		// Not aligned on secondary axis, slide toward center
		_scoobyMoveRequested = 1;

		if (_scoobyGameState.wallStates[cell][wallDir] == 2) {
			_scoobyGameState.targetVelocityX = 0;
			_scoobyGameState.targetVelocityY = 0;
			return;
		}

		switch (targetDir) {
		case 2: // right, slide vertically
		case 6: // left
			_scoobyGameState.targetVelocityX = 0;
			if (_scoobyLevelStartXY[cell].y < _scoobyGameState.scoobyY) {
				_scoobyGameState.transitionTarget = 0;
				_scoobyGameState.targetVelocityY = -3;
			} else {
				_scoobyGameState.transitionTarget = 4;
				_scoobyGameState.targetVelocityY = 3;
			}

			return;
		case 0: // up, slide horizontally
		case 4: // down
			_scoobyGameState.targetVelocityY = 0;
			if (_scoobyLevelStartXY[cell].x < _scoobyGameState.scoobyX) {
				_scoobyGameState.transitionTarget = 6;
				_scoobyGameState.targetVelocityX = -3;
			} else {
				_scoobyGameState.transitionTarget = 2;
				_scoobyGameState.targetVelocityX = 3;
			}

			return;
		default:
			return;
		}
	}
}

void CarnivalEngine::updateScoobySound() {
	switch (_scoobySoundMode) {
	case 0:
		if (_scoobySoundPlaying == 0) {
			_xp->stopSound();
		}

		break;
	case 1:
		playSoundMapScooby(_scoobyGroupBase + 0x24);
		break;
	case 2:
		playSoundMapScooby(_scoobyGroupBase + 0x25);
		break;
	default:
		break;
	}
}

void CarnivalEngine::setScoobySound(int16 mode) {
	if (mode != _scoobySoundMode) {
		_scoobySoundMode = mode;
		updateScoobySound();
	}
}

void CarnivalEngine::updateScoobyLocation() {
	Common::Point loc;
	getSSpriteLoc(&_scoobySprite, &loc);
	_scoobyGameState.scoobyX = loc.x;
	_scoobyGameState.scoobyY = loc.y;

	// Find which cell Scooby is in
	_scoobyGameState.scoobyCell = -1;
	for (int16 i = 0; i < 25; i++) {
		if (_scoobyCellBounds[i].left > _scoobyGameState.scoobyX ||
			_scoobyCellBounds[i].right < _scoobyGameState.scoobyX ||
			_scoobyCellBounds[i].top > _scoobyGameState.scoobyY ||
			_scoobyCellBounds[i].bottom < _scoobyGameState.scoobyY) {
			continue;
		}

		// Found cell
		_scoobyGameState.scoobyCell = i;

		int16 col = i % 5;
		_scoobyGameState.leftNeighbor = (col == 0) ? -1 : i - 1;
		_scoobyGameState.rightNeighbor = (col == 4) ? -1 : i + 1;
		_scoobyGameState.upNeighbor = (i < 5) ? -1 : i - 5;
		_scoobyGameState.downNeighbor = (i > 19) ? -1 : i + 5;
		break;
	}

	if (_scoobyGameState.scoobyCell != -1)
		return;

	// Scooby is outside all cells, force movement back toward grid
	int16 gridStartX = scoobyLevelWord(0x12);
	int16 cellW = scoobyLevelWord(0x16);
	int16 gridStartY = scoobyLevelWord(0x14);
	int16 cellH = scoobyLevelWord(0x18);

	if (gridStartX > _scoobyGameState.scoobyX) {
		_scoobyGameState.velocityX = -3;
		_scoobyGameState.velocityY = 0;
		setScoobySpriteDirection(6);
	} else if (gridStartX + cellW * 5 - 1 < _scoobyGameState.scoobyX) {
		_scoobyGameState.velocityX = 3;
		_scoobyGameState.velocityY = 0;
		setScoobySpriteDirection(0);
	} else if (gridStartY > _scoobyGameState.scoobyY) {
		_scoobyGameState.velocityX = 0;
		_scoobyGameState.velocityY = -3;
		setScoobySpriteDirection(0x0C);
	} else if (gridStartY + (cellH - 1) * 5 - 1 < _scoobyGameState.scoobyY) {
		_scoobyGameState.velocityX = 0;
		_scoobyGameState.velocityY = 3;
		setScoobySpriteDirection(0x12);
	} else {
		warning("CarnivalEngine::updateScoobyLocation(): Error detecting direction to walk off screen");
	}

	int32 screenLeft = _isCDi ? 0 : _displayX;
	int32 screenRight = _isCDi ? 0x17F : _displayX + _displayWidth;
	int32 screenTop = _isCDi ? 0 : _displayY;
	int32 screenBottom = _isCDi ? 0xEF : _displayY + _displayHeight;

	// Scroll Scooby off-screen
	int16 halfW = READ_UINT16(_scoobyBaseData + 0x0A) / 2;

	while (!shouldQuit()) {
		if (screenLeft - halfW >= _scoobyGameState.scoobyX)
			break;

		if (screenRight + halfW <= _scoobyGameState.scoobyX)
			break;

		int16 halfH = READ_UINT16(_scoobyBaseData + 0x0C) / 2;
		if (screenTop - halfH >= _scoobyGameState.scoobyY)
			break;

		if (screenBottom + halfH <= _scoobyGameState.scoobyY)
			break;

		// Still visible, animate one frame
		setSSpriteVelocity(&_scoobySprite, _scoobyGameState.velocityX, _scoobyGameState.velocityY);
		animateSSprite(&_scoobySprite, 0);

		if (_isCDi) {
			setFlip(getResolvedPtr(_vPort, 0));
			flipPage();
			waitFlip();
			maintainScoobySound();
		} else {
			_xp->updateDisplay();

			uint32 dummy;
			if (_xp->getEvent(etSound, &dummy) == etSound)
				updateScoobySound();
		}

		getSSpriteLoc(&_scoobySprite, &loc);
		_scoobyGameState.scoobyX = loc.x;
		_scoobyGameState.scoobyY = loc.y;
	}

	// Scooby left the screen, level complete
	if (_isCDi)
		abortSoundMap();
	else
		_xp->stopSound();

	_scoobyGameState.levelComplete = 1;

	_scoobyGameState.levelNumber++;
	if (_scoobyGameState.levelNumber > 12)
		_scoobyGameState.levelNumber = 10;

	// Cycle slot for current level
	int16 slotIdx = _scoobyLevelCount - 1;
	_scoobyGameState.slotIndex[slotIdx]++;
	if (_scoobyGameState.slotIndex[slotIdx] == 3)
		_scoobyGameState.slotIndex[slotIdx] = 0;
}

void CarnivalEngine::updateScoobyWalls() {
	if (_scoobyWallAnimating != 0) {
		_scoobyWallAnimStep++;
		if (_scoobyWallAnimStep > 5) {
			_scoobyWallAnimating = 0;
			_scoobyWallAnimStep = 5;
		}

		animateWalls();

		if (_scoobyWallAnimating == 0) {
			_scoobyGameState.scoobySavedCell = _scoobyGameState.scoobyCell;
		}

		return;
	}

	// Not animating, check if Scooby is at cell center
	int16 curCell = _scoobyGameState.scoobyCell;
	if (_scoobyLevelStartXY[curCell].x != _scoobyGameState.scoobyX)
		return;

	if (_scoobyLevelStartXY[curCell].y != _scoobyGameState.scoobyY)
		return;

	// At cell center, update active level
	_scoobyGameState.activeLevel = _scoobyGameState.scoobyCell;

	// If same cell as saved, no wall changes needed
	if (_scoobyGameState.scoobyCell == _scoobyGameState.scoobySavedCell)
		return;

	// Detect wall changes between current and saved cells
	_scoobyWallsToOpen = 0;
	_scoobyWallsToClose = 0;

	int16 savedCell = _scoobyGameState.scoobySavedCell;

	int16 curUp = curCell - 5;
	int16 curLeft = curCell - 1;
	int16 curRight = curCell + 1;
	int16 curDown = curCell + 5;

	int16 savedUp = savedCell - 5;
	int16 savedLeft = savedCell - 1;
	int16 savedRight = savedCell + 1;
	int16 savedDown = savedCell + 5;

	for (int16 dir = 0; dir <= 3; dir++) {
		// Check current cell wall
		if (_scoobyGameState.wallStates[curCell][dir] == 3) {
			_scoobyWallAnimating = 1;
			_scoobyWallAnimStep = 1;
			_scoobyWallsToClose++;
		} else if (_scoobyGameState.wallStates[curCell][dir] == 1) {
			_scoobyWallAnimating = 1;
			_scoobyWallAnimStep = 1;
			_scoobyWallsToOpen++;

			bool cancelOpen = false;
			switch (dir) {
			case 0:
				if (curUp == savedCell &&
					_scoobyGameState.wallStates[savedCell][2] == 1)
					cancelOpen = true;

				break;
			case 1:
				if (curRight == savedCell &&
					_scoobyGameState.wallStates[savedCell][3] == 1)
					cancelOpen = true;

				break;
			case 2:
				if (curDown == savedCell &&
					_scoobyGameState.wallStates[savedCell][0] == 1)
					cancelOpen = true;

				break;
			case 3:
				if (curLeft == savedCell &&
					_scoobyGameState.wallStates[savedCell][1] == 1)
					cancelOpen = true;

				break;
			default:
				break;
			}

			if (cancelOpen)
				_scoobyWallsToOpen--;
		}

		// Check saved cell wall
		if (_scoobyGameState.wallStates[savedCell][dir] == 3) {
			_scoobyWallAnimating = 1;
			_scoobyWallAnimStep = 1;
			_scoobyWallsToOpen++;
		} else if (_scoobyGameState.wallStates[savedCell][dir] == 1) {
			_scoobyWallAnimating = 1;
			_scoobyWallAnimStep = 1;
			_scoobyWallsToClose++;

			bool cancelClose = false;
			switch (dir) {
			case 0:
				if (savedUp == curCell &&
					_scoobyGameState.wallStates[curCell][2] == 1)
					cancelClose = true;

				break;
			case 1:
				if (savedRight == curCell &&
					_scoobyGameState.wallStates[curCell][3] == 1)
					cancelClose = true;

				break;
			case 2:
				if (savedDown == curCell &&
					_scoobyGameState.wallStates[curCell][0] == 1)
					cancelClose = true;

				break;
			case 3:
				if (savedLeft == curCell &&
					_scoobyGameState.wallStates[curCell][1] == 1)
					cancelClose = true;

				break;
			default:
				break;
			}

			if (cancelClose)
				_scoobyWallsToClose--;
		}
	}

	if (_scoobyWallAnimating != 0) {
		animateWalls();
	}
}

void CarnivalEngine::updateScoobyDirection(int16 inputDir) {
	if (_isCDi) {
		ccReadController(0, &_scoobyPacket);
		inputDir = _scoobyPacket.direction;
	}

	int16 cell = _scoobyGameState.scoobyCell;

	// If at cell center, wall passable, and no transition active then accept immediately
	if (_scoobyLevelStartXY[cell].x == _scoobyGameState.scoobyX &&
		_scoobyLevelStartXY[cell].y == _scoobyGameState.scoobyY &&
		_scoobyGameState.wallStates[cell][inputDir] != 2 &&
		_scoobyTransitioning == 0) {
		_scoobyDesiredDir = inputDir;
		_scoobyInputHoldCount = 3;
		_scoobyLastInputDir = inputDir; 
	} else {
		if (_scoobyLastInputDir == inputDir) {
			_scoobyInputHoldCount++;
			if (_scoobyInputHoldCount >= 3 && _scoobyTransitioning == 0) {
				_scoobyDesiredDir = _scoobyLastInputDir;
			}
		} else {
			_scoobyInputHoldCount = 0;
			_scoobyLastInputDir = inputDir;
		}
	}

	// Resolve diagonal inputs into cardinal directions
	int16 resolvedDir = 0;

#define WALL_OPEN(c, d) (_scoobyGameState.wallStates[c][d] == 2 || _scoobyGameState.wallStates[c][d] == 3)

	switch (_scoobyDesiredDir) {
	case 0:
	case 2:
	case 4:
	case 6:
		resolvedDir = _scoobyDesiredDir;
		break;
	case 1: // up-right
		if (WALL_OPEN(cell, 0)) {
			resolvedDir = WALL_OPEN(cell, 1) ? (_scoobyDesiredDir & 0xFE) : 2;
		} else {
			resolvedDir = WALL_OPEN(cell, 1) ? 0 : (_scoobyDesiredDir & 0xFE);
		}

		break;
	case 3: // down-right
		if (WALL_OPEN(cell, 2)) {
			resolvedDir = WALL_OPEN(cell, 1) ? (_scoobyDesiredDir & 0xFE) : 2;
		} else {
			resolvedDir = WALL_OPEN(cell, 1) ? 4 : (_scoobyDesiredDir & 0xFE);
		}

		break;
	case 5: // down-left
		if (WALL_OPEN(cell, 2)) {
			resolvedDir = WALL_OPEN(cell, 3) ? (_scoobyDesiredDir & 0xFE) : 6;
		} else {
			resolvedDir = WALL_OPEN(cell, 3) ? 4 : (_scoobyDesiredDir & 0xFE);
		}

		break;
	case 7: // up-left
		if (WALL_OPEN(cell, 0)) {
			resolvedDir = WALL_OPEN(cell, 3) ? (_scoobyDesiredDir & 0xFE) : 6;
		} else {
			resolvedDir = WALL_OPEN(cell, 3) ? 0 : (_scoobyDesiredDir & 0xFE);
		}

		break;
	default:
		break;
	}

#undef WALL_OPEN

	_scoobyMoveRequested = 0;

	if (_scoobyDesiredDir == -1) {
		_scoobyMoveRequested = 1;

		if (_scoobyGameState.direction == 6) {
			_scoobyGameState.transitionTarget = -3;
		} else {
			_scoobyGameState.transitionTarget = -2;
		}

		_scoobyGameState.targetVelocityX = 0;
		_scoobyGameState.targetVelocityY = 0;
	} else {
		_scoobyGameState.transitionTarget = resolvedDir;
		decideDirection();

		if (_isCDi)
			_intPtr->frameCount = _scoobyInactivityFrames;
	}
}

void CarnivalEngine::updateScoobyTransition() {
	if (_scoobyTransitioning != 0) {
		// Active transition in progress
		switch (_scoobyTransitionTarget) {
		case -3:
			animateTransition(0x24);
			_scoobyTransitioning = 0;
			break;
		case -2:
			animateTransition(0x23);
			_scoobyTransitioning = 0;
			break;
		case 0:
			if (_scoobyTransitionFrom == 4) {
				animateTransition(0x1C);
				_scoobyTransitionFrom = 0;
			} else {
				setScoobySpriteDirection(0x0C);
				_scoobyTransitioning = 0;
			}
			break;
		case 2:
			setScoobySpriteDirection(0x0);
			_scoobyTransitioning = 0;
			break;
		case 4:
			if (_scoobyTransitionFrom == 0) {
				animateTransition(0x19);
				_scoobyTransitionFrom = 4;
			} else {
				setScoobySpriteDirection(0x12);
				_scoobyTransitioning = 0;
			}
			break;
		case 6:
			setScoobySpriteDirection(6);
			_scoobyTransitioning = 0;
			break;
		default:
			break;
		}

		if (_scoobyTransitioning == 0) {
			// Transition complete, commit state
			switch (_scoobyTransitionTarget) {
			case 0:
			case 2:
			case 4:
			case 6:
				_scoobyGameState.velocityX = _scoobyTransitionVelX;
				_scoobyGameState.velocityY = _scoobyTransitionVelY;
				break;
			default:
				break;
			}

			_scoobyGameState.currentAnim = _scoobyTransitionTarget;

			if (_scoobyTransitionTarget == 6) {
				_scoobyGameState.direction = 6;
			} else if (_scoobyGameState.currentAnim == 2) {
				_scoobyGameState.direction = 2;
			}
		}
	} else {
		// No transition active, check if one should start
		if (_scoobyMoveRequested == 0)
			goto epilogue;

		_scoobyMoveRequested = 0;

		if (_scoobyGameState.transitionTarget == _scoobyGameState.currentAnim) {
			// Same direction, just update velocity
			_scoobyGameState.velocityX = _scoobyGameState.targetVelocityX;
			_scoobyGameState.velocityY = _scoobyGameState.targetVelocityY;
			goto epilogue;
		}

		// Start new transition
		_scoobyTransitioning = 1;
		_scoobyTransitionTarget = _scoobyGameState.transitionTarget;
		_scoobyTransitionFrom = _scoobyGameState.currentAnim;
		_scoobyTransitionVelX = _scoobyGameState.targetVelocityX;
		_scoobyTransitionVelY = _scoobyGameState.targetVelocityY;

		// Pick transition animation based on current -> target direction.
		switch (_scoobyGameState.currentAnim) {
		case -3:
		case -2:
			switch (_scoobyGameState.transitionTarget) {
			case 0:
				if (_scoobyGameState.currentAnim == -2)
					animateTransition(0x1B);
				else
					animateTransition(0x1C);
				break;
			case 2:
				animateTransition(0x1D);
				break;
			case 4:
				if (_scoobyGameState.currentAnim == -2)
					animateTransition(0x19);
				else
					animateTransition(0x1A);
				break;
			case 6:
				animateTransition(0x1E);
				break;

			default:
				break;
			}
			break;
		case 0:
			switch (_scoobyGameState.transitionTarget) {
			case -3:
				animateTransition(0x1C);
				break;
			case -2:
				animateTransition(0x1B);
				break;
			case 2:
				animateTransition(0x1F);
				break;
			case 4:
				animateTransition(0x1B);
				break;
			case 6:
				animateTransition(0x20);
				break;
			default:
				break;
			}
			break;

		case 2:
			switch (_scoobyGameState.transitionTarget) {
			case -3:
				animateTransition(0x1D);
				break;
			case -2:
				animateTransition(0x1D);
				break;
			case 0:
				animateTransition(0x1F);
				break;
			case 4:
				animateTransition(0x21);
				break;
			case 6:
				animateTransition(0x19);
				break;
			default:
				break;
			}
			break;

		case 4:
			switch (_scoobyGameState.transitionTarget) {
			case -3:
				animateTransition(0x1A);
				break;
			case -2:
				animateTransition(0x19);
				break;
			case 0:
				animateTransition(0x1A);
				break;
			case 2:
				animateTransition(0x21);
				break;
			case 6:
				animateTransition(0x22);
				break;
			default:
				break;
			}
			break;

		case 6:
			switch (_scoobyGameState.transitionTarget) {
			case -3:
				animateTransition(0x1E);
				break;
			case -2:
				animateTransition(0x1E);
				break;
			case 0:
				animateTransition(0x20);
				break;
			case 2:

				animateTransition(0x1A);
				break;
			case 4:
				animateTransition(0x22);
				break;

			default:
				break;
			}
			break;

		default:
			break;
		}
	}

epilogue:
	setSSpriteVelocity(&_scoobySprite, _scoobyGameState.velocityX, _scoobyGameState.velocityY);
	animateSSprite(&_scoobySprite, 0);

	if (_isCDi)
		setFlip(getResolvedPtr(_vPort, 0));

	int16 soundMode;
	if (_scoobyGameState.currentAnim == -2 || _scoobyGameState.currentAnim == -3) {
		soundMode = 0;
	} else if (_scoobyGameState.velocityX == 0 && _scoobyGameState.velocityY == 0 && _scoobyTransitioning == 0) {
		soundMode = 2;
	} else {
		soundMode = 1;
	}

	if (_isCDi)
		_scoobySoundMode = soundMode;
	else
		setScoobySound(soundMode);
}

bool CarnivalEngine::initScoobyLevel() {
	if (!initScoobyLevelAssets())
		return false;

	// Set current level based on difficulty
	int16 level;
	switch (_scoobyDifficulty) {
	case 0:
		level = scoobyLevelWord(0x1A);
		break;
	case 1:
		level = scoobyLevelWord(0xE4);
		break;
	case 2:
		level = scoobyLevelWord(0x1AE);
		break;
	default:
		goto skipLevelSet;
	}

	_scoobyGameState.scoobyCell = level;
	_scoobyGameState.scoobySavedCell = level;

skipLevelSet:
	_scoobyGameState.activeLevel = _scoobyGameState.scoobyCell;

	// Compute neighbor levels in a 5-wide grid
	int16 col = _scoobyGameState.scoobyCell % 5;

	_scoobyGameState.leftNeighbor = (col == 0) ? -1 : _scoobyGameState.scoobyCell - 1;
	_scoobyGameState.rightNeighbor = (col == 4) ? -1 : _scoobyGameState.scoobyCell + 1;
	_scoobyGameState.upNeighbor = (_scoobyGameState.scoobyCell < 5) ? -1 : _scoobyGameState.scoobyCell - 5;
	_scoobyGameState.downNeighbor = (_scoobyGameState.scoobyCell > 19) ? -1 : _scoobyGameState.scoobyCell + 5;

	_scoobyGameState.levelComplete = 0;

	// Starting position from level table
	_scoobyGameState.scoobyX = _scoobyLevelStartXY[_scoobyGameState.activeLevel].x;
	_scoobyGameState.scoobyY = _scoobyLevelStartXY[_scoobyGameState.activeLevel].y;

	_scoobyGameState.velocityX = 0;
	_scoobyGameState.velocityY = 0;
	_scoobyGameState.targetVelocityX = 0;
	_scoobyGameState.targetVelocityY = 0;
	_scoobyGameState.currentAnim = -2;
	_scoobyGameState.transitionTarget = -2;
	_scoobyGameState.direction = 2;

	initScoobyLevelGraphics();
	return true;
}

bool CarnivalEngine::resumeScoobyLevel() {
	if (!initScoobyLevelAssets())
		return false;

	// Restore level from saved level
	_scoobyGameState.scoobyCell = _scoobyGameState.scoobySavedCell;

	// Compute neighbor levels
	int16 col = _scoobyGameState.scoobyCell % 5;

	_scoobyGameState.leftNeighbor = (col == 0) ? -1 : _scoobyGameState.scoobyCell - 1;
	_scoobyGameState.rightNeighbor = (col == 4) ? -1 : _scoobyGameState.scoobyCell + 1;
	_scoobyGameState.upNeighbor = (_scoobyGameState.scoobyCell < 5) ? -1 : _scoobyGameState.scoobyCell - 5;
	_scoobyGameState.downNeighbor = (_scoobyGameState.scoobyCell > 19) ? -1 : _scoobyGameState.scoobyCell + 5;

	// Starting position from level table
	_scoobyGameState.scoobyX = _scoobyLevelStartXY[_scoobyGameState.activeLevel].x;
	_scoobyGameState.scoobyY = _scoobyLevelStartXY[_scoobyGameState.activeLevel].y;

	initScoobyLevelGraphics();
	return true;
}

int16 CarnivalEngine::readScoobyField(Common::SeekableReadStream *stream, bool wide) {
	if (wide)
		return (int16)stream->readSint32BE();

	return stream->readSint16BE();
}

void CarnivalEngine::writeScoobyField(Common::WriteStream *stream, int16 value, bool wide) {
	if (wide)
		stream->writeSint32BE(value);
	else
		stream->writeSint16BE(value);
}

bool CarnivalEngine::initScooby() {
	_xp->randomize();

	if (_isCDi) {
		int16 framesPerSecond = _palFlag ? 50 : 60;
		_intPtr->flipReload = framesPerSecond / 12;
		_scoobyInactivityFrames = framesPerSecond * 30000 / 1000;
	}

	_scoobyMoveRequested = 0;
	_scoobyTransitioning = 0;
	_scoobyWallAnimating = 0;
	_scoobyDesiredDir = -1;
	_scoobyInputHoldCount = 0;

	if (!loadScoobyBaseAssets())
		return false;

	if (!vLoad(&_scoobyGlobalSaveData, "ScoobyGlobal")) {
		// Initialize global save data: 10 levels, 3 slots each
		for (int16 level = 0; level < 10; level++) {
			_scoobyGameState.slotIndex[level] = 0;

			int16 baseOff = level * 6;
			for (int16 j = 0; j < 3; j++) {
				_scoobyGlobalSaveData[baseOff + j * 2] = 3;
			}

			// Randomly assign difficulty values 0, 1, 2 to the 3 slots
			for (int16 j = 0; j < 3; j++) {
				int16 slot = _xp->getRandom(3);

				while (_scoobyGlobalSaveData[baseOff + slot * 2] != 3) {
					slot++;
					if (slot >= 3)
						slot = 0;
				}

				_scoobyGlobalSaveData[baseOff + slot * 2] = j;
			}
		}
	}

	byte scoobyStateBuf[0x128];
	const int recordSize = _isCDi ? 0x128 : 0x11A;
	if (!vLoad(scoobyStateBuf, "Scooby")) {
		_scoobyGameState.levelNumber = 1;

		if (!initScoobyLevel())
			return false;
	} else {
		Common::SeekableReadStream *scoobyStateReadStream = new Common::MemoryReadStream(scoobyStateBuf, recordSize, DisposeAfterUse::NO);

		_scoobyGameState.levelNumber = scoobyStateReadStream->readSint16BE(); // +0x00

		for (int i = 0; i < 10; i++) // +0x02
			_scoobyGameState.slotIndex[i] = scoobyStateReadStream->readSint16BE();

		_scoobyGameState.levelComplete = scoobyStateReadStream->readSint16BE(); // +0x16

		for (int i = 0; i < 25; i++) // +0x18
			for (int j = 0; j < 4; j++)
				_scoobyGameState.wallStates[i][j] = scoobyStateReadStream->readSint16BE();

		_scoobyGameState.scoobyCell = readScoobyField(scoobyStateReadStream, _isCDi);       // +0xE0
		_scoobyGameState.scoobySavedCell = readScoobyField(scoobyStateReadStream, _isCDi);  // +0xE2
		_scoobyGameState.leftNeighbor = readScoobyField(scoobyStateReadStream, _isCDi);     // +0xE4
		_scoobyGameState.rightNeighbor = readScoobyField(scoobyStateReadStream, _isCDi);    // +0xE6
		_scoobyGameState.upNeighbor = readScoobyField(scoobyStateReadStream, _isCDi);       // +0xE8
		_scoobyGameState.downNeighbor = readScoobyField(scoobyStateReadStream, _isCDi);     // +0xEA
		_scoobyGameState.activeLevel = readScoobyField(scoobyStateReadStream, _isCDi);      // +0xEC
		_scoobyGameState.scoobyX = scoobyStateReadStream->readSint16BE();          // +0xEE
		_scoobyGameState.scoobyY = scoobyStateReadStream->readSint16BE();          // +0xF0
		_scoobyGameState.velocityX = scoobyStateReadStream->readSint16BE();        // +0xF2
		_scoobyGameState.velocityY = scoobyStateReadStream->readSint16BE();        // +0xF4
		_scoobyGameState.targetVelocityX = scoobyStateReadStream->readSint16BE();  // +0xF6
		_scoobyGameState.targetVelocityY = scoobyStateReadStream->readSint16BE();  // +0xF8
		_scoobyGameState.transitionTarget = scoobyStateReadStream->readSint16BE(); // +0xFA
		_scoobyGameState.currentAnim = scoobyStateReadStream->readSint16BE();      // +0xFC
		_scoobyGameState.direction = scoobyStateReadStream->readSint16BE();        // +0xFE
		_scoobyGameState.spriteFrameCount = scoobyStateReadStream->readSint16BE(); // +0x100

		for (int i = 0; i < 6; i++) { // +0x102
			scoobyStateReadStream->readUint32BE(); // dummy values
			_scoobyGameState.frameData[i] = nullptr;
		}

		assert(scoobyStateReadStream->pos() == recordSize);
		delete scoobyStateReadStream;

		if (_scoobyGameState.levelComplete != 0) {
			if (!initScoobyLevel())
				return false;
		} else {
			if (!resumeScoobyLevel())
				return false;
		}
	}

	if (!_isCDi)
		_xp->setFrameRate(12);

	return true;
}

void CarnivalEngine::cleanUpScooby() {
	if (!vSave(&_scoobyGlobalSaveData, 0x3C, "ScoobyGlobal"))
		warning("CarnivalEngine::cleanUpScooby(): The global save data could not be saved");

	// Serialize the game state into a flat BE buffer
	byte scoobyStateBuf[0x128] = {0};
	const int recordSize = _isCDi ? 0x128 : 0x11A;
	Common::MemoryWriteStream *scoobyStateWriteStream = new Common::MemoryWriteStream(scoobyStateBuf, recordSize);

	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.levelNumber); // +0x00

	for (int i = 0; i < 10; i++) // +0x02
		scoobyStateWriteStream->writeSint16BE(_scoobyGameState.slotIndex[i]);

	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.levelComplete); // +0x16

	for (int i = 0; i < 25; i++) // +0x18
		for (int j = 0; j < 4; j++)
			scoobyStateWriteStream->writeSint16BE(_scoobyGameState.wallStates[i][j]);

	writeScoobyField(scoobyStateWriteStream, _scoobyGameState.scoobyCell, _isCDi);       // +0xE0
	writeScoobyField(scoobyStateWriteStream, _scoobyGameState.scoobySavedCell, _isCDi);  // +0xE2
	writeScoobyField(scoobyStateWriteStream, _scoobyGameState.leftNeighbor, _isCDi);     // +0xE4
	writeScoobyField(scoobyStateWriteStream, _scoobyGameState.rightNeighbor, _isCDi);    // +0xE6
	writeScoobyField(scoobyStateWriteStream, _scoobyGameState.upNeighbor, _isCDi);       // +0xE8
	writeScoobyField(scoobyStateWriteStream, _scoobyGameState.downNeighbor, _isCDi);     // +0xEA
	writeScoobyField(scoobyStateWriteStream, _scoobyGameState.activeLevel, _isCDi);      // +0xEC
	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.scoobyX);          // +0xEE
	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.scoobyY);          // +0xF0
	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.velocityX);        // +0xF2
	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.velocityY);        // +0xF4
	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.targetVelocityX);  // +0xF6
	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.targetVelocityY);  // +0xF8
	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.transitionTarget); // +0xFA
	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.currentAnim);      // +0xFC
	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.direction);        // +0xFE
	scoobyStateWriteStream->writeSint16BE(_scoobyGameState.spriteFrameCount); // +0x100

	for (int i = 0; i < 6; i++) // +0x102
		scoobyStateWriteStream->writeUint32BE(0); // pointers saved as zero

	// Sanity check: should be exactly the record size
	assert(scoobyStateWriteStream->pos() == recordSize);
	delete scoobyStateWriteStream;

	if (!vSave(scoobyStateBuf, recordSize, "Scooby"))
		warning("CarnivalEngine::cleanUpScooby(): The level data could not be saved");

	cleanUpScoobyLevelGraphics();
	cleanUpScoobyBaseAssets();

	if (!_isCDi) {
		if (_scoobyTempPic.pixelData) {
			_xp->freeMem(_scoobyTempPic.pixelData);
			_scoobyTempPic.pixelData = nullptr;
			_scoobyTempPic.width = 0;
			_scoobyTempPic.height = 0;
		}

		_xp->setFrameRate(0);
		_xp->fillDisplay(0, 0);
		_xp->updateDisplay();
	}
}

int16 CarnivalEngine::helpScooby() {
	int16 selection = 2;
	int16 isPlaying = 0;
	int16 soundParam = 0;
	byte *blinkEntry = nullptr;
	uint32 blinkTimer = 0;
	byte *hoveredEntry = nullptr;
	int16 animFrameIdx = -1;
	byte *backButton = nullptr;
	byte *helpButton = nullptr;

	byte *helpEntries[3];
	byte *helpPics[3];

	// If Scooby is mid-movement, stop and face idle direction
	if (_scoobyGameState.currentAnim != -2 && _scoobyGameState.currentAnim != -3) {
		_scoobyGameState.velocityX = 0;
		_scoobyGameState.velocityY = 0;

		if (_scoobyGameState.direction == 2)
			_scoobyGameState.transitionTarget = -2;
		else
			_scoobyGameState.transitionTarget = -3;

		_scoobyDesiredDir = -1;
		_scoobyInputHoldCount = 0;
		_scoobyMoveRequested = 1;

		do {
			updateScoobyTransition();
			updateScoobyWalls();
			_xp->updateDisplay();
		} while (_scoobyTransitioning != 0);

		updateScoobyTransition();
		updateScoobyWalls();
		_xp->updateDisplay();

		updateScoobyTransition();
		updateScoobyWalls();
		_xp->updateDisplay();
	}

	_xp->setFrameRate(0);
	_xp->setInactivityTimer(0);
	animateSSprite(&_scoobySprite, 0);

	// Load 3 help screen entries
	for (int16 i = 0; i < 3; i++) {
		int16 memberIdx = scoobyLevelWord(0x0C) + i;
		helpEntries[i] = memberAddr(_scoobyBoltLib, memberIdx);

		byte *entry = helpEntries[i];
		if (READ_UINT32(entry) == 2)
			backButton = entry;
		if (READ_UINT32(entry) == 1)
			helpButton = entry;

		// Clear alive flag
		WRITE_UINT32(entry + 6, READ_UINT32(entry + 6) & ~1);

		// Load and display pic
		int16 picMember = READ_UINT16(entry + 4);
		helpPics[i] = memberAddr(_scoobyBoltLib, picMember);
		displayPic(helpPics[i], 0, 0, 0);
	}

	_xp->updateDisplay();

	// Save normal palettes from each help entry
	for (int16 i = 0; i < 3; i++) {
		byte *entry = helpEntries[i];
		_xp->getPalette(READ_UINT16(entry + 0x0A), READ_UINT16(entry + 0x0C), entry + 0x42);
	}

	// Position cursor at bottom-right of second help pic
	int16 cursorX = READ_UINT16(helpPics[1] + 6) + READ_UINT16(helpPics[1] + 0x0A) - 10;
	int16 cursorY = READ_UINT16(helpPics[1] + 8) + READ_UINT16(helpPics[1] + 0x0C) - 10;
	_xp->setCursorPos(cursorX, cursorY);
	_xp->setCursorColor(0, 127, 127);
	_xp->disableController();
	_xp->showCursor();

	hoveredEntry = helpButton;
	hiliteScoobyHelpObject(helpButton, 1);

	// Event loop
	while (!shouldQuit()) {
		// Handle ongoing audio playback
		if (isPlaying != 0) {
			if (!maintainAudioPlay(soundParam)) {
				int16 hl = (backButton == hoveredEntry) ? 1 : 0;
				hiliteScoobyHelpObject(backButton, hl);
				isPlaying = 0;
			}
			soundParam = 0;
		}

		uint32 eventData;
		int16 eventType = _xp->getEvent(etEmpty, &eventData);

		switch (eventType) {
		case etTimer: {
			if (blinkEntry == nullptr)
				break;
			if (eventData != blinkTimer)
				break;

			blinkTimer = _xp->startTimer(500);

			int16 hl = (READ_UINT32(blinkEntry + 6) & 1) ? 0 : 1;
			hiliteScoobyHelpObject(blinkEntry, hl);
			break;
		}

		case etMouseMove: {
			int16 mouseX = (int32)eventData >> 16;
			int16 mouseY = (int16)eventData;

			byte *hitEntry = nullptr;
			for (int16 i = 0; i < 3; i++) {
				byte *pic = helpPics[i];
				int16 picX = READ_UINT16(pic + 6);
				int16 picY = READ_UINT16(pic + 8);
				int16 picW = READ_UINT16(pic + 0x0A);
				int16 picH = READ_UINT16(pic + 0x0C);

				if (mouseX <= picX || mouseX >= picX + picW)
					continue;
				if (mouseY <= picY || mouseY >= picY + picH)
					continue;

				hitEntry = helpEntries[i];
				break;
			}

			if (hoveredEntry != hitEntry) {
				// Un-highlight old (unless null, blinking, or back button)
				if (hoveredEntry != nullptr &&
					hoveredEntry != blinkEntry &&
					hoveredEntry != backButton) {
					hiliteScoobyHelpObject(hoveredEntry, 0);
				}

				hoveredEntry = hitEntry;

				// Highlight new (unless null or blinking)
				if (hitEntry != nullptr && hitEntry != blinkEntry) {
					hiliteScoobyHelpObject(hoveredEntry, 1);
				}
			}

			// Un-highlight back button if not actively needed
			if (backButton != nullptr) {
				if (READ_UINT32(backButton + 6) & 1) {
					if (hoveredEntry != backButton &&
						blinkEntry != backButton &&
						isPlaying == 0) {
						hiliteScoobyHelpObject(backButton, 0);
					}
				}
			}
			break;
		}

		case etMouseDown: {
			int16 wasPlaying = isPlaying;

			if (isPlaying != 0) {
				if (blinkTimer != 0) {
					_xp->killTimer(blinkTimer);
					blinkTimer = 0;
				}

				int16 hl = (backButton == hoveredEntry) ? 1 : 0;
				hiliteScoobyHelpObject(backButton, hl);

				hl = (blinkEntry == hoveredEntry) ? 1 : 0;
				hiliteScoobyHelpObject(blinkEntry, hl);

				blinkEntry = nullptr;
				stopAnimation();
				isPlaying = 0;
			}

			if (hoveredEntry == nullptr)
				break;

			selection = (int16)READ_UINT32(hoveredEntry);

			if (READ_UINT32(hoveredEntry) != 2)
				break;
			if (wasPlaying != 0)
				break;

			if (startAnimation(_rtfHandle, _isDemo ? 23 : 28)) {
				animFrameIdx = 0;
				isPlaying = 1;
			}
			break;
		}

		case etSound:
			soundParam = 1;
			break;

		case etTrigger: {
			if (isPlaying == 0)
				break;
			if (animFrameIdx < 0)
				break;

			int16 hl = (blinkEntry == hoveredEntry) ? 1 : 0;
			hiliteScoobyHelpObject(blinkEntry, hl);

			if (animFrameIdx == 0)
				blinkEntry = helpEntries[1];
			else if (animFrameIdx == 2)
				blinkEntry = helpEntries[2];
			else
				blinkEntry = nullptr;

			if (blinkEntry != nullptr) {
				blinkTimer = _xp->startTimer(500);
			} else {
				if (blinkTimer != 0) {
					_xp->killTimer(blinkTimer);
					blinkTimer = 0;
				}
			}

			hiliteScoobyHelpObject(blinkEntry, 1);
			animFrameIdx++;
			break;
		}

		default:
			break;
		}

		// Exit conditions
		if (selection == 0 || selection == 1)
			break;
	}

	// Clean-up
	_xp->hideCursor();
	_xp->enableController();

	hiliteScoobyHelpObject(helpEntries[0], 0);

	for (int16 i = 0; i < 3; i++) {
		hiliteScoobyHelpObject(helpEntries[i], 0);
	}

	animateSSprite(&_scoobySprite, 0);
	_xp->updateDisplay();
	_xp->setFrameRate(12);

	return selection;
}

void CarnivalEngine::hiliteScoobyHelpObject(byte *entry, int16 highlight) {
	if (!entry)
		return;

	setHelpColors(entry + ((highlight != 0) ? 0x0E : 0x42), READ_UINT16(entry + 0x0A), READ_UINT16(entry + 0x0C), 13, false);

	if (highlight != 0)
		WRITE_UINT32(entry + 6, READ_UINT32(entry + 6) | 1);
	else
		WRITE_UINT32(entry + 6, READ_UINT32(entry + 6) & ~1);
}

void CarnivalEngine::flashScoobyHelpObject(uint32 code, uint32 value) {
	bool endOfRecord = (code & 0x100000) != 0;

	if (_scoobyHelpFrame >= 0 && _scoobyHelpFrame < 2 * kScoobyHelpBlinkSteps) {
		hiliteScoobyHelpObject(_scoobyBlinkEntry, _scoobyBlinkEntry == _scoobyHoveredEntry ? 1 : 0);

		if (endOfRecord) {
			if (_scoobyHelpFrame == 0)
				_scoobyBlinkEntry = _scoobyHelpEntries[1];
			else if (_scoobyHelpFrame == 2)
				_scoobyBlinkEntry = _scoobyHelpEntries[2];
			else
				_scoobyBlinkEntry = nullptr;

			_scoobyBlinkTimer = 0;
			hiliteScoobyHelpObject(_scoobyBlinkEntry, 1);
		}

		_scoobyHelpFrame++;
	}

	if (!endOfRecord || _dsPlayNRecords == 0) {
		_scoobyHelpFrame = -1;
		_scoobyBlinkEntry = nullptr;
	}
}

void CarnivalEngine::flashScoobyHelpObjectCb(uint32 code, uint32 value) {
	((CarnivalEngine *)g_engine)->flashScoobyHelpObject(code, value);
}

int16 CarnivalEngine::helpScoobyCDi() {
	byte *viewPortA = getResolvedPtr(_vPort, 0);
	byte *pic = _scoobyHelpPics[1];
	int16 cursorX = (int16)(READ_UINT16(pic + 6) + READ_UINT16(pic + 0x0A) - 10);
	int16 cursorY = (int16)(READ_UINT16(pic + 8) + READ_UINT16(pic + 0x0C) - 10);
	byte *backButton = nullptr;
	int16 framesPerSecond = _palFlag ? 50 : 60;
	int16 blinkFrames = framesPerSecond * 500 / 1000;
	int16 result = 0;
	bool done = false;

	animateSSprite(&_scoobySprite, 0);

	for (int16 i = 0; i <= 2; i++)
		drawPic(_scoobyHelpPics[i], viewPortA, 0, 0);

	setFlip(viewPortA);
	flipPage();
	waitFlip();

	for (int16 i = 0; i <= 2; i++) {
		byte *entry = _scoobyHelpEntries[i];

		if (READ_UINT32(entry) == 2)
			backButton = entry;

		for (int16 k = 0; k < (int16)READ_UINT16(entry + 0x0C); k++)
			WRITE_UINT32(entry + 0x42 + 4 * k, getPackedColor((uint16)((int16)READ_UINT16(entry + 0x0A) + k)));

		WRITE_UINT32(entry + 6, READ_UINT32(entry + 6) & ~1);
	}

	cursorPos(cursorX, cursorY);
	_currentCursorColor = 0xFFFF;
	cursorColor(0xFFFF, CDI_CURSOR_BLINK);
	showCursor();

	_scoobyHoveredEntry = nullptr;

	while (!done && !shouldQuit()) {
		waitFrame(1);
		ccReadController(0, &_scoobyPacket);

		cursorX += _scoobyPacket.deltaX;
		cursorY += _scoobyPacket.deltaY;
		clampCursor(&cursorX, &cursorY);
		cursorPos(cursorX, cursorY);

		byte *hitEntry = nullptr;
		for (int16 i = 0; i <= 2; i++) {
			byte *helpPic = _scoobyHelpPics[i];
			int16 picX = (int16)READ_UINT16(helpPic + 6);
			int16 picY = (int16)READ_UINT16(helpPic + 8);

			if (cursorX < picX)
				continue;

			if (picX + (int32)READ_UINT16(helpPic + 0x0A) <= cursorX)
				continue;

			if (cursorY < picY)
				continue;

			if (picY + (int32)READ_UINT16(helpPic + 0x0C) <= cursorY)
				continue;

			hitEntry = _scoobyHelpEntries[i];
			break;
		}

		if (hitEntry != _scoobyHoveredEntry) {
			if (_scoobyHoveredEntry != nullptr && _scoobyHoveredEntry != _scoobyBlinkEntry && _scoobyHoveredEntry != backButton)
				hiliteScoobyHelpObject(_scoobyHoveredEntry, 0);

			_scoobyHoveredEntry = hitEntry;

			if (hitEntry != nullptr && hitEntry != _scoobyBlinkEntry)
				hiliteScoobyHelpObject(hitEntry, 1);

			_colorChange = 1;
		}

		if (backButton != nullptr && (READ_UINT32(backButton + 6) & 1)) {
			if ((_scoobyRtfOpen == 0 || _dsPlayback == 0) && _scoobyHoveredEntry != backButton && _scoobyBlinkEntry != backButton) {
				hiliteScoobyHelpObject(backButton, 0);
				_colorChange = 1;
			}
		}

		if (_scoobyBlinkEntry != nullptr) {
			_scoobyBlinkTimer++;

			if (blinkFrames <= _scoobyBlinkTimer) {
				_scoobyBlinkTimer = 0;
				hiliteScoobyHelpObject(_scoobyBlinkEntry, (READ_UINT32(_scoobyBlinkEntry + 6) & 1) == 0 ? 1 : 0);
				_colorChange = 1;
			}
		}

		if (((_scoobyPacket.buttonA | _scoobyPacket.buttonB) & 1) == 0)
			continue;

		int16 playing = _dsPlayback;
		if (playing != 0) {
			hiliteScoobyHelpObject(backButton, backButton == _scoobyHoveredEntry ? 1 : 0);
			_colorChange = 1;
			dsAbort();
		}

		if (_scoobyHoveredEntry == nullptr)
			continue;

		uint32 type = READ_UINT32(_scoobyHoveredEntry);
		if (type == 0) {
			result = (int16)type;
			done = true;
		} else if (type == 1) {
			_scoobyShowHelp = 0;
			result = (int16)type;
			done = true;
		} else if (type == 2) {
			if (playing != 0)
				continue;

			if (_scoobyRtfOpen == 0)
				continue;

			uint32 label = 0xBBB30001;
			if (dsSeek(&_scoobyFile, 1, &label) == -1)
				continue;

			if (dsPlay(&_scoobyBufferSet, 2 * kScoobyHelpBlinkSteps + 1) == -1)
				continue;

			_scoobyHelpFrame = 0;
		} else {
			warning("CarnivalEngine::helpScoobyCDi(): Unknown help object ID %d", (int)type);
		}
	}

	hideCursor();
	hiliteScoobyHelpObject(_scoobyHelpEntries[0], 0);
	_colorChange = 1;

	waitFrame(framesPerSecond / 3);

	for (int16 i = 0; i <= 2; i++)
		hiliteScoobyHelpObject(_scoobyHelpEntries[i], 0);

	animateSSprite(&_scoobySprite, 0);
	setFlip(viewPortA);
	flipPage();
	waitFlip();

	return result;
}

int16 CarnivalEngine::playScoobyCDi() {
	int16 result = 0x10;
	int16 inputDir = -1;

	_intPtr->frameCount = _scoobyInactivityFrames;
	_intPtr->frameStep = 0xFFFF;

	ccReadController(0, &_scoobyPacket);
	ccReadController(0, &_scoobyPacket);

	while (!shouldQuit()) {
		updateScoobyLocation();

		if (_scoobyGameState.levelComplete != 0)
			break;

		updateScoobyDirection(inputDir);
		updateScoobyTransition();
		updateScoobyWalls();
		flipPage();
		waitFlip();
		maintainScoobySound();

		if (_scoobyShowHelp == 0 && (int16)_intPtr->frameCount > 0 && ((_scoobyPacket.buttonA | _scoobyPacket.buttonB) & 1) == 0)
			continue;

		if (_scoobyGameState.currentAnim != -2 && _scoobyGameState.currentAnim != -3) {
			_scoobyGameState.velocityX = 0;
			_scoobyGameState.velocityY = 0;

			if (_scoobyGameState.direction == 2)
				_scoobyGameState.transitionTarget = -2;
			else
				_scoobyGameState.transitionTarget = -3;

			_scoobyDesiredDir = -1;
			_scoobyInputHoldCount = 0;
			_scoobyMoveRequested = 1;

			while (_scoobyTransitioning != 0 && !shouldQuit()) {
				updateScoobyTransition();
				updateScoobyWalls();
				flipPage();
				waitFlip();
			}

			updateScoobyTransition();
			updateScoobyWalls();
			flipPage();
			waitFlip();

			updateScoobyTransition();
			updateScoobyWalls();
			flipPage();
			waitFlip();
		}

		if (helpScoobyCDi() == 0) {
			result = 5;
			break;
		}

		_scoobyMoveRequested = 0;
		_intPtr->frameCount = _scoobyInactivityFrames;
	}

	if (result == 0x10 && _scoobyGameState.levelComplete == 0)
		result = 5;

	return result;
}

int16 CarnivalEngine::xpDirToBOLTDir(uint32 xpDir) {
	// xpDir packs (X << 16 | Y & 0xFFFF) where X,Y are -1/0/1
	// Returns BOLT direction:
	//   0=up,   1=up-right,  2=right, 3=down-right,
	//   4=down, 5=down-left, 6=left,  7=up-left,    -1=none

	static const uint32 dirTable[] = {
		0xFFFF0000, // X=-1, Y= 0 -> 6 (left)
		0xFFFF0001, // X=-1, Y= 1 -> 5 (down-left)
		0xFFFFFFFF, // X=-1, Y=-1 -> 7 (up-left)
		0x00000000, // X= 0, Y= 0 -> -1 (none)
		0x00000001, // X= 0, Y= 1 -> 4 (down)
		0x0000FFFF, // X= 0, Y=-1 -> 0 (up)
		0x00010000, // X= 1, Y= 0 -> 2 (right)
		0x00010001, // X= 1, Y= 1 -> 3 (down-right)
		0x0001FFFF, // X= 1, Y=-1 -> 1 (up-right)
	};

	static const int16 dirMap[] = {6, 5, 7, -1, 4, 0, 2, 3, 1};

	for (int i = 0; i < 9; i++) {
		if (dirTable[i] == xpDir)
			return dirMap[i];
	}

	return 0;
}

int16 CarnivalEngine::playScooby() {
	if (_isCDi)
		return playScoobyCDi();

	int16 inputDir = -1;

	// Check if help screen should show on startup
	if (_scoobyShowHelp != 0) {
		int16 helpResult = helpScooby();
		if (helpResult == 0)
			return 5; // exit/quit
	}

	_scoobyShowHelp = 0;
	_xp->enableController();

	// Main game loop
	while (!shouldQuit()) {
		updateScoobyLocation();

		// Level complete?
		if (_scoobyGameState.levelComplete != 0)
			return 16;

		// Poll for event
		uint32 eventData;
		int16 eventType = _xp->getEvent(etEmpty, &eventData);

		switch (eventType) {
		case etJoystick:
			if (eventData != 0)
				_xp->setInactivityTimer(30);

			inputDir = xpDirToBOLTDir(eventData);
			break;

		case etMouseDown:
		case etInactivity:
			if (helpScooby() == 0)
				return 5;
			_scoobyMoveRequested = 0;
			break;

		case etSound:
			_scoobySoundPlaying = 0;
			updateScoobySound();
			break;

		default:
			break;
		}

		updateScoobyDirection(inputDir);
		updateScoobyTransition();
		updateScoobyWalls();
		_xp->updateDisplay();
	}

	return 0;
}

int16 CarnivalEngine::scoobyGame(int16 prevBooth) {
	int16 result = 5;
	int16 prevInactivity = 0;

	if (_isCDi) {
		_scoobyBoltLib = _boothsBoltLib;
		_scoobyGroupBase = 0x4000;
	} else {
		if (!openBOLTLib(&_scoobyBoltLib, &_scoobyBoltCallbacks, assetPath("scooby.blt").c_str()))
			return result;

		_scoobyGroupBase = 0;
		prevInactivity = _xp->setInactivityTimer(30);
	}

	if (initScooby()) {
		if (_isCDi)
			_pointer->setSteeringAllowed(true);

		result = playScooby();

		if (_isCDi)
			_pointer->setSteeringAllowed(false);
	}

	cleanUpScooby();

	if (_isCDi) {
		_scoobyBoltLib = nullptr;
	} else {
		_xp->setInactivityTimer(prevInactivity);
		closeBOLTLib(&_scoobyBoltLib);
	}

	return result;
}

void CarnivalEngine::swapScoobyHelpEntry() {
	byte *data = _boltCurrentMemberEntry->dataPtr;
	if (data == nullptr)
		return;

	WRITE_UINT32(data, READ_BE_UINT32(data));
	WRITE_UINT16(data + 4, READ_BE_UINT16(data + 4));
	WRITE_UINT32(data + 6, READ_BE_UINT32(data + 6));
	WRITE_UINT16(data + 0x0A, READ_BE_UINT16(data + 0x0A));
	WRITE_UINT16(data + 0x0C, READ_BE_UINT16(data + 0x0C));

	if (_isCDi) {
		for (int16 i = 0; i < 13; i++)
			WRITE_UINT32(data + 0x0E + 4 * i, READ_BE_UINT32(data + 0x0E + 4 * i));
	} else {
		unpackColors(13, data + 0x0E);
	}
}

void CarnivalEngine::swapScoobyWordArray() {
	byte *data = _boltCurrentMemberEntry->dataPtr;
	if (data == nullptr)
		return;

	int16 count = _boltCurrentMemberEntry->decompSize >> 1;

	for (int16 i = 0; i < count; i++) {
		WRITE_UINT16(data, READ_BE_UINT16(data));
		data += 2;
	}
}

} // End of namespace Carnival

} // End of namespace Bolt
