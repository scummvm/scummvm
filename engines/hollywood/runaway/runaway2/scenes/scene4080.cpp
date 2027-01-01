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

#include "common/system.h"

namespace Hollywood {
namespace Runaway2 {

class Scene4080 final : public RunawayScene {
public:
	bool loadMap(RunawayEngine &vm) const override;
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void updateAmbient(RunawayEngine &vm, uint elapsed) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override { return 46; }
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;

private:
	static void drawFilmCrew(RunawayEngine &vm, uint anim, uint frame, uint mouth);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"STAIRS", {382, 182}, {419, 194}, 301, 302, 0, 3, 4, 4, "GO UP STAIRS"},
	{"FIRE EXTINGUISHER", {689, 268}, {712, 261}, 303, 304, 1, 0, 1, 2, nullptr},
	{"MONITOR", {597, 375}, {569, 358}, 305, 306, 1, 1, 1, 2, "TURN ON MONITOR"},
	{"SEA-LOCK CHAMBER", {}, {1050, 391}, 307, 308, 0, 0, 1, 2, "OPEN SEA-LOCK CHAMBER"},
	{"SEA-LOCK CAPSULE", {}, {1428, 452}, 309, 310, 0, 0, 1, 2, "OPEN SEA-LOCK CAPSULE"},
	{"SEA-LOCK CAPSULE", {}, {1650, 474}, 311, 312, 0, 0, 1, 2, "OPEN SEA-LOCK CAPSULE"},
	{"SWIM FINS", {}, {1807, 300}, 313, 314, -1, 0, 1, 2, nullptr},
	{"DEAN", {455, 448}, {225, 506}, 315, 316, 0, 1, 3, 3, nullptr},
	{"CAMILLE", {455, 448}, {632, 560}, 317, 318, 0, 1, 3, 3, nullptr},
	{"SIGN", {}, {173, 453}, 319, 320, 0, 0, 1, 2, nullptr},
	{"OXYGEN TANKS", {}, {1772, 300}, 321, 322, 0, 0, 1, 2, nullptr},
	{"DIVING GOGGLES", {}, {1807, 300}, 323, 324, 0, 0, 1, 2, nullptr},
	{"WEIGHT BELT", {}, {1772, 300}, 325, 326, 0, 0, 1, 2, nullptr},
	{"BOX", {1747, 309}, {1772, 300}, 327, 328, 1, 1, 1, 2, "TAKE SOMETHING OUT OF THE BOX"},
	{"MINI-SUB", {}, {1428, 452}, 333, 334, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kJugs, 8, 330, "GIVE # TO @"}, // Give Dean the wine jugs.
	{kSketchPad, 8, 329, "GIVE # TO @"}, // Give Dean the sketch pad.
	{kJugs, 9, 331, "RETURN WINE JUGS TO CAMILLE"}, // Return the wine jugs to Camille.
	{kMarker, 10, 332, nullptr}, // Use the marker on the sign.
	{0, 8, 1, "GIVE # TO @"}, // Give Dean another item.
	{0, 9, 1, "GIVE # TO @"} // Give Camille another item.
};

const Response kResponses[] = {
	{301, 1}, // Look at the stairs.
	{332, 32} // Use the marker on the sign.
};

const Topic kTopics[] = {
	{0, 0, 0, 15, 255, true, true},
	{0, 1, 0, 17, 255, false, true},
	{0, 2, 0, 20, 20, false, true},
	{0, 3, 10, 22, 22, false, true},
	{0, 4, 11, 23, 23, false, true},
	{0, 5, 11, 24, 24, false, true},
	{0, 6, 0, 25, 255, false, true},
	{0, 7, 0, 27, 27, false, true},
	{0, 8, 255, 29, 29, true, false},
	{10, 0, 20, 40, 40, true, false},
	{10, 1, 20, 42, 40, true, false},
	{10, 2, 20, 43, 43, true, false},
	{10, 3, 20, 44, 43, true, false},
	{11, 0, 11, 50, 50, true, true},
	{11, 1, 21, 51, 51, false, true},
	{11, 2, 21, 52, 52, false, true},
	{11, 3, 11, 53, 53, true, true},
	{11, 4, 0, 54, 54, true, false},
	{20, 0, 20, 60, 60, true, true},
	{20, 1, 20, 61, 61, true, true},
	{20, 2, 20, 62, 62, true, true},
	{20, 3, 20, 63, 63, true, true},
	{20, 4, 0, 64, 64, true, false},
	{21, 0, 21, 70, 70, true, true},
	{21, 1, 21, 71, 71, true, true},
	{21, 2, 21, 72, 72, true, true},
	{21, 3, 11, 73, 73, true, false}
};

} // End of anonymous namespace

