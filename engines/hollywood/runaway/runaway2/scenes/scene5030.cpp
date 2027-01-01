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

#include "common/endian.h"
#include "common/system.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene5030 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void onFlagChange(RunawayEngine &vm, Flag id) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	bool readyForAnimation(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canWalkToZone(const RunawayEngine &vm, byte zone) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;

private:
	static void drawPassage(RunawayEngine &vm);
	static void expandPassage(RunawayEngine &vm);
	static void startSwordTrap(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"STAIRS", {492, 330}, {555, 369}, 301, 302, -1, 0, 4, 4, "GO UP THE STAIRS"},
	{"PASSAGEWAY CORNER", {620, 320}, {678, 244}, 303, 304, 0, -1, 4, 4, "GO TO #"},
	{"CABIN", {191, 445}, {0, 397}, 305, 306, 0, -1, 4, 4, "ENTER THE CABIN"},
	{"DOOR", {601, 413}, {911, 333}, 307, 308, 0, -1, 1, 4, "GO TO THE TREASURE HOLD"},
	{"SWORD", {601, 413}, {911, 333}, 309, 310, 0, 0, 1, 2, "TAKE #"},
	{"RUSSIAN MONGREL", {}, {310, 597}, 311, 312, 0, 0, 1, 3, "SPEAK WITH RUSSIAN MONGREL"},
	{"CASK", {866, 541}, {930, 423}, 313, 314, 0, 1, 1, 2, "SEARCH THROUGH #"},
	{"FLAG", {438, 327}, {424, 143}, 315, 316, 0, 0, 1, 2, "USE #"},
	{"DRESS", {284, 362}, {211, 212}, 317, 318, 0, 0, 1, 2, "TAKE THE DRESS"},
	{"ORNAMENTAL PIRATE", {682, 480}, {930, 423}, 319, 320, 0, 0, 1, 3, "SPEAK WITH ORNAMENTAL PIRATE"},
	{"PAPERWEIGHT", {484, 406}, {474, 366}, 321, 322, 0, 1, 1, 2, "TAKE #"}
};

const ItemAction kItems[] = {
	{kBoard, 4, 326, nullptr}, // Use the board on the treasure hold door.
	{kLetterOpener, 5, 330, "FIGHT IN A DUEL"}, // Duel with the letter opener.
	{kBoard, 5, 324, nullptr}, // Use the board on the sword.
	{kPaperweight, 6, 328, "KILL OFF RUSSIAN MONGREL"}, // Attack the Russian mongrel with the paperweight.
	{kLetterOpener, 6, 328, "KILL OFF RUSSIAN MONGREL"}, // Attack the Russian mongrel with the letter opener.
	{kBoard, 6, 328, "KILL OFF RUSSIAN MONGREL"}, // Attack the Russian mongrel with the board.
	{0, 6, 329, "GIVE # TO RUSSIAN MONGREL"}, // Give the Russian mongrel another item.
	{kDemonDog, 7, 323, "PUT DEMON DOG INTO THE CASK"}, // Soak the demon dog in the cask.
	{kSoap, 7, 325, "THROW SOAP INTO THE CASK"}, // Throw the soap into the cask.
	{0, 7, 327, "THROW # INTO THE CASK"}, // Throw another item into the cask.
	{kNail, 8, 331, "TEAR APART @ WITH THE #"}, // Tear the flag with the nail.
	{kLetterOpener, 8, 331, "TEAR APART @ WITH THE #"}, // Tear the flag with the letter opener.
	{kNail, 9, 331, "TEAR APART @ WITH THE #"}, // Tear the dress with the nail.
	{kLetterOpener, 9, 331, "TEAR APART @ WITH THE #"}, // Tear the dress with the letter opener.
	{kPaperweight, 10, 332, "KILL OFF THE ORNAMENTAL PIRATE"}, // Attack the ornamental pirate with the paperweight.
	{kLetterOpener, 10, 332, "KILL OFF THE ORNAMENTAL PIRATE"}, // Attack the ornamental pirate with the letter opener.
	{kBoard, 10, 332, "KILL OFF THE ORNAMENTAL PIRATE"}, // Attack the ornamental pirate with the board.
	{0, 10, 329, "GIVE # TO ORNAMENTAL PIRATE"} // Give the ornamental pirate another item.
};

