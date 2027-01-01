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

class Scene3040 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	bool readyForAnimation(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canWalkInRoom(const RunawayEngine &vm) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;

private:
	static void writeOnChalkboard(RunawayEngine &vm, uint line, bool first = false);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"EXIT", {774, 433}, {1200, 600}, 301, 302, 0, 1, 4, 4, "LEAVE THE SHACK"},
	{"GUY WHO RESEMBLES A MONK", {479, 396}, {400, 360}, 303, 304, 0, -1, 1, 3, nullptr},
	{"CABLE", {860, 371}, {920, 385}, 305, 306, 0, 0, 1, 2, "PULL #"},
	{"END OF THE CABLE", {774, 433}, {920, 385}, 307, 308, 0, 0, 1, 2, "TRY TO LOOSEN CABLE"},
	{"CHALKBOARD", {0, 0}, {920, 550}, 311, 312, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kChalkboard, 2, 309, "GIVE # TO @"}, // Give the monk the chalkboard.
	{kCigarHolder, 2, 313, "GIVE # TO @"}, // Give the monk the cigar holder.
	{kChalk, 2, 310, "GIVE # TO @"}, // Give the monk the chalk.
	{kTalc, 2, 314, "GIVE # TO @"}, // Give the monk the talcum powder.
	{kButter, 3, 315, "USE # WITH CABLE"}, // Grease the cable with butter.
	{kButter, 4, 315, "USE # WITH CABLE"} // Grease the end of the cable with butter.
};

const Topic kTopics[] = {
	{0, 0, 10, 12, 2, true, true},
	{0, 1, 0, 13, 2, true, true},
	{0, 2, 11, 14, 3, true, true},
	{0, 3, 255, 16, 1, true, false},
	{10, 0, 10, 18, 2, true, true},
	{10, 1, 10, 19, 2, true, true},
	{10, 2, 0, 20, 1, true, false},
	{11, 0, 11, 21, 3, true, true},
	{11, 1, 11, 22, 3, true, true},
	{11, 2, 11, 24, 2, true, true},
	{11, 3, 11, 26, 4, true, true},
	{11, 4, 0, 28, 1, true, false},
	{20, 0, 20, 38, 39, true, true},
	{20, 1, 30, 40, 41, true, true},
	{20, 2, 20, 42, 43, true, true},
	{20, 3, 31, 46, 47, true, true},
	{20, 4, 255, 48, 49, true, false},
	{30, 0, 30, 50, 51, true, true},
	{30, 1, 30, 52, 53, true, true},
	{30, 2, 20, 54, 0, true, false},
	{31, 0, 255, 55, 69, true, true},
	{31, 1, 255, 57, 69, true, true},
	{31, 2, 255, 59, 69, true, false},
	{40, 0, 40, 75, 75, false, true},
	{40, 1, 40, 77, 77, true, true},
	{40, 2, 50, 79, 79, true, true},
	{40, 3, 40, 80, 80, true, true},
	{40, 4, 255, 82, 82, true, false},
	{50, 0, 50, 84, 84, true, true},
	{50, 1, 50, 85, 85, true, true},
	{50, 2, 50, 86, 86, true, true},
	{50, 3, 40, 87, 87, true, false},
	{51, 0, 51, 88, 88, true, true},
	{51, 1, 255, 89, 89, false, true},
	{52, 0, 52, 91, 91, true, true},
	{52, 1, 52, 93, 93, true, true},
	{52, 2, 52, 95, 95, true, true},
	{52, 3, 52, 97, 97, true, true},
	{52, 4, 40, 99, 99, true, false}
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kAnimation},
	{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kPatch}, {18, RoomGraphic::kAnimation},
	{20, RoomGraphic::kAnimation}, {22, RoomGraphic::kAnimation}, {24, RoomGraphic::kAnimation}
};

static const Scene3040 kMonkShackScene;

const Room kScene3040 = {
	kMonkShack, 1224, 600, 26, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kMonkShackScene
};

void Scene3040::init(RunawayEngine &vm, bool) const {
	vm._npcFrame = vm.flag(kBroncoFixed) ? 8 : 9;
	vm._overlayFrame = 1;
}

