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
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

class Scene6030 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void init(RunawayEngine &vm) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void prepareDraw(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 3; }
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void callFinnegan(RunawayEngine &vm);
	static void chapter6LadderAction(RunawayEngine &vm, byte spot, Verb verb, byte item);
	static void showCans(RunawayEngine &vm, Verb verb, bool rigCase);
};

static const Scene6030 kLadderScene;

const Room kScene6030 = {kLadder, 1280, 1352, 22, "RESOURCE.D03", 0, 1, 3, kLadderScene};

void Scene6030::enter(RunawayEngine &vm, uint) const {
	switch (vm._state.room) {
	case kAlley:
		vm.enter(kLadder, Common::Point(751, 1351), 7);
		vm.walkTo(650, 1288, 7);
		break;
	case kFinnegan:
		vm.enter(kLadder, Common::Point(784, 584), 3);
		vm.walkTo(811, 561, 5);
		break;
	case kRooftop:
		vm.enter(kLadder, Common::Point(314, 640), 1);
		vm.animate(17, 34, 0);
		break;
	default:
		vm.enter(kLadder, Common::Point(652, 1178), 5);
		break;
	}
}

void Scene6030::init(RunawayEngine &vm) const {
	vm._phoneAction = vm._random.getRandomBit();
}

void Scene6030::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (vm._animation == 8 && !vm._choices.empty()) {
		if (vm._frame >= 51)
			vm._frame = vm._frame == 95 ? 0 : vm._frame + 1;
		else if (!vm._frame && !vm._random.getRandomNumber(399))
			vm._frame = 51;
	}
}

void Scene6030::prepareDraw(RunawayEngine &vm) const {
	if (vm._state.flags[kChapter6Phase]) {
		if (vm._animation == 6)
			vm._camera.y = 632 - vm._frame * 8;
		else if (vm._animation == 11)
			vm._camera.y = 280 - vm._frame * 35;
		else if (vm._animation == 7)
			vm._camera.y = (vm._frame - 26) * 632 / 18;
	}
}

void Scene6030::draw(RunawayEngine &vm) const {
	if (vm._background.h == RunawayEngine::kHeight) {
		if (vm._animation == 14 || vm._animation == 15 || vm._animation == 16)
			vm.drawActor();
		return;
	}
	if (vm._state.flags[kChapter6Phase]) {
		if (vm._animation == 17) {
			vm.drawAnimation(9, vm._frame > 26 ? vm._frame - 26 : 0);
			vm.drawAnimation(18, vm._frame);
			vm.drawAnimation(17, vm._frame);
			vm.drawAnimation(4, 0, true);
			return;
		}
		vm.drawAnimation(9, 0);
		if (vm._animation == 8) {
			const bool talking = vm._npc && vm._speaking && (vm._frame == 0 || vm._frame == 25);
			vm.drawAnimation(8, vm._frame + (talking ? vm.mouthFrame() : 0));
			if (vm._camera.y) {
				vm.drawAnimation(5, (vm._time / RunawayEngine::kFrameTime) % 12);
				vm.drawPlayer();
				vm.drawAnimation(4, 0, true);
			}
			if (vm._frame >= 118)
				dimRunawaySurface(*vm._screen.surfacePtr(), vm._frame < 140 ? 140 - vm._frame : 0, 22);
			return;
		}
	}
	vm.drawAnimation(5, (vm._time / RunawayEngine::kFrameTime) % 12);
	vm.drawActor();
	vm.drawAnimation(4, 0, true);
}

float Scene6030::playerScale(const RunawayEngine &vm, Common::Point pos) const {
	float scale;
	if (vm._state.flags[kChapter6Phase] && pos.y < RunawayEngine::kHeight)
		scale = CLIP(5833.14f - 0.80982f * pos.x - 8.27586f * pos.y, 280.0f, 1000.0f);
	else
		scale = MIN(1000.0f, 0.12618f * pos.x + 1.49431f * pos.y - 1186.162f);
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene6030::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	if (vm._camera.y && spot >= 7)
		return 0;
	if (!vm._camera.y && spot != 2 && spot < 7)
		return 0;
	return spot;
}

