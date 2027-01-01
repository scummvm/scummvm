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

#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene7020 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void onFlagChange(RunawayEngine &vm, Flag id) const override;
	void updateAmbient(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void afterCommands(RunawayEngine &vm, uint elapsed) const override;
	void adjustCamera(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	int speechPose(uint animation, uint frame) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canWalkToZone(const RunawayEngine &vm, byte zone) const override;
	void adjustWalkTarget(const RunawayEngine &vm, Common::Point &target) const override;
	void adjustWaypoint(RunawayWalkWaypoint &point, Common::Point from, Common::Point target) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;

private:
	static void setTempleLevel(RunawayEngine &vm, bool upper);
	static void checkTempleTimer(RunawayEngine &vm, uint elapsed);
	static void updateTempleCamera(RunawayEngine &vm);
};

namespace {

const uint kRecordingFadeTime = 500;

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"EXIT", {1175, 831}, {1100, 825}, 301, 302, 0, -1, 1, 4, "LEAVE"},
	{"ADJACENT ROOM", {343, 828}, {260, 820}, 303, 304, 0, 0, 1, 4, "GO TO THE #"},
	{"LADDER", {909, 832}, {923, 820}, 305, 306, 1, 1, 1, 4, "CLIMB #"},
	{"SURVEILLANCE CAMERA", {677, 478}, {690, 870}, 307, 308, 0, 0, 1, 2, "TEAR APART #"},
	{"BRIEFCASE", {674, 863}, {674, 845}, 309, 310, 0, 0, 1, 2, "OPEN #"},
	{"CHAIR", {617, 830}, {580, 845}, 311, 312, 0, 0, 1, 2, "SIT ON THE #"},
	{"COMPUTER", {617, 830}, {590, 845}, 313, 314, 0, 0, 1, 2, "FOOL AROUND WITH THE COMPUTER"},
	{"TABLE", {1197, 859}, {1215, 844}, 315, 316, 1, 1, 1, 2, "RUMMAGE THROUGH ITEMS ON THE TABLE"},
	{"BOXES", {217, 849}, {195, 830}, 317, 318, 1, 1, 1, 2, "OPEN #"},
	{"DOORMAT", {136, 532}, {100, 550}, 319, 320, 0, 1, 1, 2, nullptr},
	{"BUCKET", {304, 505}, {304, 550}, 321, 322, 1, 1, 1, 2, "LOOK INSIDE #"},
	{"STATUE", {}, {615, 270}, 323, 324, 0, 0, 1, 2, "CLIMB TO THE TOP OF THE STATUE"},
	{"ADJACENT PLATFORM", {}, {645, 655}, 325, 326, 0, 0, 1, 2, "LIFT #"},
	{"CONTROLS", {763, 689}, {775, 675}, 327, 328, 1, 1, 1, 2, "USE #"},
};

const ItemAction kItems[] = {
	{kCard, 7, 346, nullptr}, // Use the card on the computer.
	{kSunglasses, 4, 340, "PUT SUNGLASSES ONTO THE SURVEILLANCE CAMERA"}, // Put the sunglasses on the surveillance camera.
	{kRing, 5, 344, "OPEN @ WITH #"}, // Use the ring on the briefcase.
	{kRing, 7, 345, nullptr}, // Use the ring on the computer.
	{kSocketCam, 4, 341, "PLACE THE SOCKET-CAM ONTO THE SURVEILLANCE CAMERA"}, // Fit the socket cam to the surveillance camera.
	{kSocketCam, 9, 349, "PUT THE SOCKET-CAM BACK IN THE BOX"}, // Put the socket cam back in the box.
	{kDuctTape, 4, 342, "IMMOBILIZE THE CAMERA WITH DUCT TAPE"}, // Use duct tape on the surveillance camera.
	{kWhip, 12, 347, "SPANK THE STATUE"}, // Whip the statue.
	{kAdelina, 8, 351, "LEAVE BAG ALONG WITH THE OTHERS"}, // Leave Adelina's bag on the table.
	{kStrongBag, 8, 350, "LEAVE BAG ALONG WITH THE OTHERS"}, // Leave the ultra-strong bag on the table.
	{kProbes, 14, 348, "USE DENTAL INSTRUMENTS TO TURN ON THE MOTORIZED CATWALK"}, // Unlock the catwalk controls with the dental probes.
	{kDuctTape, 3, 352, nullptr}, // Tape the ladder.
	{kDuctTape, 5, 352, nullptr}, // Tape the briefcase.
	{kDuctTape, 6, 352, nullptr}, // Tape the chair.
	{kDuctTape, 7, 352, nullptr}, // Tape the computer.
	{kDuctTape, 9, 352, nullptr}, // Tape the boxes.
	{kDuctTape, 11, 352, nullptr}, // Tape the bucket.
	{kDuctTape, 12, 352, nullptr}, // Tape the statue.
	{kDuctTape, 13, 352, nullptr}, // Tape the platform.
	{kDuctTape, 14, 352, nullptr}, // Tape the controls.
};

