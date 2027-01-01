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

class Scene4100 final : public RunawayScene {
public:
	bool loadMap(RunawayEngine &vm) const override;
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	bool readyForAnimation(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override { return 48; }
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"HALLWAY", {0, 480}, {0, 550}, 301, 302, 0, 3, 4, 4, nullptr},
	{"SATURN", {1115, 515}, {1300, 465}, 303, 304, 0, 1, 3, 3, nullptr},
	{"MUG", {1067, 496}, {1075, 453}, 305, 306, 0, 1, 1, 2, "TAKE A PEN FROM THE MUG"},
	{"SKETCH PAD", {1115, 515}, {1300, 515}, 307, 308, 0, 0, 1, 2, nullptr},
	{"STATUE", {595, 416}, {595, 416}, 309, 310, 0, 1, 1, 2, nullptr},
	{"WHAT MAY BE A NEW INVENTION BY SATURN", {1115, 515}, {1300, 515}, 311, 312, 0, 0, 1, 2, nullptr},
	{"STRANGE YELLOW DEVICE", {1115, 515}, {1300, 465}, 313, 314, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kHelmet, 2, 320, "GIVE # TO @"}, // Give Saturn the telepathic helmet.
	{kTubes, 2, 334, "GIVE # TO @"}, // Give Saturn the diving tubes.
	{kHose, 2, 320, "GIVE # TO @"}, // Give Saturn the makeshift hose.
	{kJugs, 2, 336, "GIVE # TO @"}, // Give Saturn the wine jugs.
	{kHourglass, 2, 322, "GIVE # TO @"}, // Give Saturn the hourglass.
	{kTrident, 2, 339, "GIVE # TO @"}, // Give Saturn the trident.
	{kWatchFork, 2, 321, "GIVE # TO @"}, // Give Saturn the watch-fork.
	{kSketchPad, 2, 323, "GIVE # TO @"}, // Give Saturn the sketch pad.
	{kArticle, 2, 320, "GIVE # TO @"}, // Give Saturn the scientific article.
	{kMagnets, 2, 335, "GIVE # TO @"}, // Give Saturn the electromagnets.
	{kMarker, 2, 323, "GIVE # TO @"}, // Give Saturn the marker.
	{0, 2, 325, "GIVE # TO @"}, // Give Saturn another item.
	{kSand, 3, 327, "FILL THE MUG WITH SAND"}, // Fill the mug with sand.
	{kSaw, 3, 333, nullptr}, // Use the saw on the mug.
	{kMarker, 3, 328, "LEAVE THE MARKER PEN WHERE IT WAS"}, // Put the marker back in the mug.
	{kSaw, 4, 333, nullptr}, // Use the saw on the sketch pad.
	{kMarker, 4, 338, nullptr}, // Use the marker on the sketch pad.
	{kHelmet, 5, 329, "PUT # ONTO @"}, // Put the telepathic helmet on Neptune.
	{kTube, 5, 330, "PUT # ONTO @"}, // Put one diving tube on Neptune.
	{kTubes, 5, 330, "PUT # ONTO @"}, // Put the diving tubes on Neptune.
	{kHose, 5, 330, "PUT # ONTO @"}, // Put the makeshift hose on Neptune.
	{kTrident, 5, 331, nullptr}, // Return the trident to Neptune.
	{kSaw, 5, 333, nullptr}, // Use the saw on Neptune.
	{kSaw, 6, 333, nullptr}, // Use the saw on the electromagnets.
	{kSaw, 7, 333, nullptr} // Use the saw on the mini-sub.
};

const Response kResponses[] = {
	{301, 1}, // Look down the hallway.
	{320, 20}, // Give Saturn the helmet, hose or article.
	{323, 23}, // Give Saturn the sketch pad or marker.
	{327, 27}, // Fill the mug with sand.
	{329, 29}, // Put the telepathic helmet on Neptune.
	{330, 30}, // Put the diving tubes or hose on Neptune.
	{335, 35}, // Give Saturn the electromagnets.
	{338, 38}, // Use the marker on the sketch pad.
	{339, 39} // Give Saturn the trident.
};