void Scene3040::enter(RunawayEngine &vm, uint) const {
	if (vm.flag(kBroncoFixed)) {
		vm._position = Common::Point(1150, 599);
		vm._facing = 7;
		vm.approach(950, 580, 7);
		return;
	}
	vm._position = Common::Point(774, 433);
	vm._facing = 7;
	vm.animate(5, 0, 67);
	vm.setPosition(774, 433, 7);
	vm.approach(950, 580, 7);
	if (!vm.flag(kSawMonk)) {
		vm.say(0);
		vm.changeFlag(kSawMonk);
	}
}

void Scene3040::advance(RunawayEngine &vm) const {
	if (vm._overlayFrame > 1 && ++vm._overlayFrame == vm._graphics[15].frameCount())
		vm._overlayFrame = 1;
	if (vm._animation == 9 || vm._animation == 24 || vm.flag(kJoshuaHelping))
		return;
	if (vm._npcFrame == 422 || vm._npcFrame == 95) {
		vm._npcBlink = !vm._npcBlink && !vm.randomVariant(20);
	} else if (vm.flag(kBroncoFixed)) {
		if (vm._npcFrame == 8) {
			const uint pick = vm.randomVariant(10);
			if (pick < 8)
				vm._npcFrame = pick < 5 ? 9 : 43;
		} else {
			vm._npcFrame = vm._npcFrame == 42 || vm._npcFrame == 79 ? 8 : vm._npcFrame + 1;
		}
	} else if (vm._npcFrame >= 314) {
		vm._npcFrame = vm._npcFrame == 344 ? 314 : vm._npcFrame + 1;
	} else if (vm._npcFrame != 8 || !vm._npcTalking) {
		vm._npcFrame = vm._npcFrame == 45 ? 8 : vm._npcFrame + 1;
	}
}

void Scene3040::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (light <= 3)
		memset(params.light, 100 - 10 * light, 3);
}

void Scene3040::draw(RunawayEngine &vm) const {
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	if (vm.flag(kBroncoFixed)) {
		vm.drawGraphic(17);
		vm.drawGraphic(24, vm._animation == 24 ? frame : vm._npcFrame + (vm._npcSpeaking ? mouth : 0));
		if (!vm._animation && vm._npcFrame == 95 && vm._npcBlink)
			vm.drawGraphic(24, 104);
		vm.drawBrian();
		if (!vm.flag(kTookCable))
			vm.drawGraphic(15, vm._overlayFrame);
		return;
	}

	uint monk = vm._npcFrame;
	if (vm._animation == 22 && frame >= 6)
		monk = 496 + frame - 6;
	else if (vm._animation == 9 || (bank == 9 && frame == 274))
		monk = frame;
	else if (vm._npcFrame == 422 && vm._npcSpeaking)
		monk += mouth;

	// Brian's reactions are in a separate bank, timed to Joshua's board.
	uint brian = 305 + (vm._npcSpeaking ? 0 : mouth);
	if (vm._animation == 9) {
		if (frame >= 131 && frame <= 154)
			brian = frame + 2;
		else if (frame >= 191 && frame <= 216)
			brian = frame;
		else if (frame >= 217 && frame <= 225 && vm._npcHold)
			brian = vm._npcHold + frame - 217;
		else if (frame >= 217 && frame < 250)
			brian = 216;
		else if (frame >= 250 && frame <= 265)
			brian = frame + 3;
		else if (frame >= 275 && frame <= 285)
			brian = 316 + frame - 275;
	}
	if (bank == 9 && frame >= 266 && frame <= 274)
		brian = 269 + (vm._system->getMillis() - vm._speechStart) / 80 % 15;

	if (vm._position.y > 350 && !vm.flag(kJoshuaHelping)) {
		vm.drawGraphic(9, monk);
		if (!vm._animation && vm._npcFrame == 422 && vm._npcBlink)
			vm.drawGraphic(9, 431);
	}
	const bool cable = bank == 5 || bank == 7 || bank == 18 || bank == 20;
	if (bank == 13 || vm._animation == 11 || vm._animation == 22)
		vm.drawGraphic(bank, frame);
	else if (vm._npcTalking)
		vm.drawGraphic(11, brian);
	else if (!cable)
		vm.drawBrian();
	if (vm._position.y <= 350 && !vm.flag(kJoshuaHelping))
		vm.drawGraphic(9, monk);
	if (!cable && bank != 13 && !vm._npcTalking)
		vm.drawGraphic(4);
	// Brian's pull includes the cable. It swings separately after he lets go.
	if (bank != 13 && !vm.flag(kTookCable))
		vm.drawGraphic(15, vm._overlayFrame);
	if (cable)
		vm.drawGraphic(bank, frame);
}

