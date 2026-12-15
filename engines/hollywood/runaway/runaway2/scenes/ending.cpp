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

bool RunawayEngine::Cutscene::ending() {
	_scene = 5081;
	_musicBank = "RESOURCE.M06";
	_effectsBank = "RESOURCE.S06";
	music(5, 102);
	ambient(13, 76);
	if (!finale())
		return false;
	_loop.stop();
	_ambient.stop();
	black();
	if (!openScene("RESOURCE.E08", 33) || !loadLayer(31))
		return false;
	if (!_vm.playTitle(_layers[31], true)) {
		_skipped = true;
		return false;
	}
	black();
	_music.setVolume(76);
	say(96, 35);
	wait(100);
	say(97, 35);
	black();
	return !_skipped;
}

bool RunawayEngine::Cutscene::finale() {
	static const Face faces[] = {
		{Common::Rect(356, 302, 720, 599), Common::Rect(356, 220, 720, 301), 29},
		{Common::Rect(334, 271, 657, 600), Common::Rect(), 35},
		{Common::Rect(386, 259, 602, 503), Common::Rect(386, 200, 602, 258), 12},
		{Common::Rect(343, 334, 645, 600), Common::Rect(343, 237, 645, 333), 30},
		{Common::Rect(386, 259, 602, 503), Common::Rect(386, 200, 602, 258), 12},
		{Common::Rect(386, 259, 602, 503), Common::Rect(386, 200, 602, 258), 12},
		{Common::Rect(339, 276, 655, 572), Common::Rect(339, 181, 655, 275), 12},
		{Common::Rect(392, 330, 635, 557), Common::Rect(392, 195, 635, 329), 27}
	};
	_poses = faces;
	static const Cue question[] = {{10, 0, 30}};
	static const Cue party[] = {{1, 2, 35}, {1, 3, 48}, {1, 4, 35}, {1, 5, 35}, {1, 10, 48}, {1, 11, 29}, {1, 13, 48}};
	static const Cue brian[] = {{246, 12, 30}, {246, 14, 30}, {412, 15, 12}};
	static const Cue plan[] = {{628, 22, 12}};
	if (!openFaces("E68.000") || !openMovie("E68.001") || !play(1, 178, question, ARRAYSIZE(question)) ||
			!closeUp(178, 1, 0) || !openMovie("E68.005") || !play(1, 497, party, ARRAYSIZE(party)))
		return false;
	waitLine();
	if (!openMovie("E68.001") || !play(245, 453, brian, ARRAYSIZE(brian)) || !closeUp(453, 20, 1))
		return false;
	say(21);
	if (!play(516, 667, plan, ARRAYSIZE(plan)))
		return false;

	music(11, 76);
	static const Cue soldiers[] = {{68, 25, 12}, {68, 30, 12}};
	static const Cue colonel[] = {{331, 32, 12}};
	static const Cue tarantula[] = {{509, 51, 12}, {509, 52, 12}};
	if (!openMovie("E68.002") || !closeUp(1, 23, 2) || !closeUp(1, 24, 2) ||
			!play(67, 306, soldiers, ARRAYSIZE(soldiers)) || !closeUp(306, 31, 2) ||
			!play(307, 497, colonel, ARRAYSIZE(colonel)))
		return false;
	static const byte threats[] = {33, 34, 44, 45, 50};
	for (byte line : threats) {
		if (!closeUp(497, line, 2))
			return false;
	}
	if (!play(498, 694, tarantula, ARRAYSIZE(tarantula)) || !closeUp(694, 53, 2))
		return false;

	static const Cue allies[] = {{12, 54, 12}};
	if (!openMovie("E68.003") || !play(1, 86, allies, ARRAYSIZE(allies)) ||
			!closeUp(86, 55, 3) || !closeUp(86, 60, 3) || !play(151, 167))
		return false;
	for (uint line = 61; line <= 64; ++line) {
		if (!closeUp(167, line, 4))
			return false;
	}
	static const Cue team[] = {
		{257, 65, 12}, {257, 70, 12}, {257, 71, 12}, {644, 72, 12}, {644, 73, 12}, {819, 74, 30}, {859, 75, 35},
		{898, 76, 48}, {967, 80, 29}, {1080, 81, 12}, {1145, 82, 12}
	};
	if (!play(233, 1363, team, ARRAYSIZE(team)))
		return false;
	_music.setVolume(76);
	static const Cue professor[] = {{1479, 86, 12}, {1530, 85, 12}, {1572, 90, 12}, {1682, 91, 12}, {1714, 92, 27}};
	if (!closeUp(1363, 83, 5) || !closeUp(1363, 84, 5) ||
			!play(1428, 1816, professor, ARRAYSIZE(professor)) || !closeUp(1816, 93, 6))
		return false;
	if (!openMovie("E68.004") || !play(1, 1))
		return false;
	say(94, 29);
	if (!closeUp(1, 95, 7))
		return false;
	_music.setVolume(128);
	return play(66, 794);
}

