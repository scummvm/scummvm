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

#include "common/file.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/ngiarchive.h"
#include "ngi/scene.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"

namespace NGI {

namespace Newbarmalei {

// Game_start (45B3A0): game.lvl is the difficulty (1 to 3), then the progress (-1 or more)
void Game::loadLevels() {
	// the file that Game_saveProgress wrote comes first, then the one of the game folder
	Common::ScopedPtr<Common::SeekableReadStream> saved(g_system->getSavefileManager()->openForLoading("game.lvl"));
	Common::File file;
	Common::SeekableReadStream *stream = saved.get();
	Common::String line;

	if (!stream && file.open(Common::Path("game.lvl")))
		stream = &file;

	if (!stream)
		return;

	if (readLine(*stream, line)) {
		_difficulty = CLIP(atoi(line.c_str()), 1, 3);

		if (readLine(*stream, line))
			_progress = MAX(atoi(line.c_str()), -1);
	}
}

// App_createWindowAndInit (462E70): the three areas of the display, all with the origin
bool Game::init() {
	// the view is 800 by 480 (viewRect, set before Game_start)
	Common::Rect &view = g_ngi->_sceneRect;

	view.right = view.left + 799;
	view.bottom = view.top + 479;

	_indexed.create(kScreenWidth, kScreenHeight, Graphics::PixelFormat::createFormatCLUT8());
	_indexed.clear(0);

	_play.reset(new Vrt(0, 40, 800, 480, 256));
	_bottom.reset(new Vrt(0, 520, 800, 80, 256));
	_top.reset(new Vrt(0, 0, 800, 40, 256));

	_play->setBuffer(1);
	_bottom->setBuffer(1);
	_top->setBuffer(1);

	_cursors.load();
	_texts.load();
	_heroes.load();
	loadLevels();
	_groups.reset(new HeroGroups(_heroes, _sound));
	_sound._musicVolume = -500;
	_sound.init(_soundWanted);

	return true;
}

// palette_findColor (477A40): the entry that is white, 0 when there is none
int Game::keyColor() const {
	for (int i = 0; i < 256; i++) {
		if (_colors[i][0] == 0xFF && _colors[i][1] == 0xFF && _colors[i][2] == 0xFF)
			return i;
	}

	return 0;
}

// palette_set (479990)
void Game::setCurrentPalette(const byte *bgr0) {
	memcpy(_current, bgr0, sizeof(_current));
	_hasCurrent = true;
}

// ngiSetPalette (10001340)
void Game::setPalette(const byte *bgr0) {
	for (int i = 0; i < 256; i++) {
		_colors[i][0] = bgr0[4 * i + 2];
		_colors[i][1] = bgr0[4 * i + 1];
		_colors[i][2] = bgr0[4 * i];
	}
}

void Game::show(const Common::Rect &area) {
	const Common::Rect part = area.findIntersectingRect(_indexed.getBounds());

	if (part.isEmpty())
		return;

	Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;
	const Graphics::PixelFormat &format = screen.format;

	for (int y = part.top; y < part.bottom; y++) {
		const byte *src = static_cast<const byte *>(_indexed.getBasePtr(part.left, y));
		byte *dest = static_cast<byte *>(screen.getBasePtr(part.left, y));

		for (int x = 0; x < part.width(); x++) {
			const byte *color = _colors[src[x]];
			const uint32 pixel = format.RGBToColor(color[0], color[1], color[2]);

			if (format.bytesPerPixel == 2)
				WRITE_UINT16(dest + x * 2, pixel);
			else
				WRITE_UINT32(dest + x * 4, pixel);
		}
	}

	g_ngi->presentRect(part.left, part.top, part.width(), part.height());
}

// vrtFlush
void Game::flush(Vrt &ctx) {
	show(ctx.flush(_indexed));
}

void Game::present() {
	g_system->updateScreen();
}

// Game_loadFadeTables (461A30): rsLoadFadeTable of the first member of the library
bool Game::loadFadeTables(const Common::String &library, bool apply) {
	_fade.clear();

	if (library.empty()) {
		if (apply && _play)
			_play->setFadeTable(nullptr);

		return true;
	}

	NlLibrary lib{Common::Path(library)};
	Common::Array<byte> data;

	if (!lib.isOpen() || !lib.load(0, data))
		return false;

	if (!_fade.load(data.data(), data.size()))
		return false;

	if (apply && _play)
		_play->setFadeTable(&_fade);

	return true;
}

} // End of namespace Newbarmalei

} // End of namespace NGI