void climbLadder(RunawayEngine &vm) {
	vm.animate(16, 0, 98);
	vm.animate(20, 0, 16);
	vm.changeFlag(kUpperPlatform);
	vm.setPosition(973, 639, 1);
}

void descendLadder(RunawayEngine &vm) {
	vm.animate(18, 0, 55);
	vm.changeFlag(kUpperPlatform, 0);
	vm.setPosition(909, 832, vm.skippingExit() ? 5 : 1);
	if (!vm.skippingExit())
		vm.panTo(379, 344, 1440);
}

void usePlatform(RunawayEngine &vm) {
	vm.animate(24, 0, 40);
	vm.goTo(vm.skippingExit() ? 7041 : 7040);
}

void useChair(RunawayEngine &vm) {
	vm.approach(617, 830, 5);
	vm.animate(38, 0, 29);
}

void useComputer(RunawayEngine &vm) {
	if (vm.has(kAmoebaChart)) {
		vm.say(14, 9);
	} else if (vm.flag(kTriedGlove)) {
		vm.say(14, 3);
		vm.delay(1000);
		vm.say(14, 4);
		useChair(vm);
		vm.say(14, 5);
		vm.animate(38, 74, 79);
		vm.delay(1000);
		vm.animate(38, 101, 127);
		vm.receive(kAmoebaChart, 14, 7);
		vm.animate(38, 40, 73);
		vm.say(14, 8);
		vm.setFlag(kUsedComputer, 2);
	} else if (vm.flag(kUsedComputer)) {
		vm.say(14, 2 + vm.randomVariant(2));
	} else {
		vm.say(14);
		useChair(vm);
		vm.animate(38, 74, 76);
		vm.animate(38, 78, 100);
		vm.animate(38, 79, 78);
		vm.animate(38, 76, 74);
		vm.animate(38, 29, 29);
		vm.say(14, 1);
		vm.animate(38, 40, 73);
		vm.say(14, 2);
		vm.setFlag(kUsedComputer);
	}
}

void installCamera(RunawayEngine &vm, bool tape) {
	if (vm.flag(kCameraLoop) || (tape && !vm.flag(kPlannedLoop))) {
		vm.say(42, vm.flag(kCameraLoop));
		return;
	}
	if (!vm.flag(kPlannedLoop)) {
		vm.getIdea();
		vm.say(41);
		vm.delay(1000);
	}
	if (!vm.has(kDuctTape)) {
		vm.say(41, vm.flag(kPlannedLoop) ? 2 : 1);
		vm.setFlag(kPlannedLoop);
		return;
	}
	if (!tape) {
		vm.say(41, vm.flag(kPlannedLoop) ? 6 : 3);
		vm.receive(kDuctTape, 41, 4);
	}
	vm.say(41, 5);
	if (!vm.flag(kUpperPlatform)) {
		vm.approach(909, 832, 1);
		climbLadder(vm);
	}
	vm.approach(677, 478, 4);
	vm.say(41, 7);
	vm.animate(32, 0, 143);
	vm.animate(32, 144, 220, true);
	vm.say(41, 10);
	vm.setPosition(677, 478, 4);
	vm.approach(973, 639, 5);
	// Five minutes pass while the camera records the room.
	vm.delay(kRecordingFadeTime);
	vm.setPosition(1107, 495, 5);
	vm.delay(kRecordingFadeTime);
	vm.approach(677, 478, 4);
	vm.say(41, 11);
	vm.animate(32, 0, 62);
	vm.animate(32, 222, 255);
	vm.animate(32, 152, 220);
	vm.changeFlag(kCameraLoop);
	vm.queueTake(kSocketCam);
	vm.setPosition(677, 478, 4);
	vm.say(41, 14);
}

static byte templeWalkFacing(byte zone, int fromY, int targetY) {
	// On the far side of the catwalk Brian walks towards us as screen Y
	// decreases. The turns at the ends use their own directions.
	switch (zone) {
	case 21:
		return targetY <= fromY ? 5 : 1;
	case 22: case 23:
		return targetY <= fromY ? 3 : 7;
	case 26: case 27:
		return targetY >= fromY ? 1 : 5;
	case 28:
		return targetY >= fromY ? 0 : 4;
	default:
		return 0xff;
	}
}

} // End of anonymous namespace