// Later takes run independently of Brian. Dean rehearses between takes and
// interrupts his introduction at a different cue card each time.
static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kMask}, {7, RoomGraphic::kMask},
	{8, RoomGraphic::kPatch}, {9, RoomGraphic::kMask}, {10, RoomGraphic::kPackedAnimation},
	{11, RoomGraphic::kPackedAnimation}, {12, RoomGraphic::kGlass}, {13, RoomGraphic::kAnimation},
	{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kAnimation}, {19, RoomGraphic::kAnimation},
	{21, RoomGraphic::kAnimation}, {23, RoomGraphic::kAnimation}, {25, RoomGraphic::kAnimation},
	{27, RoomGraphic::kPatch}, {28, RoomGraphic::kAnimation}, {37, RoomGraphic::kAnimation},
	{39, RoomGraphic::kAnimation}, {41, RoomGraphic::kAnimation}, {43, RoomGraphic::kAnimation},
	{45, RoomGraphic::kAnimation}
};

static const Scene4080 kSeaLockScene;

const Room kScene4080 = {
	kSeaLock, 1884, 600, 47, {0, 0, 860, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kSeaLockScene
};

bool Scene4080::loadMap(RunawayEngine &vm) const {
	ChunkArchive maps;
	return maps.open("RESOURCE.001", 14, true) && vm.loadWalkMap(maps, 8);
}

void Scene4080::init(RunawayEngine &vm, bool) const {
	vm._nextFilmLine = 0;
	vm._npcFrame = 81;
	vm._overlayFrame = 62;
}

void Scene4080::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 4080) {
		vm._position = Common::Point(382, 182);
		vm._facing = 3;
		vm._roomTimer = 0;
		if (!vm.flag(kMetDean)) {
			vm.approach(532, 282, 4);

			// Brian watches the first take before interrupting the crew.
			vm.animate(21, 105, 105);
			vm.reply(50, vm.randomVariant(3));
			vm.animate(21, 111, 116);
			vm.animate(21, 0, 0);
			vm.delay(3000);
			vm.music(7, 1000, 0);
			vm.reply(50, 10 + vm.randomVariant(3), RunawayEngine::kCamilleColor);
			vm.delay(2000);
			for (uint line = 20; line < 28; line += 2) {
				vm.reply(50, line);
				vm.animate(21, 11, 18, true);
				vm.reply(50, line + 1);
				vm.animate(21, 24, 28);
				vm.animate(21, 0, 0);
			}

			const uint mistake = 30 + 2 * vm.randomVariant(4);
			vm.reply(50, mistake);
			vm.animate(21, 30, 38);
			vm.music(1, 3000, 3000);
			vm.reply(50, mistake + 1);
			vm.animate(23, 21, 22);
			vm.animate(23, 41, 44);
			const uint question = 40 + 2 * vm.randomVariant(3);
			vm.reply(50, question);
			vm.reply(50, question + 1, RunawayEngine::kCamilleColor);
			vm.animate(21, 49, 64, true);
			vm.reply(50, 50 + vm.randomVariant(3));
			vm.animate(21, 71, 81);
			vm.reply(50, 60 + vm.randomVariant(3));
			vm.animate(23, 55, 62);

			vm.approach(455, 448, 3);
			vm.say(0);
			vm.reply(0, 1);
			vm.approach(455, 448, 5);
			for (uint i = 0; i <= 3; ++i) {
				vm.say(80, i);
				vm.reply(90, i);
			}
			vm._nextFilmLine = 80;
			vm._roomTimer = 20000 + vm.randomVariant(10000);
			vm.setFlag(kMetDean);
			vm.converse();
		} else {
			vm.approach(483, 275, 4);
		}
		return;
	}

	vm._position = Common::Point(1460, 494);
	vm._facing = 1;
	if (entry == 4081) {
		vm.fadeRoom(0, false);
		vm.animate(45, 0, 0);
		vm.reply(60, 0, 30);
		vm.fadeRoom(500, true);
		vm.reply(60, 1, 47);
		vm.animate(45, 0, 45);
		vm.animate(45, 46, 91, true);
		vm.reply(60, 2);
		vm.setPosition(512, 494, 1);
		vm.animate(39, 7, 0, true);
		vm.reply(60, 3);
		vm.animate(39, 1, 7, true);
		vm.say(60, 4);
		vm.reply(60, 5);
		vm.animate(43, 0, 34);
		vm.setPosition(1460, 494, 1);
		vm.animate(43, 35, 72, true);
		vm.reply(60, 6, 30);
		vm.animate(43, 73, 201, true);
		vm.reply(60, 7);
		vm.queueTake(kHelmet);
		vm.queueTake(kArticle);
		vm.setFlag(kMagnetRequest);
	} else {
		static const byte firstFrame[] = {35, 55, 65, 45};
		vm.animate(43, firstFrame[entry - 4082], firstFrame[entry - 4082], true);
		vm.fadeRoom(500, true);
		vm.animate(43, firstFrame[entry - 4082], 201);
	}
	vm.fadeRoom(500, false);
	switch (entry) {
	case 4081: vm.goTo(4161); break;
	case 4082: vm.goTo(4162); break;
	case 4083: vm.goTo(vm.has(kBroomPiece) ? 4164 : 4163); break;
	case 4084:
		if (!vm.flag(kNeedMagnets)) {
			vm.setFlag(kBlockedDoor, 0);
			vm.setFlag(kHatchesOpen, 0);
		}
		vm.goTo(vm.flag(kNeedMagnets) ? 4166 : 4165);
		break;
	case 4085: vm.goTo(4167); break;
	}
}

