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

#ifdef USE_BINK

namespace Hollywood {
namespace Runaway2 {

bool RunawayEngine::Cutscene::pirateMovie(uint number) {
	_scene = 5010;
	_musicBank = "RESOURCE.M06";
	_effectsBank = "RESOURCE.S06";
	switch (number) {
	case 27: {
		static const Cue cues[] = {
			{859, 0, 32}, {982, 1, 32}, {1022, 2, 12}, {1094, 3, 32},
			{1170, 8, 32}, {1372, 9, 32}, {1408, 10, 32}, {1469, 11, 51}
		};
		_vm._audio.stopRoomSound();
		if (!_vm.playTitle(_vm._graphics[27], false)) {
			_skipped = true;
			return false;
		}
		if (!openMovie("E27.001") || !play(1, 1517, cues, ARRAYSIZE(cues)))
			return false;
		waitLine();
		break;
	}
	case 61:
		return openMovie("E61.001") && play(1, 87);
	case 70:
		return openMovie("E70.001") && play(1, 181);
	default:
		return false;
	}
	return !_skipped;
}

bool RunawayEngine::Cutscene::pirateFinale(uint entry) {
	_musicBank = "RESOURCE.M06";
	_effectsBank = "RESOURCE.S06";
	_scene = 5010;
	static const Face brian = {Common::Rect(387, 187, 795, 600), Common::Rect(), 12};
	static const Face face[] = {brian, brian};
	_poses = face;
	if (!openFaces("E66.000", 68) || !openMovie("E66.001"))
		return false;
	if (entry == 5100 && !attack())
		return false;
	if (entry != 5080 && !dream())
		return false;
	_scene = 5080;
	return laboratory();
}

bool RunawayEngine::Cutscene::attack() {
	if (!openScene("RESOURCE.E10", 18) || !loadBackground(0))
		return false;
	for (uint i = 4; i <= 16; i += 2)
		if (!loadLayer(i))
			return false;

	// The alarm continues from the globe into the cabin, with two more
	// pirates calling out from opposite sides while Brian reacts.
	_vm.startBackgroundDialogue(50118110, 44, 3);
	uint door = _vm.flag(kDoorOpen) ? 18 : 0;
	uint pirate = 145;
	uint globe = 0;
	auto draw = [&](uint chunk, uint frame) {
		_vm.updateBackgroundDialogue();
		background();
		layer(16, !_vm.flag(kDrawersOpen));
		if (pirate == 145 || pirate < 41) layer(14, pirate);
		layer(4, door);
		if (pirate != 145 && pirate >= 41) layer(14, pirate);
		layer(chunk, frame);
		layer(6, globe);
		show();
	};
	auto animate = [&](uint chunk, uint first, uint last) {
		for (uint i = first; i <= last && playing(); ++i) {
			if (chunk == 8) {
				if (i == 110) startLine(1816);
				if (i == 111 || i == 117 || i == 120 || i == 125)
					_audio.playAt(106 + _vm.randomVariant(3), 550, 100, 101, 255);
				if (i == 145) startLine(1820);
				if (i == 198)
					_audio.playAt(105, 550, 100, 101, 255);
				if (i >= 159 && i <= 256) {
					pirate = MIN<uint>(82, i - 159);
					door = MAX(door, MIN<uint>(18, i - 159));
					if (pirate == 3 || pirate == 14 || pirate == 27 || pirate == 38 || pirate == 50)
						_audio.playFootstep(5, 512, 0);
					if (pirate == 56)
						_audio.playAt(101, 512, 10, 20, 255);
					if (pirate == 75 || pirate == 80)
						_audio.playFootstep(10, 512, 0);
				}
			}
			draw(chunk, i);
			globe = MIN<uint>(36, globe + 1);
			wait(60);
		}
	};
	auto speak = [&](uint frame, uint line) {
		startLine(line);
		while (playing() && _vm._speechIndex >= 0) {
			draw(8, frame + _audio.mouth(_system->getMillis() - _vm._speechStart));
			wait(50);
		}
	};
	_audio.playAt(109, 600, 10, 200, 179);
	animate(10, 0, 60);
	animate(8, 0, 14);
	speak(14, 1814);
	animate(8, 25, 75);
	speak(75, 1815);
	effect(102);
	animate(8, 86, 140);
	_vm.stopBackgroundDialogue();
	waitLine();
	static const Cue shout[] = {{1, 1817, 51}};
	if (!play(1, 51, shout, ARRAYSIZE(shout)))
		return false;
	waitLine();
	animate(8, 141, 256);
	waitLine();
	say(1822, 51);
	say(1823, 51);
	music(4, 128);
	startLine(1824);
	animate(8, 257, 265);
	waitLine();
	startLine(1825, 51);
	animate(8, 266, 293);
	waitLine();
	speak(293, 1826);
	startLine(1830);
	for (pirate = 93; pirate < 145 && playing(); ++pirate) {
		if (pirate == 135 || pirate == 143)
			_audio.playAt(pirate == 135 ? 103 : 104, 512, 10, 20, 255);
		draw(8, 293);
		wait(60);
	}
	animate(12, 0, 126);
	waitLine();
	return play(53, 261);
}

bool RunawayEngine::Cutscene::dream() {
	if (!openScene("RESOURCE.E11", 14) || !loadBackground(0, 1584))
		return false;
	if (!loadLayer(1, RoomGraphic::kMask))
		return false;
	for (uint i = 2; i <= 7; ++i)
		if (!loadLayer(i, i < 4 ? RoomGraphic::kPatch : RoomGraphic::kPackedAnimation))
			return false;
	if (!loadLayer(8) || !loadLayer(10) || !loadLayer(12))
		return false;
	music(5, 102);
	uint tick = 0;
	auto draw = [&](uint line, byte color, uint first, uint last) {
		startLine(line, color);
		for (uint i = first; playing() && (i <= last || _vm._speechIndex >= 0); ++i) {
			background(560);
			layer(6, 0, -560);
			layer(5, 1, -560);
			layer(12, MIN<uint>(28, i), -560);
			layer(4, 0, -560);
			layer(8, MIN<uint>(57, tick), -560);
			layer(7, 0, -560);
			layer(10, MIN<uint>(57, tick), -560);
			layer(3, 0, -560);
			show();
			++tick;
			wait(60);
		}
	};
	draw(1831, 47, 0, 27);
	draw(1833, 51, 28, 28);
	draw(1834, 51, 29, 49);
	if (!closeUp(262, 1832, 0))
		return false;
	say(1835, 47);
	say(1840, 47);
	if (!closeUp(262, 1841, 0) || !play(328, 363))
		return false;
	say(1842, 47);
	say(1843, 47);
	say(1844, 47);
	say(1846, 47);
	return !_skipped;
}

bool RunawayEngine::Cutscene::laboratory() {
	static const Cue wake[] = {{363, 0, 47}};
	if (!play(363, 434, wake, ARRAYSIZE(wake)))
		return false;
	waitLine();
	say(1, 30);
	if (!play(434, 470) || !closeUp(470, 2, 1))
		return false;
	say(3, 47);
	black();
	if (!openScene("RESOURCE.E08", 33) || !loadBackground(0, 1884))
		return false;
	for (uint i = 4; i <= 8; ++i)
		if (!loadLayer(i, i < 7 ? RoomGraphic::kPatch : RoomGraphic::kPackedAnimation))
			return false;
	for (uint i = 9; i <= 29; i += 2)
		if (!loadLayer(i))
			return false;
	int camera = 860;
	uint tick = 0;
	auto draw = [&](uint line, byte color, uint frames) {
		startLine(line, color);
		for (uint i = 0; playing() && (i < frames || _vm._speechIndex >= 0); ++i, ++tick) {
			if (line == 32)
				camera = MAX(0, camera - 30);
			if (line == 43 && (i == 6 || i == 12 || i == 22 || i == 30 || i == 38))
				_audio.playAt(174 + _vm.randomVariant(2), 512, 100, 469, 255);
			background(camera);
			layer(13, tick % 48, -camera);
			layer(15, tick % 96, -camera);
			layer(7, 0, -camera);
			layer(19, 1, -camera);
			layer(9, 6, -camera);
			layer(11, 6, -camera);
			const byte mouth = _vm._speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _vm._speechStart) : 0;
			if (line < 43) {
				layer(21, MIN<uint>(43, tick), -camera);
				layer(23, MIN<uint>(35, tick), -camera);
				if (line >= 30) layer(25, 28, -camera);
			} else {
				layer(27, MIN<uint>(40, tick) + (color == 12 ? mouth : 0), -camera);
			}
			if (line >= 32)
				layer(29, (line < 43 ? MIN<uint>(71, tick) : 71) + (color == 29 ? mouth : 0), -camera);
			layer(17, 1, -camera);
			layer(6, 0, -2 * camera);
			_layers[4].draw(_screen, Common::Point(900 - 2 * camera, kRunawayViewportTop + 100), 0);
			layer(5, 0, -camera - camera / 4);
			show();
			wait(60);
		}
	};
	draw(10, 12, 14);
	draw(11, 30, 0);
	draw(12, 12, 0);
	draw(13, 47, 0);
	draw(14, 12, 0);
	draw(20, 12, 0);
	draw(21, 47, 0);
	draw(22, 12, 0);
	draw(23, 47, 0);
	draw(30, 12, 0);
	draw(31, 30, 0);
	tick = 0;
	draw(32, 29, 30);
	draw(40, 12, 0);
	draw(41, 29, 0);
	wait(2000);
	draw(42, 29, 0);
	tick = 0;
	draw(43, 29, 40);
	draw(44, 12, 0);
	draw(45, 29, 0);
	draw(46, 12, 0);
	draw(47, 29, 0);
	static const Face face[] = {
		{Common::Rect(280, 222, 783, 587), Common::Rect(321, 69, 850, 219), 29}
	};
	_poses = face;
	if (!openFaces("E60.000") || !openMovie("E60.001") || !closeUp(1, 50, 0))
		return false;
	music(9, 128);
	wait(1000);
	if (!closeUp(1, 51, 0))
		return false;
	ambient(19, 128);
	return play(2, 1687);
}

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif // USE_BINK