static const Hotspot kUnlockedControls = {"CONTROLS", {763, 689}, {775, 675}, 327, 328, 1, 1, 4, 4, "CLIMB UP TO THE STATUE'S MOUTH"};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kMask}, {6, RoomGraphic::kMask}, {7, RoomGraphic::kMask},
	{8, RoomGraphic::kMask}, {9, RoomGraphic::kMask}, {10, RoomGraphic::kMask}, {11, RoomGraphic::kPatch},
	{12, RoomGraphic::kAnimation}, {14, RoomGraphic::kAnimation}, {16, RoomGraphic::kAnimation},
	{18, RoomGraphic::kAnimation}, {20, RoomGraphic::kAnimation}, {22, RoomGraphic::kMask},
	{23, RoomGraphic::kPatch}, {24, RoomGraphic::kAnimation}, {26, RoomGraphic::kAnimation},
	{28, RoomGraphic::kAnimation}, {30, RoomGraphic::kAnimation}, {32, RoomGraphic::kAnimation},
	{34, RoomGraphic::kAnimation}, {36, RoomGraphic::kAnimation}, {38, RoomGraphic::kAnimation},
	{40, RoomGraphic::kAnimation}, {42, RoomGraphic::kAnimation}, {44, RoomGraphic::kAnimation},
	{46, RoomGraphic::kAnimation}, {48, RoomGraphic::kAnimation}
};

static const Scene7020 kTempleScene;

const Room kScene7020 = {
	kTemple, 1476, 944, 50, {0, 0, 452, 344},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 0, 80, kTempleScene
};

void Scene7020::init(RunawayEngine &vm, bool restore) const {
	setTempleLevel(vm, restore ? vm.flag(kUpperPlatform) != 0 : vm._entry == 7023);
	vm._templeActions.table = 2 + vm.randomVariant(2);
	vm._templeActions.boxes = 1 + vm.randomVariant(2);
	vm._npcFrame = 48;
	vm._npcHold = 5;
}

void Scene7020::enter(RunawayEngine &vm, uint entry) const {
	switch (entry) {
	case 7020:
		vm.setPosition(804, 864, 1);
		vm.movie(46);
		vm.say(0, 20);
		vm.say(0, 21);
		vm.approach(804, 864, 4);
		vm.say(0, 22);
		vm.approach(804, 864, 1);
		vm.say(0, 23);
		vm.approach(1097, 831, 1);
		vm.reply(0, 24, 36);
		vm.say(0, 25);
		vm.approach(1097, 831, 5);
		vm.say(0, 26);
		vm.reply(0, 27, 36);
		vm.say(0, 28);
		vm.reply(0, 29, 36);
		vm.say(0, 30);
		useChair(vm);
		vm.reply(0, 31, 36);
		vm.say(0, 32);
		vm.goTo(7110);
		break;
	case 7021:
		vm._position = Common::Point(1175, 831);
		vm._facing = 5;
		vm.approach(965, 860, 5);
		break;
	case 7022:
		vm.setPosition(343, 828, 3);
		vm.animate(14, 0, 56);
		vm.setPosition(343, 828, 3);
		if (vm.flag(kCubeOpen) && vm.flag(kUsedCard) == 1) {
			vm.say(0, 50);
			vm.approach(343, 828, 7);
			vm.say(0, 51);
			vm.approach(343, 828, 4);
			vm.say(0, 52);
		}
		vm.changeFlag(kCubeOpen, 0);
		vm.setFlag(kUsedBall, 0);
		break;
	case 7023:
		vm.setPosition(763, 689, 1);
		break;
	case 7024:
		vm.setPosition(617, 830, 5);
		vm.animate(38, 29, 29);
		vm.say(0, 40);
		vm.animate(38, 40, 73);
		break;
	}
}

void Scene7020::onFlagChange(RunawayEngine &vm, Flag id) const {
	if (id == kUpperPlatform)
		setTempleLevel(vm, vm.flag(kUpperPlatform) != 0);
	else if (id == kCameraLoop)
		vm._roomTimer = 0;
}

void Scene7020::updateAmbient(RunawayEngine &vm, uint elapsed) const {
	if (vm._inventory || !vm._overlayFrame)
		return;
	for (uint tick = vm._roomTime % 40; tick < elapsed; tick += 40) {
		if (++vm._overlayFrame > 45) {
			vm._overlayFrame = 0;
			break;
		}
	}
}

void Scene7020::advance(RunawayEngine &vm) const {
	// The surveillance camera pauses in the middle and at both ends of its arc.
	if (vm._animation == 32 && vm._overlay != 2 && (vm._animationFrame < 130 || vm._animationFrame >= 222)) {
		// Bring it to the centre before Brian reaches it, then hold it still.
		if (vm._npcFrame < 48)
			++vm._npcFrame;
		else if (vm._npcFrame > 48)
			--vm._npcFrame;
	} else if (vm._npcHold) {
		--vm._npcHold;
	} else {
		vm._npcFrame += vm._npcDirection;
		if (vm._npcFrame == 0 || vm._npcFrame == 96)
			vm._npcDirection = -vm._npcDirection;
		if (vm._npcFrame % 48 == 0)
			vm._npcHold = 5 + vm.randomVariant(20);
	}
}

void Scene7020::afterCommands(RunawayEngine &vm, uint elapsed) const {
	updateTempleCamera(vm);
	checkTempleTimer(vm, elapsed);
}

