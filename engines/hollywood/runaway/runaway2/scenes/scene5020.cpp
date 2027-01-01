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

class Scene5020 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void updateAmbient(RunawayEngine &vm, uint elapsed) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void afterCommands(RunawayEngine &vm, uint elapsed) const override;
	void adjustCamera(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override { return 385 + (p.y - 600) / 6; }
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const uint32 kFirstCrewLine = 51006000;

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {497, 805}, {508, 602}, 301, 302, 0, 1, 4, 4, "ENTER THE CABIN"},
	{"WINDOW", {676, 791}, {706, 682}, 303, 304, 0, 0, 1, 2, "OPEN THE WINDOW"},
	{"WINDOW", {}, {284, 698}, 305, 306, 0, 0, 1, 2, "OPEN THE WINDOW"},
	{"PIRATES", {}, {512, 0}, 307, 308, 0, 0, 1, 3, "SPEAK WITH THE PIRATES"},
	{"BOTTLE", {}, {722, 0}, 309, 310, 0, 0, 1, 2, "TAKE THE HANGING BOTTLE"},
	{"SEA", {479, 787}, {479, 883}, 311, 312, -1, 0, 1, 4, "GO DOWN TO THE DINGHY"},
	{"SUNFLOWER SEED REMAINS", {263, 802}, {263, 550}, 313, 314, 0, 1, 1, 2, "SEARCH THROUGH SUNFLOWER SEED REMAINS"},
	{"RIGHT-HAND WINDOW SILL", {676, 791}, {676, 791}, 315, 316, 0, 0, 1, 2, "REMOVE NAIL FROM WINDOW SILL"},
	{"PORT", {122, 813}, {0, 900}, 317, 318, -1, -1, 1, 4, "THROW SELF INTO THE SEA AT PORT"},
	{"STARBOARD", {906, 756}, {1024, 900}, 319, 320, -1, -1, 1, 4, "THROW SELF INTO THE SEA AT STARBOARD"}
};

const ItemAction kItems[] = {
	{kGrog, 2, 330, "BREAK GLASS WITH #"}, // Break the right window with the grog bottle.
	{kNail, 2, 331, "SCRATCH GLASS WITH THE NAIL"}, // Scratch the right window with the nail.
	{kPaperweight, 2, 330, "BREAK GLASS WITH #"}, // Break the right window with the paperweight.
	{kLetterOpener, 2, 330, "BREAK GLASS WITH #"}, // Break the right window with the letter opener.
	{kBoard, 2, 325, "RESTORE BOARD'S LOST HONOR BY RETURNING ITS STATUS AS A WINDOW SILL"}, // Replace the board under the right window.
	{kSoap, 2, 330, "BREAK GLASS WITH #"}, // Break the right window with the soap.
	{kGrog, 3, 330, "BREAK GLASS WITH #"}, // Break the left window with the grog bottle.
	{kNail, 3, 331, "SCRATCH GLASS WITH THE NAIL"}, // Scratch the left window with the nail.
	{kPaperweight, 3, 330, "BREAK GLASS WITH #"}, // Break the left window with the paperweight.
	{kLetterOpener, 3, 330, "BREAK GLASS WITH #"}, // Break the left window with the letter opener.
	{kSoap, 3, 330, "BREAK GLASS WITH #"}, // Break the left window with the soap.
	{kDemonDog, 4, 328, "LOUDLY YELL \"LOOK WHAT I'VE DONE WITH YOUR MATE, YOU FILTHY SWINE!\""}, // Show the pirates the demon dog.
	{0, 4, 327, "SHOW # TO THE PIRATES"}, // Show the pirates an item.
	{kGrog, 5, 321, "FILL THE HANGING BOTTLE WITH GROG"}, // Use the grog bottle on the hanging bottle.
	{0, 6, 326, "THROW # ONTO THE DECK"}, // Throw an item onto the deck above the dinghy.
	{kDemonDog, 7, 329, "GIVE SEED REMAINS TO DEMON DOG"}, // Give the seed remains to the demon dog.
	{kNail, 8, 323, "FIX WINDOW SILL USING THE NAIL"}, // Fix the windowsill with the nail.
	{kPaperweight, 8, 322, "SMASH THE WINDOW SILL"}, // Smash the windowsill with the paperweight.
	{kLetterOpener, 8, 324, "DETACH WINDOW SILL USING THE MULTI-PURPOSE LETTER-OPENER"}, // Pry off the windowsill with the letter opener.
	{0, 9, 326, "THROW # ONTO THE DECK"}, // Throw an item onto the deck to port.
	{0, 10, 326, "THROW # ONTO THE DECK"} // Throw an item onto the deck to starboard.
};

