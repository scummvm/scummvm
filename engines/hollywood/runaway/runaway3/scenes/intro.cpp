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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

bool RunawayEngine::playOpeningCredits() {
	ChunkArchive titles;
	if (!titles.open(Common::Path("RESOURCE.002"), 14, true)) {
		fail("Cannot open the Runaway 3 production credits");
		return false;
	}
	_screen.clear(0);
	present(_screen);
	if (!waitMovie(3000))
		return false;

	// Each production card fades in and out over two lines of the phone call.
	Runaway2::RoomGraphic card;
	for (uint line = 0; line < 5; ++line) {
		if (line == 0 || line == 3) {
			if (!card.load(titles, line == 0 ? 12 : 13, Runaway2::RoomGraphic::kWideAnimation)) {
				fail("Cannot load a Runaway 3 production credit");
				return false;
			}
		}
		const int index = _audio.findLine(lineId(50, line));
		if (index < 0 || !_audio.playLine(index, _subtitle)) {
			fail("Cannot load the Runaway 3 opening dialogue");
			return false;
		}
		_speechStart = _system->getMillis();
		_npc = line != 0 && line != 2;
		_screen.clear(0);
		if (line == 2) {
			drawSubtitle();
			present(_screen);
		} else {
			card.draw(_screen, Common::Point());
			// The original changes the opacity by two every 10 ms.
			if (!fadeMovie(1280, line == 0 || line == 3))
				return false;
		}
		// The last sentence continues over the first hundred frames of A20.
		if (line == 4) {
			_speaking = true;
			break;
		}
		const uint elapsed = _system->getMillis() - _speechStart;
		const uint duration = MAX<uint>(line == 3 ? 3280 : 0, _audio.lineDuration());
		if (elapsed < duration && !waitMovie(duration - elapsed))
			return false;
		_subtitle.clear();
		if (line == 0 || line == 2) {
			_screen.clear(0);
			if (line == 0)
				card.draw(_screen, Common::Point());
			present(_screen);
			if (!waitMovie(line == 0 ? 1000 : 2000))
				return false;
		}
	}
	return true;
}

void RunawayEngine::openingCue(uint frame) {
	// Both cemetery loops keep their positions across the cuts in A20.
	static const uint fades[] = {1, 511, 730, 960, 1607, 1900, 2241};
	for (uint i = 0; i < ARRAYSIZE(fades); ++i) {
		if (frame < fades[i] || frame > fades[i] + 24)
			continue;
		const uint elapsed = frame - fades[i];
		for (SoundChannel &channel : _ambience)
			channel.setVolume(kCemeteryVolume * (i % 2 ? 24 - elapsed : elapsed) / 24);
		break;
	}

	if (frame == 100)
		_speaking = _npc = false;
	if (frame >= 50 && _audio.speaking()) {
		// The voice fades over the remainder of the localized recording.
		const uint duration = _audio.lineDuration();
		const uint remaining = duration - MIN<uint>(duration, _system->getMillis() - _speechStart);
		const uint elapsed = (frame - 50) * 1000 / 24;
		if (remaining + elapsed)
			_audio.setSpeechVolume(255 * remaining / (remaining + elapsed));
	}
}

bool RunawayEngine::showChapterTitle(uint chapter) {
	// The chapter number and its localized title fade in separately.
	ChunkArchive titles;
	Runaway2::RoomGraphic part;
	if (!titles.open(Common::Path("RESOURCE.002"), 14, true)) {
		fail("Cannot open the Runaway 3 chapter titles");
		return false;
	}
	_screen.clear(0);
	for (uint i = 0; i < 2; ++i) {
		if (!part.load(titles, (chapter - 1) * 2 + i, Runaway2::RoomGraphic::kWideAnimation)) {
			fail("Cannot load a Runaway 3 chapter title");
			return false;
		}
		const uint32 start = _system->getMillis();
		for (uint frame = 0; frame < part.frameCount(); ++frame) {
			part.draw(_screen, Common::Point(), frame);
			present(_screen);
			const uint elapsed = _system->getMillis() - start;
			const uint end = (frame + 1) * kFrameTime;
			if (elapsed < end && !waitMovie(end - elapsed))
				return false;
		}
	}
	return true;
}

void RunawayEngine::startDemo() {
	playMovie("DATAVZ01.000");
	playMovie("DATAVZ02.000");
	_state.items.push_back(kFunnel);
	enter(kCorridor, Common::Point(324, 520), 3);
	playMovie("DATAVZ03.000");
	animate(6, 0, 13, 7);
	say(0, 70);
	walkTo(798, 496, 1);
	say(0, 71);
	walkTo(798, 496, 4);
	say(0, 72);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
