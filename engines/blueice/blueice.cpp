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

#include "common/debug-channels.h"
#include "common/error.h"
#include "common/events.h"
#include "common/file.h"
#include "common/path.h"
#include "common/system.h"

#include "engines/advancedDetector.h"
#include "engines/util.h"

#include "graphics/cursorman.h"
#include "graphics/pixelformat.h"

#include "blueice/blueice.h"
#include "blueice/detection.h"

namespace BlueIce {

BlueIceEngine::BlueIceEngine(OSystem *syst, const ADGameDescription *gameDesc) :
		Engine(syst), _gameDescription(gameDesc), _langDir("eng"), _inIntro(true),
		_fi1Dst(nullptr), _fi1Left(0), _fi1Width(0), _fi1X(0), _fi1Y(0),
		_ptrsImg(nullptr), _curPointer(kPointerInfo) {

	memset(_fi1Palette, 0, sizeof(_fi1Palette));
	memset(_bluePal, 0, sizeof(_bluePal));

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
	delete[] _ptrsImg;
}

Common::Language BlueIceEngine::getLanguage() const {
	return _gameDescription->language;
}

Common::Platform BlueIceEngine::getPlatform() const {
	return _gameDescription->platform;
}

bool BlueIceEngine::hasFeature(EngineFeature f) const {
	return f == kSupportsReturnToLauncher;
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

// Original open_lang: tries "<lang>\<name>", then "<name>".
Common::SeekableReadStream *BlueIceEngine::openLang(const char *name) {
	debugC(1, kDebugFile, "openlang %s", name);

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
		// Nothing handled yet, quit and return to launcher are checked through shouldQuit()
	}
}

Common::Error BlueIceEngine::run() {
	initGraphics(kScreenWidth, kScreenHeight);

	// Original WinMain: move.raw is opened from the CD first, and doubles as the CD check
	Common::SeekableReadStream *move = openEither("move.raw");
	if (!move) {
		GUIErrorMessage("The Blue Ice CD is not in the CD drive.");
		return Common::kNoGameDataFoundError;
	}
	// TODO: the original reads move.raw whole here and keeps it in memory, load it once it is used
	delete move;

	// Original WinMain: blue.pal is read once at startup
	Common::SeekableReadStream *bluePal = openEither("blue.pal");
	if (!bluePal)
		error("internal: can't open blue.pal");
	bluePal->read(_bluePal, sizeof(_bluePal));
	delete bluePal;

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

	// The intro is not implemented yet (original: word_428CDC is 1 until play_intro returns)
	_inIntro = false;

	// TODO: temporary test, shows the first room screen the way the original draws a picture
	fi1LoadScreen("screens\\scr00.fi1", 240, 0, 0, false, false);
	screenUpdateAll();
	screenSetPalette(_fi1Palette, 256);
	// TODO: temporary test, the held pointer as mouse cursor
	ptrSelectCurrent();
	CursorMan.showMouse(true);

	while (!shouldQuit()) {
		handleEvents();
		_system->updateScreen();
		_system->delayMillis(10);
	}

	return Common::kNoError;
}

} // End of namespace BlueIce