void pourGrog(RunawayEngine &vm) {
	if (!vm.flag(kFullGrog)) {
		const uint variant = vm.pirateActions().bottle;
		vm.say(21, variant == 3 ? 2 : variant == 2 ? 3 : variant ? 1 + vm.randomVariant(2) : 0);
		if (variant == 3) {
			vm.delay(500);
			vm.say(21, 4);
		}
		return;
	}
	if (vm.flag(kFedParrot) != 3) {
		vm.say(21, 10);
		return;
	}
	if (vm.flag(kSill) == 1 || !vm.has(kFunnel)) {
		vm.say(21, vm.flag(kSill) == 1 ? 5 : 8);
		if (!vm.has(kFunnel)) {
			vm.delay(500);
			vm.say(21, 6);
			vm.delay(500);
			vm.say(21, 7);
		}
		return;
	}
	vm.say(21, 20);
	vm.approach(676, 791, 1);
	vm.animate(8, 81, 109);
	vm.animate(40, 0, 149);
	vm.animate(40, 150, 240, true);
	vm.reply(21, 21, 34);
	vm.animate(40, 241, vm.restoredContentEnabled() ? 271 : 311, true);
	vm.reply(21, 22, 17);
	if (vm.restoredContentEnabled()) {
		vm.animate(40, 272, 311, true);
		vm.reply(21, 23, 34);
	}
	vm.animate(8, 109, 136);
	vm.approach(623, 776, 4);
	vm.say(21, 24);
	vm.approach(623, 776, 0);
	vm.moveHead(RunawayHeadMovement::kUp, 1);
	vm.reply(21, 25, 17);
	vm.say(21, 26);
	vm.moveHead(RunawayHeadMovement::kUp, 1);
	vm.reply(21, 27, 34);
	vm.animate(8, 57, 80, true);
	for (uint i = 28; i <= 34; ++i) {
		if (i == 32)
			vm.delay(2000);
		vm.reply(21, i, i % 2 ? 34 : 17);
	}
	vm.changeFlag(kPiratesGone);
	vm.changeFlag(kFullGrog, 0);
	if (vm.restoredContentEnabled())
		vm.say(21, 40);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation}, {14, RoomGraphic::kAnimation},
	{16, RoomGraphic::kAnimation}, {18, RoomGraphic::kAnimation}, {20, RoomGraphic::kAnimation},
	{22, RoomGraphic::kAnimation}, {24, RoomGraphic::kAnimation}, {26, RoomGraphic::kAnimation},
	{28, RoomGraphic::kAnimation}, {30, RoomGraphic::kAnimation}, {32, RoomGraphic::kAnimation},
	{34, RoomGraphic::kAnimation}, {36, RoomGraphic::kAnimation}, {38, RoomGraphic::kAnimation},
	{40, RoomGraphic::kAnimation}
};

static const Scene5020 kBalconyScene;

const Room kScene5020 = {
	kBalcony, 1024, 900, 42, {0, 0, 0, 260},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 40, kBalconyScene
};

void Scene5020::init(RunawayEngine &vm, bool) const {
	const uint first = vm.randomVariant(8);
	for (uint i = 0; i < ARRAYSIZE(vm._balconyFrames); ++i) {
		if (vm.flag(kVisitedBalcony) && !vm.flag(kPiratesGone))
			vm._balconyFrames[i] = 0;
		else if (first >= ARRAYSIZE(vm._balconyFrames))
			vm._balconyFrames[i] = vm.randomVariant(10) / 7;
		else
			vm._balconyFrames[i] = i < first ? 0 : vm.randomVariant(vm._graphics[10 + 2 * i].frameCount());
	}
}