bool Scene3040::readyForAnimation(RunawayEngine &vm) const {
	const RunawayEngine::Command &cmd = vm._commands.front();
	if (cmd.value == 9) {
		// Finish the current idle cycle before nodding or lifting the board.
		if (cmd.x == 47 || cmd.x == 71 || cmd.x == 181)
			return vm._npcFrame < 9 || vm._npcFrame > 45;
		if (cmd.x == 345)
			return vm._npcFrame < 314 || vm._npcFrame >= 344;
	}
	return true;
}

uint Scene3040::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 9 || vm._animation == 11 || vm._animation == 22 || vm._animation == 24)
		return 80;
	return kAnimationFrameTime;
}

void Scene3040::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{5, 8, 895, 523, {7, 12}},
		{5, 4, 814, 443, {18, 26, 33, 42, 53, 57}},
		{7, 4, 795, 424, {6, 13, 20}},
		{7, 8, 848, 470, {26, 32, 38}},
		{18, 8, 929, 540, {14, 15}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{9, 219, 135, 4}, {9, 222, 135, 4}, {9, 224, 135, 4},
		{9, 231, 135, 4}, {9, 233, 135, 4}, {9, 236, 135, 4},
		{9, 239, 135, 4}, {9, 241, 135, 4}, {9, 243, 135, 4},
		{9, 245, 135, 4}, {9, 288, 139, 1},
		{13, 28, 129, 1}, {13, 43, 130, 1}, {13, 52, 131, 1},
		{13, 66, 132, 1}, {13, 73, 133, 1}, {13, 85, 134, 1},
		{18, 33, 150, 3}, {18, 38, 150, 3},
		{18, 44, 150, 3}, {18, 49, 150, 3},
		{20, 6, 150, 3}, {20, 10, 150, 3}, {20, 16, 150, 3},
		{20, 24, 150, 3}, {20, 32, 150, 3}, {20, 40, 150, 3}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);

	if (vm._animation == 18 && first <= 8 && last >= 8)
		vm._audio.playEffect(vm.flag(kSawCable) ? 155 : 157);
}

void Scene3040::finishAnimation(RunawayEngine &vm) const {
	switch (vm._animation) {
	case 9:
		// The handoff and subsequent writes have different lead-ins for Brian.
		vm._npcHold = vm._animationLast == 154 ? 157 : vm._animationLast == 351 ? 430 : 0;
		switch (vm._animationLast) {
		case 313: vm._npcFrame = 314; break;
		case 421: case 599: vm._npcFrame = 422; break;
		default: vm._npcFrame = 8; break;
		}
		break;
	case 11:
		if (vm._animationLast == 304 || vm._animationLast == 336)
			vm._npcTalking = vm._animationLast == 304;
		break;
	case 13:
		vm._overlayFrame = 2;
		break;
	case 24:
		vm._npcFrame = vm._animationLast == 94 ? 95 : 8;
		break;
	default:
		break;
	}
}

int Scene3040::actorHeight(const RunawayEngine &, Common::Point p) const {
	return (p.y > 420 ? 335 + (p.y - 420) * 35 / 90 : 125 + p.y / 2) + (p.x - 850) * 4 / 70;
}

bool Scene3040::canWalkInRoom(const RunawayEngine &vm) const {
	return !vm.flag(kBroncoFixed);
}

