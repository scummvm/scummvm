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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

class Scene2080 final : public RunawayScene {
public:
	void mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const override;
	void enter(RunawayEngine &vm, uint entrance) const override;
	void init(RunawayEngine &vm) const override { initRecreation(vm); }
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override { return animation == 26 && frame == 6; }
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	void changeView(RunawayEngine &vm) const override { turnInRecreation(vm); }
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	bool takeCursor(const RunawayEngine &vm, byte spot) const override;
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void turnInRecreation(RunawayEngine &vm);
	static void initRecreation(RunawayEngine &vm);
	static void waitForPalmer(RunawayEngine &vm);
	static void advanceGuard(RunawayEngine &vm, bool init = false);
	static void advancePalmer(RunawayEngine &vm);
	static byte recreationSpot(const RunawayEngine &vm, byte spot);
	static void advanceNice(RunawayEngine &vm);
	static void advanceHollister(RunawayEngine &vm);
	static void approachNice(RunawayEngine &vm);
	static void guardSuitcase(RunawayEngine &vm, bool machete);
	static void moveNice(RunawayEngine &vm);
	static void bookmanAction(RunawayEngine &vm, Verb verb);
	static void visitWashroom(RunawayEngine &vm);
};

static const Scene2080 kRecreationScene;

const Room kScene2080 = {kRecreation, 1852, 1440, 28, "RESOURCE.B08", 0, 1, 3, kRecreationScene};

static bool nearSuitcase(Common::Point pos) {
	// Mr. Nice reacts as soon as Brian crosses any edge of this octagon.
	static const Common::Point area[] = {
		{895, 1105}, {756, 1127}, {727, 1171}, {781, 1217},
		{895, 1238}, {1025, 1236}, {1052, 1176}, {993, 1130}
	};
	Common::Point prev = area[ARRAYSIZE(area) - 1];
	for (const Common::Point &point : area) {
		const Common::Point edge = point - prev;
		const Common::Point offset = pos - prev;
		if (edge.x * offset.y > edge.y * offset.x)
			return false;
		prev = point;
	}
	return true;
}

void Scene2080::mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const {
	if (vm._state.flags[kBoardState] == 3 && vm._state.flags[kGaveMint]) {
		mask = 4;
		routes = 6;
	}
}

void Scene2080::enter(RunawayEngine &vm, uint entrance) const {
	const bool left = entrance == kLeftDoor;
	vm.enter(kRecreation, left ? Common::Point(1424, 510) : Common::Point(1560, 615), 5);
	vm.walkTo(left ? 1414 : 1500, left ? 514 : 615, 5);
	if (vm._state.flags[kRecreationState])
		return;

	vm._state.flags[kRecreationState] = kSeenRecreation;
	vm._palmerFrame = 1;
	vm._palmerTalking = true;
	vm.walkTo(650, 625, 1);
	waitForPalmer(vm);
	vm.say(0, 0, true);
	vm.walkTo(922, 505, 1);
	vm.say(0, 1);
	vm.say(0, 2, true);
	vm.playMovie("DATAVB12.000");
	vm.animate(20);
	vm.say(0, 7, true);
	vm.say(0, 8);
	vm._palmerTalking = false;
	vm._palmerFrame = 45;
	vm.walkTo(1416, 513);
	vm.enter(kCorridor, Common::Point(578, 475), 3);
	vm.say(0, 60);
	vm.animate(41);
	vm.take(kPill, vm.lineId(0, 62));
}

void Scene2080::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (vm._state.flags[kHospitalPhase] == kMedicated) {
		advanceGuard(vm);
	} else {
		advancePalmer(vm);
		advanceNice(vm);
		advanceHollister(vm);
	}
}

void Scene2080::draw(RunawayEngine &vm) const {
	const byte *flags = vm._state.flags;
	if (!vm._camera.y) {
		const uint blink = (vm._time % 3000) / RunawayEngine::kChapter2FrameTime;
		vm.drawAnimation(16, blink < 3 ? blink : 0);
		vm.drawAnimation(7, vm.hasItem(kClips) ? 1 : 0);
		if (flags[kBoardState])
			vm.drawAnimation(9, 0);
		if (flags[kHospitalPhase] == kMedicated)
			vm.drawAnimation(27, vm._palmerFrame);
		else
			vm.drawAnimation(18, vm._speaking && vm._npc ? 26 + vm.mouthFrame() : vm._palmerFrame);
		vm.drawAnimation(19, vm._palmerWindow);
		vm.drawActor();
		vm.drawAnimation(8, 0, true);
	} else {
		if (vm.hasItem(kClips))
			vm.drawAnimation(10, 0);
		if (flags[kHospitalPhase] != kMedicated) {
			const bool swapping = vm._animation == 23;
			if (swapping && vm._frame >= 13 && vm._frame <= 15) {
				// These frames omit the board that Brian is holding.
				vm.drawAnimation(11, vm._npcFrame + (vm._npcFrame < 99 ? 201 : 110));
			} else {
				vm.drawAnimation(11, vm._npcFrame);
				if (vm._npcFrame >= 235)
					vm.drawAnimation(14, flags[kCutElastics] ? 1 : 0);
				else if (flags[kBoardState] == 3 || (swapping && vm._frame > 15))
					vm.drawAnimation(13, vm._npcFrame);
			}
			vm.drawAnimation(12, vm._hollisterFrame);
		}
		vm.drawActor();
		vm.drawAnimation(15, 0);
	}
}

float Scene2080::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.y < 502)
		scale = 7.21053f * pos.y - 3022.684f;
	else if (pos.y < RunawayEngine::kHeight)
		scale = MIN(1000.0f, -0.03323f * pos.x + 2.67032f * pos.y - 719.047f);
	else
		scale = 2.69886f * pos.y - 2535.653f + 0.02f * (pos.x - 170);
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene2080::resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point) const {
	if (zone == (vm._camera.y ? 12 : 8))
		return RunawayEngine::kTurnAround;
	return recreationSpot(vm, spot);
}

