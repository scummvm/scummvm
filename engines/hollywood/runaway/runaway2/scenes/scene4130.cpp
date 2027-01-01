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

class Scene4130 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;

private:
	static void leaveCamille(RunawayEngine &vm, uint call);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {275, 440}, {207, 397}, 301, 302, 1, 0, 1, 2, "OPEN #"},
	{"DOOR", {718, 332}, {718, 304}, 303, 304, 1, 0, 1, 2, "OPEN #"},
	{"PANEL", {275, 440}, {265, 415}, 305, 306, 0, 1, 1, 2, "ENTER PASSWORD"},
	{"PANEL", {718, 332}, {761, 289}, 307, 308, 0, 1, 1, 2, "ENTER PASSWORD"},
	{"STAIRS", {776, 405}, {811, 557}, 309, 310, 0, 1, 4, 4, "GO TO THE SEA-LOCK ROOM"},
	{"HOSE", {}, {367, 369}, 311, 312, 0, 0, 1, 2, "OPEN GLASS CASE"},
	{"HAMMER", {}, {447, 369}, 313, 314, 0, 0, 1, 2, "GET #"},
	{"AXE", {}, {500, 369}, 315, 316, 0, 0, 1, 2, "OPEN GLASS CASE"},
	{"FIRE HYDRANT", {}, {355, 369}, 317, 318, 0, 0, 1, 2, "OPEN #"},
	{"CAMILLE", {687, 408}, {900, 460}, 319, 320, 0, 1, 3, 3, nullptr}
};

const ItemAction kItems[] = {
	{kCaseKey, 6, 321, "OPEN GLASS CASE"}, // Unlock the glass case for the hose.
	{kTrident, 6, 325, nullptr}, // Pry the case open for the hose with the trident.
	{kSaw, 6, 325, nullptr}, // Break the case open for the hose with the saw.
	{kCaseKey, 8, 321, "OPEN GLASS CASE"}, // Unlock the glass case for the axe.
	{kTrident, 8, 325, nullptr}, // Pry the case open for the axe with the trident.
	{kSaw, 8, 325, nullptr}, // Break the case open for the axe with the saw.
	{kTube, 9, 322, nullptr}, // Connect one diving tube to the hydrant.
	{kTubes, 9, 323, nullptr}, // Connect the diving tubes to the hydrant.
	{kHose, 9, 324, "CONNECT MAKESHIFT HOSE ONTO FIRE HYDRANT"}, // Connect the makeshift hose to the hydrant.
	{kJugs, 9, 326, "FILL THE WINE JUGS WITH WATER"}, // Fill the wine jugs at the hydrant.
	{kJugs, 10, 327, "RETURN THE WINE JUGS TO CAMILLE"} // Return the wine jugs to Camille.
};

const Response kResponses[] = {
	{301, 1}, // Look at the door to the bow.
	{309, 9} // Look at the stairs.
};

const Topic kTopics[] = {
	{0, 0, 10, 15, 15, true, true},
	{0, 1, 11, 16, 16, true, true},
	{0, 2, 0, 18, 18, false, true},
	{0, 3, 0, 22, 19, false, true},
	{0, 4, 0, 23, 23, false, true},
	{0, 5, 255, 27, 255, true, false},
	{10, 0, 10, 30, 255, true, true},
	{10, 1, 10, 32, 32, true, true},
	{10, 2, 20, 33, 33, true, true},
	{10, 3, 0, 34, 255, true, false},
	{11, 0, 11, 40, 40, true, true},
	{11, 1, 11, 42, 42, true, true},
	{11, 2, 11, 43, 43, true, true},
	{11, 3, 11, 45, 45, true, true},
	{11, 4, 0, 49, 49, true, false},
	{20, 0, 20, 55, 55, true, true},
	{20, 1, 30, 57, 57, true, false},
	{30, 0, 30, 60, 60, true, true},
	{30, 1, 30, 61, 61, true, true},
	{30, 2, 30, 62, 62, true, true},
	{30, 3, 10, 64, 255, true, false}
};

} // End of anonymous namespace

