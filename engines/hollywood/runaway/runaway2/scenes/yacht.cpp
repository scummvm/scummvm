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

// The two conversations cut between the movie and an animated room. Keep
// the movie open so that playback can continue from the same shot.
void RunawayEngine::Cutscene::yachtDialogue(uint line, uint pause) {
	waitLine();
	if (!playing())
		return;
	const bool interview = _scene == kInterview;
	if (!interview)
		ambient(22, 76);
	const uint32 start = _system->getMillis();
	uint last = 0;
	startLine(line, 30);
	while (playing()) {
		const uint elapsed = _system->getMillis() - start;
		const uint tick = elapsed / 60;
		if (_vm._speechIndex < 0 && !pause)
			break;
		if (tick >= last) {
			last = tick + 1;
			_screen.copyRectToSurface(_vm._background, 0, kRunawayViewportTop, _vm._background.getBounds());
			const uint mouth = _vm._speechIndex < 0 ? 0 : _audio.mouth(_system->getMillis() - _vm._speechStart);
			if (interview) {
				_vm.drawGraphic(4, 113 + mouth);
				_vm.drawGraphic(6, tick % 81);
			} else {
				_vm.drawGraphic(14, tick % 26);
				if (line >= 41 && line <= 45) {
					_vm.drawGraphic(16, 100 * (line - 41) + tick % 97);
					_vm.drawGraphic(line == 43 ? 6 : line == 44 ? 18 : 4, tick % 149);
				} else {
					_vm.drawGraphic(12, tick % 31);
					_vm.drawGraphic(18, tick % 149);
				}
				_vm.drawGraphic(8, MIN(tick, 8U));
				if (mouth)
					_vm.drawGraphic(8, 8 + mouth);
			}
			show();
		}
		if (_vm._speechIndex < 0)
			pause -= MIN(pause, 10U);
		_system->delayMillis(10);
	}
	if (!interview)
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
		if (!openMovie("D58.001") || !play(1, 401, cues, ARRAYSIZE(cues)))
			return false;
		break;
	}
	case 56:
		return openMovie("D56.001") && play(800, 2400);
	case 33: {
		static const Face faces[] = {
			{Common::Rect(360, 213, 575, 370), Common::Rect(424, 168, 570, 212), 30},
			{Common::Rect(549, 274, 694, 404), Common::Rect(533, 234, 628, 273), 49}
		};
		_poses = faces;
		music(8, 102);
		if (!openMovie("D33.002") || !play(30, 313) || !openFaces("D33.000") || !openMovie("D33.001"))
			return false;
		music(9, 128);
		yachtDialogue(9001);
		if (!closeUp(215, 7001, 1))
			return false;
		yachtDialogue(9002);
		if (!closeUp(215, 7002, 1) || !play(81, 161) || !closeUp(162, 9003, 0))
			return false;
		startLine(9004, 30);
		if (!play(163, 214) || !closeUp(215, 7004, 1) ||
				!closeUp(162, 9005, 0) || !closeUp(215, 7005, 1))
			return false;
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
		if (!openMovie("D57.001") || !play(1, 1604, cues, ARRAYSIZE(cues)))
			return false;
		break;
	}
	case 4161: {
		static const Cue first[] = {{40, 0, 30}};
		static const Cue last[] = {{2045, 2, 30}};
		if (!openMovie("D20.001") || !play(1, 2022))
			return false;
		ambient(22, 76);
		_audio.playAt(160, 512, 10, 500, 255);
		if (!openMovie("D67.001") || !play(1, 148, first, ARRAYSIZE(first)))
			return false;
		yachtDialogue(1);
		if (!openMovie("D20.001") || !play(2022, 2163, last, ARRAYSIZE(last)))
			return false;
		break;
	}
	case 4162: case 4163: {
		static const Cue cues[] = {{900, 11, 30}};
		if (!openMovie("D60.003") || !play(1, 890))
			return false;
		yachtDialogue(number == 4162 ? 10 : 20);
		if (!play(891, 1188, cues, number == 4162 ? 1 : 0))
			return false;
		break;
	}
	case 4164: {
		static const Cue cues[] = {{959, 31, 30}, {1042, 32, 30}};
		if (!openMovie("D60.004") || !play(1, 899))
			return false;
		yachtDialogue(30);
		if (!play(900, 1328, cues, ARRAYSIZE(cues)))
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
			if (!play(1, 573, first, ARRAYSIZE(first)))
				return false;
			for (uint line = 41; line <= 45; ++line)
				yachtDialogue(line, line % 2 ? 500 : 1000);
			if (!play(574, 1833, last, ARRAYSIZE(last)))
				return false;
		} else {
			if (!play(1, 1632))
				return false;
			yachtDialogue(60);
			if (!play(1633, 1833))
				return false;
		}
		break;
	}
	case 4167: {
		static const Cue cues[] = {{1284, 70, 30}, {1339, 71, 30}, {1540, 72, 30}, {1635, 73, 30}, {1686, 74, 30}};
		if (!openMovie("D60.005") || !play(1, 1726, cues, ARRAYSIZE(cues)))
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
