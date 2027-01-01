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
#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene5040 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 2; }
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;

private:
	static void requestGrog(RunawayEngine &vm);
	static void checkPirateTests(RunawayEngine &vm);
	static void pirateCrossing(RunawayEngine &vm, const Topic &topic);
	static void advanceOfficeCabinet(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DUNGEON DOOR", {}, {216, 334}, 301, 302, 0, 0, 1, 4, "GO TO THE DUNGEON"},
	{"PASSAGEWAY", {1220, 600}, {1300, 440}, 303, 304, -1, 1, 4, 4, "RETURN TO THE PASSAGEWAY"},
	{"NOTICE BOARD", {742, 418}, {754, 394}, 305, 306, 1, 0, 1, 2, "TEAR OFF AN ADVERTISEMENT"},
	{"RAT", {}, {406, 385}, 307, 308, 0, 0, 1, 2, "TAKE #"},
	{"KEYS", {}, {526, 359}, 309, 310, 0, 0, 1, 2, "TAKE #"},
	{"SIGN", {}, {484, 366}, 311, 312, 0, 0, 1, 2, "TAKE #"},
	{"CABINET", {172, 345}, {103, 330}, 313, 314, 0, 0, 1, 2, "RUMMAGE THROUGH THE CABINET"},
	{"SIGN", {200, 358}, {55, 330}, 315, 316, 0, 0, 1, 2, "USE #"},
	{"HUSKY HOUND", {540, 393}, {484, 366}, 317, 318, 0, 1, 1, 3, nullptr},
	{"BARREL", {}, {344, 160}, 319, 320, 0, 0, 1, 2, "USE #"}
};

const ItemAction kItems[] = {
	{kNail, 1, 332, "OPEN DUNGEON DOOR WITH THE NAIL"}, // Pick the dungeon lock with the nail.
	{kSoap, 7, 328, "PUT THE BAR OF SOAP IN ITS PLACE"}, // Put the soap back in the cabinet.
	{kGrog, 9, 324, "ASK @ FOR GROG"}, // Ask Husky Hound for grog or offer him some.
	{kSeeds, 9, 331, "GIVE # TO @"}, // Give Husky Hound the sunflower seeds.
	{kCertificate, 9, 322, "GIVE # TO @"}, // Give Husky Hound the pirate certificate.
	{kIdol, 9, 321, "GIVE # TO @"}, // Give Husky Hound the golden idol.
	{kDemonDog, 9, 323, "SHOW @ WHAT WE'VE DONE WITH #"}, // Show Husky Hound the demon dog.
	{kDragonTongue, 9, 330, "GIVE # TO @"}, // Give Husky Hound the dragon's tongue.
	{kVoucher, 9, 330, "GIVE # TO @"}, // Give Husky Hound the treasure voucher.
	{kFunnel, 9, 325, "GIVE # TO @"}, // Give Husky Hound the funnel.
	{kSoap, 9, 329, "GIVE # TO @"}, // Give Husky Hound the soap.
	{kNail, 9, 327, "PRICK @"}, // Prick Husky Hound with the nail.
	{0, 9, 327, "THROW # AT @"} // Throw another item at Husky Hound.
};