void Scene4080::updateAmbient(RunawayEngine &vm, uint elapsed) const {
	if (vm._entry != 4080)
		return;
	if (vm.flag(kGotArticle) || vm._inventory)
		return;
	if (vm._npcTalking || vm._dialogue || vm._animation || vm._heldAnimation || !vm._commands.empty() || vm._speechIndex >= 0) {
		if (vm._backgroundLine >= 0)
			vm.stopBackgroundDialogue();
		if (vm._nextFilmLine && vm._nextFilmLine != 80) {
			if (vm._nextFilmLine >= 20 && vm._nextFilmLine <= 40)
				vm._audio.crossfadeMusic(1, 3000, 3000);
			vm._nextFilmLine = 80;
			vm._roomTimer = 20000 + vm.randomVariant(10000);
		}
		return;
	}
	if (vm._backgroundLine >= 0)
		return;
	if (vm._roomTimer) {
		vm._roomTimer -= MIN<uint32>(elapsed, vm._roomTimer);
		if (vm._nextFilmLine == 80 && vm._roomTime % 80 < elapsed && !vm.randomVariant(150))
			vm.startBackgroundDialogue(40850700 + 10 * vm.randomVariant(5), 46);
		return;
	}

	switch (vm._nextFilmLine) {
	case 0:
		vm.startBackgroundDialogue(40850000 + 10 * vm.randomVariant(3), 46);
		vm._roomTimer = 3000;
		vm._nextFilmLine = 10;
		break;
	case 10:
		vm._audio.crossfadeMusic(7, 1000, 0);
		vm.startBackgroundDialogue(40850100 + 10 * vm.randomVariant(3), RunawayEngine::kCamilleColor);
		vm._roomTimer = 2000;
		vm._nextFilmLine = 20;
		break;
	case 20:
		vm.startBackgroundDialogue(40850200, 46, 2 * (1 + vm.randomVariant(4)));
		vm._nextFilmLine = 30;
		break;
	case 30:
		vm.startBackgroundDialogue(40850300 + 20 * vm.randomVariant(4), 46, 2);
		vm._nextFilmLine = 40;
		break;
	case 40:
		vm._audio.crossfadeMusic(1, 3000, 3000);
		vm.startBackgroundDialogue(40850400 + 20 * vm.randomVariant(3), 46, 2, RunawayEngine::kCamilleColor);
		vm._nextFilmLine = 50;
		break;
	case 50:
		vm.startBackgroundDialogue(40850500 + 10 * vm.randomVariant(3), 46);
		vm._nextFilmLine = 60;
		break;
	case 60:
		vm.startBackgroundDialogue(40850600 + 10 * vm.randomVariant(3), 46);
		vm._roomTimer = 20000 + vm.randomVariant(10000);
		vm._nextFilmLine = 80;
		break;
	case 80:
		vm.startBackgroundDialogue(40850800 + 10 * vm.randomVariant(2), 46);
		vm._nextFilmLine = 0;
		break;
	}
}