bool RunawayEngine::Cutscene::epilogue(uint entry) {
	_scene = 8010;
	_musicBank = "RESOURCE.M06";
	_effectsBank = "RESOURCE.S06";
	_audio.play(_effectsBank, 18, Audio::Mixer::kSFXSoundType, _surf, 153, true);
	music(7, 102);
	if ((entry == 5081 || entry == 5840 || entry == 5841) && !village())
		return false;
	ambient(14, 102);
	if (entry != 5860 && entry != 5821 && !beach(false))
		return false;
	if (entry != 5821 && !cliff())
		return false;
	if (!beach(true))
		return false;

	static const Face faces[] = {
		{Common::Rect(390, 196, 609, 532), Common::Rect(402, 117, 580, 195), 19}
	};
	_poses = faces;
	static const Cue laugh[] = {{72, 9, 19}};
	if (!openFaces("E69.000") || !openMovie("E69.001") || !closeUp(1, 7, 0) || !closeUp(1, 8, 0) ||
			!play(66, 153, laugh, ARRAYSIZE(laugh)))
		return false;
	waitLine();
	black();
	wait(1000);
	if (!playing())
		return false;
	effect(225, 204);
	wait(10000);
	_surf.stop();
	_ambient.stop();
	wait(3000);
	return !_skipped;
}

bool RunawayEngine::Cutscene::village() {
	if (!openScene("RESOURCE.H04", 6) || !loadBackground(0, 1536) || !loadLayer(1, RoomGraphic::kPatch) ||
			!loadLayer(2, RoomGraphic::kPatch) || !loadLayer(3, RoomGraphic::kPatch) || !loadLayer(4))
		return false;
	auto draw = [&](int x, uint frame) {
		background(x);
		layer(4, frame, -x);
		layer(1, 0, (1200 - x) / 3 - x);
		layer(2, 0, (600 - x) / 2 - x);
		layer(3, 0, -3 * x);
		show();
	};
	draw(512, 0);
	fade(2500, true);
	effect(220, 153);
	wait(7000);
	if (!playing())
		return false;
	effect(222, 102, true);
	int stepX = 512;
	for (uint i = 1; i <= 75 && playing(); ++i) {
		if (i == 6 || i == 45 || i == 50 || (i >= 64 && !(i & 1))) {
			_audio.playFootstep(11, stepX, 20);
			if (i >= 50)
				stepX -= 90;
		}
		draw(512, i);
		wait(80);
	}
	if (!playing())
		return false;
	effect(223, 255);
	for (int x = 508; x >= 0 && playing(); x -= 4) {
		draw(x, 75);
		wait(10);
	}
	return !_skipped;
}

bool RunawayEngine::Cutscene::cliff() {
	if (!openScene("RESOURCE.H06", 3) || !loadBackground(0) || !loadLayer(1))
		return false;
	auto draw = [&](uint frame) {
		background();
		layer(1, frame);
		show();
		wait(80);
	};
	for (uint i = 0; i <= 61 && playing(); ++i) {
		if (i == 53)
			_audio.playFootstep(1, 600, 20);
		draw(i);
	}
	for (uint line = 0; line < 2 && playing(); ++line) {
		startLine(line, 18);
		while (playing() && _vm._speechIndex >= 0)
			draw(61 + _audio.mouth(_system->getMillis() - _vm._speechStart));
		draw(61);
	}
	int stepX = 600;
	for (uint i = 71; i <= 94 && playing(); ++i) {
		if (i >= 78 && i % 4 == 2) {
			_audio.playFootstep(1, stepX, 20);
			stepX += 120;
		}
		draw(i);
	}
	for (uint i = 0; i < 10 && playing(); ++i) {
		if (i == 7)
			startLine(2, 18);
		_audio.playFootstep(1, stepX, 20);
		stepX += 120;
		show();
		wait(320);
	}
	return !_skipped;
}

