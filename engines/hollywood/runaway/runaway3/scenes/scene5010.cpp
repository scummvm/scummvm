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

class Scene5010 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;

private:
	static void setSessionPosture(RunawayEngine &vm, bool leaning);
	static int sessionChoice(RunawayEngine &vm, const Common::Array<Choice> &options, bool &interrupted);
	static void recallEvents(RunawayEngine &vm, bool &interrupted);
	static void finishSession(RunawayEngine &vm);
};

static const Scene5010 kSessionScene;

const Room kScene5010 = {kSession, 1280, 720, 7, "RESOURCE.F01", 0, 1, 3, kSessionScene};

void Scene5010::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == kFinishSession) {
		finishSession(vm);
		return;
	}
	vm._state.items.clear();
	vm.enter(kSession, Common::Point(), 0);
	vm.playMovie("DATAVD03.000");
	vm.say(0, 0, true);
	vm.say(0, 1, true);
	vm.say(0, 2);
	setSessionPosture(vm, false);
	vm.say(0, 3, true);
	bool interrupted = false;
	recallEvents(vm, interrupted);
	vm._playerFrame = 92;
	vm._npcFrame = 0;
	vm.say(10, 0);
	setSessionPosture(vm, false);
	vm.say(10, 1, true);
	vm.say(10, 2, true);

	// The second interview converges once Brian has explained both
	// what happened to the Trantorians and what became of the stone.
	bool asked[17] = {};
	while (vm.running() && !(asked[15] && asked[16])) {
		Common::Array<Choice> options;
		for (uint row = 11; row <= 16; ++row) {
			if ((row <= 12 && asked[13]) || ((row == 13 || row == 14) && !asked[12]) ||
					(row >= 15 && !(asked[13] && asked[14])))
				continue;
			options.push_back({row, (uint)asked[row]});
		}
		const int answer = sessionChoice(vm, options, interrupted);
		if (answer < 0)
			continue;
		const uint row = options[answer].row;
		asked[row] = true;
		vm.say(row, 10);
		if (row == 11) {
			vm.say(row, 11);
		} else {
			// The movie starts with Alpha's warning, skipping how Brian got the stone back.
			if (vm._restoredContent && row == 16)
				vm.say(16, 11);
			const Common::String movie = Common::String::format("DATAVD%u.000", row + 48);
			vm.playMovie(movie.c_str());
			if (row == 13 && vm._playerFrame == 92) {
				vm.animate(5, 91, 90);
				vm._playerFrame = 71;
			}
			if (row == 13 || row == 14)
				vm.say(row, row == 13 ? 14 : 12);
		}
	}
	setSessionPosture(vm, false);
	vm.say(17, 0, true);
	vm.say(17, 1, true);
	vm.animate(5, 90, 91);
	vm._playerFrame = 92;
	vm.say(17, 2);
	vm.say(17, 3);
	vm.animate(5, 111, 112);
	vm._playerFrame = 0;
	for (uint i = 4; i <= 6; ++i)
		vm.say(17, i);
	vm.animate(5, 69, 70);
	vm._playerFrame = 71;
	vm.say(17, 7);
	vm.say(17, 8);
	vm._playerFrame = 0;

	vm.enter(kTent, kChapterOpening);
	for (byte item : {kArmyMachete, kGrenade, kKnife, kBeltGun, kBootGun})
		vm._state.items.push_back(item);
	vm.say(0, 0);
	vm.say(0, 1);
}

void Scene5010::advance(RunawayEngine &vm, bool) const {
	if (vm._animation == 6)
		return;

	// Bennett can change posture while listening or waiting for a question.
	if (vm._npcFrame == 0) {
		if (vm._speaking && !vm._npc && vm._random.getRandomBit()) {
			const uint roll = vm._random.getRandomNumber(99);
			vm._npcFrame = roll < 50 ? 1 : (roll < 80 ? 106 : 122);
		} else if (!vm._choices.empty() && vm._random.getRandomNumber(4) == 0) {
			vm._npcFrame = vm._random.getRandomNumber(9) < 7 ? 122 : 69;
			vm._npcReverse = false;
		}
	} else if (vm._npcFrame == 75) {
		const bool listening = vm._speaking && !vm._npc;
		if ((listening || !vm._choices.empty()) && vm._random.getRandomNumber(99) < (listening ? 40U : 10U)) {
			vm._npcReverse = vm._random.getRandomNumber(9) >= (listening ? 4U : 5U);
			vm._npcFrame = vm._npcReverse ? 74 : 94;
		}
	} else if (vm._npcFrame == 49 || vm._npcFrame == 121 || vm._npcFrame == 138) {
		vm._npcFrame = 0;
	} else if (vm._npcFrame == 102) {
		vm._npcFrame = 75;
	} else if (vm._npcReverse && vm._npcFrame >= 69 && vm._npcFrame <= 74) {
		vm._npcFrame = vm._npcFrame == 69 ? 0 : vm._npcFrame - 1;
	} else {
		++vm._npcFrame;
	}
}