const Topic kTopics[] = {
	{0, 0, 10, 10, 10, true, true},
	{0, 1, 11, 11, 11, true, true},
	{0, 2, 0, 12, 12, false, true},
	{0, 3, 12, 15, 15, true, true},
	{0, 4, 13, 16, 16, false, true},
	{0, 5, 20, 17, 17, false, true},
	{0, 6, 0, 18, 18, false, true},
	{0, 7, 255, 21, 21, true, false},
	{10, 0, 10, 30, 30, true, true},
	{10, 1, 10, 31, 31, false, true},
	{10, 2, 0, 32, 32, true, false},
	{11, 0, 11, 35, 35, true, true},
	{11, 1, 11, 44, 44, true, true},
	{11, 2, 11, 45, 45, true, true},
	{11, 3, 0, 47, 255, true, false},
	{12, 0, 12, 50, 50, true, true},
	{12, 1, 12, 51, 51, true, true},
	{12, 2, 12, 52, 52, true, true},
	{12, 3, 0, 54, 54, true, false},
	{13, 0, 13, 60, 60, true, true},
	{13, 1, 13, 61, 61, true, true},
	{13, 2, 13, 62, 62, true, true},
	{13, 3, 0, 63, 63, true, false},
	{20, 0, 0, 70, 70, true, true},
	{20, 1, 255, 72, 72, true, true},
	{20, 2, 0, 75, 70, true, true},
	{30, 0, 0, 80, 70, true, true},
	{30, 1, 255, 81, 81, true, true},
	{30, 2, 0, 84, 70, true, true}
};

void askAboutDevice(RunawayEngine &vm, bool alternateIntro = false) {
	if (!vm.flag(kSawDevice)) {
		if (alternateIntro) {
			vm.say(0);
			vm.reply(0, 1);
			vm.say(0, 2);
		} else {
			vm.say(4);
			vm.reply(4, 1);
		}
		vm.delay(400);
		vm.reply(4, 2);
		vm.say(4, 3);
		vm.reply(4, 4);
		vm.setFlag(kSawDevice);
	} else if (vm.randomVariant(2)) {
		vm.say(4, 5);
		vm.reply(4, 2);
	} else {
		vm.say(4, 6);
		vm.reply(4, 7);
	}
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kMask}, {6, RoomGraphic::kPatch}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kPatch}, {10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation},
	{14, RoomGraphic::kAnimation}, {16, RoomGraphic::kAnimation}, {18, RoomGraphic::kMask},
	{19, RoomGraphic::kAnimation}, {21, RoomGraphic::kAnimation}, {23, RoomGraphic::kAnimation}
};

static const Scene4100 kWorkshopScene;