void Scene7020::adjustCamera(RunawayEngine &vm) const {
	vm._camera.x = CLIP<int>(vm._position.x - 380, 0, 630) * vm._room->cameraLimits.right / 630;
	vm._camera.y = vm.flag(kUpperPlatform) ? CLIP<int>(vm._position.y - 542, 0, 128) * 115 / 128 : vm._room->cameraLimits.bottom;
}

void Scene7020::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (!light)
		return;
	static const byte lights[][3] = {
		{100, 100, 100}, {70, 60, 70}, {80, 69, 80}, {90, 77, 90}, {100, 88, 100},
		{70, 60, 70}, {80, 69, 70}, {90, 77, 90}, {100, 88, 100}
	};
	if (light < ARRAYSIZE(lights)) {
		memcpy(params.light, lights[light], 3);
		// Only the ground floor receives Brian's shadow.
		params.shadowStrength = light <= 4 ? lights[light][0] : 0;
	}
}

int Scene7020::speechPose(uint animation, uint frame) const {
	if (animation == 38 && frame == 29)
		return frame;
	return -1;
}

void Scene7020::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (vm.flag(kTookTape))
		vm.drawGraphic(11);
	const bool scripted = anim && anim != RunawayEngine::kReachAnimation;
	const bool behindDesk = !scripted && vm._position.y < 835;
	const uint camera = vm.flag(kCameraLoop) || vm._overlay == 2 ? 48 : vm._overlay ? 30 : 28;
	if (scripted)
		vm.drawGraphic(camera, vm._npcFrame);
	if (anim == 24) {
		vm.drawGraphic(23);
		vm.drawGraphic(26, frame);
	}
	if (vm._overlayFrame)
		vm.drawGraphic(34, vm._overlayFrame);

	if (behindDesk)
		vm.drawActor();
	if (anim != 38)
		vm.drawGraphic(40, 1);
	if (behindDesk)
		vm.drawGraphic(5);
	const uint briefcase = !vm.flag(kOpenedBriefcase) ? 0 : vm.has(kNeuralizer) ? 2 : 1;
	vm.drawGraphic(42, briefcase);
	if (briefcase)
		vm.drawGraphic(44, 1 + (vm._roomTime / 80) % 120);
	if (!behindDesk)
		vm.drawActor();

	if (vm._position.y < 843)
		vm.drawGraphic(6);
	if (!scripted && vm._position.y < 870)
		vm.drawGraphic(22);
	// The one-pixel catwalk paths have gaps between steps. Keep the
	// current route's railings in front of Brian throughout each leg.
	const byte zone = anim == 32 ? 14 : anim == 18 ? 15 : vm.walkZone(vm._position);
	if (zone == 14)
		vm.drawGraphic(7);
	if (zone > 14)
		vm.drawGraphic(8);
	if (zone > 21)
		vm.drawGraphic(9);
	if (zone > 27)
		vm.drawGraphic(10);
	vm.drawGraphic(4, 0, -vm._camera.x / 4);
	if (!scripted)
		vm.drawGraphic(camera, vm._npcFrame);
	if (vm._overlay == 1 && vm._commandDelay) {
		const uint time = MIN<uint>(vm._commandDelay, kRecordingFadeTime);
		dimRunawayViewport(vm._screen, vm._position.x == 973 ? time : kRecordingFadeTime - time, kRecordingFadeTime);
	}
}

uint Scene7020::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 36)
		return 80;
	return kAnimationFrameTime;
}

void Scene7020::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{12, 1, 340, 0, {5, 11, 16, 21, 26, 31, 36, 42, 47, 53, 60}},
		{14, 1, 340, 0, {4, 9, 14, 19, 24, 29, 34, 39, 44, 50, 53}},
		{16, 12, 909, 0, {6, 12, 18, 24, 30, 36, 42, 48, 54, 60, 66, 72, 78, 84, 90, 96}},
		{18, 12, 909, 0, {11, 17, 23, 30, 34, 40}},
		{18, 9, 909, 0, {52, 54}},
		{20, 12, 909, 0, {6, 12, 16}},
		{32, 12, 677, 0, {6, 12, 22, 37, 46, 55, 60, 65, 146, 159, 168, 180, 185, 197, 210, 216}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{18, 44, 30, 1}, {24, 19, 40, 1},
		{32, 100, 36, 1}, {32, 121, 37, 1}, {32, 230, 39, 1},
		{38, 10, 33, 1}, {38, 18, 31, 1}, {38, 41, 32, 1},
		{38, 65, 33, 1}, {38, 79, 34, 1}, {38, 103, 38, 1},
		{46, 14, 58, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);

	if (vm._animation == 14 && vm.flag(kCubeOpen) && first <= 24 && last >= 24) {
		vm._overlayFrame = 1;
		vm._audio.playEffect(50);
	}
	if (vm._animation == 32) {
		if (first <= 109 && last >= 109)
			vm._overlay = 1;
		if (first <= 241 && last >= 241)
			vm._overlay = 2;
	}
}