void Scene5010::draw(RunawayEngine &vm) const {
	// Brian's first idle pose has synchronized body and head tracks.
	const uint body = (vm._time / RunawayEngine::kFrameTime) % 50;
	uint head = vm._playerFrame ? vm._playerFrame : body;
	if (vm._speaking && !vm._npc)
		head = (vm._playerFrame ? vm._playerFrame : 50) + vm.mouthFrame();
	vm.drawAnimation(4, body);
	vm.drawAnimation(5, vm._animation == 5 ? vm._frame : head);
	const bool leaning = vm._npcFrame >= 75 && vm._npcFrame <= 102;
	const uint bennett = vm._speaking && vm._npc ? (leaning ? 75 : 50) + vm.mouthFrame() : vm._npcFrame;
	vm.drawAnimation(6, vm._animation == 6 ? vm._frame : bennett);
}

void Scene5010::setSessionPosture(RunawayEngine &vm, bool leaning) {
	// Finish the listening gesture before switching to a speaking pose.
	while (vm.running() && vm._npcFrame != 0 && vm._npcFrame != 75 && !vm.poll(false))
		vm.tick();
	if (leaning && vm._npcFrame != 75)
		vm.animate(6, 69, 74);
	else if (!leaning && vm._npcFrame == 75)
		vm.animate(6, 74, 69);
	vm._npcFrame = leaning ? 75 : 0;
}

int Scene5010::sessionChoice(RunawayEngine &vm, const Common::Array<Choice> &options, bool &interrupted) {
	const int answer = vm.choose(options, true, false);
	if (!vm.running())
		return -1;

	// Cancelling a question prompts Bennett to insist on continuing.
	if (answer < 0) {
		setSessionPosture(vm, true);
		vm.say(9, 10, true);
		if (!interrupted || vm._random.getRandomNumber(3) == 0)
			vm.say(9, 11, true);
		interrupted = true;
	} else {
		const Choice &question = options[answer];
		const bool leaning = vm._npcFrame >= 69 && vm._npcFrame <= 102 && (vm._npcFrame >= 75 || !vm._npcReverse);
		setSessionPosture(vm, leaning && question.row != 7 && question.row != 8);
		vm.say(question.row, question.variant, true);
	}
	return answer;
}

void Scene5010::recallEvents(RunawayEngine &vm, bool &interrupted) {
	bool asked[7] = {};
	uint song = 0;
	while (vm.running()) {
		Common::Array<Choice> options;
		for (uint row = 1; row <= 6; ++row) {
			if ((row <= 2 && asked[row] && asked[3]) || (row == 3 && (asked[4] || asked[5])) ||
					((row == 4 || row == 5) && !asked[3]) || (row == 6 && !(asked[4] && asked[5])))
				continue;
			options.push_back({row, (uint)asked[row]});
		}
		if ((asked[1] || asked[2]) && (asked[4] || asked[5]))
			options.push_back({7, song});
		options.push_back({8, 0});
		const int answer = sessionChoice(vm, options, interrupted);
		if (answer < 0)
			continue;
		const uint row = options[answer].row;
		if (row == 8) {
			vm.say(8, 1);
			break;
		}
		if (row == 7) {
			vm.say(7, song == 8 ? 3 + vm._random.getRandomBit() * 2 : song + 1);
			if (song < 8)
				song += 2;
			continue;
		}
		asked[row] = true;
		vm.say(row, 10);
		const Common::String movie = Common::String::format("DATAVD%u.000", row + 49);
		vm.playMovie(movie.c_str());
		if (asked[1] && asked[2] && asked[3] && asked[4] && asked[5] && asked[6]) {
			setSessionPosture(vm, false);
			vm.say(9, 0, true);
			vm.say(9, 1, true);
			break;
		}
	}
	setSessionPosture(vm, false);
	vm.say(9, 2, true);
	vm.say(9, 3, true);
	vm.animate(5, 69, 70);
	vm._playerFrame = 71;
	vm.say(9, 4);
	setSessionPosture(vm, false);
	vm.say(9, 5, true);
	vm.say(9, 6);
	// The next movie opens with Brian following one of the turtles into the lake.
	if (vm._restoredContent)
		vm.say(0, 6);
	vm.playMovie("DATAVD13.000");
}

void Scene5010::finishSession(RunawayEngine &vm) {
	vm._state.items.clear();
	vm.enter(kSession, Common::Point(), 0);
	// Two loops under Bennett's narration, with the accents timed to his gestures.
	vm._audio.play(vm.soundBank(), 5, Audio::Mixer::kMusicSoundType, vm._music, 153, true);
	vm._audio.play(vm.soundBank(), 6, Audio::Mixer::kMusicSoundType, vm._musicCue, 179, true);
	vm._playerFrame = 92;
	vm._npcFrame = 75;
	vm.say(20, 0, true);
	for (uint i = 1; i <= 6; ++i) {
		if (i == 3)
			vm._audio.play(vm.soundBank(), 7, Audio::Mixer::kMusicSoundType, vm._ambience[0], 204);
		else if (i == 5)
			vm._audio.play(vm.soundBank(), 8, Audio::Mixer::kMusicSoundType, vm._ambience[1], 204);
		else if (i == 6)
			vm._audio.play(vm.soundBank(), 9, Audio::Mixer::kMusicSoundType, vm._ambience[0], 204);
		if (i == 1 || i == 2 || i == 5)
			vm.animate(6, 94, 102);
		else
			vm.animate(6, 139, 187);
		vm.say(20, i, true);
	}
	vm._playerFrame = 0;
	vm.playMovie("DATAVD32.000");
	vm.stopRoomAudio();
	vm.enter(kIroningRoom);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
