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
	uint32 nextFrame = _system->getMillis();
	auto draw = [&](uint chunk, uint frame) {
		_vm.updateBackgroundDialogue();
		background();
		layer(16, !_vm.flag(kDrawersOpen));
		if (pirate == 145 || pirate < 41) layer(14, pirate);
		layer(4, door);
		if (pirate != 145 && pirate >= 41) layer(14, pirate);
		layer(chunk, frame);
		layer(6, globe);
		showFrame(nextFrame, 40);
		globe = MIN<uint>(36, globe + 1);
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
				if (i >= 159 && i <= 241) {
					pirate = i - 159;
					door = MAX(door, MIN<uint>(18, pirate + 1));
					if (pirate == 3 || pirate == 14 || pirate == 27 || pirate == 38 || pirate == 50)
						_audio.playFootstep(5, 512, 0);
					if (pirate == 56)
						_audio.playAt(101, 512, 10, 20, 255);
					if (pirate == 75 || pirate == 80)
						_audio.playFootstep(10, 512, 0);
				}
			}
			draw(chunk, i);
		}
	};
	auto speak = [&](uint frame, uint line) {
		if (!playing())
			return;
		startLine(line);
		while (playing() && _vm._speechIndex >= 0)
			draw(8, frame + _audio.mouth(_system->getMillis() - _vm._speechStart));
	};
	// The pirate starts talking as soon as he reaches the globe. Brian's
	// reaction keeps running independently, then holds for the rest of the line.
	auto pirateLine = [&](uint line, uint &brian, uint last) {
		if (!playing())
			return;
		startLine(line, 51);
		while (playing() && (_vm._speechIndex >= 0 || brian < last)) {
			pirate = 82;
			if (_vm._speechIndex >= 0)
				pirate += _audio.mouth(_system->getMillis() - _vm._speechStart);
			draw(8, brian);
			brian = MIN(brian + 1, last);
		}
		pirate = 82;
	};
	_audio.playAt(109, 600, 10, 200, 179);
	animate(10, 0, 60);
	animate(8, 0, 14);
	speak(14, 1814);
	animate(8, 25, 75);
	speak(75, 1815);
	if (!_skipped)
		effect(102);
	animate(8, 86, 140);
	_vm.stopBackgroundDialogue();
	static const Cue shout[] = {{1, 1817, 51}};
	if (!play(1, 51, shout, ARRAYSIZE(shout)))
		return false;
	waitLine();
	nextFrame = _system->getMillis();
	animate(8, 141, 241);
	waitLine();
	uint brian = 242;
	pirateLine(1822, brian, 256);
	pirateLine(1823, brian, 256);
	if (_skipped)
		return false;
	music(4, 128);
	startLine(1824);
	animate(8, 257, 265);
	waitLine();
	brian = 266;
	pirateLine(1825, brian, 293);
	speak(293, 1826);
	if (_skipped)
		return false;
	startLine(1830);
	for (pirate = 93; pirate < 145 && playing(); ++pirate) {
		if (pirate == 135 || pirate == 143)
			_audio.playAt(pirate == 135 ? 103 : 104, 512, 10, 20, 255);
		draw(8, 293);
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
	const int camera = 560;
	uint tick = 0;
	uint32 nextFrame = _system->getMillis();
	auto draw = [&](uint line, byte color, uint first, uint last) {
		if (!playing())
			return;
		startLine(line, color);
		for (uint i = first; playing() && (i <= last || _vm._speechIndex >= 0); ++i, ++tick) {
			uint frame = MIN(last, i);
			if (line == 1833 && _vm._speechIndex >= 0)
				frame += _audio.mouth(_system->getMillis() - _vm._speechStart);
			background(camera);
			layer(6, 0, -camera);
			layer(5, _vm.flag(kDrawersOpen), -camera);
			layer(12, frame, -camera);
			layer(4, 0, -camera);
			// The two actors share a clock, but only the first reverses at frame 57.
			const uint phase = tick % 114;
			layer(8, phase <= 57 ? phase : 114 - phase, -camera);
			layer(7, 0, -camera);
			layer(10, MIN<uint>(57, tick), -camera);
			layer(1, 0, -camera);
			layer(2, 0, -camera - camera / 2);
			layer(3, 0, -camera + (340 - camera) / 2);
			showFrame(nextFrame, 80);
		}
	};
	draw(1831, 47, 0, 28);
	draw(1833, 51, 28, 28);
	draw(1834, 51, 38, 49);
	if (!closeUp(262, 1832, 0))
		return false;
	say(1835, 47);
	say(1840, 47);
	if (!closeUp(262, 1841, 0) || !play(328, 363))
		return false;
	say(1842, 47);
	say(1843, 47);
	say(1844, 47);
	if (_skipped)
		return false;
	startLine(1846, 47);
	return true;
}