Common::U32String Scene3040::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 2 && vm.flag(kMetMonk))
		return vm._strings.translate(vm.flag(kIdentifiedMonk) ? "JOSHUA" : "MONK-LIKE INDIVIDUAL");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene3040::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 6)
		return vm.flag(kBroncoFixed) ? 2 : 0;
	if (id == 2 && (vm.flag(kJoshuaHelping) || vm.flag(kBroncoFixed)))
		return 0;
	if ((id == 3 || id == 4) && vm.flag(kTookCable))
		return 0;
	if (id == 4 && !vm.flag(kTriedCable))
		return 3;
	if (id == 5 && !vm.flag(kBroncoFixed))
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene3040::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (!use && id == 1)
		return "LOOK TOWARDS THE BEACH";
	if (id == 2 && vm.flag(kMetMonk)) {
		if (vm.flag(kIdentifiedMonk))
			return use ? "SPEAK WITH #" : "LOOK AT #";
		return use ? "SPEAK WITH THE MONK-LIKE GUY WE KNOW NOTHING ABOUT EXCEPT THAT HE ISN'T DEAF" :
				"LOOK AT THE MONK-LIKE GUY WE KNOW NOTHING ABOUT EXCEPT THAT HE ISN'T DEAF";
	}
	if (use && id == 4 && vm.flag(kSawCable))
		return "UNTIE END OF CABLE";
	return nullptr;
}

const char *Scene3040::itemCaption(const RunawayEngine &vm, byte id) const {
	if ((id == 3 || id == 4) && vm._selected == kButter && vm.flag(kSawCable))
		return "GREASE END OF THE CABLE";
	return nullptr;
}

