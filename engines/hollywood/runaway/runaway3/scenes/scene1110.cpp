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

class Scene1110 final : public RunawayScene {
public:
	void mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const override;
	void enter(RunawayEngine &vm, uint entrance) const override;
	int cameraX(const RunawayEngine &, int x) const override { return CLIP(x, 0, 608); }
	void updateCamera(RunawayEngine &vm, bool initial) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 3; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 3 : 0; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;

private:
	static void advanceBiker(RunawayEngine &vm);
	static void talkToBiker(RunawayEngine &vm);
};

static const Scene1110 kCemeteryEntranceScene;

const Room kScene1110 = {kCemeteryEntrance, 1988, 720, 14, "RESOURCE.A11", 0, 1, 3, kCemeteryEntranceScene};

void Scene1110::mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const {
	if (vm._state.flags[kLuanneLeft]) {
		mask = 4;
		routes = 6;
	}
}

void Scene1110::enter(RunawayEngine &vm, uint) const {
	vm.enter(kCemeteryEntrance, Common::Point(1987, 719), 7);
	vm.walkTo(1630, 640, 7);
	vm._state.flags[kVisitedEntrance] = 1;
	if (vm._state.flags[kRangBell] && !vm._state.flags[kMetErnie] && !vm._state.flags[kLuanneLeft]) {
		vm.walkTo(631, 503, 7);
		vm.playMovie("DATAVA01.000");
		vm.animate(11, 142, 157);
		vm._npcFrame = 157;
		vm.finishSpeech();
		vm._state.flags[kMetErnie] = 1;
		talkToBiker(vm);
	}
}

void Scene1110::updateCamera(RunawayEngine &vm, bool) const {
	const int x = vm._state.position.x;
	vm.setCameraX(((x - 600) * 608 + 400) / 800);
}

void Scene1110::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (!vm._state.flags[kLuanneLeft])
		advanceBiker(vm);
}

void Scene1110::draw(RunawayEngine &vm) const {
	const bool biker = !vm._state.flags[kLuanneLeft];
	if (biker)
		vm.drawAnimation(10, 0);
	if (vm._state.flags[kTakenProp])
		vm.drawAnimation(12, 0);
	if (vm._animation == 11)
		vm.drawPlayer();
	else
		vm.drawActor();
	if (biker) {
		uint frame = vm._animation == 11 ? vm._frame : vm._npcFrame;
		if (vm._speaking && vm._npc && vm._animation != 11 && (vm._npcFrame < 138 || vm._npcFrame > 157))
			frame = (vm._npcFrame ? vm._npcFrame : 84) + vm.mouthFrame();
		vm.drawAnimation(11, frame);
	}
	vm.drawAnimation(7, 0, true);
	vm.drawAnimation(9, (vm._time / 60) % 48);
	vm.drawAnimation(8, 0, false, (608 - vm._camera.x) / 2);
}

float Scene1110::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = -0.042816f * pos.x + 1.873796f * pos.y - 173.2444f;
	return CLIP(scale, 100.0f, 1000.0f) / 1000;
}

bool Scene1110::adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const {
	target.x = MAX<int>(target.x, vm._state.flags[kLuanneLeft] ? 175 : 506);
	return true;
}

byte Scene1110::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (flags[kLuanneLeft] && (spot == 2 || spot == 6))
		return 0;
	return spot;
}