const Topic kTopics[] = {
	{0, 0, 10, 10, 10, true, false},
	{0, 1, 10, 13, 10, true, false},
	{0, 2, 10, 14, 10, true, false},
	{0, 3, 10, 15, 10, true, false},
	{10, 0, 20, 20, 20, true, true},
	{10, 1, 20, 21, 20, false, true},
	{10, 2, 10, 22, 22, false, true},
	{10, 3, 30, 26, 26, false, true},
	{10, 4, 40, 28, 28, false, true},
	{10, 5, 21, 35, 35, true, true},
	{10, 6, 22, 36, 36, false, true},
	{10, 9, 255, 37, 37, true, false},
	{20, 0, 20, 45, 45, true, true},
	{20, 1, 20, 46, 46, true, true},
	{20, 2, 20, 49, 22, true, true},
	{20, 3, 30, 50, 50, false, true},
	{20, 4, 10, 52, 255, true, false},
	{21, 0, 21, 55, 55, true, true},
	{21, 1, 21, 56, 56, true, true},
	{21, 2, 21, 57, 57, true, true},
	{21, 3, 21, 58, 58, true, true},
	{21, 4, 21, 59, 59, true, true},
	{21, 5, 10, 60, 60, true, false},
	{22, 0, 22, 65, 65, true, false},
	{22, 1, 22, 67, 67, true, false},
	{22, 2, 22, 68, 68, true, false},
	{22, 3, 22, 69, 69, true, false},
	{22, 4, 22, 70, 70, true, false},
	{22, 5, 10, 71, 255, true, false},
	{30, 0, 30, 75, 75, true, true},
	{30, 1, 40, 76, 28, true, true},
	{30, 2, 41, 77, 77, true, true},
	{30, 3, 20, 78, 255, false, false},
	{30, 4, 10, 79, 255, false, false},
	{40, 0, 10, 100, 104, true, false},
	{40, 1, 10, 101, 104, true, false},
	{40, 2, 50, 105, 105, true, false},
	{40, 3, 10, 102, 104, true, false},
	{40, 4, 10, 103, 104, true, false},
	{40, 5, 10, 104, 104, true, false},
	{41, 0, 41, 85, 85, true, true},
	{41, 1, 41, 86, 86, true, true},
	{41, 2, 10, 87, 87, true, false},
	{50, 0, 10, 110, 114, true, false},
	{50, 1, 10, 111, 114, true, false},
	{50, 2, 10, 112, 114, true, false},
	{50, 3, 10, 113, 114, true, false},
	{50, 4, 60, 115, 115, true, false},
	{50, 5, 10, 114, 114, true, false},
	{60, 0, 10, 120, 124, true, false},
	{60, 1, 10, 121, 124, true, false},
	{60, 2, 10, 122, 124, true, false},
	{60, 3, 70, 125, 125, true, false},
	{60, 4, 10, 123, 124, true, false},
	{60, 5, 10, 124, 124, true, false},
	{70, 0, 80, 130, 135, true, false},
	{70, 1, 80, 131, 135, true, false},
	{70, 2, 80, 132, 135, true, false},
	{70, 3, 80, 133, 135, true, false},
	{70, 4, 80, 134, 135, true, false},
	{70, 5, 80, 135, 135, true, false},
	{80, 0, 10, 140, 143, true, false},
	{80, 1, 10, 141, 143, true, false},
	{80, 2, 10, 142, 143, true, false},
	{80, 3, 10, 143, 143, true, false}
};

void searchCabinet(RunawayEngine &vm) {
	if (!vm.flag(kSawCabinet)) {
		vm.say(15);
		vm.delay(500);
		vm.setFlag(kSawCabinet);
	}
	const bool searched = vm.flag(kSearchedCabinet);
	const bool soap = vm.flag(kNeedSoap) && !vm.has(kSoap) && !vm.flag(kSoapyWater);
	if (searched && !soap && vm.randomVariant(10) < 7) {
		vm.say(14, 9);
		return;
	}

	vm.say(14, !searched ? 0 : soap ? 11 : 10);
	vm.approach(172, 345, 5);
	vm.animate(8, 0, 25);
	vm.effect(160);
	if (!searched) {
		for (uint i = 1; i <= 4; ++i)
			vm.say(14, i);
		if (soap)
			vm.say(14, 5);
	} else if (soap) {
		vm.say(14, 12);
	} else {
		const uint pick = vm.randomVariant(10);
		vm.say(14, pick < 4 ? 1 : pick < 7 ? 2 : 7);
	}
	if (soap)
		vm.receive(kSoap, 14, 6);
	if (!searched) {
		vm.effect(161);
		vm.say(14, 7);
	}
	vm.animate(8, 48, 74);
	if (!soap)
		vm.sayGlobal(13);
	else if (!searched)
		vm.say(14, 8);
	vm.setFlag(kSearchedCabinet);
}

