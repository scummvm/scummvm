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

class Scene3150 final : public RunawayScene {
public:
	void startRoomSound(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canWalkToZone(const RunawayEngine &vm, byte zone) const override;
	void adjustWalkTarget(const RunawayEngine &vm, Common::Point &target) const override;
	void adjustWaypoint(RunawayWalkWaypoint &point, Common::Point from, Common::Point target) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"HAWAIIAN BAR", {551, 511}, {0, 0}, 314, 304, -1, 3, 4, 4, nullptr},
	{"BUCKING BRONCO", {770, 535}, {0, 0}, 315, 305, -1, -1, 4, 4, nullptr},
	{"BASEMENT ENTRANCE", {372, 477}, {0, 0}, 313, 303, -1, 3, 4, 4, nullptr},
	{"SHACK", {947, 425}, {890, 390}, 316, 306, 0, 3, 4, 4, nullptr},
	{"WOODEN STRUCTURE", {1040, 370}, {1065, 350}, 317, 310, 0, 3, 4, 4, nullptr},
	{"SEAFOOD KAHUNA", {227, 401}, {237, 396}, 311, 301, -1, -1, 4, 4, nullptr},
	{"VISITOR CENTER", {489, 354}, {465, 345}, 312, 302, 0, -1, 4, 4, nullptr},
	{"HAWAIIAN BAR", {732, 502}, {0, 0}, 314, 308, -1, 3, 4, 4, nullptr},
	{"BUCKING BRONCO", {758, 582}, {0, 0}, 315, 309, -1, 3, 4, 4, nullptr},
	{"WOODEN STRUCTURE", {1074, 326}, {1065, 350}, 317, 307, 0, 3, 4, 4, nullptr},
	{"MILITARY CAR", {86, 397}, {130, 350}, 318, 319, 0, 0, 4, 4, nullptr},
	{"HIGHWAY", {460, 333}, {300, 85}, 320, 321, 0, -1, 4, 4, nullptr}
};

static int beachHeight(int y, byte zone) {
	if (zone > 24)
		return (y + 112) / 17;
	if (y > 415)
		return MIN(45, 31 + (y - 415) * 14 / 85);
	if (y > 345)
		return 21 + (y - 345) / 7;
	return y > 295 ? 15 + (y - 295) * 3 / 25 : (y - 20) * 3 / 55;
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kMask}, {6, RoomGraphic::kMask}, {7, RoomGraphic::kMask},
	{8, RoomGraphic::kMask}, {9, RoomGraphic::kMask}, {10, RoomGraphic::kAnimation}, {12, RoomGraphic::kMask},
	{13, RoomGraphic::kMask}, {14, RoomGraphic::kAnimation}, {16, RoomGraphic::kMask}, {17, RoomGraphic::kPatch},
	{18, RoomGraphic::kPatch}, {19, RoomGraphic::kPatch}, {20, RoomGraphic::kPatch}, {21, RoomGraphic::kPatch},
	{22, RoomGraphic::kPatch}, {23, RoomGraphic::kAnimation}
};

static const Scene3150 kBeachScene;

const Room kScene3150 = {
	kBeach, 1600, 600, 25, {0, 0, 576, 0},
	kHotspots, ARRAYSIZE(kHotspots), nullptr, 0, nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kBeachScene
};

void Scene3150::startRoomSound(RunawayEngine &vm) const {
	RunawayScene::startRoomSound(vm);
	// The foreground masks restore parts of the doors and bronco from the background.
	const uint doors = vm.flag(kBasementOpen) ? 21 : vm.flag(kBrokeBoard) ? 20 : vm.flag(kCableOnBoard) ? 19 : 18;
	vm._graphics[doors].draw(vm._background, Common::Point());
	if (vm.flag(kBroncoFixed)) {
		vm._graphics[22].draw(vm._background, Common::Point());
		vm._graphics[17].draw(vm._background, Common::Point());
		vm._npcFrame = 8;
	}
	// Frame 74 is the empty bronco, outside Knife's riding loop.
	vm._overlayFrame = vm.flag(kKnifeRiding) ? vm.randomVariant(74) : 74;

	// The surf keeps playing in neighbouring rooms, so resume at the same point in the wave.
	const uint frames = vm._graphics[14].frameCount();
	const uint phase = (vm._audio.surfPosition() / 80) % (2 * frames);
	vm._npcDirection = phase < frames ? 1 : -1;
	vm._splashFrame = phase < frames ? phase : 2 * frames - phase;
	if (vm._splashFrame == frames)
		vm._splashFrame = 1;
}