void Scene2080::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	const bool look = verb == kLook;
	byte *flags = vm._state.flags;
	if (spot == 37 && item != kFlashlight) { // Inspect or enter the air vent.
		// The same ventilation hatch is visible from both sides of the room.
		const Common::Point hatch = vm._camera.y ? Common::Point(1050, 1010) : Common::Point(1285, 480);
		vm.walkInView(vm._state.position, runawayFacingTo(vm._state.position, hatch));
		if (item) { // Throw an item through the vent.
			vm.speak(1017000);
		} else {
			byte &tried = flags[look ? kSeenRecreationHatch : kTriedRecreationHatch];
			vm.say(look ? 83 : 84, flags[kCasinoHatch] && (!tried || vm._random.getRandomBit()));
			tried = flags[kCasinoHatch] != 0;
		}
		return;
	}
	if (item) {
		const bool person = spot == 3 || spot == 4 || (spot >= 16 && spot <= 18);
		if (isRecreationExit(spot)) { // Leave an item in an adjoining room.
			static const byte replies[] = {0, 2, 3, 4, 5};
			vm.speak(277000 + 10 * replies[vm._random.getRandomNumber(ARRAYSIZE(replies) - 1)]);
		} else if (isRecreationRadiator(spot) && canDamageRadiator(item)) { // Hit a radiator with a heavy tool.
			vm.inventoryLine(72, flags[kChuckState] != 0);
		} else if (isRecreationRadiator(spot) && (item == kBowl || item == kCandles) && flags[kHospitalPhase]) {
			// Melt candle wax on a radiator.
			vm.inventoryLine(73, flags[kTriedMeltingWax]);
			flags[kTriedMeltingWax] = 1;
		} else if (person && (item == kMachete || item == kIronBar)) { // Threaten someone with the machete or iron bar.
			vm.refuseWeapon();
		} else if (item == kElastics && spot == 17) { // Return the elastic straps to Mr Nice.
			vm.say(71, 0);
		} else if (person && (item == kElastics || item == kTube || item == kShackles)) {
			// Try to strangle someone with the elastics, tube or shackles.
			vm.inventoryLine(74, vm._random.getRandomBit());
		} else if (person && item == kVacuum) { // Use the vacuum on a person.
			vm.refuseVacuum();
		} else if (person && item == kPhotocopy) { // Show someone the photocopy.
			vm.inventoryLine(82, vm._random.getRandomBit());
		} else if (person && spot != 3 && item == kFunnel) { // Offer the funnel to Ernie, Mr Nice or Hollister.
			vm.inventoryLine(80, vm._random.getRandomBit());
		} else if ((spot == 19 || spot == 20) && item == kVacuum) { // Vacuum Mr Nice's suitcase.
			vm.inventoryLine(83, 0);
		} else if (spot == 4 && item == kChips) { // Give Ernie the casino chips.
			if (!flags[kCanGiveChips]) {
				vm.inventoryLine(78, vm._random.getRandomBit());
			} else {
				vm.say(75, 0);
				vm.walkTo(922, 505, 1);
				vm.enter(kPalmer, kGiveChips);
			}
		} else if (spot == 18 && item == kMints) { // Give Hollister a mint.
			if (flags[kGaveMint]) {
				vm.say(31, vm._random.getRandomBit());
				return;
			}
			vm.walkTo(1580, 1176, 7);
			vm.playMovie("DATAVB02.000");
			flags[kGaveMint] = 1;
			flags[kPingPongAction] = 2;
			vm._hollisterFrame = 235;
			vm._hollisterGesture = false;
			vm.updateAmbience();
			moveNice(vm);
		} else if (spot == 21 && item == kBoard) { // Exchange whiteboards.
			if (flags[kBoardState] < 2) {
				vm.say(vm._restoredContent ? 22 : 20, 0);
				return;
			}
			if (flags[kBoardState] == 3) {
				if (!flags[kTriedBoardSwap] || vm._random.getRandomBit())
					vm.say(22, 10);
				else
					vm.speak(1014000 + 10 * vm._random.getRandomBit());
				flags[kTriedBoardSwap] = 1;
				return;
			}
			vm.walkTo(797, 1187, 1);
			vm.say(22, 1);
			// A skipped approach can leave Mr. Nice midway through reaching down.
			vm._npcFrame = vm._npcFrame < 99 ? 54 : 149;
			vm.animate(23, 0, 25, 22);
			flags[kBoardState] = 3;
			flags[kExaminedBoard] = 0;
			if (vm._restoredContent)
				vm.say(22, 2);
			moveNice(vm);
		} else if (item == kMachete && spot == 20) { // Cut the elastic straps off the unguarded suitcase.
			if (flags[kCutElastics]) {
				if (!flags[kTriedCutElastics] || vm._random.getRandomBit())
					vm.say(28, 2);
				else
					vm.speak(1011000 + 10 * vm._random.getRandomNumber(3));
				flags[kTriedCutElastics] = 1;
				return;
			}
			vm.walkTo(1511, 1237, 0);
			vm.say(28, 0);
			vm.walkTo(1535, 1200);
			vm.playMovieRange("DATAVB03.000", 1, 174);
			flags[kCutElastics] = 1;
			vm.take(kElastics, vm.lineId(28, 1));
			vm.playMovieRange("DATAVB03.000", 175, 199);
			vm.walkTo(1602, 1245, 4);
			vm._state.position = Common::Point(1590, 1205);
			vm._state.facing = 4;
			vm._walk.reset(vm._state.position);
		} else if (item == kMachete && spot == 19) { // Try cutting the straps while Mr Nice guards the suitcase.
			byte &tried = flags[kTriedSuitcase];
			if (tried < 5)
				++tried;
			if (tried == 1) {
				guardSuitcase(vm, true);
			} else {
				vm.walkInView(vm._state.position, runawayFacingTo(vm._state.position, Common::Point(900, 1160)));
				vm.say(25, tried < 5 ? tried + 1 : 3 + vm._random.getRandomNumber(2));
			}
		} else if (spot == 19 || spot == 20) { // Put another item in the suitcase.
			vm.speak(277040);
		} else if (spot == 11 && (item == kMachete || item == kForceps || item == kIronBar)) { // Force open the cupboard.
			vm.say(80, 0);
		} else if (item == kMarker && spot == 21) { // Write on the whiteboard with the marker.
			vm.say(82, flags[kBoardState] < 2 ? vm._random.getRandomBit() : 2);
		} else if (item == kBoard && (spot == 16 || spot == 17)) { // Give Mr Nice the whiteboard.
			vm.say(spot == 16 ? 69 : 70, 0);
		} else if (item == kCandles && spot == 18) { // Give Hollister the candles.
			vm.say(76, 0);
		} else if ((item == kMarker || item == kPen) && (spot == 32 || spot == 14 || spot == 23)) {
			// Retouch the drawings or leave a pen among the markers.
			vm.say(spot != 32 ? 79 : item == kMarker ? 77 : 78, 0);
		} else if (spot == 3) { // Give Miss Palmer another item.
			vm.say(73, 0);
		} else if (spot >= 16 && spot <= 18) { // Give Mr Nice or Hollister another item.
			vm.speak(1022000);
		} else if (item == kFlashlight) { // Shine the flashlight around the room.
			vm.inventoryLine(89, vm._random.getRandomBit());
		} else if (spot == 26) { // Offer Mr Bookman an item.
			vm.say(74, 0);
		} else if ((item == kChips || item == kFunnel) && spot != 4 && spot < 26) {
			// Try the chips or funnel elsewhere in the room.
			vm.inventoryLine(item == kChips ? 78 : 79, vm._random.getRandomBit());
		} else {
			vm.refuse();
		}
		return;
	}

	switch (spot) {
	case 1: // Look into or return to the hallway.
		if (look) {
			vm.speak(1005000 + 10 * vm._random.getRandomNumber(2));
		} else {
			vm.walkTo(1560, 615, 1);
			vm.enter(kCorridor, Common::Point(578, 490), 4);
		}
		break;
	case 2: // Visit the Foreign Affairs Bureau or talk to Dr Reset.
		if (flags[kHospitalPhase]) {
			if (look) {
				vm.say(3, flags[kHospitalPhase] == kMedicated ? 5 + flags[kKnowsPill] : !flags[kMetMickey] ? 2 : 3 + vm._random.getRandomBit());
			} else {
				vm.walkTo(645, 480, 5);
				if (!flags[kMetMickey])
					vm.say(4, 1);
				vm.enter(kTelevision, Common::Point(), 0);
				vm.enter(kTelevision);
				vm.enter(kRecreation, Common::Point(675, 480), 2);
				vm.walkTo(735, 501, 4);
			}
		} else if (look) {
			vm.say(3, vm._random.getRandomBit());
		} else {
			vm.walkTo(645, 480, 5);
			if (!flags[kSeenTV]) {
				vm.say(4, 0);
				flags[kSeenTV] = 1;
			}
			vm.enter(kTelevision, Common::Point(), 0);
			vm.animate(5, 0, 10);
		}
		break;
	case 3: // Look at or talk to Miss Palmer.
		if (look)
			vm.say(6, vm._random.getRandomNumber(4));
		else {
			vm.walkTo(922, 505, 1);
			waitForPalmer(vm);
			vm.enter(kPalmer);
		}
		break;
	case 4: // Look at or talk to Ernie.
		if (look)
			vm.say(8, flags[kCanGiveChips]);
		else {
			vm.walkTo(922, 505, 1);
			vm.enter(kPalmer);
		}
		break;
	case 5: // Search the wastebasket for candles.
		if (look) {
			vm.say(10, (vm.hasItem(kCandles) || flags[kBowlState]) ? 3 : vm._random.getRandomNumber(2));
		} else if (!vm.hasItem(kCandles) && !flags[kBowlState]) {
			vm.walkTo(890, 504, 0);
			vm.say(11, 0);
			vm.reachForItem(false);
			vm.take(kCandles, vm.lineId(11, 1));
			vm.reachForItem(true);
		} else {
			vm.say(11, 2);
		}
		break;
	case 6: // Inspect or take a whiteboard.
		if (look) {
			vm.say(12, flags[kSeenBoards] ? vm._random.getRandomNumber(2) : 0);
			flags[kSeenBoards] = 1;
		} else if (!flags[kBoardState]) {
			vm.walkTo(1361, 512, 0);
			vm.say(13, 0);
			vm.reachForItem(false);
			flags[kBoardState] = 1;
			vm.take(kBoard, vm.lineId(13, 1));
			vm.reachForItem(true);
		} else {
			vm.say(13, 2 + vm._random.getRandomBit());
		}
		break;
	case 7: // Inspect or take the jumbo paper clips.
	case 22: // Take the paper clips from the other side.
		if (look) {
			vm.say(14, 0);
		} else {
			if (spot == 22)
				vm.walkTo(167, 1273, 7);
			else
				vm.walkTo(1468, 555, 1);
			vm.say(15, 0);
			vm.reachForItem(false);
			vm.take(kClips, vm.lineId(15, 1));
			vm.reachForItem(true);
		}
		break;
	case 10: // Look into or enter the Oval Office.
		if (look)
			vm.say(35, vm._random.getRandomNumber(2));
		else
			visitWashroom(vm);
		break;
	case 11: // Inspect or open the cupboard.
		vm.say(look ? 36 : 37, look ? vm._random.getRandomNumber(2) : vm._random.getRandomBit());
		break;
	case 12: // Inspect or take the books.
		vm.say(look ? 38 : 39, vm._random.getRandomNumber(2));
		break;
	case 13: // Inspect or play the board games.
		vm.say(look ? 40 : 41, vm._random.getRandomNumber(look ? 5 : 2));
		break;
	case 14: // Inspect or take the drawings.
	case 23: // Inspect or take the other drawings.
		vm.say(look ? 42 : 43, vm._random.getRandomNumber(look ? 3 : 2));
		break;
	case 16: // Look at or talk to Mr Nice.
		if (look) {
			if (flags[kNiceApproaches] < 2)
				vm.say(16, vm._random.getRandomBit());
			else if (flags[kBoardState] < 3)
				vm.say(16, 1 + vm._random.getRandomBit());
			else
				vm.say(16, vm._random.getRandomBit() ? 3 : 0);
		} else {
			byte &talked = flags[kTalkedToNice];
			if (talked < 4)
				++talked;
			if (talked == 3) {
				vm.say(17, 2);
				approachNice(vm);
				vm.say(17, 3);
				const uint32 start = vm._system->getMillis();
				while (vm.running() && vm._system->getMillis() - start < 2000 && !vm.poll(false))
					vm.tick();
				vm.say(17, 4);
				vm.walkInView(vm._state.position, 4);
			} else {
				vm.walkInView(vm._state.position, runawayFacingTo(vm._state.position, Common::Point(900, 1160)));
				vm.say(17, talked < 3 ? talked - 1 : vm._random.getRandomBit());
			}
		}
		break;
	case 17: // Look at or talk to Mr Nice in the car.
		vm.say(look ? 18 : 19, look ? vm._random.getRandomBit() : 0);
		break;
	case 18: // Look at or talk to Hollister.
		if (look) {
			if (!flags[kSeenHollister]) {
				vm.say(29, 0);
				flags[kSeenHollister] = 1;
			} else if (!flags[kGaveMint]) {
				vm.say(29, 1);
				vm.say(29, 2);
			} else {
				vm.say(29, flags[kBoardState] == 3 ? 5 : 3 + vm._random.getRandomBit());
			}
		} else {
			const Flag talked = flags[kGaveMint] ? kTalkedToDriver : kTalkedToHollister;
			const uint reasons = flags[kGaveMint] ? 4 : 3;
			if (!flags[talked]) {
				for (uint i = 0; i < reasons * 2; ++i)
					vm.say(30, i);
				flags[talked] = 1;
			} else {
				vm.say(30, 1 + 2 * vm._random.getRandomNumber(reasons - 1));
			}
		}
		break;
	case 19: // Inspect or reach for Mr Nice's guarded suitcase.
		if (look) {
			if (!flags[kNiceApproaches])
				vm.say(23, vm._random.getRandomBit());
			else
				vm.say(23, flags[kTriedSuitcase] ? 3 : 2);
		} else {
			guardSuitcase(vm, false);
		}
		break;
	case 20: // Inspect or take the unguarded suitcase.
		vm.say(look ? 26 : 27, flags[kCutElastics] ? (look ? 2 : 1) : 0);
		break;
	case 21: // Inspect or take the whiteboard on the floor.
		if (look) {
			if (flags[kNiceApproaches] == 1) {
				vm.say(20, 0);
			} else if (flags[kBoardState] < 3) {
				vm.say(20, vm._random.getRandomNumber(2));
			} else if (vm._random.getRandomNumber(7) < 5) {
				vm.say(20, 4);
			} else {
				vm.say(20, 0);
				vm.walkInView(vm._state.position, 4);
				vm.say(20, 3);
			}
		} else {
			vm.say(21, vm._random.getRandomBit());
		}
		break;
	case 25: // Inspect or take down the banner.
		vm.say(look ? 44 : 45, look ? vm._random.getRandomNumber(2) : vm._random.getRandomBit());
		break;
	case 26: // Talk to Mr Bookman or ask him for a book.
		bookmanAction(vm, verb);
		break;
	case 27: // Inspect, stack or sit on the chairs.
		if (look) {
			byte &seen = flags[kSeenChairs];
			vm.say(49, seen < 5 ? seen++ : vm._random.getRandomNumberRng(1, 4));
		} else if (flags[kChairAction] == 1) {
			vm.speak(1011000 + 10 * vm._random.getRandomNumber(3));
		} else {
			vm.say(50, flags[kChairAction] ? flags[kChairAction] - 1 : 0);
		}
		break;
	case 28: // Play ping-pong, move the boards or try to catch Hollister's car.
		if (look) {
			if (flags[kHospitalPhase] == kMedicated)
				vm.say(51, 5 + vm._random.getRandomBit());
			else if (flags[kGaveMint])
				vm.say(51, 2 + vm._random.getRandomNumber(2));
			else
				vm.say(51, vm._random.getRandomBit());
		} else {
			const byte action = flags[kPingPongAction];
			vm.say(52, action);
			// The Spanish release lacks the optional follow-up.
			if (action == 3 && vm._audio.findLine(vm.lineId(52, 4)) >= 0 && vm._random.getRandomBit())
				vm.say(52, 4);
		}
		break;
	case 31: // Inspect or try the nurses' room door.
		if (!look && flags[kHospitalPhase] == kMedicated)
			vm.say(32, 3 + (flags[kKnowsPill] && vm._random.getRandomBit()));
		else
			vm.say(look ? 33 : 32, vm._random.getRandomNumber(2));
		break;
	case 32: // Inspect or take a marker.
		if (look) {
			const uint roll = vm.hasTakenMarker() ? vm._random.getRandomNumber(49) : 0;
			vm.say(53, roll < 20 ? 0 : roll < 40 ? 1 : 2);
		} else if (!vm.hasTakenMarker()) {
			vm.walkTo(1445, 537, 1);
			vm.speak(1005000 + 10 * vm._random.getRandomNumber(2));
			vm.reachForItem(false);
			vm.take(kMarker, vm.lineId(54, 0));
			vm.reachForItem(true);
		} else if (flags[kHospitalPhase]) {
			vm.speak(1011010);
		} else {
			vm.say(54, 1);
		}
		break;
	default: // Inspect or operate a radiator.
		vm.radiatorAction(look);
	}
}