static const Hotspot kDoorToHall = {"DOOR", {275, 440}, {207, 397}, 301, 302, 1, 0, 4, 4, "GO TOWARDS THE BOW"};
static const Hotspot kDoorToTank = {"DOOR", {718, 332}, {718, 304}, 303, 304, 1, 0, 4, 4, "GO TO THE CARGO HOLD"};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kAnimation},
	{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kAnimation}, {19, RoomGraphic::kAnimation},
	{21, RoomGraphic::kAnimation}, {23, RoomGraphic::kAnimation}, {25, RoomGraphic::kAnimation},
	{27, RoomGraphic::kAnimation}, {29, RoomGraphic::kAnimation}, {31, RoomGraphic::kAnimation},
	{33, RoomGraphic::kAnimation}, {35, RoomGraphic::kAnimation}, {37, RoomGraphic::kPatch},
	{38, RoomGraphic::kAnimation}
};

static const Scene4130 kStairwellScene;

const Room kScene4130 = {
	kStairwell, 1024, 600, 40, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kStairwellScene
};

void Scene4130::init(RunawayEngine &vm, bool) const {
	vm._npcFrame = 49;
	vm._seatedFrame = 0;
}

void Scene4130::enter(RunawayEngine &vm, uint entry) const {
	const bool wine = vm.flag(kOfferedWine) && !vm.flag(kTookWine);
	vm.setFlag(kCamilleAway, entry == 4132 || (!wine && (vm.flag(kGotArticle) || (vm.flag(kMetCamilleOnYacht) && vm.randomVariant(2)))));
	vm.setFlag(kTriedPassing, 0);
	if (entry == 4132) {
		vm._position = Common::Point(776, 405);
		vm._facing = 0;
		vm.animate(31, 0, 31);
		return;
	}
	vm._position = entry == 4130 ? Common::Point(275, 440) : Common::Point(718, 332);
	vm._facing = entry == 4130 ? 3 : 4;
	vm.moveDoor(entry == 4130 ? 5 : 7, false);
	vm.animate(entry == 4130 ? 33 : 35, 0, 8);
	vm.setPosition(vm._position.x, vm._position.y, vm._facing);
	if (!vm.flag(kMetCamilleOnYacht)) {
		vm.approach(687, 408, 2);
		vm.say(80);
		vm.reply(90);
		vm.say(80, 1);
		vm.animate(17, 0, 21, true);
		vm.reply(90, 1);
		vm.say(80, 2);
		vm.animate(17, 32, 38);
		vm.say(80, 3);
		vm.reply(90, 3);
		vm.reply(90, 4);
		vm.animate(17, 37, 32);
		vm.say(80, 5);
		vm.reply(90, 5);
		vm.reply(90, 6);
		vm.setFlag(kMetCamilleOnYacht);
		leaveCamille(vm, 0);
		vm.reach(2, 0);
		vm.animate(25, 0, 30);
		vm.goTo(4080);
	} else if (wine) {
		vm.say(80, 10);
		vm.reply(90, 10);
		vm.approach(687, 408, 3);
		vm.moveHead(RunawayHeadMovement::kDown, 1);
		vm.say(0);
		vm.reply(0, 1);
		vm.say(0, 2);
		vm.reply(0, 3);
		vm.delay(250);
		vm.say(0, 4);
		vm.reach(4, 2);
		vm.changeFlag(kTookWine);
		vm.showItem(kJugs, 1);
		vm.say(0, 5);
		vm.reply(0, 6);
		vm.hideItem();
		vm.reply(0, 7);
		vm.say(0, 8);
		vm.animate(15, 54, 49);
		vm.animate(15, 72, 94, true);
		vm.reply(70, 1, 46);
		vm.changeFlag(kCamilleAway);
	}
}

void Scene4130::advance(RunawayEngine &vm) const {
	if (vm.flag(kCamilleAway))
		return;
	if (vm._npcTalking || vm._animation == 17) {
		if (vm._npcFrame < 55)
			++vm._npcFrame;
	} else if (vm._npcFrame > 49) {
		--vm._npcFrame;
	}
	vm._npcBlink = !vm._npcBlink && vm._npcFrame == 55 && vm._animation != 15 && !vm.randomVariant(15);
}

