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

// the wait of a frame: a delay above 0 is divided by the game speed, one below 0 is not scaled
int Script::frameWait(Game &game, int delay) {
	if (delay > 0)
		return ABS(static_cast<int>(static_cast<double>(delay) / speedFactor(game._speedIndex)));

	if (delay < 0)
		return ABS(delay);

	return 0;
}

// the picture of the frame: the preloaded one, or the member of the movie
NgbPtr Script::picture(Game &game, int frame, int movieIndex) {
	if (_preloaded) {
		// auto-accepted crash guard: the frame is not tested in the original
		if (frame < 0 || frame >= static_cast<int>(_frames.size()))
			return NgbPtr();

		Frame &entry = _frames[frame];

		if (!entry._ngb && !entry._picture.empty()) {
			NgbPtr ngb(new Ngb());

			if (ngb->load(entry._picture.data(), entry._picture.size()))
				entry._ngb = ngb;
		}

		return entry._ngb;
	}

	return loadPicture(*_movie._lib, movieIndex);
}

// Script_update (4165B0)
void Script::update(Game &game, const int &x, const int &y, int flags, DrawState &draw) {
	const char *owner = "Frid";

	if ((flags & 2) == 2) {
		owner = "Roby";
		flags -= 2;
	}

	if (!_playing || !_prepared || !_parsed || _frames.empty())
		return;

	if (!_timed) {
		runFrame(game, flags, owner);

		if (game._scriptAbort == 1 || !_prepared)
			return;

		const int delay = _frames[_currentFrame]._delay;

		_timed = true;

		if (delay < 0)
			_nextTime = ABS(delay) + game.timeNow();
		else if (delay == 0)
			_nextTime = game._now;
		else
			_nextTime = frameWait(game, delay) + game.timeNow();
	}

	int late = static_cast<int>(game.timeNow() - static_cast<uint32>(_nextTime));

	if (late > 0) {
		int wait;

		while (true) {
			_currentFrame++;

			if (_currentFrame < _totalFrames) {
				runFrame(game, flags, owner);

				if (game._scriptAbort == 1 || !_prepared)
					return;
			} else {
				if (!_loop)
					_playing = false;

				_currentFrame = 0;
				_timed = false;
			}

			wait = frameWait(game, _frames[_currentFrame]._delay);

			if (late <= wait)
				break;

			late -= wait;
		}

		_nextTime = wait - late + game.timeNow();
	}

	if (!_playing)
		return;

	if (_hasMovie && !game._clearScreen) {
		if (flags == 0) {
			Scene &place = game.scene();
			NgbPtr ngb = picture(game, _currentFrame, _currentFrame + 2);

			if (ngb) {
				ngb->setOrigin(place._gridShiftX + place._leftTopGridX + x * place._gridSizeX - place._scrollX - _shiftX,
				               place._gridShiftY + place._leftTopGridY + y * place._gridSizeY - place._scrollY - _shiftY);
			}

			draw._ngb = ngb;
			draw._pending = true;
		}

		return;
	}

	if (!_hasMovie && !game._clearScreen)
		return;

	game.scene().clearAndPresent(game);
	game._clearScreen = 0;
}

// Script_showFrame (4169A0)
void Script::showFrame(Game &game, const int &x, const int &y, int frame, int flags, DrawState &draw) {
	if (!_prepared || !_parsed)
		return;

	const char *owner = "Frid";

	if ((flags & 2) == 2) {
		owner = "Roby";
		flags -= 2;
	}

	runFrameAt(game, frame, flags, owner);

	if (game._scriptAbort == 1 || !_prepared || flags)
		return;

	int index = 0;

	if (!_preloaded) {
		// the number of the picture is in the script of the movie: the table of the frames
		const Common::Array<byte> &table = _movie._script;
		const uint32 base = table.size() >= 4 ? READ_LE_UINT32(&table[0]) : 0;
		const uint32 pos = base + 8 * frame + 4;

		// auto-accepted crash guard: the table is not tested in the original
		if (frame < 0 || pos + 4 > table.size())
			return;

		index = READ_LE_UINT32(&table[pos]);
	}

	NgbPtr ngb = picture(game, frame, index);

	Scene &place = game.scene();

	if (ngb) {
		ngb->setOrigin(place._gridShiftX + place._leftTopGridX + x * place._gridSizeX - place._scrollX - _shiftX,
		               place._gridShiftY + place._leftTopGridY + y * place._gridSizeY - place._scrollY - _shiftY);
	}

	draw._ngb = ngb;
	draw._pending = true;
}

// Script_stop (416B80)
void Script::stop() {
	if (!_prepared || !_parsed)
		return;

	if (_preloaded && _hasMovie) {
		for (uint i = 0; i < _frames.size(); i++) {
			_frames[i]._picture.clear();
			_frames[i]._ngb.reset();
		}
	}

	_prepared = false;

	if (_hasMovie)
		_movie.unloadScript();
}

// Script_unload (416C00)
void Script::unload() {
	if (!_parsed)
		return;

	if (_prepared)
		stop();

	_prepared = false;
	_parsed = false;
	_playing = false;

	if (_hasMovie)
		_movie.close();

	_frames.clear();
	_totalFrames = 0;
	_name = "script destroyed";
}

// Script_runFrame (416D20)
void Script::runFrame(Game &game, int mode, const char *owner) {
	if (!_playing || !_prepared)
		return;

	game._scriptAbort = 0;

	for (int i = 0; _currentFrame < static_cast<int>(_frames.size()) && i < _frames[_currentFrame]._count; i++) {
		const Statement &statement = _frames[_currentFrame]._statements[i];

		if (!mode || (!statement._keyword.equalsIgnoreCase("Sound") && !statement._keyword.equalsIgnoreCase("Text"))) {
			game.runStatement(statement._keyword, statement._args, owner);

			if (game._scriptAbort == 1 || !_prepared)
				break;
		}
	}
}

// Script_runFrameAt (416E30)
void Script::runFrameAt(Game &game, int frame, int mode, const char *owner) {
	if (!_playing || !_prepared || frame < 0 || frame >= static_cast<int>(_frames.size()))
		return;

	for (int i = 0; i < _frames[frame]._count; i++) {
		// the text of the check is the statement of the current frame, as in the original
		const Common::String &other = _currentFrame < static_cast<int>(_frames.size()) && i < _frames[_currentFrame]._count ? _frames[_currentFrame]._statements[i]._keyword : _frames[frame]._statements[i]._keyword;
		const Statement &statement = _frames[frame]._statements[i];

		if (!mode || (!statement._keyword.equalsIgnoreCase("Sound") && !other.equalsIgnoreCase("Text"))) {
			game.runStatement(statement._keyword, statement._args, owner);

			if (game._scriptAbort == 1 || !_prepared)
				break;
		}
	}
}

// Script_play (416F20)
void Script::play(int loop, int frame) {
	_loop = loop != 0;
	_playing = true;
	_currentFrame = frame;
	_timed = frame != 0;
}

} // End of namespace Newrobinson

} // End of namespace NGI