void Scene6030::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	if (vm._state.flags[kChapter6Phase] && (spot == 2 || spot >= 7 || item)) {
		chapter6LadderAction(vm, spot, verb, item);
		return;
	}
	const bool look = verb == kLook;
	if (item) { // Use an item near the ladder on the first visit.
		vm.useAlleyItem(spot, item);
		return;
	}

	switch (spot) {
	case 1: // Return to the lower alley.
		if (look) {
			vm.say(2, vm._state.flags[kChapter6Phase] ? 1 + vm._random.getRandomBit() : 0);
		} else {
			vm.walkTo(800, 1351, 4);
			vm.enter(kAlley);
		}
		break;
	case 2: // Inspect or climb the ladder on the first visit.
		if (look) {
			vm.say(6, 0);
		} else {
			vm.walkTo(752, 1154, 1);
			vm.animate(6, 0, 44);
			vm._music.stop();
			vm.playMovie("DATAVD02.000");
			vm.enter(kSession);
		}
		break;
	case 3: // Inspect or search the garbage can.
		if (look)
			vm.say(9, vm._random.getRandomBit() ? 1 + vm._state.flags[kAskedCans] : 0);
		else if (vm._random.getRandomBit())
			vm.say(10, 0);
		else
			vm.speak(1011000 + 10 * vm._random.getRandomNumber(3));
		break;
	case 4: // Order a hot dog, take the cart or repair it.
		if (look)
			vm.say(13, vm._random.getRandomBit());
		else
			vm.say(14, vm._state.flags[kFoodStandAction] ? 1 + vm._state.flags[kFoodStandAction] : vm._state.flags[kAskedHunger]);
		break;
	case 5: // Inspect the booth, take the phone or make a call.
		if (look) {
			vm.say(16, vm._random.getRandomBit());
		} else if (!vm._phoneAction) {
			vm.say(17, 0);
		} else {
			vm.say(17, 1);
			vm.walkInView(vm._state.position, 4);
			vm.say(17, 2);
		}
		if (!look)
			vm._phoneAction = vm._random.getRandomBit();
		break;
	case 6: // Look or go towards the main street.
		vm.say(look ? 19 : 20, vm._random.getRandomBit());
		break;
	}
}

Verb Scene6030::defaultVerb(const RunawayEngine &vm, byte spot) const {
	if (spot == 2 && vm._state.flags[kCalledFinnegan] && !vm._state.flags[kPitchedStory])
		return kTalk;
	return spot == 1 || spot == 2 || spot == 8 || (spot == 7 && vm._state.flags[kVisitedRoof]) ? kGo : kLook;
}

Verb Scene6030::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && spot == 6)
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

uint Scene6030::exitDirection(const RunawayEngine &vm, byte spot, bool, bool &turn) const {
	turn = spot == 6;
	return spot == 1 ? 3 : spot == 6 ? 1 : spot == 2 && !vm._camera.y ? 4 : 0;
}

void Scene6030::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	flags[kFoodStandAction] = vm._random.getRandomBit() ? 0 : 1 + vm._random.getRandomBit();
}

ActionCaption Scene6030::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kGo && spot == 2)
		id = vm._camera.y ? 25 : 26;
	if (verb == kUse && spot == 4)
		id = 20 + flags[kFoodStandAction];
	if (verb == kUse && spot == 5)
		id = 23 + vm._phoneAction;
	return ActionCaption(id, verb);
}

ItemCaption Scene6030::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kLadder);
	const Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;

	const bool tool = item == kIronHook || item == kRubble || item == kHammer;
	if ((spot == 2 || spot == 4 || spot >= 6) && (item == kBlowtorch || item == kSpray || tool))
		return vm._strings.caption(3, room, 20, item);
	return vm._strings.caption(3, room, spot, 20);
}