int Scene7020::actorHeight(const RunawayEngine &vm, Common::Point p) const {
	if (vm.flag(kUpperPlatform))
		return (int)(546.77f - 0.715f * p.y);
	return (int)(1.34615386f * p.y - 1010.38464f) - MAX(0, 460 - p.x) / 10;
}

bool Scene7020::canWalkToZone(const RunawayEngine &vm, byte zone) const {
	// Zones 13 and 14 are the scripted approach to the exit.
	return vm.flag(kUpperPlatform) ? zone >= 15 : zone >= 1 && zone <= 12;
}

void Scene7020::adjustWalkTarget(const RunawayEngine &vm, Common::Point &target) const {
	if (canWalkToZone(vm, vm.walkZone(target)))
		return;
	// Project clicks onto the current level, then route on the full map.
	if (vm.flag(kUpperPlatform)) {
		target.x = CLIP<int>(target.x, 137, 1334);
		target.y = MIN<int>(target.y + 1, 690);
	} else {
		target.x = target.x >= 1198 ? 1170 : MAX<int>(target.x, 202);
		++target.y;
	}
}

void Scene7020::adjustWaypoint(RunawayWalkWaypoint &point, Common::Point from, Common::Point target) const {
	point.facing = templeWalkFacing(point.fromZone, from.y, target.y);
}

void Scene7020::adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const {
	// Some actions switch between turning in place and walking up to the
	// object as the puzzle progresses.
	if (action == 302 && vm.flag(kCameraLoop) && !vm.flag(kVisitedCrypt))
		walk.mode = 0;
	else if ((action == 304 && vm.flag(kCameraLoop)) || (action == 309 && vm.flag(kOpenedBriefcase)) ||
			(action == 344 && !vm.flag(kOpenedBriefcase)))
		walk.mode = 1;
	else if ((action == 305 && vm.flag(kSawTempleLadder)) || (action == 315 && vm.flag(kSawTable)) ||
			(action == 316 && vm.flag(kTookBag)) || (id == 9 && vm.flag(kTookCamera)) ||
			(action == 320 && vm.flag(kTookTape)) || (id == 11 && vm.flag(kSawBucket)) ||
			(action == 328 && vm.flag(kTriedPlatform) && !vm.flag(kUnlockedPlatform)))
		walk.mode = 0;

	if (walk.mode == 1) {
		static const byte facing[] = {0, 0, 7, 1, 4, 0, 5, 5, 1, 7, 5, 4, 0, 0, 1};
		if (id == 3 && vm.flag(kUpperPlatform)) {
			walk.target = Common::Point(973, 639);
			walk.facing = 5;
		} else {
			walk.facing = facing[id];
		}
	} else if (walk.mode == 3) {
		walk.mode = 0;
	}
}

const Hotspot *Scene7020::hotspot(const RunawayEngine &vm, byte id) const {
	if (id == 14 && vm.flag(kUnlockedPlatform))
		return &kUnlockedControls;
	return RunawayScene::hotspot(vm, id);
}

Common::U32String Scene7020::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 2 && vm.flag(kVisitedBallRoom)) {
		if (!vm.flag(kPlacedMarbles))
			return vm._strings.translate("ARCHAIC BOWLING ALLEY");
		if (!vm.flag(kTriedGlove) || !vm.has(kAmoebaChart))
			return vm._strings.translate("ROOM OF SURPRISES");
		return vm._strings.translate("ROOM OF THE AMOEBA");
	}
	if (id == 4 && vm.flag(kCameraLoop))
		return vm._strings.translate("DOCTORED CAMERA");
	if (id == 10 && vm.flag(kTookTape))
		return vm._strings.translate("THREADBARE DOORMAT");
	if (id == 10 && vm.flag(kSawMat))
		return vm._strings.translate("DOORMAT WITH ROLL OF TAPE ON TOP");
	if (id == 13 && vm.flag(kSawPlatform))
		return vm._strings.translate("MOTORIZED PLATFORM");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene7020::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 15)
		id = 5;
	if (id != 3 && id != 4 && (id >= 10) != (vm.flag(kUpperPlatform) != 0))
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene7020::canSkipExit(const RunawayEngine &vm, byte id) const {
	if (id == 1 || id == 2)
		return vm.flag(kCameraLoop) && vm.flag(id == 1 ? kVisitedCrypt : kVisitedBallRoom);
	return (id == 3 && vm.flag(kClimbedLadder)) || (id == 14 && vm.flag(kUnlockedPlatform));
}

Combination Scene7020::itemAction(const RunawayEngine &vm, byte id) const {
	if (id == 5 && vm.flag(kOpenedBriefcase))
		return {vm._selected == kRing ? 344u : 343u, "PUT # IN @"};
	return RunawayScene::itemAction(vm, id);
}

