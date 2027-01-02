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

#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/error.h"
#include "common/events.h"
#include "common/file.h"
#include "common/path.h"
#include "common/str.h"
#include "common/system.h"

#include "engines/advancedDetector.h"
#include "engines/util.h"

#include "graphics/cursorman.h"
#include "graphics/pixelformat.h"

#include "video/flic_decoder.h"

#include "blueice/blueice.h"
#include "blueice/console.h"
#include "blueice/detection.h"

namespace BlueIce {

BlueIceEngine::BlueIceEngine(OSystem *syst, const ADGameDescription *gameDesc) :
		Engine(syst), _gameDescription(gameDesc), _rnd("blueice"), _langDir("eng"), _inIntro(true),
		_fi1Dst(nullptr), _fi1Left(0), _fi1Width(0), _fi1X(0), _fi1Y(0),
		_ptrsImg(nullptr), _curPointer(kPointerInfo),
		_allText(nullptr), _fontData(nullptr), _textX(0), _textY(0), _quoteToggle(false),
		_room(0), _icxData(nullptr), _loadedRoom(-1), _screenDirty(false), _curMarkerSlot(0), _soundState(1), _musicVolume(0), _musicFading(false), _roomLoading(false), _musicAllowed(false), _keyPressed(false), _lastChar(0), _mainLoopPolling(false), _mainLoopChar(0), _introImage(0), _saveLoadAllowed(false), _loadPending(false), _originalSaveLoad(false), _menuHeldPointer(-1), _videoFrame(0), _bubbleCount(0), _bubbleWave(0), _thoughtChar(-1), _thoughtPointerGiven(false), _roomFlic(nullptr), _roomFlicHold(false), _roomFlicDirty(false), _lastSoundServiceMillis(0), _panelData(nullptr), _menuHover(-1), _loadSlot(0), _saveSlot(0), _storyBlink(200), _menuRoom(0), _menuDragX(0), _ptrLockX(-1), _ptrLockY(-1), _mouseDX(0), _sfxPan(64), _sfxPanMotion(0), _sfxPanSpeed(0),
		_timerTicks(0), _lastTimerMillis(0), _mouseX(0), _mouseY(0), _mouseButtons(0),
		_debugRoom(-1), _debugPointer(-1), _waitingPress(false), _clickPending(false), _pressX(0), _pressY(0), _releaseX(0), _releaseY(0) {

	memset(_flags, 0, sizeof(_flags));
	memset(_vars, 0, sizeof(_vars));
	memset(_inventory, 0, sizeof(_inventory));
	memset(_save20B, 0, sizeof(_save20B));
	memset(_timerFrom, 0, sizeof(_timerFrom));
	memset(_timerTo, 0, sizeof(_timerTo));
	memset(_timerDelay, 0, sizeof(_timerDelay));
	memset(_timerVar, 0, sizeof(_timerVar));
	for (int i = 0; i < kAnimSlotCount; i++) {
		_animCountdown[i] = kAnimUnused;
		_animDelay[i] = _animSprite[i] = _animFirst[i] = _animLast[i] = _animX[i] = _animY[i] = 0;
		_animDirty[i] = false;
	}
	memset(_roomVisited, 0, sizeof(_roomVisited));
	memset(_panel, 0, sizeof(_panel));
	memset(_storyRead, 0, sizeof(_storyRead));
	for (int i = 0; i < 3; i++) {
		_menuTravel[i] = 32;
		_menuTravelShown[i] = -1;
	}
	memset(_menuRooms, 0, sizeof(_menuRooms));
	memset(_roomDone8, 0, sizeof(_roomDone8));
	memset(_mapMarkers, 0, sizeof(_mapMarkers));
	memset(_tvPicture, 0, sizeof(_tvPicture));
	memset(_tvSlotOn, 0, sizeof(_tvSlotOn));
	_codeView = 0;
	_codeRoom = 0;
	memset(_codeBuf, 0, sizeof(_codeBuf));
	memset(_roomNames, 0, sizeof(_roomNames));
	memset(_codeText, 0, sizeof(_codeText));
	memset(_tvImages, 0, sizeof(_tvImages));
	memset(_tvImageMade, 0, sizeof(_tvImageMade));
	memset(_sootX, 0, sizeof(_sootX));
	memset(_sootY, 0, sizeof(_sootY));
	memset(_snowX, 0, sizeof(_snowX));
	memset(_snowY, 0, sizeof(_snowY));
	_snowStarted = false;
	_batchScreenUpdates = false;
	_palCycleFrom = _palCycleTo = 0;
	_palCycleLastStep = 0;
	_ptrAnimFrame = 0;
	memset(_sparkPos, 0, sizeof(_sparkPos));
	_sparkTrailLen = kSparkTrailNormal;
	_sparkHopping = false;
	memset(_sparkTrailX, 0, sizeof(_sparkTrailX));
	memset(_sparkTrailY, 0, sizeof(_sparkTrailY));
	memset(_sparkSave, 0, sizeof(_sparkSave));
	_sparkQuote = _sparkTargetStart = _sparkTargetEnd = 0;
	memset(_sparkLoopStart, 0, sizeof(_sparkLoopStart));
	memset(_sparkLoopEnd, 0, sizeof(_sparkLoopEnd));
	memset(_sparkDone, 0, sizeof(_sparkDone));

	memset(_txtSections, 0, sizeof(_txtSections));
	memset(_textBuf, 0, sizeof(_textBuf));
	memset(_initLet, 0, sizeof(_initLet));

	memset(_fi1Palette, 0, sizeof(_fi1Palette));
	memset(_bluePal, 0, sizeof(_bluePal));
	memset(_redPal, 0, sizeof(_redPal));

	// Original WinMain: win.ini [intl] sLanguage, mapped to the data subfolder name
	switch (getLanguage()) {
	case Common::FR_FRA:
		_langDir = "fre";
		break;
	case Common::DE_DEU:
		_langDir = "ger";
		break;
	case Common::IT_ITA:
		_langDir = "ita";
		break;
	case Common::ES_ESP:
		_langDir = "spa";
		break;
	default:
		_langDir = "eng";
		break;
	}
}

BlueIceEngine::~BlueIceEngine() {
	_screen.free();
	_menuScreenCopy.free();
	_screenCopy.free();
	delete[] _ptrsImg;
	delete[] _allText;
	delete[] _fontData;
	delete _roomFlic;
	delete[] _icxData;
	delete[] _panelData;
}

Common::Language BlueIceEngine::getLanguage() const {
	return _gameDescription->language;
}

Common::Platform BlueIceEngine::getPlatform() const {
	return _gameDescription->platform;
}

bool BlueIceEngine::hasFeature(EngineFeature f) const {
	return f == kSupportsReturnToLauncher || f == kSupportsLoadingDuringRuntime || f == kSupportsSavingDuringRuntime;
}

// Original open_either: tries the HD data dir, then the CD data dir (open_cd).
// Both are the game folder here. Names use '\' as separator, as in the original.
Common::SeekableReadStream *BlueIceEngine::openEither(const char *name) {
	debugC(1, kDebugFile, "looking for %s", name);

	Common::File *file = new Common::File();
	if (!file->open(Common::Path(name, '\\'))) {
		debugC(1, kDebugFile, "tried %s.. failed", name);
		delete file;
		return nullptr;
	}

	return file;
}

// Not in the original: "text\<name>" files are in every language folder, but the original only
// finds them in the text folder of the install. Look for them in the language folder first, so the
// selected language is used. Returns nullptr for other names, or when the file is not there.
Common::SeekableReadStream *BlueIceEngine::openTextInLang(const char *name) {
	if (scumm_strnicmp(name, "text\\", 5))
		return nullptr;

	Common::String langTextName = Common::String::format("%s\\%s", _langDir, name + 5);
	return openEither(langTextName.c_str());
}

// Original open_lang: tries "<lang>\<name>", then "<name>".
Common::SeekableReadStream *BlueIceEngine::openLang(const char *name) {
	debugC(1, kDebugFile, "openlang %s", name);

	Common::SeekableReadStream *langText = openTextInLang(name);
	if (langText)
		return langText;

	Common::String langName = Common::String::format("%s\\%s", _langDir, name);
	Common::SeekableReadStream *stream = openEither(langName.c_str());
	if (!stream) {
		debugC(1, kDebugFile, "unable to open_lang %s", name);
		stream = openEither(name);
		if (!stream)
			debugC(1, kDebugFile, "still unable to open %s", name);
		else
			debugC(1, kDebugFile, "oh, there it is, %s", name);
	}

	return stream;
}

void BlueIceEngine::handleEvents() {
	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		// Quit and return to launcher are checked through shouldQuit()
		switch (event.type) {
		case Common::EVENT_MOUSEMOVE:
			_mouseX = event.mouse.x;
			_mouseY = event.mouse.y;
			break;
		case Common::EVENT_LBUTTONDOWN:
			_mouseX = event.mouse.x;
			_mouseY = event.mouse.y;
			_mouseButtons |= 1;
			break;
		case Common::EVENT_LBUTTONUP:
			_mouseX = event.mouse.x;
			_mouseY = event.mouse.y;
			_mouseButtons &= ~1;
			break;
		case Common::EVENT_RBUTTONDOWN:
			_mouseButtons |= 2;
			break;
		case Common::EVENT_RBUTTONUP:
			_mouseButtons &= ~2;
			break;
		case Common::EVENT_KEYDOWN:
			_keyPressed = true;
			// The character of the key, as the original's WM_CHAR handler keeps it
			if (event.kbd.ascii) {
				_lastChar = event.kbd.ascii;
				if (_mainLoopPolling)
					_mainLoopChar = event.kbd.ascii;
			}
			break;
		default:
			break;
		}
	}

