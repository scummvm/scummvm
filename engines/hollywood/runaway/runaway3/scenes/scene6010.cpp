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

class Scene6010 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	uint frameTime(const RunawayEngine &vm) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 2 ? kGo : kLook; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 3 : 6; }
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void ringDoorbell(RunawayEngine &vm);
	static void advanceJonah(RunawayEngine &vm);
	static void talkToJonah(RunawayEngine &vm);
};

static const Scene6010 kScaffoldScene;

const Room kScene6010 = {kScaffold, 1508, 1540, 16, "RESOURCE.D01", 0, 1, 3, kScaffoldScene};

void Scene6010::enter(RunawayEngine &vm, uint) const {
	switch (vm._state.room) {
	case kAlley:
		vm.enter(kScaffold, Common::Point(1033, 719), 7);
		vm.walkTo(907, 629, 7);
		break;
	case kConstruction:
		vm.enter(kScaffold, Common::Point(708, 496), 3);
		vm.animate(5, 0, 22);
		break;
	default:
		vm.enter(kScaffold, Common::Point(907, 629), 7);
		break;
	}
}

uint Scene6010::frameTime(const RunawayEngine &vm) const {
	return vm._camera.y ? 80 : RunawayEngine::kFrameTime;
}

void Scene6010::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (vm._camera.y && vm._animation < 0)
		advanceJonah(vm);
}

void Scene6010::draw(RunawayEngine &vm) const {
	if (vm._camera.y) {
		// The door conversation occupies the lower screen in D01.
		if (vm._animation == 13) {
			vm.drawAnimation(11, MIN<uint>(vm._frame, 7));
			vm.drawAnimation(12, MIN<uint>(vm._frame, 26));
			vm.drawAnimation(13, vm._frame);
		} else if (vm._animation == 12 && vm._frame >= 125) {
			// Jonah is still closing the door after Brian has stopped moving.
			vm.drawAnimation(11, vm._frame < 148 ? 7 : 8 + vm._frame - 148);
			vm.drawAnimation(12, vm._frame);
			vm.drawAnimation(13, vm._frame <= 144 ? 33 + vm._frame - 125 : 0);
		} else {
			vm.drawAnimation(11, 7);
			vm.drawAnimation(12, vm._animation == 12 ? vm._frame : vm._npcFrame + (vm._npc && vm._speaking ? vm.mouthFrame() : 0));
			vm.drawPlayer();
		}
		return;
	}
	vm.drawAnimation(7, (vm._time / RunawayEngine::kFrameTime) % 19);
	vm.drawAnimation(8, vm._animation == 8 ? vm._frame : 0);
	if (vm._state.flags[kTakenIronHook])
		vm.drawAnimation(10, 0);
	if (vm._animation == 8) {
		vm.drawAnimation(9, 19);
	} else if (vm._animation == 14 || vm._animation == 15) {
		// Brian and Jonah speak on opposite sides of the little door window.
		vm.drawAnimation(9, 20 + (vm._speaking && !vm._npc ? vm.mouthFrame() : 0));
		vm.drawAnimation(vm._animation, vm._frame + (vm._animation == 15 && vm._frame == 13 && vm._speaking && vm._npc ? vm.mouthFrame() : 0));
	} else {
		vm.drawActor();
	}
	vm.drawAnimation(4, 0, true);
}

float Scene6010::playerScale(const RunawayEngine &, Common::Point pos) const {
	if (pos.y >= 820)
		return 0.84f;
	const float scale = pos.x < 702 ? 0.047414f * pos.x + 336.716f : -0.021212f * pos.x + 384.891f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

bool Scene6010::adjustWalkTarget(RunawayEngine &, Common::Point &target) const {
	target.x = CLIP<int>(target.x, 692, 1094);
	return true;
}

byte Scene6010::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	if (spot == 4 && vm._state.flags[kTakenIronHook])
		return 0;
	return spot;
}