void signCertificate(RunawayEngine &vm) {
	if (!vm.flag(kPassedTests)) {
		vm.say(22, vm.randomVariant(2));
	} else if (vm.flag(kSignedCertificate)) {
		vm.say(22, 30 + vm.randomVariant(2));
	} else {
		vm.approach(540, 393, 7);
		vm.say(22, 10);
		vm.queueTake(kCertificate);
		vm.animate(11, 53, 80);
		vm.animate(4, 215, 220);
		vm.reply(22, 11);
		vm.animate(4, 231, 254);
		vm.reply(22, 12);
		vm.say(22, 13);
		vm.animate(4, 255, 290, true);
		vm.reply(22, 14);
		vm.say(22, 15);
		vm.delay(1500);
		vm.say(22, 20);
		vm.animate(4, 255, 290, true);
		vm.reply(22, 21);
		vm.delay(1500);
		vm.say(22, 22);
		vm.delay(800);
		vm.say(22, 23);
		vm.reply(22, 24);
		vm.animate(4, 291, 378);
		vm.reply(22, 25);
		vm.reach(5, 4);
		vm.changeFlag(kSignedCertificate);
		vm.receive(kCertificate, 22, 26);
	}
}

} // End of anonymous namespace

// The boat carries two pirates out and one back. The slower passenger
// determines the duration of a crossing. Times are in tenths of a day.
static const byte kTravelTimes[] = {10, 50, 5, 25};
static const byte kPairs[][2] = {{3, 2}, {2, 0}, {1, 3}, {3, 0}, {2, 1}, {0, 1}};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kMask}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kAnimation}
};

static const Scene5040 kOfficeScene;

const Room kScene5040 = {
	kOffice, 1236, 600, 15, {0, 0, 212, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kOfficeScene
};

void Scene5040::init(RunawayEngine &vm, bool) const {
	vm._offerGrog = vm.randomVariant(2);
}

void Scene5040::enter(RunawayEngine &vm, uint entry) const {
	vm._facing = 7;
	if (!vm.flag(kMetHound)) {
		vm._npcFrame = 66;
		vm._npcTalking = true;
		vm._position = Common::Point(689, 426);
		vm.say(80, 1);
		vm.reply(90, 1);
		vm.approach(540, 393, 7);
		for (uint i = 2; i <= 4; ++i) {
			vm.say(80, i);
			vm.reply(90, i);
		}
		vm.setFlag(kMetHound);
		vm.converse();
	} else {
		// On entry the original estimates the line every 38 ticks, but
		// spreads the reading pose across the whole tune.
		const uint frame = vm._audio.hummingPosition() / 80;
		vm._npcHold = MIN(3U, frame / 38);
		vm._npcFrame = vm._npcHold == 3 ? 0 : frame / 3;
		vm._position = Common::Point(741, 418);
		vm.approach(575, 415, 7);
	}
}

void Scene5040::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 1000 >= elapsed)
		return;
	if (!vm.randomVariant(5))
		vm._pirateActions.notice = vm.randomVariant(4);
}

void Scene5040::advance(RunawayEngine &vm) const {
	advanceOfficeCabinet(vm);
	if (vm._animation == 11 && vm._animationFrame >= 53 && vm._animationFrame < 143)
		vm._npcTalking = true;
	if (vm._npcTalking) {
		vm._audio.fadeHumming(100);
		if (vm._npcFrame < 41)
			vm._npcFrame = 41;
		else if (vm._npcFrame < 66)
			++vm._npcFrame;
		vm._npcHold = 0;
		vm._npcDirection = 1;
	} else if (vm._npcFrame >= 41) {
		vm._npcFrame = vm._npcFrame == 41 ? 0 : vm._npcFrame - 1;
	} else {
		// He reads three lines before turning the page.
		if (!vm._npcHold && !vm._audio.humming())
			vm.playHoundTune();
		if (vm._npcHold == 3) {
			if (vm._npcFrame == 7)
				vm._npcDirection = -1;
			vm._npcFrame += vm._npcDirection;
			if (!vm._npcFrame) {
				vm._npcHold = 0;
				vm._npcDirection = 1;
			}
		} else if (++vm._npcFrame == 40) {
			vm._npcFrame = 0;
			++vm._npcHold;
		}
	}
}