const char *Scene7020::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (!use)
		return nullptr;
	if (id == 3 && vm.flag(kUpperPlatform))
		return "CLIMB DOWN #";
	if (id == 4 && vm.flag(kCameraLoop))
		return "SEPARATE CAMERAS";
	if (id == 5 && vm.flag(kOpenedBriefcase))
		return "CLOSE #";
	if (id == 7 && (vm.flag(kUsedComputer) || vm.flag(kTriedGlove)))
		return "READ SIMON'S FILES";
	if (id == 8 && vm.flag(kTookBag))
		return vm._templeActions.table == 2 ? "GET BOTTLES OF PAINT" : "GET ANOTHER BAG";
	if (id == 9 && vm.flag(kTookCamera))
		return vm._templeActions.boxes == 1 ? "GRAB PACKAGING MATERIAL" : "GET INSIDE OF A BOX";
	if (id == 10 && !vm.flag(kTookTape))
		return "GET DUCT TAPE";
	return nullptr;
}

const char *Scene7020::itemCaption(const RunawayEngine &vm, byte id) const {

	if (id == 4 && vm._selected == kDuctTape) {
		if (vm.flag(kCameraLoop))
			return "STRENGTHEN THE ATTACHMENT BETWEEN THE CAMERAS";
		if (vm.flag(kPlannedLoop))
			return "ATTACH BOTH CAMERAS TO EACH OTHER WITH DUCT TAPE";
	}
	return nullptr;
}

