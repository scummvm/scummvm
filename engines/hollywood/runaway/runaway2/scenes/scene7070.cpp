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

class Scene7070 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void updateAmbient(RunawayEngine &vm, uint elapsed) const override;
	void adjustCamera(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	int speechPose(uint animation, uint frame) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"STATUE'S MOUTH", {525, 467}, {329, 271}, 301, 302, 0, 1, 4, 4, "LEAVE THE STATUE"},
	{"GALLERY", {1446, 336}, {1461, 326}, 303, 304, 0, 0, 4, 4, "CROSS THE GALLERY"},
	{"HAT", {416, 497}, {342, 438}, 305, 306, 0, 1, 1, 2, nullptr},
	{"WHIP", {282, 555}, {248, 528}, 307, 308, 1, 1, 1, 2, nullptr},
	{"LEATHER BAG", {316, 549}, {316, 516}, 309, 310, 1, 1, 1, 2, "OPEN #"},
	{"LARGE BALL OF STONE", {}, {318, 496}, 311, 312, 0, 0, 1, 2, "MOVE LARGE BALL"},
	{"LEGS", {}, {415, 496}, 313, 314, 0, 0, 1, 2, "GET LEG"},
	{"ARM", {}, {248, 528}, 315, 316, 0, 0, 1, 2, nullptr},
};

const ItemAction kItems[] = {
	{kWhip, 7, 318, "KILL OFF THE POOR WRETCH WITH THE WHIP"}, // Use the whip on the man's legs.
	{kWhip, 8, 318, "KILL OFF THE POOR WRETCH WITH THE WHIP"}, // Use the whip on the man's arm.
	{kStenchazol, 8, 319, "RETURN SNAKE REPELLENT TO THE POOR WRETCH"}, // Return the Stenchazol to the trapped man.
	{kAdelina, 3, 320, "LEAVE SPIDER UNDER THE HAT"}, // Leave Adelina under the hat.
	{kStrongBag, 3, 317, "PUT THE HAT IN THE BAG"}, // Bag the hat or the spider underneath it.
};

void liftHat(RunawayEngine &vm) {
	if (vm.flag(kCaughtSpider)) {
		vm.say(6, vm.flag(kTriedHat) ? 8 + vm.randomVariant(2) : 8);
		vm.setFlag(kTriedHat);
		return;
	}
	if (!vm.flag(kLiftedHat)) {
		vm.say(6);
		vm.animate(19, 1, 18);
		vm.animate(19, 19, 45, true);
		vm.say(6, 1);
		vm.setPosition(416, 497, 7);
		vm.say(6, 2);
		vm.say(6, vm.flag(kVisitedColiseum) ? 4 : 3);
		vm.setFlag(kLiftedHat);
	} else if (vm.flag(kVisitedColiseum)) {
		if (!vm.flag(kTriedSpider)) {
			vm.say(6, 6);
			vm.say(6, 7);
			vm.setFlag(kTriedSpider);
		} else {
			vm.say(6, 6 + vm.randomVariant(2));
		}
	} else if (!vm.flag(kTriedHat) || vm.randomVariant(2)) {
		vm.say(6, 5);
		vm.setFlag(kTriedHat);
	} else {
		vm.sayGlobal(11);
	}
}

void catchSpider(RunawayEngine &vm) {
	if (!vm.flag(kLiftedHat) || vm.flag(kCaughtSpider)) {
		vm.say(17);
		return;
	}
	vm.say(17, 1);
	if (!vm.flag(kVisitedColiseum)) {
		vm.say(17, 2);
		return;
	}
	vm.approach(416, 497, 7);
	vm.say(17, 3);
	vm.animate(21, 1, 30);
	vm.queueTake(kStrongBag);
	vm.receive(kAdelina, 17, 4);
	vm.animate(21, 31, 36);
	vm.changeFlag(kCaughtSpider);
	vm.changeFlag(kTriedHat, 0);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kPatch}, {7, RoomGraphic::kPatch},
	{8, RoomGraphic::kPatch}, {9, RoomGraphic::kMask}, {10, RoomGraphic::kMask}, {11, RoomGraphic::kMask},
	{12, RoomGraphic::kPatch}, {13, RoomGraphic::kAnimation}, {15, RoomGraphic::kAnimation},
	{17, RoomGraphic::kAnimation}, {19, RoomGraphic::kAnimation}, {21, RoomGraphic::kAnimation},
	{23, RoomGraphic::kAnimation}, {25, RoomGraphic::kAnimation}, {27, RoomGraphic::kMask},
	{28, RoomGraphic::kAnimation}
};

static const Scene7070 kStatueMouthScene;