void Scene4130::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint hall = vm.doorFrame(5);
	vm.drawGraphic(9, anim == 27 && frame >= 35);
	uint panel = 0;
	if (anim == 29 && frame < 31)
		panel = (frame >= 9) + (frame >= 13) + (frame >= 18) + (frame >= 23);
	vm.drawGraphic(11, panel);
	vm.drawGraphic(5, hall);
	vm.drawGraphic(13, anim == 21 ? 126 + frame : hall);
	vm.drawGraphic(7, anim == 23 ? 126 : vm.doorFrame(7));
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	if (anim == 15)
		vm.drawGraphic(15, frame);
	else if (!vm.flag(kCamilleAway))
		vm.drawTalkingPose(15, vm._npcFrame, vm._speechColor == RunawayEngine::kCamilleColor ? mouth : 0, vm._npcBlink);

	// Brian stays on the steps through the menu and the entire conversation.
	if (vm._seatedFrame && (!vm._animation || anim == 15))
		vm.drawGraphic(17, vm._seatedFrame + (vm._npcSpeaking ? 0 : mouth));
	else if (anim == 15)
		vm.drawBrian();
	else
		vm.drawActor();
	if (vm.flag(kOfferedWine) && !vm.flag(kTookWine))
		vm.drawGraphic(38, 1);
	if (vm.has(kCaseKey))
		vm.drawGraphic(37);
	vm.drawGraphic(4);
}

void Scene4130::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{15, 2, 877, 10, {89, 93}},
		{17, 2, 777, 100, {7, 15, 19, 36, 54}},
		{19, 2, 777, 100, {2, 7}},
		{25, 2, 777, 100, {6, 12}},
		{25, 12, 777, 100, {18, 24, 30}},
		{27, 2, 275, 100, {51, 59}},
		{29, 12, 718, 100, {5, 42, 48}},
		{29, 2, 718, 100, {54, 65, 72}},
		{31, 2, 777, 100, {3, 9, 15}},
		{31, 12, 777, 100, {21, 27}},
		{33, 2, 541, 100, {0, 6}},
		{35, 2, 718, 100, {1, 6}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{27, 7, 25, 1},
		{27, 13, 26, 1}, {27, 18, 27, 1}, {27, 23, 28, 1},
		{27, 31, 29, 1},
		{29, 9, 25, 1}, {29, 13, 26, 1},
		{29, 18, 27, 1}, {29, 23, 28, 1}, {29, 27, 29, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void Scene4130::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 17)
		vm._seatedFrame = vm._animationLast == 38 ? 38 : 21;
	if (vm._animation == 19)
		vm._seatedFrame = 0;
}

bool Scene4130::turnToSpeak(RunawayEngine &vm) const {
	if (!vm.flag(kCamilleAway) && vm._commands.front().x == RunawayEngine::kCamilleColor) {
		vm._npcTalking = true;
		return vm._npcFrame == 55;
	}
	return true;
}

int Scene4130::actorHeight(const RunawayEngine &, Common::Point p) const {
	if (p.y < 406)
		return 400 + (p.y - 405) * 85 / 38;
	if (p.y < 444)
		return 400 + (p.y - 405) * 20 / 38;
	return 420 + (p.y - 443) * 35 / 38;
}

const Hotspot *Scene4130::hotspot(const RunawayEngine &vm, byte id) const {
	if (id == 1 && vm.flag(kHallDoor))
		return &kDoorToHall;
	if (id == 2 && vm.flag(kTankDoor))
		return &kDoorToTank;
	return RunawayScene::hotspot(vm, id);
}

byte Scene4130::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 10 && vm.flag(kCamilleAway)) return 0;
	if (id == 11) return vm.flag(kCamilleAway) ? 5 : 10;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene4130::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 1 && vm.flag(kHallDoor)) || (id == 2 && vm.flag(kTankDoor) && vm.flag(kEnteredTank)) ||
			(id == 5 && vm.flag(kCamilleAway));
}

Combination Scene4130::itemAction(const RunawayEngine &vm, byte id) const {
	if ((id == 6 || id == 8) && vm.has(kCaseKey)) {
		if (vm._selected == kTrident)
			return {325, "FORCE OPEN THE GLASS CASE"};
		if (vm._selected == kSaw)
			return {325, "SMASH OPEN THE GLASS CASE"};
	}
	return RunawayScene::itemAction(vm, id);
}