void Scene5040::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (light)
		memset(params.light, 70, 3);
}

void Scene5040::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const byte mouth = vm._npcSpeaking && vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	uint hound = vm._npcFrame == 66 ? 66 + mouth : vm._npcFrame;
	uint prop = 0;
	if (anim == 4) {
		hound = frame;
		if (frame < 92)
			prop = 1;
		else if (frame >= 181 && frame < 198)
			prop = 2;
		else if (frame >= 215 && frame <= 220)
			prop = 4;
		else if (frame == 378)
			prop = 3;
		if (frame == 220)
			hound += mouth;
		else if (frame == 254 && vm._npcSpeaking)
			hound = 403 + mouth;
		else if (frame == 378 || frame == 402)
			hound = 66 + mouth;
	} else if (anim == 11) {
		if (frame >= 14 && frame <= 24)
			prop = 1;
		else if (frame >= 76 && frame <= 80)
			prop = 4;
		else if (frame >= 96 && frame <= 104)
			prop = 2;
		else if (frame >= 116 && frame <= 121)
			hound = MIN<uint>(384, 380 + frame - 116) + mouth;
	}
	if (anim == RunawayEngine::kReachAnimation && vm.flag(kPassedTests) && !vm.flag(kSignedCertificate))
		prop = 3;
	vm.drawGraphic(4, hound);
	vm.drawGraphic(13, prop);
	// Brian continues to hold up the dog while Hound shields his eyes.
	if ((anim == 11 && frame == 121) || (anim == 4 && frame >= 394))
		vm.drawGraphic(11, 122 + ((vm._system->getMillis() - vm._animationTick) / 60) % 21);
	else if (anim == 4 && frame >= 77 && frame <= 172)
		vm.drawGraphic(11, 24);
	else if (anim == 8 && !vm._animation && frame == 25)
		vm.drawGraphic(8, vm._overlayFrame);
	else if (anim == 4 || (anim == 11 && !vm._animation))
		vm.drawBrian();
	else
		vm.drawActor();
	if (vm._position.y < 366 && anim != 8)
		vm.drawGraphic(10);
	vm.drawGraphic(6, anim == 8 ? 1 : 0);
	if (anim == 4 && frame >= 270 && frame <= 290)
		dimRunawayViewport(vm._screen, 290 - frame, 20);
	else if (anim == 4 && frame >= 291 && frame < 311)
		dimRunawayViewport(vm._screen, frame - 291, 20);
}

uint Scene5040::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 4)
		return 80;
	return kAnimationFrameTime;
}

void Scene5040::animationCues(RunawayEngine &vm, uint first, uint last) const {
	// Hound keeps signing as each shot fades to black. Brian's interjections
	// play in the dark until the next shot starts.
	if (vm._animation == 4) {
		if (!vm._roomFadeIn && (first == 255 || first == 291))
			vm.startRoomFade(500, true);
		if (first <= 271 && last >= 271)
			vm.startRoomFade(1500, false);
	}

	static const AnimationCue cues[] = {
		{4, 100, 93, 1}, {4, 122, 94, 1}, {4, 125, 95, 1},
		{4, 142, 94, 1}, {4, 321, 91, 1}, {4, 342, 90, 1},
		{4, 363, 92, 1}, {8, 5, 161, 1}, {8, 61, 162, 1},
		{8, 69, 92, 1}, {11, 14, 96, 1}, {11, 95, 92, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

bool Scene5040::turnToSpeak(RunawayEngine &vm) const {
	vm._npcTalking = true;
	return vm._npcFrame == 66;
}

int Scene5040::actorHeight(const RunawayEngine &, Common::Point p) const {
	if (p.y < 393)
		return 309 + (MAX<int>(339, p.y) - 339) * 72 / 54;
	return 381 + (MIN<int>(409, p.y) - 393) * 45 / 16;
}

Common::U32String Scene5040::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 7 && vm.flag(kSawCabinet)) {
		return vm._strings.translate("USELESS JUNK CABINET");
	}
	return RunawayScene::hotspotName(vm, id);
}

Combination Scene5040::itemAction(const RunawayEngine &vm, byte id) const {
	const Combination result = RunawayScene::itemAction(vm, id);
	if (result.action != 1 || result.caption)
		return result;

	if (id == 7 && vm.flag(kSawCabinet) && (vm._selected == kLetterOpener || vm._selected == kPaperweight)) {
		return {vm.restoredAction(326), nullptr};
	}
	return result;
}

const char *Scene5040::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 3 && use && vm._pirateActions.notice)
		return vm._pirateActions.notice == 1 ? "CORRECT SPELLING AND GRAMMAR MISTAKES ON ADVERTISEMENTS" : "WRITE AN ADVERTISEMENT";
	return nullptr;
}

