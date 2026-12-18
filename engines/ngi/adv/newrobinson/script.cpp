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

#include "common/textconsole.h"

#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

// Movie_openArchive (40A870)
bool Movie::openArchive(Game &game, const Common::String &name) {
	if (_scriptLoaded || _open)
		return false;

	_name = name;
	_lib = game.openMovie(name);

	if (!_lib)
		return false;

	_open = true;
	_scriptLoaded = false;

	return true;
}

// Movie_loadScript (40AA30)
bool Movie::loadScript(Game &game) {
	if (_scriptLoaded)
		return false;

	if (!_open && !openArchive(game, Common::String(_name)))
		return false;

	_lib->load(0, _script);
	_scriptLoaded = true;

	return true;
}

// Movie_unloadScript (40AAB0)
void Movie::unloadScript() {
	if (_scriptLoaded && _open) {
		_script.clear();
		_scriptLoaded = false;
	}
}

// Movie_close (40AB00)
void Movie::close() {
	if (_open) {
		if (_scriptLoaded)
			unloadScript();

		_lib.reset();
		_open = false;
	}
}

// Script_load (415C40)
bool Script::load(Game &game, const Common::String &name, const LibraryPtr &lib) {
	if (_prepared || _parsed)
		return false;

	Common::Array<byte> file;

	if (!lib || !lib->loadByName(name + ".fs", file)) {
		warning("Script::load: cannot find script \"%s.fs\"", name.c_str());

		return false;
	}

	TextBuffer text;
	Common::String keyword;
	Common::String args;
	Common::String section;

	text.reset(file);

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	_name = name;

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	if (keyword == "MovieName") {
		argsSection(args, 0, section, 2000);

		if (section == "NULL") {
			_hasMovie = false;
		} else {
			_movie.openArchive(game, section);
			_hasMovie = true;
		}
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	if (keyword == "Shift") {
		argsSection(args, 0, section, 2000);
		_shiftX = argsGetInt(section, 0);
		_shiftY = argsGetInt(section, 1);
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	if (keyword == "TotalFrames") {
		argsSection(args, 0, section, 2000);
		_totalFrames = argsGetInt(section, 0);
	}

	_frames.clear();
	_frames.resize(MAX(_totalFrames, 0));

	for (int i = 0; i < _totalFrames; i++) {
		Frame &frame = _frames[i];

		frame._count = -1;

		if (!readStatement(text, keyword, kKeywordMax, args, 500))
			return false;

		if (keyword == "Frame") {
			argsSection(args, 0, section, 2000);
			frame._count = argsGetInt(section, 1);
		}

		if (!readStatement(text, keyword, kKeywordMax, args, 500))
			return false;

		if (keyword == "Delay") {
			argsSection(args, 0, section, 2000);
			frame._delay = argsGetInt(section, 0);
		}

		if (frame._count < 0) {
			warning("Error in script %s.fs in %d frame", _name.c_str(), i);

			return false;
		}

		frame._statements.resize(frame._count);

		for (int j = 0; j < frame._count; j++) {
			if (!readStatement(text, keyword, kKeywordMax, args, 500))
				return false;

			frame._statements[j]._keyword = keyword;
			frame._statements[j]._args = args;
		}
	}

	_currentFrame = 0;
	adjustSoundDelays(game);

	const int delay = _totalFrames > 0 ? _frames[_currentFrame]._delay : 0;

	if (delay > 0)
		_nextTime = game._now + ABS(static_cast<int>(static_cast<double>(delay) / speedFactor(game._speedIndex)));
	else if (delay == 0)
		_nextTime = game._now;
	else
		_nextTime = game._now + ABS(delay);

	_playing = false;
	_loop = false;
	_timed = false;
	_prepared = false;
	_parsed = true;

	return true;
}

// Script_prepare (416480)
bool Script::prepare(Game &game, const Common::String &name, bool preload, const LibraryPtr &lib) {
	if (_prepared)
		return false;

	if (!_parsed && !load(game, name, lib))
		return false;

	_preloaded = false;

	if (_hasMovie) {
		_movie.loadScript(game);

		if (preload && _movie._open) {
			for (int i = 0; i < _totalFrames; i++)
				_movie._lib->load(i + 2, _frames[i]._picture);

			_preloaded = true;
		}
	}

	const int delay = _totalFrames > 0 ? _frames[_currentFrame]._delay : 0;

	if (delay > 0)
		_nextTime = game._now + ABS(static_cast<int>(static_cast<double>(delay) / speedFactor(game._speedIndex)));
	else if (delay == 0)
		_nextTime = game._now;
	else
		_nextTime = game._now + ABS(delay);

	_parsed = true;
	_prepared = true;

	return true;
}

// Script_adjustSoundDelays (416F60)
void Script::adjustSoundDelays(Game &game) {
	uint32 unitDelay = 0;
	uint32 frameDelay = 0;
	int repeat = 0;

	for (int f = 0; f < _totalFrames; f++) {
		Frame &frame = _frames[f];

		for (int s = 0; s < frame._count; s++) {
			const Statement &statement = frame._statements[s];

			if (!statement._keyword.equalsIgnoreCase("Sound") || argsCount(statement._args) < 3)
				continue;

			Common::String first;
			Common::String wave;

			argsGet(statement._args, 0, first, 1000);
			repeat = argsGetInt(statement._args, 2);

			if (!first.empty() && first[0] == '"') {
				wave = first.substr(1);
				dropLast(wave);
			} else {
				const int var = game.soundVarFind(first);

				if (var < 0)
					return;

				wave = game._scenes[game._sceneIndex]._soundVars[var]._wave;
			}

			if (!game._waveLib || !game._waveLib->isOpen())
				continue;

			const int index = game._waveLib->find(wave);

			if (index < 0)
				continue;

			uint32 size = 0;
			Common::String waveName;

			game._waveLib->getInfo(index, size, waveName);

			const uint32 bytes = 1000 * size - 40000;
			const uint32 samples = static_cast<uint32>(static_cast<int32>(static_cast<double>(bytes) / static_cast<double>(2 * speedFrequency(game._speedIndex))));

			// auto-accepted crash guard: the original divides by the count of the statement without a test
			if (repeat != 0) {
				unitDelay = samples / static_cast<uint32>(repeat);
				frameDelay = unitDelay;
			}
		}

		if (repeat > 0) {
			if (frame._delay > 0)
				frame._delay = static_cast<int>(static_cast<double>(frameDelay) * speedFactor(game._speedIndex));
			else if (frame._delay < 0)
				frame._delay = -static_cast<int>(unitDelay);

			repeat--;
		}
	}
}

// Script_hasKeyword (421770)
bool Script::hasKeyword(const Common::String &keyword) const {
	for (uint i = 0; i < _frames.size(); i++) {
		for (int j = 0; j < _frames[i]._count; j++) {
			if (_frames[i]._statements[j]._keyword == keyword)
				return true;
		}
	}

	return false;
}

} // End of namespace Newrobinson

} // End of namespace NGI
