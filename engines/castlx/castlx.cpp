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

#include "castlx/castlx.h"
#include "castlx/sound.h"
#include "castlx/detection.h"
#include "castlx/console.h"
#include "castlx/fonts.h"
#include "common/scummsys.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/file.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "graphics/font.h"
#include "graphics/fontman.h"
#include "graphics/palette.h"
#include "graphics/paletteman.h"
#include "graphics/wincursor.h"

namespace Castlx {

CastlxEngine *g_engine;

CastlxEngine::CastlxEngine(OSystem *syst, const ADGameDescription *gameDesc) : Engine(syst),
	_gameDescription(gameDesc), _rnd("Castlx") {
	g_engine = this;

	// Add the game folder to the search manager path variable
	const Common::FSNode gameDataDir(ConfMan.getPath("path"));

	SearchMan.addSubDirectoryMatching(gameDataDir, "SONG1");
	SearchMan.addSubDirectoryMatching(gameDataDir, "GESTION1");
	SearchMan.addSubDirectoryMatching(gameDataDir, "SPRIT1/PC");
	
	_surfaceF = _surfaceV = nullptr;
	_surfaceB = nullptr;
	_gstPtr = nullptr;
	_curGstPtr = nullptr;
	_song0 = _song1 = nullptr;
	_song0Size = _song1Size = 0;
	_sound = new Sound();
	_lastFileSize = 0;
	_nativeCallDepth = 0;
	_word2A302 = nullptr;
	_backgroundImgPtr = nullptr;
	_gstEndPtr = nullptr;

	for (int i = 0; i < 128; ++i) {
		_keyPressed[i] = 0;
		_keyReleasePending[i] = 0;
	}
	_keycode = 0;
	_buttonReleasePending = 0;
	_lastTimerMillis = _lastPresentMillis = _lastRetraceMillis = _lastYieldMillis = 0;
	_timerAccum = 0;

	for (int i = 0; i < 63; ++i) {
		_opcodes[i]._keyword = "";
		_opcodes[i]._opcodePtr = nullptr;
	}

	_label._keyword = "";
	_label._gstLabelPtr = nullptr;
	_mousePosX = _mousePosY = 0;
	_oldMousePosX = _oldMousePosY = 0;
	_mouseMinX = _mouseMaxX = 0;
	_mouseMinY = _mouseMaxY = 0;

	for (int i = 0; i < 16; ++i) {
		_defineArray[i]._name = "";
		_defineArray[i]._value = 0;
	}

	_paletteFctStart = _paletteFctCounter = 0;
	_filename = "";

	_postGstSegment = nullptr;
	for (int i = 0; i < 5; ++i)
		_spritePtr[i] = _postGstSegment;

	for (int i = 0; i < 768; ++i) {
		_loadedPalette[i] = 0;
		_currentPalette[i] = 0;
		_fadePalette[i] = 0;
	}

	for (int i = 0; i < 3; ++i) {
		_blendingCol1[i] = 60;
		_unkCol2[i] = 60;
	}

	_flagEnableHotspots = 0;
	_mouseButtonStatus = 0;

	for (int i = 0; i < 14; ++i)
		_hardcodedLogic[i] = nullptr;

	_opCopyY = _opCopyX = 0;
	_opCopyHeight = _opCopyWidth = 0;
	_dirtyY = _dirtyX = _dirtyHeight = _dirtyWidth = 0;
	_blitOpaqueOnce = 0;
	_int8Counter3 = 0;
	_musicStarted = 0;
	_soundDisabled = 0;
	_songIndex = 0;
	_musicActive = 0;
	_musicCheckCounter = 200;
	_musicStopped = 0xFF;
	_roomFileNumber = 0;
	_displayMessageRect = 0;
	_meltDrip = true;
	
	for (int i = 0; i < 256; ++i)
		_blending1Map[i] = 0;
	_soundDevice = 0;

	_hotspotX = _hotspotY = 0;
	_hotspotWidth = _hotspotHeight = 0;
	_msgPosY = _msgPosX = 0;
	_hotspotHit = 0;
	
	_selectedObjectFlags = 0;
	_anyObjectSlot = 0;
	_messageDuration = 0;
	_lastQueueSlot = -1;
	_roomChanged = false;
	_messageMaxLineLength = 0;
	_blitBoundaryMinX = _blitBoundaryMinY = 0;
	_blitBoundaryMaxX = 320;
	_blitBoundaryMaxY = 400;

	_centerMessage = false;
	_boundaryType = 0;
	_messageType = -1;
	_actionMenuY = 130;
	_actionMenuX = 30;
	_actionMenuMode = 0;
	_lastActionShown = -1;
	_hoveredActionBox = 0;
	_hotspotName = "";

	_kitchenDrawerOpen = 0;
	_cellarLightLevel = 0;
	_blitDissolveOnce = 0;
	_dissolveLevel = 0;

	for (int i = 0; i < 62; ++i) {
		_inventory[i] = 0;
		_trashbin[i] = 0;
	}

	// Room 00 flags
	_ageChecked = false;
	// Room 01 flags
	_selectedObjectId = -1;
	memset(_savedPalette, 0, sizeof(_savedPalette));
	memset(_flags, 0, sizeof(_flags));
	_pendingRoom = -1;
	memset(_inventorySavedPalette, 0, sizeof(_inventorySavedPalette));
	_savedSpriteBank2 = nullptr;
	_int8SlowCounter2 = 0;
	_tickCount = 0;
	
	initMessages();
}

CastlxEngine::~CastlxEngine() {
	delete _screen;
	delete[] _gstPtr;
	delete _sound;
	_menuScreenCopy.free();
	delete[] _song0;
	delete[] _song1;
	delete[] _backgroundImgPtr;
	if (_surfaceF)
		_surfaceF->free();
	if (_surfaceV)
		_surfaceV->free();
	if (_surfaceB)
		_surfaceB->free();
	
	delete _surfaceF;
	delete _surfaceV;
	delete _surfaceB;
}

uint32 CastlxEngine::getFeatures() const {
	return _gameDescription->flags;
}

Common::String CastlxEngine::getGameId() const {
	return _gameDescription->gameId;
}

int CastlxEngine::skipNoiseInString(byte **bufferPtr) {
	byte *oldPtr = *bufferPtr;
	byte *curPtr = *bufferPtr;

	byte curByte = *curPtr;
	while (curByte != 0 && curByte != 0xA && curByte != 0xD) {
		if (curByte == '=' || curByte == '.' || curByte == '"' || curByte == '\'' || curByte <= 0x20) {
			curByte = *++curPtr;
			continue;
		}
		*bufferPtr = curPtr;
		return 1;
	}
	*bufferPtr = oldPtr;
	return 0;
}

void CastlxEngine::skipEndOfLine(byte **bufferPtr) {
	byte *curPtr = *bufferPtr;

	byte curByte = *curPtr;
	while (curByte != 0 && curByte != 0xA && curByte != 0xD)
			curByte = *++curPtr;

	*bufferPtr = curPtr;
}

int CastlxEngine::parseString(byte **bufferPtr) {
	byte *curPtr = *bufferPtr;
	byte curByte = *curPtr;

	if (curByte == '\'' || curByte == '"') {
		int retVal = *++curPtr;
		curPtr += 2;
		*bufferPtr = curPtr;
		return retVal;
	}

	if (curByte == 'h' || curByte == 'H') {
		int retVal = 0;
		for (int i = 0; i < 4; ++i) {
			retVal <<= 4;
			curByte = *++curPtr;
			if (curByte >= 'a' && curByte <= 'z')
				curByte &= 0xDF;

			if (curByte >= 0x41)
				curByte -= 0x37;
			else
				curByte -= 0x30;

			retVal += curByte;
		}
		*bufferPtr = curPtr;
		return retVal;
	}

	if (curByte == '_') {
		++curPtr;
		*bufferPtr = curPtr;
		Common::String defName = copyBuffer(bufferPtr);
		for (int i = 0; i < 16; ++i) {
			if (_defineArray[i]._name.equalsIgnoreCase(defName))
				return i;
		}
		error("parseString - parsing error, defName %s not found", defName.c_str());
	}

	if (curByte == 'x' || curByte == 'X') {
		++curPtr;
		*bufferPtr = curPtr;
		return _mousePosX;
	}

	if (curByte == 'y' || curByte == 'Y') {
		++curPtr;
		*bufferPtr = curPtr;
		return _mousePosY;
	}

	int retval = 0;
	for (int i = 0; i < 5; ++i) {
		if (curByte < 0x30 || curByte > 0x39)
			break;

		retval *= 10;
		retval += (curByte - 0x30);
		curByte = *++curPtr;
	}
	*bufferPtr = curPtr;
	return retval;
}

Common::String CastlxEngine::copyBuffer(byte **srcBufferPtr) {
	Common::String destStr = "";
	byte* curPtr = *srcBufferPtr;
	byte curByte = *curPtr;
	// Note: In comparison to the original, added a check on '=' in order to reuse this function in various places.
	// This shouldn't be an issue, but this is a reminder in case a problem appears with a missing substring containing '='
	while (curByte != 0xA && curByte != 0xD && curByte != '#' && curByte != ' ' && curByte != '\'' && curByte != '"' && curByte !=0x9 && curByte != '=') {
		destStr += curByte;
		curByte = *++curPtr;
	}

	*srcBufferPtr = curPtr;
	return destStr;
}

/**
 * @brief Wait for the next vertical retrace (70 Hz on VGA), then show the visible page
 */
void CastlxEngine::waitRetrace() {
	uint32 now = _system->getMillis();
	uint32 next = _lastRetraceMillis + 14;
	if (now < next && next - now <= 14)
		_system->delayMillis(next - now);
	_lastRetraceMillis = _system->getMillis();

	pollInput();
	presentScreen(true);
}

void CastlxEngine::loadImgFile(Common::String &filename) {
	_backgroundImgPtr = loadFile(filename);
}

/**
 * @brief Apply ScummVM's sound settings. Not in the original: the Music and SFX volumes are applied by the
 * driver, as music and effects share the AdLib chip. "Mute all" and F10 only set both volumes to 0: the music
 * keeps playing silently, so nothing needs to be stopped or restarted
 */
void CastlxEngine::syncSoundSettings() {
	Engine::syncSoundSettings();

	bool mute = ConfMan.hasKey("mute") && ConfMan.getBool("mute");
	_soundDisabled = mute ? 1 : 0;
	if (_sound)
		_sound->setVolumes(mute ? 0 : ConfMan.getInt("music_volume"), mute ? 0 : ConfMan.getInt("sfx_volume"));
}

/**
 * @brief F10 switches the music and the sound effects off or on
 */
void CastlxEngine::handleSoundOnOff() {
	if (!_keyPressed[0x44])
		return;

	eraseAllMessages();
	_blendingCol1[0] = 200;
	_blendingCol1[1] = 0;
	_blendingCol1[2] = 0;
	createTransparencyMapping();

	// The original stops the music and doesn't start the next songs. It doesn't affect the sounds.
	// In this implementation, F10 toggles ScummVM's "Mute all" instead, which silences the driver without stopping it, including sounds.
	ConfMan.setBool("mute", !_soundDisabled);
	syncSoundSettings();
	displayInfoMessage(_soundDisabled ? &_txtSoundOff : &_txtSoundOn, 90, 150);

	cleanEvents();
	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
	createTransparencyMapping();

	int endTime = _int8Counter3 + 750;
	_keycode = 0;
	while (!_mouseButtonStatus && !_keycode && _int8Counter3 <= endTime && !shouldQuit())
		waitRetrace();

	eraseAllMessages();
	cleanEvents();
}

int CastlxEngine::getRandom(int max) {
	return _rnd.getRandomNumber(max);
}

/**
 * @brief Wait until all mouse buttons and keys are released
*/
void CastlxEngine::cleanEvents() {
	debugC(5, kDebugScript, "cleanEvents");

	do {
		getRandom(1);
		pollInput();
		_system->delayMillis(5);
	} while ((_mouseButtonStatus || isAnyKeyPressed()) && !shouldQuit());

	_flagEnableHotspots = 0;
	_keycode = 0;
}

/**
 * @brief Advance the INT 8 counters. The original timer runs at 1193182 / 0x2000 = 145.65 Hz.
 */
void CastlxEngine::updateTimers() {
	uint32 now = _system->getMillis();
	_timerAccum += (uint64)(now - _lastTimerMillis) * 1193182;
	_lastTimerMillis = now;

	const uint64 tickUnit = 8192 * 1000;
	uint32 ticks = (uint32)(_timerAccum / tickUnit);
	_timerAccum %= tickUnit;
	_int8Counter3 += ticks;
	_int8SlowCounter2 += (_tickCount + ticks) / 3 - _tickCount / 3;
	_tickCount += ticks;

	// Every 200 ticks, the original asks the driver whether the song is still playing (0xFFFF: every channel stopped)
	// and would then restart it.
	// Original bug fixed: the test is followed by an unconditional jump, so the restart is never reached and the
	// music plays only once
	if (!ticks || !_soundDevice || !_musicActive || _musicStopped)
		return;

	if (ticks < _musicCheckCounter) {
		_musicCheckCounter -= ticks;
		return;
	}

	_musicCheckCounter = 200;
	if (_sound->control(0, 0x10, 0) == 0xFFFF) {
		_sound->control(0, 0x40, 0);
		_sound->control(0, 0x80, 0x2800);
	}
}

/**
 * @brief Show the visible page (_surfaceV). Unless forced, limited to about 60 frames per second.
 */
void CastlxEngine::presentScreen(bool force) {
	uint32 now = _system->getMillis();
	if (!force && now - _lastPresentMillis < 16)
		return;

	_lastPresentMillis = now;
	_system->copyRectToScreen(_surfaceV->getPixels(), _surfaceV->pitch, 0, 0, 640, 400);
	_system->updateScreen();
}

/**
 * @brief Replace the INT 9 and INT 33h polling of the original.
 * Releases are applied on the next call, so that a short key press is seen at least once.
 */
void CastlxEngine::pollInput() {
	for (int i = 0; i < 128; ++i) {
		if (_keyReleasePending[i]) {
			_keyPressed[i] = 0;
			_keyReleasePending[i] = 0;
		}
	}
	_mouseButtonStatus &= ~_buttonReleasePending;
	_buttonReleasePending = 0;

	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_KEYDOWN: {
			byte scancode = keycodeToScancode(event.kbd.keycode);
			if (scancode) {
				_keyPressed[scancode] = 0xFF;
				_keyReleasePending[scancode] = 0;
				_keycode = scancode;
			}
			break;
		}
		case Common::EVENT_KEYUP: {
			byte scancode = keycodeToScancode(event.kbd.keycode);
			if (scancode) {
				_keyReleasePending[scancode] = 1;
				_keycode = 0;
			}
			break;
		}
		case Common::EVENT_LBUTTONDOWN:
			_mouseButtonStatus |= 1;
			_buttonReleasePending &= ~1;
			break;
		case Common::EVENT_LBUTTONUP:
			_buttonReleasePending |= 1;
			break;
		case Common::EVENT_RBUTTONDOWN:
			_mouseButtonStatus |= 2;
			_buttonReleasePending &= ~2;
			break;
		case Common::EVENT_RBUTTONUP:
			_buttonReleasePending |= 2;
			break;
		default:
			break;
		}
	}

	// Like the original: X is halved (320 space), Y is kept even. The original then falls through into
	// setMousePosition, so the real cursor is moved back inside the limits too
	Common::Point mousePos = _eventMan->getMousePos();
	int16 clippedX = CLIP<int16>(mousePos.x, _mouseMinX, _mouseMaxX);
	int16 clippedY = CLIP<int16>(mousePos.y, _mouseMinY, _mouseMaxY);
	if (clippedX != mousePos.x || clippedY != mousePos.y)
		g_system->warpMouse(clippedX, clippedY);
	_mousePosX = clippedX >> 1;
	_mousePosY = clippedY & ~1;

	updateTimers();
	presentScreen(false);

	// Script busy loops (WAIT + JUMP) must not take the whole CPU
	uint32 now = _system->getMillis();
	if (now - _lastYieldMillis >= 10) {
		_lastYieldMillis = now;
		_system->delayMillis(1);
	}
}