bool Scene7020::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the exit.
		vm.say(1, 1);
		break;
	case 302: // Leave the room.
		if (!vm.flag(kCameraLoop)) {
			vm.approach(1175, 831, 0xff, false);
			const uint warning = vm.randomVariant(4);
			vm.reply(warning ? 2 : 0, warning ? warning : 24, 36);
			vm.approach(1055, 890, 5);
		} else {
			if (!vm.flag(kVisitedCrypt))
				vm.say(2, 4);
			vm.approach(1175, 831, 0xff, false);
			vm.goTo(7052);
		}
		break;
	case 303: // Look at the adjacent room.
		vm.say(3, !vm.flag(kVisitedBallRoom) ? 0 : !vm.flag(kPlacedMarbles) ? 1 : vm.flag(kTriedGlove) ? 3 : 2);
		break;
	case 304: // Enter the adjacent room.
		if (!vm.flag(kCameraLoop) && vm.flag(kTriedAdjacentRoom)) {
			vm.say(4, 7 + vm.randomVariant(2));
			break;
		}
		if (!vm.flag(kCameraLoop)) {
			vm.say(4);
			vm.approach(343, 828, 7);
		} else if (!vm.flag(kVisitedBallRoom) && !vm.flag(kVisitedCrypt)) {
			vm.say(2, 4);
		}
		vm.animate(12, 0, 62);
		if (vm.flag(kCameraLoop)) {
			vm.goTo(7061);
		} else {
			vm.reply(4, 2, 36);
			vm.animate(14, 0, 56);
			vm.setPosition(343, 828, 3);
			vm.approach(423, 836, 3);
			vm.animate(36, 41, 75);
			vm.reply(4, 3, 36);
			vm.animate(36, 0, 21);
			vm.reply(4, 4, 36);
			vm.animate(36, 22, 40);
			vm.reply(4, 5, 36);
			vm.animate(36, 22, 40);
			vm.approach(423, 836, 4);
			vm.say(4, 6);
			vm.delay(500);
			vm.say(4, 7);
			vm.setFlag(kTriedAdjacentRoom);
		}
		break;
	case 305: // Look at the ladder.
		if (!vm.flag(kSawTempleLadder))
			vm.moveHead(RunawayHeadMovement::kUp, 3);
		vm.say(5, vm.flag(kSawTempleLadder) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawTempleLadder);
		break;
	case 306: // Climb up or down the ladder.
		if (!vm.flag(kClimbedLadder)) {
			vm.say(6);
			vm.setFlag(kClimbedLadder);
		}
		if (vm.flag(kUpperPlatform))
			descendLadder(vm);
		else
			climbLadder(vm);
		break;
	case 307: // Look at the surveillance camera.
		if (vm.flag(kCameraLoop)) {
			vm.say(7, vm.flag(kSawSurveillance) ? 2 + vm.randomVariant(2) : 2);
			vm.setFlag(kSawSurveillance);
		} else {
			vm.say(7, vm.randomVariant(2));
		}
		break;
	case 308: { // Dismantle the surveillance camera or separate the cameras.
		const uint choice = vm.randomVariant(100);
		if (vm.flag(kCameraLoop)) {
			if (choice < 66)
				vm.sayGlobal(choice < 33 ? 2 : 4);
			else
				vm.sayGlobal(14, vm.randomVariant(3));
		} else {
			if (!vm.flag(kTriedSurveillance) || choice < 33)
				vm.say(8);
			else
				vm.sayGlobal(choice < 66 ? 2 : 4);
			vm.setFlag(kTriedSurveillance);
		}
		break;
	}
	case 309: // Look at the briefcase.
		if (vm.flag(kOpenedBriefcase)) {
			vm.movie(413);
		} else {
			vm.approach(674, 863, 0);
			vm.say(9, vm.randomVariant(2));
		}
		break;
	case 310: // Open or close the briefcase.
		if (vm.flag(kOpenedBriefcase))
			vm.say(10, 1 + vm.randomVariant(2));
		else if (vm.flag(kTriedBriefcase) && vm.randomVariant(2))
			vm.sayGlobal(8);
		else
			vm.say(10);
		vm.setFlag(kTriedBriefcase);
		break;
	case 311: // Look at the chair.
		vm.say(11, (vm.flag(kSawChair) || vm.flag(kUsedComputer)) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawChair);
		break;
	case 312: // Sit on the chair.
		vm.say(12, MIN<uint>(2, vm.flag(kSatInChair)));
		if (vm.flag(kSatInChair) >= 2) {
			useChair(vm);
			vm.say(12, 3);
			vm.animate(38, 40, 73);
			vm.setFlag(kSawChair);
			vm.setFlag(kSatInChair, 0);
		} else {
			vm.setFlag(kSatInChair, vm.flag(kSatInChair) + 1);
		}
		break;
	case 313: // Look at the computer.
		vm.say(13, vm.has(kAmoebaChart) ? 2 : 0);
		if (!vm.has(kAmoebaChart) && !vm.flag(kSawComputer)) {
			vm.delay(1000);
			vm.say(13, 1);
			vm.setFlag(kSawComputer);
		}
		break;
	case 314: // Use the computer or read Simon's files.
		useComputer(vm);
		break;
	case 315: // Look at the table.
		vm.say(15, vm.flag(kSawTable) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawTable);
		break;
	case 316: // Search the table or take supplies.
		if (!vm.flag(kTookBag)) {
			if (!vm.flag(kSawTable))
				vm.say(15);
			vm.say(16);
			vm.reach(5, 2);
			vm.receive(kStrongBag, 16, 1);
			vm.setFlag(kSawTable);
			vm.setFlag(kTookBag);
		} else {
			vm.say(16, vm.templeActions().table);
			vm.templeActions().table = 2 + vm.randomVariant(2);
		}
		break;
	case 317: // Look at the boxes.
	case 318: // Open the boxes, take packing material or climb inside.
		if (!vm.flag(kTookCamera)) {
			if (action == 318) {
				vm.moveHead(RunawayHeadMovement::kDown, 1);
				vm.say(18);
			}
			vm.moveHead(RunawayHeadMovement::kDown, 3);
			vm.say(17);
			vm.reach(4, 0);
			vm.receive(kSocketCam, 17, 1, 2);
			vm.setFlag(kTookCamera);
		} else if (action == 318) {
			vm.say(18, vm.templeActions().boxes);
			vm.templeActions().boxes = 1 + vm.randomVariant(2);
		} else if (vm.flag(kTookCamera) == 1) {
			vm.say(17, 2);
			vm.setFlag(kTookCamera, 2);
		} else {
			vm.say(17, 2 + vm.randomVariant(2));
		}
		break;
	case 319: // Look at the doormat.
		vm.say(19, vm.flag(kTookTape) ? 1 + vm.randomVariant(2) : vm.flag(kSawMat) ? 3 : 0);
		vm.setFlag(kSawMat);
		break;
	case 320: // Take the duct tape or the doormat.
		if (!vm.flag(kTookTape)) {
			vm.say(20);
			vm.reach(5, 0);
			vm.changeFlag(kTookTape);
			vm.receive(kDuctTape, 20, vm.flag(kPlannedLoop) ? 2 : 1);
		} else if (vm.randomVariant(2)) {
			vm.say(20, 3);
		} else {
			vm.sayGlobal(11);
		}
		break;
	case 321: // Look at the bucket.
	case 322: // Look inside the bucket.
		if (!vm.flag(kSawBucket)) {
			vm.moveHead(RunawayHeadMovement::kDown, 4);
			vm.say(21);
			vm.setFlag(kSawBucket);
		} else if (action == 321) {
			vm.say(21, vm.randomVariant(2));
		}
		if (action == 322) {
			if (!vm.flag(kTriedBucket))
				vm.delay(500);
			vm.say(22, vm.flag(kTriedBucket) ? vm.randomVariant(2) : 0);
			vm.setFlag(kTriedBucket);
		}
		break;
	case 323: // Look at the statue.
		if (vm.flag(kEnteredMouth)) {
			const uint roll = vm.randomVariant(100);
			vm.say(23, roll < 20 ? 0 : roll < 40 ? 1 : 2);
		} else {
			vm.say(23, vm.randomVariant(2));
		}
		break;
	case 324: // Climb the statue.
		if (vm.flag(kVisitedHead)) {
			const uint roll = vm.randomVariant(100);
			vm.say(24, roll < 40 ? 0 : roll < 60 ? 1 : 2);
		} else {
			vm.say(24, vm.randomVariant(2));
		}
		break;
	case 325: // Look at the adjacent platform.
		vm.say(25, vm.flag(kSawPlatform) && vm.flag(kVisitedHead));
		vm.setFlag(kSawPlatform);
		break;
	case 326: // Raise the adjacent platform.
		vm.say(26);
		break;
	case 327: // Look at the controls.
		vm.movie(452);
		if (!vm.flag(kVisitedHead) && !vm.flag(kTriedPlatform))
			vm.changeFlag(kLookedControls);
		vm.changeFlag(kSawPlatform);
		break;
	case 328: // Operate the motorized catwalk.
		if (vm.flag(kUnlockedPlatform)) {
			usePlatform(vm);
		} else {
			vm.say(28, vm.flag(kTriedPlatform));
			vm.setFlag(kTriedPlatform);
		}
		vm.changeFlag(kSawPlatform);
		break;
	case 340: // Put the sunglasses on the surveillance camera.
		vm.say(40);
		break;
	case 341: // Fit the socket cam to the surveillance camera.
	case 342: // Use duct tape on the surveillance camera.
		installCamera(vm, action == 342);
		break;
	case 343: // Put an item in the open briefcase.
		vm.say(43, vm.randomVariant(2));
		break;
	case 344: // Use the ring on the briefcase.
		if (vm.flag(kOpenedBriefcase)) {
			vm.say(43, 1);
			break;
		}
		vm.say(44);
		vm.animate(46, 0, 17);
		vm.movie(41);
		vm.changeFlag(kOpenedBriefcase);
		vm.reach(5, 3);
		vm.receive(kSunglasses, 44, 3);
		vm.receive(kCard, 44, 4);
		vm.receive(kCatalyzingGlove, 44, 5);
		vm.receive(kNeuralizer, 44, 6);
		vm.say(44, 7);
		break;
	case 345: // Use the ring on the computer.
		if (vm.flag(kOpenedBriefcase))
			vm.say(45);
		else
			vm.sayGlobal(25 + vm.randomVariant(2));
		break;
	case 346: // Use the card on the computer.
	case 347: // Whip the statue.
		vm.say(action - 300);
		break;
	case 348: // Unlock the catwalk controls with the dental probes.
		if (vm.flag(kUnlockedPlatform)) {
			vm.say(48, 2);
			break;
		}
		vm.approach(763, 689, 1);
		vm.say(48);
		vm.movie(451);
		vm.setFlag(kUnlockedPlatform);
		usePlatform(vm);
		break;
	case 349: // Put the socket cam back in the box.
	case 350: // Leave the ultra-strong bag on the table.
		vm.sayGlobal(21);
		break;
	case 351: // Leave Adelina's bag on the table.
		vm.sayGlobal(2);
		break;
	case 352: // Use duct tape elsewhere in the room.
		vm.sayGlobal(233, vm.flag(kCameraLoop));
		break;
	default:
		return false;
	}
	return true;
}

