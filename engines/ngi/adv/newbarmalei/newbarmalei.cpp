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

// App_createWindowAndInit (462E70)
bool Game::init() {
	initDisplay();

	_cursors.load();
	_texts.load();
	_heroes.load();
	loadLevels();
	_groups.reset(new HeroGroups(_heroes, _sound));
	_sound._musicVolume = -500;
	_sound.init(_soundWanted);

	return true;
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