void Scene5020::enter(RunawayEngine &vm, uint entry) const {
	vm._position = Common::Point(497, 805);
	vm._facing = 4;
	vm.approach(479, 787, 4);
	if (entry == 5021) {
		vm.animate(38, 0, 11);
		vm.say(0, 50);
		vm.animate(38, 24, 31);
		vm.say(0, 51);
		vm.say(0, 52);
		vm.approach(497, 805, 1);
		vm.goTo(5015);
	} else if (!vm.flag(kVisitedBalcony)) {
		static const byte colors[] = {34, 17, 34, 34, 17, 17, 34, 17, 34, 34, 17, 17, 17, 34, 43};
		for (uint i = 0; i < ARRAYSIZE(colors); ++i) {
			if (i == 1 || i == 7) {
				if (i == 7) {
					vm.approach(479, 787, 4);
					vm.reach(2, 0);
				}
				vm.approach(479, 787, 0);
				vm.moveHead(RunawayHeadMovement::kUp, 2);
			} else if (i == 2) {
				vm.changeFlag(kVisitedBalcony);
			} else if (i == 3) {
				vm.animate(8, 1, 24, true);
			} else if (i == 12) {
				vm.animate(8, 25, 54, true);
			}
			vm.reply(0, i, colors[i]);
		}
		vm.approach(479, 787, 4);
	} else if (vm.flag(kPiratesGone)) {
		// The pirates finish eating while Brian is away from the balcony.
		if (vm.flag(kSeedPile) == 1) {
			vm.setFlag(kSeedPile, 2);
			if (vm._restoredContent)
				vm.say(21, 41);
		}
	} else {
		const uint exchange = vm.randomVariant(10);
		if (exchange < 3)
			vm.startBackgroundDialogue(50200200 + exchange * 20, exchange == 1 ? 17 : 34, 2, exchange == 1 ? 34 : 17);
	}
	// The original stores the delay in a single byte of 80 ms ticks.
	vm._roomTimer = (byte)((20 + vm.randomVariant(40)) * 12) * 80;
}

void Scene5020::updateAmbient(RunawayEngine &vm, uint elapsed) const {
	if (vm._entry != 5020 || vm.flag(kPiratesGone) || vm._animation == 8 || vm._heldAnimation == 8) {
		if (vm._backgroundLine >= 0)
			vm.stopBackgroundDialogue();
		return;
	}
	// Give scripted actions priority over the off-screen crew.
	const bool busy = vm._speechIndex >= 0 || !vm._commands.empty() || vm._animation || vm._pendingAction;
	if (busy && vm._backgroundLine >= 0 && vm._audio.lineId(vm._backgroundLine) >= kFirstCrewLine)
		vm.stopBackgroundDialogue();
	if (vm._inventory || vm._roomTime % 80 >= elapsed)
		return;

	if ((vm._npcFrame > 0 && vm._npcFrame < 24) || (vm._npcFrame >= 25 && vm._npcFrame < 55)) {
		if (++vm._npcFrame == 55)
			vm._npcFrame = 0;
	}
	if (vm._backgroundLine >= 0) {
		const uint id = vm._audio.lineId(vm._backgroundLine);
		if (id >= 50200200 && id < 50200260 && vm._roomTime - vm._backgroundStart < 80)
			vm._npcFrame = (id / 10) % 2 ? 38 : 1;
		return;
	}
	if (busy)
		return;
	if (vm._roomTimer >= 80) {
		vm._roomTimer -= 80;
		return;
	}

	static const struct {
		byte line, color, count;
	} exchanges[] = {
		{30, 34, 2}, {32, 34, 2}, {34, 17, 1}, {35, 34, 1}, {36, 17, 1},
		{37, 34, 1}, {38, 17, 1}, { 9, 34, 2}, {39, 17, 1}, {40, 34, 1}
	};
	const uint choice = vm.randomVariant(ARRAYSIZE(exchanges) + (vm._restoredContent ? 3 : 0));
	if (choice < ARRAYSIZE(exchanges)) {
		const auto &exchange = exchanges[choice];
		vm.startBackgroundDialogue(50200000 + exchange.line * 10, exchange.color, exchange.count, 17);
	} else {
		// The off-screen crew have two short exchanges and a four-line breakfast joke.
		const uint crew = choice - ARRAYSIZE(exchanges);
		vm.startBackgroundDialogue(kFirstCrewLine + crew * 1000, 34, crew == 2 ? 4 : 2, 17);
	}
	vm._roomTimer = (byte)((20 + vm.randomVariant(40)) * 12) * 80;
}