bool CastlxEngine::isAnyKeyPressed() const {
	for (int i = 1; i < 128; ++i) {
		if (_keyPressed[i])
			return true;
	}
	return false;
}

/**
 * @brief Map a ScummVM keycode to a PC set 1 scancode (QWERTY layout), 0 if unused
 */
byte CastlxEngine::keycodeToScancode(Common::KeyCode keycode) {
	static const byte letters[26] = {
		0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32, // A-M
		0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C  // N-Z
	};

	if (keycode >= Common::KEYCODE_a && keycode <= Common::KEYCODE_z)
		return letters[keycode - Common::KEYCODE_a];
	if (keycode >= Common::KEYCODE_1 && keycode <= Common::KEYCODE_9)
		return 0x02 + (keycode - Common::KEYCODE_1);
	if (keycode >= Common::KEYCODE_F1 && keycode <= Common::KEYCODE_F10)
		return 0x3B + (keycode - Common::KEYCODE_F1);

	switch (keycode) {
	case Common::KEYCODE_0:         return 0x0B;
	case Common::KEYCODE_ESCAPE:    return 0x01;
	case Common::KEYCODE_BACKSPACE: return 0x0E;
	case Common::KEYCODE_TAB:       return 0x0F;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:  return 0x1C;
	case Common::KEYCODE_LCTRL:
	case Common::KEYCODE_RCTRL:     return 0x1D;
	case Common::KEYCODE_LSHIFT:    return 0x2A;
	case Common::KEYCODE_RSHIFT:    return 0x36;
	case Common::KEYCODE_LALT:
	case Common::KEYCODE_RALT:      return 0x38;
	case Common::KEYCODE_SPACE:     return 0x39;
	case Common::KEYCODE_UP:        return 0x48;
	case Common::KEYCODE_LEFT:      return 0x4B;
	case Common::KEYCODE_RIGHT:     return 0x4D;
	case Common::KEYCODE_DOWN:      return 0x50;
	case Common::KEYCODE_DELETE:    return 0x53;
	default:                        return 0;
	}
}

