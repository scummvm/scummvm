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

class Scene3050 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"SHACK", {578, 427}, {655, 400}, 301, 302, 0, 0, 1, 4, "ENTER THE #"},
	{"PATH", {413, 328}, {470, 270}, 303, 304, 0, 3, 4, 4, "LEAVE THE COVE"},
	{"SAND TURTLE", {584, 580}, {460, 580}, 305, 306, 0, 0, 1, 2, "DESTROY #"},
	{"KNIFE", {272, 441}, {360, 420}, 307, 308, 0, 1, 1, 3, nullptr},
	{"KAI", {1044, 432}, {990, 410}, 309, 310, 0, -1, 1, 3, nullptr},
	{"MOTORBOAT", {0, 394}, {0, 394}, 311, 312, 0, -1, 1, 4, nullptr},
	{"PLASTIC BOTTLE", {679, 423}, {680, 412}, 313, 314, -1, 1, 1, 2, nullptr},
	{"SHARK TEETH", {0, 0}, {640, 140}, 315, 316, 0, 0, 1, 2, nullptr},
	{"HAMMOCK", {0, 0}, {970, 410}, 317, 318, 0, 0, 1, 2, "LIE DOWN IN THE HAMMOCK"},
	{"PIECE OF ROPE", {570, 396}, {575, 385}, 319, 320, -1, 0, 1, 2, nullptr},
	{"SURFBOARD", {0, 0}, {770, 415}, 328, 329, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kMetalDetector, 3, 321, nullptr}, // Search the sand turtle with the metal detector.
	{kTurtleShell, 3, 327, "PUT # ON @"}, // Put the turtle shell on the sand turtle.
	{kLittleDemon, 4, 330, "GIVE # TO @"}, // Give Knife Little Demon.
	{kPignonPhoto, 4, 325, "SHOW # TO @"}, // Show Knife the photo of Pignon.
	{kBeerBottle, 4, 326, "GIVE # TO @"}, // Give Knife the beer bottle.
	{kSouvenir, 4, 334, "SHOW # TO @"}, // Show Knife the souvenir photo.
	{kCoordinates, 4, 331, "GIVE # TO @"}, // Give Knife the coordinates.
	{kDoctoredPhoto, 4, 325, "SHOW # TO @"}, // Show Knife the doctored photo.
	{kPignonPhoto, 5, 325, "SHOW # TO @"}, // Show Kai the photo of Pignon.
	{kAolani, 5, 333, "GIVE # TO @"}, // Give Kai Aolani.
	{kBeerBottle, 5, 326, "GIVE # TO @"}, // Give Kai the beer bottle.
	{kSouvenir, 5, 334, "SHOW # TO @"}, // Show Kai the souvenir photo.
	{kBogusLeg, 5, 322, "GIVE # TO @"}, // Give Kai the bogus leg.
	{kCoordinates, 5, 324, "GIVE # TO @"}, // Give Kai the coordinates.
	{kGPS, 5, 323, "GIVE # TO @"}, // Give Kai the GPS.
	{kDoctoredPhoto, 5, 325, "SHOW # TO @"}, // Show Kai the doctored photo.
	{kMetalDetector, 8, 332, "THROW # AT SHARK TEETH"}, // Throw the metal detector at the shark teeth.
	{kSteelCable, 8, 332, "THROW # AT SHARK TEETH"}, // Throw the steel cable at the shark teeth.
	{kToolBox, 8, 332, "THROW # AT SHARK TEETH"} // Throw the toolbox at the shark teeth.
};

const Response kResponses[] = {
	{324, 24}, // Give Kai the coordinates.
	{326, 26}, // Offer Knife or Kai the beer bottle.
	{327, 27}, // Put the turtle shell on the sand turtle.
	{330, 28}, // Give Knife Little Demon.
	{331, 29}, // Give Knife the coordinates.
	{334, 25} // Show Knife or Kai the souvenir photo.
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kAnimation},
	{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kMask}, {18, RoomGraphic::kMask}, {19, RoomGraphic::kPatch},
	{20, RoomGraphic::kPatch}, {21, RoomGraphic::kAnimation}, {23, RoomGraphic::kPatch},
	{24, RoomGraphic::kAnimation}, {26, RoomGraphic::kMask}, {27, RoomGraphic::kPatch}, {28, RoomGraphic::kPatch}
};

static const Scene3050 kSurferCoveScene;