const Topic kTopics[] = {
	{0, 0, 255, 0, 0, false, true},
	{0, 1, 255, 1, 0, false, true},
	{0, 2, 255, 2, 0, false, true},
	{0, 3, 255, 3, 0, false, true},
	{0, 4, 255, 4, 0, false, true},
	{0, 5, 255, 5, 0, false, true},
	{0, 6, 255, 6, 0, false, true},
	{0, 7, 255, 7, 0, false, true},
	{0, 8, 255, 8, 0, false, true},
	{0, 9, 255, 9, 255, true, false}
};

void openHold(RunawayEngine &vm) {
	if (!vm.flag(kVisitedHold) && !vm.flag(kWedgedTrap)) {
		vm.approach(601, 413, 1);
		if (!vm.flag(kTrap)) {
			vm.say(8);
			vm.say(7);
		}
		uint first = 0;
		const uint strikes[] = {6, 13, 18, 22};
		for (uint frame : strikes) {
			vm.animate(19, first, frame);
			vm.effect(71 + vm.randomVariant(4));
			first = frame + 1;
		}
		vm.animate(19, first, 28);
		vm.changeFlag(kTrap);
		vm.say(8, vm.flag(kTrap) ? 2 + vm.randomVariant(2) : 1);
		return;
	}
	const bool firstVisit = !vm.flag(kVisitedHold);
	vm.approach(669, 402, 1);
	if (firstVisit)
		vm.say(8, 4);
	vm.animate(34, 0, 8);
	vm.effect(77);
	vm.animate(34, 9, 34);
	if (firstVisit)
		vm.say(8, 5);
	vm.animate(34, 35, 51);
	vm.effect(78);
	vm.animate(34, 52, 53);
	if (firstVisit) {
		vm.say(8, 6);
		vm.receive(kDemonDog, 8, 7);
	}
	vm.goTo(5050);
}

void inspectCask(RunawayEngine &vm) {
	vm.approach(866, 541, 0);
	vm.moveHead(RunawayHeadMovement::kDown, 2);
	vm.say(13);
	vm.setFlag(kSawCask);
}

} // End of anonymous namespace

// The French GOG release has a 28% version of RESOURCE.E03, padded to
// 1024x600. Keep the scripts, walk targets and saved positions in room
// coordinates. Brian still needs the original mask when drawn into the art.
static int passageCoordinate(int value) {
	return (value * 28 + 50) / 100;
}

static const byte kSwordFirst[] = {0, 22, 43, 66};
static const byte kSwordLast[] = {21, 42, 65, 85};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kPatch}, {12, RoomGraphic::kAnimation},
	{14, RoomGraphic::kMask}, {15, RoomGraphic::kAnimation}, {17, RoomGraphic::kAnimation},
	{19, RoomGraphic::kAnimation}, {21, RoomGraphic::kAnimation}, {23, RoomGraphic::kAnimation},
	{25, RoomGraphic::kAnimation}, {27, RoomGraphic::kAnimation}, {29, RoomGraphic::kMask},
	{30, RoomGraphic::kAnimation}, {32, RoomGraphic::kAnimation}, {34, RoomGraphic::kAnimation},
	{36, RoomGraphic::kAnimation}, {38, RoomGraphic::kPatch}, {39, RoomGraphic::kAnimation}
};

static const Scene5030 kPassageScene;

const Room kScene5030 = {
	kPassage, 1024, 600, 41, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kPassageScene
};

void Scene5030::init(RunawayEngine &vm, bool) const {
	if (vm._archive.chunkSize(1) != 8247 || vm._archive.chunkSize(4) != 1974)
		return;

	const int width = vm._room->width;
	const int height = passageCoordinate(vm._room->height);
	vm._smallPassageMask.assign(vm._mask.begin(), vm._mask.begin() + height * width);
	for (uint y = 0; y < vm._room->height; ++y) {
		const int row = MIN(height - 1, passageCoordinate(y)) * width;
		for (int x = 0; x < width; ++x)
			vm._mask[y * width + x] = vm._smallPassageMask[row + passageCoordinate(x)];
	}
	// Each pair of zones has 20 waypoints, followed by the route table.
	const uint pointBytes = RunawayWalkMap::pointDataSize(RunawayWalkMap::kSequelZones);
	for (uint i = 0; i < pointBytes; i += 2) {
		byte *coord = &vm._routes[i];
		const uint value = READ_LE_UINT16(coord);
		if (value != 0xffff)
			WRITE_LE_UINT16(coord, (value * 100 + 14) / 28);
	}
}