const char *Scene5040::itemCaption(const RunawayEngine &vm, byte id) const {
	if (vm._selected == kGrog && id == 9 && vm.flag(kFullGrog))
		return vm._offerGrog ? "INVITE @ TO SOME GROG" : "GIVE # TO @";
	return nullptr;
}

bool Scene5040::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the dungeon door.
	case 307: // Look at the rat.
	case 309: // Look at the keys.
	case 319: // Look at the barrel.
	case 320: // Use the barrel.
	case 326: // Use the letter opener or paperweight on the cabinet.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 302: // Go to the dungeon.
		vm.say(2, vm.randomVariant(4));
		break;
	case 303: // Look down the passageway.
		vm.say(3, vm.randomVariant(2));
		break;
	case 304: // Return to the passageway.
		vm.goTo(5035);
		break;
	case 305: // Read the notice board.
		vm.say(5, vm.flag(kSawNotice) ? 1 + vm.randomVariant(10) : 0);
		vm.setFlag(kSawNotice);
		break;
	case 306: // Tear off, correct or write an advertisement.
		vm.say(6, vm.pirateActions().notice);
		break;
	case 308: // Take the rat.
	case 310: // Take the keys.
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 311: // Read the grog notice.
		if (!vm.flag(kAskedGrogRules) && vm.flag(kAskedGrog) < 2) {
			vm.say(11);
			if (vm.randomVariant(2)) {
				vm.delay(500);
				vm.say(11, 1);
			}
		} else if (vm.flag(kReadNotice) && vm.randomVariant(10) < 7) {
			vm.say(11, vm.randomVariant(7) < 3 ? 0 : 2);
			vm.delay(500);
			vm.say(11, 3);
		} else {
			vm.say(11, 2 * vm.randomVariant(2));
		}
		vm.setFlag(kReadNotice);
		break;
	case 312: { // Take the grog notice.
		const uint pick = vm.flag(kTriedSign) ? vm.randomVariant(4) : 1;
		if (pick < 2)
			vm.say(12, pick);
		else
			vm.sayGlobal(20, pick);
		vm.setFlag(kTriedSign);
		break;
	}
	case 313: // Look at the junk cabinet.
		vm.say(13, vm.flag(kSawCabinet) ? 1 + vm.randomVariant(2) : 0);
		if (!vm.flag(kSawCabinet)) {
			vm.approach(200, 358, 7);
			vm.say(15);
			vm.setFlag(kSawCabinet);
		}
		break;
	case 314: // Search the cabinet.
		searchCabinet(vm);
		break;
	case 315: // Read the cabinet sign.
		if (!vm.flag(kSawCabinet) || vm.randomVariant(10) < 4) {
			vm.say(15);
			vm.setFlag(kSawCabinet);
		} else {
			vm.say(15, 1);
			vm.say(15, 2 + vm.randomVariant(2));
		}
		break;
	case 316: // Use the cabinet sign.
		if (!vm.flag(kSawCabinet)) {
			vm.say(15);
			vm.delay(500);
			vm.setFlag(kSawCabinet);
		}
		if (vm.flag(kTriedCabinetSign) && vm.randomVariant(2))
			vm.say(12);
		else
			vm.say(16);
		vm.setFlag(kTriedCabinetSign);
		break;
	case 317: // Look at Husky Hound.
		if (!vm.flag(kSawNotice)) {
			vm.say(17, 1);
			vm.say(17, 2);
			vm.setFlag(kSawNotice);
		} else if (vm.restoredContentEnabled() && vm.isHoundHumming() && vm.randomVariant(2)) {
			vm.say(35, vm.randomVariant(3));
		} else {
			vm.say(17, vm.randomVariant(4));
		}
		break;
	case 318: // Talk to Husky Hound.
		vm.say(80, 16);
		vm.reply(90, 12 + vm.flag(kHoundGreeting));
		vm.converse(10);
		break;
	case 321: // Give Husky Hound the golden idol.
		if (!vm.flag(kHeardRules)) {
			vm.say(21);
			break;
		}
		vm.approach(540, 393, 7);
		vm.say(21, 1);
		vm.queueTake(kIdol);
		vm.animate(11, 81, 104);
		vm.reply(21, 2);
		vm.animate(4, 181, 213);
		vm.setFlag(kGaveIdol);
		checkPirateTests(vm);
		break;
	case 322: // Give Husky Hound the pirate certificate.
		signCertificate(vm);
		break;
	case 323: // Show Husky Hound the demon dog.
		if (!vm.flag(kHeardRules)) vm.say(23);
		else if (!vm.flag(kCleanDog)) vm.say(23, 1);
		else if (vm.flag(kShowedDog)) vm.say(23, 5);
		else {
			vm.approach(540, 393, 7);
			vm.say(23, 2);
			vm.animate(11, 105, 121);
			vm.reply(23, 3);
			vm.animate(4, 394, 402);
			vm.reply(23, 4);
			vm.animate(11, 143, 161);
			vm.setFlag(kShowedDog);
			checkPirateTests(vm);
		}
		break;
	case 324: // Ask Husky Hound for grog or offer him some.
		requestGrog(vm);
		break;
	case 325: // Give Husky Hound the funnel.
	case 327: // Prick Husky Hound or throw an item at him.
	case 328: // Put the soap back in the cabinet.
	case 329: // Give Husky Hound the soap.
	case 330: // Give Husky Hound the dragon's tongue or voucher.
	case 331: // Give Husky Hound the sunflower seeds.
	case 332: // Pick the dungeon lock with the nail.
		vm.say(action - 300);
		break;
	default: return false;
	}
	return true;
}