const Room kScene3050 = {
	kSurferCove, 1124, 728, 29, {100, 0, 100, 128},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 0, 80, kSurferCoveScene
};

void Scene3050::init(RunawayEngine &vm, bool) const {
	if (!vm.flag(kKnifeRiding))
		vm._npcFrame = 246;
}

void Scene3050::enter(RunawayEngine &vm, uint entry) const {
	vm._facing = 5;
	vm.setFlag(kVisitedSurfers);
	switch (entry) {
	case 3050:
		vm._position = Common::Point(584, 580);
		break;
	case 3051:
		if (!vm.flag(kMetKnife)) {
			vm._position = Common::Point(526, 242);
			vm.approach(481, 249, 4);
			vm.say(0);
			vm.approach(272, 441, 1);
			vm.say(80);
			vm.goTo(3060);
		} else {
			vm._position = Common::Point(413, 328);
			vm._facing = 4;
			vm.approach(580, 460, 3);
		}
		break;
	case 3052:
		vm._position = Common::Point(0, 394);
		vm._facing = 3;
		vm.approach(260, 480, 3);
		break;
	case 3054:
		vm._position = Common::Point(272, 441);
		vm._facing = 1;
		if (vm.flag(kAskedMotorboat) && vm.flag(kHeardBroncoTrick) && !vm.flag(kKnowsTrap)) {
			vm.say(80, 52);
			vm.setFlag(kKnowsTrap);
		}
		break;
	case 3055:
		vm._position = Common::Point(1044, 432);
		vm._facing = 7;
		if (vm.flag(kAskedHut) == 1) {
			vm.approach(995, 525, 4);
			vm.say(30, 10);
			vm.changeFlag(kAskedHut, 2);
		}
		break;
	case 3053: case 3056:
		vm._position = Common::Point(578, 427);
		vm._facing = 7;
		if (entry == 3056) {
			vm.animate(13, 13, 13);
			vm.say(0, 4);
		}
		vm.animate(13, 14, 74);
		vm.setPosition(578, 427, 5);
		if (entry == 3053)
			break;
		vm.say(0, 5);
		vm.approach(787, 422, 1);
		vm.say(0, 2);
		vm.reach(4, 0);
		vm.receive(kGPS, 0, 3);
		vm.approach(787, 422, 4);
		vm.say(0, 1);
		break;
	}
}

void Scene3050::advance(RunawayEngine &vm) const {
	if (!vm.flag(kKnifeRiding) && ++vm._npcFrame == 412)
		vm._npcFrame = 1;
	if (vm._overlayFrame && ++vm._overlayFrame > 181)
		vm._overlayFrame = 0;
}

void Scene3050::draw(RunawayEngine &vm) const {
	const uint tick = vm._roomTime / 60;
	const bool inFront = vm._position.y > 410;
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (vm._entry == 3056 && !vm.has(kGPS))
		vm.drawGraphic(27);
	else if (vm.has(kGPS))
		vm.drawGraphic(28);
	if (vm.flag(kTookTalc))
		vm.drawGraphic(19);
	if (vm.flag(kTookRope))
		vm.drawGraphic(20);
	if (inFront) {
		vm.drawGraphic(9, vm.flag(kKnifeRiding));
		vm.drawGraphic(7, vm._npcFrame);
	}
	vm.drawGraphic(5, vm.flag(kKaiInHut) ? 0 : 1 + tick % 33);
	// The curtain keeps swinging after Brian steps out of the hut.
	uint curtain = vm._overlayFrame;
	if (bank == 11 && frame >= 18)
		curtain = frame;
	else if (bank == 13 && frame >= 14)
		curtain = 81 + frame;
	vm.drawGraphic(21, curtain);
	vm.drawGraphic(23);
	if (bank == 11 || bank == 13 || bank == 24)
		vm.drawGraphic(bank, frame);
	else
		vm.drawBrian();
	if (vm._position.y < 270)
		vm.drawGraphic(18);
	if (!inFront) {
		vm.drawGraphic(9, vm.flag(kKnifeRiding));
		vm.drawGraphic(7, vm._npcFrame);
	}
	vm.drawGraphic(15, tick);
	vm.drawGraphic(4, 0, 0, 64 - vm._camera.y / 2);
	if (vm.walkZone(vm._position) == 16)
		vm.drawGraphic(26);
}