Verb Scene2080::defaultVerb(const RunawayEngine &, byte spot) const {
	if (spot == 3 || spot == 4 || (spot >= 16 && spot <= 18))
		return kTalk;
	return spot == 1 || spot == 2 || spot == 31 ? kGo : kLook;
}

Verb Scene2080::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (spot == 26)
		return verb == kTalk ? kLook : verb == kLook ? kUse : kTalk;
	if (verb == kLook && spot == 10)
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

bool Scene2080::takeCursor(const RunawayEngine &, byte spot) const {
	return spot == 5 || spot == 6 || spot == 7 || spot == 22 || spot == 32;
}

uint Scene2080::exitDirection(const RunawayEngine &, byte spot, bool, bool &turn) const {
	turn = spot == 2 || spot == 31;
	return spot == 1 ? 2 : spot == 2 ? 11 : spot == 31 ? 9 : 0;
}

void Scene2080::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	flags[kChairAction] = (flags[kChairAction] + 1) % 4;
	if (flags[kTriedBookman])
		flags[kBookmanAction] = (flags[kBookmanAction] + 1) % 3;
	flags[kPingPongAction] = flags[kHospitalPhase] == kMedicated ? 1 : 2 * flags[kGaveMint] + vm._random.getRandomBit();
}

ActionCaption Scene2080::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint action = verb;
	uint id = spot;
	if (spot == 2 && verb == kGo && flags[kHospitalPhase])
		action = 3;
	if (spot == 26 && (verb == kUse || verb == kTalk)) {
		id = 34;
		if (verb == kUse && !flags[kBookmanAction])
			action = 4;
	}
	if (spot == 27 && verb == kLook && flags[kSeenChairs])
		action = 3;
	if (spot == 27 && verb == kUse) {
		id = 33;
		action = 1 + flags[kChairAction];
	}
	if (spot == 28 && verb == kLook)
		action = flags[kGaveMint] && flags[kHospitalPhase] != kMedicated ? 4 : 3;
	if (spot == 28 && verb == kUse)
		id = flags[kPingPongAction] == 2 ? 39 : 35 + flags[kPingPongAction];
	if (spot == 32 && verb == kUse && vm.hasTakenMarker())
		id = 40;
	return ActionCaption(id, action);
}

