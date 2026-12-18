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

#include "common/system.h"
#include "common/textconsole.h"

#include "graphics/cursorman.h"
#include "graphics/surface.h"
#include "video/avi_decoder.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/newrobinson.h"
#include "ngi/adv/newrobinson/minigames/minigame.h"

namespace NGI {

namespace Newrobinson {

// avi_play (40AB70): the sounds stop and the movie plays until it ends or a key or the button is
// released; then the sounds of the scene come back
void Game::showNavMovie(const Common::String &name) {
	for (int i = 0; i < 16; i++) {
		SoundVariable &dynamic = scene()._dynamic[i];

		if (dynamic._loaded) {
			dynamic._sound.reset();
			dynamic._loaded = false;
		}
	}

	Scene &place = scene();

	for (uint i = 0; i < place._soundVars.size(); i++) {
		place._soundVars[i]._sound.reset();
		place._soundVars[i]._loaded = false;
	}

	if (_music && _musicName != "none") {
		_music->stop();
		_music.reset();
		_musicName = "none";
	}

	// the messages of keys and of the release of the button before the movie are dropped
	for (Common::List<Common::Event>::iterator it = _events.begin(); it != _events.end();) {
		if (it->type == Common::EVENT_KEYDOWN || it->type == Common::EVENT_KEYUP || it->type == Common::EVENT_LBUTTONUP)
			it = _events.erase(it);
		else
			++it;
	}

	Video::AVIDecoder decoder;
	const bool opened = decoder.loadFile(Common::Path(name + ".avi"));

	// a movie that does not open: the original waits for the release of a key or the button
	if (opened)
		decoder.start();
	else
		warning("ShowNav: %s.avi does not open", name.c_str());

	bool done = false;

	while (!done && !g_ngi->shouldQuit()) {
		pumpEvents();

		while (!_events.empty() && !done) {
			const Common::Event event = _events.front();

			_events.pop_front();

			if (event.type == Common::EVENT_LBUTTONUP)
				done = true;
			else if (event.type == Common::EVENT_KEYUP && (event.kbd.keycode == Common::KEYCODE_ESCAPE || event.kbd.keycode == Common::KEYCODE_SPACE))
				done = true;
		}

		if (_miniProbe && _miniProbe->skipMovie())
			done = true;

		if (opened) {
			if (decoder.endOfVideo()) {
				done = true;
			} else if (decoder.needsUpdate()) {
				const Graphics::Surface *frame = decoder.decodeNextFrame();

				if (frame) {
					Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;
					Graphics::Surface *scaled = frame->scale(640, 480);
					Graphics::Surface *converted = scaled->convertTo(screen.format);

					for (int y = 0; y < converted->h; y++)
						memcpy(screen.getBasePtr(0, y), converted->getBasePtr(0, y), converted->w * screen.format.bytesPerPixel);

					g_ngi->presentRect(0, 0, 640, 480);
					converted->free();
					scaled->free();
					delete converted;
					delete scaled;
				}
			}
		}

		g_system->updateScreen();
		g_system->delayMillis(10);
	}

	CursorMan.showMouse(true);
	g_system->warpMouse(320, 240);
	_cursorPos = Common::Point(320, 240);

	if (!_soundOn)
		return;

	for (uint i = 0; i < place._soundVars.size(); i++) {
		SoundVariable &var = place._soundVars[i];

		var._sound = loadSound(*this, var._wave, var._param, Audio::Mixer::kSFXSoundType);

		if (var._sound)
			var._loaded = true;
	}
}

} // End of namespace Newrobinson

} // End of namespace NGI
