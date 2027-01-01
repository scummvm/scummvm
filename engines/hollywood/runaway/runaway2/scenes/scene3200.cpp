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

#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene3200 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void adjustCamera(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1 || id == 2; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"PATH", {61, 539}, {2, 598}, 301, 302, 0, 3, 4, 4, "RETURN TO THE HIGHWAY"},
	{"HUT", {445, 353}, {600, 325}, 303, 304, 0, 0, 4, 4, "ENTER THE HUT"},
	{"GRAVES", {0, 0}, {1524, 391}, 305, 306, 0, 0, 1, 2, "DESECRATE GRAVES"},
	{"GRAVE OF KAI'S GRANDFATHER", {1390, 413}, {1390, 413}, 307, 308, 1, 0, 1, 2, "DESECRATE THE GRAVE OF KAI'S GRANDFATHER"},
	{"GIANT TIKI", {0, 0}, {73, 368}, 309, 310, 0, 0, 1, 2, "MOVE THE GIANT TIKI"},
	{"HEAD", {0, 0}, {806, 484}, 311, 312, 0, 0, 1, 2, nullptr},
	{"HEAD", {0, 0}, {1244, 439}, 313, 314, 0, 0, 1, 2, nullptr},
	{"JUNGLE", {0, 0}, {123, 347}, 315, 316, 0, 0, 1, 4, "HEAD INTO THE JUNGLE"},
	{"JUNGLE", {0, 0}, {1850, 518}, 317, 318, 0, 0, 1, 4, "HEAD INTO THE JUNGLE"}
};

const ItemAction kItems[] = {
	{kMetalDetector, 3, 319, nullptr}, // Search the graves with the metal detector.
	{kAolani, 3, 326, "BURY AOLANI"}, // Bury Aolani among the graves.
	{kTurtleShell, 3, 320, nullptr}, // Dig at the graves with the turtle shell.
	{kMetalDetector, 4, 321, nullptr}, // Scan the grave of Kai's grandfather.
	{kAolani, 4, 326, "BURY AOLANI"}, // Bury Aolani in the grave of Kai's grandfather.
	{kTurtleShell, 4, 322, "DESECRATE @ WITH THE VALUABLE HELP OF #"}, // Dig up the grave of Kai's grandfather with the turtle shell.
	{kMetalDetector, 5, 323, nullptr}, // Scan the giant tiki with the metal detector.
	{kMetalDetector, 6, 323, nullptr}, // Scan the left head with the metal detector.
	{kMetalDetector, 7, 323, nullptr} // Scan the right head with the metal detector.
};

const Response kResponses[] = {
	{307, 7}, // Look at the grave of Kai's grandfather.
	{321, 21}, // Scan the grave of Kai's grandfather.
	{326, 26} // Bury Aolani.
};

void searchGraves(RunawayEngine &vm) {
	if (vm.flag(kFoundGrave) || !vm.flag(kHeardAboutBurial)) {
		vm.sayGlobal(174);
		return;
	}
	if (!vm.flag(kAskedGrimarium)) {
		vm.say(19);
		return;
	}

	vm.approach(vm.position().x, vm.position().y, 4);
	vm.getIdea();
	vm.say(19, 1);
	vm.approach(1703, 511, 0);
	vm.animate(15, 0, 165);
	vm.say(19, 2);
	vm.approach(1524, 391, 0);
	vm.animate(17, 0, 165);
	vm.say(19, 3);
	vm.approach(1390, 413, 0);
	vm.animate(19, 0, 103);
	vm.animate(19, 104, 165, true);
	vm.say(19, 4);
	vm.say(19, 5);
	vm.changeFlag(kFoundGrave);
}

