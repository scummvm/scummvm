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

#include "common/system.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene5050 final : public RunawayScene {
public:
	uint backgroundChunk(const RunawayEngine &vm) const override;
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canWalkToZone(const RunawayEngine &vm, byte zone) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"CORRIDOR", {712, 216}, {682, 157}, 301, 302, 0, 1, 4, 4, "EXIT THE TREASURE HOLD"},
	{"INCALCULABLE RICHES", {}, {606, 564}, 303, 304, 0, 0, 1, 2, "TAKE #"},
	{"THAT THING THERE", {}, {290, 585}, 305, 306, 0, 0, 1, 2, "TAKE #"},
	{"STAIRS", {623, 384}, {615, 377}, 307, 308, 0, 0, 4, 4, "GO DOWN THE STAIRS"},
	{"STAIRS", {669, 384}, {693, 371}, 309, 310, 0, 0, 4, 4, "GO DOWN THE STAIRS"},
	{"PORTRAIT", {507, 207}, {504, 186}, 311, 312, 1, 0, 1, 2, "TAKE #"},
	{"PORTRAIT", {559, 206}, {558, 186}, 313, 314, 1, 0, 1, 2, "OPEN #"},
	{"PORTRAIT", {610, 204}, {611, 186}, 315, 316, 1, 0, 1, 2, "USE #"},
	{"PORTRAIT", {746, 200}, {744, 175}, 317, 318, 1, 0, 1, 2, "USE #"},
	{"PORTRAIT", {815, 198}, {817, 175}, 319, 320, 1, 0, 1, 2, "USE #"},
	{"PORTRAIT", {884, 196}, {893, 164}, 321, 322, 1, 0, 1, 2, "USE #"}
};