void Scene3150::enter(RunawayEngine &vm, uint entry) const {
	vm._facing = 3;
	switch (entry) {
	case 3250:
		vm._position = Common::Point(358, 484);
		vm._facing = 5;
		vm.approach(310, 507, 5);
		vm.reply(0, 3, 24);
		vm.say(0, 4);
		vm.say(0, 5);
		vm.approach(380, 500, 3);
		vm.goTo(3034);
		break;
	case 3251:
		vm._position = Common::Point(550, 510);
		vm._facing = 5;
		vm.approach(535, 520, 5);
		vm.say(0, 6);
		break;
	case 3150:
		if (vm.flag(kVisitedBeach)) {
			vm._position = Common::Point(460, 333);
			vm.approach(487, 435, 4);
			break;
		}
		vm._position = Common::Point(134, 248);
		vm.approach(160, 252, 3);
		vm.say(0);
		vm.approach(160, 252, 4);
		vm.say(0, 1);
		vm.approach(505, 283, 4);
		vm.say(0, 2);
		vm.approach(500, 454, 4);
		vm.goTo(3030);
		break;
	case 3151:
		vm._position = Common::Point(1066, 332);
		vm._facing = 1;
		vm.approach(1085, 320, 1);
		break;
	case 3152:
		vm._position = Common::Point(1036, 367);
		vm._facing = 5;
		vm.approach(1020, 380, 5);
		break;
	case 3153:
		vm._position = Common::Point(550, 510);
		vm._facing = 5;
		vm.approach(535, 520, 5);
		break;
	case 3154:
		vm._position = Common::Point(775, 541);
		vm._facing = 7;
		vm.approach(767, 534, 7);
		break;
	case 3155:
		vm._position = Common::Point(744, 590);
		vm._facing = 5;
		vm.approach(739, 592, 5);
		break;
	case 3156:
		vm._position = Common::Point(358, 484);
		vm.approach(380, 495, 3);
		break;
	case 3157:
		vm._position = Common::Point(946, 426);
		vm.approach(966, 445, 3);
		break;
	case 3158:
		vm._position = Common::Point(732, 502);
		vm.approach(742, 509, 3);
		break;
	case 3159:
		vm._position = Common::Point(86, 397);
		vm._facing = 5;
		vm.approach(80, 405, 5);
		break;
	}
	vm.setFlag(kVisitedBeach);
}

void Scene3150::advance(RunawayEngine &vm) const {
	if (vm._splashFrame == 0)
		vm._npcDirection = 1;
	else if (vm._splashFrame + 1 == vm._graphics[14].frameCount())
		vm._npcDirection = -1;
	vm._splashFrame += vm._npcDirection;
	if (vm.flag(kKnifeRiding))
		vm._overlayFrame = (vm._overlayFrame + 1) % 74;

	// Joshua returns to the shack after repairing the bronco.
	if (vm._npcFrame == 8) {
		const uint pick = vm.randomVariant(100);
		if (pick < 50)
			vm._npcFrame = 9;
		else if (pick < 80)
			vm._npcFrame = 43;
	} else if (vm._npcFrame) {
		vm._npcFrame = vm._npcFrame == 42 || vm._npcFrame == 79 ? 8 : vm._npcFrame + 1;
	}
}

void Scene3150::draw(RunawayEngine &vm) const {
	vm.drawGraphic(14, vm._splashFrame);
	vm.drawBrian();
	vm.drawGraphic(5);
	if (vm.walkZone(vm._position) == 27)
		vm.drawGraphic(16);
	vm.drawGraphic(6);
	if (vm._position.y < 392)
		vm.drawGraphic(8);
	vm.drawGraphic(12);
	vm.drawGraphic(13);
	vm.drawGraphic(10, vm._overlayFrame);
	vm.drawGraphic(23, vm._npcFrame);
	if (vm._position.y < 338 || (vm._position.y < 370 && vm._position.x < 1060))
		vm.drawGraphic(7);
	if (vm._position.y < 291)
		vm.drawGraphic(9);
	vm.drawGraphic(4, 0, -vm._camera.x / 2);
}

int Scene3150::actorHeight(const RunawayEngine &vm, Common::Point p) const {
	return beachHeight(p.y, vm.walkZone(p));
}

bool Scene3150::canWalkToZone(const RunawayEngine &, byte zone) const {
	// The road behind the buildings is reserved for arrivals and departures.
	return zone < 25 || zone > 29;
}

void Scene3150::adjustWalkTarget(const RunawayEngine &, Common::Point &target) const {
	target.x = CLIP<int>(target.x, 61, 1323);
}

void Scene3150::adjustWaypoint(RunawayWalkWaypoint &point, Common::Point from, Common::Point) const {
	if (point.fromZone) {
		// The road and the sand use different perspective at the same boundary.
		point.fromScale = beachHeight(from.y, point.fromZone) / 455.0f;
		point.scale = beachHeight(point.position.y, point.fromZone) / 455.0f;
	}
}

Common::U32String Scene3150::hotspotName(const RunawayEngine &vm, byte id) const {
	if ((id == 5 || id == 10) && vm.flag(kVisitedStand))
		return vm._strings.translate("BEACHSIDE PHOTO STAND");
	return RunawayScene::hotspotName(vm, id);
}

bool Scene3150::canSkipExit(const RunawayEngine &, byte id) const {
	return (id >= 1 && id <= 5) || (id >= 8 && id <= 12);
}