const Room kScene7070 = {
	kStatueMouth, 2616, 600, 30, {0, 0, 544, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 202, 80, kStatueMouthScene
};

void Scene7070::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 7071) {
		vm._position = Common::Point(1471, 326);
		vm._facing = 5;
		vm.approach(1446, 336, 5);
		return;
	}
	vm.setPosition(525, 467, 3);
	if (!vm.flag(kEnteredMouth)) {
		vm.animate(28, 0, 52);
		vm.say(0);
		vm.animate(28, 63, 68);
		vm.animate(23, 3, 49);
		vm.approach(525, 467, 5);
		vm.say(0, 1);
		vm.approach(457, 512, 7);
		vm.say(0, 2);
		vm.approach(457, 512, 4);
		vm.say(0, 3);
		vm.setFlag(kEnteredMouth);
	} else {
		vm.animate(23, 0, 49);
	}
}

void Scene7070::updateAmbient(RunawayEngine &vm, uint elapsed) const {
	if (!vm._inventory && vm._roomTime % 1000 < elapsed && !vm.randomVariant(5))
		vm.setFlag(kSawArm, !vm.flag(kSawArm));
}

void Scene7070::adjustCamera(RunawayEngine &vm) const {
	vm._camera = Common::Point(CLIP<int>(vm._position.x - 200, 0, 1164) * vm._room->cameraLimits.right / 1164, 0);
}

void Scene7070::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (!light)
		return;
	static const byte lights[][3] = {
		{100, 100, 100}, {30, 26, 30}, {29, 25, 29}, {28, 24, 28}, {27, 23, 27},
		{26, 22, 26}, {25, 21, 25}, {24, 21, 24}, {23, 20, 23}, {22, 19, 22},
		{21, 18, 21}, {20, 17, 20}, {19, 16, 19}, {18, 15, 18}, {17, 15, 17},
		{16, 14, 16}, {15, 13, 15}
	};
	if (light < ARRAYSIZE(lights))
		memcpy(params.light, lights[light], 3);
}

int Scene7070::speechPose(uint animation, uint frame) const {
	if (animation == 28 && frame == 52)
		return frame;
	return -1;
}

void Scene7070::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	if (vm.flag(kTookWhip))
		vm.drawGraphic(12);
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const bool lifted = (anim == 19 && frame >= 13 && frame <= 23) ||
			(anim == 21 && frame >= 19 && frame <= 30);
	vm.drawGraphic(17, lifted);
	vm.drawActor();
	const byte zone = vm.walkZone(vm._position);
	if (zone == 2)
		vm.drawGraphic(9);
	if (zone == 4)
		vm.drawGraphic(11);
	if (vm._position.x > 1145)
		vm.drawGraphic(10);
	if (vm._position.x > 1450)
		vm.drawGraphic(27);
	vm.drawGraphic(4, 0, (57 - vm._camera.x) * 2);
	vm.drawGraphic(5, 0, 300 - vm._camera.x);
	vm.drawGraphic(6, 0, (300 - vm._camera.x) * 2);
	vm.drawGraphic(vm._heldAnimation == 25 ? 8 : 7, 0, (544 - vm._camera.x) * 2);
}

void Scene7070::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{15, 1, 329, 0, {17, 26, 36, 44, 48, 54}},
		{23, 1, 329, 0, {7, 8, 17, 24, 32, 43, 44}},
		{25, 1, 1250, 200, {10, 24, 40}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{13, 9, 72, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene7070::actorHeight(const RunawayEngine &, Common::Point p) const {
	return 315 - (p.x - 381) * 140 / 1060;
}

void Scene7070::adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const {
	if (action == 304 && vm.flag(kVisitedGallery)) {
		walk.mode = 1;
		walk.facing = 1;
	}
	if ((action == 306 && (vm.flag(kLiftedHat) || vm.flag(kCaughtSpider))) ||
			(action == 307 && vm.flag(kSawWhip)) || (action == 309 && vm.flag(kSawLeatherBag)))
		walk.mode = 0;
	if (id == 1 || id == 3 || id == 4)
		walk.facing = 7;
}

byte Scene7070::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 4 && vm.flag(kTookWhip))
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene7070::canSkipExit(const RunawayEngine &vm, byte id) const {
	return id == 1 || (id == 2 && vm.flag(kVisitedGallery));
}

Combination Scene7070::itemAction(const RunawayEngine &vm, byte id) const {
	const Combination result = RunawayScene::itemAction(vm, id);
	if (result.action != 1 || result.caption)
		return result;

	if (id == 5 && vm._selected == kStenchazol) {
		return {vm.restoredAction(26), "RETURN SNAKE REPELLENT TO THE POOR WRETCH"};
	}
	return result;
}

const char *Scene7070::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (!use)
		return nullptr;
	if (id == 2 && vm.flag(kVisitedGallery) && vm.flag(kVisitedColiseum))
		return "GO TO THE TIKI TEMPLE";
	if (id == 3 && vm.flag(kLiftedHat) && !vm.flag(kCaughtSpider))
		return "TAKE THE TARANTULA OUT OF THE HAT";
	if (id == 5 && vm.flag(kTookStenchazol))
		return "LOOK AROUND IN THE LEATHER BAG";
	if (id == 8 && vm.flag(kSawArm))
		return "ARM WRESTLE WITH THE GUY HOLDING THE LARGE BALL";
	return nullptr;
}