ItemCaption Scene2080::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	const uint room = roomNumber(kRecreation);
	if (item == kPhotocopy && !custom.empty()) {
		// The template names the photocopy and takes the recipient as its argument.
		custom.replace('#', '@');
		return custom;
	}
	if (isRecreationRadiator(spot) && canDamageRadiator(item))
		custom = vm._strings.caption(3, room, vm._state.flags[kChuckState] ? 51 : 50, 30);
	else if (isRecreationRadiator(spot) && (item == kCandles || item == kBowl))
		custom = vm._strings.caption(3, room, 52, 30);
	else if ((spot == 19 || spot == 20) && item == kVacuum)
		custom = vm._strings.caption(3, room, 19, 31);
	else if (spot == 20 && item == kMachete && vm._state.flags[kCutElastics])
		custom = vm._strings.caption(3, room, 20, 30);
	else if (spot == 20 && item != kMachete)
		custom = vm._strings.caption(3, room, 20, 31);
	else if (item == kFlashlight && !isRecreationExit(spot) &&
			spot != 3 && (spot < 16 || spot > 18) && spot != 19)
		custom = vm._strings.caption(3, room, 53, 30);
	else if (custom.empty() && spot != 11)
		custom = vm._strings.caption(3, room, spot, 30);
	else if (spot == 11 && (item == kMachete || item == kForceps || item == kIronBar))
		custom = vm._strings.caption(3, room, 11, 30);
	return custom;
}