void Scene1110::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 6 && (item == kRibbon || item == kStrap || item == kOtherStrap))
			// Tie up the motorcycle with the ribbon or a strap.
			vm.say(23, 0);
		else if ((spot == 5 || spot == 7) && item == kGlove) { // Search the trash or leaves with the glove.
			if (flags[kGloveState])
				vm.speak(10000 + vm._random.getRandomBit() * 10);
			else
				vm.say(25, flags[spot == 5 ? kSearchedBin : kSearchedLeaves]);
		} else if (spot == 1) { // Throw an item into the cemetery.
			const uint variant = vm._random.getRandomNumber(3);
			if (variant == 3)
				vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
			else
				vm.say(variant == 2 ? 18 : 19, 0);
		} else if (spot == 2) { // Give an item to Ernie.
			const uint variant = vm._random.getRandomNumber(2);
			if (variant == 2)
				vm.say(17, 0);
			else
				vm.speak(variant ? 17000 : 22000);
		} else if (spot == 3) { // Leave an item by the scaffolding.
			vm.say(24, vm._random.getRandomBit());
		} else if (spot == 4) { // Throw an item out of the cemetery.
			vm.say(18, flags[kSeenExit] ? 1 + vm._random.getRandomBit() : 0);
		} else if (spot == 5) { // Throw an item in the trash.
			const uint variant = vm._random.getRandomNumber(2);
			if (variant == 2)
				vm.speak(17000);
			else
				vm.say(20, flags[kSeenBin] ? variant : 1);
		} else if (spot == 7) { // Hide an item in the leaves.
			vm.say(21, vm._random.getRandomBit());
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 1: // Look or walk towards the middle of the cemetery.
		if (look)
			vm.say(2, vm._random.getRandomNumber(2));
		else {
			vm.walkTo(1987, 719, 3);
			vm.enter(kCemeteryPath);
		}
		break;
	case 2: // Look at or talk to Ernie.
		if (look) {
			vm.say(3, vm._random.getRandomNumber(3));
		} else {
			vm.walkTo(631, 503, 7);
			const uint variant = 10 + vm._random.getRandomBit();
			vm._npcFrame = 0;
			vm.say(90, variant);
			vm.say(91, variant == 10 ? 10 : 11 + vm._random.getRandomBit(), true);
			vm.animate(11, 105, 117);
			talkToBiker(vm);
		}
		break;
	case 3: // Inspect, climb or take parts from the scaffolding.
		if (look) {
			vm.say(5, vm._random.getRandomNumber(2));
		} else if (flags[kTakenProp]) {
			vm.say(6, 3 + vm._cemeteryCommands.scaffold);
		} else {
			vm.say(6, 0);
			vm.walkTo(1248, 270, 0);
			vm.speak(2000);
			vm.say(6, 1);
			vm.walkTo(1238, 245, 0);
			vm.reachForItem(false);
			flags[kTakenProp] = 1;
			vm.take(kProp, vm.lineId(6, 2));
			vm.reachForItem(true);
			vm.walkTo(1200, 304, 4);
		}
		break;
	case 4: // Look outside or leave the cemetery.
		if (look) {
			if (!flags[kSeenExit])
				vm.say(8, 0);
			vm.walkTo(970, 240, 0);
			vm.animate(13, 0, 24);
			if (!flags[kSeenExit]) {
				// The gate movie has its own score. Resume the two
				// synchronized tracks together when Gina turns back.
				vm._music.pause(true);
				vm._musicCue.pause(true);
				vm._ambientVoice.pause(true);
				SoundChannel score;
				vm._audio.play(vm.soundBank(), 24, Audio::Mixer::kMusicSoundType, score, 190);
				vm.playMovie("DATAVA11.000");
				vm._music.pause(false);
				vm._musicCue.pause(false);
				vm._ambientVoice.pause(false);
			} else {
				vm._animation = 13;
				vm._frame = 24;
				vm.say(8, 6 + vm._random.getRandomNumber(vm._restoredContent ? 2 : 1));
			}
			vm.animate(13, 24, 0);
			vm.walkTo(987, 246, 4);
			if (!flags[kSeenExit])
				vm.say(8, 1);
			flags[kSeenExit] = 1;
		} else if (flags[kSeenExit]) {
			vm.say(7, vm._random.getRandomNumber(3));
		} else {
			static const byte replies[] = {0, 2, 3};
			byte &next = flags[kTriedExit];
			vm.say(7, replies[next < 3 ? next++ : vm._random.getRandomNumber(2)]);
		}
		break;
	case 5: // Inspect or search the trash can.
		vm.walkTo(1300, 370, 3);
		if (look) {
			if (!flags[kSeenBin]) {
				vm.say(11, 0);
				vm.say(11, 1);
				flags[kSeenBin] = 1;
			} else
				vm.say(11, 2 + vm._random.getRandomBit());
		} else if (!flags[kSearchedBin]) {
			vm.say(12, 0);
			vm.say(14, 1);
			flags[kSearchedBin] = 1;
		} else
			vm.say(12, vm._random.getRandomNumber(2));
		break;
	case 6: // Inspect, ride or steal Ernie's motorcycle.
		if (look)
			vm.say(15, vm._random.getRandomNumber(2));
		else
			vm.say(16, vm._cemeteryCommands.motorcycle ? 1 : 2 * vm._random.getRandomBit());
		break;
	case 7: // Inspect or search the pile of leaves.
		if (look)
			vm.say(13, vm._random.getRandomNumber(2));
		else if (!flags[kSearchedLeaves]) {
			vm.say(14, 0);
			vm.say(14, 1);
			flags[kSearchedLeaves] = 1;
		} else
			vm.say(14, 2 + vm._random.getRandomBit());
		break;
	}
}