const Room kScene4100 = {
	kWorkshop, 1828, 600, 25, {100, 0, 704, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kWorkshopScene
};

bool Scene4100::loadMap(RunawayEngine &vm) const {
	// RESOURCE.D10 is missing the magnets on Saturn's desk.
	ChunkArchive maps;
	return maps.open("RESOURCE.001", 14, true) && vm.loadWalkMap(maps, 11);
}

void Scene4100::init(RunawayEngine &vm, bool) const {
	if (vm.flag(kCleaning))
		vm._npcFrame = 220;
}

void Scene4100::enter(RunawayEngine &vm, uint entry) const {
	vm._position = Common::Point(1115, 515);
	vm._facing = 1;
	if (entry == 4102) {
		vm.fadeRoom(500, true);
		vm.reply(0, 3);
		vm.say(0, 4);
		vm.reply(0, 5);
	} else if (entry == 4101) {
		vm._position = Common::Point(220, 480);
		vm._facing = 3;
		vm.effect(30);
		vm.approach(320, 500, 3);
		if (vm.flag(kMetRutger) && !vm.flag(kMetSaturn)) {
			vm.say(80);
			vm.approach(1115, 515, 1);
			for (uint i = 1; i <= 4; ++i) {
				vm.say(80, i);
				vm.reply(90, i);
			}
			vm.setFlag(kMetSaturn);
			vm.converse();
		}
	}
}

void Scene4100::advance(RunawayEngine &vm) const {
	if (!vm.flag(kMetRutger) || vm._animation == 7 || vm._heldAnimation == 7)
		return;

	// Saturn works on the table, welds behind his mask, or prepares magnets.
	// Each activity has its own transition to and from a speaking pose.
	if (vm._npcFrame == 23 || vm._npcFrame == 89 || vm._npcFrame == 243) {
		if (!vm._npcTalking) {
			vm._npcDirection = -1;
			--vm._npcFrame;
		}
	} else if (vm._npcDirection < 0) {
		if (vm._npcFrame == 20 || vm._npcFrame == 86 || vm._npcFrame == 240) {
			vm._npcFrame = vm._npcFrame == 20 ? 0 : vm._npcFrame == 86 ? 60 : 220;
			vm._npcDirection = 1;
		} else {
			--vm._npcFrame;
		}
	} else if (vm._npcFrame == 0) {
		if (vm._npcTalking)
			vm._npcFrame = 20;
		else if (vm.randomVariant(2))
			vm._npcFrame = vm.randomVariant(5) < 2 ? 1 : 36;
	} else if (vm._npcFrame == 60) {
		if (vm._npcTalking)
			vm._npcFrame = 86;
		else if (vm.randomVariant(5) < 3)
			vm._npcFrame = vm.randomVariant(3) ? 103 : 61;
	} else if (vm._npcFrame == 220) {
		vm._npcFrame = vm._npcTalking ? 240 : 221;
	} else if (vm._npcFrame == 18 || vm._npcFrame == 126) {
		vm._npcFrame = 0;
	} else if (vm._npcFrame == 83) {
		vm._npcFrame = 60;
	} else if (vm._npcFrame == 239) {
		vm._npcFrame = 220;
	} else {
		switch (vm._npcFrame) {
		case 10: vm._audio.playEffect(76 + vm.randomVariant(2)); break;
		case 5: case 13: if (vm.randomVariant(5)) vm._audio.playEffect(73); break;
		case 61: vm._audio.playEffect(70 + vm.randomVariant(3)); break;
		case 112: vm._audio.playEffect(79); break;
		case 119: vm._audio.playEffect(78); break;
		}
		++vm._npcFrame;
	}
}

void Scene4100::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	if (vm._position.y < 440)
		vm.drawActor();
	vm.drawGraphic(5);
	if (vm.flag(kTookTrident))
		vm.drawGraphic(9);
	if (vm.flag(kMetRutger)) {
		uint saturn = anim == 7 ? frame : vm._npcFrame;
		const bool fork = anim == 7 && (frame == 23 || (frame >= 177 && frame < 189));
		const bool working = anim == 7 && frame >= 177;
		if (vm._npcSpeaking && (saturn == 23 || saturn == 89 || saturn == 148 || saturn == 243))
			saturn += mouth;
		vm.drawGraphic(21, vm.flag(kTookMarker) ? 2 : 1);
		vm.drawGraphic(7, saturn);
		if (saturn >= 61 && saturn <= 83)
			vm.drawGraphic(10, saturn - 60);
		if (!vm.flag(kCleaning) && !working) {
			vm.drawGraphic(14, 1);
			if (!vm.flag(kTookPad))
				vm.drawGraphic(12, 1);
		}
		if (fork)
			vm.drawGraphic(16, 1);
		if (vm.flag(kMagnetRequest) && !vm.flag(kTookMagnets))
			vm.drawGraphic(19, vm.flag(kMagnetRequest));
	}
	vm.drawGraphic(18);
	if (anim == 7)
		vm.drawBrian();
	else if (!vm._animation && anim == 23 && !vm._npcSpeaking && vm._speechIndex >= 0)
		vm.drawGraphic(23, 14 + mouth);
	else if (vm._position.y >= 440)
		vm.drawActor();
	vm.drawGraphic(4, 0, 50 - vm._camera.x / 2);
}

bool Scene4100::readyForAnimation(RunawayEngine &vm) const {
	return vm._commands.front().value != 23 || vm._inventory || turnToSpeak(vm);
}