void Scene2080::startRoomSound(RunawayEngine &vm) const {
	if (vm._state.flags[kGaveMint] && vm._state.flags[kHospitalPhase] != kMedicated) {
		vm._audio.play(vm.soundBank(), 129, Audio::Mixer::kSFXSoundType, vm._ambience[0], 80, true);
	}
}

void Scene2080::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse) {
		if (chunk == 26) {
			if (frame == 59 || frame == 29)
				vm.playEffect(frame == 59 ? 77 : 78);
			if (frame == 47 || frame == 42 || frame == 37 || frame == 32 || frame == 2)
				vm.playFootstep();
		}
		return;
	}

	if (chunk == 26 && frame == 59) {
		// Approximate the muffled voice behind the closed washroom door.
		vm._audio.setSpeechVolume(128);
		vm.playEffect(78);
		return;
	}
	static const AnimationCue cues[] = {
		{11, 44, 125}, {11, 45, 126}, {11, 71, 127},
		{11, 139, 125}, {11, 140, 126}, {11, 163, 127},
		{12, 107, 0}, {12, 117, 116}, {12, 120, 117},
		{12, 143, 118}, {12, 187, 121}, {12, 194, 122},
		{12, 201, 123}, {12, 218, 124},
		{23, 9, 0}, {23, 15, 125}, {23, 23, 0},
		{20, 7, 112}, {20, 17, 113}, {20, 40, 114},
		{26, 6, 0}, {26, 25, 115}, {26, 30, 77},
		{26, 38, 0}, {26, 43, 0}, {26, 48, 0},
		{26, 53, 0}, {26, 58, 0}
	};
	if (vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame))
		return;
	if (chunk == 12 && frame == 171)
		vm.playEffect(119 + vm._random.getRandomBit());
}

void Scene2080::turnInRecreation(RunawayEngine &vm) {
	const bool reverse = vm._camera.y != 0;
	const int x = CLIP<int>(vm._state.position.x, 170, 1635);
	vm.walkInView(Common::Point(x, reverse ? 1360 : 652), 4);
	vm._state.position = Common::Point(1851 - vm._state.position.x, reverse ? 626 : 1290);
	vm._camera.y = reverse ? 0 : RunawayEngine::kHeight;
	vm._camera.x = CLIP<int>(vm._state.position.x - RunawayEngine::kWidth / 2, 0, vm._background.w - RunawayEngine::kWidth);
	vm._state.facing = 0;
	vm._walk.reset(vm._state.position);
}

void Scene2080::initRecreation(RunawayEngine &vm) {
	vm._palmerDelay = 35000 / RunawayEngine::kChapter2FrameTime;
	vm._palmerLookDelay = vm._niceDelay = vm._hollisterDelay = 40000 / RunawayEngine::kChapter2FrameTime;
	vm._palmerFrame = 0;
	if (vm._state.flags[kHospitalPhase] == kMedicated) {
		vm._palmerWindow = 48;
		advanceGuard(vm, true);
		return;
	}
	vm._palmerWindow = 7;
	vm._palmerTalking = vm._palmerReverse = false;
	vm._hollisterFrame = vm._state.flags[kGaveMint] ? 235 : 0;
	vm._hollisterWait = vm._steeringStep = 0;
	vm._hollisterReverse = vm._hollisterGesture = false;
	if (vm._state.flags[kBoardState] == 3 && vm._state.flags[kGaveMint]) {
		vm._npcFrame = 235;
	} else if (nearSuitcase(vm._state.position)) {
		vm._npcFrame = 54;
		vm._audio.play(vm.soundBank(), 128, Audio::Mixer::kSFXSoundType, vm._ambience[1], 120, true);
	}
}

void Scene2080::waitForPalmer(RunawayEngine &vm) {
	vm._palmerTalking = true;
	while (vm.running() && vm._palmerFrame != 25 && !vm.poll(false))
		vm.tick();
	vm._palmerFrame = 25;
	vm._palmerWindow = 48;
}