void Scene5030::enter(RunawayEngine &vm, uint entry) const {
	vm._facing = 3;
	vm._position = Common::Point(191, 444);
	switch (entry) {
	case 5031:
		vm.reply(0, 20);
		vm.animate(5, 8, 0, true);
		vm.say(0, 21);
		vm.effect(62);
		vm.delay(1200);
		vm.reply(0, 22, RunawayEngine::kCamilleColor);
		vm.animate(5, 0, 8);
		vm.reply(0, 23);
		vm.animate(5, 8, 0, true);
		vm.reply(0, 24, RunawayEngine::kCamilleColor);
		vm.effect(63);
		vm.delay(1400);
		vm.animate(5, 27, 66);
		vm.reply(0, 25);
		vm.animate(5, 77, 80, true);
		vm.say(0, 26);
		vm.reply(0, 27, RunawayEngine::kCamilleColor);
		vm.animate(5, 0, 8);
		vm.reply(0, 28);
		vm.effect(64);
		vm.animate(5, 8, 5);
		vm.animate(5, 27, 66);
		vm.reply(0, 29);
		vm.animate(5, 77, 80, true);
		vm.say(0, 30);
		vm.reply(0, 31, RunawayEngine::kCamilleColor);
		vm.say(0, 32);
		vm.animate(5, 27, 66);
		vm.reply(0, 33);
		vm.animate(5, 77, 80, true);
		vm.say(0, 34);
		vm.receive(kNail, 0, 35);
		vm.goTo(5013);
		break;
	case 5032:
		if (!vm.flag(kGuardGone)) {
			vm.animate(9, 0, 10);
			if (!vm.flag(kMetGuard)) {
				for (uint i = 0; i <= 8; ++i) {
					if (i == 1 || i == 3 || i == 5 || i == 8) vm.say(0, i);
					else vm.reply(0, i);
				}
				vm.setFlag(kMetGuard);
				vm.setFlag(kGuardReply);
				vm.animate(9, 40, 55);
				vm.goTo(5012);
			} else {
				vm.reply(0, 9);
				vm.converse();
			}
		} else {
			vm.approach(208, 456, 3);
		}
		break;
	case 5033:
		vm._position = Common::Point(669, 402);
		vm._facing = 5;
		// The door keeps swinging while Brian holds frame 25.
		vm.animate(30, 0, 14);
		vm.effect(77);
		vm.animate(30, 15, 60);
		vm.effect(78);
		vm.animate(30, 61, 67);
		break;
	case 5034:
		vm.movie(61);
		vm.effect(65 + vm.randomVariant(2));
		vm.reply(0, 40);
		if (vm._restoredContent)
			vm.reply(0, 41);
		vm.effect(65 + vm.randomVariant(2));
		vm.delay(300);
		vm.reply(0, 42);
		for (uint i = 43; i <= 55; ++i) {
			if (i == 43 || i == 46 || i == 48 || i == 50 || i == 52) {
				if (i != 52)
					vm.effect(i == 50 ? 69 : i == 43 ? 65 + vm.randomVariant(2) : 67);
				const uint pause = i <= 46 ? 8 : i == 52 ? 0 : 3;
				if (pause)
					vm.animate(5, 8, 9 - pause);
				vm.animate(5, 8 - pause, 0, true);
				if (i == 43 || i == 52)
					vm.reply(0, i, RunawayEngine::kCamilleColor);
				else
					vm.say(0, i);
				if (i == 48)
					vm.delay(500);
				vm.animate(5, 0, 8);
			} else {
				if (i == 45 || i >= 54) {
					vm.effect(65 + vm.randomVariant(2));
					vm.delay(i == 45 ? 500 : i == 54 ? 300 : 200);
				}
				vm.reply(0, i);
			}
		}
		vm.effect(65 + vm.randomVariant(2));
		vm.delay(300);
		vm.effect(68);
		vm.delay(500);
		vm.goTo(5014);
		break;
	case 5035:
		vm._position = Common::Point(620, 320);
		vm._facing = 5;
		vm.approach(398, 360, 5);
		break;
	default:
		vm._position = Common::Point(168, 487);
		vm._facing = 4;
		break;
	}
}