void Scene4080::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 1000 < elapsed && !vm.randomVariant(5))
		vm.setFlag(kTearSign, !vm.flag(kTearSign));
}

void Scene4080::advance(RunawayEngine &vm) const {
	// Follow the conversation from the capsules to Dean and back.
	if (vm._entry == 4081) {
		if (vm._animation == 45 && vm._animationFrame >= 46)
			vm._camera.x = (91 - vm._animationFrame) * 860 / 45;
		else if (vm._animation == 43 && vm._animationFrame < 35)
			vm._camera.x = vm._animationFrame * 860 / 35;
		return;
	}
	if (vm._entry != 4080 || vm.flag(kGotArticle) || vm._animation || vm._heldAnimation)
		return;

	// Dean turns away from the camera and Camille turns to listen to Brian.
	if (vm._npcTalking) {
		if (vm._npcFrame < 137)
			vm._npcFrame = 165;
		else if (vm._npcFrame == 148)
			vm._npcFrame = 137;
		else if (vm._npcFrame > 137)
			--vm._npcFrame;

		if (vm._overlayFrame < 89)
			vm._overlayFrame = 89;
		else if (vm._overlayFrame < 92)
			++vm._overlayFrame;
	} else {
		if (vm._npcFrame == 137)
			vm._npcFrame = 148;
		else if (vm._npcFrame == 165 || vm._npcFrame == 94)
			vm._npcFrame = 81;
		else
			++vm._npcFrame;

		if (vm._overlayFrame > 89)
			--vm._overlayFrame;
		else if (vm._overlayFrame == 89 || vm._overlayFrame == 87 || vm._overlayFrame == 70)
			vm._overlayFrame = 62;
		else if (vm._overlayFrame == 62) {
			if (!vm.randomVariant(30))
				vm._overlayFrame = vm.randomVariant(2) ? 63 : 71;
		} else {
			++vm._overlayFrame;
		}
	}
}

void Scene4080::draw(RunawayEngine &vm) const {
	vm.drawGraphic(17, vm._roomTime / 40);
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	if (vm._entry != 4080) {
		// The left capsule stays at frame 35 until both doors start closing.
		const uint capsule = anim == 43 ? frame : 0;
		const uint light = capsule <= 35 ? 6 : capsule < 40 ? capsule - 29 : 1;
		vm.drawGraphic(28, vm._roomTime / 80);
		vm.drawGraphic(10, capsule > 72);
		vm.drawGraphic(11, capsule > 72);
		vm.drawGraphic(41, MAX(35U, capsule));
		if (anim == 45)
			vm.drawGraphic(45, frame);
		else
			vm.drawGraphic(43, capsule);
		vm.drawGraphic(13, light);
		vm.drawGraphic(15, light);
		if (vm._entry == 4081) {
			vm.drawGraphic(37, vm._npcSpeaking && vm._speechColor == 46 ? mouth : 0);
			vm.drawGraphic(39, anim == 39 ? frame : 7);
		}
	} else {
		const byte zone = vm.walkZone(vm._position);
		const bool behindMonitor = zone >= 9 && zone <= 11;
		const bool behindDoors = (!behindMonitor && vm._position.y < 467) ||
			(vm._position.x > 1330 && vm._position.x < 1760 && vm._position.y < 463);
		if (!behindMonitor)
			vm.drawGraphic(28, vm._roomTime / 80);
		if (!behindDoors) {
			vm.drawGraphic(10);
			vm.drawGraphic(11);
		}
		if (anim == 21 && frame >= 171)
			vm.drawGraphic(25, 39 + (vm._npcSpeaking ? 0 : mouth));
		else if (anim == 21 || anim == 23)
			vm.drawBrian();
		else
			vm.drawActor();

		// The railing masks Brian on the stairs, but the film crew is in front of it.
		if (vm._position.x < 435 && vm._position.y < 268)
			vm.drawGraphic(6);
		if (vm._position.x < 690 && vm._position.y < 323)
			vm.drawGraphic(7);
		if (behindMonitor)
			vm.drawGraphic(28, vm._roomTime / 80);
		if (zone == 1 || (zone == 3 && vm._position.y < 362))
			vm.drawGraphic(9);
		if (behindDoors) {
			vm.drawGraphic(10);
			vm.drawGraphic(11);
		}
		if (zone != 7 && vm._position.x > 700 && vm._position.x < 1350)
			vm.drawGraphic(12);
		vm.drawGraphic(13);
		vm.drawGraphic(15);
		if (!vm.flag(kGotArticle))
			drawFilmCrew(vm, anim, frame, mouth);
	}
	vm.drawGraphic(8, 0, -vm._camera.x);
	vm.drawGraphic(4, 0, 900 - vm._camera.x);
	vm.drawGraphic(5, 0, -vm._camera.x / 4);
}