void Scene2080::advanceGuard(RunawayEngine &vm, bool init) {
	// Ernie has three resting poses at the window. Several transitions
	// between them reuse the same frames in opposite directions.
	static const struct {
		byte first, last, next;
	} actions[] = {
		{0, 0, 0}, {0, 0, 0}, {91, 91, 0}, {88, 88, 0},
		{4, 19, 8}, {25, 65, 1}, {67, 84, 1}, {1, 4, 4}, {20, 24, 1},
		{96, 92, 2}, {85, 87, 3}, {91, 88, 3}, {88, 91, 2}, {92, 96, 1}, {87, 85, 1}
	};
	if (init) {
		vm._guardAction = vm._random.getRandomNumberRng(1, ARRAYSIZE(actions) - 1);
	} else if (vm._guardAction == 1) {
		static const byte choices[] = {7, 7, 7, 7, 7, 7, 7, 5, 5, 6, 6, 9, 9, 10, 10};
		const uint roll = vm._random.getRandomNumber(99);
		if (roll >= ARRAYSIZE(choices))
			return;
		vm._guardAction = choices[roll];
	} else if (vm._guardAction == 2 || vm._guardAction == 3) {
		const uint roll = vm._random.getRandomNumber(99);
		if (roll >= 5)
			return;
		if (vm._guardAction == 2)
			vm._guardAction = roll < 3 ? 13 : 11;
		else
			vm._guardAction = roll < 3 ? 14 : 12;
	} else if (vm._palmerFrame != actions[vm._guardAction].last) {
		vm._palmerFrame += vm._palmerFrame < actions[vm._guardAction].last ? 1 : -1;
		return;
	} else if (vm._guardAction != 4 || vm._random.getRandomNumber(4)) {
		vm._guardAction = actions[vm._guardAction].next;
	}
	vm._palmerFrame = actions[vm._guardAction].first;
}

void Scene2080::advancePalmer(RunawayEngine &vm) {
	// The glass and Palmer's arm move together on two separate tracks.
	if (vm._palmerFrame == 25)
		return;
	if (vm._palmerDelay)
		--vm._palmerDelay;
	if (vm._palmerLookDelay)
		--vm._palmerLookDelay;
	switch (vm._palmerFrame) {
	case 0:
		vm._palmerReverse = false;
		if (vm._palmerTalking || !vm._palmerDelay) {
			if (vm._palmerWindow == 7)
				vm._palmerFrame = 1;
			else
				vm._palmerFrame = vm._palmerTalking ? 131 : 133;
			vm._palmerDelay = vm._random.getRandomNumberRng(21, 49) * 1000 / RunawayEngine::kChapter2FrameTime;
		} else if (!vm._palmerLookDelay) {
			vm._palmerLookDelay = vm._random.getRandomNumberRng(21, 59) * 1000 / RunawayEngine::kChapter2FrameTime;
			vm._palmerReverse = vm._random.getRandomBit();
			vm._palmerFrame = vm._palmerReverse ? 119 : 107;
			vm._palmerWait = 2000 / RunawayEngine::kChapter2FrameTime;
		} else {
			const uint roll = vm._random.getRandomNumber(4);
			vm._palmerFrame = roll < 3 ? 68 : roll == 3 ? 89 : 121;
		}
		break;
	case 24:
		vm._palmerWindow = 48;
		vm._palmerFrame = vm._palmerTalking ? 25 : 130;
		break;
	case 66:
		vm._palmerWindow = 7;
		vm._palmerFrame = 0;
		break;
	case 87:
	case 105:
	case 132:
		vm._palmerFrame = 0;
		break;
	case 111:
	case 115:
		if (vm._palmerWait && !vm._palmerTalking) {
			--vm._palmerWait;
		} else if (vm._palmerFrame == 111) {
			vm._palmerReverse = vm._palmerReverse || vm._palmerTalking;
			vm._palmerFrame = vm._palmerReverse ? 110 : 112;
		} else {
			vm._palmerReverse = vm._palmerReverse && !vm._palmerTalking;
			vm._palmerFrame = vm._palmerReverse ? 114 : 116;
		}
		break;
	case 107:
	case 121:
		vm._palmerFrame = vm._palmerReverse ? 0 : vm._palmerFrame + 1;
		break;
	case 119:
		vm._palmerFrame = vm._palmerReverse ? 118 : 0;
		break;
	case 127:
		if (vm._palmerTalking || !vm._random.getRandomNumber(24))
			vm._palmerReverse = true;
		if (vm._palmerReverse)
			--vm._palmerFrame;
		break;
	case 130:
	case 131:
		if (vm._palmerTalking)
			vm._palmerFrame = vm._palmerFrame == 131 ? 130 : 24;
		else
			++vm._palmerFrame;
		break;
	case 133:
		vm._palmerFrame = 46;
		break;
	default:
		vm._palmerFrame += vm._palmerReverse ? -1 : 1;
	}
	if ((vm._palmerFrame >= 7 && vm._palmerFrame <= 18) || (vm._palmerFrame >= 48 && vm._palmerFrame <= 58))
		vm._palmerWindow = vm._palmerFrame;
	if (vm._palmerFrame == 8 || vm._palmerFrame == 49)
		vm.playEffect(vm._palmerFrame == 8 ? 110 : 111);
}