const ItemAction kItems[] = {
	{kDemonDog, 2, 325, "MAKE DEMON DOG SWALLOW HIS BLOODY TREASURE"}, // Feed the treasure to the demon dog.
	{kNail, 6, 323, "TEAR THE PORTRAIT"}, // Tear the Nakayama Rogue portrait with the nail.
	{kPaperweight, 6, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"}, // Smash the Nakayama Rogue portrait with the paperweight.
	{kLetterOpener, 6, 323, "TEAR THE PORTRAIT"}, // Tear the Nakayama Rogue portrait with the letter opener.
	{kBoard, 6, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"}, // Smash the Nakayama Rogue portrait with the board.
	{kNail, 7, 323, "TEAR THE PORTRAIT"}, // Tear the Dragon Queens portrait with the nail.
	{kPaperweight, 7, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"}, // Smash the Dragon Queens portrait with the paperweight.
	{kLetterOpener, 7, 323, "TEAR THE PORTRAIT"}, // Tear the Dragon Queens portrait with the letter opener.
	{kBoard, 7, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"}, // Smash the Dragon Queens portrait with the board.
	{kNail, 8, 323, "TEAR THE PORTRAIT"}, // Tear Baron von Kordsmeier's portrait with the nail.
	{kPaperweight, 8, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"}, // Smash Baron von Kordsmeier's portrait with the paperweight.
	{kLetterOpener, 8, 323, "TEAR THE PORTRAIT"}, // Tear Baron von Kordsmeier's portrait with the letter opener.
	{kBoard, 8, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"}, // Smash Baron von Kordsmeier's portrait with the board.
	{kNail, 9, 323, "TEAR THE PORTRAIT"}, // Tear Alphalphus Primus's portrait with the nail.
	{kPaperweight, 9, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"}, // Smash Alphalphus Primus's portrait with the paperweight.
	{kLetterOpener, 9, 323, "TEAR THE PORTRAIT"}, // Tear Alphalphus Primus's portrait with the letter opener.
	{kBoard, 9, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"}, // Smash Alphalphus Primus's portrait with the board.
	{kNail, 10, 323, "TEAR THE PORTRAIT"}, // Tear Smokey R. Plantenberg's portrait with the nail.
	{kPaperweight, 10, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"}, // Smash Smokey R. Plantenberg's portrait with the paperweight.
	{kLetterOpener, 10, 323, "TEAR THE PORTRAIT"}, // Tear Smokey R. Plantenberg's portrait with the letter opener.
	{kBoard, 10, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"}, // Smash Smokey R. Plantenberg's portrait with the board.
	{kNail, 11, 323, "TEAR THE PORTRAIT"}, // Tear Andrea Spyder's portrait with the nail.
	{kPaperweight, 11, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"}, // Smash Andrea Spyder's portrait with the paperweight.
	{kLetterOpener, 11, 323, "TEAR THE PORTRAIT"}, // Tear Andrea Spyder's portrait with the letter opener.
	{kBoard, 11, 324, "DESTROY THE PORTRAIT BY HITTING IT WITH #"} // Smash Andrea Spyder's portrait with the board.
};

void stairs(RunawayEngine &vm, bool left) {
	if (vm.flag(kGallery)) {
		vm.approach(left ? 466 : 884, left ? 190 : 173, 3);
		vm.animate(left ? 5 : 10, 0, left ? 17 : 16);
		vm.animate(left ? 6 : 11, 0, 69);
		vm.changeFlag(kGallery, 0);
		if (vm.skippingExit() && !vm.flag(kLootedHold)) {
			vm.setPosition(518, 458, 5);
		} else {
			vm.setPosition(left ? 623 : 669, 384, left ? 3 : 5);
			if (!vm.flag(kLootedHold))
				vm.approach(518, 458, 5);
		}
	} else {
		vm.approach(left ? 623 : 669, 384, left ? 7 : 1);
		vm.animate(left ? 8 : 14, 0, left ? 73 : 69);
		vm.animate(left ? 9 : 15, 0, 16);
		vm.changeFlag(kGallery);
		if (vm.skippingExit()) {
			vm.setPosition(left ? 499 : 884, left ? 196 : 181, left ? 3 : 5);
		} else {
			vm.setPosition(left ? 466 : 884, left ? 190 : 173, left ? 3 : 5);
			vm.approach(left ? 499 : 884, left ? 196 : 181, left ? 3 : 5);
		}
	}
}

void loot(RunawayEngine &vm) {
	const bool idol = !vm.flag(kTookIdol);
	if (!idol && !vm.flag(kSignedCertificate)) {
		vm.say(4, 3 + vm.randomVariant(2));
		return;
	}
	vm.say(4, idol ? 0 : 5);
	if (vm.flag(kGallery))
		stairs(vm, vm.position().x < 669);
	vm.approach(518, 458, 3);
	// The search takes place behind the pile of treasure. The sound
	// cues and Brian's remarks play before the hold changes background.
	if (idol) {
		vm.effect(40);
		vm.footstep(14, 450, 80);
		vm.delay(450);
		vm.footstep(14, 450, 80);
		vm.delay(500);
		vm.effect(42);
		vm.footstep(14, 450, 80);
		vm.delay(520);
		vm.footstep(14, 450, 80);
		vm.delay(510);
		vm.effect(44);
		vm.footstep(14, 450, 80);
		vm.delay(490);
		vm.effect(45);
		vm.footstep(14, 450, 80);
		vm.delay(500);
		vm.say(4, 1);
		vm.receive(kIdol, 4, 2);
		vm.setFlag(kTookIdol);
	} else {
		static const struct {
			byte line, sound;
			uint16 stepX, duration;
		} cues[] = {
			{6, 40, 500, 450}, {0, 41, 420, 450}, {0, 0, 360, 400}, {0, 42, 300, 400},
			{0, 43, 250, 420}, {0, 0, 200, 450}, {0, 44, 150, 480}, {0, 0, 100, 450}, {0, 46, 0, 0},
			{7, 47, 0, 2300}, {0, 45, 100, 450}, {0, 41, 200, 450}, {0, 48, 300, 400},
			{0, 42, 400, 400}, {0, 43, 500, 420}, {0, 40, 600, 450}, {0, 40, 700, 480}, {0, 52, 800, 450},
			{8, 49, 0, 2300}, {0, 41, 600, 450}, {0, 40, 700, 480}, {0, 42, 800, 400}, {0, 50, 0, 700},
			{9, 51, 0, 400}, {0, 44, 700, 420}, {0, 40, 600, 450}, {0, 45, 500, 480}, {0, 42, 400, 450},
			{10, 42, 0, 0}, {0, 58, 400, 220}, {0, 42, 500, 250}, {0, 40, 600, 220}, {0, 44, 700, 250},
			{0, 53, 0, 2400}, {0, 44, 600, 420}, {0, 40, 500, 450}, {0, 45, 0, 0}, {0, 56, 400, 480},
			{11, 57, 0, 3300}, {0, 42, 200, 450}, {0, 55, 150, 480}, {0, 42, 100, 450}, {0, 54, 0, 700}
		};
		for (const auto &cue : cues) {
			if (cue.line)
				vm.say(4, cue.line);
			if (cue.sound)
				vm.effect(cue.sound);
			if (cue.stepX)
				vm.footstep(14, cue.stepX, 80);
			if (cue.duration)
				vm.delay(cue.duration);
		}
		vm.say(4, 12);
		vm.fadeRoom(4500, false);
		vm.changeFlag(kLootedHold);
		vm.changeFlag(kGallery);
		vm.background(12);
		vm.animate(25, 10, 10, true);
		vm.fadeRoom(500, true);
		vm.animate(25, 10, 24, true);
		vm.say(4, 13);
		vm.animate(25, 25, 30);
		vm.setPosition(663, 186, 4);
		vm.say(4, 14);
		vm.receive(kVoucher, 4, 15);
	}
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kPackedAnimation}, {6, RoomGraphic::kPackedAnimation},
	{7, RoomGraphic::kMask}, {8, RoomGraphic::kPackedAnimation}, {9, RoomGraphic::kPackedAnimation},
	{10, RoomGraphic::kPackedAnimation}, {11, RoomGraphic::kPackedAnimation}, {13, RoomGraphic::kMask},
	{14, RoomGraphic::kPackedAnimation}, {15, RoomGraphic::kPackedAnimation}, {16, RoomGraphic::kPatch},
	{17, RoomGraphic::kMask}, {24, RoomGraphic::kPackedAnimation}, {25, RoomGraphic::kPackedAnimation}
};

static const Scene5050 kTreasureScene;

const Room kScene5050 = {
	kTreasure, 1024, 600, 26, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kTreasureScene
};

uint Scene5050::backgroundChunk(const RunawayEngine &vm) const {
	return vm.flag(kLootedHold) ? 12 : 0;
}

void Scene5050::init(RunawayEngine &vm, bool restore) const {
	if (!restore)
		vm.setFlag(kGallery);
}

void Scene5050::enter(RunawayEngine &vm, uint) const {
	vm._position = Common::Point(712, 216);
	vm._facing = 4;
	if (!vm.flag(kVisitedHold)) {
		vm.approach(663, 186, 4);
		vm.say(0);
		vm.setFlag(kVisitedHold);
	} else {
		vm.approach(689, 202, 4);
	}
}

void Scene5050::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 1000 >= elapsed)
		return;
	if (!vm.randomVariant(5))
		vm._treasureName = vm.randomVariant(8);
}

void Scene5050::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (light)
		memset(params.light, 75, 3);
}

void Scene5050::draw(RunawayEngine &vm) const {
	if (vm._backgroundChunk >= 18)
		return;
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const bool roomAnimation = anim && anim != RunawayEngine::kReachAnimation;
	if (anim == 25) {
		const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
		const uint mouth = vm._speechIndex < 0 ? 0 : vm._audio.mouth(vm._system->getMillis() - vm._speechStart);
		vm.drawGraphic(25, frame);
		vm.drawGraphic(24, frame > 24 ? frame : 10 + mouth);
	} else if (anim || vm.flag(kLootedHold) || vm._position.y < 397) {
		vm.drawActor();
	}
	// The stair animations already include the gallery railings.
	if (!roomAnimation && vm._position.x > 470)
		vm.drawGraphic(4);
	if (!roomAnimation && vm._position.y < 397)
		vm.drawGraphic(7);
	if (!vm.flag(kLootedHold))
		vm.drawGraphic(13);
	else if (!vm.has(kFunnel))
		vm.drawGraphic(16);
	if (!roomAnimation && vm.walkZone(vm._position) == 8)
		vm.drawGraphic(17);
}

void Scene5050::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{5, 14, -1, 0, {5, 10, 15}},
		{6, 14, -1, 0, {5, 9, 13, 17, 21, 25, 29, 32, 36, 41, 45, 49, 53, 57, 61, 65, 68}},
		{8, 14, -1, 0, {5, 9, 13, 17, 21, 25, 29, 32, 36, 41, 45, 49, 53, 57, 61, 65, 68, 72}},
		{9, 14, -1, 0, {5, 10, 15}},
		{11, 14, -1, 0, {5, 9, 13, 17, 21, 25, 29, 32, 36, 41, 45, 49, 53, 57, 61, 65, 68}},
		{14, 14, -1, 0, {5, 9, 13, 17, 21, 25, 29, 32, 36, 41, 45, 49, 53, 57, 61, 65, 68}},
		{15, 14, -1, 0, {5, 9, 13}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);
}

int Scene5050::actorHeight(const RunawayEngine &vm, Common::Point p) const {
	return vm.flag(kGallery) ? 138 - (CLIP<int>(p.y, 186, 210) - 186) * 26 / 24 : 138;
}

bool Scene5050::canWalkToZone(const RunawayEngine &vm, byte zone) const {
	if (vm.flag(kGallery))
		return zone == 1;
	return zone == 9 || (vm.flag(kLootedHold) && (zone == 4 || zone == 6 || zone == 7));
}

Common::U32String Scene5050::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 2) {
		static const char *const names[] = {
			"INCALCULABLE RICHES", "RESULTS OF LONG CAREER OF PLUNDERING AND PILLAGING",
			"TREASURE OF TREASURES", "GUINNESS WORLD RECORD FOR LARGEST TREASURE EVER",
			"TOTALLY AWESOME BOOTY", "GOLDEN ENVY OF THE SEVEN SEAS", "MALANTUNEZ'S PENSION PLAN", "HUGE TREASURE"
		};
		return vm._strings.translate(names[vm._treasureName]);
	}
	if (id == 3 && vm.flag(kSawFunnel)) return vm._strings.translate("FUNNEL");
	if (id >= 6 && id <= 11 && (vm.flag(kPortraits) & (1 << (id - 6)))) {
		static const char *const portraits[] = {
			"PORTRAIT OF THE NAKAYAMA ROGUE", "PORTRAIT OF THE DRAGON QUEENS",
			"PORTRAIT OF THE INFAMOUS BARON VON KORDSMEIER", "PORTRAIT OF ALPHALPHUS PRIMUS",
			"PORTRAIT OF SMOKEY R. PLANTENBERG", "PORTRAIT OF ANDREA SPYDER"
		};
		return vm._strings.translate(portraits[id - 6]);
	}
	return RunawayScene::hotspotName(vm, id);
}

byte Scene5050::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (!vm.flag(kGallery) && (id == 1 || (id >= 6 && id <= 11))) return 0;
	if (id == 12 || id == 13) return vm.flag(kLootedHold) ? id - 8 : 2;
	if (id == 2 && vm.flag(kLootedHold)) return 0;
	if (id == 3 && !vm.flag(kLootedHold)) return 2;
	if (id == 3 && vm.flag(kGallery)) return 0;
	if (id == 3 && vm.has(kFunnel)) return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene5050::canSkipExit(const RunawayEngine &, byte id) const {
	return id == 1 || id == 4 || id == 5;
}

const char *Scene5050::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if ((id == 4 || id == 5) && use && !vm.flag(kGallery)) return "GO UP THE STAIRS";
	return nullptr;
}

bool Scene5050::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look down the corridor.
		vm.say(1);
		break;
	case 302: // Leave the treasure hold.
		vm.goTo(5033);
		break;
	case 303: // Look at the treasure.
		vm.say(3, vm.randomVariant(4));
		break;
	case 304: // Take the treasure.
		loot(vm);
		break;
	case 305: // Inspect the funnel.
		vm.say(5);
		if (!vm.flag(kSawFunnel))
			vm.say(5, 1);
		vm.setFlag(kSawFunnel);
		break;
	case 306: // Take the funnel.
		if (!vm.flag(kSawFunnel)) {
			vm.say(5);
			vm.say(5, 1);
		}
		vm.setFlag(kSawFunnel);
		vm.say(6);
		vm.approach(319, 570, 5);
		vm.reach(4, 0);
		vm.receive(kFunnel, 6, 1);
		break;
	case 307: // Look at the left staircase.
	case 309: // Look at the right staircase.
		vm.say(7, vm.randomVariant(3));
		break;
	case 308: // Use the left staircase.
	case 310: // Use the right staircase.
		stairs(vm, action == 308);
		break;
	case 311: // Look at the portrait of the Nakayama Rogue.
	case 313: // Look at the portrait of the Dragon Queens.
	case 315: // Look at Baron von Kordsmeier's portrait.
	case 317: // Look at Alphalphus Primus's portrait.
	case 319: // Look at Smokey R. Plantenberg's portrait.
	case 321: { // Look at Andrea Spyder's portrait.
		const uint portrait = (action - 311) / 2;
		const byte seen = vm.flag(kPortraits);
		vm.background(18 + portrait);
		vm.say(action - 300, (seen & (1 << portrait)) ? 1 + vm.randomVariant(portrait == 1 || portrait == 2 ? 2 : 3) : 0);
		vm.background(vm.flag(kLootedHold) ? 12 : 0);
		vm.setFlag(kPortraits, seen | (1 << portrait));
		break;
	}
	case 312: // Take the portrait of the Nakayama Rogue.
	case 314: // Open the portrait of the Dragon Queens.
	case 316: // Use Baron von Kordsmeier's portrait.
	case 318: // Use Alphalphus Primus's portrait.
	case 320: // Use Smokey R. Plantenberg's portrait.
	case 322: // Use Andrea Spyder's portrait.
		vm.say(12, vm.randomVariant(3));
		break;
	case 323: // Tear a portrait with the nail or letter opener.
	case 324: // Smash a portrait with the paperweight or board.
		if (vm.randomVariant(2))
			vm.say(23, vm.randomVariant(3));
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		break;
	case 325: // Feed the treasure to the demon dog.
		vm.say(25);
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