uint Scene4080::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 21 || vm._animation == 23)
		return 80;
	return kAnimationFrameTime;
}

void Scene4080::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{21, 7, -1, 0, {201, 207, 213}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{21, 178, 153, 1}, {21, 196, 154, 1},
		{25, 57, 152, 1},
		{43, 40, 105, 1}, {43, 42, 105, 1}, {43, 89, 107, 1},
		{43, 90, 106, 1}, {43, 153, 109, 1}, {43, 165, 108, 1},
		{45, 8, 157, 2}, {45, 18, 157, 2}, {45, 25, 157, 2},
		{45, 33, 157, 2}, {45, 42, 157, 2}, {45, 52, 157, 2},
		{45, 70, 157, 2}, {45, 78, 157, 2}, {45, 86, 157, 2}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

bool Scene4080::turnToSpeak(RunawayEngine &vm) const {
	if (vm._entry == 4080 && !vm._animation && !vm._heldAnimation && !vm.flag(kGotArticle)) {
		vm._npcTalking = true;
		return vm._npcFrame == 137 && vm._overlayFrame == 92;
	}
	return true;
}

int Scene4080::actorHeight(const RunawayEngine &, Common::Point p) const {
	if (p.y < 266)
		return 62 + (p.y - 180) * 103 / 85;
	if (p.y < 366)
		return 165 + (p.y - 265) * 85 / 100;
	if (p.y < 449)
		return 250 + (p.y - 365) * 100 / 83;
	return 350 + (p.y - 448) * 105 / 151;
}

Common::U32String Scene4080::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 14 && vm.flag(kSawBox))
		return vm._strings.translate("DIVING TUBES");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene4080::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 15 && !vm.flag(kCleaning)) return 5;
	if (id == 16) return vm.flag(kGotArticle) ? 10 : 8;
	if (id == 17) return vm.flag(kGotArticle) ? 3 : 9;
	if ((id == 8 || id == 9) && vm.flag(kGotArticle)) return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene4080::actionCaption(const RunawayEngine &vm, byte id, bool use) const {

	if (!use)
		return nullptr;
	if (id == 10)
		return vm.flag(kTearSign) ? "TEAR UP SIGN" : "GET SIGN";
	if (id == 14 && (vm.has(kTube) || vm.has(kTubes) || vm.has(kHose)))
		return "GET ANOTHER DIVING TUBE";
	return nullptr;
}