uint Scene4100::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 7)
		return 80;
	return kAnimationFrameTime;
}

void Scene4100::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 7 && vm._animationLast == 217)
		vm._npcFrame = 23;
}

bool Scene4100::turnToSpeak(RunawayEngine &vm) const {
	if (vm.flag(kMetRutger) && vm._heldAnimation != 7) {
		vm._npcTalking = true;
		return vm._npcFrame == 23 || vm._npcFrame == 89 || vm._npcFrame == 243;
	}
	return true;
}

int Scene4100::actorHeight(const RunawayEngine &, Common::Point p) const {
	return MIN(455, 431 + (p.y > 504 ? (p.y - 504) * 12 / 35 : (p.y - 504) * 176 / 111) + MIN(0, p.x - 806) / 9);
}

Common::U32String Scene4100::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 5 && vm.flag(kSawStatue)) return vm._strings.translate("NEPTUNE");
	if (id == 6 && vm.flag(kSawDevice)) return vm._strings.translate(vm.flag(kMagnetRequest) == 1 ? "ELECTRO-MAGNET" : "ELECTRO-MAGNETS");
	if (id == 7 && vm.flag(kAskedSub)) return vm._strings.translate("MINI-SUB");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene4100::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (!vm.flag(kMetRutger) && id != 1 && id != 5) return 0;
	if (id == 8) return vm.flag(kMagnetRequest) ? 2 : 7;
	if (id == 9 && !vm.flag(kMagnetRequest)) return vm.flag(kTookPad) ? 0 : 4;
	if (id == 4 && (vm.flag(kTookPad) || vm.flag(kMagnetRequest))) return 0;
	if (id == 10 && vm.flag(kMagnetRequest) != 2) return 0;
	if (id == 6 || id == 9 || id == 10) return vm.flag(kMagnetRequest) && !vm.flag(kTookMagnets) ? 6 : 0;
	if (id == 7 && vm.flag(kCleaning)) return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene4100::actionCaption(const RunawayEngine &vm, byte id, bool use) const {

	if (!use)
		return nullptr;
	if (id == 3 && vm.flag(kTookMarker))
		return "TAKE ANOTHER MARKER PEN";
	if (id == 4 && vm.flag(kAskedPad))
		return "ASK SATURN FOR THE SKETCH PAD";
	if (id == 5 && vm.flag(kSawStatue) && !vm.flag(kTookTrident))
		return "TAKE TRIDENT";
	if (id == 6 && vm.flag(kMagnetRequest) == 1 && vm.flag(kAskedMagnets))
		return "ASK SATURN FOR THE ELECTRO-MAGNET";
	return nullptr;
}