bool Scene3040::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look towards the beach.
		vm.say(1, vm.randomVariant(2));
		break;
	case 302: // Leave the shack.
		if (vm.flag(kBroncoFixed))
			vm.approach(1150, 599, 3);
		else
			vm.animate(7, 0, 40);
		vm.goTo(3157);
		break;
	case 303: // Look at the monk.
		if (vm.flag(kBroncoFixed)) {
			vm.say(3, 3 + vm.randomVariant(2));
		} else if (vm.flag(kIdentifiedMonk) == 1) {
			vm.say(3, 3);
			vm.setFlag(kIdentifiedMonk, 2);
		} else {
			vm.say(3, vm.randomVariant(vm.flag(kIdentifiedMonk) ? 4 : 3));
		}
		break;
	case 304: // Talk to the monk.
		if (vm.flag(kBroncoFixed)) {
			vm.approach(950, 580, 7);
			vm.animate(24, 81, 94, true);
			if (vm.flag(kBroncoFixed) == 1) {
				vm.say(4, 2);
				vm.reply(4, 3, 29);
				vm.say(4, 4);
				vm.reply(4, 5, 29);
				vm.setFlag(kBroncoFixed, 2);
			} else {
				const uint line = vm.randomVariant(2) ? 4 : 6;
				vm.say(4, line);
				vm.reply(4, line + 1, 29);
			}
			vm.animate(24, 106, 125);
		} else if (vm.flag(kOutOfChalk) && !vm.flag(kGaveChalk)) {
			vm.say(4, vm.randomVariant(2));
		} else {
			vm.approach(479, 396, 7);
			vm.animate(11, 301, 304);
			if (vm.flag(kIdentifiedMonk)) {
				vm.animate(9, 388, 421, true);
				vm.say(80, 73);
				vm.reply(90, vm.flag(kProvedIdentity) ? 74 : 73, 29);
				vm.converse(40);
			} else if (vm.flag(kMonkChalkboard)) {
				vm.say(80, 36);
				vm.animate(9, 181, 216);
				writeOnChalkboard(vm, 37, true);
				vm.converse(20);
			} else {
				if (!vm.flag(kMetMonk)) {
					vm.say(80, 0);
					vm.delay(2500);
					vm.say(80, 1);
					vm.delay(1800);
					vm.say(80, 2);
					vm.delay(900);
					vm.animate(11, 327, 336);
					vm.approach(479, 396, 4);
					vm.say(80, 3);
					vm.approach(479, 396, 7);
					vm.animate(11, 301, 304);
					for (uint i = 4; i <= 9; ++i) {
						vm.say(80, i);
						if (i == 7 || i == 8)
							vm.animate(9, 47, 69);
						else
							vm.animate(9, 71, 86);
					}
				} else {
					vm.say(80, 11);
					vm.animate(9, 47, 69);
				}
				vm.converse();
			}
		}
		break;
	case 305: // Look at the cable.
		vm.say(5, vm.randomVariant(2));
		break;
	case 306: // Pull the cable.
		vm.say(6, vm.flag(kTriedCable) ? 2 : 0);
		vm.approach(860, 371, 1);
		vm.animate(13, 0, 107);
		vm.setPosition(860, 371, 1);
		vm.say(6, vm.flag(kTriedCable) ? 3 : 1);
		vm.setFlag(kTriedCable);
		break;
	case 307: // Inspect the end of the cable.
		if (vm.flag(kSawCable)) {
			vm.say(7, 5);
		} else {
			vm.say(7);
			vm.approach(774, 433, 1);
			vm.animate(18, 0, 51);
			vm.animate(18, 52, 79, true);
			vm.say(7, 1);
			vm.say(7, 2);
			vm.effect(153);
			vm.say(7, 3);
			vm.animate(20, 0, 54);
			vm.animate(5, 0, 67);
			vm.setPosition(774, 433, 1);
			vm.say(7, 4);
			vm.setFlag(kSawCable);
		}
		break;
	case 308: // Loosen the end of the cable.
		if (vm.flag(kSawCable))
			vm.say(8, vm.randomVariant(2));
		else
			performAction(vm, 307);
		break;
	case 309: // Give the monk the chalkboard.
		if (!vm.flag(kMetMonk)) {
			vm.sayGlobal(25);
		} else {
			vm.say(9);
			vm.approach(479, 396, 7);
			vm.animate(11, 301, 304);
			vm.say(80, 29);
			vm.animate(9, 71, 86);
			vm.say(80, 30);
			vm.queueTake(kChalkboard);
			vm.changeFlag(kMonkChalkboard);
			vm.animate(11, 125, 132);
			vm.animate(9, 131, 154);
			writeOnChalkboard(vm, 31, true);
			vm.say(80, 32);
			writeOnChalkboard(vm, 33);
			vm.say(80, 34);
			writeOnChalkboard(vm, 35);
			vm.converse(20);
		}
		break;
	case 310: // Give the monk the chalk.
		vm.approach(479, 396, 7);
		vm.animate(11, 301, 304);
		vm.say(10);
		vm.animate(22, 0, 40);
		vm.queueTake(kChalk);
		vm.changeFlag(kGaveChalk);
		vm.animate(9, 531, 546, true);
		vm.say(10, 1);
		vm.converse(20);
		break;
	case 311: // Look at the chalkboard.
	case 312: // Take the chalkboard.
		if (action == 311)
			vm.say(11);
		if (vm.flag(kMonkChalkboard) == 1) {
			if (action == 311)
				vm.approach(950, 580, 4);
			vm.say(11, 1);
			vm.changeFlag(kMonkChalkboard, 2);
		}
		if (action == 312)
			vm.say(12, vm.randomVariant(2));
		break;
	case 313: // Give the monk the cigar holder.
		vm.sayGlobal(10);
		break;
	case 314: // Give the monk the talcum powder.
		if (vm.flag(kOutOfChalk))
			vm.say(14);
		else
			vm.sayGlobal(10);
		break;
	case 315: // Grease the cable with butter.
		if (!vm.flag(kSawCable)) {
			vm.say(15);
		} else {
			vm.say(15, 1);
			vm.approach(774, 433, 1);
			vm.animate(18, 0, 79);
			vm.say(15, 2);
			vm.changeFlag(kTookCable);
			vm.receive(kSteelCable, 15, 3);
			vm.animate(20, 0, 54);
			vm.animate(5, 0, 67);
			vm.setPosition(774, 433, 7);
		}
		break;
	default: return false;
	}
	return true;
}

void Scene3040::beginDialogue(RunawayEngine &vm, uint variant) const {
	if (variant == 40) {
		vm.enableQuestion(75, vm.flag(kKnowsTrap) && !vm.flag(kBroncoFixed));
		vm.enableQuestion(89, vm.flag(kKnowsTrap) && !vm.flag(kBroncoFixed));
		vm.enableQuestion(79, !vm.flag(kProvedIdentity));
	}
}

