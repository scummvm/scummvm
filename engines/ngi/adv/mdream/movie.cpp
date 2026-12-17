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
#include "common/system.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/ngiarchive.h"
#include "ngi/adv/mdream/dispatch_if.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

namespace {

enum {
	kCallbackNone = 0,
	kCallbackCues = 1,
	kCallbackSceneAndCues = 2
};

// The members of a movie file: the number of the member is its place in the table of files (rsLoad)
class MovieFile {
public:
	explicit MovieFile(const char *name) : _archive(Common::Path(name)) {
		const NgiHeadersMap &headers = _archive.getHeaders();

		_names.resize(headers.size());

		for (NgiHeadersMap::const_iterator it = headers.begin(); it != headers.end(); ++it) {
			const int32 index = it->_value->index;

			if (index >= 0 && static_cast<uint>(index) < _names.size())
				_names[index] = it->_value->filename;
		}
	}

	bool isOpen() const { return !_names.empty(); }

	Common::Array<byte> load(uint32 index) const {
		Common::Array<byte> data;

		if (index >= _names.size() || _names[index].empty())
			return data;

		Common::ScopedPtr<Common::SeekableReadStream> stream(_archive.createReadStreamForMember(Common::Path(_names[index])));

		if (stream) {
			data.resize(stream->size());
			stream->read(data.data(), data.size());
		}

		return data;
	}

private:
	NGIArchive _archive;
	Common::Array<Common::String> _names;
};

} // End of anonymous namespace

// FlsList_ctor (402840), FlsList_load (402A20): the cues of the movie, the first one is current
void Runtime::loadCues(const char *name) {
	Common::File file;

	_cues.clear();
	_movieFrame = 0;
	_cueCurrent = 0;

	if (!file.open(Common::Path(name))) {
		warning("Runtime::loadCues: no file %s", name);
		return;
	}

	const int32 count = file.readSint32LE();

	for (int32 i = 0; i < count && !file.eos(); i++) {
		Cue cue;

		cue.frame = file.readUint32LE();
		cue.track = file.readUint32LE();
		cue.message = file.readUint16LE();
		_cues.push_back(cue);
	}
}

// movie_onFrame (41B520): the cue of the frame plays its track and sends its message
void Runtime::movieOnFrame() {
	if (_cueCurrent < _cues.size() && _cues[_cueCurrent].frame == static_cast<uint32>(_movieFrame)) {
		const Cue cue = _cues[_cueCurrent];

		if (cue.track) {
			if (cue.track == 18)
				cdPlayTrack(18);
			else
				cdQueueTrack(cue.track);
		}

		if (cue.message)
			dispatch(newMessage(0, cue.message), true);

		if (_cueCurrent + 1 < _cues.size())
			_cueCurrent++;
	}

	_movieFrame++;
	cdFadeStep(1);
}

bool Runtime::keyWaiting() {
	Common::Event event;

	pumpEvents();

	return peekKey(event);
}

void Runtime::setMovieShots(const Common::String &name, const Common::String &frames) {
	MovieShots shots;

	shots.name = name;
	shots.name.toLowercase();

	Common::String rest = frames;

	while (!rest.empty()) {
		const uint comma = rest.findFirstOf(',');

		shots.frames.push_back(atoi(rest.substr(0, comma).c_str()));
		rest = comma == Common::String::npos ? Common::String() : rest.substr(comma + 1);
	}

	_movieShots.push_back(shots);
}

void Runtime::movieShot(const Common::String &name, int frame) {
	Common::String lower = name;

	lower.toLowercase();

	for (uint i = 0; i < _movieShots.size(); i++) {
		if (_movieShots[i].name != lower)
			continue;

		for (uint j = 0; j < _movieShots[i].frames.size(); j++) {
			if (_movieShots[i].frames[j] == frame)
				_vm->_system->saveScreenshot();
		}
	}
}