void Scene5020::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 3000 >= elapsed)
		return;
	if (vm.flag(kTriedJump))
		vm._pirateActions.jump = vm.randomVariant(3);
	vm._pirateActions.bottle = vm.randomVariant(4);
}

void Scene5020::advance(RunawayEngine &vm) const {
	// Each layer runs to completion. The pirates' first exchange stops new
	// cycles until the bottle has been filled and the crew has gone.
	static const byte chances[] = {10, 12, 8, 6, 14};
	const bool active = !vm.flag(kVisitedBalcony) || vm.flag(kPiratesGone);
	for (uint i = 0; i < ARRAYSIZE(vm._balconyFrames); ++i) {
		byte &frame = vm._balconyFrames[i];
		if (frame || (active && !vm.randomVariant(chances[i])))
			frame = (frame + 1) % vm._graphics[10 + 2 * i].frameCount();
	}
}

void Scene5020::afterCommands(RunawayEngine &vm, uint) const {
	// Keep the balcony camera raised through the spoken parts of the bottle sequence.
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const int frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (anim == 8 && frame >= 81 && frame <= 109)
		vm._camera.y = MAX(10, 260 - 9 * (frame - 81));
	else if (anim == 8 && frame > 109 && frame <= 136)
		vm._camera.y = 10 + 9 * (frame - 109);
	else
		vm._camera.y = anim == 40 ? 10 : 260;
}

void Scene5020::adjustCamera(RunawayEngine &vm) const {
	vm._camera.y = vm._room->cameraLimits.bottom;
}

void Scene5020::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (anim == 40) {
		vm.drawGraphic(6, 2);
		vm.drawGraphic(8, 24);
		vm.drawActor();
		return;
	}
	for (uint i = 0; i < ARRAYSIZE(vm._balconyFrames); ++i)
		vm.drawGraphic(10 + 2 * i, vm._balconyFrames[i]);
	vm.drawGraphic(6, vm.flag(kSill));
	if (vm.flag(kPiratesGone))
		vm.drawGraphic(5);
	else
		vm.drawGraphic(8, anim == 8 ? frame : vm._npcFrame);
	if (anim == 8) {
		vm.drawBrian();
	} else if (!vm._animation && vm._speechIndex >= 0 && !vm._npcSpeaking &&
			(anim == 20 || anim == 22 || anim == 24 || anim == 26 || anim == 38)) {
		const uint pose = anim == 20 || anim == 24 ? 32 : 12;
		vm.drawGraphic(anim, pose + vm._audio.mouth(vm._system->getMillis() - vm._speechStart));
	} else {
		vm.drawActor();
	}
	vm.drawGraphic(4);
}

uint Scene5020::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 8)
		return vm._animationLast >= 81 ? 10 : 80;
	return kAnimationFrameTime;
}

void Scene5020::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{40, 5, 512, 0, {20, 44, 290, 291}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{30, 41, 141, 3}, {30, 50, 141, 3},
		{30, 69, 141, 3}, {30, 79, 141, 3},
		{32, 28, 144, 3}, {32, 40, 144, 3}, {32, 71, 147, 1},
		{34, 20, 140, 1}, {34, 47, 141, 3},
		{34, 61, 141, 3}, {34, 76, 141, 3},
		{36, 24, 144, 3}, {36, 35, 147, 1},
		{40, 90, 93, 1}, {40, 143, 93, 1}, {40, 163, 95, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void Scene5020::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 8)
		vm._npcFrame = vm._animationLast == 54 ? 0 : vm._animationLast == 136 ? 56 : vm._animationLast;
}