void digUpBook(RunawayEngine &vm) {
	vm.say(22);
	vm.approach(1390, 413, 0);
	vm.moveHead(RunawayHeadMovement::kDown, 1);
	vm.say(22, 1);
	vm.animate(21, 0, 74);
	vm.say(22, 9);
	vm.animate(21, 85, 114);

	// The camera turns away while Brian digs. Only the sound and his comments continue.
	vm.animate(21, 115, 131, true);
	vm.panTo(109, 0, 2400);
	vm.delay(500);
	vm.effect(160);
	vm.delay(9000);
	vm.say(22, 2);
	vm.effect(161);
	vm.delay(2300);
	vm.say(22, 3);
	vm.effect(162);
	vm.delay(1000);
	vm.say(22, 4);
	vm.effect(163);
	vm.delay(4500);
	vm.effect(164);
	vm.delay(650);
	vm.say(22, 5);
	vm.effect(165);
	vm.delay(2000);
	vm.say(22, 10);
	vm.changeFlag(kDugGrave);
	vm.animate(21, 133, 162, true);
	vm.panTo(720, 0, 2400);
	vm.say(22, 6);
	vm.animate(21, 163, 185);
	vm.queueTake(kTurtleShell);
	vm.receive(kSpellBook, 22, 7);
	vm.setPosition(1390, 413, 4);
	vm.say(22, 8);
	vm.approach(1350, 450, 5);
	vm.goTo(3181);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kPatch}, {7, RoomGraphic::kMask},
	{8, RoomGraphic::kMask}, {9, RoomGraphic::kMask}, {10, RoomGraphic::kMask}, {11, RoomGraphic::kPatch},
	{12, RoomGraphic::kPatch}, {13, RoomGraphic::kPatch}, {14, RoomGraphic::kPatch},
	{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kAnimation}, {19, RoomGraphic::kAnimation},
	{21, RoomGraphic::kAnimation}, {23, RoomGraphic::kMask}, {24, RoomGraphic::kPatch}
};

static const Scene3200 kGravesScene;

const Room kScene3200 = {
	kGraves, 1852, 600, 25, {0, 0, 828, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 60, kGravesScene
};

void Scene3200::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 3201) {
		vm._position = Common::Point(445, 353);
		vm._facing = 5;
		vm.approach(391, 395, 5);
	} else if (!vm.flag(kVisitedGraves)) {
		vm._position = Common::Point(0, 599);
		vm._facing = 1;
		vm.approach(201, 510, 1);
		vm.say(0);
		vm.say(0, 1);
		vm.setFlag(kVisitedGraves);
	} else {
		vm._position = Common::Point(115, 580);
		vm._facing = 1;
		vm.approach(253, 510, 1);
	}
}

void Scene3200::advance(RunawayEngine &vm) const {
	// The verbs on the three carvings change independently every four seconds.
	if (++vm._npcHold >= 67) {
		vm._npcHold = 0;
		vm._graveActions.lever = vm.randomVariant(2);
		vm._graveActions.heads[0] = vm.randomVariant(5);
		vm._graveActions.heads[1] = vm.randomVariant(5);
	}
}

void Scene3200::adjustCamera(RunawayEngine &vm) const {
	// Centering Brian on the last grave would put the vine over the detector animation.
	vm._camera = Common::Point(CLIP<int>(vm._position.x - 300, 0, 1252) * vm._room->cameraLimits.right / 1252, 0);
}

void Scene3200::draw(RunawayEngine &vm) const {
	const byte zone = vm.walkZone(vm._position);
	if (vm.flag(kDugGrave))
		vm.drawGraphic(24);
	if (vm._position.y >= 418)
		vm.drawGraphic(11);
	if (vm._position.y >= 458)
		vm.drawGraphic(12);
	if (vm._position.y >= 444) {
		vm.drawGraphic(13);
		vm.drawGraphic(14);
	}
	vm.drawActor();
	if (vm._position.y < 418)
		vm.drawGraphic(11);
	if (vm._position.y < 458)
		vm.drawGraphic(12);
	if (vm._position.y < 444) {
		vm.drawGraphic(13);
		vm.drawGraphic(14);
	}
	if (zone == 1)
		vm.drawGraphic(23);
	if (zone == 2 || zone == 11)
		vm.drawGraphic(7);
	if (zone == 10 || (zone == 14 && vm._position.y <= 508))
		vm.drawGraphic(8);
	if (zone == 18 || (zone == 17 && vm._position.y <= 453))
		vm.drawGraphic(9);
	if ((zone == 3 || zone == 4 || zone == 5 || zone == 8) && vm._position.y < 483)
		vm.drawGraphic(10);
	vm.drawGraphic(4, 0, 60 - vm._camera.x / 5);
	vm.drawGraphic(6, 0, 624 - vm._camera.x / 2);
	vm.drawGraphic(5, 0, 828 - vm._camera.x);
}