bool Scene4100::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 302: // Go into the hallway.
		vm.approach(250, 480, 6);
		vm.effect(30);
		vm.goTo(4123);
		break;
	case 303: // Look at Saturn.
		vm.say(3, vm.randomVariant(2));
		break;
	case 304: // Talk to Saturn.
		if (!vm.flag(kCleaning)) {
			vm.say(80, 8);
			vm.reply(90, 8);
			vm.converse();
		} else {
			askAboutDevice(vm);
		}
		break;
	case 305: // Look at the mug.
		vm.say(5, vm.flag(kSawMug));
		vm.setFlag(kSawMug);
		break;
	case 306: // Take a pen from the mug.
		if (!vm.flag(kTookMarker)) {
			vm.say(6);
			vm.approach(1067, 496, 1);
			vm.say(6, 1);
			vm.reply(6, 2);
			vm.approach(1067, 496, 0);
			vm.reach(5, 0);
			vm.changeFlag(kTookMarker);
			vm.receive(kMarker, 6, 3);
		} else {
			vm.say(6, 4 + vm.randomVariant(2));
		}
		break;
	case 307: // Look at the sketch pad.
		vm.say(7, vm.flag(kAskedPad) != 0);
		break;
	case 308: // Take the sketch pad or ask Saturn for it.
		if (vm.flag(kAskedPad) == 2) {
			vm.say(8, 12);
			break;
		}
		if (vm.flag(kAskedPad) && !vm.flag(kAskedLunch) && vm.randomVariant(2)) {
			vm.say(8, 6);
			break;
		}
		if (!vm.flag(kAskedPad) || !vm.flag(kAskedLunch)) {
			vm.say(8, vm.flag(kAskedPad) ? 4 : 0);
			vm.approach(1115, 515, 1);
			vm.say(8, vm.flag(kAskedPad) ? 5 : 1);
			if (!vm.flag(kAskedPad) || vm.randomVariant(2)) {
				vm.reply(8, 2);
				vm.delay(vm.flag(kAskedPad) ? 2000 : 500);
			}
			vm.reply(8, 3);
			vm.setFlag(kAskedPad);
		}
		if (vm.flag(kAskedLunch)) {
			vm.approach(1115, 515, 1);
			vm.say(8, 7);
			vm.reply(8, 8);
			vm.say(8, 9);
			vm.reply(8, 10);
			vm.say(8, 11);
			vm.setFlag(kAskedPad, 2);
		}
		break;
	case 309: // Look at the statue of Neptune.
		vm.say(9, vm.flag(kTookTrident) ? 2 : vm.flag(kSawStatue));
		vm.setFlag(kSawStatue);
		break;
	case 310: // Take the statue or the trident.
		if (vm.flag(kTookTrident)) {
			if (vm.randomVariant(2))
				vm.sayGlobal(7);
			else {
				vm.say(10);
				vm.delay(400);
				vm.say(10, 3);
			}
			break;
		}
		if (!vm.flag(kSawStatue)) {
			vm.say(9);
			vm.setFlag(kSawStatue);
		}
		vm.say(10);
		vm.delay(700);
		vm.say(10, 1);
		vm.reach(5, 0);
		vm.changeFlag(kTookTrident);
		vm.receive(kTrident, 10, 2);
		break;
	case 311: // Inspect Saturn's electromagnets.
		vm.say(11, vm.flag(kSawDevice));
		if (!vm.flag(kSawDevice)) {
			vm.approach(1115, 515, 1);
			askAboutDevice(vm, vm.restoredContentEnabled());
		}
		break;
	case 312: // Take the magnets or ask Saturn for one.
		if (!vm.flag(kSawDevice)) {
			vm.say(12, 10);
		} else if (vm.flag(kMagnetRequest) < 2) {
			if (vm.flag(kAskedMagnets)) {
				vm.say(12, 3);
				if (vm.restoredContentEnabled())
					vm.say(12, 4);
			} else {
				vm.approach(1115, 515, 1);
				vm.say(12);
				vm.reply(12, 1);
				vm.say(12, 2);
				vm.setFlag(kAskedMagnets);
			}
		} else {
			vm.approach(1115, 515, 1);
			vm.say(12, vm.flag(kAskedMagnets) ? 5 : 11);
			vm.reply(12, 6);
			vm.approach(1179, 531, 1);
			vm.reach(5, 0);
			vm.changeFlag(kTookMagnets);
			vm.receive(kMagnets, 12, 7);
			if (vm.flag(kAskedMagnets)) {
				vm.say(12, 8);
				vm.reply(12, 9);
			}
		}
		break;
	case 313: // Inspect the yellow mini-sub.
		vm.say(13, vm.flag(kAskedSub));
		if (vm.flag(kAskedSub)) {
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(13, 2);
		}
		break;
	case 314: // Take the mini-sub.
		vm.say(14, vm.randomVariant(2));
		break;
	case 321: // Give Saturn the watch-fork.
		if (vm.flag(kAskedPad) != 2) {
			vm.sayGlobal(10);
			break;
		}
		vm.say(21);
		vm.approach(1115, 515, 1);
		vm.say(21, 1);
		vm.animate(23, 0, 0);
		vm.animate(23, 0, 13);
		vm.reply(21, 2);
		vm.say(21, 3);
		vm.movie(63);
		vm.animate(7, 23, 23);
		vm.say(21, 11);
		vm.reply(21, 12);
		vm.reply(21, 13);
		vm.animate(7, 177, 185);
		vm.animate(7, 186, 200, true);
		vm.fadeRoom(500, false);
		vm.delay(1000);
		vm.animate(7, 205, 217, true);
		vm.fadeRoom(500, true);
		vm.setPosition(1115, 515, 1);
		vm.say(21, 20);
		vm.reply(21, 21);
		vm.say(21, 22);
		vm.reply(21, 23);
		vm.approach(1182, 549, 1);
		vm.reach(5, 3);
		vm.queueTake(kWatchFork);
		vm.changeFlag(kTookPad);
		vm.receive(kSketchPad, 21, 24);
		break;
	case 322: // Give Saturn the hourglass.
		vm.say(22);
		break;
	case 325: // Give Saturn another item.
		vm.sayGlobal(11, 2);
		break;
	case 328: // Put the marker back in the mug.
	case 331: // Return the trident to Neptune.
		vm.sayGlobal(21);
		break;
	case 333: // Use the saw on Saturn's belongings.
		if (vm.randomVariant(2))
			vm.sayGlobal(2);
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		break;
	case 334: // Give Saturn the diving tubes.
		vm.sayGlobal(26);
		break;
	case 336: // Give Saturn the wine jugs.
		if (vm.flag(kJugContents) == 2)
			vm.say(22);
		else
			vm.sayGlobal(vm.flag(kJugContents) ? 26 : 300);
		break;
	default: return false;
	}
	return true;
}