	updateTimerTicks();

	// The original calls sound_service from every wait loop
	soundService();
}

Common::Error BlueIceEngine::run() {
	initGraphics(kScreenWidth, kScreenHeight);
	_originalSaveLoad = ConfMan.getBool("originalsaveload");
	setDebugger(new Console(this));

	// Original WinMain: move.raw is opened from the CD first, and doubles as the CD check
	Common::SeekableReadStream *move = openEither("move.raw");
	if (!move) {
		GUIErrorMessage("The Blue Ice CD is not in the CD drive.");
		return Common::kNoGameDataFoundError;
	}
	// It is kept in memory: the sound played at each room change
	_moveSound.resize(move->size());
	move->read(_moveSound.data(), _moveSound.size());
	delete move;

	// Original WinMain: cset2.img, the font, is read once at startup (first 0x8000 bytes = 128 glyphs)
	Common::SeekableReadStream *font = openEither("cset2.img");
	if (!font)
		error("Can't open cset2.img");
	_fontData = new byte[0x8000];
	memset(_fontData, 0, 0x8000);
	font->read(_fontData, 0x8000);
	delete font;

	// Original WinMain: init.let (language folder), then all.rik
	Common::SeekableReadStream *initLet = openLang("init.let");
	if (!initLet)
		error("Can't open alphabet file");
	initLet->read(_initLet, sizeof(_initLet));
	delete initLet;

	loadAllText();

	// Original WinMain: blue.pal is read once at startup
	Common::SeekableReadStream *bluePal = openEither("blue.pal");
	if (!bluePal)
		error("internal: can't open blue.pal");
	bluePal->read(_bluePal, sizeof(_bluePal));
	delete bluePal;

	// Original WinMain: then red.pal
	Common::SeekableReadStream *redPal = openEither("red.pal");
	if (!redPal)
		error("internal: can't open red.pal");
	redPal->read(_redPal, sizeof(_redPal));
	delete redPal;

	// Original WinMain: ptrs.img is read whole once at startup
	Common::SeekableReadStream *ptrs = openEither("ptrs.img");
	if (!ptrs)
		error("internal: can't open ptrs.img");
	_ptrsImg = new byte[kPointerCount * kPointerSize * kPointerSize];
	memset(_ptrsImg, 0, kPointerCount * kPointerSize * kPointerSize);
	ptrs->read(_ptrsImg, MIN<int64>(ptrs->size(), kPointerCount * kPointerSize * kPointerSize));
	delete ptrs;

	// Original screen_init: 640x480 8-bit back buffer
	_screen.create(kScreenWidth, kScreenHeight, Graphics::PixelFormat::createFormatCLUT8());
	_screenCopy.create(kScreenWidth, kScreenHeight, Graphics::PixelFormat::createFormatCLUT8());

	// The game state starts with the initial values of the original's data
	initGameState();

	// Not in the original: a savegame can be loaded from the launcher, the intro is then skipped
	int loadSlot = -1;
	int16 loadPointer = _curPointer;
	if (ConfMan.hasKey("save_slot")) {
		loadSlot = ConfMan.getInt("save_slot");
		if (loadSlot < 0 || loadSlot > kMaxSaveSlot || !readSavegame(loadSlot, loadPointer))
			loadSlot = -1;
	}

	if (loadSlot == -1) {
		_inIntro = true;
		playIntro();
		_inIntro = false;
	} else {
		_curPointer = loadPointer;
		_musicAllowed = true;
		_roomLoading = true;
	}

	// WinMain after the intro: black screen (palette kept), menu sprites, blue UI colours, then
	// room 0
	fi1LoadScreen("screens\\black.fi1", 240, 0, 0, true, false);
	screenUpdateAll();
	panelLoad();
	paletteSetBlueTint();
	screenSetPalette(_fi1Palette, 256);
	roomLoad();
	roomDraw();
	// The original does not play the room voice after loading a savegame
	if (loadSlot == -1)
		playVoice();
	ptrSelectCurrent();
	CursorMan.showMouse(true);

	mainLoop();

	return Common::kNoError;
}

} // End of namespace BlueIce