byte Scene5020::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 5 && vm.flag(kPiratesGone)) return 4;
	if (id == 11) return vm.flag(kSill) == 2 ? 8 : 2;
	if (id == 12) return !vm.flag(kSill) && vm.flag(kSawWindow) ? 8 : 0;
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene5020::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (!use) {
		switch (id) {
		case 1: return "LOOK AT THE CABIN";
		case 2: case 3: return "LOOK AT THE WINDOW";
		case 4: return "LOOK AT THE PIRATES";
		case 5: return "LOOK AT THE HANGING BOTTLE";
		case 6: return "LOOK AT THE DINGHY";
		case 8: return "LOOK AT WINDOW SILL";
		default: break;
		}
	}
	if (id == 9 || id == 10) {
		if (!use) return id == 9 ? "LOOK PORT" : "LOOK STARBOARD";
		if (vm._pirateActions.jump == 1) return "PERFORM MORTAL DOUBLE PIKE WITH INVERTED TRIPLE CORKSCREW";
		if (vm._pirateActions.jump == 2) return "FEED 160 POUNDS OF PRIME ENGLISH MEAT TO THE SHARKS";
	}
	return nullptr;
}

const char *Scene5020::itemCaption(const RunawayEngine &vm, byte id) const {
	if (id == 5 && vm._selected == kGrog && !vm.flag(kFullGrog)) {
		static const char *const verbs[] = {
			"MAKE A TOAST", "FILL HANGING BOTTLE USING THE EMPTY BOTTLE",
			"THROW ONE BOTTLE AT THE OTHER, TO SEE WHAT HAPPENS", "SWITCH BOTTLES"
		};
		return verbs[vm._pirateActions.bottle];
	}
	return nullptr;
}