byte Scene5040::replyColor(uint row) const {
	return RunawayEngine::kHoundColor;
}

void Scene5040::beginDialogue(RunawayEngine &vm, uint) const {
	vm._crossedPirates = vm._crossingTime = 0;
	// Only the introductory conversation starts with Brian choosing a pirate name.
	vm._askAboutSong = vm._restoredContent && vm._page == 0;
	vm.enableQuestion(20, !vm.flag(kAskedDuties));
	vm.enableQuestion(21, vm.flag(kAskedDuties));
	vm.enableQuestion(22, vm.flag(kAskedDuties) && !vm.flag(kSignedCertificate));
	vm.enableQuestion(26, vm.flag(kHeardRules) && !vm.flag(kPassedQuiz));
	vm.enableQuestion(28, vm.flag(kHeardRules) && !vm.flag(kPassedQuiz));
	vm.enableQuestion(35, !vm.flag(kHeardRules));
	vm.enableQuestion(36, vm.flag(kPassedThirdQuestion) && !vm.flag(kPassedQuiz));
	vm.enableQuestion(49, !vm.flag(kSignedCertificate));
	vm.enableQuestion(50, vm.flag(kAskedTests) && !vm.flag(kSignedCertificate));
	if (vm.flag(kAskedDuties) && vm.flag(kAskedTests) && !vm.flag(kSignedCertificate)) {
		vm.setAnswer(22, 25);
		vm.setAnswer(49, 25);
	}
	if (vm.flag(kStartedPirateQuiz)) {
		vm.setAnswer(28, 29);
		vm.setAnswer(76, 29);
	}
	if (vm.flag(kAskedGrogRules) && vm.randomVariant(2))
		vm.setAnswer(46, 47);
}