const char *Scene7070::itemCaption(const RunawayEngine &vm, byte id) const {

	if (id == 3 && vm._selected == kStrongBag && vm.flag(kLiftedHat) && !vm.flag(kCaughtSpider))
		return "PUT THE SPIDER UNDER THE HAT INTO THE BAG";
	return nullptr;
}

bool Scene7070::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 26: // Return the Stenchazol to the leather bag.
		vm.sayGlobal(21, vm.randomVariant(2));
		break;
	case 301: // Look at the statue's mouth.
		vm.say(1, vm.flag(kRaisedCatwalk));
		break;
	case 302: // Leave the statue.
		vm.animate(15, 0, 68);
		vm.goTo(vm.flag(kRaisedCatwalk) ? 7043 : 7042);
		break;
	case 303: // Look down the gallery.
		vm.say(3, vm.flag(kVisitedGallery));
		break;
	case 304: // Cross the gallery.
		if (!vm.flag(kVisitedGallery)) {
			vm.say(4);
			vm.approach(1446, 336, 1);
		}
		if (!vm.skippingExit()) {
			vm.say(4, vm.flag(kVisitedGallery) ? 3 + vm.randomVariant(2) : 1);
			vm.animate(25, 1, 49);
			vm.panTo(892, 0, 1740);
		}
		if (!vm.flag(kVisitedGallery))
			vm.say(4, 2);
		vm.setFlag(kVisitedGallery);
		vm.goTo(7080);
		break;
	case 305: // Look at the hat.
		vm.say(5, vm.flag(kCaughtSpider) ? 2 : vm.flag(kLiftedHat));
		break;
	case 306: // Lift the hat or take the spider.
		liftHat(vm);
		break;
	case 307: // Look at the whip.
		vm.say(7, vm.flag(kSawWhip) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawWhip);
		break;
	case 308: // Take the whip.
		vm.say(8);
		vm.reach(4, 0);
		vm.changeFlag(kTookWhip);
		if (vm.restoredContentEnabled())
			vm.say(8, 1);
		vm.receive(kWhip, 8, 2);
		break;
	case 309: // Look at the leather bag.
		if (vm.flag(kTookStenchazol) && vm.randomVariant(2))
			vm.sayGlobal(19);
		else
			vm.say(9);
		vm.setFlag(kSawLeatherBag);
		break;
	case 310: // Open or search the leather bag.
		if (vm.flag(kTookStenchazol)) {
			if (vm.randomVariant(10) < 3) {
				vm.say(10, 3);
				vm.animate(13, 1, 24);
				vm.sayGlobal(19);
				vm.animate(13, 45, 62);
			} else {
				vm.sayGlobal(19);
			}
		} else {
			if (!vm.flag(kSawLeatherBag))
				vm.say(9);
			vm.say(10);
			vm.animate(13, 1, 24);
			vm.say(10, 1);
			vm.delay(1000);
			vm.receive(kStenchazol, 10, 2);
			vm.animate(13, 45, 62);
			vm.setFlag(kTookStenchazol);
		}
		break;
	case 311: // Look at the large stone ball.
	case 313: // Look at the legs.
	case 314: // Grab a leg.
	case 315: // Look at the arm.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 312: // Move the stone ball.
		switch (vm.flag(kTriedBoulder) ? vm.randomVariant(4) : 1) {
		case 0: vm.sayGlobal(12); break;
		case 1: vm.sayGlobal(6, vm.randomVariant(2)); break;
		case 2: vm.sayGlobal(5); break;
		case 3: vm.say(12); break;
		}
		vm.setFlag(kTriedBoulder);
		break;
	case 316: // Grab the arm or arm-wrestle the man.
		vm.say(16, vm.flag(kSawArm));
		break;
	case 317: // Bag the hat or the spider underneath it.
		catchSpider(vm);
		break;
	case 318: // Use the whip on the trapped man.
	case 319: // Return the Stenchazol to the trapped man.
		vm.say(action - 300);
		break;
	case 320: // Leave Adelina under the hat.
		vm.sayGlobal(21, vm.restoredContentEnabled() ? 2 + vm.randomVariant(2) : 3);
		break;
	default:
		return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