void Scene7020::setTempleLevel(RunawayEngine &vm, bool upper) {
	vm.setFlag(kUpperPlatform, upper);
	vm._roomTimer = upper && !vm.flag(kCameraLoop) ? (30 + vm.randomVariant(30)) * 1000 : 0;
}

void Scene7020::checkTempleTimer(RunawayEngine &vm, uint elapsed) {
	if (!vm._roomTimer || !vm.canSaveGameStateCurrently() || vm._inventory)
		return;
	vm._roomTimer -= MIN<uint32>(elapsed, vm._roomTimer);
	if (vm._roomTimer || vm.flag(kCameraLoop) || !vm.flag(kUpperPlatform))
		return;

	static const byte warnings[] = {0, 3, 4};
	const bool warned = vm.flag(kWarnedUpstairs);
	vm.reply(70, warned ? warnings[vm.randomVariant(ARRAYSIZE(warnings))] : 0, 36);
	if (!warned)
		vm.say(70, 1);
	vm.approach(973, 639, 5);
	vm.say(70, warned && vm.randomVariant(2) ? 5 : 2);
	descendLadder(vm);
	vm.setFlag(kWarnedUpstairs);
}

void Scene7020::updateTempleCamera(RunawayEngine &vm) {
	// Brian climbs out of the lower view and descends out of the upper one.
	if (vm._animation == 16 || vm._animation == 20) {
		const int frame = vm._animation == 16 ? vm._animationFrame : 98;
		vm._camera.x = MIN(425, 379 + frame);
		vm._camera.y = MAX(87, 344 - frame * 6);
	} else if (vm._panDuration && vm._camera.y > 150 && !vm._walk.active() && vm._facing == 1)
		vm.walk(vm._position, 5, true);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