Verb Scene1110::defaultVerb(const RunawayEngine &vm, byte spot) const {
	if (spot == 2)
		return kTalk;
	return spot == 1 || (spot == 4 && !vm._state.flags[kTriedExit]) ? kGo : kLook;
}

Verb Scene1110::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && spot == 4)
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

void Scene1110::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	RunawayEngine::CemeteryCommands &actions = vm._cemeteryCommands;
	if (vm._spot != 3 && flags[kTakenProp])
		actions.scaffold = vm._random.getRandomNumber(2);
	if (vm._spot != 6)
		actions.motorcycle = vm._random.getRandomBit();
}

ActionCaption Scene1110::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	const RunawayEngine::CemeteryCommands &actions = vm._cemeteryCommands;
	if (verb == kUse && spot == 3 && flags[kTakenProp])
		return ActionCaption(20 + actions.scaffold, verb);
	if (verb == kUse && spot == 6)
		return ActionCaption(23 + actions.motorcycle, verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene1110::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const byte *flags = vm._state.flags;
	uint target = spot;
	uint action = item;
	switch (spot) {
	case 1: // Throw an item into the cemetery.
		target = 10;
		break;
	case 2: // Give an item to Ernie.
		target = 8;
		break;
	case 3: // Leave an item next to the scaffolding.
		target = 13;
		break;
	case 4: // Throw an item out of the cemetery.
	case 8: // Throw an item through the cemetery exit.
		target = 9;
		break;
	case 5: // Search with the glove or discard an item in the trash.
		target = item == kGlove && !flags[kGloveState] ? 18 : 11;
		break;
	case 7: // Search with the glove or hide an item in the leaves.
		target = item == kGlove && !flags[kGloveState] ? 16 : 12;
		break;
	default: return RunawayScene::itemCaption(vm, spot, item);
	}
	action = 20;
	return vm._strings.caption(3, roomNumber(kCemeteryEntrance), target, action);
}

void Scene1110::startRoomSound(RunawayEngine &vm) const {
	vm._audio.play(vm.soundBank(), 40, Audio::Mixer::kSFXSoundType, vm._ambientVoice, 75, true);
	if (!vm._state.flags[kLuanneLeft]) {
		vm._audio.play(vm.soundBank(), 19, Audio::Mixer::kMusicSoundType, vm._music, 90, true);
		vm._audio.play(vm.soundBank(), 20, Audio::Mixer::kMusicSoundType, vm._musicCue, 75, true);
	}
}

void Scene1110::advanceBiker(RunawayEngine &vm) {
	if (vm._npcFrame >= 138 && vm._npcFrame <= 157) {
		if (vm._npcFrame < 157)
			++vm._npcFrame;
		return;
	}
	if (vm._busy || vm._npcFrame >= 105)
		return;
	switch (vm._npcFrame) {
	case 0: {
		static const byte poses[] = {1, 22, 61, 73};
		if (!vm._random.getRandomNumber(24))
			vm._npcFrame = poses[vm._random.getRandomNumber(ARRAYSIZE(poses) - 1)];
		break;
	}
	case 20:
	case 59:
	case 72:
	case 84:
		vm._npcFrame = 0;
		break;
	default:
		++vm._npcFrame;
		break;
	}
}