void Scene5030::onFlagChange(RunawayEngine &vm, Flag id) const {
	if (id == kTrap && vm.flag(kTrap) == 1)
		startSwordTrap(vm);
}

void Scene5030::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 3000 >= elapsed)
		return;
	vm._pirateActions.dress = vm.randomVariant(3);
	vm._pirateActions.cask = vm.flag(kSawCask) ? vm.randomVariant(vm.flag(kSoapyWater) ? 4 : 3) : 0;
}

void Scene5030::advance(RunawayEngine &vm) const {
	if (vm.flag(kGuardGone)) {
		if (vm._speechIndex >= 0 && vm._npcSpeaking && vm._speechColor == RunawayEngine::kHoundColor)
			vm._audio.fadeHumming(800);
		else if (!vm._audio.humming())
			vm.playHoundTune();
	}
	if (vm._entry == 5031 || vm._entry == 5034) {
		vm._npcBlink = !vm._npcBlink && vm._speechIndex >= 0 && vm._speechColor == RunawayEngine::kGuardColor && !vm.randomVariant(25);
		return;
	}
	if (vm._entry == 5032 && !vm.flag(kGuardGone)) {
		if (vm._animation == 9) {
			vm._npcFrame = 4;
			vm._overlayFrame = 10;
			vm._npcBlink = false;
			return;
		}
		if (vm._speechIndex >= 0 && vm._npcSpeaking)
			vm._npcFrame = 4;
		else if (vm._npcFrame == 15 || vm._npcFrame == 30)
			vm._npcFrame = 4;
		else if (vm._npcFrame > 4)
			++vm._npcFrame;
		else if (!vm.randomVariant(10))
			vm._npcFrame = vm.randomVariant(2) ? 5 : 16;
		vm._npcBlink = !vm._npcBlink && vm._npcFrame == 4 && !vm.randomVariant(25);
		if ((vm._speechIndex >= 0 && !vm._npcSpeaking) || vm._overlayFrame == 39)
			vm._overlayFrame = 10;
		else if (vm._overlayFrame >= 21)
			++vm._overlayFrame;
		else if (!vm.randomVariant(20))
			vm._overlayFrame = 21;
		return;
	}
	if (vm.flag(kTrap) != 1 || vm._animation == 19 || vm._animation == 27)
		return;
	// The third table in the passage mask marks the tiles that trigger the trap.
	if (!vm._npcHold) {
		// A slow update can finish a swing and tick again before the queued
		// door or board animation has had a chance to start.
		if (!vm._walk.active() && !vm._commands.empty() && vm._commands.front().type == RunawayEngine::kAnimate)
			return;
		if (vm._position.x < 0 || vm._position.x >= (int)vm._room->width || vm._position.y < 0 || vm._position.y >= (int)vm._room->height ||
				vm._maps[512 + vm._mask[vm._position.y * vm._room->width + vm._position.x]] != 1)
			return;
		startSwordTrap(vm);
		return;
	}
	for (uint i = 0; i < ARRAYSIZE(kSwordFirst); ++i) {
		if (vm._npcFrame == kSwordLast[i]) {
			vm._npcDirection = -1;
			vm._npcFrame = kSwordFirst[i] + (i == 3 ? 1 : 2);
			return;
		}
		if (vm._npcDirection < 0 && vm._npcFrame == kSwordFirst[i]) {
			vm._npcFrame = --vm._npcHold ? kSwordFirst[vm.randomVariant(ARRAYSIZE(kSwordFirst))] : 0;
			vm._npcDirection = 1;
			return;
		}
	}
	switch (vm._npcFrame) {
	case 2: case 6: case 13:
	case 24: case 27: case 30: case 34: case 37:
	case 46: case 50: case 53: case 57:
	case 68: case 72: case 75: case 81: case 84:
		if (vm._npcDirection > 0 || vm._npcFrame == 24)
			vm._audio.playEffect(71 + vm.randomVariant(4));
		break;
	}
	vm._npcFrame += vm._npcDirection;
}

