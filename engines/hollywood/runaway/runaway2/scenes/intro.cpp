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

bool RunawayEngine::Cutscene::logos() {
	// The FX DVD has a shorter publisher logo.
	const bool spanish = _vm._strings.language() == Common::ES_ESP;
	if (!openMovie("I02.001") || !play(1, spanish ? 123 : 170))
		return false;
	wait(500);
	_movie.close();
	// The studio logo consists of three packed animations.
	Common::File file;
	RoomGraphic logo[3];
	if (!file.open("RESOURCE.000"))
		return false;
	for (uint i = 0; i < ARRAYSIZE(logo); ++i) {
		Common::Array<byte> data;
		if (!readRunawayIndexedChunk(file, 24, 312, 105 + i, data) || !logo[i].loadPackedAnimation(Common::move(data)))
			return false;
	}
	const Common::Point origin(0, kRunawayViewportTop);
	_audio.playMenuSample(140, Audio::Mixer::kSFXSoundType, _ambient, 153);
	uint sample = 141;
	const uint32 start = _system->getMillis();
	for (uint frame = 0; frame < 175 && playing(); ++frame) {
		if (frame == 23 || frame == 45 || frame == 89 || frame == 132)
			_audio.playMenuSample(sample++, Audio::Mixer::kSFXSoundType, _effect, 153);
		if (frame == 156)
			_audio.playMenuSample(145, Audio::Mixer::kSFXSoundType, _effect, 153);
		_screen.clear();
		logo[0].draw(_screen, origin, frame);
		if (frame >= 14)
			logo[1].draw(_screen, origin, MIN(frame - 14, 135U));
		if (frame >= 150)
			logo[2].draw(_screen, origin, frame - 150);
		show();
		const int32 delay = start + (frame + 1) * 40 - _system->getMillis();
		if (delay > 0)
			wait(delay);
	}
	if (!playing())
		return false;
	wait(300);
	fade(500, false);
	_audio.playMenuSample(146, Audio::Mixer::kSFXSoundType, _effect, 153);
	wait(750);
	_ambient.stop();
	// Only the English release has a third logo.
	return _vm._strings.language() != Common::EN_ANY || playMovie("I03.001");
}

bool RunawayEngine::Cutscene::intro(uint entry) {
	if (entry != 9010) {
		_scene = 9020;
		black();
		music(20, 128);
		wait(4900);
		static const Cue opening[] = {{190, 400, 14}};
		if (!openMovie("I16.001") || !play(1, 2512, opening, ARRAYSIZE(opening)))
			return false;
		black();
		if (!chat(9020))
			return false;
		_music.stop();
		_ambient.stop();
		_layers.clear();
		_archive.close();
	}

	_scene = 9010;
	_effectsBank = "RESOURCE.S01";
	static const Cue morning[] = {
		{440, 0, 14}, {576, 100, 12}, {752, 1, 14}, {796, 2, 14}, {872, 101, 12}, {977, 3, 14}, {1138, 4, 14}, {1180, 5, 14}
	};
	ambient(113, 76);
	if (!openMovie("I13.001") || !play(1, 1287, morning, ARRAYSIZE(morning)))
		return false;
	waitLine();
	say(102);
	say(103);
	say(6, 14);
	say(104);
	say(7, 14);
	say(8, 14);
	ambient(114, 128);
	static const Cue arrival[] = {{1700, 200, 19}};
	if (!play(1288, 1845, arrival, ARRAYSIZE(arrival)) || !airport())
		return false;
	return flight();
}