uint Scene3050::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 11 || vm._animation == 13)
		return 80;
	return kAnimationFrameTime;
}

void Scene3050::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{11, 8, 578, 427, {6}},
		{11, 4, 600, 427, {12, 20, 30, 38}},
		{13, 4, 600, 427, {28, 35, 41, 45}},
		{13, 8, 578, 427, {52, 58, 62}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{24, 75, 166, 1}, {24, 128, 167, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void Scene3050::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 13 && vm._animationLast == 74)
		vm._overlayFrame = 156;
}

int Scene3050::actorHeight(const RunawayEngine &, Common::Point p) const {
	return p.y < 450 ? 200 + (p.y - 427) * 15 / 23 : 215 + (p.y - 450) * 3 / 10;
}

Common::U32String Scene3050::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 7 && vm.flag(kSawPlasticBottle))
		return vm._strings.translate("TALCUM POWDER");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene3050::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (vm.flag(kKnifeRiding) && id == 4)
		return 0;
	if (id == 5 || id == 9)
		return vm.flag(kKaiInHut) ? 9 : 5;
	if (id == 7 && vm.flag(kTookTalc))
		return 1;
	if (id == 10 && vm.flag(kTookRope))
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene3050::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 1 && vm.flag(kKnifeRiding) && vm.flag(kVisitedKoala) && !vm.has(kGPS)) ||
			id == 2 || (id == 6 && vm.flag(kVisitedBoat));
}

const char *Scene3050::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 6) {
		if (vm.flag(kSawMotorboat))
			return use ? "GO TO THE MINIATURE DOCK" : "LOOK TOWARDS THE MINIATURE DOCK";
		return use ? "GO TO THE END OF THE COVE" : "LOOK TOWARDS THE END OF THE COVE";
	}
	if (use && id == 9 && vm.flag(kTriedHammock))
		return "LIE DOWN FOR A SNOOZE";
	return nullptr;
}