/**
 * @brief initMouse - Init mouse variables
 * @param minX 
 * @param minY 
 * @param width 
 * @param height 
*/
void CastlxEngine::initMouse(int16 minX, int16 minY, int16 width, int16 height) {
	_mouseMinX = minX;
	_mouseMinY = minY;
	_mouseMaxX = minX + width;
	_mouseMaxY = minY + height;

	// The original draws its own cursor (AFFMOUSEV/F). A system cursor with its own palette is used instead,
	// so that it doesn't depend on the room palette
	Graphics::Cursor *cursor = Graphics::makeDefaultWinCursor();
	CursorMan.replaceCursor(cursor);
	CursorMan.disableCursorPalette(false);
	CursorMan.showMouse(true);
	delete cursor;
}

/**
 * @brief setMousePosition - Set Mouse Position
 * @param posX 
 * @param posY 
*/
void CastlxEngine::setMousePosition(int16 posX, int16 posY) {
	// Mouse driver coordinates, like INT 33h/4: X in 0..639, Y in 0..199
	g_system->warpMouse(posX, posY * 2);
	_mousePosX = posX >> 1;
	_mousePosY = (posY * 2) & ~1;
}

/**
 * @brief Same registers as the original: cx = minX, dx = minY (driver X, screen Y), bx = width, ax = height
 */
void CastlxEngine::setMouseMinMax(int16 minX, int16 minY, int16 width, int16 height) {
	_mouseMinX = minX;
	_mouseMinY = minY;
	_mouseMaxX = minX + width;
	_mouseMaxY = minY + height;
}

void CastlxEngine::getMouseStateClipped() {
	pollInput();
}

/**
 * @brief Wait for a number of slow timer ticks (48.5 Hz)
 */
void CastlxEngine::waitSlowTicks(int count) {
	_int8SlowCounter2 = 0;
	while (_int8SlowCounter2 < count && !shouldQuit())
		waitRetrace();
}

/**
 * @brief Play a sound effect of the song file being played.
 * The original tests the sound flags but never acts on them, so effects are played even with the sound off
 */
void CastlxEngine::playSoundEffect(int id) {
	// Original bug fixed: the original tests the sound flags but has no jumps after the tests. With the sound
	// switched off, the effects are now silenced by the volume (see syncSoundSettings)
	if (!_musicActive || !_soundDevice)
		return;

	_sound->playEffect(id, 0x80, 1);
}

/**
 * @brief Opcode: Load Image
 * @param buffer 
*/
void CastlxEngine::opLOADIMG(byte **buffer) {
	skipNoiseInString(buffer);
	_filename = copyBuffer(buffer);
	debugC(5, kDebugScript, "opLOADIMG %s", _filename.c_str());

	loadImgFile(_filename);
	loadImgToSurface(_backgroundImgPtr, _surfaceF);
}

void CastlxEngine::opLOADIMG() {
	debugC(5, kDebugScript, "opLOADIMG %s", _filename.c_str());

	loadImgFile(_filename);
	loadImgToSurface(_backgroundImgPtr, _surfaceF);
}

void CastlxEngine::opEXIT(byte **buffer) { warning("STUB - opEXIT - Not used in the scripts of Castl'X"); }

void CastlxEngine::opTEMPO(byte **buffer) { warning("STUB - opTEMPO - Not used in the scripts of Castl'X"); }

/**
 * @brief opCode : Remove palette from/to
 * @param buffer 
*/
void CastlxEngine::opOTEPALETTE(byte **buffer) {
	skipNoiseInString(buffer);
	_paletteFctStart = parseString(buffer);
	skipNoiseInString(buffer);
	_paletteFctCounter = parseString(buffer);
	fadeToBlack();
	debugC(5, kDebugScript, "opOTEPALETTE %d %d", _paletteFctStart, _paletteFctCounter);
}

void CastlxEngine::opOTEPALETTE(int start, int end) {
	_paletteFctStart = start;
	_paletteFctCounter = end;
	fadeToBlack();
}

/**
 * @brief Opcode: Set palette
 * @param buffer
*/
void CastlxEngine::opMETPALETTE(byte **buffer) {
	if (!_nativeCallDepth) {
		skipNoiseInString(buffer);
		_paletteFctStart = parseString(buffer);
		skipNoiseInString(buffer);
		_paletteFctCounter = parseString(buffer);
	}
	debugC(5, kDebugScript, "opMETPALETTE %d %d", _paletteFctStart, _paletteFctCounter);
	fadeFromBlack(_loadedPalette);
}

/**
 * @brief Opcode: Define
 * @param bufferPtr 
*/
void CastlxEngine::opDEF(byte **bufferPtr) {
	skipNoiseInString(bufferPtr);
	int index = parseString(bufferPtr);
	skipNoiseInString(bufferPtr);
	_defineArray[index]._name = copyBuffer(bufferPtr);

	debugC(5, kDebugScript, "opDEF - %d %s", index, _defineArray[index]._name.c_str());
}

/**
 * @brief  Opcode: set name
 * @param buffer 
*/
void CastlxEngine::opNAME(byte **buffer) {
	skipNoiseInString(buffer);
	int index = parseString(buffer);
	skipNoiseInString(buffer);
	int value = parseString(buffer);

	_defineArray[index]._value = value;

	debugC(5, kDebugScript, "opNAME - index %d set to %d", index, value);
}

/**
 * @brief Opcode: IF _variable=value command...
 * When the test holds, the rest of the line runs as a new command, else it's skipped like a comment.
 * @note As in the original, the variable name only ends on a space or '=', so in practice only '=' works:
 *       with '>' or '<' the operator becomes part of the name, which then matches no variable.
 *       The original also skips the line when the variable is the first one (_Salle).
 */
