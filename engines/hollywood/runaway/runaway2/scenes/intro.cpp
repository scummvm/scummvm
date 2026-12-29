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

bool RunawayEngine::Cutscene::Chat::open() {
	return _scene.openScene("RESOURCE.I02", 12) && _scene.loadLayer(kHands) && _scene.loadLayer(kSide) &&
			_scene.loadLayer(kFront) && _scene.loadLayer(9, RoomGraphic::kPatch) &&
			_scene.loadLayer(10, RoomGraphic::kPatch) && _scene.loadLayer(11, RoomGraphic::kPatch);
}

bool RunawayEngine::Cutscene::Chat::view(View view, uint frame) {
	if (!_scene.playing() || !_scene.loadBackground(view - 1))
		return false;
	_view = view;
	_frame = frame;
	_nextFrame = _scene._system->getMillis();
	return true;
}

void RunawayEngine::Cutscene::Chat::render(uint frame) {
	_scene.background();
	if (_view == kFront) {
		_scene.layer(9);
		_scene.layer(10);
	} else if (_view == kSide) {
		_scene.layer(11);
	}
	_scene.layer(_view, frame);
}

void RunawayEngine::Cutscene::Chat::draw(uint frame) {
	// Resume at normal speed after a pause between messages.
	const uint32 now = _scene._system->getMillis();
	if ((int32)(now - _nextFrame) > 80)
		_nextFrame = now;
	render(frame);
	_scene.showFrame(_nextFrame, 80);
}

void RunawayEngine::Cutscene::Chat::sound(uint sample, byte volume) {
	if (!_scene._skipped)
		_scene._audio.playMenuSample(sample, Audio::Mixer::kSFXSoundType, _scene._effect, volume);
}

// The camera cuts during some sentences. Count the fragments left in the
// current line so the cut follows the dub, even when skipping speech.
void RunawayEngine::Cutscene::Chat::loop(uint first, uint last, uint fragmentsLeft, uint limit, bool typing) {
	const RunawayEngine &vm = _scene._vm;
	const RunawayAudio &audio = _scene._audio;
	const int start = vm._speechIndex;
	while (_scene.playing() && vm._speechIndex >= 0) {
		if (fragmentsLeft && audio.lineId(vm._speechIndex + fragmentsLeft) / 10 != audio.lineId(vm._speechIndex) / 10)
			break;
		if (limit && (vm._speechIndex != start || _scene._system->getMillis() - vm._speechStart >= limit))
			break;
		if (typing && !_scene._effect.isPlaying()) {
			_key = 129 + (_key - 129 + 1 + _scene._vm.randomVariant(4)) % 5;
			sound(_key);
		}
		// Finish the motion into the new pose before looping its idle frames.
		if (_frame > last)
			_frame = first;
		draw(_frame++);
	}
}

void RunawayEngine::Cutscene::Chat::type(uint fragmentsLeft, uint limit) {
	switch (_view) {
	case kHands: loop(0, 20, fragmentsLeft, limit, true); break;
	case kSide:  loop(48, 70, fragmentsLeft, limit, true); break;
	case kFront: loop(0, 29, fragmentsLeft, limit, true); break;
	}
}

void RunawayEngine::Cutscene::Chat::read(uint fragmentsLeft) {
	if (_view == kSide)
		loop(0, 32, fragmentsLeft, 0, false);
	else if (_frame >= 73)
		loop(73, 107, fragmentsLeft, 0, false);
	else
		loop(30, 64, fragmentsLeft, 0, false);
}

void RunawayEngine::Cutscene::Chat::reply(uint line, uint fragmentsLeft) {
	if (_scene.playing()) {
		sound(128, 204);
		_scene.startLine(line, 30);
		read(fragmentsLeft);
	}
}

void RunawayEngine::Cutscene::Chat::send() {
	sound(134 + _scene._vm.randomVariant(2));
}

void RunawayEngine::Cutscene::Chat::pressEnter() {
	_scene._effect.stop();
	for (uint i = 21; i <= 30 && _scene.playing(); ++i) {
		if (i == 25)
			send();
		draw(i);
	}
	if (_scene.playing())
		draw(0);
}

void RunawayEngine::Cutscene::Chat::leanBack(bool hold) {
	if (_view == kSide) {
		for (uint i = 46; i >= 32 && _scene.playing(); --i)
			draw(i);
		if (_scene.playing())
			draw(0);
		_frame = 1;
	} else {
		for (uint i = 0; i < (hold ? 49U : 8U) && _scene.playing(); ++i)
			draw(MIN(65 + i, 72U));
		_frame = 73;
	}
}

void RunawayEngine::Cutscene::Chat::leanForward() {
	if (_view == kSide) {
		while (_frame <= 47 && _scene.playing())
			draw(_frame++);
	} else {
		for (uint i = 72; i >= 65 && _scene.playing(); --i)
			draw(i);
		_frame = 0;
	}
}

void RunawayEngine::Cutscene::Chat::fadeHands(uint duration, bool fadeIn) {
	sound(133);
	for (uint i = 0; i < duration && _scene.playing(); i += 80) {
		render(_frame++ % 21);
		dimRunawayViewport(_scene._screen, fadeIn ? i : duration - i, duration);
		_scene.showFrame(_nextFrame, 80);
	}
	_frame %= 21;
}

void RunawayEngine::Cutscene::Chat::fadeIn() {
	if (_view == kHands) {
		fadeHands(2000, true);
	} else {
		render(_frame);
		_scene.fade(2000, true);
	}
}