bool RunawayEngine::Cutscene::chat(uint scene) {
	_scene = scene;
	const bool interlude = scene != 9020;
	_effectsBank = "RESOURCE.S00";
	_audio.play("RESOURCE.S00", 111, Audio::Mixer::kMusicSoundType, _music, 102, false, interlude ? 50000 : 0);
	ambient(110, 76);
	if (!interlude)
		wait(8000);
	if (!openScene("RESOURCE.I02", 12) || !loadLayer(1) || !loadLayer(4) || !loadLayer(7) ||
			!loadLayer(9, RoomGraphic::kPatch) || !loadLayer(10, RoomGraphic::kPatch) || !loadLayer(11, RoomGraphic::kPatch))
		return false;

	// Each view of the computer has its own background and foreground animation.
	auto draw = [&](uint chunk, uint frame) {
		background();
		if (chunk == 7) {
			layer(9);
			layer(10);
		} else if (chunk == 4) {
			layer(11);
		}
		layer(chunk, frame);
		show();
		wait(80);
	};
	uint key = 133;
	auto typing = [&](uint chunk, uint first, uint last, uint limit) {
		const uint32 start = _system->getMillis();
		uint frame = first;
		while (playing() && _vm._speechIndex >= 0 && (!limit || _system->getMillis() - start < limit)) {
			if ((chunk == 1 || first == 48 || (chunk == 7 && first == 0)) && !_effect.isPlaying()) {
				key = 129 + (key - 129 + 1 + _vm.randomVariant(4)) % 5;
				effect(key, 153);
			}
			draw(chunk, frame);
			frame = frame == last ? first : frame + 1;
		}
		return frame;
	};

	if (scene == 9022 || scene == 9023) {
		if (!loadBackground(6))
			return false;
		const uint count = scene == 9022 ? 8 : 10;
		for (uint line = 0; line < count && playing(); ++line) {
			if (line % 2 == (scene == 9022 ? 1U : 0U)) {
				effect(128, 204);
				startLine(line, 30);
				typing(7, 73, 107, 0);
			} else {
				startLine(line);
				typing(7, 0, 29, 0);
				effect(134 + _vm.randomVariant(2), 153);
			}
		}
		fade(1500, false);
		return !_skipped;
	}
	if (!loadBackground(0))
		return false;
	effect(133, 153);
	if (interlude) {
		startLine(0);
		typing(1, 0, 20, 0);
	} else {
		background();
		layer(1);
		fade(2000, true);
	}
	for (uint i = 21; i <= 30 && playing(); ++i) {
		if (i == 25)
			effect(134 + _vm.randomVariant(2), 153);
		draw(1, i);
	}
	if (interlude) {
		wait(2000);
		if (!playing() || !loadBackground(3))
			return false;
		effect(128, 204);
		startLine(1, 30);
		uint frame = typing(4, 0, 32, 0);
		for (; frame <= 47 && playing(); ++frame)
			draw(4, frame);
		for (uint line = 2; line <= 5 && playing(); ++line) {
			startLine(line);
			typing(4, 48, 70, 0);
			effect(134 + _vm.randomVariant(2), 153);
			wait(200);
		}
		if (!playing() || !loadBackground(6))
			return false;
		draw(7, 65);
		say(6);
		wait(1000);
		say(7);
		if (!playing() || !loadBackground(3))
			return false;
		startLine(8);
		const int first = _vm._speechIndex;
		frame = 71;
		while (playing() && _vm._speechIndex >= 0) {
			draw(4, frame);
			if (_vm._speechIndex != first && frame < 84)
				++frame;
		}
		fade(1500, false);
		return !_skipped;
	}
	if (!playing() || !loadBackground(6))
		return false;
	startLine(0);
	effect(129, 153);
	uint frame = typing(7, 0, 29, 0);
	for (; frame <= 28 && playing(); ++frame)
		draw(7, frame);
	effect(134 + _vm.randomVariant(2), 153);
	for (uint i = 0; i < 49 && playing(); ++i)
		draw(7, MIN(65 + i, 72U));
	if (!playing())
		return false;
	effect(128, 204);
	startLine(100, 30);
	typing(7, 73, 107, 0);
	for (uint i = 72; i >= 65 && playing(); --i)
		draw(7, i);

	// The exchange in the middle of I18 cuts back to the computer.
	static const Cue conversation[] = {{6, 1, 12}, {358, 101, 30}, {416, 2, 12}, {753, 102, 30}};
	if (!openMovie("I18.001") || !play(1, 800, conversation, ARRAYSIZE(conversation)) || !loadBackground(3))
		return false;
	frame = typing(4, 0, 32, 0);
	for (; frame <= 47 && playing(); ++frame)
		draw(4, frame);
	static const Cue answer[] = {{817, 3, 12}};
	if (!play(816, 1030, answer, ARRAYSIZE(answer)) || !loadBackground(0))
		return false;

	startLine(300);
	typing(1, 0, 20, _audio.lineDuration() / 2);
	if (!playing() || !loadBackground(6))
		return false;
	typing(7, 0, 29, 0);
	effect(129, 153);
	startLine(301);
	typing(7, 0, 29, 0);
	if (!playing() || !loadBackground(3))
		return false;
	startLine(302);
	typing(4, 48, 70, _audio.lineDuration() / 2);
	if (!playing() || !loadBackground(0))
		return false;
	const int first = _vm._speechIndex;
	uint keys = 0;
	while (playing() && _vm._speechIndex == first && first >= 0) {
		draw(1, keys);
		keys = (keys + 1) % 21;
	}
	typing(1, 0, 20, _audio.lineDuration() / 6);
	effect(133, 153);
	fade(2500, false);
	waitLine();
	return !_skipped;
}