// movie_play (419C60): the frames of the movie are drawn, the delay of the header is the pace
void Runtime::moviePlay(const char *name, int callback, int dx, int dy, bool fadeIn) {
	MovieFile movie(name);
	NGIArchive *savedArchive = _vm->_currArchive;
	const Common::Array<byte> header = movie.load(0);

	if (!movie.isOpen() || header.size() < 36) {
		warning("Runtime::moviePlay: cannot read %s", name);
		return;
	}

	const uint32 count = READ_LE_UINT32(header.data() + 8);
	const uint32 delay = READ_LE_UINT32(header.data() + 12);
	const bool savedModal = _modalRunning;

	_modalRunning = true;

	uint32 time = _vm->_system->getMillis();

	for (uint32 i = 0; i < count && 36 + 8 * (i + 1) <= header.size(); i++) {
		pumpEvents();

		if (_vm->shouldQuit())
			break;

		Common::Event event;

		// the key that waits ends the movie when it is Esc, else it is taken away
		if (peekKey(event)) {
			if (event.kbd.keycode == Common::KEYCODE_ESCAPE)
				break;

			removeKey();
		}

		if (callback == kCallbackSceneAndCues)
			_vm->_currentScene->draw();

		if (callback != kCallbackNone)
			movieOnFrame();

		const uint32 paletteIndex = READ_LE_UINT32(header.data() + 36 + 8 * i);
		const uint32 frameIndex = READ_LE_UINT32(header.data() + 36 + 8 * i + 4);
		Common::Array<byte> palette;
		Ngb frame;
		bool haveFrame = false;

		if (paletteIndex)
			palette = movie.load(paletteIndex);

		if (frameIndex) {
			const Common::Array<byte> data = movie.load(frameIndex);

			haveFrame = !data.empty() && frame.load(data.data(), data.size());

			if (haveFrame && (dx || dy || paletteIndex))
				frame.shiftOrigin(dx, dy);
		}

		if (palette.size() >= 0x400) {
			if (fadeIn) {
				fadeIn = false;

				if (haveFrame) {
					vrtPutNgb8(_vm->_backgroundSurface, frame, nullptr);
					flush();
				}

				paletteFadeIn(palette.data(), 0);
			} else {
				setGamePalette(palette.data());
				setScreenPalette(palette.data());
			}
		}

		if (haveFrame)
			vrtPutNgb8(_vm->_backgroundSurface, frame, nullptr);

		flush();
		movieShot(name, i);

		const uint32 now = _vm->_system->getMillis();
		const int32 wait = static_cast<int32>(delay) - static_cast<int32>(now - time);

		if (wait > 0 && !determinismActive())
			sleepMs(wait);

		time = _vm->_system->getMillis();
	}

	_modalRunning = savedModal;
	_vm->_currArchive = savedArchive;
}

// movie_playIntro (41B630): the first part, the picture of the author, the two story movies
int Runtime::moviePlayIntro() {
	int result = 0;

	moviePlay("z1.mv", kCallbackNone, 0, 0, false);
	paletteFadeOut(-1);
	moviePlay("z2.mv", kCallbackNone, 0, 0, true);
	paletteFadeOut(-1);

	if (keyWaiting())
		result = 17;

	loadCues("i1.fls");
	moviePlay("i1.mv", kCallbackCues, 0, 0, true);
	paletteFadeOut(-1);
	cdFadeStep(1);

	loadCues("i2.fls");

	if (!result)
		result = keyWaiting() ? 1 : 0;

	moviePlay("i2.mv", kCallbackCues, 0, 0, true);

	flushKeys();

	if (_vm->_currentScene)
		releaseSounds(_vm->_currentScene);

	return result;
}

// movie_playFinale (41B960)
void Runtime::moviePlayFinale() {
	loadCues("f.fls");
	moviePlay("f.mv", kCallbackCues, 0, 0, false);
	paletteFadeOut(0);
}

// movie_playLoss (41BAB0): the two movies of the defeat, then the dispatcher is told
void Runtime::moviePlayLoss() {
	loadCues("l1.fls");
	paletteFadeOut(0);
	moviePlay("l1.mv", kCallbackCues, 0, 0, true);
	paletteFadeOut(-1);
	cdFadeStep(1);

	loadCues("l2.fls");
	moviePlay("l2.mv", kCallbackCues, 0, 0, true);

	dispatch(newMessage(0, 839), true);
}

// movie_playBearCatch (41BD80): the bear takes the boy, the movie runs over the forest
void Runtime::moviePlayBearCatch() {
	Dispatcher &d = _dispatcher;
	NGI::Scene *scene = _vm->_currentScene;
	AniObject *hero = d._hero;
	AniObject *stump = sceneAniObject(scene, 54);

	// crash guard: the exe takes the hero and the stump without a test
	if (hero) {
		aniGotoMovementEnd(hero);
		aniSetQueue(hero, nullptr);
		aniStopMovement(hero);
	}

	if (stump) {
		aniGotoMovementEnd(stump);
		aniSetQueue(stump, nullptr);
		aniStopMovement(stump);
	}

	scene->_x = 0;

	if (hero)
		hero->hide();

	if (stump)
		stump->hide();

	loadCues("bear19z.fls");
	moviePlay("bear19z.mv", kCallbackSceneAndCues, 0, 22, false);

	if (hero) {
		hero->show2(5080, 377, 260, 0);
		hero->_shadowsOn = 0;
	}

	dispatch(newMessage(0, 1003, 6000, 300), true);
	d._showFinalSent = 0;
}

} // End of namespace Mdream

} // End of namespace NGI
