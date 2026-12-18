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

#include "common/debug.h"
#include "common/stream.h"
#include "common/system.h"

#include "graphics/surface.h"

#include "video/flic_decoder.h"

#include "blueice/blueice.h"
#include "blueice/detection.h"

namespace BlueIce {

// Original play_intro: overlays drawn below the intro flic once it passed their frame
static const struct {
	int16 frame;
	const char *name;
} kIntroImages[] = {
	{ 30, "isp1.img" },
	{ 90, "isp0.img" },
	{ 120, "isp2.img" },
	{ 180, "isp0.img" },
	{ 0, nullptr }
};

// Original keyboard_poll: true when a key was pressed
bool BlueIceEngine::keyboardPoll() {
	bool pressed = _keyPressed;
	_keyPressed = false;
	return pressed;
}

// Original play_intro, picture wait: 100 timer intervals (about 5.5 seconds), a left click or a
// key skips the rest of the intro
bool BlueIceEngine::introWait() {
	for (int i = 0; i < 100 && !shouldQuit(); i++) {
		waitTicks(1);
		if ((_mouseButtons & 1) || keyboardPoll())
			return true;
	}
	return shouldQuit();
}

// Original play_intro: screens\intro0.fi1, screens\aom.fi1, then screens\intro.fi1 with intro.flc
// and the intro music
void BlueIceEngine::playIntro() {
	_keyPressed = false;

	fi1LoadScreen("screens\\intro0.fi1", 240, 0, 0, false, false);
	screenSetPalette(_fi1Palette, 256);
	screenUpdateAll();
	bool skip = introWait();

	if (!skip) {
		paletteFade(0x10000, 0, 50, _fi1Palette);
		fi1LoadScreen("screens\\aom.fi1", 240, 0, 0, false, false);
		screenSetPalette(_fi1Palette, 256);
		screenUpdateAll();
		skip = introWait();
	}

	if (skip) {
		debugC(1, kDebugGeneral, "playIntro: skipped");
		_musicAllowed = true;
		_roomLoading = true;
		return;
	}

	paletteFade(0x10000, 0, 50, _fi1Palette);
	fi1LoadScreen("screens\\intro.fi1", 256, 0, 0, false, false);
	screenSetPalette(_fi1Palette, 256);
	screenUpdateAll();

	_thoughtChar = -2;
	_musicAllowed = true;
	playMusic();

	flicPlayFile("intro.flc", 160, 100, true);

	_roomLoading = true;
	_thoughtChar = -1;
	musicFadeOut();
}

// Original flic_playFile / flic_playLoop: plays a flic file at x, y, one frame every 2 timer
// intervals, until its end or a left click or a key. Frames 1 to count - 1 are drawn. The intro
// overlays are drawn when their frame is passed: the next overlay is kept between calls, so
// key.fli only shows the ones the intro did not reach.
void BlueIceEngine::flicPlayFile(const char *name, int16 x, int16 y, bool setPalette) {
	Common::SeekableReadStream *file = openEither(name);
	Video::FlicDecoder flic;
	if (!file || !flic.loadStream(file)) {
		debugC(1, kDebugGeneral, "READFLIC had troubles 3 with %s", name);
		return;
	}

	if (setPalette)
		screenSetPalette(_fi1Palette, 256);
	flic.start();

	// The original starts playing at the second frame: frame 0 (the full first image) is never
	// drawn, only the changes of the next frames are drawn over the current screen.
	const Graphics::Surface *first = flic.decodeNextFrame();
	if (!first)
		return;
	flic.clearDirtyRects();

	// The original only sees keys pressed during the flic: forget the ones typed before (for
	// key.fli, the word typed on the code keyboard)
	_keyPressed = false;

	int16 framesShown = 0;
	_timerTicks = 0;
	for (uint32 i = 1; i < flic.getFrameCount() && !shouldQuit(); i++) {
		const Graphics::Surface *frame = flic.decodeNextFrame();
		if (!frame)
			break;

		flic.copyDirtyRectsToBuffer((byte *)_screen.getBasePtr(x, y), _screen.pitch);
		screenUpdateRect(x, y, frame->w, frame->h);

		framesShown++;
		if (kIntroImages[_introImage].frame && kIntroImages[_introImage].frame < framesShown) {
			imgLoadDraw(kIntroImages[_introImage].name, 374, 343, false);
			screenUpdateRect(374, 343, 627, 395);
			_introImage++;
		}

		// The palette of the flic is ignored, like in the original (its colour chunk callback
		// does nothing): the flic is drawn with the current palette.
		// TODO: the original also cycles the palette here when a cycling range is set (only
		// room 21 sets one)

		bool abort = false;
		do {
			handleEvents();
			if ((_mouseButtons & 1) || keyboardPoll())
				abort = true;
			_system->updateScreen();
			_system->delayMillis(5);
		} while (!abort && _timerTicks < 20 && !shouldQuit());
		_timerTicks = 0;

		if (abort)
			break;
	}
}

} // End of namespace BlueIce