bool Scene3050::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the shack.
		// The original can mention Little Demon's new home before the GPS exchange.
		if (!vm.flag(kVisitedKoala))
			vm.say(1, vm.randomVariant(2));
		else if (vm.has(kGPS))
			vm.say(1, vm.randomVariant(2) * 2);
		else
			vm.say(1);
		break;
	case 302: // Enter the shack.
		if (!vm.flag(kKnifeRiding))
			vm.say(2, vm.randomVariant(2));
		else if (vm.has(kGPS))
			vm.say(2, 4);
		else {
			if (!vm.skippingExit())
				vm.say(2, vm.flag(kVisitedKoala) ? 3 : 2);
			vm.approach(578, 427, 0);
			vm.animate(11, 0, 39);
			vm.goTo(3210);
		}
		break;
	case 303: // Look at the path.
		vm.say(3, vm.randomVariant(2));
		break;
	case 304: // Leave the cove.
		vm.approach(413, 328, 0);
		vm.goTo(3160);
		break;
	case 305: // Look at the sand turtle.
		if (!vm.flag(kVisitedKoala))
			vm.say(5, vm.randomVariant(2));
		else if (!vm.flag(kSawSandTurtle)) {
			vm.say(5, 2);
			vm.setFlag(kSawSandTurtle);
		} else
			vm.say(5, vm.randomVariant(3));
		break;
	case 306: // Destroy the sand turtle.
		vm.say(6, vm.randomVariant(2));
		break;
	case 307: // Look at Knife.
		vm.say(7, vm.randomVariant(2));
		break;
	case 308: // Talk to Knife.
		vm.say(80, vm.flag(kMetKnife) ? 10 : 0);
		vm.goTo(3060);
		break;
	case 309: // Look at Kai.
		vm.say(9, vm.randomVariant(2));
		break;
	case 310: // Talk to Kai.
		if (!vm.flag(kMetKai))
			vm.say(10);
		vm.approach(1044, 432, 7);
		vm.goTo(3067);
		break;
	case 311: // Look towards the dock.
		vm.say(11, vm.flag(kSawMotorboat) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawMotorboat);
		break;
	case 312: // Go to the dock.
		if (!vm.flag(kVisitedBoat)) {
			if (!vm.flag(kSawMotorboat)) {
				vm.say(11);
				vm.setFlag(kSawMotorboat);
			}
			vm.say(12);
		}
		vm.approach(0, 394, 0xff);
		vm.goTo(3130);
		break;
	case 313: // Inspect the bottle of talcum powder.
		if (!vm.flag(kSawPlasticBottle)) {
			vm.approach(679, 423, 0);
			vm.moveHead(RunawayHeadMovement::kDown, 2);
			vm.changeFlag(kSawPlasticBottle);
		}
		vm.say(13);
		break;
	case 314: // Take the talcum powder.
		if (!vm.flag(kSawPlasticBottle)) {
			vm.moveHead(RunawayHeadMovement::kDown, 2);
			vm.say(13);
			vm.delay(1000);
		}
		vm.sayGlobal(18, vm.randomVariant(3));
		vm.reach(4, 0);
		vm.changeFlag(kTookTalc);
		vm.receive(kTalc, 14, 0);
		break;
	case 315: // Look at the shark teeth.
		vm.say(15, vm.randomVariant(3));
		break;
	case 316: // Take the shark teeth.
		vm.say(16, vm.randomVariant(2));
		break;
	case 317: // Look at the hammock.
		vm.say(17, vm.randomVariant(2));
		break;
	case 318: // Lie down in the hammock.
		if (!vm.flag(kTriedHammock)) {
			vm.say(18);
			vm.setFlag(kTriedHammock);
		} else if (vm.randomVariant(2))
			vm.say(18, 1);
		else
			vm.sayGlobal(4);
		break;
	case 319: // Look at the piece of rope.
		if (!vm.flag(kSawRope)) {
			vm.approach(570, 396, 0);
			vm.moveHead(RunawayHeadMovement::kDown, 2);
			vm.changeFlag(kSawRope);
		}
		vm.say(19);
		break;
	case 320: // Take the rope.
		vm.say(20);
		vm.approach(570, 396, 0);
		vm.reach(4, 0);
		vm.changeFlag(kTookRope);
		vm.receive(kRope, 20, 1);
		break;
	case 321: // Search the sand turtle with the metal detector.
		if (!vm.flag(kHeardAboutLeg)) {
			if (vm.restoredContentEnabled() && vm.randomVariant(2))
				vm.say(21);
			else
				vm.say(18, 1);
			break;
		}
		if (vm.flag(kDugTurtle)) {
			vm.say(21, 6);
			break;
		}
		vm.getIdea();
		vm.say(21, 1);
		vm.approach(584, 580, 7);
		if (vm.restoredContentEnabled()) {
			vm.animate(24, 0, 134, true);
			vm.say(21, 2);
			vm.animate(24, 135, 169, true);
			vm.say(21, 3);
			vm.animate(24, 170, 215, true);
			vm.say(21, 4);
		} else {
			vm.animate(24, 0, 215);
		}
		vm.changeFlag(kDugTurtle);
		vm.receive(kBogusLeg, 21, 5);
		vm.setPosition(584, 580, 4);
		break;
	case 322: // Give Kai the bogus leg.
		if (!vm.flag(kAskedHut)) {
			vm.say(22, vm.flag(kTriedLeg) ? vm.randomVariant(2) : 0);
			vm.setFlag(kTriedLeg);
		} else if (!vm.flag(kVisitedGraves)) {
			vm.say(22, vm.flag(kTriedLeg) < 2 ? 2 : 1 + vm.randomVariant(3));
			vm.setFlag(kTriedLeg, 2);
		} else {
			vm.approach(1044, 432, 7);
			vm.goTo(3066);
		}
		break;
	case 323: // Give Kai the GPS.
		vm.say(23, vm.flag(kVisitedGraves));
		break;
	case 325: // Show Knife or Kai the photo of Pignon.
		vm.sayGlobal(10);
		break;
	case 328: // Look at the surfboard.
		vm.say(31, vm.randomVariant(2));
		break;
	case 329: { // Take the surfboard.
		const uint roll = vm.randomVariant(100);
		if (roll < 66)
			vm.say(32, roll < 33 ? 0 : 1);
		else
			vm.sayGlobal(32, vm.randomVariant(2));
		break;
	}
	case 332: // Throw a heavy item at the shark teeth.
		vm.sayGlobal(1);
		break;
	case 333: // Give Kai Aolani.
		if (!vm.flag(kAskedAboutGrandpa)) {
			vm.sayGlobal(10);
		} else if (vm.flag(kAskedHut)) {
			vm.say(30, 11);
		} else {
			vm.say(30);
			vm.approach(1044, 432, 7);
			vm.goTo(3065);
		}
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
