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

#include "ngi/ngi.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

namespace {

const int kEntries = 256;

void toPalette(Palette &palette, const byte *bgr0) {
	for (int i = 0; i < kEntries; i++)
		palette.pal[i] = READ_LE_UINT32(bgr0 + 4 * i) & 0xFFFFFF;

	palette.size = kEntries;
}

} // End of anonymous namespace

namespace {

// Palette_findColor (416AF0) of the white
int paletteWhite() {
	const Palette &palette = rt()->gamePalette();

	for (int i = 0; i < kEntries; i++) {
		if ((palette.pal[i] & 0xFFFFFF) == 0xFFFFFF)
			return i;
	}

	return 0;
}

} // End of anonymous namespace

// gfx_blitKeyed (418A50): the rows of a DIB run from the bottom, src lands at h - src h - y
void blitKeyed(Graphics::ManagedSurface &dst, const Graphics::ManagedSurface &src, int x, int yFromBottom) {
	const int white = paletteWhite();
	const int top = dst.h - src.h - yFromBottom;

	for (int row = 0; row < src.h; row++) {
		for (int column = 0; column < src.w; column++) {
			const int px = x + column;
			const int py = top + row;

			if (px < 0 || py < 0 || px >= dst.w || py >= dst.h)
				continue;

			const byte pixel = *static_cast<const byte *>(src.getBasePtr(column, row));

			if (pixel != white)
				*static_cast<byte *>(dst.getBasePtr(px, py)) = pixel;
		}
	}
}

// gfx_composeOverlay (418B80)
void composeOverlay(Graphics::ManagedSurface &out, int fill, const Graphics::ManagedSurface &a, const Graphics::ManagedSurface *b) {
	out.create(a.w, a.h, Graphics::PixelFormat::createFormatCLUT8());
	out.clear(fill);
	blitKeyed(out, a, 0, 0);

	if (b)
		blitKeyed(out, *b, a.w - b->w - 4, 4);
}

// the white of a is not copied, b lies 4 pixels from the right and the bottom
bool composeSelfTest() {
	Graphics::ManagedSurface a;
	Graphics::ManagedSurface b;
	Graphics::ManagedSurface out;
	const int white = paletteWhite();
	const int other = white == 7 ? 8 : 7;

	a.create(10, 8, Graphics::PixelFormat::createFormatCLUT8());
	a.clear(white);
	*static_cast<byte *>(a.getBasePtr(2, 1)) = other;
	b.create(3, 2, Graphics::PixelFormat::createFormatCLUT8());
	b.clear(other);

	composeOverlay(out, 5, a, &b);

	bool ok = *static_cast<const byte *>(out.getBasePtr(2, 1)) == other;

	ok = ok && *static_cast<const byte *>(out.getBasePtr(0, 0)) == 5;
	// b: x from 10 - 3 - 4 = 3, the rows 8 - 2 - 4 = 2 and 3 from the top
	ok = ok && *static_cast<const byte *>(out.getBasePtr(3, 2)) == other && *static_cast<const byte *>(out.getBasePtr(5, 3)) == other;
	ok = ok && *static_cast<const byte *>(out.getBasePtr(6, 3)) == 5 && *static_cast<const byte *>(out.getBasePtr(3, 4)) == 5;

	return ok;
}

// Texture_hit (40C6F0), Palette_findColor (416AF0): the white of the palette is the key
bool pictureHit(Texture *texture, int x, int y) {
	const Bitmap *bitmap = texture->getPixelData();

	if (!bitmap)
		return false;

	const Dims size = texture->getDimensions();

	if (x < texture->_x || y < texture->_y || x >= texture->_x + size.x || y >= texture->_y + size.y)
		return false;

	const int white = paletteWhite();

	Common::ScopedPtr<Bitmap> picture(bitmap->reverseImage(false));
	Graphics::ManagedSurface surface;

	surface.create(picture->_width, picture->_height, Graphics::PixelFormat::createFormatCLUT8());
	surface.clear(white);
	picture->putDib8To(surface, 0, 0, white);

	const int px = x - texture->_x;
	const int py = y - texture->_y;

	if (px >= surface.w || py >= surface.h)
		return false;

	return *static_cast<const byte *>(surface.getBasePtr(px, py)) != white;
}