void Scene6030::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (chunk == 6 &&
			(frame == 7 || frame == 10 || frame == 13 || frame == 16 || frame == 21 ||
			 frame == 24 || frame == 29 || frame == 32 || frame == 36 || frame == 43))
		vm._audio.play("RESOURCE.S00", 44 + vm._random.getRandomNumber(3), Audio::Mixer::kSFXSoundType, vm._footstep, 155);
	if (reverse && chunk == 17) {
		if (frame == 25)
			vm.playEffect(70);
		if (frame == 4)
			vm.playFootstep();
	}
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{7, 2, 0}, {7, 7, 0}, {7, 12, 0}, {7, 15, 0},
		{7, 19, 0}, {7, 23, 0}, {7, 27, 0}, {7, 30, 0},
		{7, 34, 0}, {7, 38, 0}, {7, 43, 0},
		{8, 103, 0}, {8, 128, 0}, {8, 135, 0}, {8, 141, 0},
		{8, 149, 0}, {8, 157, 0}, {8, 167, 0},
		{11, 1, 0}, {11, 7, 0}, {12, 10, 0}, {12, 16, 0},
		{12, 21, 0}, {12, 25, 0}, {12, 31, 0}, {12, 37, 0},
		{14, 5, 0}, {14, 7, 60}, {14, 15, 61}, {14, 22, 62},
		{14, 41, 63}, {14, 45, 60}, {14, 52, 61}, {14, 57, 60},
		{14, 69, 0}, {15, 13, 64}, {15, 16, 65},
		{16, 13, 64}, {16, 16, 65},
		{17, 11, 0}, {17, 13, 0}, {17, 24, 67}, {17, 26, 68}, {17, 30, 69}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene6030::callFinnegan(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	const bool first = !flags[kCalledFinnegan];

	auto lean = [&](bool out) {
		vm.animate(8, out ? 19 : 24, out ? 24 : 19);
		vm._animation = 8;
		vm._frame = out ? 25 : 0;
	};

	auto reject = [&]() {
		vm.animate(8, 45, 49);
		vm._animation = 8;
		vm._frame = 0;
		vm.inventoryLine(93, 17, true);
	};

	// Tom leans out as the camera travels from Brian to the office.
	auto pan = [&](bool up) {
		const int bottom = kScene6030.height - RunawayEngine::kHeight;
		const uint32 start = vm._system->getMillis();
		vm._animation = 8;
		while (vm.running() && vm._camera.y != (up ? 0 : bottom)) {
			const uint elapsed = vm._system->getMillis() - start;
			const int distance = MIN<int>(8 * (elapsed / 10), bottom);
			vm._camera.y = up ? bottom - distance : distance;
			vm._frame = up ? MIN<uint>(19 + elapsed / RunawayEngine::kFrameTime, 25) : 25;
			if (vm.poll(false))
				break;
			vm.tick();
		}
		vm._camera.y = up ? 0 : bottom;
		vm._frame = 25;
	};

	if (first)
		vm.say(4, 10);
	vm.walkTo(752, 1154, 1);
	vm.say(90, first ? 1 : 5);
	vm.say(91, first ? 1 : 5, true);
	if (first)
		vm.say(90, 2);
	flags[kCalledFinnegan] = 1;
	pan(true);
	vm.say(91, first ? 2 : 6, true);
	lean(false);

	const bool appointment = !flags[kAskedAppointment] || (flags[kAskedAppointment] == 2 && vm._random.getRandomBit());
	const uint sign = flags[kAskedSign] == 2 ? vm._random.getRandomBit() : flags[kAskedSign];
	Common::Array<Choice> topics;
	if (!appointment)
		topics.push_back({92, 0});
	static const byte ideas[] = {5, 6, 8};
	topics.push_back({92, ideas[flags[kAskedIdeas]]});
	topics.push_back({92, 15 + sign});
	topics.push_back({92, flags[kAskedRoof] && vm._random.getRandomNumber(3) ? 19U : 18U});
	if (appointment)
		topics.push_back({92, 2});
	topics.push_back({92, 25, true});

	Common::Array<Choice> pitches;
	while (vm.running() && !flags[kPitchedStory]) {
		Common::Array<Choice> &options = pitches.empty() ? topics : pitches;
		const int answer = vm.choose(options, false, false);
		if (vm._frame >= 51) {
			vm.animate(8, vm._frame, 95);
			vm._animation = 8;
			vm._frame = 0;
		}
		if (answer < 0 || options[answer].variant == 25) {
			vm.inventoryLine(92, 25);
			lean(true);
			vm.inventoryLine(93, 25, true);
			break;
		}
		const Choice choice = options.remove_at(answer);
		const uint topic = choice.variant;
		vm.say(choice.row, topic);
		if (choice.row == 94) {
			if (topic == 3) {
				vm.say(95, 3, true);
				lean(true);
				vm.say(95, 5, true);
				vm.animate(8, 98, 117);
				vm.animate(8, 118, 169, -1, vm.lineId(95, 4), true);
				flags[kPitchedStory] = 1;
			} else if (topic == 20) {
				pitches.clear();
			} else {
				reject();
			}
			continue;
		}
		if (topic == 0 || topic == 2) {
			if (!topic)
				lean(true);
			vm.say(93, topic + (flags[kAskedAppointment] == 2 ? vm._random.getRandomBit() : 0), true);
			if (!topic)
				lean(false);
			if (flags[kAskedAppointment] < 2)
				++flags[kAskedAppointment];
		} else if (topic == 5) {
			vm.say(93, 5, true);
			flags[kAskedIdeas] = 1;
			topics.insert_at(answer, Choice(92, 6));
		} else if (topic == 6 || topic == 8) {
			if (topic == 6) {
				vm.say(93, 6, true);
				vm.say(92, 7);
				lean(true);
				vm.say(93, 7, true);
				lean(false);
			}
			vm.inventoryLine(93, 8, true);
			flags[kAskedIdeas] = 2;
			topics.insert_at(answer, Choice(92, 8));
			// Shuffle the seven decoys once per pitch, then show the selected stories in script order.
			byte decoys[] = {0, 1, 2, 4, 5, 6, 7};
			for (byte &decoy : decoys)
				SWAP(decoy, decoys[vm._random.getRandomNumber(ARRAYSIZE(decoys) - 1)]);
			for (uint i = 0; i < 8; ++i) {
				if (i == 3 || Common::find(decoys, decoys + 4, i) != decoys + 4)
					pitches.push_back({94, i});
			}
			pitches.push_back({94, 20});
		} else if (topic == 15) {
			vm.say(93, 15, true);
			if (!flags[kAskedSign])
				flags[kAskedSign] = 1;
		} else if (topic == 16) {
			vm.say(93, 16, true);
			vm.say(92, 17);
			reject();
			flags[kAskedSign] = 2;
		} else {
			vm.say(93, topic, true);
			flags[kAskedRoof] = 1;
		}
	}
	if (flags[kPitchedStory]) {
		vm.enter(kFinnegan);
	} else {
		pan(false);
		vm._animation = -1;
	}
}