void Scene5040::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	const uint q = topic.question;
	vm.say(80, q);
	if (q == 37) {
		vm.reply(90, 37 + vm.flag(kHoundGreeting));
		if (vm._askAboutSong) {
			vm.reply(90, 41);
			vm.say(80, 41);
			vm.reply(90, 42);
			vm.say(80, 42);
		}
	} else if (vm._page == 70 && vm._crossedPirates)
		vm.reply(91, 43);
	else if (topic.answer != 255)
		vm.reply(90, topic.answer);
	if (vm._page == 70 || vm._page == 80) {
		pirateCrossing(vm, topic);
	} else if (!vm._page) {
		vm.setFlag(kHoundGreeting, topic.slot);
		vm.reply(90, 11);
		vm.reply(90, 12 + topic.slot);
		vm._page = 10;
	} else {
		vm._page = topic.next;
		if (topic.next == 10 && q >= 100)
			vm.enableQuestion(28);
		switch (q) {
		case 20:
			vm.setFlag(kAskedDuties);
			vm.enableQuestion(22);
			break;
		case 22: case 49:
			vm.setFlag(kNeedCertificate);
			if (!vm.flag(kAskedTests)) {
				vm.reply(90, 23);
				vm.say(80, 24);
				vm.reply(90, 24);
				vm.setFlag(kAskedTests);
			}
			vm.enableQuestion(50);
			break;
		case 26: case 50:
			if (q == 50) {
				vm.reply(90, 51);
				vm.setFlag(kNeedCertificate);
				vm.setFlag(kHeardRules);
				vm.enableQuestion(26);
				vm.enableQuestion(28);
				vm.enableQuestion(78);
			} else {
				vm.enableQuestion(79);
			}
			vm.reply(90, 27);
			break;
		case 28: case 76:
			vm.setFlag(kStartedPirateQuiz);
			vm._page = vm.flag(kPassedThirdQuestion) ? 70 : vm.flag(kPassedSecondQuestion) ? 60 : vm.flag(kPassedFirstQuestion) ? 50 : 40;
			vm.reply(90, vm._page == 70 ? 34 : vm._page / 10 + 26);
			break;
		case 46:
			vm.setFlag(kAskedGrogRules);
			vm.reply(90, 48);
			break;
		case 65: vm.reply(90, 66); break;
		case 67: case 68: case 69: case 70: vm.say(80, 72); break;
		case 105: vm.reply(90, 31); vm.setFlag(kPassedFirstQuestion); break;
		case 115: vm.reply(90, 32); vm.setFlag(kPassedSecondQuestion); break;
		case 125:
			vm.reply(91, 26);
			vm.say(81, 27);
			vm.reply(91, 27);
			for (uint i = 65; i <= 70; ++i)
				vm.reply(90, i);
			vm.reply(90, 34);
			vm.setFlag(kPassedThirdQuestion);
			vm.enableQuestion(36);
			break;
		}
	}
	if (vm._page != 255)
		vm.converse(255);
}

void Scene5040::cancelDialogue(RunawayEngine &vm) const {
	vm._askAboutSong = false;
	if (!vm._page) {
		const byte greeting = vm.randomVariant(4);
		vm.setFlag(kHoundGreeting, greeting);
		vm.say(80, greeting ? 12 + greeting : 10);
		vm.reply(90, 10);
		vm.reply(90, 11);
		vm.reply(90, 12 + greeting);
	}
	vm.farewell(37);
}