void Scene5030::setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const {
	static const byte lights[] = {100, 75, 75, 80, 60, 70, 70};
	if (light < ARRAYSIZE(lights))
		memset(params.light, lights[light], 3);
	if (!vm._smallPassageMask.empty()) {
		params.position.x = passageCoordinate(params.position.x);
		params.position.y = passageCoordinate(params.position.y);
		params.height = passageCoordinate(params.height);
	}
}

void Scene5030::draw(RunawayEngine &vm) const {
	drawPassage(vm);
	if (!vm._smallPassageMask.empty())
		expandPassage(vm);
}

bool Scene5030::readyForAnimation(RunawayEngine &vm) const {
	const RunawayEngine::Command &cmd = vm._commands.front();
	// Finish the current sword swing before Brian tries the door or jams the trap.
	if ((cmd.value == 19 || cmd.value == 27) && !cmd.x && vm._npcHold) {
		vm._npcHold = 1;
		return false;
	}
	return true;
}

uint Scene5030::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 5 || vm._animation == 9 || vm._animation == 19 || vm._animation == 27)
		return 80;
	return kAnimationFrameTime;
}

void Scene5030::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{27, 5, 600, 150, {75}},
		{15, 5, 100, 150, {6, 12, 18, 24, 27}},
		{15, 5, 400, 150, {42, 50, 57, 63, 67}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{12, 0, 70, 1}, {39, 20, 70, 1},
		{25, 16, 129, 1}, {25, 36, 121, 1}, {25, 38, 123, 1},
		{25, 41, 121, 1}, {25, 46, 121, 1}, {25, 49, 127, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene5030::actorHeight(const RunawayEngine &, Common::Point p) const {
	if (p.y < 410)
		return 145 + (MAX<int>(319, p.y) - 319) * 175 / 91;
	return 320 + (MIN<int>(542, p.y) - 410) * 135 / 132;
}

bool Scene5030::canWalkToZone(const RunawayEngine &vm, byte zone) const {
	return zone != 4 || vm.flag(kTrap) == 2;
}

Common::U32String Scene5030::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 2 && vm.flag(kMetHound)) return vm._strings.translate("HUSKY HOUND'S OFFICE");
	if (id == 4 && vm.flag(kVisitedHold)) return vm._strings.translate("TREASURE HOLD");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene5030::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 5 || id == 12)
		return vm.flag(kTrap) == 1 && vm._npcHold ? 5 : id == 5 ? 4 : 0;
	if (id == 11 && !vm.flag(kWeightInPassage)) return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene5030::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 2 && vm.flag(kMetHound)) || id == 3 || (id == 4 && vm.flag(kVisitedHold));
}

const char *Scene5030::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 4 && use && !vm.flag(kVisitedHold)) return "OPEN THE DOOR";
	if (id == 7 && use) {
		static const char *const verbs[] = {
			"SEARCH THROUGH CASK", "TAKE A FEARLESS SWIM WITH SHARKS",
			"CLEAN UP LIKE A GOOD LITTLE BOY", "GET THE BAR OF SOAP BACK"
		};
		return verbs[vm._pirateActions.cask];
	}
	if (id == 9 && use && vm._pirateActions.dress)
		return vm._pirateActions.dress == 1 ? "UNDRESS THE MANNEQUIN" : "DRESS UP AS A DAMSEL";
	return nullptr;
}

const char *Scene5030::itemCaption(const RunawayEngine &vm, byte id) const {
	if (id == 7 && vm._selected == kDemonDog && vm.flag(kSawCask))
		return vm.flag(kSoapyWater) ? "PLACE DEMON DOG INTO SOAPY WATER" : "LEAVE DEMON DOG TO SOAK";
	return nullptr;
}