byte Scene2080::recreationSpot(const RunawayEngine &vm, byte spot) {
	const bool empty = vm._state.flags[kHospitalPhase] == kMedicated;
	const bool driving = vm._npcFrame >= 235;
	// The patients overlap the chairs and the ping-pong table. Expose
	// the furniture underneath as each patient moves away.
	switch (spot) {
	case 3: // Miss Palmer or Ernie.
		return empty ? 4 : 3;
	case 7: // Paper clips on the first side.
	case 22: // Paper clips on the other side.
		return vm.hasItem(kClips) ? 0 : spot;
	case 16: // Mr Nice by the chairs.
		return empty || driving ? 0 : 16;
	case 17: // Mr Nice in the car.
		return !empty && driving ? 17 : 0;
	case 18: // Hollister at the table.
	case 20: // Unguarded suitcase.
		return empty ? 0 : spot;
	case 33: // Mr Nice or the chairs behind him.
		return empty || driving ? 27 : 16;
	case 34: // Mr Nice or the ping-pong table.
		return !empty && driving ? 17 : 28;
	case 36: // Hollister or the table behind him.
		return empty ? 28 : 18;
	case 19: // Guarded suitcase.
	case 21: // Whiteboard on the floor.
	case 35: // Suitcase or whiteboard at Mr Nice's feet.
		break;
	default: return spot;
	}

	// Hotspot 35 is shared by the suitcase and the board on the floor.
	if (empty || driving)
		return 0;
	const bool board = (vm._npcFrame >= 49 && vm._npcFrame <= 57) || (vm._npcFrame >= 144 && vm._npcFrame <= 152);
	const bool suitcase = vm._npcFrame < 41 || (vm._npcFrame >= 70 && vm._npcFrame < 136) || vm._npcFrame >= 162;
	if (board && spot != 19)
		return 21;
	if (suitcase && spot != 21)
		return 19;
	return 0;
}

void Scene2080::advanceNice(RunawayEngine &vm) {
	if (vm._npcFrame >= 235) {
		// In the imaginary car, he glances in either direction and blinks.
		if (vm._npcReverse) {
			if (vm._npcFrame == 236 || vm._npcFrame == 247) {
				vm._npcReverse = false;
				vm._npcFrame = 235;
			} else {
				--vm._npcFrame;
			}
			return;
		}
		switch (vm._npcFrame) {
		case 235:
		case 242:
		case 253:
			if (!vm._random.getRandomNumber(99)) {
				if (vm._npcFrame == 235) {
					vm._npcFrame = vm._random.getRandomBit() ? 236 : 247;
				} else {
					vm._npcReverse = true;
					--vm._npcFrame;
				}
			} else if (!vm._random.getRandomNumber(24)) {
				vm._npcFrame = vm._npcFrame == 235 ? 246 : vm._npcFrame + 1;
			}
			break;
		case 246: vm._npcFrame = 235; break;
		case 243:
		case 254: --vm._npcFrame; break;
		default: ++vm._npcFrame;
		}
		return;
	}

	// Each standing pose has its own sequence for dropping and retrieving the board.
	const bool second = vm._npcFrame >= 99;
	const uint first = second ? 136 : 41;
	const uint hold = second ? 149 : 54;
	const uint rise = second ? 153 : 61;
	const bool guarding = vm._npcFrame >= first && vm._npcFrame <= hold + 3;
	if (nearSuitcase(vm._state.position)) {
		if (!guarding) {
			vm._npcReverse = false;
			vm._npcFrame = first;
			if (vm._state.flags[kNiceApproaches] < 2)
				++vm._state.flags[kNiceApproaches];
		} else {
			vm._npcFrame = vm._npcFrame == hold + 3 ? hold : vm._npcFrame + 1;
		}
	} else if (guarding) {
		vm._npcFrame = rise;
	} else if (vm._npcFrame >= 83 && vm._npcFrame <= 98) {
		if (vm._npcFrame == 83 && vm._npcReverse) {
			vm._npcReverse = false;
			vm._npcFrame = 1;
		} else if (vm._npcFrame == 98 && !vm._npcReverse) {
			vm._npcFrame = 101;
		} else {
			vm._npcFrame += vm._npcReverse ? -1 : 1;
		}
	} else {
		if (vm._niceDelay)
			--vm._niceDelay;
		switch (vm._npcFrame) {
		case 0:
		case 99:
			if (!vm._niceDelay) {
				vm._npcReverse = second;
				vm._npcFrame = second ? 98 : 83;
				vm._niceDelay = vm._random.getRandomNumberRng(21, 59) * 1000 / RunawayEngine::kChapter2FrameTime;
			} else if (!vm._random.getRandomNumber(199)) {
				vm._npcFrame = second ? 101 : 1;
			} else if (!vm._random.getRandomNumber(24)) {
				vm._npcFrame = second ? 135 : 36;
			}
			break;
		case 10:
		case 110:
			if (!vm._random.getRandomNumber(19))
				vm._npcFrame += 3;
			else if (!vm._random.getRandomNumber(24))
				++vm._npcFrame;
			break;
		case 11:
		case 111: --vm._npcFrame; break;
		case 29:
		case 129:
			if (!vm._random.getRandomNumber(6))
				++vm._npcFrame;
			break;
		case 34:
		case 36:
		case 78: vm._npcFrame = 0; break;
		case 134:
		case 135:
		case 170: vm._npcFrame = 99; break;
		default: ++vm._npcFrame;
		}
	}

	if (vm._npcFrame == 52 || vm._npcFrame == 147)
		vm._audio.play(vm.soundBank(), 128, Audio::Mixer::kSFXSoundType, vm._ambience[1], 120, true);
	else if (vm._npcFrame == 62 || vm._npcFrame == 156)
		vm._ambience[1].stop();
	vm.animationSound(11, vm._npcFrame, false);
}