const char *Scene4130::actionCaption(const RunawayEngine &, byte id, bool use) const {
	if (use)
		return nullptr;
	if (id == 3 || id == 4)
		return "LOOK AT NUMBER PAD";
	if (id == 6 || id == 8)
		return "LOOK AT GLASS CASE";
	return nullptr;
}

bool Scene4130::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 302: // Open the door or head towards the bow.
	case 304: // Open the door or enter the cargo hold.
	case 306: // Enter the password for the bow door.
	case 308: { // Enter the password for the cargo hold.
		const bool tank = action == 304 || action == 308;
		const Flag door = tank ? kTankDoor : kHallDoor;
		if (action < 306)
			vm.approach(tank ? 718 : 275, tank ? 332 : 440, tank ? 0 : 7);
		if (action < 306 && !vm.flag(door)) {
			vm.tryYachtDoor(tank ? 23 : 21, tank ? 26 : 25);
			vm.setFlag(door);
			break;
		}
		if (tank && vm.flag(door) && !vm.flag(kEnteredTank))
			vm.say(4);
		vm.setFlag(door);
		if (tank) {
			vm.animate(29, 0, 30);
			vm.moveDoor(7, true);
			vm.animate(29, 31, 48);
			vm.waitForDoor();
			vm.animate(29, 49, 80);
		} else {
			vm.animate(27, 0, 34);
			vm.moveDoor(5, true);
			vm.animate(27, 35, 39);
			vm.waitForDoor();
			vm.animate(27, 40, 63);
		}
		vm.goTo(tank ? 4140 : 4122);
		break;
	}
	case 303: // Look at the cargo hold door.
		vm.say(3, vm.flag(kEnteredTank));
		break;
	case 305: // Look at the number pad by the bow door.
	case 307: // Look at the cargo hold number pad.
		vm.say(5, vm.randomVariant(3));
		break;
	case 310: // Go down to the sea-lock room.
		if (vm.flag(kCamilleAway)) {
			vm.animate(25, 0, 30);
			vm.goTo(4080);
		} else if (vm.flag(kTriedPassing)) {
			vm.say(10, 4 + vm.randomVariant(2));
		} else {
			vm.say(10);
			vm.reply(10, 1 + vm.randomVariant(2));
			vm.say(10, 3);
			vm.setFlag(kTriedPassing);
		}
		break;
	case 311: // Look at the hose in the glass case.
		if (vm.flag(kCleaning)) {
			vm.say(11, vm.randomVariant(2) ? 2 : 4);
		} else if (vm.has(kCaseKey)) {
			vm.say(11, 2);
			if (vm.flag(kDivePlan) && vm.has(kHose))
				vm.say(11, 3);
			vm.setFlag(kSawHose);
		} else {
			vm.say(11);
			if (vm.flag(kDivePlan))
				vm.say(11, 1);
		}
		break;
	case 312: // Open the glass case to get the hose.
	case 316: // Open the glass case to get the axe.
		if (!vm.has(kCaseKey)) {
			vm.say(12, vm.flag(kSawCase) ? vm.randomVariant(2) : 0);
			vm.setFlag(kSawCase);
		} else if (vm.randomVariant(2)) {
			vm.say(12, 2);
		} else {
			vm.sayGlobal(25);
		}
		break;
	case 313: // Look at the hammer.
	case 314: // Take the hammer.
		vm.say(action - 300);
		if (vm.has(kCaseKey)) {
			if (vm.randomVariant(2))
				vm.say(13, 1);
		} else if (action == 314) {
			vm.say(14, 1);
			vm.setFlag(kSawCase);
		}
		break;
	case 315: // Look at the axe in the glass case.
		vm.say(15, vm.has(kCaseKey));
		if (vm.has(kCaseKey)) {
			if (vm.flag(kSawHose))
				vm.say(15, 2);
			vm.setFlag(kSawHose);
		}
		break;
	case 317: // Look at the fire hydrant.
		vm.say(17, vm.flag(kCleaning) ? 2 : vm.flag(kDivePlan) != 0);
		break;
	case 318: // Open the fire hydrant.
	case 319: // Look at Camille.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 320: // Talk to Camille.
		vm.say(80, 10);
		vm.animate(17, 0, 4);
		vm.animate(17, 5, 21, true);
		vm.reply(90, 10);
		vm.converse();
		break;
	case 321: // Unlock the glass case with the key.
		vm.say(21);
		vm.say(21, 1);
		break;
	case 322: // Connect one diving tube to the hydrant.
	case 323: // Connect the diving tubes to the hydrant.
		if (vm.flag(kDivePlan)) {
			vm.say(22, vm.flag(kUsedTubes));
			vm.setFlag(kUsedTubes);
		} else {
			switch (vm.randomVariant(3)) {
			case 0: vm.sayGlobal(1, 2); break;
			case 1: vm.sayGlobal(2); break;
			case 2: vm.sayGlobal(32, vm.randomVariant(2)); break;
			}
		}
		break;
	case 324: // Connect the makeshift hose to the hydrant.
		vm.say(24, vm.flag(kUsedHydrant) && vm.randomVariant(4));
		vm.setFlag(kUsedHydrant);
		break;
	case 325: // Force the glass case open with the trident or saw.
		if (!vm.has(kCaseKey)) {
			vm.say(25);
		} else {
			switch (vm.randomVariant(3)) {
			case 0: vm.sayGlobal(25); break;
			case 1: vm.sayGlobal(14, vm.randomVariant(3)); break;
			case 2: vm.say(25, 1); break;
			}
		}
		break;
	case 326: // Fill the wine jugs at the hydrant.
		if (vm.flag(kJugContents))
			vm.sayGlobal(14, vm.randomVariant(3));
		else
			vm.say(26);
		break;
	case 327: // Return the wine jugs to Camille.
		vm.sayGlobal(304, vm.flag(kJugContents) != 0);
		break;
	default: return false;
	}
	return true;
}