bool Scene5030::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the stairs.
		if (!vm.flag(kSawStairs)) {
			vm.approach(492, 330, 3);
			vm.moveHead(RunawayHeadMovement::kUp, 2);
		}
		vm.say(1, vm.flag(kSawStairs) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawStairs);
		break;
	case 302: // Go up the stairs.
		vm.say(2, vm.flag(kTriedStairs) ? vm.randomVariant(3) : 0);
		vm.setFlag(kTriedStairs);
		break;
	case 303: // Look around the passageway corner.
		vm.say(3, vm.flag(kMetHound) ? 1 + vm.randomVariant(2) : 0);
		break;
	case 304: // Go to Husky Hound's office.
		if (!vm.flag(kMetHound)) vm.say(4);
		vm.approach(620, 320, 3);
		if (!vm.flag(kMetHound))
			vm.reply(4, 1);
		vm.goTo(5040);
		break;
	case 305: // Look at the cabin.
	case 309: // Look at the sword.
	case 310: // Take the sword.
	case 317: // Look at the dress.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 306: // Enter the cabin.
		if (!vm.skippingExit() && !vm.randomVariant(4)) {
			vm.approach(168, 487, 4);
			vm.animate(25, 1, 35);
			vm.say(6);
			vm.animate(15, 0, 29);
			vm.animate(25, 36, 49);
			vm.delay(1000);
			vm.animate(15, 30, 68);
			vm.setPosition(168, 487, 4);
			vm.say(6, 1);
		}
		vm.approach(191, 445, 7);
		vm.goTo(5012);
		break;
	case 307: // Look at the treasure hold door.
		vm.say(7, vm.flag(kTrap));
		break;
	case 308: // Open the door or enter the treasure hold.
		openHold(vm);
		break;
	case 311: // Look at the Russian mongrel.
	case 312: // Talk to the Russian mongrel.
	case 315: // Look at the flag.
	case 319: // Look at the ornamental pirate.
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 313: // Look at the cask.
		if (!vm.flag(kSawCask))
			inspectCask(vm);
		else if (vm.flag(kSoapyWater))
			vm.say(13, vm.flag(kCleanDog) ? 4 : 2 + vm.randomVariant(2));
		else
			vm.say(13, vm.randomVariant(2));
		break;
	case 314: // Search the cask, wash or retrieve the soap.
		if (!vm.flag(kSawCask)) {
			vm.say(13);
			vm.delay(500);
			vm.say(14);
			break;
		}
		switch (vm.randomVariant(5)) {
		case 0: vm.say(14); break;
		case 1: vm.say(14, 1); break;
		case 2:
			if (vm.flag(kCleanDog))
				vm.say(14, 2);
			else
				vm.sayGlobal(25);
			break;
		case 3: vm.sayGlobal(25); break;
		default: vm.sayGlobal(11); break;
		}
		break;
	case 316: // Use the flag.
		switch (vm.flag(kMetHound) ? vm.randomVariant(3) : 0) {
		case 0: vm.say(16); break;
		case 1: vm.say(16, 1); break;
		case 2: vm.sayGlobal(32, vm.randomVariant(2)); break;
		}
		break;
	case 318: // Take or put on the dress.
		vm.say(18, vm.pirateActions().dress);
		break;
	case 320: // Talk to the ornamental pirate.
		vm.approach(682, 480, 3);
		vm.say(20, vm.randomVariant(4));
		break;
	case 321: // Look at the paperweight.
		vm.say(21);
		break;
	case 322: // Take the paperweight.
		vm.say(22);
		vm.reach(4, 0);
		vm.changeFlag(kWeightInPassage, 0);
		vm.receive(kPaperweight, 22, 1);
		break;
	case 323: // Soak the demon dog in the cask.
		if (!vm.flag(kSawCask)) {
			inspectCask(vm);
			vm.approach(866, 541, 4);
		}
		if (vm.flag(kCleanDog)) {
			vm.say(23, 4);
		} else if (!vm.flag(kSoapyWater)) {
			vm.say(23, vm.flag(kNeedSoap) ? 5 : 0);
			vm.setFlag(kNeedSoap);
		} else {
			vm.say(23, 1);
			vm.approach(866, 541, 0);
			vm.animate(12, 0, 11);
			vm.animate(12, 12, 112, true);
			vm.say(23, vm.restoredContentEnabled() ? 6 + vm.randomVariant(2) : 6);
			vm.changeFlag(kCleanDog);
			vm.showItem(kDemonDog, 3);
			vm.say(23, 2);
			vm.say(23, 3);
			vm.hideItem();
		}
		break;
	case 324: { // Use the board on the sword.
		vm.say(24, vm.flag(kTriedBoard) ? 2 : 0);
		vm.approach(601, 413, 1);
		static const struct {
			byte frame, sample;
		} cues[] = {
			{18, 0}, {20, 75}, {22, 0}, {29, 0}, {32, 0}, {38, 0}, {41, 0}, {44, 0},
			{49, 0}, {51, 64}, {78, 0}, {79, 76}, {80, 64}, {96, 0}, {98, 126}
		};
		uint first = 0;
		for (const auto &cue : cues) {
			vm.animate(27, first, cue.frame - 1);
			vm.effect(cue.sample ? cue.sample : 71 + vm.randomVariant(4));
			first = cue.frame;
		}
		vm.animate(27, first, 98);
		vm.setFlag(kWedgedTrap);
		vm.changeFlag(kTrap, 2);
		vm.say(24, 1);
		openHold(vm);
		break;
	}
	case 325: // Throw the soap into the cask.
		if (!vm.flag(kSawCask)) {
			inspectCask(vm);
			vm.delay(1000);
		}
		vm.approach(866, 541, 0);
		vm.say(25);
		vm.animate(39, 0, 26);
		vm.setPosition(866, 541, 0);
		vm.delay(1200);
		vm.say(25, 1);
		vm.approach(866, 541, 4);
		vm.say(25, 2);
		vm.queueTake(kSoap);
		vm.changeFlag(kSoapyWater);
		break;
	case 326: // Use the board on the treasure hold door.
		if (!vm.flag(kTrap))
			vm.sayGlobal(32, vm.randomVariant(2));
		else {
			vm.say(26, vm.flag(kTriedBoard));
			vm.setFlag(kTriedBoard);
		}
		break;
	case 327: // Throw another item into the cask.
		switch (vm.randomVariant(3)) {
		case 0: vm.sayGlobal(1, vm.randomVariant(3)); break;
		case 1: vm.sayGlobal(14, vm.randomVariant(3)); break;
		case 2: vm.sayGlobal(25); break;
		}
		break;
	case 328: // Attack the Russian mongrel.
		vm.say(27);
		break;
	case 329: // Give an item to the mongrel or the ornamental pirate.
		if (vm.randomVariant(3))
			vm.say(28, vm.randomVariant(2));
		else
			vm.sayGlobal(10);
		break;
	case 330: // Duel with the letter opener.
		vm.say(29);
		break;
	case 331: // Tear the flag or dress with the nail or letter opener.
		if (vm.flag(kMetHound) && vm.randomVariant(2))
			vm.say(16, 1);
		else
			vm.say(30);
		break;
	case 332: // Attack the ornamental pirate.
		vm.say(31);
		break;
	default: return false;
	}
	return true;
}