void Scene6010::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kPlan || (item == kAlleyFunnel && spot != 7)) { // Use the plan or funnel in the lower alley.
			vm.rejectChapter6Item(item);
		} else if (spot == 1 || spot == 2) { // Throw an item up the alley or at the building.
			vm.rejectThrow();
		} else if (spot == 4) { // Use an item on the hook.
			vm.speak(1013000 + 10 * vm._random.getRandomNumber(2));
		} else if (spot == 5 && item == kIronHook) { // Put the hook back on the metal door.
			vm.speak(1017000);
		} else if (spot == 5 && (item == kBriefcase || item == kTrophy || item == kFlyers || item == kSuit || item == kGasMask)) {
			// Push an item through the hole in the door.
			vm.rejectPlacement(true);
		} else if (spot == 6) { // Leave an item on the scaffolding.
			if (item == kIronHook) { // Hang the hook on the opposite side.
				vm.say(18, 0);
				vm._state.facing = 4;
				vm.say(18, 1);
			} else if (item == kSpray || item == kRubble || item == kHammer) {
				// Use paint, rubble or the hammer on the scaffolding.
				vm.rejectChapter6Item(item);
			} else if (item == kBlowtorch || item == kFlyers) { // Unweld the scaffolding or leave leaflets there.
				vm.say(item == kBlowtorch ? 16 : 19, 0);
			} else if (item == kBills || item == kTenMillion) { // Leave money for the construction workers.
				vm.say(17, 0);
			} else if (vm._random.getRandomBit()) {
				vm.say(20, 0);
			} else {
				vm.speak(1010000 + 10 * vm._random.getRandomBit());
			}
		} else if (spot == 7) { // Leave an item at the end of the alley.
			if (item == kBlowtorch) // Set fire to the trash.
				vm.say(23, 0);
			else if (item == kBriefcase || item == kTrophy || item == kSuit || item == kGasMask)
				// Hide the briefcase, trophy, suit or gas mask in the trash.
				vm.say(24, 0);
			else if (item == kBills || item == kTenMillion) // Leave money in the trash.
				vm.say(25, 0);
			else
				vm.rejectPlacement(false);
		} else if (item == kBlowtorch || item == kSpray || item == kRubble || item == kBills || item == kTenMillion) {
			// Try a tool or money at Jonah's bell or the metal door.
			vm.rejectChapter6Item(item);
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 1: // Walk up the alley.
		if (look) {
			vm.say(2, flags[kSeenUpperAlley] ? vm._random.getRandomBit() : 0);
			flags[kSeenUpperAlley] = 1;
		} else {
			vm.walkTo(1033, 719, 3);
			vm.enter(kAlley);
		}
		break;
	case 2: // Inspect the run-down building or enter the construction site.
		if (look) {
			vm.say(5, 0);
		} else {
			vm.walkTo(708, 496, 7);
			vm.animate(6, 0, 25);
			vm.enter(kConstruction);
		}
		break;
	case 3: // Inspect the door or ring Jonah's bell.
		if (look)
			vm.say(7, !flags[kMetJonah] ? 0 : flags[kChapter6Phase] == 3 ? 3 : 1 + vm._random.getRandomBit());
		else
			ringDoorbell(vm);
		break;
	case 4: // Inspect or take the iron hook.
		if (look) {
			vm.say(34, 0);
			flags[kSeenIronHook] = 1;
		} else {
			vm.walkTo(820, 353, 1);
			vm.reachForItem(false);
			flags[kTakenIronHook] = 1;
			vm.take(kIronHook, vm.lineId(13, 0, true));
			vm.reachForItem(true);
		}
		break;
	case 5: // Inspect or lift the metal door.
		if (look) {
			vm.say(10, flags[kTakenIronHook] ? 1 + vm._random.getRandomBit() : 0);
		} else {
			vm.say(11, 0);
			if (!flags[kSeenShutter])
				vm.say(11, 1);
			flags[kSeenShutter] = 1;
		}
		break;
	case 6: // Inspect or climb the scaffolding.
		if (look) {
			vm.say(14, vm._random.getRandomBit());
		} else {
			vm.say(15, flags[kSeenScaffold] && vm._random.getRandomBit() ? (flags[kChapter6Phase] == 2 ? 1 : 2) : 0);
			flags[kSeenScaffold] = 1;
		}
		break;
	case 7: // Inspect the end of the alley or try to get past the wall.
		if (look) {
			vm.say(21, flags[kSeenAlleyEnd] ? vm._random.getRandomBit() : 0);
			flags[kSeenAlleyEnd] = 1;
		} else {
			vm.say(22, flags[kTriedAlleyEnd]);
			flags[kTriedAlleyEnd] = vm._random.getRandomNumber(2);
		}
		break;
	}
}

ActionCaption Scene6010::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kUse && spot == 7)
		id = 10 + flags[kTriedAlleyEnd];
	return ActionCaption(id, verb);
}

ItemCaption Scene6010::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kScaffold);
	const Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;

	if (spot == 6 && item == kTenMillion)
		return vm._strings.caption(3, room, 6, kBills);
	if (spot == 5 && (item == kBriefcase || item == kTrophy || item == kFlyers || item == kSuit || item == kGasMask))
		return vm._strings.caption(3, room, spot, 20);
	if (spot == 6 && (item == kBriefcase || item == kTrophy || item == kScript || item == kSuit || item == kGasMask))
		return vm._strings.caption(3, room, spot, 20);
	if ((spot == 1 || spot == 2 || spot == 7) && item != kTray)
		return vm._strings.caption(3, room, spot, 20);
	return Common::U32String();
}

