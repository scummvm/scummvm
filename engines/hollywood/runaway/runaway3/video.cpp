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

void RunawayEngine::playMovie(const char *file, uint first, uint32 speech) {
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
	uint32 voiceStart = 0;
	bool holding = false;
	while (running() && !decoder.endOfVideo()) {
		if (poll(false))
			break;
		if (holding && _system->getMillis() - voiceStart >= _audio.lineDuration()) {
			decoder.pauseVideo(false);
			holding = false;
			_subtitle.clear();
		}
		if (!holding && decoder.needsUpdate()) {
			const Graphics::Surface *image = decoder.decodeNextFrame();
			const uint frame = decoder.getCurFrame() + 1;
			if (image) {
				_screen.blitFrom(*image);
				if (!first) {
					movieCue(file, frame);
				} else if (frame == first) {
					const int index = _audio.findLine(speech);
					if (index >= 0)
						_audio.playLine(index, _subtitle);
					voiceStart = _system->getMillis();
				} else if (frame == first + 48) {
					// Hold the close-up until Brian finishes his description.
					decoder.pauseVideo(true);
					holding = true;
				}
				drawSubtitle();
				present(_screen);
				if (first && frame >= first + 97)
					break;
			}
		}
		_system->delayMillis(5);
	}
	decoder.stop();
	if (first)
		_audio.stopSpeech();
	_subtitle.clear();
#endif
}

} // End of namespace Runaway3
} // End of namespace Hollywood
