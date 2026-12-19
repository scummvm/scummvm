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

// project_load (47C380): the name of the game, then the project and its scenes
bool Loader::load(MfcArchive &file) {
	_gameName = file.readPascalString();

	_gameProject.reset(new GameProject());

	if (!_gameProject->load(file))
		error("Cannot load project");

	g_ngi->_gameProject = _gameProject.get();

	return true;
}

// Project_getSceneById (477290)
bool Loader::loadScene(int sceneId) {
	SceneTag *tag;

	if (getSceneTagBySceneId(sceneId, &tag) < 0)
		return false;

	if (!tag->_scene)
		tag->loadScene();

	return tag->_scene != nullptr;
}

namespace {

// CStdioFile::ReadString (4AE10D) with 255 characters: false at the end of the file
bool readLine(Common::SeekableReadStream &file, Common::String &line) {
	if (file.eos())
		return false;

	line = file.readLine();

	if (line.empty() && file.eos())
		return false;

	if (line.size() > 254)
		line = line.substr(0, 254);

	return true;
}

// strtok (String, Delimiter) then strtok (0, newline): the id and the text of a line
bool splitText(const Common::String &line, TextEntry &entry) {
	const uint semicolon = line.findFirstOf(';');

	if (semicolon == Common::String::npos)
		return false;

	entry._id = atoi(line.substr(0, semicolon).c_str());
	entry._text = line.substr(semicolon + 1);

	return true;
}

void loadTexts(Common::SeekableReadStream &file, uint count, Common::Array<TextEntry> &entries) {
	for (uint i = 0; i < count; i++) {
		Common::String line;
		TextEntry entry;

		if (!readLine(file, line))
			break;

		if (!splitText(line, entry))
			warning("project_load: no separator in a line of the texts");

		entries.push_back(entry);
	}
}

} // End of anonymous namespace

void ProjectTexts::load() {
	_entries.clear();
	_fixedCount = 0;
	_riddleCount = 0;
	_riddleBase = 0;

	Common::File st;
	Common::File tasks;
	Common::String line;

	if (st.open(Common::Path("0000.st")) && readLine(st, line))
		_fixedCount = atoi(line.c_str());

	if (tasks.open(Common::Path("tasks.000")) && readLine(tasks, line))
		_riddleCount = atoi(line.c_str());

	if (st.isOpen())
		loadTexts(st, _fixedCount, _entries);

	_fixedCount = _entries.size();

	if (tasks.isOpen())
		loadTexts(tasks, _riddleCount, _entries);

	_riddleCount = _entries.size() - _fixedCount;

	if (_riddleCount)
		_riddleBase = _entries[_fixedCount]._id;
}

// heroes_load (47DBA0): a line of a hero is the count and then the ids, separated by blanks
void Heroes::load() {
	_groups.clear();

	Common::File file;
	Common::String line;

	if (!file.open(Common::Path("hero.000")) || !readLine(file, line))
		return;

	const int count = atoi(line.c_str());

	for (int i = 0; i < count; i++) {
		if (!readLine(file, line))
			break;

		Common::Array<uint16> ids;
		const char *text = line.c_str();
		char *end = nullptr;
		const long wanted = strtol(text, &end, 10);

		while (static_cast<long>(ids.size()) < wanted) {
			const char *next = end;

			while (*next == ' ' || *next == '\r' || *next == '\n')
				next++;

			if (!*next)
				break;

			ids.push_back(static_cast<uint16>(strtol(next, &end, 10)));
		}

		_groups.push_back(ids);
	}
}

// FlsList_load (47DA60)
bool loadFlsCues(Common::SeekableReadStream &stream, Common::Array<FlsCue> &cues) {
	const int32 count = stream.readSint32LE();

	cues.clear();

	for (int32 i = 0; i < count; i++) {
		FlsCue cue;

		cue._frame = stream.readSint32LE();
		cue._track = stream.readSint32LE();
		cue._message = stream.readUint16LE();

		if (stream.err() || stream.eos())
			return false;

		cues.push_back(cue);
	}

	return true;
}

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
