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

#include "hollywood/runaway/runaway2/cutscene.h"

#include "common/system.h"
#include "hollywood/runaway/runaway1/presentation.h"

namespace Hollywood {
namespace Runaway2 {

bool RunawayEngine::playYachtMovie(uint number) {
#ifdef USE_BINK
	_audio.stopRoomSound();
	bool result;
	{
		Cutscene scene(*this);
		result = scene.yachtMovie(number) || scene.skipped();
	}
	_audio.roomSound();
	return result;
#else
	return false;
#endif
}

#ifdef USE_BINK

// The interview cuts back to the movie only after the foreground animation
// finishes its loop and plays the seven frames leading into the close-up.
void RunawayEngine::Cutscene::interviewDialogue(uint line) {
	const bool first = line == 9001;
	uint pose = first ? 0 : 113;
	uint foreground = first ? 0 : 87;
	bool reverse = !first;
	bool started = false, blink = false;
	const uint32 start = _system->getMillis();
	uint next = 0;
	while (playing()) {
		const uint elapsed = _system->getMillis() - start;
		if (elapsed < next) {
			_system->delayMillis(5);
			continue;
		}
		next += 80;
		if (pose == 113 && !started) {
			if (first)
				music(9, 89);
			startLine(line, 30);
			started = true;
		}
		const uint mouth = _vm._speechIndex < 0 ? 0 : _audio.mouth(_system->getMillis() - _vm._speechStart);
		_screen.copyRectToSurface(_vm._background, 0, kRunawayViewportTop, _vm._background.getBounds());
		_vm.drawGraphic(4, pose + mouth);
		blink = started && !blink && !_vm.randomVariant(15);
		if (blink)
			_vm.drawGraphic(4, 122);
		_vm.drawGraphic(6, foreground);
		if (first && elapsed < 500)
			dimRunawayViewport(_screen, elapsed, 500);
		show();

		if (pose < 113)
			++pose;
		if (reverse) {
			if (foreground == 81) {
				foreground = 0;
				reverse = false;
			} else {
				--foreground;
			}
		} else if (foreground == 80 && (!started || _vm._speechIndex >= 0)) {
			foreground = 0;
		} else if (foreground == 87) {
			break;
		} else {
			++foreground;
		}
	}
}

// The animated inserts share the same instruments and speaking pose. Keep
// their clocks running through the pauses in the five-line dive report.
void RunawayEngine::Cutscene::diveDialogue(uint line) {
	waitLine();
	if (!playing())
		return;
	ambient(22, 76);
	const bool report = line == 41;
	const uint32 start = _system->getMillis();
	uint next = 0, nextLine = 9 * 80;
	uint display = report ? 4 : 18;
	bool blink = false;
	while (playing()) {
		const uint elapsed = _system->getMillis() - start;
		if (elapsed < next) {
			_system->delayMillis(5);
			continue;
		}
		next = elapsed + 40 - elapsed % 40;
		const uint tick = elapsed / 80;
		if (nextLine && elapsed >= nextLine) {
			if (report && line > 45)
				break;
			if (line == 44 || line == 45)
				display = line == 44 ? 18 : 4;
			startLine(line, 30);
			nextLine = 0;
		} else if (!nextLine && _vm._speechIndex < 0) {
			if (!report)
				break;
			if (line == 42)
				display = 6;
			nextLine = elapsed + (line % 2 ? 500 : 1000);
			++line;
		}

		_screen.copyRectToSurface(_vm._background, 0, kRunawayViewportTop, _vm._background.getBounds());
		for (uint i = 0; i < 10; ++i) {
			if (_vm.randomVariant(20))
				_vm.drawGraphic(20, i);
		}
		_vm.drawGraphic(14, tick % 26);
		if (report)
			_vm.drawGraphic(16, MIN(tick, _vm._graphics[16].frameCount() - 1));
		else
			_vm.drawGraphic(12, line == 1 || line == 60 ? 0 : tick % 31);
		_vm.drawGraphic(display, elapsed / 40 % 149);
		const uint mouth = _vm._speechIndex < 0 ? 0 : _audio.mouth(_system->getMillis() - _vm._speechStart);
		_vm.drawGraphic(8, MIN(tick, 8U) + mouth);
		if (tick >= 9 && elapsed % 80 < 40)
			blink = !blink && !_vm.randomVariant(20);
		if (blink)
			_vm.drawGraphic(8, 71);
		show();
	}
	ambient(19, 102);
}

bool RunawayEngine::Cutscene::yachtMovie(uint number) {
	_scene = _vm._room->id;
	_musicBank = "RESOURCE.M05";
	_effectsBank = "RESOURCE.S05";
	if (number >= 4161 && number <= 4167) {
		static const byte tracks[] = {13, 15, 16, 17, 18, 18, 14};
		music(tracks[number - 4161], 128);
		ambient(19, 102);
	}
	switch (number) {
	case 58: {
		static const Cue cues[] = {{201, 0, 12}, {326, 1, 12}};
		ambient(20, 76);
		if (!_vm.playTitle(_vm._graphics[32], false)) {
			_skipped = true;
			return false;
		}
		music(5, 128);
		if (!openMovie("D58.001") || !play(1, 401, cues, ARRAYSIZE(cues), {24, 0, 0}))
			return false;
		break;
	}
	case 56:
		return openMovie("D56.001") && play(800, 2400, nullptr, 0, {24, 0, 0});
	case 33: {
		static const Face faces[] = {
			{Common::Rect(360, 213, 575, 370), Common::Rect(424, 168, 570, 212), 30},
			{Common::Rect(549, 274, 694, 404), Common::Rect(533, 234, 628, 273), 49}
		};
		_poses = faces;
		music(8, 102);
		if (!openMovie("D33.002") || !play(30, 313, nullptr, 0, {48, 0, 0}) || !openFaces("D33.000") || !openMovie("D33.001"))
			return false;
		interviewDialogue(9001);
		if (!closeUp(215, 7001, 1))
			return false;
		interviewDialogue(9002);
		if (!closeUp(215, 7002, 1) || !play(81, 161) || !closeUp(162, 9003, 0))
			return false;
		startLine(9004, 30);
		if (!play(163, 214) || !closeUp(215, 7004, 1) ||
				!closeUp(162, 9005, 0) || !closeUp(215, 7005, 1))
			return false;
		wait(1000);
		fade(500, false);
		break;
	}
	case 21: {
		static const Face faces[] = {
			{Common::Rect(463, 263, 711, 533), Common::Rect(534, 206, 717, 263), 50}
		};
		static const Cue cues[] = {
			{398, 7002, 50}, {721, 9500, 30}, {906, 9501, 30}, {906, 9502, 30},
			{906, 9503, 30}, {906, 9504, 30}, {906, 9505, 30}
		};
		_poses = faces;
		music(10, 128);
		ambient(24, 102);
		if (!openMovie("D21.002") || !play(1, 314) || !openFaces("D21.000", 64) || !openMovie("D21.001"))
			return false;
		startLine(7000, 50);
		if (!play(1, 299) || !closeUp(300, 7001, 0) || !play(365, 1264, cues, ARRAYSIZE(cues)))
			return false;
		break;
	}
	case 63: {
		static const Face faces[] = {
			{Common::Rect(215, 262, 787, 600), Common::Rect(), 48},
			{Common::Rect(246, 250, 778, 600), Common::Rect(), 48}
		};
		static const Cue cues[] = {
			{16, 2105, 12}, {61, 2106, 12}, {261, 2107, 12}, {451, 2108, 12}, {581, 2109, 12}
		};
		_poses = faces;
		return openFaces("D63.000") && openMovie("D63.001") && play(1, 11) && closeUp(11, 2104, 0) &&
			play(12, 682, cues, ARRAYSIZE(cues)) && closeUp(682, 2110, 1);
	}
	case 59:
		return openMovie("D59.001") && play(1, 106);
	case 57: {
		_scene = kTank;
		static const Cue cues[] = {
			{7, 5300, 48}, {79, 5301, 12}, {151, 5302, 12}, {439, 5401, 48},
			{487, 5400, 12}, {840, 5500, 12}, {1301, 5600, 30}
		};
		if (!openMovie("D57.001") || !play(1, 401, cues, 3, {0, 247, 294}) ||
				!play(402, 802, cues + 3, 2, {12, 583, 630}) ||
				!play(803, 1203, cues + 5, 1, {12, 934, 981}))
			return false;
		ambient(20, 76);
		if (!play(1204, 1604, cues + 6, 1, {24, 0, 0}))
			return false;
		break;
	}
	case 4161: {
		static const Cue first[] = {{40, 0, 30}};
		static const Cue last[] = {{2045, 2, 30}};
		if (!openMovie("D20.001") || !play(1, 2022, nullptr, 0, {12, 0, 0}))
			return false;
		ambient(22, 76);
		_audio.playAt(160, 512, 10, 500, 255);
		if (!openMovie("D67.001") || !play(1, 148, first, ARRAYSIZE(first)))
			return false;
		diveDialogue(1);
		if (!openMovie("D20.001") || !play(2022, 2163, last, ARRAYSIZE(last), {0, 2100, 0}))
			return false;
		break;
	}
	case 4162: case 4163: {
		static const Cue cues[] = {{900, 11, 30}};
		if (!openMovie("D60.003") || !play(1, 890, nullptr, 0, {12, 0, 0}))
			return false;
		diveDialogue(number == 4162 ? 10 : 20);
		if (number == 4162) {
			if (!play(891, 1188, cues, ARRAYSIZE(cues), {0, 1100, 0}))
				return false;
		} else if (!play(891, 1188)) {
			return false;
		}
		break;
	}
	case 4164: {
		static const Cue cues[] = {{959, 31, 30}, {1042, 32, 30}};
		if (!openMovie("D60.004") || !play(1, 899, nullptr, 0, {12, 0, 0}))
			return false;
		diveDialogue(30);
		if (!play(900, 1328, cues, ARRAYSIZE(cues), {0, 1250, 0}))
			return false;
		break;
	}
	case 4165: case 4166: {
		static const Cue first[] = {{70, 40, 30}};
		static const Cue last[] = {
			{575, 46, 30}, {675, 47, 30}, {1100, 48, 30}, {1280, 49, 30}, {1475, 50, 30}, {1570, 51, 30}
		};
		if (!openMovie("D60.002"))
			return false;
		if (number == 4165) {
			if (!play(1, 573, first, ARRAYSIZE(first), {12, 0, 0}))
				return false;
			diveDialogue(41);
			if (!play(574, 1833, last, ARRAYSIZE(last), {0, 1750, 0}))
				return false;
		} else {
			if (!play(1, 1632, nullptr, 0, {12, 0, 0}))
				return false;
			diveDialogue(60);
			if (!play(1633, 1833, nullptr, 0, {0, 1750, 0}))
				return false;
		}
		break;
	}
	case 4167: {
		static const Cue cues[] = {{1284, 70, 30}, {1339, 71, 30}, {1540, 72, 30}, {1635, 73, 30}, {1686, 74, 30}};
		if (!openMovie("D60.005") || !play(1, 1726, cues, ARRAYSIZE(cues), {12, 0, 0}))
			return false;
		break;
	}
	default: return false;
	}
	waitLine();
	return !_skipped;
}

#endif

} // End of namespace Runaway2
} // End of namespace Hollywood