// ---- the loops that wait: the windows messages are kept, the keys can be read ----

bool Runtime::pumpEvents() {
	Common::Event event;
	Common::EventManager *eventMan = _vm->_system->getEventManager();

	while (eventMan->pollEvent(event))
		_events.push_back(event);

	if (_escAt && ++_pumpCount == _escAt) {
		event = Common::Event();
		event.type = Common::EVENT_KEYDOWN;
		event.kbd.keycode = Common::KEYCODE_ESCAPE;
		_events.push_back(event);
		event.type = Common::EVENT_KEYUP;
		_events.push_back(event);
	}

	return !_vm->shouldQuit();
}

bool Runtime::peekKey(Common::Event &event) const {
	for (Common::List<Common::Event>::const_iterator it = _events.begin(); it != _events.end(); ++it) {
		if (it->type == Common::EVENT_KEYDOWN || it->type == Common::EVENT_KEYUP) {
			event = *it;
			return true;
		}
	}

	return false;
}

bool Runtime::removeKey() {
	for (Common::List<Common::Event>::iterator it = _events.begin(); it != _events.end(); ++it) {
		if (it->type == Common::EVENT_KEYDOWN || it->type == Common::EVENT_KEYUP) {
			_events.erase(it);
			return true;
		}
	}

	return false;
}

void Runtime::flushKeys() {
	while (removeKey())
		;
}

// Sleep (the events of the engine are looked at while it waits)
void Runtime::sleepMs(uint32 ms) {
	while (ms) {
		const uint32 step = MIN<uint32>(ms, 10);

		_vm->_system->delayMillis(step);
		ms -= step;
		pumpEvents();
	}
}

// vrtFlush
void Runtime::flush() {
	_vm->presentRect(0, 0, kScreenWidth, kScreenHeight);
	_vm->_system->updateScreen();
}

// ---- the palette ----

void Runtime::setGamePalette(const byte *bgr0) {
	memcpy(_gameBlock, bgr0, sizeof(_gameBlock));
	_gameBlockSet = true;
	toPalette(_gamePalette, _gameBlock);
}

// ngiSetPalette (0, -256, palette)
void Runtime::showPalette(const byte *bgr0) {
	toPalette(_screenPalette, bgr0);
	flush();
}

void Runtime::setScreenPalette(const byte *bgr0) {
	showPalette(bgr0);
}

// palette_set (4182C0)
void Runtime::paletteSet(const byte *bgr0) {
	setGamePalette(bgr0);
}

// palette_fadeOut (4182F0, 435AB0): the build of 1999 steps the CD on every fifth step
void Runtime::paletteFadeOut(int mode) {
	byte work[0x400];

	if (!_gameBlockSet) {
		memset(work, 0, sizeof(work));
		showPalette(work);

		return;
	}

	memcpy(work, _gameBlock, sizeof(work));

	for (int step = 0; step < 256; step++) {
		for (int i = 0; i < kEntries * 4; i += 4) {
			for (int channel = 0; channel < 3; channel++) {
				if (work[i + channel])
					work[i + channel]--;
			}
		}

		showPalette(work);

		if (!czechRules() || !(step % 5))
			cdFadeStep(mode);

		sleepMs(1);

		if (_vm->shouldQuit())
			break;
	}

	_gameBlockSet = false;
	memset(_gameBlock, 0, sizeof(_gameBlock));
	_gamePalette.size = 0;
	memset(_gamePalette.pal, 0, sizeof(_gamePalette.pal));
}