void CastlxEngine::opIF(byte **buffer) {
	skipNoiseInString(buffer);
	byte *curPtr = *buffer;

	int index = -1;
	if (*curPtr == '_') {
		Common::String name;
		for (++curPtr; *curPtr > ' ' && *curPtr != '='; ++curPtr)
			name += *curPtr;
		for (int i = 0; i < 16; ++i) {
			if (!_defineArray[i]._name.empty() && _defineArray[i]._name.equalsIgnoreCase(name)) {
				index = i;
				break;
			}
		}
	}

	bool result = false;
	if (index > 0) {
		byte op = *curPtr;
		if (op == '=' || op == '>' || op == '<') {
			// The original tests '<' then '>' on the same character, so "<>" behaves like '<'
			*buffer = curPtr + 1;
			uint16 value = (uint16)parseString(buffer);
			uint16 current = (uint16)_defineArray[index]._value;
			if (op == '=')
				result = (current == value);
			else if (op == '>')
				result = (current > value);
			else
				result = (current < value);
			curPtr = *buffer;
		}
	}

	debugC(5, kDebugScript, "opIF - variable %d: %s", index, result ? "true" : "false");
	if (!result) {
		while (curPtr < _gstEndPtr && *curPtr != 0x0A && *curPtr != 0x0D && *curPtr)
			++curPtr;
	}
	*buffer = curPtr;
}

void CastlxEngine::opLabel(byte **buffer) {
	// No needed implementation, it's just a label
	debugC(5, kDebugScript, "opLabel");
}

/**
 * @brief Opcode: Jump to Label
 * @note This implementation differs from the one in the original, it was easier to keep track of the label and jump to it, rather than re-parsing the whole script, looking for a (random) label.
 *       Keeping the label offset and it's name is far more readable and works for all the scripts. 
 * @param buffer 
*/
void CastlxEngine::opJUMP(byte **buffer) {
	skipNoiseInString(buffer);
	Common::String targetLabel = copyBuffer(buffer);
	debugC(5, kDebugScript,"opJUMP %s", targetLabel.c_str());
	if (targetLabel.equalsIgnoreCase(_label._keyword))
		*buffer = _label._gstLabelPtr;
	else
		warning("Label not found %s (found %s)", targetLabel.c_str(), _label._keyword.c_str());
}

void CastlxEngine::opCALL(byte **buffer) { warning("STUB - opCALL - Not used in the scripts of Castl'X"); }

void CastlxEngine::opRETURN(byte **buffer) { warning("STUB - opRETURN - Not used in the scripts of Castl'X"); }

void CastlxEngine::opUNCALL(byte **buffer) { warning("STUB - opUNCALL - Not used in the scripts of Castl'X"); }

void CastlxEngine::opKEY(byte **buffer) { warning("STUB - opKEY - Not used in the scripts of Castl'X"); }

void CastlxEngine::opRESO(byte **buffer) { warning("STUB - opRESO - Not used in the scripts of Castl'X"); }

/**
 * @brief Opcode: set timer
 * @param buffer 
*/
void CastlxEngine::opTIMER(byte **buffer) {
	skipNoiseInString(buffer);
	int delay = parseString(buffer);
	_int8Counter3 = delay;
	debugC(5, kDebugScript, "opTIMER %d", delay);
}

/**
 * @brief Followed by a loop, it corresponds to a while. Only used once in script 00
 * @param buffer 
*/
void CastlxEngine::opWAIT(byte **buffer) {
	skipNoiseInString(buffer);
	int target = parseString(buffer);

	if (_int8Counter3 <= target) {
		debugC(9, kDebugScript, "opWAIT - Condition not met %d > %d", _int8Counter3, target);
		return;
	}

	skipEndOfLine(buffer);
}

void CastlxEngine::opTIMEPLAY(byte **buffer) { warning("STUB - opTIMEPLAY - Not used in the scripts of Castl'X"); }

void CastlxEngine::opPLAYFLI(byte **buffer) { warning("STUB - opPLAYFLI - Not used in the scripts of Castl'X"); }

void CastlxEngine::opPLAYFLX(byte **buffer) { warning("STUB - opPLAYFLX - Not used in the scripts of Castl'X"); }

void CastlxEngine::opCLIPPLAY(byte **buffer) { warning("STUB - opCLIPPLAY - Not used in the scripts of Castl'X"); }

// The original draws its software cursor here. ScummVM uses a system cursor.
void CastlxEngine::opAFFMOUSEV(byte **buffer) { debugC(9, kDebugScript, "opAFFMOUSEV"); }

void CastlxEngine::opAFFMOUSEF(byte **buffer) { warning("STUB - opAFFMOUSEF - Not used in the scripts of Castl'X"); }

/**
 * @brief Opcode: wait for retrace
 * @param buffer 
*/
void CastlxEngine::opVBL(byte **buffer) {
	waitRetrace();
}

void CastlxEngine::opDummy(byte **buffer) { error("Unexpected call to opDummy"); }

void CastlxEngine::opOPENFLI(byte **buffer) { warning("STUB - opOPENFLI - Not used in the scripts of Castl'X"); }

void CastlxEngine::opOPENFLX(byte **buffer) { warning("STUB - opOPENFLX - Not used in the scripts of Castl'X"); }

void CastlxEngine::opENDPLAY(byte **buffer) { warning("STUB - opENDPLAY - Not used in the scripts of Castl'X"); }

void CastlxEngine::opSETMOUSE(byte **buffer) { warning("STUB - opSETMOUSE - Not used in the scripts of Castl'X"); }

void CastlxEngine::opCLIPMOUSE(byte **buffer) { warning("STUB - opCLIPMOUSE - Not used in the scripts of Castl'X"); }

/**
 * @brief Opcode: Load GST file
 * @param buffer 
*/
void CastlxEngine::opLOAD(byte **buffer) {
	debugC(5, kDebugScript, "opLOAD");
	skipNoiseInString(buffer);
	int index = parseString(buffer);
	loadGst(index);
	cleanEvents();
	_int8Counter3 = 0;
}

/**
 * @brief Opcode: Load sprite
 * @param buffer 
*/
void CastlxEngine::opLOADSPR(byte **buffer) {
	skipNoiseInString(buffer);
	_filename = copyBuffer(buffer);
	skipNoiseInString(buffer);
	int index = parseString(buffer);

	debugC(5, kDebugScript, "opLOADSPR %s %d", _filename.c_str(), index);

	--index;
	_spritePtr[index] = loadFile(_filename);
}

void CastlxEngine::opLOADSPR(int index) {
	debugC(5, kDebugScript, "opLOADSPR %s %d", _filename.c_str(), index);

	--index;
	_spritePtr[index] = loadFile(_filename);
}

/**
 * @brief Opcode: Skippable delay (skipped by user input
 * @param buffer 
*/
void CastlxEngine::opPAUSE(byte **buffer) {
	skipNoiseInString(buffer);
	int delay = parseString(buffer);
	debugC(5, kDebugScript, "opPAUSE %d", delay);

	// Ends after the delay, on a mouse button or on space
	_int8Counter3 = 0;
	do {
		waitRetrace();
		if (_keyPressed[0x1D] && _keyPressed[0x2E])
			quitGame();
	} while (!shouldQuit() && !_mouseButtonStatus && !_keyPressed[0x39] && _int8Counter3 < delay);
}

/**
 * @brief Opcode: Reset sprite
 * @param buffer 
*/
void CastlxEngine::opRAZSPR(byte **buffer) {
	skipNoiseInString(buffer);
	int index = parseString(buffer);

	--index;
	byte *ptr;
	if (!index)
		ptr = _backgroundImgPtr;
	else
		ptr = _postGstSegment;

	_spritePtr[index] = ptr;
	_backgroundImgPtr = ptr;

	debugC(5, kDebugScript, "opRAZSPR %d", index);
}

void CastlxEngine::opRAZSPR(int index) {
	--index;
	byte *ptr;
	if (!index)
		ptr = _backgroundImgPtr;
	else
		ptr = _postGstSegment;

	_spritePtr[index] = ptr;
	_backgroundImgPtr = ptr;

	debugC(5, kDebugScript, "opRAZSPR %d", index);
}