void Scene5040::requestGrog(RunawayEngine &vm) {
	vm.setFlag(kNeedCertificate);
	if (!vm.flag(kSignedCertificate)) {
		const uint request = vm.flag(kAskedGrog) ? vm.randomVariant(5) / 2 : 0;
		if (request == 2) {
			vm.say(80, 22);
			vm.reply(90, 25);
		} else {
			vm.say(24, request);
			vm.reply(24, request + 2);
		}
		if (!vm.flag(kAskedGrog) || !vm.randomVariant(4)) {
			vm.say(24, 4);
			vm.reply(24, 5);
			vm.say(24, 6);
			vm.reply(24, 7);
		}
		vm.setFlag(kAskedGrog);
	} else if (!vm.flag(kFullGrog)) {
		vm.approach(540, 393, 7);
		vm.say(24, 8);
		vm.reply(24, 9);
		vm.animate(11, 1, 24);
		vm.animate(4, 77, 172);
		vm.animate(11, 25, 52);
		vm.reply(24, 10);
		vm.say(24, 11);
		vm.reply(24, 12);
		vm.changeFlag(kFullGrog);
	} else {
		if (vm._offerGrog) {
			vm.say(24, 13);
		} else if (vm.flag(kAskedGrog) < 2) {
			vm.say(24);
			vm.reply(24, 14);
			vm.reply(24, 15);
			vm.reply(24, 16);
			vm.setFlag(kAskedGrog, 2);
		} else {
			const uint request = vm.randomVariant(5) / 2;
			if (request == 2)
				vm.say(80, 22);
			else
				vm.say(24, request);
			vm.reply(24, 14 + vm.randomVariant(3));
		}
		vm._offerGrog = vm.randomVariant(2);
	}
}

void Scene5040::checkPirateTests(RunawayEngine &vm) {
	if (vm.flag(kShowedDog) && vm.flag(kGaveIdol) && vm.flag(kPassedQuiz) && !vm.flag(kPassedTests)) {
		vm.setFlag(kPassedTests);
		vm.approach(540, 393, 4);
		vm.say(33);
		vm.approach(540, 393, 7);
		vm.reply(33, 1);
	}
}

void Scene5040::pirateCrossing(RunawayEngine &vm, const Topic &topic) {
	const bool outbound = vm._page == 70;
	const bool firstPair = !vm._crossedPirates;
	if (outbound) {
		const byte *pair = kPairs[topic.slot];
		vm._crossedPirates |= (1 << pair[0]) | (1 << pair[1]);
		vm._crossingTime += MAX(kTravelTimes[pair[0]], kTravelTimes[pair[1]]);
	} else {
		vm._crossedPirates &= ~(1 << topic.slot);
		vm._crossingTime += kTravelTimes[topic.slot];
	}
	vm.reply(91, 57 + vm._crossingTime / 5);
	if (vm._crossingTime >= 85) {
		vm.reply(91, vm._crossingTime == 85 ? 47 : 44);
		vm._page = 10;
		vm._crossedPirates = vm._crossingTime = 0;
		for (uint i = 0; i < ARRAYSIZE(kPairs); ++i)
			vm.enableQuestion(130 + i);
		vm.enableQuestion(28);
	} else if (!outbound && vm._crossingTime == 75 && vm._crossedPirates == 10) {
		// With the two slow pirates at the port, the last pair can
		// reach it in exactly one day.
		vm.reply(91, 48);
		vm.setFlag(kPassedQuiz);
		checkPirateTests(vm);
		vm._page = 255;
	} else if (outbound) {
		vm.reply(91, firstPair ? 36 : 46);
		for (uint i = 0; i < ARRAYSIZE(kTravelTimes); ++i)
			vm.enableQuestion(140 + i, vm._crossedPirates & (1 << i));
		vm._page = 80;
	} else {
		// After the first return just one pirate remains at the port.
		const bool firstReturn = (vm._crossedPirates & (vm._crossedPirates - 1)) == 0;
		vm.reply(91, firstReturn ? 45 : 49);
		for (uint i = 0; i < ARRAYSIZE(kPairs); ++i) {
			const byte mask = (1 << kPairs[i][0]) | (1 << kPairs[i][1]);
			vm.enableQuestion(130 + i, !(vm._crossedPirates & mask));
		}
		vm._page = 70;
	}
}

void Scene5040::advanceOfficeCabinet(RunawayEngine &vm) {
	// Keep rummaging between the opening and closing animations, for as long as Brian talks.
	if (vm._animation == 8) {
		vm._overlayFrame = 26;
	} else if (vm._heldAnimation == 8 && vm._heldFrame == 25) {
		vm._overlayFrame = vm._overlayFrame < 26 || vm._overlayFrame == 47 ? 27 : vm._overlayFrame + 1;
		if (!vm.randomVariant(20))
			vm._audio.playEffect(163 + vm.randomVariant(3));
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