byte Scene5030::replyColor(uint row) const {
	return row == 4 ? RunawayEngine::kHoundColor : RunawayEngine::kGuardColor;
}

void Scene5030::beginDialogue(RunawayEngine &vm, uint) const {
	const uint count = vm._restoredContent && vm.has(kPaperweight) ? 9 : 8;
	for (int n = 0; n < 5; ) {
		const uint i = vm.randomVariant(count);
		if (!vm._topics[i].available) {
			vm._topics[i].available = true;
			++n;
		}
	}
}

void Scene5030::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(80, topic.question);
	if (topic.slot != 9) {
		const uint response = vm.randomVariant(3);
		if (response < 2)
			vm.reply(90, response);
		else
			vm.reply(0, 7);
		const uint retort = vm.randomVariant(3);
		if (retort < 2)
			vm.say(80, 10 + retort);
		else
			vm.say(0, 8);
	}
	vm.setFlag(kGuardReply, topic.slot != 9);
	vm.animate(9, 40, 55);
	vm.goTo(5012);
}

void Scene5030::cancelDialogue(RunawayEngine &vm) const {
	vm.farewell(9);
}

void Scene5030::drawPassage(RunawayEngine &vm) {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	if (vm._entry == 5031 || vm._entry == 5034 || (vm._entry == 5032 && !vm.flag(kGuardGone))) {
		const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
		const byte mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
		vm.drawGraphic(11);
		if (vm._entry == 5032) {
			const uint guard = vm._npcSpeaking && vm._speechIndex >= 0 ? 30 + mouth : vm._npcFrame;
			const uint brian = !vm._npcSpeaking && vm._speechIndex >= 0 ? 10 + mouth : vm._overlayFrame;
			vm.drawGraphic(7, vm._animation == 9 && frame < 5 ? frame : guard);
			if (vm._npcBlink && vm._animation != 9)
				vm.drawGraphic(7, 39);
			vm.drawGraphic(9, vm._animation == 9 ? frame : brian);
		} else {
			const uint pose = anim == 5 ? (frame == 80 && !vm._animation ? 0 : frame) : 8;
			if (vm._speechIndex >= 0 && vm._speechColor == RunawayEngine::kGuardColor && (pose == 8 || pose == 66))
				vm.drawTalkingPose(5, pose, mouth, vm._npcBlink);
			else
				vm.drawGraphic(5, pose);
		}
		vm.drawGraphic(30, 0);
		vm.drawGraphic(32, 1);
		vm.drawGraphic(4);
		vm.drawGraphic(38);
		return;
	}
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const bool behindWeight = anim != 34 && anim != 30 && vm.walkZone(vm._position) == 3;
	if (vm.flag(kWeightInPassage) && !behindWeight)
		vm.drawGraphic(23, 1);
	if (anim == 34 || anim == 30) {
		vm.drawGraphic(25);
		vm.drawGraphic(30, anim == 34 ? frame + 1 : frame ? MAX<uint>(57, frame + 48) : 0);
		vm.drawGraphic(32, 0);
		if (anim == 34)
			vm.drawGraphic(34, frame);
		else
			vm.drawGraphic(36, frame <= 25 ? MAX(0, (int)frame - 1) : frame <= 34 ? 25 : frame - 9);
		vm.drawGraphic(29);
	} else {
		vm.drawGraphic(30);
		vm.drawGraphic(32, 1);
		if (anim == 19)
			vm.drawGraphic(21, frame);
		else if (vm.flag(kTrap) == 1 && vm._npcHold && anim != 27)
			vm.drawGraphic(17, vm._npcFrame);
		// Brian steps over the fallen guard, who stirs and then drops back down.
		const bool stepping = anim == 15 || (anim == 25 && frame >= 36);
		if (!stepping && anim == 25)
			vm.drawBrian();
		else if (!stepping)
			vm.drawActor();
		if (vm.flag(kGuardGone))
			vm.drawGraphic(25, anim == 25 ? frame : anim == 15 && frame < 30 ? 35 : 0);
		if (stepping)
			vm.drawGraphic(15, anim == 15 ? frame : 29);
		else
			vm.drawGraphic(4);
		if (behindWeight) {
			vm.drawGraphic(14);
			if (vm.flag(kWeightInPassage))
				vm.drawGraphic(23, 1);
		}
	}
	vm.drawGraphic(38);
}

void Scene5030::expandPassage(RunawayEngine &vm) {
	// Expand the composited layers in place before drawing the interface.
	const int height = passageCoordinate(vm._room->height);
	for (int y = vm._room->height - 1; y >= 0; --y) {
		const int row = MIN(height - 1, passageCoordinate(y));
		const uint16 *src = (const uint16 *)vm._screen.getBasePtr(0, kRunawayViewportTop + row);
		uint16 *dst = (uint16 *)vm._screen.getBasePtr(0, kRunawayViewportTop + y);
		for (int x = vm._room->width - 1; x >= 0; --x)
			dst[x] = src[passageCoordinate(x)];
	}
}

void Scene5030::startSwordTrap(RunawayEngine &vm) {
	vm._npcFrame = kSwordFirst[vm.randomVariant(ARRAYSIZE(kSwordFirst))];
	vm._npcDirection = 1;
	vm._npcHold = 2 + vm.randomVariant(10);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
