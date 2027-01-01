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

class Scene1010 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	int cameraX(const RunawayEngine &, int x) const override { return CLIP(x, 60, 310); }
	void updateCamera(RunawayEngine &vm, bool initial) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return (spot >= 1 && spot <= 5) || spot == 8 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void advanceCemeteryPath(RunawayEngine &vm);
};

static const Scene1010 kCemeteryPathScene;

const Room kScene1010 = {kCemeteryPath, 1650, 720, 17, "RESOURCE.A01", 0, 1, 3, kCemeteryPathScene};

void Scene1010::enter(RunawayEngine &vm, uint) const {
	if (vm._state.room == kGallery) {
		vm.enter(kCemeteryPath, Common::Point(442, 519), 4);
		vm.animate(12);
		return;
	}
	if (vm._state.room == kCemeteryEntrance) {
		vm.enter(kCemeteryPath, Common::Point(60, 588), 3);
		vm.walkTo(153, 579, 3);
		return;
	}
	const bool grave = vm._state.room == kGrave;
	vm.enter(kCemeteryPath, grave ? Common::Point(1285, 339) : Common::Point(1390, 353), 3);
	vm.walkTo(grave ? 1326 : 1393, grave ? 370 : 350, 3);
	if (!vm._state.flags[kSeenPath]) {
		vm.say(0, 0);
		vm._state.flags[kSeenPath] = 1;
	}
}

void Scene1010::updateCamera(RunawayEngine &vm, bool) const {
	const int x = vm._state.position.x;
	// Gina's walk between x=200 and x=1390 spans the entire camera range.
	vm.setCameraX(60 + ((x - 200) * 250 + 595) / 1190);
}

void Scene1010::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (vm._state.flags[kRavenFrame])
		advanceCemeteryPath(vm);
}

void Scene1010::draw(RunawayEngine &vm) const {
	if (vm._animation == 15) {
		vm.drawAnimation(15, 0, false, vm._camera.x);
		return;
	}
	if (vm._state.flags[kTookRibbon])
		vm.drawAnimation(13, 0);
	if (vm._state.flags[kRavenFrame])
		vm.drawAnimation(14, vm._npcFrame);
	vm.drawActor();
	const byte zone = vm.walkZone();
	if (zone == 6 || zone == 7 || zone == 9 || zone == 10)
		vm.drawAnimation(4, 0, true);
	if (zone == 12 || zone == 14 || zone == 15)
		vm.drawAnimation(5, 0, true);
	if (zone == 16)
		vm.drawAnimation(6, 0, true);
	vm.drawAnimation(7, 0, true);
	// The three foreground trees scroll independently of the graves.
	vm.drawAnimation(9, 0, false, (20 - vm._camera.x) * 2);
	vm.drawAnimation(8, 0, false, (60 - vm._camera.x) * 4);
	vm.drawAnimation(10, 0, false, (461 - vm._camera.x) * 3);
}

float Scene1010::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = pos.y < 355 ? 0.25974f * pos.y + 47.79221f : 0.36364f * pos.y + 10.90909f;
	return CLIP(scale, 100.0f, 200.0f) / 1000;
}

byte Scene1010::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (spot == 6 && !flags[kKnowsHolmgren])
		return 0;
	return spot;
}

