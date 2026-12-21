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


#include "ngi/adv/anigames/client/lists.h"
#include "ngi/adv/anigames/profile.h"

namespace NGI {

namespace AniGames {

namespace {

struct KindSection {
	int _kind;
	const char *_section;
};

// the pairs of the static initializer 100055C0
const KindSection kKindSections[] = {
	{ 17, "russia_map" }, { 19, "hasan_map" }, { 27, "winter_1" }, { 20, "scheme_1" },
	{ 24, "spring_1" }, { 21, "scheme_2" }, { 25, "spring_2" }, { 26, "summer" },
	{ 18, "autumn" }, { 22, "scheme_3" }, { 29, "winter_panorama" }, { 23, "scheme_4" },
	{ 28, "winter_2" }, { 31, "outro_lose" }, { 32, "outro_time" }, { 30, "outro_win" }
};

// the part of the line before the first comma and the number after it
void splitValue(const Common::String &value, Common::String &name, int &number) {
	const int comma = value.findFirstOf(',');

	if (comma < 0) {
		name = value;
		number = 0;

		return;
	}

	name = Common::String(value.c_str(), comma);
	number = atoi(value.c_str() + comma + 1);
}

} // End of anonymous namespace

const char *ListBase::sectionName(int kind) {
	for (uint i = 0; i < ARRAYSIZE(kKindSections); i++) {
		if (kKindSections[i]._kind == kind)
			return kKindSections[i]._section;
	}

	return nullptr;
}

bool ListBase::readSection(const Common::String &path, const Common::String &section, Common::StringArray &lines) {
	ProfileFile ini;

	if (!ini.load(Common::Path(path, '/')) || !ini.hasSection(section))
		return false;

	const Common::INIFile::SectionKeyList keys = ini.getKeys(section);

	for (Common::INIFile::SectionKeyList::const_iterator it = keys.begin(); it != keys.end(); ++it)
		lines.push_back(ProfileFile::line(*it));

	return true;
}

// ListBase_loadKind (100057B0)
bool ListBase::loadKind(int kind) {
	const char *section = sectionName(kind);

	if (!section)
		return false;

	Common::StringArray lines;

	if (!readSection(_server->rootFolder() + "AniGames/ani_moves.ini", section, lines) || lines.empty())
		return false;

	parseSection(lines);

	return true;
}

// ListBase_parseSection (100058D0)
void ListBase::parseSection(const Common::StringArray &lines) {
	for (uint i = 0; i < lines.size(); i++) {
		const Common::String &line = lines[i];
		const int space = line.findFirstOf(' ');
		const Common::String key = space < 0 ? line : Common::String(line.c_str(), space);
		Common::String value;

		// a line without a space has no value (the original reads on into the next line)
		for (uint j = space < 0 ? line.size() : space + 1; j < line.size(); j++) {
			if (line[j] != ' ')
				value += line[j];
		}

		const int slash = value.findFirstOf('/');

		if (slash >= 0)
			value = Common::String(value.c_str(), slash);

		addLine(key, value);
	}
}

// ParamList slot 0 (10004AA0)
void ParamList::addLine(const Common::String &key, const Common::String &value) {
	if (key != "set")
		return;

	Param param;

	splitValue(value, param._name, param._value);
	_params.push_back(param);
}

// ParamList_reload (10004A60)
void ParamList::reload(int kind) {
	_params.clear();
	loadKind(kind);
}

bool ParamList::find(const Common::String &name, int &value) const {
	for (uint i = 0; i < _params.size(); i++) {
		if (_params[i]._name == name) {
			value = _params[i]._value;

			return true;
		}
	}

	return false;
}

uint ParamList::getFrames(const char *name) const {
	return 12 * static_cast<uint>(getValue(name)) / 1000;
}

int ParamList::getValue(const char *name) const {
	int value;

	// the original logs a fatal error
	if (!find(name, value))
		error("Can't find scripted value %s", name);

	return value;
}

// PlayList slot 0 (10005E50): the frame of 12 a second, the division of the original truncates
void PlayList::addLine(const Common::String &key, const Common::String &value) {
	if (key != "play")
		return;

	Common::String name;
	int milliseconds;

	splitValue(value, name, milliseconds);

	ISound *sound = _server->loadWave(name, false);

	if (!sound)
		return;

	Play play;

	play._sound.reset(sound);
	play._frame = 12 * milliseconds / 1000;
	_plays.push_back(play);
}

// PlayList_reload (10005E10)
void PlayList::reload(int kind) {
	_plays.clear();
	loadKind(kind);
}

// PlayList_pulse (10006160)
void PlayList::pulse(int frame) {
	for (uint i = 0; i < _plays.size(); i++) {
		if (_plays[i]._frame == frame)
			_plays[i]._sound->play(false);
	}
}

} // End of namespace AniGames

} // End of namespace NGI