bool RunawayEngine::Cutscene::laboratory() {
	// The last voice from the dream carries over the cut back to the lab.
	if (!play(363, 434))
		return false;
	waitLine();
	say(0, 47);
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
	// Bank 21 contains Brian's two seated poses and the turns between them.
	// Bank 27 takes over when he crosses the room. Keep the other actors and
	// the equipment moving while a voice finishes or the camera pans.
	static const struct {
		byte line, color, first, last;
	} shots[] = {
		{0, 0, 0, 14}, {10, 12, 14, 14}, {11, 30, 25, 32}, {12, 12, 32, 32},
		{13, 47, 32, 25}, {14, 12, 14, 14}, {20, 12, 14, 14}, {21, 47, 14, 14},
		{22, 12, 14, 14}, {23, 47, 14, 14}, {0, 0, 25, 32}, {30, 12, 32, 32},
		{31, 30, 32, 32}, {32, 29, 43, 48}, {40, 12, 48, 48}, {41, 29, 48, 48},
		{0, 0, 48, 48}, {42, 29, 48, 48}, {43, 29, 0, 40}, {44, 12, 40, 40},
		{45, 29, 40, 40}, {46, 12, 40, 40}, {47, 29, 40, 40}
	};
	int camera = 860;
	uint time = 0, nextActor = 80, turn = 0, soldier = 0;
	uint32 nextFrame = _system->getMillis();
	for (const auto &shot : shots) {
		if (!playing())
			return false;
		if (shot.line)
			startLine(shot.line, shot.color);
		const bool walking = shot.line >= 43;
		const bool pan = shot.line == 32;
		const uint pause = !shot.line && shot.first == 48 ? 2000 : 0;
		const uint start = time;
		uint pose = pan ? 32 : shot.first;
		bool blink = false;
		while (playing()) {
			const uint elapsed = time - start;
			if (pan && elapsed >= 500 && !turn) {
				turn = time;
				pose = shot.first;
			}
			if (pan && elapsed >= 1000)
				camera = MAX(0, 860 - 30 * (int)((elapsed - 1000) / 10));

			if (time >= nextActor) {
				nextActor += 80;
				if (shot.line || shot.first) {
					if (soldier == 31 && !turn)
						soldier = 0;
					else if (soldier < 71)
						++soldier;
				}
				if (pose != shot.last && (!pan || turn)) {
					if (walking && (pose == 6 || pose == 12 || pose == 22 || pose == 30 || pose == 38))
						_audio.playAt(174 + _vm.randomVariant(2), 512, 100, 469, 255);
					pose = pose < shot.last ? pose + 1 : pose - 1;
				}
				blink = !blink && shot.color != 12 && (pose == 14 || pose == 32 || (walking && pose == 40)) &&
						!_vm.randomVariant(20);
			}

			const byte mouth = _vm._speechIndex < 0 ? 0 : _audio.mouth(_system->getMillis() - _vm._speechStart);
			uint brian = shot.line == 13 && pose == 25 ? 14 : pose;
			if (shot.color == 12 && brian != 48)
				brian += mouth;
			const uint bank = walking ? 27 : 21;
			background(camera);
			layer(13, time / 40 % 48, -camera);
			layer(15, time / 80 % 96, -camera);
			layer(7, 0, -camera);
			layer(19, 1, -camera);
			layer(9, 6, -camera);
			layer(11, 6, -camera);
			layer(bank, brian, -camera);
			if (blink)
				layer(bank, walking ? 49 : pose == 14 ? 23 : 41, -camera);
			if (turn) {
				const uint frame = MIN<uint>(34, 28 + (time - turn) / 80);
				layer(23, frame, -camera);
				layer(25, frame, -camera);
			} else {
				layer(23, pose < 14 ? 35 : shot.color == 47 ? mouth : 0, -camera);
				layer(25, shot.color == 30 ? mouth : 0, -camera);
			}
			layer(29, soldier + (soldier == 71 && shot.color == 29 ? mouth : 0), -camera);
			layer(17, 1, -camera);
			layer(6, 0, -2 * camera);
			_layers[4].draw(_screen, Common::Point(900 - 2 * camera, kRunawayViewportTop + 100), 0);
			layer(5, 0, -camera - camera / 4);
			const uint delay = pan && elapsed >= 1000 && camera ? 10 : 40;
			showFrame(nextFrame, delay);
			time += delay;
			if (pose == shot.last && _vm._speechIndex < 0 && time - start >= pause && (!pan || !camera) &&
					(shot.line != 40 || soldier == 71))
				break;
		}
	}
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