byte Scene4130::replyColor(uint row) const {
	return RunawayEngine::kCamilleColor;
}

void Scene4130::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(18, vm.flag(kDivePlan) && !vm.flag(kAskedPaper));
	vm.enableQuestion(22, vm.flag(kAskedPaper) && !vm.flag(kAskedLunch));
	vm.enableQuestion(23, vm.flag(kJugContents));
	if (vm.flag(kThankedCamille))
		vm.setAnswer(23, 25);
}

void Scene4130::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	switch (topic.question) {
	case 16:
		if (vm.flag(kAskedDean))
			vm.say(80, 17);
		break;
	case 18:
		vm.say(80, 19);
		vm.reply(90, 19);
		vm.reply(90, 20);
		vm.say(80, 21);
		vm.setFlag(kAskedPaper);
		break;
	case 22: vm.reply(90, 20); break;
	case 23:
		vm.say(80, vm.flag(kThankedCamille) ? 26 : 24);
		vm.reply(90, vm.flag(kThankedCamille) ? 26 : 24);
		vm.setFlag(kThankedCamille);
		break;
	case 27: leaveCamille(vm, vm.randomVariant(3)); break;
	case 30: vm.say(80, 31); break;
	case 33: vm.setFlag(kOfferedWine); break;
	case 40: vm.reply(90, 41); break;
	case 43: vm.say(80, 44); vm.reply(90, 44); break;
	case 45:
		vm.say(80, 46);
		vm.animate(17, 32, 38);
		vm.say(80, 47);
		vm.animate(17, 37, 32, true);
		vm.reply(90, 47);
		vm.say(80, 48);
		break;
	case 55: vm.say(80, 56); break;
	case 62: vm.say(80, 63); break;
	}
}

void Scene4130::cancelDialogue(RunawayEngine &vm) const {
	vm.farewell(27);
}

void Scene4130::leaveCamille(RunawayEngine &vm, uint call) {
	vm.animate(15, 54, 49);
	vm.animate(15, 72, 94, true);
	vm.reply(70, call, 46);
	vm.changeFlag(kCamilleAway);
	vm.animate(17, 50, 55);
	vm.animate(19, 0, 9);
	vm.setPosition(776, 405, 4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