bool RunawayEngine::Cutscene::beach(bool second) {
	if (!openScene("RESOURCE.H02", 14) || !loadBackground(0, 1536) || !loadLayer(1, RoomGraphic::kPatch) ||
			!loadLayer(13, RoomGraphic::kPatch) || !loadLayer(3) || !loadLayer(5))
		return false;
	uint tick = 0, door = 0, visitor = 0, host = 0, pilot = 0;
	auto draw = [&](int x) {
		background(x);
		const uint wave = tick % 244;
		layer(3, wave <= 122 ? wave : 244 - wave, -x);
		layer(5, door, -x);
		if (second) {
			layer(9, visitor, -x);
			layer(11, pilot, -x);
			layer(7, host, -x);
		}
		layer(1, 0, (-1224 - x) / 2 - x);
		layer(13, 0, (-1224 - x) / 2 - x);
		if (!second)
			layer(2, 0, (512 - x) * 2 - x);
		show();
	};
	if (!second) {
		if (!loadLayer(2, RoomGraphic::kPatch))
			return false;
		for (int x = 512; x >= 0 && playing(); x -= 4) {
			tick = (512 - x) / 32;
			draw(x);
			wait(10);
		}
		if (!playing())
			return false;
		_loop.stop();
		effect(221, 179);
		for (door = 1; door <= 10 && playing(); ++door) {
			++tick;
			draw(0);
			wait(80);
		}
		return !_skipped;
	}

	if (!loadLayer(7) || !loadLayer(9) || !loadLayer(11))
		return false;
	door = 14;
	auto next = [&]() {
		draw(88);
		++tick;
		if (host >= 21)
			host = host == 43 ? 22 : host + 1;
		wait(80);
	};
	for (; visitor < 209 && playing(); ++visitor) {
		if (visitor < 190 && visitor % 4 == 0)
			_audio.playFootstep(1, 600, 1000);
		if (visitor == 30)
			startLine(3, 18);
		if (visitor == 75)
			effect(224, 204);
		if (visitor == 160)
			startLine(11, 29);
		if (visitor > 180 && visitor <= 191) {
			if (host == 8 || host == 10)
				_audio.playFootstep(11, 512, 20);
			if (++host == 11)
				startLine(4, 29);
		}
		if (visitor >= 191)
			host = 11 + _audio.mouth(_system->getMillis() - _vm._speechStart);
		next();
	}
	while (playing() && _vm._speechIndex >= 0) {
		host = 11 + _audio.mouth(_system->getMillis() - _vm._speechStart);
		next();
	}
	if (!playing())
		return false;
	host = 21;
	startLine(10, 18);
	while (playing() && _vm._speechIndex >= 0) {
		visitor = 209 + _audio.mouth(_system->getMillis() - _vm._speechStart);
		next();
	}
	for (visitor = 219; visitor < 223 && playing(); ++visitor)
		next();
	if (!playing())
		return false;
	_music.stop();
	startLine(5, 19);
	while (playing() && _vm._speechIndex >= 0)
		next();
	if (!playing())
		return false;
	music(8, 128);
	for (; pilot < 50 && playing(); ++pilot) {
		if ((pilot <= 40 && pilot % 6 == 4) || pilot == 44)
			_audio.playFootstep(8, 200, 20);
		next();
	}
	if (!playing())
		return false;
	startLine(6, 19);
	while (playing() && _vm._speechIndex >= 0) {
		pilot = 50 + _audio.mouth(_system->getMillis() - _vm._speechStart);
		next();
	}
	return !_skipped;
}

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif // USE_BINK