bool Scene4080::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 302: // Go up the stairs.
		vm.approach(382, 182, 7);
		vm.goTo(4132);
		break;
	case 303: // Look at the fire extinguisher.
		if (!vm.flag(kSawExtinguisher)) {
			vm.say(3);
			vm.approach(689, 268, 4);
			vm.say(3, 1);
			vm.setFlag(kSawExtinguisher);
		} else {
			vm.say(3, vm.randomVariant(5) ? 2 + vm.randomVariant(2) : 0);
		}
		break;
	case 304: // Take the fire extinguisher.
		if (!vm.flag(kSawExtinguisher))
			vm.say(3);
		vm.say(4, vm.flag(kSawExtinguisher) == 2 ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawExtinguisher, 2);
		break;
	case 305: // Look at the monitor.
		vm.say(5, vm.flag(kSawMonitor) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawMonitor);
		break;
	case 306: // Turn on the monitor.
		if (!vm.flag(kSawMonitor)) {
			vm.say(5);
			vm.delay(500);
			vm.say(6);
			vm.setFlag(kSawMonitor);
		} else {
			vm.say(6, vm.randomVariant(2));
		}
		break;
	case 307: // Look at the sea-lock chamber.
	case 308: // Open the sea-lock chamber.
	case 317: // Look at Camille.
	case 333: // Look at the mini-sub.
	case 334: // Take the mini-sub.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 309: // Look at the left sea-lock capsule.
	case 311: // Look at the right sea-lock capsule.
		vm.say(9, vm.flag(kSawCapsule) ? vm.randomVariant(3) : action == 311);
		vm.setFlag(kSawCapsule);
		break;
	case 310: // Open the left sea-lock capsule.
	case 312: // Open the right sea-lock capsule.
		if (vm.flag(kCleaning)) {
			if (!vm.flag(kTriedCapsule)) {
				vm.say(10, 2);
				vm.say(10, 3);
				vm.setFlag(kTriedCapsule);
			} else {
				vm.say(10, 2 + vm.randomVariant(2));
			}
		} else if (vm.randomVariant(3)) {
			vm.say(10, vm.randomVariant(2));
		} else {
			vm.sayGlobal(32, vm.randomVariant(2));
		}
		break;
	case 313: // Look at the swim fins.
		if (vm.flag(kCleaning)) {
			vm.say(13, vm.flag(kSawFins) == 2 && vm.randomVariant(2) ? vm.randomVariant(2) : 2);
			vm.setFlag(kSawFins, 2);
		} else if (!vm.flag(kSawFins)) {
			vm.approach(1747, 309, 1);
			vm.say(13, 1);
			vm.setFlag(kSawFins);
		} else {
			vm.say(13, vm.randomVariant(4) != 0);
		}
		break;
	case 314: // Take the swim fins.
	case 322: // Take the oxygen tanks.
	case 323: // Look at the diving goggles.
		vm.say(action - 300, vm.flag(kCleaning) ? 2 : vm.randomVariant(2));
		break;
	case 315: // Look at Dean.
		if (!vm.flag(kAskedAdventure)) {
			vm.say(15, vm.randomVariant(2));
		} else {
			vm.say(15, vm.flag(kSawDeanAtWork) ? vm.randomVariant(3) : 2);
			vm.setFlag(kSawDeanAtWork);
		}
		break;
	case 316: // Talk to Dean.
		vm.say(80, 10);
		if (vm.flag(kDeanGreeting) && !vm.randomVariant(4)) {
			vm.reply(90, 11);
			vm.setFlag(kDeanGreeting, 2);
		} else {
			vm.reply(90, 10);
			if (!vm.flag(kDeanGreeting))
				vm.setFlag(kDeanGreeting);
		}
		vm.converse();
		break;
	case 318: // Talk to Camille.
		vm.say(18);
		vm.reply(vm.randomVariant(2) ? 0 : 18, 1);
		vm.approach(455, 448, 5);
		vm.reply(18, 2);
		vm.converse();
		break;
	case 319: // Look at the sign.
		vm.say(19, vm.randomVariant(3));
		break;
	case 320: // Take or tear up the sign.
		vm.say(20, vm.flag(kTearSign) ? 2 : vm.flag(kAskedAdventure) && !vm.flag(kGotArticle));
		break;
	case 321: // Look at the oxygen tanks.
		vm.say(21, vm.randomVariant(2) + vm.flag(kCleaning));
		break;
	case 324: // Take the diving goggles.
		// The original requests the missing line 40814080. Use the fins'
		// equivalent response about taking the gear before diving.
		if (!vm.flag(kCleaning))
			vm.say(24);
		else if (vm.randomVariant(2))
			vm.say(14, 2);
		else
			vm.say(22, 2);
		break;
	case 325: // Look at the weight belt.
		vm.say(25, vm.flag(kSawBelt) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawBelt);
		break;
	case 326: // Take the weight belt.
		if (vm.randomVariant(2)) {
			vm.say(26, 1);
			if (vm.flag(kCleaning)) {
				vm.delay(200);
				vm.say(26, 2);
			}
		} else {
			vm.say(26);
		}
		break;
	case 327: // Look inside the box of diving tubes.
		if (!vm.flag(kSawBox))
			vm.moveHead(RunawayHeadMovement::kDown, 1);
		vm.say(27, vm.flag(kSawBox) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawBox);
		break;
	case 328: // Take a diving tube from the box.
		if (vm.has(kHose)) {
			vm.say(28, 7);
		} else if (vm.flag(kJoinedTubes) && vm.flag(kDivePlan)) {
			if (!vm.has(kCaseKey)) {
				vm.say(28, 7);
				vm.say(28, 8);
				break;
			}
			vm.say(28, 5);
			vm.reach(4, 3);
			vm.queueTake(kTubes);
			vm.changeFlag(kUsedTies);
			vm.receive(kHose, 28, 6);
			vm.checkDive(kHose);
		} else if (vm.has(kTubes)) {
			vm.say(28, 4);
		} else if (vm.has(kTube)) {
			vm.say(28, 2);
			vm.reach(4, 3);
			vm.queueTake(kTube);
			vm.receive(kTubes, 28, 3);
		} else {
			if (!vm.flag(kSawBox)) {
				vm.moveHead(RunawayHeadMovement::kDown, 1);
				vm.say(27);
			}
			vm.say(28);
			vm.reach(4, 3);
			vm.setFlag(kSawBox);
			vm.receive(kTube, 28, 1);
		}
		break;
	case 329: // Give Dean the sketch pad.
		if (!vm.has(kMarker)) {
			vm.say(29);
			break;
		}
		vm.say(29, 1);
		vm.say(16, vm.restoredContentEnabled() ? vm.randomVariant(2) : 0);
		vm.approach(455, 448, 6);
		vm.say(29, 2);
		vm.reply(29, 3);
		vm.say(29, 4);
		vm.fadeRoom(500, false);
		vm.delay(1000);
		vm.animate(25, 0, 0);
		vm.music(7, 1000, 0);
		vm.reply(50, 10, 47);
		vm.fadeRoom(500, true);
		// Brian changes the cue card after Dean finishes each pair of lines.
		for (uint i = 0; i < 2; ++i) {
			vm.reply(50, 20 + i * 4);
			vm.reply(50, 21 + i * 4);
			vm.animate(25, 0, 4);
			vm.effect(155 + i);
			vm.animate(25, 5, 13);
			vm.animate(25, 0, 0);
		}
		vm.reply(29, 6);
		vm.reply(29, 7);
		vm.reply(29, 8, 47);
		vm.music(1, 3000, 3000);
		vm.animate(25, 25, 39);
		vm.reply(29, 9, 47);
		vm.animate(21, 171, 178);
		vm.reply(29, 10);
		vm.animate(21, 189, 214);
		vm.delay(420);
		vm.footstep(7, 300, 100);
		vm.delay(360);
		vm.footstep(7, 200, 100);
		vm.delay(360);
		vm.effect(150);
		vm.reply(29, 11);
		vm.say(29, 12);
		vm.effect(151);
		vm.delay(800);
		vm.reply(29, 13);
		if (vm.restoredContentEnabled())
			vm.reply(29, 14);
		vm.animate(25, 50, 65);
		vm.changeFlag(kGotArticle);
		vm.receive(kArticle, 29, 15);
		vm.setPosition(762, 542, 4);
		vm.checkDive(kArticle);
		break;
	case 330: // Give Dean the wine jugs.
		vm.sayGlobal(vm.flag(kJugContents) ? 2 : 300);
		break;
	case 331: // Return the wine jugs to Camille.
		vm.sayGlobal(304, vm.flag(kJugContents) != 0);
		break;
	default: return false;
	}
	return true;
}

