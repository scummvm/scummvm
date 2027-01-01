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
#include "graphics/cursorman.h"
#include "hollywood/tnbt/engine.h"
#ifdef USE_BINK
#include "video/bink_decoder.h"
#endif

namespace Hollywood {
namespace NextBigThing {

// Next to each movie there is a file with its lines: the frame where each one starts, and its text or the end of the last one.
Common::Array<NextBigThingEngine::MovieLine> NextBigThingEngine::loadMovieLines(const Common::String &name) const {
	Common::Array<MovieLine> lines;
	Common::File file;
	if (!file.open(Common::Path(name + ".001")))
		return lines;
	while (!file.eos()) {
		const Common::String kind = file.readLine();
		if (!kind.hasPrefix("B") && !kind.hasPrefix("E"))
			continue;
		MovieLine line;
		line.frame = atoi(file.readLine().c_str());
		if (kind.hasPrefix("B")) {
			file.readLine();
			const uint room = atoi(file.readLine().c_str()), row = atoi(file.readLine().c_str());
			line.text = _texts.find(TextStore::textId(room, row, atoi(file.readLine().c_str())));
		}
		lines.push_back(line);
	}
	return lines;
}

void NextBigThingEngine::movieCue(const Common::String &name, uint frame) {
	const uint kFade = 1500;
	if (name == "VA02" && frame == 3095) {
		playMusic(kNightMusic, 5, kMusicVolume);
	} else if (name == "VA07" && frame == 232) {
		// Dan arrives at the party.
		_noises[kNightNoise].stop();
		playNoise(kPartyNoise, 1, kNoiseVolume, 0.5f, kFade);
		if (!_musics[kPartyMusic].isPlaying())
			playPartyMusic(0, 0.5f);
		_musics[kPartyMusic].fade(0, kMusicVolume, kFade);
	} else if (name == "VA11" && frame == 652) {
		playMusic(kSceneMusic, 18, 1);
	} else if (name == "VA14" && frame == 300) {
		_noises[kNightNoise].fadeOut(500);
	} else if (name == "VA05" && (frame == 12 || frame == 27 || frame == 51)) {
		// Edgar tells where he was born.
		startLine(_texts.find(TextStore::textId(kCoatCheck, 95, frame == 12 ? 10 : frame == 27 ? 11 : 12)));
	} else if (chapter() == 2) {
		chapter2MovieCue(name, frame);
	} else if (chapter() == 3) {
		chapter3MovieCue(name, frame);
	} else if (chapter() == 4) {
		chapter4MovieCue(name, frame);
	} else if (chapter() == 5) {
		chapter5MovieCue(name, frame);
	} else if (chapter() == 6) {
		chapter6MovieCue(name, frame);
	}
}

bool NextBigThingEngine::playMovie(const Common::String &name, bool hold, uint first, uint last) {
#ifdef USE_BINK
	if (!running())
		return false;
	Video::BinkDecoder decoder;
	if (!decoder.loadFile(Common::Path(name + ".000")) || !decoder.setOutputPixelFormat(_screen.format)) {
		fail("Cannot open a movie");
		return false;
	}
	if (first > 1 && !decoder.seekToFrame(first - 1)) {
		fail("Cannot seek to a movie frame");
		return false;
	}
	// The music, the voices and the noises of a movie come together, and follow the volume of the noises.
	decoder.setSoundType(Audio::Mixer::kSFXSoundType);
	// The first two tracks are for the speakers on the sides, the third one for the one in the middle.
	for (uint i = 1; i < decoder.getAudioTrackCount(); ++i)
		decoder.setAudioTrackMute(i, false);
	const Common::Array<MovieLine> lines = loadMovieLines(name);
	Common::Rect bounds(decoder.getWidth(), decoder.getHeight());
	bounds.clip(kWidth, kHeight);
	CursorMan.showMouse(false);
	uint next = 0;
	int text = -1;
	bool skipped = false;
	_movie = &decoder;
	while (running() && !skipped && !decoder.endOfVideo() && (!last || decoder.getCurFrame() + 1 < (int)last)) {
		skipped = poll(false);
		const uint32 now = gameTime();
		advanceSounds(now - _time);
		_time = now;
		if (!decoder.needsUpdate()) {
			_system->delayMillis(5);
			continue;
		}
		const Graphics::Surface *image = decoder.decodeNextFrame();
		// Queue the first packet of every audio track before starting the mixer.
		if (!decoder.isPlaying())
			decoder.start();
		for (; next < lines.size() && lines[next].frame <= decoder.getCurFrame() + 1; ++next)
			text = lines[next].text;
		if (!image)
			continue;
		_screen.copyRectToSurface(*image, 0, 0, bounds);
		if (hold)
			_closeup.copyFrom(_screen);
		movieCue(name, decoder.getCurFrame() + 1);
		if (text >= 0 && hasSubtitles(Audio::Mixer::kSFXSoundType))
			drawSubtitle(_screen, _lineFont, _texts.read(text), speakerColor(_texts.speaker(text)));
		else if (_speaking && hasSubtitles(Audio::Mixer::kSpeechSoundType))
			drawSubtitle(_screen, _lineFont, _subtitle, speakerColor(_speaker));
		present(_screen);
	}
	_movie = nullptr;
	if (skipped && _speaking) {
		_audio.stopSpeech(false);
		_speaking = false;
	}
	_time = gameTime();
	return !skipped && running();
#else
	return false;
#endif
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
