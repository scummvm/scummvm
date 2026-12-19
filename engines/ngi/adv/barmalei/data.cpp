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
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/ngiarchive.h"
#include "ngi/scene.h"
#include "ngi/adv/barmalei/data.h"

namespace NGI {

namespace Barmalei {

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

namespace {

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

} // End of namespace Barmalei

} // End of namespace NGI