void CastlxEngine::opPALNOIR(byte **buffer) { warning("STUB - opPALNOIR - Not used in the scripts of Castl'X"); }

/**
 * @brief Opcode: Load partial palette
 * @param buffer 
*/
void CastlxEngine::opLOADPALETTE(byte **buffer) {
	skipNoiseInString(buffer);
	int param = parseString(buffer);
	skipNoiseInString(buffer);
	_filename = copyBuffer(buffer);

	_paletteFctStart = param;
	
	byte *palette = loadFile(_filename);
	for (int i = _paletteFctStart * 3, j = 0; i < 768;) {
		if (j > _lastFileSize)
			break;
		// Color values are coded on 6bits (for old 6bits DAC)
		int32 col = palette[j++];
		assert(col < 64);

		col = (col << 2) | (col >> 4);
		if (col > 255)
			col = 255;

		_loadedPalette[i++] = col;
	}
	_paletteFctStart = 0;
	debugC(5,kDebugScript, "opLOADPALETTE %d %s", param, _filename.c_str());
	delete[] palette;
}

void CastlxEngine::opLOADPALETTE(int index) {
	_paletteFctStart = index;

	byte *palette = loadFile(_filename);
	for (int i = _paletteFctStart * 3, j = 0; i < 768;) {
		if (j > _lastFileSize)
			break;
		// Color values are coded on 6bits (for old 6bits DAC)
		int32 col = palette[j++];
		assert(col < 64);

		col = (col << 2) | (col >> 4);
		if (col > 255)
			col = 255;

		_loadedPalette[i++] = col;
	}
	_paletteFctStart = 0;
	debugC(5, kDebugScript, "opLOADPALETTE %d %s", index, _filename.c_str());
	delete[] palette;
}

void CastlxEngine::opSETPLAY(byte **buffer) { warning("STUB - opSETPLAY - Not used in the scripts of Castl'X"); }

void CastlxEngine::opCLOSEPLAY(byte **buffer) { warning("STUB - opCLOSEPLAY - Not used in the scripts of Castl'X"); }

void CastlxEngine::opPALETTE(byte **buffer) { warning("STUB - opPALETTE - Not used in the scripts of Castl'X"); }

void CastlxEngine::opSETCOLORPLAY(byte **buffer) { warning("STUB - opSETCOLORPLAY - Not used in the scripts of Castl'X"); }

/**
 * @brief Opcode: switch between back and front screen buffer
 * @param buffer (not used)
*/
void CastlxEngine::opSWITCH(byte **buffer) {
	switchSurfaceBuffers();
}

void CastlxEngine::opMODEPLAY(byte **buffer) { warning("STUB - opMODEPLAY - Not used in the scripts of Castl'X"); }

void CastlxEngine::opINCRUSTIMGV(byte **buffer) { warning("STUB - opINCRUSTIMGV - Not used in the scripts of Castl'X"); }

void CastlxEngine::opINCRUSTIMGF(byte **buffer) { warning("STUB - opINCRUSTIMGF - Not used in the scripts of Castl'X"); }

/**
 * @brief Opcode: Copy a rectangle from surfaceV to surfaceF
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYVF(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYVF %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceV, _surfaceF);
}

/**
 * @brief Native call of COPYVF: same registers as the original (dx = y, cx = x, ax = height, bx = width)
 * @note A height of 0 does nothing
 */
void CastlxEngine::opCOPYVF(int16 y, int16 x, int16 height, int16 width) {
	setCopyRect(y, x, height, width);
	if (!height)
		return;

	opCopySurface(_surfaceV, _surfaceF);
}

/**
 * @brief Opcode: Copy a rectangle from surfaceF to surfaceV
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYFV(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYFV %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceF, _surfaceV);
}

/**
 * @brief Native call of COPYFV: same registers as the original (dx = y, cx = x, ax = height, bx = width)
 * @note A height of 0 does nothing
 */
void CastlxEngine::opCOPYFV(int16 y, int16 x, int16 height, int16 width) {
	setCopyRect(y, x, height, width);
	if (!height)
		return;

	opCopySurface(_surfaceF, _surfaceV);
}

/**
 * @brief Opcode: Copy a rectangle from surfaceV to surfaceB
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYVB(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYVB %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceV, _surfaceB);
}

/**
 * @brief Native call of COPYVB: same registers as the original (dx = y, cx = x, ax = height, bx = width)
 * @note A height of 0 does nothing
 */
void CastlxEngine::opCOPYVB(int16 y, int16 x, int16 height, int16 width) {
	setCopyRect(y, x, height, width);
	if (!height)
		return;

	opCopySurface(_surfaceV, _surfaceB);
}

/**
 * @brief Opcode: Copy a rectangle from surfaceF to surfaceB
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYFB(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYFB %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceF, _surfaceB);
}

/**
 * @brief Native call of COPYFB: same registers as the original (dx = y, cx = x, ax = height, bx = width)
 * @note A height of 0 does nothing
 */
void CastlxEngine::opCOPYFB(int16 y, int16 x, int16 height, int16 width) {
	setCopyRect(y, x, height, width);
	if (!height)
		return;

	opCopySurface(_surfaceF, _surfaceB);
}

void CastlxEngine::opCOPYBV(int16 y, int16 x, int16 height, int16 width) {
	setCopyRect(y, x, height, width);
	if (!height)
		return;

	opCopySurface(_surfaceB, _surfaceV);
}

/**
 * @brief Opcode: Copy a rectangle from surfaceB to surfaceV
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYBV(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYBV %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceB, _surfaceV);
}

/**
 * @brief Opcode: Copy a rectangle from surfaceB to surfaceF
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYBF(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYBF %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceB, _surfaceF);
}

/**
 * @brief Native call of COPYBF: same registers as the original (dx = y, cx = x, ax = height, bx = width)
 * @note A height of 0 does nothing
 */
void CastlxEngine::opCOPYBF(int16 y, int16 x, int16 height, int16 width) {
	setCopyRect(y, x, height, width);
	if (!height)
		return;

	opCopySurface(_surfaceB, _surfaceF);
}

/**
 * @brief Opcode: Blit sprite on _surfaceV
 * @param buffer 
*/
void CastlxEngine::opAFFSPRITEV(byte **buffer) {
	skipNoiseInString(buffer);
	int param1 = parseString(buffer);
	skipNoiseInString(buffer);
	int param2 = parseString(buffer);
	skipNoiseInString(buffer);
	int spriteId = parseString(buffer);
	skipNoiseInString(buffer);
	int spriteBank = parseString(buffer);
	if (skipNoiseInString(buffer))
		_blitOpaqueOnce = parseString(buffer);
	else
		_blitOpaqueOnce = 0;

	debugC(5, kDebugScript,"opAFFSPRITEV %d %d %d index: %d [%d]", param1, param2, spriteId, spriteBank, _blitOpaqueOnce);
	
	setSpriteCtrlAndBlitOnSurfaceV(spriteId, spriteBank, param2, param1);
}

/**
 * @brief Opcode: Blit sprite on _surfaceF
 * @param buffer 
*/
void CastlxEngine::opAFFSPRITEF(byte **buffer) {
	skipNoiseInString(buffer);
	int param1 = parseString(buffer);
	skipNoiseInString(buffer);
	int param2 = parseString(buffer);
	skipNoiseInString(buffer);
	int spriteId = parseString(buffer);
	skipNoiseInString(buffer);
	int spriteBank = parseString(buffer);
	if (skipNoiseInString(buffer))
		_blitOpaqueOnce = parseString(buffer);
	else
		_blitOpaqueOnce = 0;

	debug("opAFFSPRITEF %d %d %d index: %d [%d]", param1, param2, spriteId, spriteBank, _blitOpaqueOnce);

	setSpriteCtrlAndBlitOnSurfaceF(spriteId, spriteBank, param2, param1);
}

void CastlxEngine::opAFFSPRITEF(int ax, int bx, int cx, int dx) {
	setSpriteCtrlAndBlitOnSurfaceF(ax, bx, cx, dx);
}