void Scene3200::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const AnimationCue cues[] = {
		{15, 74, 166, 1}, {17, 74, 166, 1}, {19, 74, 167, 1},
		{21, 88, 145, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene3200::actorHeight(const RunawayEngine &, Common::Point p) const {
	if (p.y <= 400 && p.x > 650)
		return 145 + (p.y - 400) * 35 / 13;
	return 145 + (p.y - 400) * 255 / 199;
}

byte Scene3200::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 4 && !vm.flag(kFoundGrave))
		return 3;
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene3200::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (!use && (id == 8 || id == 9))
		return "LOOK TOWARDS THE JUNGLE";
	if (use && id == 5 && vm._graveActions.lever)
		return "MOVE THE LEVER ON THE TIKI";
	if (use && (id == 6 || id == 7)) {
		static const char *const verbs[] = {
			"MOVE THE HEAD", "KICK THE HEAD", "ROLL THE HEAD", "PLAY SOCCER WITH THE HEAD", "TAKE THE HEAD"
		};
		return verbs[vm._graveActions.heads[id - 6]];
	}
	return nullptr;
}

bool Scene3200::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the path.
		vm.say(1);
		if (!vm.flag(kSawGravePath) || !vm.randomVariant(5))
			vm.say(1, 1);
		vm.setFlag(kSawGravePath);
		break;
	case 302: // Return to the highway.
		vm.approach(61, 539, 0xff);
		vm.goTo(3160);
		break;
	case 303: // Look at the hut.
		vm.say(3, vm.randomVariant(2));
		break;
	case 304: // Enter the hut.
		if (!vm.flag(kVisitedHut) && !vm.flag(kKaiInHut))
			vm.say(4);
		vm.approach(445, 353, 0);
		vm.goTo(3180);
		break;
	case 305: // Inspect the graves.
		if (!vm.flag(kSawGraves)) {
			vm.say(5);
			vm.say(5, 1);
			vm.setFlag(kSawGraves);
		} else {
			vm.say(5, vm.flag(kHeardAboutBurial) ? 2 + vm.randomVariant(2) : 0);
		}
		break;
	case 306: // Disturb the graves.
		if (!vm.flag(kHeardAboutBurial)) {
			vm.say(6, vm.flag(kTriedGraves) ? vm.randomVariant(2) : 0);
			vm.setFlag(kTriedGraves, 1);
		} else if (vm.flag(kFoundGrave)) {
			vm.say(6, 4);
		} else {
			vm.say(6, vm.flag(kTriedGraves) < 2 ? 2 : 2 + vm.randomVariant(2));
			vm.setFlag(kTriedGraves, 2);
		}
		break;
	case 308: // Dig up the grave of Kai's grandfather.
		vm.say(8, vm.randomVariant(2));
		break;
	case 309: // Inspect the giant tiki.
		vm.say(9, vm.randomVariant(2));
		break;
	case 310: // Move the giant tiki or its lever.
		if (vm.graveActions().lever)
			vm.say(10);
		else
			vm.sayGlobal(6);
		break;
	case 311: // Look at the left head.
		vm.say(11, vm.randomVariant(5) ? vm.randomVariant(2) : 2);
		break;
	case 313: // Look at the right head.
		if (!vm.randomVariant(5))
			vm.say(11, 2);
		else if (vm.randomVariant(2))
			vm.say(11, 1);
		else
			vm.say(13);
		break;
	case 312: // Move or take the left head.
	case 314: // Move or take the right head.
		switch (vm.graveActions().heads[action == 312 ? 0 : 1]) {
		case 0: vm.sayGlobal(12); break;
		case 1: vm.say(12); break;
		case 2: vm.sayGlobal(6); break;
		case 3: vm.say(14); break;
		case 4: vm.sayGlobal(5); break;
		default: break;
		}
		break;
	case 315: // Look into the jungle on the left.
		vm.say(15, vm.randomVariant(2));
		break;
	case 316: // Enter the jungle on the left.
	case 318: // Enter the jungle on the right.
		vm.say(16, vm.flag(kTriedJungle) ? vm.randomVariant(2) : 0);
		vm.setFlag(kTriedJungle);
		break;
	case 317: // Look into the jungle on the right.
		vm.say(17);
		break;
	case 319: // Search the graves with the metal detector.
		searchGraves(vm);
		break;
	case 320: // Dig at the graves with the turtle shell.
		vm.say(20, vm.flag(kFoundGrave) ? 2 : vm.flag(kHeardAboutBurial));
		break;
	case 322: // Dig up the grave of Kai's grandfather with the turtle shell.
		digUpBook(vm);
		break;
	case 323: // Scan the giant tiki or a head with the metal detector.
		if (vm.flag(kAskedGrimarium) && !vm.flag(kFoundGrave))
			vm.say(23);
		else
			vm.sayGlobal(174);
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