void Scene4080::beginDialogue(RunawayEngine &vm, uint) const {
	// After Dean's sales pitch, only one of these topics is offered per conversation.
	const byte questions[] = {17, 25, 27};
	const uint count = vm.flag(kDeanGreeting) == 2 ? 3 : 2;
	vm.enableQuestion(vm.flag(kAskedGrassick) ? questions[vm.randomVariant(count)] : 17);
	vm.enableQuestion(vm.flag(kDeanGreeting) ? 22 : 20);
	vm.enableQuestion(vm.flag(kAskedArticle) ? 24 : 23, vm.flag(kAskedPaper));
	vm.enableQuestion(vm.flag(kAskedLunch) ? 52 : 51);
}

void Scene4080::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	switch (topic.question) {
	case 15:
		if (vm.flag(kAskedDeanAboutDive) && !vm.randomVariant(4)) {
			// The English release files Dean's short reply under Brian's row.
			vm.reply(vm._audio.findLine(40890160) < 0 ? 80 : 90, 16);
		} else {
			vm.reply(90, 15);
		}
		vm.setFlag(kAskedDeanAboutDive);
		break;
	case 17:
		if (vm.flag(kAskedGrassick) && vm.randomVariant(4)) {
			vm.reply(90, 18);
			break;
		}
		vm.reply(90, 17);
		vm.reply(90, 18);
		vm.reply(90, 19);
		vm.setFlag(kAskedGrassick);
		break;
	case 20:
		vm.reply(70, 20, RunawayEngine::kCamilleColor);
		vm.reply(90, 21);
		break;
	case 23: vm.setFlag(kAskedArticle); break;
	case 25:
		vm.reply(90, vm.flag(kAskedDeanAboutJoshua) && vm.randomVariant(4) ? 26 : 25);
		vm.setFlag(kAskedDeanAboutJoshua);
		break;
	case 27:
		vm.say(80, 28);
		vm.reply(90, 20);
		vm.reply(70, 20, RunawayEngine::kCamilleColor);
		vm.reply(90, 28);
		break;
	case 40: case 42: case 43: case 44: vm.say(80, 41); break;
	case 51: vm.setFlag(kAskedLunch); break;
	case 29:
		if (vm.flag(kAskedLunch) && !vm.flag(kAskedAdventure)) {
			vm.approach(838, 505, 4);
			vm.say(80, 35);
			vm.setFlag(kAskedAdventure);
		}
		break;
	}
}