void CastlxEngine::opMODESPRITE(byte **buffer) { warning("STUB - opMODESPRITE - Not used in the scripts of Castl'X"); }

/**
 * @brief Opcode: Clear a rectangle of _surfaceV (Y X HEIGHT WIDTH)
 */
void CastlxEngine::opCLEARV(byte **buffer) {
	parseCopyRect(buffer);
	fillRect(_surfaceV, _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth, 0);
}

/**
 * @brief Opcode: Clear a rectangle of _surfaceF (Y X HEIGHT WIDTH)
 */
void CastlxEngine::opCLEARF(byte **buffer) {
	parseCopyRect(buffer);
	fillRect(_surfaceF, _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth, 0);
}

void CastlxEngine::opOTEPAL(byte **buffer) { warning("STUB - opOTEPAL - Not used in the scripts of Castl'X"); }

void CastlxEngine::opMETPAL(byte **buffer) { warning("STUB - opMETPAL - Not used in the scripts of Castl'X"); }

void CastlxEngine::opREADMOUSE(byte **buffer) {
	debugC(5,kDebugScript, "opREADMOUSE");
	_oldMousePosX = _mousePosX;
	_oldMousePosY = _mousePosY;
	getMouseStateClipped();
}

/**
 * @brief Opcode: Call the hardcoded logic of the game
 * @param buffer 
*/
void CastlxEngine::opGAME(byte **buffer) {
	skipNoiseInString(buffer);
	int index = parseString(buffer);
	debugC(9, kDebugScript, "opGAME %d", index);

	_flagEnableHotspots = _mouseButtonStatus;
	++_nativeCallDepth;

	if (index != 0) {
		resetDisplayStringList();
		checkOpenInventory();
	}

	if (_pendingRoom != -1) {
		// A game was loaded: enter its room
		int room = _pendingRoom;
		_pendingRoom = -1;
		eraseAllMessages();
		goRoom(room);
	} else {
		(this->*_hardcodedLogic[index])();
	}

	// goRoom: the new script starts from scratch, loadGst already reset _nativeCallDepth
	if (_roomChanged) {
		_roomChanged = false;
		return;
	}

	if (index != 0) {
		handleSoundOnOff();
		showDefaultActionMessage();
	}
	--_nativeCallDepth;
}

/**
 * @brief Opcode: Darken a rectangle of _surfaceV with the transparency mapping (Y X HEIGHT WIDTH)
 */
