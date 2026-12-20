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
#include "hollywood/runaway/runaway3/engine.h"
#ifdef USE_BINK
#include "video/bink_decoder.h"
#endif

namespace Hollywood {
namespace Runaway3 {

void RunawayEngine::movieCue(const char *file, uint frame) {
	struct Cue {
		uint frame, row, variant;
	};
	// Chapter 5 movies carry the voices in the Bink soundtrack. The
	// corresponding text comes from the current room, except for D13.
	struct MovieLine {
		byte movie;
		uint16 frame;
		int8 row;
		byte variant;
	};
	static const MovieLine chapter5[] = {
		{1, 97, 50, 0}, {1, 198, 50, 1}, {1, 284, 50, 2}, {1, 367, 50, 3}, {1, 462, 50, 4},
		{1, 500, -1, 0},
		{2, 48, 4, 0}, {2, 98, -1, 0},
		{3, 121, 50, 0}, {3, 165, 50, 1}, {3, 211, 50, 2}, {3, 240, 50, 3}, {3, 290, -1, 0},
		{3, 347, 50, 20}, {3, 432, 50, 21}, {3, 526, -1, 0}, {3, 541, 50, 34}, {3, 615, 50, 35},
		{3, 672, -1, 0},
		{4, 1, 99, 52}, {4, 60, 99, 53}, {4, 165, -1, 0}, {4, 244, 99, 54}, {4, 290, -1, 0},
		{4, 819, 99, 56}, {4, 880, -1, 0},
		{5, 40, 3, 10}, {5, 86, 3, 12}, {5, 154, -1, 0},
		{13, 17, 0, 0}, {13, 170, 0, 1}, {13, 280, 0, 2}, {13, 370, -1, 0}, {13, 498, 0, 3},
		{13, 672, -1, 0},
		{22, 122, 91, 0}, {22, 302, -1, 0},
		{23, 1, 25, 10}, {23, 150, 25, 11}, {23, 310, -1, 0},
		{29, 186, 42, 3}, {29, 280, 42, 4}, {29, 342, -1, 0},
		{30, 109, 0, 60}, {30, 173, 0, 61}, {30, 246, 0, 62}, {30, 313, 0, 63}, {30, 349, 0, 64},
		{30, 455, 0, 65}, {30, 499, 0, 66}, {30, 635, 0, 67}, {30, 712, 0, 68}, {30, 854, 0, 69},
		{30, 913, 0, 70}, {30, 988, 0, 71}, {30, 1101, 0, 72}, {30, 1140, 0, 73}, {30, 1180, -1, 0},
		{32, 4, 30, 0}, {32, 139, 30, 1}, {32, 148, 30, 10}, {32, 218, 30, 11}, {32, 244, 30, 2},
		{32, 384, 30, 3}, {32, 450, -1, 0},
		{50, 1, 1, 11}, {50, 54, 1, 12}, {50, 110, 1, 13}, {50, 216, 1, 14}, {50, 276, -1, 0},
		{51, 3, 2, 11}, {51, 63, 2, 12}, {51, 164, 2, 13}, {51, 240, 2, 14}, {51, 325, -1, 0},
		{52, 3, 3, 11}, {52, 82, 3, 12}, {52, 142, 3, 13}, {52, 263, 3, 14}, {52, 369, -1, 0},
		{53, 3, 4, 11}, {53, 96, 4, 12}, {53, 274, 4, 13}, {53, 380, -1, 0},
		{54, 23, 5, 11}, {54, 137, 5, 12}, {54, 288, -1, 0},
		{55, 3, 6, 11}, {55, 72, 6, 12}, {55, 192, 6, 13}, {55, 254, -1, 0},
		{60, 4, 12, 11}, {60, 100, 12, 12}, {60, 200, -1, 0},
		{61, 23, 13, 11}, {61, 178, -1, 0}, {61, 317, 13, 12}, {61, 440, 13, 13}, {61, 535, -1, 0},
		{62, 99, 14, 11}, {62, 228, -1, 0},
		{63, 70, 15, 11},
		{64, 16, 16, 12}, {64, 190, -1, 0}
	};
	if (!strncmp(file, "DATAVD", 6)) {
		const uint movie = (file[6] - '0') * 10 + file[7] - '0';
		for (const MovieLine &cue : chapter5) {
			if (cue.movie != movie || cue.frame != frame)
				continue;
			_subtitle.clear();
			if (cue.row >= 0) {
				const uint32 id = movie == 13 ? 60200000 + cue.variant * 10 : lineId(cue.row, cue.variant);
				const int index = _audio.findLine(id);
				if (index >= 0)
					_audio.readLine(index, _subtitle);
			}
			break;
		}
		return;
	}

	static const Cue flower[] = {{52, 90, 0}, {100, 0, 0}, {392, 90, 1}, {449, 0, 0}, {524, 90, 2}, {640, 90, 3}, {660, 0, 0}};
	static const Cue act[] = {
		{27, 5, 26}, {87, 5, 27}, {110, 0, 0}, {204, 5, 30}, {356, 0, 0},
		{767, 5, 32}, {882, 5, 31}, {908, 0, 0}, {983, 5, 33}, {1024, 0, 0},
		{1104, 56, 34}, {1258, 56, 35}, {1342, 56, 36}, {1431, 56, 37}, {1466, 0, 0},
		{1528, 56, 38}, {1570, 56, 39}, {1644, 56, 40}, {1696, 56, 41}, {1848, 0, 0}
	};
	static const Cue casino[] = {{159, 3, 70}, {290, 0, 0}};
	const Cue *cues = nullptr;
	uint count = 0;
	if (!strcmp(file, "DATAVZ03.000") && frame == 160)
		_audio.play("RESOURCE.S02", 5, Audio::Mixer::kMusicSoundType, _music, 100);
	if (!strcmp(file, "DATAVB04.000")) {
		cues = flower;
		count = ARRAYSIZE(flower);
	} else if (!strcmp(file, "DATAVB05.000")) {
		cues = act;
		count = ARRAYSIZE(act);
	} else if (!strcmp(file, "DATAVB15.000")) {
		cues = casino;
		count = ARRAYSIZE(casino);
	}
	for (uint i = 0; i < count; ++i) {
		if (cues[i].frame != frame)
			continue;
		_subtitle.clear();
		if (!cues[i].row)
			break;
		const int index = _audio.findLine(lineId(cues[i].row, cues[i].variant));
		if (index >= 0)
			_audio.readLine(index, _subtitle);
	}
}

void RunawayEngine::playMovie(const char *file, uint first, uint32 speech, uint hold, uint last) {
#ifdef USE_BINK
	if (!running())
		return;
	Video::BinkDecoder decoder;
	if (!decoder.loadFile(Common::Path(file)) || !decoder.setOutputPixelFormat(_screen.format)) {
		fail("Cannot open a Runaway 3 movie");
		return;
	}
	for (uint i = 1; i < decoder.getAudioTrackCount(); ++i)
		decoder.setAudioTrackMute(i, false);
	if (first && !decoder.seekToFrame(first - 1)) {
		fail("Cannot seek to a Runaway 3 inventory movie");
		return;
	}
	CursorMan.showMouse(false);
	_npc = false;
	decoder.start();
	int voice = speech ? _audio.findLine(speech) : -1;
	uint32 voiceStart = 0;
	if (!first && voice >= 0 && _audio.playLine(voice, _subtitle))
		voiceStart = _system->getMillis();
	const Graphics::Surface *still = nullptr;
	while (running() && !decoder.endOfVideo()) {
		if (poll(false))
			break;
		if ((still || (!first && voiceStart)) && _system->getMillis() - voiceStart >= _audio.lineDuration()) {
			// A description may span several consecutive speech records.
			if (voice >= 0 && _audio.lineId(voice + 1) / 10 == speech / 10 && _audio.playLine(voice + 1, _subtitle)) {
				++voice;
				voiceStart = _system->getMillis();
				if (still) {
					_screen.blitFrom(*still);
					drawSubtitle();
					present(_screen);
				}
			} else if (still) {
				decoder.pauseVideo(false);
				still = nullptr;
				_subtitle.clear();
			} else {
				break;
			}
		}
		if (!still && decoder.needsUpdate()) {
			const Graphics::Surface *image = decoder.decodeNextFrame();
			const uint frame = decoder.getCurFrame() + 1;
			if (image) {
				_screen.blitFrom(*image);
				if (!first) {
					movieCue(file, frame);
				} else if (frame == first) {
					if (voice >= 0)
						_audio.playLine(voice, _subtitle);
					voiceStart = _system->getMillis();
				} else if (frame == first + hold) {
					// The decoder owns the current image until the next decode.
					decoder.pauseVideo(true);
					still = image;
				}
				drawSubtitle();
				present(_screen);
				if (first && frame >= first + last)
					break;
				// The close-ups in the tent loop under a separate voice.
				if (!first && voiceStart && frame == decoder.getFrameCount() && !decoder.seekToFrame(0))
					break;
			}
		}
		_system->delayMillis(5);
	}
	decoder.stop();
	if (speech)
		_audio.stopSpeech();
	_subtitle.clear();
#endif
}

} // End of namespace Runaway3
} // End of namespace Hollywood