void Scene1110::talkToBiker(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	vm._npcFrame = 117;
	Common::Array<Choice> topics;
	topics.push_back({92, !flags[kAskedErnie] ? 0U : flags[kAskedLuanne] ? 5U : 3U});
	topics.push_back({92, flags[kAskedBrian] && vm._random.getRandomNumber(3) ? 11U : 10U});
	if (!flags[kGotPhoto])
		topics.push_back({92, flags[kAskedFuneral] ? 20U : 13U});
	else if (vm._random.getRandomNumber(9) < 3)
		topics.push_back({92, 12});
	static const byte personal[] = {21, 23, 25, 27};
	topics.push_back({92, personal[flags[kErnieTopic] == 4 ? vm._random.getRandomNumber(3) : flags[kErnieTopic]]});
	topics.push_back({92, 30 + vm._random.getRandomNumber(flags[kAskedLuanne] ? 2 : 1)});

	auto laugh = [&]() {
		vm._npcFrame = 138;
		vm.say(93, 99, true);
		vm._npcFrame = 117;
	};
	auto gesture = [&](uint row, uint variant) {
		vm.animate(11, 159, 166);
		vm._npcFrame = 166;
		vm.say(row, variant, true);
		vm.animate(11, 187, 192);
		vm._npcFrame = 117;
	};
	bool cancelled = false;
	while (vm.running() && !topics.empty()) {
		const int topic = vm.chooseTopic(topics);
		if (topic < 0) {
			cancelled = true;
			break;
		}
		if (topic)
			vm.say(93, topic, true);
		Common::Array<Choice> options;
		if (topic == 0) {
			if (!flags[kErnieGreeting] || !vm._random.getRandomNumber(3))
				vm.say(92, 1);
			vm.say(93, flags[kErnieGreeting] < 2 ? 1 + flags[kErnieGreeting] : 1 + vm._random.getRandomBit(), true);
			if (flags[kErnieGreeting] < 2)
				++flags[kErnieGreeting];
			laugh();
		} else if (topic == 3 || topic == 5) {
			if (topic == 3) {
				vm.say(92, 4);
				flags[kAskedLuanne] = 1;
			} else {
				if (!flags[kAskedBowling] || !vm._random.getRandomNumber(3))
					vm.say(93, 6, true);
				flags[kAskedBowling] = 1;
				laugh();
				gesture(93, 7);
			}
			for (uint variant : {0, 1, 2, 3, 5})
				options.push_back({94, variant});
		} else if (topic == 10 || topic == 11) {
			flags[kAskedBrian] = 1;
			for (uint variant : {10, 11, 12, 13, 15})
				options.push_back({94, variant});
		} else if (topic == 12) {
			options.push_back({94, flags[kAskedPhoto] ? 31U : 30U});
			for (uint variant : {32, 34, 36})
				options.push_back({94, variant});
		} else if (topic == 13 || topic == 20) {
			if (topic == 13) {
				vm.say(93, 14, true);
				gesture(93, 15);
			}
			flags[kAskedFuneral] = 1;
			for (uint variant : {40, 41, 42, 43, 44})
				options.push_back({94, variant});
		} else if (topic >= 30) {
			if (topic == 32 && (!flags[kErnieGoodbye] || vm._random.getRandomBit())) {
				vm.say(93, 33, true);
				flags[kErnieGoodbye] = 1;
			}
			break;
		} else {
			if (topic == 27)
				laugh();
			else
				gesture(93, topic + 1);
			if (flags[kErnieTopic] < 4)
				++flags[kErnieTopic];
			if (topic == 21) {
				for (uint variant : {50, 51, 53, 54})
					options.push_back({94, variant});
			}
		}

		while (vm.running() && !options.empty()) {
			const int question = vm.chooseTopic(options);
			if (question < 0) {
				cancelled = true;
				break;
			}
			if (question == 36 || question == 44)
				break;
			vm.say(95, question == 31 ? 30 : question, true);
			if (question == 13) {
				vm.say(94, 14);
				vm.say(95, 14, true);
			}
			// Ernie hands over the photo before Gina can ask a follow-up.
			if ((topic == 10 || topic == 11) && !flags[kGotPhoto]) {
				vm.say(95, 20, true);
				vm.animate(11, 194, 210);
				vm.playMovie("DATAVA06.000");
				vm.take(kPhoto, vm.lineId(94, 23));
				vm.say(95, 24, true);
				flags[kGotPhoto] = 1;
			}
			switch (question) {
			case 1:
				if (vm._random.getRandomBit())
					laugh();
				break;
			case 3:
				gesture(95, 4);
				break;
			case 5:
				if (!flags[kAskedLuanneAgain] || !vm._random.getRandomNumber(2)) {
					gesture(95, 6);
					laugh();
				}
				flags[kAskedLuanneAgain] = 1;
				break;
			case 10:
			case 12: {
				Common::Array<Choice> followup;
				const uint last = question == 10 ? 63 : 72;
				for (uint i = question == 10 ? 60 : 70; i <= last; ++i)
					followup.push_back({96, i});
				while (vm.running() && !followup.empty()) {
					const int reply = vm.chooseTopic(followup);
					if (reply < 0) {
						cancelled = true;
						break;
					}
					if (reply == (int)last)
						break;
					vm.say(97, reply, true);
				}
				break;
			}
			case 30:
				flags[kAskedPhoto] = 1;
				break;
			case 32:
				gesture(95, 33);
				break;
			case 34:
				vm.say(94, 35);
				break;
			case 40:
				vm.say(93, 14, true);
				break;
			case 51:
				vm.say(94, 52);
				vm.say(95, 52, true);
				break;
			}
			if (cancelled || question == 5 || question == 15 || question == 54)
				break;
		}
		if (cancelled)
			break;
	}
	if (cancelled) {
		const uint farewell = vm._random.getRandomBit();
		vm.say(98, farewell);
		vm.say(99, farewell, true);
	}
	vm.animate(11, 116, 105);
	vm._npcFrame = 0;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