void Scene4080::cancelDialogue(RunawayEngine &vm) const {
	vm.farewell(29);
}

void Scene4080::drawFilmCrew(RunawayEngine &vm, uint anim, uint frame, uint mouth) {
	const bool filming = vm._backgroundLine >= 0 && vm._speechIndex < 0 && !vm._npcTalking && !anim;
	const byte speaker = filming ? vm._backgroundColor : vm._npcSpeaking ? vm._speechColor : 0;
	if (filming) {
		mouth = vm._audio.mouth(vm._roomTime - vm._backgroundStart, true);
		const uint line = (vm._audio.lineId(vm._backgroundLine) / 10) % 100;
		if (line < 70) {
			anim = 21;
			if (line < 10)
				frame = 105;
			else if (line < 30)
				frame = line % 2 && line >= 20 ? 18 : 0;
			else if (line < 60) {
				anim = line >= 40 && line < 50 ? 23 : 21;
				frame = anim == 23 ? 44 : line >= 50 ? 64 : 38;
			} else
				frame = 81;
		}
	}
	const uint deanMouth = speaker == 46 ? mouth : 0;
	const uint camilleMouth = speaker == RunawayEngine::kCamilleColor ? mouth : 0;
	uint body = vm._npcFrame;
	uint head = body == 137 ? body + deanMouth : body;
	uint camille = vm._overlayFrame == 92 ? 92 + camilleMouth : vm._overlayFrame;

	// The close-ups of Dean's head and torso only share frame numbers during turns.
	static const byte lowerCamera[] = {21, 22, 41, 42, 43, 44};
	if (anim == 21) {
		body = frame;
		if (frame < 30 || frame == 105 || (frame >= 111 && frame <= 116)) {
			head = deanMouth;
			if (frame == 105)
				camille = 44;
			else if (frame >= 111)
				camille = lowerCamera[116 - frame];
			else
				camille = camilleMouth ? 30 + camilleMouth : 0;
		} else {
			head = frame;
			if (frame == 38 || frame == 178)
				head += deanMouth;
			else if (frame >= 49 && frame <= 64)
				head = 38 + deanMouth;
			camille = frame <= 38 ? 0 : frame == 214 ? 62 : 44;
		}
	} else if (anim == 23) {
		body = frame <= 44 ? 38 : 81;
		head = body == 38 ? body + deanMouth : body;
		camille = frame == 44 ? 44 + camilleMouth : frame;
	} else if (anim == 25) {
		// Brian changes cue cards while Dean repeats his introduction.
		if (frame < 50) {
			body = 0;
			if (frame > 0 && frame <= 13)
				body = frame <= 8 ? 10 + frame : 15 + frame;
			head = deanMouth;
			if (frame < 25)
				camille = camilleMouth ? 30 + camilleMouth : 0;
			else if (frame < 31)
				camille = lowerCamera[frame - 25];
			else
				camille = 44 + camilleMouth;
		} else {
			body = head = 214;
			camille = 62;
		}
	}
	vm.drawGraphic(19, head);
	vm.drawGraphic(21, body);
	vm.drawGraphic(23, camille);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