void Scene4100::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(10, !vm.flag(kTookHelmet));
	vm.enableQuestion(12, !vm.flag(kDivePlan));
	if (vm.flag(kAskedSaturnAboutJoshua) && vm.randomVariant(4))
		vm.setAnswer(12, 14);
	vm.setAnswer(52, 52 + vm.randomVariant(2));
	vm.enableQuestion(16, vm.flag(kDivePlan));
	vm.enableQuestion(31, vm.flag(kAskedHelmet));
	if (vm.flag(kDivePlan) && !vm.flag(kTookHelmet))
		vm.enableQuestion((vm.flag(kFirstReply) && !vm.flag(kFirstMessage)) ||
			(vm.flag(kSecondReply) && !vm.flag(kSecondMessage)) ? 17 : 18);
}

void Scene4100::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	switch (topic.question) {
	case 12:
		vm.setFlag(kAskedSaturnAboutJoshua);
		if (topic.answer == 12) {
			vm.say(80, 13);
			vm.reply(90, 13);
		}
		break;
	case 15: vm.setFlag(kAskedSub); break;
	case 35:
		vm.say(80, 36);
		vm.delay(3000);
		vm.say(80, 37);
		vm.reply(90, 37);
		vm.say(80, 38);
		vm.animate(7, 128, 148);
		vm.reply(90, 38);
		vm.animate(7, 159, 168);
		vm.reply(90, 39);
		vm.reply(90, 40);
		vm.animate(7, 170, 175);
		vm.setPosition(1115, 515, 1);
		vm.reply(90, 41);
		vm.say(80, 42);
		vm.reply(90, 42);
		vm.say(80, 43);
		vm.reply(90, 43);
		if (!vm.flag(kDivePlan))
			vm.setFlag(kDivePlan);
		break;
	case 45:
		if (vm._restoredContent) {
			vm.say(80, 46);
			vm.reply(90, 46);
		}
		break;
	case 70: case 75: case 80: case 84: vm.say(80, 71); break;
	case 72:
		vm.say(80, 73);
		vm.approach(320, 500, 5);
		vm.say(80, 74);
		vm.setFlag(kFirstMessage);
		break;
	case 81:
		vm.say(80, 82);
		vm.reply(90, 82);
		vm.say(80, 83);
		vm.setFlag(kSecondMessage);
		break;
	}
	if (vm._page == 255 && vm.flag(kDivePlan) == 1) {
		vm.say(80, 25);
		vm.reply(90, 25);
		vm.setFlag(kDivePlan, 2);
	}
}

void Scene4100::cancelDialogue(RunawayEngine &vm) const {
	vm.farewell(21);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