void Scene1010::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	const uint roll = vm._random.getRandomNumber(99);
	if (item) {
		if (spot == 6 && item == kManual) // Give the assembly manual to Holmgren's ghost.
			vm.say(15, 0);
		else if (spot == 6 && roll < 80) // Offer the ghost another item.
			vm.say(14, roll < 40 ? 0 : 1);
		else if (spot == 6 || ((spot <= 4 || spot == 8) && roll < 35))
			vm.speak(17000);
		else if (spot <= 4 || spot == 8) // Throw an item towards a distant landmark.
			vm.speak(10000 + vm._random.getRandomBit() * 10);
		else
			vm.refuse();
		return;
	}
	switch (spot) {
	case 1: // Look or walk behind the crypt.
		if (look)
			vm.say(2, !flags[kMetAgatha] ? 0 : vm._restoredContent && flags[kAgathaOutside] ? 1 : 2);
		else {
			vm.walkTo(1330, 296);
			vm.enter(kCryptExterior);
		}
		break;
	case 2: // Look at or enter the crypt.
		if (look || !flags[kSeenCrypt]) {
			vm.say(4, !flags[kVisitedCrypt] ? 0 : roll < 65 ? 1 : 2);
			flags[kSeenCrypt] = 1;
		}
		if (!look) {
			vm.walkTo(1224, 266, 7);
			vm.enter(kCrypt);
		}
		break;
	case 3: // Look at or visit Brian's grave.
		if (look)
			vm.say(6, vm.chapter1Variant(kSeenGrave, 3, roll < 40 ? 0 : roll < 80 ? 1 : 2));
		else {
			vm.walkTo(1169, 315);
			vm.enter(kGrave);
		}
		break;
	case 4: // Look or go down the service cul-de-sac.
	case 5: // Look or walk towards the cemetery entrance.
	case 8: // Follow the other path to the service cul-de-sac.
		if (look) {
			if (spot == 5) {
				// The original only mentions Ernie waiting after he has left.
				const bool waiting = vm._restoredContent ? flags[kMetErnie] && !flags[kLuanneLeft] : flags[kLuanneLeft];
				vm.say(10, !flags[kVisitedEntrance] ? 0 : waiting && roll < 50 ? 1 : 2);
			} else if (!flags[kVisitedGallery]) {
				vm.say(8, 0);
			} else {
				vm.say(8, 1 + vm.chapter1Variant(kSeenGallery, 2, roll < 65 ? 0 : 1));
			}
		} else if (spot == 5) {
			vm.walkTo(0, 591, 5);
			if (!flags[kVisitedEntrance])
				vm.say(9, 0);
			vm.enter(kCemeteryEntrance);
		} else {
			vm.walkTo(442, 519, 0);
			vm.animate(11);
			vm.enter(kGallery);
		}
		break;
	case 6: { // Read or examine Ingemar Holmgren's grave.
		// The Windows game never sets the flag for the replies about the ghost.
		const bool ghost = vm._restoredContent && flags[kTranslatedManual];
		if (!look) {
			vm.say(12, ghost);
		} else {
			if (!flags[kReadHolmgren] || roll < 20) {
				vm.walkTo(1313, 421, 1);
				vm._animation = 15;
			}
			vm.say(11, ghost);
			vm._animation = -1;
			flags[kReadHolmgren] = 1;
		}
		break;
	}
	case 7: // Look or walk towards the far end of the cemetery.
		if (look) {
			if (!flags[kSeenFarCemetery] || roll < 20)
				vm.say(17, 0);
			else if (roll < 50)
				vm.say(17, 1);
			else if (roll < 70)
				vm.speak(18000);
			else
				vm.say(17, 2);
		} else if (flags[kSeenFarCemetery] && roll < 75) {
			vm.say(16, roll < 40 ? 1 : 2);
		} else {
			if (!flags[kSeenFarCemetery])
				vm.speak(5000);
			vm.walkTo(1649, 301, 1);
			vm.say(16, flags[kSeenFarCemetery] ? 3 : 0);
			vm.walkTo(1579, 317, 5);
			flags[kSeenFarCemetery] = 1;
		}
		break;
	}
}

Verb Scene1010::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && spot == 7)
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

uint Scene1010::exitDirection(const RunawayEngine &, byte spot, bool, bool &turn) const {
	static const byte arrows[] = {0, 9, 7, 7, 5, 6, 1, 1, 3};
	turn = spot == 1;
	return spot < ARRAYSIZE(arrows) ? arrows[spot] : 0;
}

ItemCaption Scene1010::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	uint target = spot;
	uint action = item;
	if (spot <= 4 || spot == 8) {
		target = 9;
		action = 20;
	} else if (spot == 6 && item != kManual) {
		action = 20;
	}
	return vm._strings.caption(3, roomNumber(kCemeteryPath), target, action);
}

void Scene1010::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{11, 5, 0}, {11, 12, 0}, {11, 18, 0},
		{12, 4, 0}, {12, 10, 0}, {12, 17, 0}, {12, 21, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene1010::advanceCemeteryPath(RunawayEngine &vm) {
	// In the distance the raven has separate poses on the headstone and slab.
	switch (vm._npcFrame) {
	case 0:
	case 75: {
		static const byte headstone[] = {1, 20, 51, 38, 58};
		static const byte slab[] = {76, 108, 96, 114};
		const uint pose = vm._random.getRandomNumber(99);
		if (vm._npcFrame == 0 && pose < ARRAYSIZE(headstone))
			vm._npcFrame = headstone[pose];
		else if (vm._npcFrame == 75 && pose < ARRAYSIZE(slab))
			vm._npcFrame = slab[pose];
		break;
	}
	case 18:
	case 36:
	case 49:
	case 56:
	case 137:
		vm._npcFrame = 0;
		break;
	case 94:
	case 106:
	case 112:
		vm._npcFrame = 75;
		break;
	default:
		++vm._npcFrame;
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