void CastlxEngine::opTRANSV(byte **buffer) {
	parseCopyRect(buffer);
	blendRect(_surfaceV, _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
}

/**
 * @brief Opcode: Darken a rectangle of _surfaceF with the transparency mapping (Y X HEIGHT WIDTH)
 */
void CastlxEngine::opTRANSF(byte **buffer) {
	parseCopyRect(buffer);
	blendRect(_surfaceF, _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
}

/**
 * @brief Opcode: Handle transparency
 * @param buffer 
*/
void CastlxEngine::opTRANSPARENCE(byte **buffer) {
	debugC(5, kDebugScript, "opTRANSPARENCE");
	if (buffer) {
		_blendingCol1[0] = 110;
		_blendingCol1[1] = 110;
		_blendingCol1[2] = 110;
	}

	createTransparencyMapping();
}

/**
 * @brief Stop the music channels. Sound effects keep playing
 */
void CastlxEngine::stopMusic() {
	if (_soundDevice && _musicActive)
		_sound->control(0, 0x40, 0);
	_musicStopped = 0xFF;
}

/**
 * @brief Start a song file from its first song, unless the sound was switched off after the first music
 */
void CastlxEngine::startMusic(int songIndex) {
	// The original doesn't start a song while the sound is off. Here the songs always start, silently while
	// muted, so they can be heard as soon as the sound is switched back on
	_songIndex = songIndex;
	stopMusic();
	if (songIndex == 0)
		_sound->loadSong(_song0, _song0Size, 0);
	else
		_sound->loadSong(_song1, _song1Size, 0);
	_sound->control(0, 0x80, 0x2800);
	setMusicActive(1);
	_musicStarted = 1;
	_musicStopped = 0;
}

void CastlxEngine::setMusicActive(byte active) {
	_musicActive = active;
	_sound->setActive(active != 0);
}

void CastlxEngine::initOpcodes() {
	_opcodes[0]._keyword = "LOADIMG";
	_opcodes[0]._opcodePtr = &CastlxEngine::opLOADIMG;
	_opcodes[1]._keyword = "EXIT";
	_opcodes[1]._opcodePtr = &CastlxEngine::opEXIT;
	_opcodes[2]._keyword = "TEMPO";
	_opcodes[2]._opcodePtr = &CastlxEngine::opTEMPO;
	_opcodes[3]._keyword = "OTEPALETTE";
	_opcodes[3]._opcodePtr = &CastlxEngine::opOTEPALETTE;
	_opcodes[4]._keyword = "METPALETTE";
	_opcodes[4]._opcodePtr = &CastlxEngine::opMETPALETTE;
	_opcodes[5]._keyword = "DEF";
	_opcodes[5]._opcodePtr = &CastlxEngine::opDEF;
	_opcodes[6]._keyword = "NAME";
	_opcodes[6]._opcodePtr = &CastlxEngine::opNAME;
	_opcodes[7]._keyword = "IF";
	_opcodes[7]._opcodePtr = &CastlxEngine::opIF;
	_opcodes[8]._keyword = ":";
	_opcodes[8]._opcodePtr = &CastlxEngine::opLabel;
	_opcodes[9]._keyword = "JUMP";
	_opcodes[9]._opcodePtr = &CastlxEngine::opJUMP;
	_opcodes[10]._keyword = "CALL";
	_opcodes[10]._opcodePtr = &CastlxEngine::opCALL;
	_opcodes[11]._keyword = "RETURN";
	_opcodes[11]._opcodePtr = &CastlxEngine::opRETURN;
	_opcodes[12]._keyword = "UNCALL";
	_opcodes[12]._opcodePtr = &CastlxEngine::opUNCALL;
	_opcodes[13]._keyword = "KEY";
	_opcodes[13]._opcodePtr = &CastlxEngine::opKEY;
	_opcodes[14]._keyword = "RESO";
	_opcodes[14]._opcodePtr = &CastlxEngine::opRESO;
	_opcodes[15]._keyword = "TIMER";
	_opcodes[15]._opcodePtr = &CastlxEngine::opTIMER;
	_opcodes[16]._keyword = "WAIT";
	_opcodes[16]._opcodePtr = &CastlxEngine::opWAIT;
	_opcodes[17]._keyword = "TIMEPLAY";
	_opcodes[17]._opcodePtr = &CastlxEngine::opTIMEPLAY;
	_opcodes[18]._keyword = "PLAYFLI";
	_opcodes[18]._opcodePtr = &CastlxEngine::opPLAYFLI;
	_opcodes[19]._keyword = "PLAYFLX";
	_opcodes[19]._opcodePtr = &CastlxEngine::opPLAYFLX;
	_opcodes[20]._keyword = "CLIPPLAY";
	_opcodes[20]._opcodePtr = &CastlxEngine::opCLIPPLAY;
	_opcodes[21]._keyword = "AFFMOUSEV";
	_opcodes[21]._opcodePtr = &CastlxEngine::opAFFMOUSEV;
	_opcodes[22]._keyword = "AFFMOUSEF";
	_opcodes[22]._opcodePtr = &CastlxEngine::opAFFMOUSEF;
	_opcodes[23]._keyword = "VBL";
	_opcodes[23]._opcodePtr = &CastlxEngine::opVBL;
	_opcodes[24]._keyword = "Libre";
	_opcodes[24]._opcodePtr = &CastlxEngine::opDummy;
	_opcodes[25]._keyword = "OPENFLI";
	_opcodes[25]._opcodePtr = &CastlxEngine::opOPENFLI;
	_opcodes[26]._keyword = "OPENFLX";
	_opcodes[26]._opcodePtr = &CastlxEngine::opOPENFLX;
	_opcodes[27]._keyword = "ENDPLAY";
	_opcodes[27]._opcodePtr = &CastlxEngine::opENDPLAY;
	_opcodes[28]._keyword = "SETMOUSE";
	_opcodes[28]._opcodePtr = &CastlxEngine::opSETMOUSE;
	_opcodes[29]._keyword = "CLIPMOUSE";
	_opcodes[29]._opcodePtr = &CastlxEngine::opCLIPMOUSE;
	_opcodes[30]._keyword = "LOAD";
	_opcodes[30]._opcodePtr = &CastlxEngine::opLOAD;
	_opcodes[31]._keyword = "LOADSPR";
	_opcodes[31]._opcodePtr = &CastlxEngine::opLOADSPR;
	_opcodes[32]._keyword = "PAUSE";
	_opcodes[32]._opcodePtr = &CastlxEngine::opPAUSE;
	_opcodes[33]._keyword = "RAZSPR";
	_opcodes[33]._opcodePtr = &CastlxEngine::opRAZSPR;
	_opcodes[34]._keyword = "Libre";
	_opcodes[34]._opcodePtr = &CastlxEngine::opDummy;
	_opcodes[35]._keyword = "PALNOIR";
	_opcodes[35]._opcodePtr = &CastlxEngine::opPALNOIR;
	_opcodes[36]._keyword = "LOADPALETTE";
	_opcodes[36]._opcodePtr = &CastlxEngine::opLOADPALETTE;
	_opcodes[37]._keyword = "SETPLAY";
	_opcodes[37]._opcodePtr = &CastlxEngine::opSETPLAY;
	_opcodes[38]._keyword = "CLOSEPLAY";
	_opcodes[38]._opcodePtr = &CastlxEngine::opCLOSEPLAY;
	_opcodes[39]._keyword = "PALETTE";
	_opcodes[39]._opcodePtr = &CastlxEngine::opPALETTE;
	_opcodes[40]._keyword = "SETCOLORPLAY";
	_opcodes[40]._opcodePtr = &CastlxEngine::opSETCOLORPLAY;
	_opcodes[41]._keyword = "SWITCH";
	_opcodes[41]._opcodePtr = &CastlxEngine::opSWITCH;
	_opcodes[42]._keyword = "MODEPLAY";
	_opcodes[42]._opcodePtr = &CastlxEngine::opMODEPLAY;
	_opcodes[43]._keyword = "INCRUSTIMGV";
	_opcodes[43]._opcodePtr = &CastlxEngine::opINCRUSTIMGV;
	_opcodes[44]._keyword = "INCRUSTIMGF";
	_opcodes[44]._opcodePtr = &CastlxEngine::opINCRUSTIMGF;
	_opcodes[45]._keyword = "COPYVF";
	_opcodes[45]._opcodePtr = &CastlxEngine::opCOPYVF;
	_opcodes[46]._keyword = "COPYFV";
	_opcodes[46]._opcodePtr = &CastlxEngine::opCOPYFV;
	_opcodes[47]._keyword = "COPYVB";
	_opcodes[47]._opcodePtr = &CastlxEngine::opCOPYVB;
	_opcodes[48]._keyword = "COPYFB";
	_opcodes[48]._opcodePtr = &CastlxEngine::opCOPYFB;
	_opcodes[49]._keyword = "COPYBV";
	_opcodes[49]._opcodePtr = &CastlxEngine::opCOPYBV;
	_opcodes[50]._keyword = "COPYBF";
	_opcodes[50]._opcodePtr = &CastlxEngine::opCOPYBF;
	_opcodes[51]._keyword = "AFFSPRITEV";
	_opcodes[51]._opcodePtr = &CastlxEngine::opAFFSPRITEV;
	_opcodes[52]._keyword = "AFFSPRITEF";
	_opcodes[52]._opcodePtr = &CastlxEngine::opAFFSPRITEF;
	_opcodes[53]._keyword = "MODESPRITE";
	_opcodes[53]._opcodePtr = &CastlxEngine::opMODESPRITE;
	_opcodes[54]._keyword = "CLEARV";
	_opcodes[54]._opcodePtr = &CastlxEngine::opCLEARV;
	_opcodes[55]._keyword = "CLEARF";
	_opcodes[55]._opcodePtr = &CastlxEngine::opCLEARF;
	_opcodes[56]._keyword = "OTEPAL";
	_opcodes[56]._opcodePtr = &CastlxEngine::opOTEPAL;
	_opcodes[57]._keyword = "METPAL";
	_opcodes[57]._opcodePtr = &CastlxEngine::opMETPAL;
	_opcodes[58]._keyword = "READMOUSE";
	_opcodes[58]._opcodePtr = &CastlxEngine::opREADMOUSE;
	_opcodes[59]._keyword = "GAME";
	_opcodes[59]._opcodePtr = &CastlxEngine::opGAME;
	_opcodes[60]._keyword = "TRANSV";
	_opcodes[60]._opcodePtr = &CastlxEngine::opTRANSV;
	_opcodes[61]._keyword = "TRANSF";
	_opcodes[61]._opcodePtr = &CastlxEngine::opTRANSF;
	_opcodes[62]._keyword = "TRANSPARENCE";
	_opcodes[62]._opcodePtr = &CastlxEngine::opTRANSPARENCE;
}

void CastlxEngine::loadGst(int fileNumber) {
	Common::String filename = Common::String::format("%02d.GST", fileNumber);
	delete[] _gstPtr;
	_gstPtr = loadFile(filename);
	_gstEndPtr = _gstPtr + _lastFileSize;

	for (int i = 0; i < 5; ++i)
		_spritePtr[i] = _postGstSegment;
	
	setDisplayStringQueueIdTo0();
	_nativeCallDepth = 0;

	_label._keyword = "";
	_label._gstLabelPtr = nullptr;

	_curGstPtr = _gstPtr;
}

void CastlxEngine::handleGst(byte **buffer) {
	while (_curGstPtr < _gstEndPtr && !shouldQuit()) {
		byte curByte = *_curGstPtr;
		if (!curByte)
			break;

		if (curByte == '#') {
			Common::String comment;
			while (curByte != 0xA && curByte != 0xD && curByte) {
				comment += curByte;
				curByte = *++_curGstPtr;
			}
			debugC(1, kDebugScript, "Handle GST - Comment : %s", comment.c_str());
		}

		if (curByte <= ' ') {
			++_curGstPtr;
			continue;
		}

		checkExit();
		handlePauseKey();

		Common::String nextWord;
		while (curByte > ' ') {
			nextWord += curByte;
			curByte = *++_curGstPtr;
		}

		if (nextWord[0] == ':') {
			_label._keyword = nextWord;
			_label._keyword.deleteChar(0);
			_label._gstLabelPtr = _curGstPtr;
		} else {
			int i;
			for (i = 0; i < 63; ++i) {
				if (nextWord.equalsIgnoreCase(_opcodes[i]._keyword)) {
					(this->*_opcodes[i]._opcodePtr)(&_curGstPtr);
					break;
				}
			}
			if (i == 63)
				warning("Missed word: %s", nextWord.c_str());
		}
	}
	
}

byte *CastlxEngine::loadFile(Common::String &filename) {
	Common::String shortName = filename;
	while (shortName.contains('\\'))
		shortName.deleteChar(0);
	
	Common::File f;
	f.open(Common::Path{shortName});

	if (!f.isOpen()) {
		_lastFileSize = 0;
		return nullptr;
	}

	uint32 sign = f.readUint32BE();
	uint32 tag = MKTAG('C', 'P', 'X', ' ');

	if (sign != tag) {
		_lastFileSize = f.size();
		f.seek(0);
		byte *srcBuffer = new byte[_lastFileSize];
		f.read(srcBuffer, _lastFileSize);
		f.close();
		
		return srcBuffer;
	}

	int targetSize = 0;
	uint8 curByte = f.readByte();
	while (curByte != 0) {
		if (curByte >= 0x30 && curByte <= 0x39)
			targetSize = targetSize * 10 + (curByte - 0x30);
		curByte = f.readByte();
	}

	int bufferSize = ((targetSize / 32768) + 1) * 32768;
	byte *destBuffer = new byte[bufferSize];
	memset(destBuffer, 0, targetSize);
	byte *destPtr = destBuffer;

	for(;;) {
		if (f.pos() >= f.size())
			break;
		int16 val = f.readSint16LE();
		int16 blockSize = 0xFF00 - val;

		byte fct0 = f.readByte();
		byte fct1 = f.readByte();
		byte fct2 = f.readByte();
		byte maskSize = f.readByte();
		byte maskl = 0;
		byte maskh = 0;
		for (int i = 0; i < maskSize; ++i) {
			maskl = (maskl << 1) | 1;
			maskh = (maskh >> 1) | 0x80;
		}

		uint16 bp = 1;
		uint8 carry = 0;
		uint8 oldCarry = 0;
		for (;;) {
			carry = bp & 1;
			bp >>= 1;
			if (!bp) {
				bp = f.readUint16LE();
				oldCarry = carry;
				carry = bp & 1;
				bp >>= 1;
				bp |= (oldCarry << 15);
			}

			if (!carry) {
				switch (fct0) {
				case 0:
					goto compFct0;
				case 1:
					goto compFct1;
				case 2:
					goto compFct2;
				default:
					error("bad fct %d", fct0);
				}
			}

			carry = bp & 1;
			bp >>= 1;
			if (!bp) {
				bp = f.readUint16LE();
				oldCarry = carry;
				carry = bp & 1;
				bp >>= 1;
				bp |= (oldCarry << 15);
			}
			if (!carry) {
				switch (fct1) {
				case 0:
					goto compFct0;
				case 1:
					goto compFct1;
				case 2:
					goto compFct2;
				default:
					error("bad fct %d", fct1);
				}
			}

			switch (fct2) {
			case 0:
				goto compFct0;
			case 1:
				goto compFct1;
			case 2:
				goto compFct2;
			default:
				error("bad fct %d", fct2);
			}

	compFct0:
			*destPtr++ = f.readByte();
			continue;
	compFct1 : {
			int16 cx = 0;
			carry = bp & 1;
			bp >>= 1;
			if (!bp) {
				bp = f.readUint16LE();
				oldCarry = carry;
				carry = bp & 1;
				bp >>= 1;
				bp |= (oldCarry << 15);
				cx = (cx << 1) + carry;
				carry = bp & 1;
				bp >>= 1;
			} else {
				cx = (cx << 1) + carry;
				carry = bp & 1;
				bp >>= 1;
				if (!bp) {
					bp = f.readUint16LE();
					oldCarry = carry;
					carry = bp & 1;
					bp >>= 1;
					bp |= (oldCarry << 15);
				}
			}
			cx = (cx << 1) + carry;
			int16 pos = f.readByte();
			pos |= 0xFF00;
			cx += 2;

			for (; cx > 0; --cx) {
				*destPtr = destPtr[pos];
				++destPtr;
			}
			continue;
			}
	compFct2 : {
			int ax = f.readUint16LE();
			int8 ch = ax & 0xFF;
			ax >>= maskSize;
			ax |= (maskh << 8);
			ch &= maskl;
			int cx = ch;
			if (!cx) {
				cx = f.readByte();
				
				if (!cx) {
					_lastFileSize = targetSize;
					break;
				}
			}
			cx += 2;
			int16 pos = ax;
			for (; cx > 0; --cx) {
				*destPtr = destPtr[pos];
				++destPtr;
			}
			continue;
			}
		}
	}
	// Dump the decompressed file
	Common::DumpFile dump;
	dump.open(Common::Path{shortName + ".dump"});
	dump.write(destBuffer, targetSize);
	dump.flush();
	dump.close();
	return destBuffer;
}

Common::Error CastlxEngine::run() {
	// Initialize 640x400 paletted graphics mode
	initGraphics(640, 400);
	_screen = new Graphics::Screen();
	_rnd.setSeed(g_system->getMillis()); // Kick random number generator

	// Set the engine's debugger console
	setDebugger(new Console());

	initOpcodes();
	initHardcodedLogic();
	
	initMouse(0, 0, 629, 399);
	setMousePosition(320, 100);
	_lastTimerMillis = _lastPresentMillis = _lastRetraceMillis = _lastYieldMillis = _system->getMillis();
	initDisplayMode();
	
	/*
	sub1AC99();
	*/

	_soundDevice = _sound->init();
	syncSoundSettings();

	Common::String filename = "SONG0.OUT";
	_song0 = loadFile(filename);
	_song0Size = _lastFileSize;
	filename = "SONG1.OUT";
	_song1 = loadFile(filename);
	_song1Size = _lastFileSize;

	// If a savegame was selected from the launcher, start in its room
	int saveSlot = ConfMan.getInt("save_slot");
	int startRoom = 0;
	if (saveSlot != -1 && loadGameState(saveSlot).getCode() == Common::kNoError) {
		startRoom = _pendingRoom;
		_pendingRoom = -1;
	}

	loadGst(startRoom);
	cleanEvents();
	_int8Counter3 = 0;

	// The original quits when the end of the current script is reached
	handleGst(&_word2A302);

	return Common::kNoError;
}

/**
 * @brief Same content as the original CASTLX.BKP: script variables, inventory, trash bin, then the game flags
 */
/**
 * @brief While a ScummVM dialog is open, the engine misses the key and button releases: the key that
 * opened the save or load dialog from the Options menu would stay pressed, and cleanEvents would wait
 * for its release forever. So the input state is cleared when the game resumes.
 */
void CastlxEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	if (pause)
		return;

	memset(_keyPressed, 0, sizeof(_keyPressed));
	memset(_keyReleasePending, 0, sizeof(_keyReleasePending));
	_mouseButtonStatus = 0;
	_buttonReleasePending = 0;
	_keycode = 0;
}

/**
 * @brief Save with the room number in front of the description, for debugging purposes.
 * ScummVM can't prefill the description of its save dialog, so the room number is added in front of it,
 * and replaced when an existing savegame is overwritten. The autosave slot is left alone:
 * ScummVM checks its description before overwriting it.
 */
Common::Error CastlxEngine::saveGameState(int slot, const Common::String &desc, bool isAutosave) {
	if (isAutosave || slot == getAutosaveSlot())
		return Engine::saveGameState(slot, desc, isAutosave);

	Common::String saveName = desc;
	if (saveName.hasPrefix("Room ")) {
		const char *separator = strstr(saveName.c_str(), ": ");
		if (separator)
			saveName = Common::String(separator + 2);
	}
	return Engine::saveGameState(slot, Common::String::format("Room %2d: %s", _defineArray[0]._value, saveName.c_str()), isAutosave);
}

Common::Error CastlxEngine::syncGame(Common::Serializer &s) {
	if (!s.syncVersion(kSavegameVersion))
		return Common::kUnknownError;

	if (s.isLoading()) {
		resetGameState();
		// The names are defined by 00.GST, which is skipped when a game is loaded from the launcher
		_defineArray[0]._name = "Salle";
		for (int i = 1; i <= 13; ++i)
			_defineArray[i]._name = Common::String::format("Passage%02d", i);
	}

	// _Salle, then _Passage01 to _Passage13 and one more variable
	for (int i = 0; i < 15; ++i) {
		int16 value = _defineArray[i]._value;
		s.syncAsSint16LE(value);
		_defineArray[i]._value = value;
	}

	s.syncBytes(_inventory, sizeof(_inventory));
	s.syncBytes(_trashbin, sizeof(_trashbin));
	s.syncBytes((byte *)_flags, sizeof(_flags));

	if (s.isLoading()) {
		if (s.err())
			return Common::kReadingFailed;
		_pendingRoom = _defineArray[0]._value;
	}

	return Common::kNoError;
}

/**
 * @brief Saving and loading are possible in the rooms, outside of the inventory
 */
bool CastlxEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	return !_savedSpriteBank2;
}

bool CastlxEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	int room = _defineArray[0]._value;
	return room >= 1 && room <= 13 && _pendingRoom == -1 && !_savedSpriteBank2;
}

} // End of namespace Castlx