void Scene6010::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (chunk == 12 && (frame == (reverse ? 47 : 50) || frame == (reverse ? 73 : 79)))
		vm.playFootstep();
	if (reverse)
		return;

	if (((chunk == 13 && frame == 3) || (chunk == 12 && frame == 130)))
		vm._audio.play(vm.soundBank(), chunk == 13 ? 20 : 21, Audio::Mixer::kSFXSoundType, vm._ambientVoice, 190);
	static const AnimationCue cues[] = {
		{9, 5, 0}, {9, 7, 22}, {9, 16, 0},
		{9, 42, 0}, {9, 47, 0},
		{8, 2, 23}, {12, 150, 24}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene6010::ringDoorbell(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	const bool first = !flags[kMetJonah];
	const bool hadJob = flags[kNeedsScript];
	if (first)
		vm.say(8, 0);
	vm.walkTo(1032, 556, 1);
	if (flags[kChapter6Phase] == 3) {
		vm._music.setVolume(0);
		vm._audio.play(vm.soundBank(), 13, Audio::Mixer::kMusicSoundType, vm._musicCue, 100, true, vm._random.getRandomNumberRng(5000, 14999));
	}
	vm.animate(9, 0, 20);
	if (flags[kChapter6Phase] == 3) {
		vm._animation = 9;
		vm._frame = 20;
		vm.say(8, 10, true);
		vm.animate(15, 0, 12);
		vm._animation = 15;
		vm._frame = 13;
		vm.say(8, 11, true);
		vm.say(8, 12);
		vm.say(8, 13, true);
		vm.animate(15, 32, 41);
		vm._musicCue.stop();
		vm._music.setVolume(100);
		vm.animate(9, 39, 47);
		return;
	}
	vm.waitMovie(2000);
	vm._music.setVolume(0);
	vm.animate(14, 0, 25);
	vm.animate(8, 0, 5);
	if (first)
		vm.playMovie("DATAVD09.000");
	const Common::Point alley = vm._camera;
	const Common::Point door = vm._state.position;
	vm._camera = Common::Point(0, 820);
	vm._state.position = Common::Point(899, 1489);
	vm._state.facing = 5;
	vm._npcFrame = 27;
	vm.animate(13, 0, 33);
	if (first) {
		flags[kMetJonah] = 1;
		vm.say(91, 10, true);
		vm.say(90, 14);
		vm.say(91, 14, true);
	} else {
		vm.say(91, 20 + vm._random.getRandomNumber(9), true);
	}
	talkToJonah(vm);
	vm._musicCue.stop();
	vm.animate(12, 125, 152);
	vm._music.setVolume(100);
	vm._camera = alley;
	vm._npcFrame = 0;
	vm._state.position = door;
	vm._state.facing = 4;
	vm.animate(9, 39, 47);
	if (flags[kNeedsScript] && !hadJob)
		vm.say(94, 24);
}

void Scene6010::advanceJonah(RunawayEngine &vm) {
	if (vm._npcFrame == 27) {
		if (!vm._choices.empty() && vm._random.getRandomNumber(99) > 95) {
			vm._npcFrame = vm._random.getRandomBit() ? 102 : 111;
			vm._npcReverse = false;
		}
	} else if (vm._npcFrame >= 102 && vm._npcFrame <= 110) {
		vm._npcFrame = vm._npcFrame == 110 ? 27 : vm._npcFrame + 1;
	} else if (vm._npcFrame == 116) {
		if (vm._jonahWait) {
			--vm._jonahWait;
		} else {
			vm._npcReverse = true;
			--vm._npcFrame;
		}
	} else if (vm._npcFrame >= 111 && vm._npcFrame < 116) {
		if (vm._npcReverse)
			vm._npcFrame = vm._npcFrame == 111 ? 27 : vm._npcFrame - 1;
		else if (++vm._npcFrame == 116)
			vm._jonahWait = vm._random.getRandomNumberRng(5, 12);
	}
}

void Scene6010::talkToJonah(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	byte &asked = flags[kJonahTopics];
	Common::Array<Choice> options;
	if (!(asked & kJonahSmallTalk) || !vm._random.getRandomNumber(3))
		options.push_back({92, 0});
	else if (vm._random.getRandomBit())
		options.push_back({92, 5});
	else if (!vm._random.getRandomNumber(3))
		options.push_back({92, 10});

	if (!flags[kAskedChicken])
		options.push_back({92, 15});
	else
		options.push_back({92, !flags[kKnowsWinner] ? 17U : flags[kGotScript] ? 19U : 18U});

	if (flags[kChapter6Phase] == 1) {
		options.push_back({94, (asked & kJonahActing) && !flags[kImitatedBrian] ? 5U : 0U});
		options.push_back({94, vm._random.getRandomBit() ? 45U : 47U});
	} else {
		if (!flags[kImitatedBrian])
			options.push_back({94, 5});
		else if (!flags[kNeedsScript])
			options.push_back({94, 20});
		else if (flags[kGotScript])
			options.push_back({94, 42});
		else
			options.push_back({94, asked & kJonahJob ? 40U : 30U});
		options.push_back({94, (asked & kJonahHealth) && vm._random.getRandomBit() ? 47U : 49U});
	}
	if (flags[kAskedChicken] && !flags[kNeedsScript])
		options.push_back({92, 15});
	if (flags[kNeedsScript] && !flags[kGotScript])
		options.push_back({94, 60});
	options.push_back({94, 70});

	while (vm.running() && !options.empty()) {
		const int answer = options.size() == 1 ? 0 : vm.choose(options, false, false);
		// Finish the idle gesture before switching to a speaking pose.
		while (vm.running() && vm._npcFrame >= 102 && !vm.poll(false))
			vm.tick();
		if (answer < 0) {
			vm._npcFrame = 27;
			vm.say(98, 0);
			vm.say(99, vm._random.getRandomNumber(3), true);
			return;
		}
		const Choice choice = options.remove_at(answer);
		const uint topic = choice.variant;
		vm.say(choice.row, topic);
		vm._npcFrame = 27;
		if (choice.row == 92) {
			if (topic == 15) {
				if (!flags[kAskedChicken] || !vm._random.getRandomNumber(3))
					vm.say(93, 15, true);
				vm.say(93, 16, true);
				if (!flags[kAskedChicken])
					options.insert_at(answer, Choice(92, 17));
				flags[kAskedChicken] = 1;
			} else {
				vm.say(93, topic == 5 ? 1 : topic, true);
				if (topic == 0) {
					vm.say(93, 1, true);
					vm.say(93, 2, true);
					asked |= kJonahSmallTalk;
				}
			}
			continue;
		}
		switch (topic) {
		case 0:
			vm.say(95, 0, true);
			vm.say(94, 1);
			vm.say(95, 1, true);
			asked |= kJonahActing;
			break;
		case 5:
			vm.animate(12, 46, 51);
			vm._npcFrame = 52;
			vm.say(95, 5, true);
			for (uint i = 6; i <= 10; ++i) {
				vm.say(94, i);
				vm.say(95, i, true);
			}
			vm.say(94, 11);
			vm.animate(12, 51, 46);
			vm._npcFrame = 27;
			vm.say(95, 11, true);
			flags[kImitatedBrian] = 1;
			break;
		case 20:
			vm._audio.play(vm.soundBank(), 13, Audio::Mixer::kMusicSoundType, vm._musicCue, 100, true, 6800);
			for (uint i : {20, 21, 23}) {
				vm.animate(12, 72, 80);
				vm._npcFrame = 81;
				vm.say(95, i, true);
				if (i == 21)
					vm.say(95, 22, true);
				vm.animate(12, 80, 72, -1, i == 23 ? 0 : vm.lineId(94, i == 20 ? 21 : 23));
				vm._npcFrame = 27;
			}
			flags[kNeedsScript] = 1;
			return;
		case 30:
			for (uint i = 30; i <= 32; ++i) {
				vm.say(95, i, true);
				vm.say(94, i + 1);
			}
			asked |= kJonahJob;
			break;
		case 40:
			vm.say(95, 40, true);
			if (!(asked & kJonahDeal) || !vm._random.getRandomNumber(3))
				vm.say(95, 41, true);
			asked |= kJonahDeal;
			break;
		case 42:
			vm.say(95, 42, true);
			break;
		case 45:
			vm.say(95, 45, true);
			vm.say(94, 46);
			vm.say(95, 46, true);
			flags[kAskedHunger] = 1;
			break;
		case 47:
			vm.say(95, (asked & kJonahBreath) && vm._random.getRandomNumber(3) ? 48 : 47, true);
			asked |= kJonahBreath;
			break;
		case 49:
			vm.say(95, 49, true);
			asked |= kJonahHealth;
			break;
		case 60:
			vm.animate(12, 72, 80);
			vm._npcFrame = 81;
			vm.say(95, 22, true);
			vm.say(94, 61);
			break;
		case 70:
			vm.say(95, 70 + vm._random.getRandomNumber(9), true);
			return;
		}
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