const char *Scene3150::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 11) {
		if (vm.flag(kSawBeachCar))
			return use ? "GO AND SEE O'CONNOR" : "LOOK AT O'CONNOR";
		return use ? "GO AND SEE THE SOLDIER" : "LOOK AT THE SOLDIER";
	}
	return nullptr;
}

bool Scene3150::performAction(RunawayEngine &vm, uint action) const {
	const byte events = vm.flag(kBeachEvents);
	switch (action) {
	case 301: // Visit the Seafood Kahuna.
	case 302: { // Visit the visitor center.
		const bool kahuna = action == 301;
		const byte visited = kahuna ? kTriedKahuna : kTriedVisitorCenter;
		const Hotspot &building = kHotspots[kahuna ? 6 : 7];
		// After the first visit Brian usually answers without walking back.
		const bool visit = !(events & visited) || !vm.randomVariant(10);
		if (visit)
			vm.approach(building.approach.x, building.approach.y, kahuna ? 1 : 7);
		else
			vm.approach(vm.position().x, vm.position().y, runawayFacingTo(vm.position(), building.lookAt));
		if (kahuna) {
			vm.say(1, (events & visited) && (events & kAskedAboutAlarms) ? vm.randomVariant(3) : 0);
		} else if (visit) {
			vm.say(2, 1);
			vm.delay(300);
			vm.say(2);
		} else {
			const uint variant = (events & kAskedAboutAlarms) ? vm.randomVariant(3) : 0;
			if (variant)
				vm.say(1, variant);
			else
				vm.say(2, 1);
		}
		vm.setFlag(kBeachEvents, events | visited);
		break;
	}
	case 303: // Go to the basement entrance.
		vm.setFlag(kSawBasement);
		vm.goTo(3141);
		break;
	case 304: // Approach the bar from the left.
		vm.goTo(3030);
		break;
	case 305: // Approach the bucking bronco.
		if (vm.position().y < 560 || vm.position().x > 800) {
			vm.approach(775, 541, 3);
			vm.goTo(3101);
		} else {
			vm.approach(744, 590, 1);
			vm.goTo(3102);
		}
		break;
	case 306: // Visit the monk's shack.
		vm.goTo(3040);
		break;
	case 307: // Approach the photo stand from above.
		vm.goTo(3111);
		break;
	case 308: // Approach the bar from the right.
		vm.goTo(3031);
		break;
	case 309: // Approach the bronco from below.
		vm.goTo(3102);
		break;
	case 310: // Approach the photo stand from below.
		vm.goTo(3112);
		break;
	case 311: // Look at the Seafood Kahuna.
		if (!(events & (kTriedKahuna | kLookedAtKahuna))) {
			vm.approach(227, 401, 1);
			vm.say(11);
		} else {
			const uint pick = vm.randomVariant(4);
			vm.say(11, pick < 2 ? 0 : pick - 1);
		}
		vm.setFlag(kBeachEvents, events | kLookedAtKahuna);
		break;
	case 312: { // Look at the visitor center.
		const uint pick = (events & kLookedAtVisitorCenter) ? vm.randomVariant(100) : 0;
		if (pick < 40)
			vm.say(12);
		else if (pick >= 60 && (events & kTriedVisitorCenter))
			vm.say(12, 1);
		else
			vm.say(11, 1);
		vm.setFlag(kBeachEvents, events | kLookedAtVisitorCenter);
		break;
	}
	case 313: // Look at the basement entrance.
		vm.say(13, vm.flag(kBrokeBoard) ? 1 + vm.flag(kBasementOpen) : 0);
		vm.setFlag(kSawBasement);
		break;
	case 314: // Look at the Hawaiian bar.
		vm.say(14, vm.randomVariant(2));
		break;
	case 315: // Look at the bucking bronco.
		vm.say(15, (vm.flag(kKnifeRiding) ? 2 : 0) + vm.randomVariant(2));
		break;
	case 316: // Look at the shack.
		vm.say(16, vm.randomVariant(2));
		break;
	case 317: // Identify the wooden photo stand.
		if (!vm.flag(kVisitedStand)) {
			vm.say(17);
			vm.approach(1040, 370, 0xff);
			vm.goTo(3112);
		} else {
			vm.say(17, vm.flag(kVisitedBronco) ? 1 + vm.randomVariant(2) : 2);
		}
		break;
	case 318: // Look at the soldier by the Hummer.
		vm.say(19, vm.flag(kSawBeachCar));
		break;
	case 319: // Go to O'Connor.
		if (!vm.flag(kSawBeachCar))
			vm.say(18);
		vm.setFlag(kSawBeachCar);
		vm.approach(86, 397, 1);
		vm.goTo(3091);
		break;
	case 320: // Look at the highway.
		vm.say(20);
		vm.say(20, 1);
		vm.say(20, 2);
		break;
	case 321: // Go to the highway.
		if (!vm.flag(kLeftBeachByHighway)) {
			vm.say(21);
			vm.setFlag(kLeftBeachByHighway);
			vm.approach(460, 333, 1);
		}
		vm.goTo(3160);
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