void Scene2080::advanceHollister(RunawayEngine &vm) {
	uint &frame = vm._hollisterFrame;
	if (!vm._state.flags[kGaveMint]) {
		if (vm._hollisterDelay)
			--vm._hollisterDelay;
		switch (frame) {
		case 0: {
			if (!vm._hollisterDelay) {
				frame = 164;
				vm._hollisterWait = 5;
				vm._hollisterGesture = true;
				vm._hollisterDelay = vm._random.getRandomNumberRng(31, 49) * 1000 / RunawayEngine::kChapter2FrameTime;
				break;
			}
			const uint roll = vm._random.getRandomNumber(74);
			if (roll < 70) {
				frame = roll < 35 ? 59 : roll < 60 ? 51 : 1;
			} else if (vm._hollisterGesture) {
				frame = 82;
				vm._hollisterGesture = false;
			}
			break;
		}
		case 49:
		case 58:
		case 81:
		case 162:
		case 229: frame = 0; break;
		case 180:
		case 181:
			if (vm._hollisterWait) {
				--vm._hollisterWait;
				frame = frame == 180 ? 181 : 180;
			} else {
				frame = 182;
			}
			break;
		default: ++frame;
		}
		vm.animationSound(12, frame, false);
		return;
	}

	// Once driving, Hollister follows a fixed sequence of left and right turns.
	static const byte turns[] = {1, 0, 1, 1, 0, 1, 0, 0, 1, 0};
	if (vm._hollisterReverse) {
		if (frame == 244 || frame == 250 || frame == 256 || frame == 276) {
			vm._steeringStep = (vm._steeringStep + 1) % ARRAYSIZE(turns);
			vm._hollisterReverse = false;
			frame = 235;
		} else {
			--frame;
		}
		return;
	}
	switch (frame) {
	case 235:
		if (vm._random.getRandomBit()) {
			frame = 236;
		} else {
			const bool left = turns[vm._steeringStep];
			const bool longTurn = !vm._hollisterGesture && vm._random.getRandomNumber(4) < 2;
			frame = longTurn ? (left ? 256 : 276) : (left ? 244 : 250);
			vm._hollisterGesture = longTurn || left;
		}
		break;
	case 242: frame = 235; break;
	case 248:
	case 254:
		if (!vm._random.getRandomNumber(4)) {
			vm._hollisterReverse = true;
			--frame;
		}
		break;
	case 264:
	case 284:
		if (!vm._random.getRandomNumber(2)) {
			vm._hollisterReverse = true;
			--frame;
		} else {
			++frame;
		}
		break;
	case 271:
	case 291: frame -= 7; break;
	default: ++frame;
	}
}

void Scene2080::approachNice(RunawayEngine &vm) {
	if (vm._state.position.x < 866)
		vm.walkTo(797, 1187, 1);
	else
		vm.walkTo(1029, 1203, 7);
}

void Scene2080::guardSuitcase(RunawayEngine &vm, bool machete) {
	const uint row = machete ? 25 : 24;
	if (!machete && vm._state.flags[kNiceApproaches]) {
		vm.walkInView(vm._state.position, runawayFacingTo(vm._state.position, Common::Point(900, 1160)));
		if (vm._random.getRandomNumber(11) < 5)
			vm.speak(1010000 + 10 * vm._random.getRandomBit());
		else
			vm.say(24, 2 + vm._random.getRandomBit());
		return;
	}
	vm.walkInView(vm._state.position, machete ? runawayFacingTo(vm._state.position, Common::Point(900, 1160)) : 4);
	vm.say(row, 0);
	approachNice(vm);
	if (machete)
		vm.walkInView(vm._state.position, 4);
	vm.say(row, 1);
	if (vm._state.position.x == 797)
		vm.walkTo(605, 1200, machete ? 4 : 0xff);
	else
		vm.walkTo(1140, 1280, machete ? 4 : 0xff);
	if (machete)
		vm.say(row, 2);
}

void Scene2080::moveNice(RunawayEngine &vm) {
	if (!vm._state.flags[kGaveMint] || vm._state.flags[kBoardState] != 3)
		return;
	if (nearSuitcase(vm._state.position))
		vm.walkTo(870, 1260, 3);
	vm.walkTo(1661, 1239, 7);
	vm.say(22, 3);
	vm.playMovie("DATAVB01.000");
	vm._npcFrame = 235;
	vm._npcReverse = false;
	vm._ambience[1].stop();
	if (!vm.loadWalkMap(kScene2080))
		vm.fail("Cannot load the second recreation room map");
}

void Scene2080::bookmanAction(RunawayEngine &vm, Verb verb) {
	byte *flags = vm._state.flags;
	if (verb == kLook) {
		if (flags[kSeenBookman] < 3) {
			vm.say(46, flags[kSeenBookman]++);
		} else {
			const uint roll = vm._random.getRandomNumber(49);
			vm.say(46, roll < 20 ? 0 : roll < 38 ? 2 : 1);
		}
	} else if (verb == kUse) {
		if (flags[kBookmanAction])
			vm.say(39, vm._random.getRandomNumber(2));
		else
			vm.say(47, 0);
		flags[kTriedBookman] = 1;
	} else if (flags[kTalkedToBookman] < 2) {
		vm.say(48, flags[kTalkedToBookman]++);
	} else {
		// On the third attempt Brian turns away and answers for Mr. Bookman.
		const uint roll = flags[kTalkedToBookman] == 2 ? 40 : vm._random.getRandomNumber(49);
		flags[kTalkedToBookman] = 3;
		if (roll < 40) {
			vm.say(46, roll < 20 ? 0 : 1);
			return;
		}
		vm.say(48, 2);
		vm.walkInView(vm._state.position, 0);
		vm.playPlayerFrames(38, 42);
		vm._playerFrame = 42;
		vm.say(48, 3);
		vm.playPlayerFrames(42, 38);
		vm.walkInView(vm._state.position, 4);
		vm.say(48, 4);
	}
}

void Scene2080::visitWashroom(RunawayEngine &vm) {
	byte &state = vm._state.flags[kRecreationState];
	const bool medicated = vm._state.flags[kHospitalPhase] == kMedicated;
	const bool first = state == kSeenRecreation;
	const bool repeat = state == kDeclinedWashroom;
	const uint roll = repeat && !medicated ? vm._random.getRandomNumber(99) : 0;
	if (!medicated && (first || (repeat && roll < 40))) {
		vm.walkTo(680, 480, 1);
		// Frames 6-23 are Brian's mouth shapes as he addresses Palmer.
		vm.animate(26, 0, 5, 25);
		vm.animate(26, 6, 6, 25, vm.lineId(34, 0));
		vm.animate(26, 24, 58, 25);
		const uint remark = first && !vm._state.flags[kCasinoUnlocked] ? 1 : vm._random.getRandomNumberRng(2, 5);
		vm.animate(26, 59, 59, 25, vm.lineId(34, remark));
		vm.animate(26, 59, 24, 25);
		vm.animate(26, 6, 0, 25);
		vm.walkTo(737, 505, 4);
		if (first)
			state = kVisitedWashroom;
		return;
	}

	vm.walkInView(vm._state.position, runawayFacingTo(vm._state.position, Common::Point(695, 470)));
	const bool later = medicated ? !vm._random.getRandomBit() : repeat && roll < 70;
	if (later) {
		vm.say(34, 8);
	} else {
		vm.say(34, 6);
		if (roll < 85)
			vm.say(34, 7);
	}
	if (!medicated)
		state = kDeclinedWashroom;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