void Scene6030::chapter6LadderAction(RunawayEngine &vm, byte spot, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const bool look = !item && verb == kLook;
	if (item && !(spot == 8 && item == kTrophy) && !(spot == 9 && item == kBriefcase)) {
		const bool money = item == kBills || item == kTenMillion;
		if (spot == 1) { // Throw an item down the alley.
			vm.rejectThrow();
		} else if (spot == 2 && (item == kIronHook || item == kBlowtorch)) { // Hang the hook on the ladder or unweld it.
			vm.say(item == kIronHook ? 8 : 7, 0);
		} else if (spot == 3 && item == kBlowtorch) { // Set fire to the garbage can.
			vm.say(11, 0);
		} else if (spot == 3) { // Put an item in the garbage can.
			vm.rejectPlacement(true);
		} else if (spot == 4 && money) { // Spend money at the hot dog cart.
			vm.say(14, flags[kAskedHunger]);
		} else if (spot == 5 && money) { // Pay for a phone call.
			vm.say(18, 0);
		} else if (spot != 5 && (item == kBlowtorch || item == kSpray || item == kRubble || item == kIronHook || item == kHammer)) {
			// Use the blowtorch, paint, rubble, hook or hammer away from the booth.
			vm.rejectChapter6Item(item);
		} else if (spot == 6) { // Throw an item towards the main street.
			vm.rejectThrow();
		} else if (spot == 7) { // Put an item in the elevator.
			vm.rejectPlacement(true);
		} else if (spot == 8) { // Send an item to Finnegan.
			vm.speak(vm._random.getRandomBit() ? 1017000 : 1022000);
		} else if (spot == 9 && (item == kGasMask || item == kFlyers || item == kBills)) {
			// Spray the mask, leaflets or bills with chloroform.
			if (flags[kOpenedCans] && flags[kAskedCans])
				vm.say(item == kGasMask ? 34 : 32, 0);
			else
				vm.speak(1019000 + 10 * vm._random.getRandomBit());
		} else if (spot == 9 && (item == kScript || item == kSuit)) { // Spray the script or suit with chloroform.
			vm.say(33, 0);
		} else if (item == kAlleyFunnel || item == kPlan || item == kTray || (spot == 2 && money)) {
			// Use the funnel, plan or tray, or try to bribe the ladder.
			vm.rejectChapter6Item(item);
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 2: // Call Finnegan or climb up or down the ladder.
		if (look) {
			vm.say(6, flags[kMetFinnegan] ? 2 + vm._random.getRandomBit() : 1);
		} else if (!flags[kPitchedStory]) {
			callFinnegan(vm);
		} else if (vm._camera.y) {
			vm.walkTo(752, 1154, 1);
			vm.animate(6, 0, 44);
			vm.animate(11, 0, 8);
			vm._camera.y = 0;
			vm._state.position = Common::Point(825, 560);
			vm._state.facing = 1;
			vm._walk.reset(vm._state.position);
		} else {
			vm.walkTo(825, 560, 5);
			vm.animate(12, 0, 41);
			vm.animate(7, 26, 44);
			vm._camera.y = 632;
			vm._state.position = Common::Point(752, 1154);
			vm._state.facing = 1;
			vm._walk.reset(vm._state.position);
		}
		break;
	case 7: // Take the elevator to the roof.
		if (look) {
			if (flags[kVisitedRoof] && vm._random.getRandomBit())
				vm.say(24, 1);
			else
				vm.inventoryLine(40, 0);
		} else {
			if (!flags[kVisitedRoof])
				vm.say(22, 0);
			vm.walkTo(314, 640, 1);
			vm.animate(17, 0, flags[kVisitedRoof] ? 34 : 26);
			if (!flags[kVisitedRoof])
				vm.playMovie("DATAVD19.000");
			vm.enter(kRooftop);
		}
		break;
	case 8: // Inspect or enter Finnegan's office.
		if (look) {
			vm.say(26, vm._random.getRandomNumber(2));
		} else {
			if (item) // Bring the Golden Chicken to Finnegan.
				vm.say(27, 0);
			vm.walkTo(784, 584, 7);
			vm.enter(kFinnegan);
		}
		break;
	case 9: // Inspect or open the chloroform containers.
		if (!item && !look && flags[kOpenedCans]) {
			vm.say(30, flags[kOpenedCans] == 1 ? 3 : 3 + vm._random.getRandomBit());
			flags[kOpenedCans] = 2;
		} else if (!item) {
			showCans(vm, verb, false);
		} else if (flags[kCaseContents] < 2) { // Treat the contents of the briefcase with chloroform.
			vm.speak(1019000 + 10 * vm._random.getRandomBit());
		} else if (flags[kCaseContents] == 3) {
			vm.say(31, 7);
		} else {
			// Brian discusses the trap back on the landing, outside the close-up.
			if (!flags[kOpenedCans])
				showCans(vm, kUse, false);
			if (!vm.running())
				return;
			if (!vm.hasItem(kGasMask)) {
				if (!flags[kTriedChloroform])
					vm.say(31, 0);
				vm.say(31, flags[kTriedChloroform] ? 2 : 1);
				flags[kTriedChloroform] = 1;
			} else {
				vm.say(31, flags[kTriedChloroform] ? 6 : 0);
				showCans(vm, kUse, true);
			}
		}
		break;
	}
}

void Scene6030::showCans(RunawayEngine &vm, Verb verb, bool rigCase) {
	byte *flags = vm._state.flags;
	vm.walkTo(1085, 560, 1);
	Room cans = kScene6030;
	cans.height = RunawayEngine::kHeight;
	if (!vm.loadBackground(cans, 21)) {
		vm.fail("Cannot load the Runaway 3 cans");
		return;
	}
	if (rigCase) {
		vm.animate(flags[kPaintedCase] ? 16 : 15);
		vm.playMovie("DATAVD12.000");
		flags[kCaseContents] = 3;
	} else if (!flags[kOpenedCans]) {
		if (verb == kLook || !flags[kSeenCans])
			vm.say(29, 0);
		flags[kSeenCans] = 1;
		if (verb == kUse) {
			vm.say(30, 0);
			vm.animate(14, 0, 33, 13);
			vm.animate(14, 34, 72, 13, vm.lineId(30, 1));
			vm.say(30, 2);
			flags[kOpenedCans] = 1;
		}
	} else if (flags[kCaseContents] == 3) {
		vm.say(29, 3);
		if (!flags[kSeenRiggedCase] || !vm._random.getRandomNumber(3))
			vm.say(29, 4);
		flags[kSeenRiggedCase] = 1;
	} else {
		vm.say(29, 1 + vm._random.getRandomBit());
	}
	if (!vm.loadBackground(kScene6030, 0)) {
		vm.fail("Cannot return to the Runaway 3 ladder");
		return;
	}
	if (verb == kLook)
		return;
	vm._state.facing = 4;
	if (rigCase && vm._restoredContent)
		vm.say(31, 5);
	if (!rigCase || !vm.checkPlan())
		vm.walkTo(876, 552, 5);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