void Scene3040::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(80, topic.question);
	if (topic.page < 20) {
		// Before Brian finds a chalkboard the monk can only nod or shake his head.
		if (topic.answer == 1 || topic.answer == 3)
			vm.animate(9, 71, 86);
		if (topic.answer == 2 || topic.answer == 3 || topic.answer == 4)
			vm.animate(9, 47, 69);
		if (topic.answer == 4)
			vm.animate(9, 71, 86);
		if (vm._restoredContent && (topic.question == 14 || topic.question == 22 || topic.question == 24 || topic.question == 26))
			vm.say(80, topic.question + 1);
		if (topic.question == 16) {
			vm.animate(11, 327, 336);
			if (!vm.flag(kMetMonk)) {
				vm.say(80, 10);
				vm.changeFlag(kMetMonk);
			}
		}
		return;
	}
	if (topic.page < 40) {
		if (topic.page == 31 && vm.flag(kGaveChalk)) {
			writeOnChalkboard(vm, topic.question + 1);
			if (topic.question != 59) {
				vm._page = topic.page;
				return;
			}
			vm.say(80, 61);
			vm.say(80, 62);
			vm.animate(9, 345, 351);
			vm.animate(9, 547, 599);
			vm.changeFlag(kIdentifiedMonk);
			vm.reply(90, 62, 29);
			for (uint i = 63; i <= 68; ++i) {
				vm.say(80, i);
				vm.reply(90, i, 29);
			}
			vm.converse(40);
		} else {
			if (topic.answer) {
				const bool first = vm._npcFrame == 8;
				if (first)
					vm.animate(9, 181, 216);
				writeOnChalkboard(vm, topic.answer, first);
			}
			if (topic.question == 42) {
				vm.say(80, 44);
				writeOnChalkboard(vm, 45);
			} else if (topic.page == 31) {
				vm.say(80, 70);
				writeOnChalkboard(vm, 71);
				vm.animate(9, 345, 387, true);
				vm.say(80, 72);
				vm.animate(9, 71, 86);
				vm.animate(11, 327, 336);
				vm.changeFlag(kOutOfChalk);
			} else if (topic.next == 255) {
				vm.animate(9, 345, 387);
				vm.animate(11, 327, 336);
			}
		}
		return;
	}
	const bool convinced = vm.flag(kProvedIdentity);
	if (topic.answer != 255)
		vm.reply(90, convinced && topic.page == 40 ? topic.answer + 1 : topic.answer, 29);
	if (topic.question == 87) {
		vm.setFlag(kProvedIdentity);
		vm.enableQuestion(75, vm.flag(kKnowsTrap) && !vm.flag(kBroncoFixed));
		vm.enableQuestion(77);
		vm.enableQuestion(80);
	} else if (topic.question == 80 && convinced) {
		vm._page = 51;
	} else if (topic.question == 77 && convinced) {
		vm._page = 52;
	} else if (topic.question == 82) {
		vm.animate(9, 461, 495);
		vm.animate(11, 327, 336);
	} else if (topic.question == 89) {
		vm.say(80, 90);
		vm.goTo(3104);
	} else if (topic.page == 52 && topic.question != 99) {
		vm.say(80, topic.question + 1);
	}
}

void Scene3040::cancelDialogue(RunawayEngine &vm) const {
	vm.farewell(vm._page < 20 ? 16 : vm._page < 40 ? 48 : 82);
}

void Scene3040::writeOnChalkboard(RunawayEngine &vm, uint line, bool first) {
	if (!first)
		vm.animate(9, 345, 351);

	// Each ten characters of the first subtitle add another writing stroke.
	Common::U32String text;
	const int index = vm._audio.findLine(vm.speechRoom() * 10000U + 80000 + line * 10);
	if (index >= 0)
		vm._audio.readLine(index, text);
	for (uint i = 0; i <= text.size() / 10; ++i) {
		if (i & 1)
			vm.animate(9, 229, 248);
		else
			vm.animate(9, 217, 228);
	}

	// Brian reads the board aloud while Joshua holds it up.
	vm.animate(9, 249, 265);
	vm.animate(9, 266, 274, true);
	vm.say(80, line);
	vm.animate(9, 275, 313);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