bool Scene5020::performAction(RunawayEngine &vm, uint action) const {
	const byte sill = vm.flag(kSill);
	switch (action) {
	case 301: // Look at the cabin.
	case 308: // Talk to the pirates.
	case 312: // Climb down to the dinghy.
	case 322: // Smash the windowsill with the paperweight.
	case 330: // Break a window with an item.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 302: // Enter the cabin.
		vm.goTo(5011);
		break;
	case 303: // Look at the right window.
	case 305: // Look at the left window.
		if (action == 305)
			vm.say(5);
		else if (!vm.flag(kSawWindow))
			vm.say(3);
		vm.say(3, sill == 1 ? 2 : 1);
		if (sill == 2 || action == 305)
			vm.say(3, 3);
		if (action == 303)
			vm.setFlag(kSawWindow);
		break;
	case 304: // Open the right window.
	case 306: { // Open the left window.
		const uint variant = vm.randomVariant(4);
		if (variant < 2)
			vm.say(4, variant);
		else if (variant == 2)
			vm.sayGlobal(1, 2);
		else
			vm.sayGlobal(25);
		break;
	}
	case 307: // Look at the pirates.
		vm.moveHead(RunawayHeadMovement::kUp, 2);
		vm.say(7, vm.flag(kSawPirates) ? vm.randomVariant(3) : 0);
		vm.setFlag(kSawPirates);
		break;
	case 309: // Look at the hanging bottle.
		vm.say(9, vm.flag(kPiratesGone) ? 2 : vm.randomVariant(2));
		break;
	case 310: // Take the hanging bottle.
		vm.say(10, (sill == 2 ? 2 : 0) + vm.randomVariant(2));
		break;
	case 311: { // Look at the dinghy.
		const uint variant = vm.flag(kSawDinghy) ? vm.randomVariant(3) : 0;
		if (!variant) {
			vm.approach(479, 787, 4);
			vm.animate(38, 0, 11);
		}
		vm.say(11, variant == 2 ? 2 : vm.flag(kSawDinghy) ? vm.randomVariant(2) : 0);
		if (!variant)
			vm.animate(38, 24, 31);
		vm.setFlag(kSawDinghy);
		break;
	}
	case 313: // Look at the sunflower seed remains.
		if (vm.flag(kSeedPile) == 2)
			vm.say(13, 2);
		else
			vm.say(13, vm.flag(kSeedPile) ? vm.randomVariant(2) : 0);
		break;
	case 314: { // Search the seed remains.
		const bool five = vm.flag(kPiratesGone);
		if (vm.flag(kSeedPile) == (five ? 2 : 0)) {
			vm.say(14, five ? 4 : 0);
			vm.animate(28, 0, 48);
			vm.changeFlag(kFiveSeeds, five);
			vm.changeFlag(kSeedPile, five ? 3 : 1);
			vm.receive(kSeeds, 14, five ? 5 : 1);
		} else {
			vm.say(14, 2 + vm.randomVariant(2));
		}
		break;
	}
	case 315: // Look at the right windowsill.
		vm.say(15, sill == 2);
		break;
	case 316: // Remove the nail from the windowsill.
		vm.say(16, vm.flag(kTriedSill));
		vm.setFlag(kTriedSill);
		break;
	case 317: // Look to port.
	case 319: { // Look to starboard.
		const bool port = action == 317;
		const uint variant = vm.flag(kSawSea) ? vm.randomVariant(5) : 0;
		if (variant == 4) {
			vm.say(port ? 17 : 19, port ? vm.randomVariant(4) : 0);
			break;
		}
		vm.approach(port ? 122 : 906, port ? 813 : 756, port ? 5 : 3);
		if (variant < 2) {
			vm.animate(port ? 22 : 26, 0, 11);
			vm.say(17, vm.flag(kSawSea) ? vm.randomVariant(3) : 0);
			vm.animate(port ? 22 : 26, 24, 31);
		} else {
			vm.animate(port ? 20 : 24, 0, 31);
			vm.say(port ? 17 : 19, port ? 3 : 1);
			vm.animate(port ? 20 : 24, 44, 53);
		}
		vm.setFlag(kSawSea);
		break;
	}
	case 318: // Jump overboard to port.
	case 320: { // Jump overboard to starboard.
		const uint variant = vm.flag(kTriedJump) ? vm.randomVariant(6) : 3;
		if (variant < 4)
			vm.say(18, variant);
		else
			vm.sayGlobal(variant == 4 ? 2 : 11);
		vm.setFlag(kTriedJump);
		break;
	}
	case 321: // Use the grog bottle on the hanging bottle.
		pourGrog(vm);
		break;
	case 323: // Fix the windowsill with the nail.
	case 325: // Replace the board under the right window.
		if (!vm.has(kPaperweight)) {
			vm.say(action == 323 ? 23 : 25, action == 323);
		} else if (sill == 2 || (action == 325 && sill != 1)) {
			vm.say(23);
		} else {
			vm.approach(676, 791, 1);
			vm.say(action == 323 ? 23 : 24, 2);
			if (action == 323) {
				vm.animate(34, 0, 100);
				vm.changeFlag(kSill, 2);
				vm.sayGlobal(27);
			} else {
				vm.animate(30, 0, 77);
				vm.changeFlag(kSill, 2);
				vm.animate(30, 78, 95);
				vm.queueTake(kBoard);
				vm.say(25, 1);
			}
			vm.queueTake(kNail);
			vm.changeFlag(kTwoNails, 0);
			vm.approach(623, 776, 5);
		}
		break;
	case 324: // Pry off the windowsill with the letter opener.
		vm.say(24, sill ? 2 : 0);
		vm.approach(676, 791, 1);
		if (sill)
			vm.changeFlag(kSill);
		vm.animate(sill ? 32 : 36, 0, sill ? 93 : 74);
		if (!sill)
			vm.changeFlag(kSill);
		vm.changeFlag(kTwoNails);
		vm.give(kNail);
		vm.receive(kBoard, 24, sill ? 3 : 1);
		vm.approach(623, 776, 5);
		break;
	case 326: // Throw an item onto the deck.
		switch (vm.randomVariant(3)) {
		case 0: vm.sayGlobal(17, vm.randomVariant(2)); break;
		case 1: vm.sayGlobal(14, vm.randomVariant(3)); break;
		case 2: vm.sayGlobal(25); break;
		}
		break;
	case 327: // Show the pirates an item.
		switch (vm.randomVariant(4)) {
		case 0: vm.say(27); break;
		case 1: vm.say(27, 1); break;
		case 2: vm.sayGlobal(11); break;
		case 3: vm.sayGlobal(2); break;
		}
		break;
	case 328: // Show the pirates the demon dog.
		vm.sayGlobal(14, vm.randomVariant(3));
		break;
	case 329: // Give the seed remains to the demon dog.
		vm.say(29);
		break;
	case 331: // Scratch a window with the nail.
		vm.say(31);
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