// palette_fadeIn (4183E0): the colors rise from the dark by the level of their brightest channel
void Runtime::paletteFadeIn(const byte *bgr0, int mode) {
	byte current[0x400];
	byte chroma[0x400];

	memset(current, 0, sizeof(current));

	// what is left of the color when its gray part, the least channel, is taken away
	for (int i = 0; i < kEntries * 4; i += 4) {
		const byte least = MIN(MIN(bgr0[i], bgr0[i + 1]), bgr0[i + 2]);

		chroma[i] = bgr0[i] - least;
		chroma[i + 1] = bgr0[i + 1] - least;
		chroma[i + 2] = bgr0[i + 2] - least;
	}

	for (int level = 255; level >= 0; level--) {
		for (int i = 0; i < kEntries * 4; i += 4) {
			const byte *target = bgr0 + i;
			const byte *ch = chroma + i;
			byte *cur = current + i;

			if (MAX(MAX(target[0], target[1]), target[2]) < level)
				continue;

			bool moved = false;
			const bool notStepA = ch[0] != 0 || ch[2] + cur[1] - ch[1] != cur[2];
			const bool notStepB = ch[1] != 0 || ch[2] + cur[0] - cur[2] != ch[0];
			const bool notStepC = ch[2] != 0 || ch[1] + cur[0] - cur[1] != ch[0];

			if (notStepA && notStepB && notStepC) {
				if (ch[2] > cur[2] || cur[1] < ch[1] || cur[0] < ch[0]) {
					if (ch[2] > ch[1] && ch[2] > ch[0])
						cur[2]++;
					else if (ch[1] > ch[0])
						cur[1]++;
					else
						cur[0]++;

					moved = true;
				}
			} else {
				if (ch[2] > cur[2]) {
					cur[2]++;
					moved = true;
				}

				if (ch[1] > cur[1]) {
					cur[1]++;
					moved = true;
				}

				if (ch[0] > cur[0]) {
					cur[0]++;
					moved = true;
				}
			}

			if (!moved && target[2] > cur[2]) {
				cur[2]++;
				cur[1]++;
				cur[0]++;
			}
		}

		showPalette(current);
		cdFadeStep(mode);
		sleepMs(1);

		if (_vm->shouldQuit())
			break;
	}

	setGamePalette(bgr0);
}

// Scene_setPalette (40F6D0, 42F640): the picture is drawn first, then the colors come
void Runtime::sceneSetPalette(NGI::Scene *scene, int fade) {
	if (!scene || !scene->_palette.size) {
		// crash guard: the exe copies a palette that does not exist
		warning("Runtime::sceneSetPalette: the scene has no palette");
		return;
	}

	byte bytes[0x400];

	for (int i = 0; i < kEntries; i++)
		WRITE_LE_UINT32(bytes + 4 * i, scene->_palette.pal[i]);

	_vm->_currArchive = scene->_libHandle.get();

	if (fade) {
		paletteFadeOut(czechRules() ? -1 : 0);
		scene->draw();
		flush();
		cdFadeStep(1);
		paletteFadeIn(bytes, 1);
	} else {
		scene->draw();
		flush();
		setScreenPalette(bytes);
	}

	paletteSet(bytes);

	// the cursor of the game comes back (1999)
	setCursorKind(kCursorPointer);
}

// the scene palette goes to the game block and the screen at once (2004 movie_playBearCatch)
void Runtime::sceneShowPalette(NGI::Scene *scene) {
	if (!scene || !scene->_palette.size) {
		// crash guard: the exe copies a palette that does not exist
		warning("Runtime::sceneShowPalette: the scene has no palette");
		return;
	}

	byte bytes[0x400];

	for (int i = 0; i < kEntries; i++)
		WRITE_LE_UINT32(bytes + 4 * i, scene->_palette.pal[i]);

	paletteSet(bytes);
	showPalette(bytes);
}

} // End of namespace Mdream

} // End of namespace NGI