bool RunawayEngine::Cutscene::airport() {
	static const Face faces[] = {
		{Common::Rect(355, 180, 638, 544), Common::Rect(416, 113, 585, 180), 19},
		{Common::Rect(317, 167, 581, 542), Common::Rect(373, 106, 545, 167), 19},
		{Common::Rect(537, 218, 762, 447), Common::Rect(572, 174, 690, 214), 12},
		{Common::Rect(524, 219, 721, 420), Common::Rect(552, 165, 650, 218), 14},
		{Common::Rect(494, 234, 661, 397), Common::Rect(503, 166, 656, 217), 14},
		{Common::Rect(578, 195, 732, 343), Common::Rect(609, 146, 683, 193), 14}
	};
	_poses = faces;
	if (!openMovie("I15.001") || !openFaces("I15.000") || !openScene("RESOURCE.I01", 19) || !loadBackground(0) ||
			!loadLayer(4) || !loadLayer(6) || !loadLayer(8) || !loadLayer(10) || !loadLayer(12, RoomGraphic::kMask) ||
			!loadLayer(13) || !loadLayer(15) || !loadLayer(17))
		return false;

	// Wide shots use the room actors. The close-ups use the matching poses in I15.
	uint brian = 17, gina = 25, otto = 15, sky = 100, bird1 = 0, bird2 = 0;
	auto draw = [&](uint speaker, uint pose) {
		const uint elapsed = _system->getMillis() - _vm._speechStart;
		auto actor = [&](uint chunk, uint frame) {
			if (speaker == chunk) {
				layer(chunk, pose + _audio.mouth(elapsed));
				const byte eyes = _audio.faceFrame(elapsed, true);
				if (eyes)
					layer(chunk, pose + eyes);
			} else {
				layer(chunk, frame);
			}
		};
		background();
		actor(4, brian);
		actor(8, otto);
		layer(10);
		actor(6, gina);
		layer(13, sky);
		layer(15, bird1);
		layer(17, bird2);
		layer(12);
		show();
		sky = (sky + 1) % 122;
		if (bird1 || !_vm.randomVariant(300))
			bird1 = (bird1 + 1) % 299;
		if (bird2 || !_vm.randomVariant(180))
			bird2 = (bird2 + 1) % 320;
		wait(80);
	};
	auto talk = [&](uint line, uint speaker, uint pose, int turn) {
		if (!playing())
			return;
		startLine(line, speaker == 4 ? 12 : speaker == 6 ? 14 : 19);
		while (playing() && _vm._speechIndex >= 0) {
			draw(speaker, pose);
			if (turn > 0 && gina < 29)
				++gina;
			if (turn < 0 && gina > 25)
				--gina;
		}
	};

	if (!closeUp(1, 201, 1) || !play(1, 11) || !closeUp(11, 202, 0))
		return false;
	talk(300, 4, 32, 1);
	if (!closeUp(12, 301, 2))
		return false;
	startLine(400, 14);
	if (!play(12, 21) || !closeUp(22, 401, 5) || !play(22, 32) || !closeUp(32, 402, 4))
		return false;

	brian = 17;
	gina = 25;
	otto = 11;
	talk(203, 8, 0, 0);
	for (uint i = 0; i <= 4 && playing(); ++i) {
		otto = 11 + i;
		gina = i;
		draw(0, 0);
	}
	talk(204, 8, 15, 0);
	if (!closeUp(32, 403, 4))
		return false;
	for (uint i = 0; i <= 4 && playing(); ++i) {
		brian = 17 + i;
		gina = 25 + i;
		draw(0, 0);
	}
	talk(404, 6, 29, 0);
	talk(302, 4, 21, 0);
	while (brian > 17 && playing()) {
		--brian;
		draw(0, 0);
	}
	otto = 11;
	talk(303, 4, 32, 0);
	talk(205, 8, 0, -1);
	while (otto < 15 && playing()) {
		++otto;
		draw(0, 0);
	}
	if (!closeUp(43, 206, 1))
		return false;
	music(21, 128);
	startLine(207, 19);
	return play(44, 129);
}

bool RunawayEngine::Cutscene::flight() {
	_ambient.stop();
	_layers.clear();
	_archive.close();
	_faces.close();
	black();
	wait(500);
	static const Cue flight[] = {
		{1, 500, 12}, {1, 600, 14}, {1, 501, 12}, {1, 601, 14}, {678, 502, 12}, {897, 602, 14}, {967, 503, 12}, {1067, 603, 14}
	};
	if (!openMovie("I14.001") || !play(1, 1925, flight, ARRAYSIZE(flight)))
		return false;
	while (playing() && _effect.isPlaying())
		_system->delayMillis(10);
	return !_skipped;
}

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif // USE_BINK