bool RunawayEngine::Cutscene::Chat::finish(uint duration) {
	if (!view(kHands))
		return false;
	type(1);
	type(0, _scene._audio.lineDuration() / 6);
	fadeHands(duration, false);
	if (!_scene.playing())
		return false;
	_scene.black();
	_scene.waitLine();
	return !_scene._skipped;
}

bool RunawayEngine::Cutscene::Chat::firstMessage(uint line) {
	if (!view(kFront))
		return false;
	draw(_frame++);
	_scene.waitLine();
	if (!_scene.playing())
		return false;
	_scene.startLine(line);
	sound(129);
	type();
	send();
	while (_frame <= 28 && _scene.playing())
		draw(_frame++);
	leanBack();
	sound(128, 204);
	return !_scene._skipped;
}

bool RunawayEngine::Cutscene::chat(uint scene) {
	_scene = scene;
	_effectsBank = "RESOURCE.S00";
	_audio.play("RESOURCE.S00", 111, Audio::Mixer::kMusicSoundType, _music, 102, false, (scene - 9020) * 50000);
	ambient(110, 76);
	if (scene == 9020)
		wait(8000);
	Chat chat(*this);
	if (!chat.open())
		return false;

	auto message = [&](uint line) {
		if (playing()) {
			startLine(line);
			chat.type();
			chat.send();
		}
	};

	if (scene == 9023) {
		if (!chat.view(Chat::kFront, 30))
			return false;
		chat.fadeIn();
		chat.reply(0);
		message(1);
		wait(3000);
		chat.reply(2);
		message(3);
		chat.leanBack();
		wait(1000);
		chat.reply(4);
		chat.leanForward();
		if (!playing())
			return false;
		startLine(5);
		chat.type(1);
		if (!chat.view(Chat::kSide))
			return false;
		chat.type();
		chat.send();
		wait(3000);
		if (!chat.view(Chat::kFront, 30))
			return false;
		chat.reply(6);
		message(7);
		wait(3000);
		chat.reply(8);
		if (!playing())
			return false;
		startLine(9);
		chat.type(2);
		return chat.finish(1500);
	}

	if (!chat.view(Chat::kHands))
		return false;
	if (scene != 9020)
		startLine(0);
	chat.fadeIn();
	if (scene == 9022) {
		const uint duration = _audio.lineDuration();
		chat.type(0, duration - duration / 6);
		if (!chat.view(Chat::kFront))
			return false;
		chat.type();
		chat.send();
		chat.leanBack();
		chat.reply(1);
		chat.leanForward();
		message(2);
		wait(2000);
		chat.reply(3);
		chat.leanBack(false);
		say(4);
		chat.leanForward();
		if (!playing())
			return false;
		startLine(5);
		chat.type(1);
		if (!chat.view(Chat::kSide, 48))
			return false;
		chat.type();
		chat.send();
		chat.leanBack(false);
		wait(3000);
		chat.reply(6, 1);
		if (!chat.view(Chat::kFront, 30))
			return false;
		chat.read();
		chat.leanBack();
		wait(1000);
		chat.leanForward();
		if (!playing())
			return false;
		startLine(7);
		chat.type(5);
		if (!chat.view(Chat::kSide, 48))
			return false;
		chat.type(2);
		return chat.finish(1500);
	}

	if (scene == 9021)
		chat.type();
	chat.pressEnter();
	if (scene == 9021) {
		wait(2000);
		if (!chat.view(Chat::kSide))
			return false;
		chat.reply(1);
		chat.leanForward();
		for (uint line = 2; line <= 5 && playing(); ++line) {
			message(line);
			wait(200);
		}
		if (!chat.view(Chat::kFront))
			return false;
		// The same reaction continues across both lines, pausing between them.
		int tick = 0;
		for (uint line = 6; line <= 7 && playing(); ++line) {
			if (line == 7) {
				wait(1000);
				if (!playing())
					return false;
			}
			startLine(line);
			while (playing() && (_vm._speechIndex >= 0 || (line == 7 && tick < 49))) {
				const int lean = tick < 100 ? CLIP(tick - 51, 0, 7) : MAX(108 - tick, 0);
				chat.draw(65 + lean);
				++tick;
			}
		}
		if (!chat.view(Chat::kSide))
			return false;
		startLine(8);
		const int first = _vm._speechIndex;
		uint frame = 71;
		while (playing() && _vm._speechIndex >= 0) {
			chat.draw(frame);
			if (_vm._speechIndex != first && frame < 84)
				++frame;
		}
		fade(1500, false);
		return !_skipped;
	}

	if (!chat.firstMessage(0))
		return false;
	startLine(100, 30);
	chat.read();
	chat.leanForward();

	// The exchange in the middle of I18 cuts back to the computer.
	static const Cue conversation[] = {{6, 1, 12}, {358, 101, 30}, {416, 2, 12}, {753, 102, 30}};
	if (!openMovie("I18.001") || !play(1, 800, conversation, ARRAYSIZE(conversation)) || !chat.view(Chat::kSide))
		return false;
	chat.read();
	chat.leanForward();
	static const Cue answer[] = {{817, 3, 12}};
	if (!play(816, 1030, answer, ARRAYSIZE(answer)) || !chat.view(Chat::kHands))
		return false;

	startLine(300);
	chat.type(0, _audio.lineDuration() / 2);
	if (!chat.view(Chat::kFront))
		return false;
	chat.type();
	chat.send();
	message(301);
	if (!chat.view(Chat::kSide, 48))
		return false;
	startLine(302);
	chat.type(0, _audio.lineDuration() / 2);
	return chat.finish(2500);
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
