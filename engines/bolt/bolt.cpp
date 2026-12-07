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

#include "common/scummsys.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/events.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "graphics/paletteman.h"

#include "bolt/bolt.h"
#include "bolt/detection.h"
#include "bolt/carnival/cdi_audio.h"
#include "bolt/carnival/cdi_display.h"
#include "bolt/carnival/cdi_mpeg.h"
#include "bolt/carnival/cdi_pointer.h"
#include "bolt/carnival/cdi_stream.h"
#include "bolt/xplib/xplib.h"

namespace Bolt {

BoltEngine *g_engine;

BoltEngine::BoltEngine(OSystem *syst, const ADGameDescription *gameDesc) : Engine(syst),
	_gameDescription(gameDesc), _randomSource("Bolt") {
	g_engine = this;
	_xp = new XpLib(this);

	_fadeIntNode.func = doFadeIntCb;
	_fadeIntNode.reload = 1;
	_fadeIntNode.flags = 1;

	_cycleIntNode.func = doCycleIntCb;
	_cycleIntNode.reload = 1;
	_cycleIntNode.flags = 1;

	_soundMapStat.status = 1;
}

BoltEngine::~BoltEngine() {
	termMpeg();
	delete _stream;
	delete _audio;
	delete _compositor;
	delete _pointer;
	delete _xp;
}

uint32 BoltEngine::getFeatures() const {
	return _gameDescription->flags;
}

Common::String BoltEngine::getGameId() const {
	return _gameDescription->gameId;
}

Common::Error BoltEngine::run() {
	const Common::FSNode gameDataDir(ConfMan.getPath("path"));
	SearchMan.addSubDirectoryMatching(gameDataDir, "assets");

	ConfMan.registerDefault("extended_viewport", false);
	if (ConfMan.hasKey("extended_viewport", _targetName)) {
		_extendedViewport = ConfMan.getBool("extended_viewport");
	}

	ConfMan.registerDefault("tv_standard_pal", false);
	if (ConfMan.hasKey("tv_standard_pal", _targetName)) {
		_tvPal = ConfMan.getBool("tv_standard_pal");
	}

	_isCDi = (_gameDescription->platform == Common::kPlatformCDi);
	if (_isCDi) {
		if (!checkCDiFiles())
			return Common::kNoError;

		_extendedViewport = true;

		// Initialize true color graphics mode
		Common::List<Graphics::PixelFormat> formats;
		formats.push_back(Graphics::PixelFormat::createFormatBGRA32());
		formats.push_back(Graphics::PixelFormat::createFormatRGBA32());
		initGraphics(EXTENDED_SCREEN_WIDTH, EXTENDED_SCREEN_HEIGHT, formats);

		if (_system->getScreenFormat().bytesPerPixel != 4) {
			GUIErrorMessage(_("This game needs a 32-bit graphics mode."));
			return Common::kNoError;
		}

		CursorMan.showMouse(false);
		_compositor = new CdiCompositor(_system->getScreenFormat());
		_pointer = new CdiPointer();
		_compositor->setPointer(_pointer);
		_audio = new CdiAudio(_mixer);
		_stream = new CdiStreamPlayer(_compositor, _audio, dispatchSignalCb);

		if (_fmvFiles && CdiMpegPlayer::isAvailable()) {
			_mpeg = new CdiMpegPlayer(_compositor, _system->getScreenFormat(), dsFmvInterceptCb);
			_stream->setMpegSink(_mpeg);
		}
	} else if (!_extendedViewport) {
		// Initialize paletted graphics mode
		initGraphics(SCREEN_WIDTH, SCREEN_HEIGHT);
	} else {
		initGraphics(EXTENDED_SCREEN_WIDTH, EXTENDED_SCREEN_HEIGHT);
	}

	if ((getFeatures() & ADGF_DEMO) != 0)
		_isDemo = true;

	if (_isCDi) {
		boltMain();
	} else {
		_xp->initialize();
		boltMain();
		_xp->terminate();
	}

	return Common::kNoError;
}

void BoltEngine::setCursorPict(byte *sprite) {
	byte cursorBitmap[32]; // 16x16
	byte *srcPtr = getResolvedPtr(sprite, 0x12);

	// Convert 8bpp pixel data to 1bpp monochrome bitmap
	for (int i = 0; i < 32; i++) {
		cursorBitmap[i] = 0x00;
		int16 mask = 0x80;
		while (mask != 0x00) {
			if (*srcPtr++ != 0x00)
				cursorBitmap[i] |= (byte)mask;

			mask >>= 1;
		}
	}

	_xp->setCursorImage(cursorBitmap, 7, 7);
}

} // End of namespace Bolt
