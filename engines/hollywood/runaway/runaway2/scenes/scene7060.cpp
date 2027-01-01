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
#ifdef USE_BINK
#include "video/bink_decoder.h"
#endif

namespace Hollywood {
namespace Runaway2 {

class Scene7060 final : public RunawayScene {
public:
	uint backgroundChunk(const RunawayEngine &vm) const override;
	bool loadMap(RunawayEngine &vm) const override;
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void onFlagChange(RunawayEngine &vm, Flag id) const override;
	void updateAmbient(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	int speechPose(uint animation, uint frame) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	uint topicRow(const RunawayEngine &vm, const Topic &topic) const override { return topic.slot != 9 ? 90 : 80; }
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"ROOM", {1115, 650}, {1115, 650}, 301, 302, 0, 3, 4, 4, "GO TO THE #"},
	{"BALL", {643, 415}, {657, 480}, 303, 304, 0, 0, 1, 2, "MOVE #"},
	{"SLOT", {739, 482}, {713, 470}, 305, 306, 0, 0, 1, 2, "PUT HAND IN SLOT"},
	{"BLACK HOLE", {643, 415}, {660, 370}, 307, 308, 0, 1, 1, 2, "PUT HAND IN BLACK HOLE"},
	{"BLACK HOLE", {643, 415}, {570, 380}, 309, 310, 0, 1, 1, 2, "PUT HAND IN BLACK HOLE"},
	{"BALL", {}, {622, 480}, 303, 304, 0, 0, 1, 2, "MOVE #"},
};

const ItemAction kItems[] = {
	{kCatalyzingGlove, 2, 317, nullptr}, // Use the catalyzing glove on the ball.
	{kCatalyzingGlove, 6, 317, nullptr}, // Use the catalyzing glove on the ball.
	{kCard, 3, 313, "PUT # IN @"}, // Insert the card into the slot.
	{kMarbles, 2, 311, "PUT MARBLES INTO THE HOLES IN THE BALL"}, // Put the marbles into the holes in the ball.
	{kMarbles, 6, 311, "PUT MARBLES INTO THE HOLES IN THE BALL"}, // Put the marbles into the holes in the ball.
	{kDuctTape, 3, 315, "TAPE UP THE SLOT"}, // Tape up the slot.
	{kWorkGlove, 2, 317, nullptr}, // Use the work glove on the ball.
	{kWorkGlove, 6, 317, nullptr}, // Use the work glove on the ball.
	{kStrongBag, 2, 312, "PUT @ IN #"}, // Put the ball in the ultra-strong bag.
	{kStrongBag, 6, 312, "PUT @ IN #"}, // Put the ball in the ultra-strong bag.
	{kSocketCam, 3, 1, "PUT # INTO @"}, // Insert the socket cam into the slot.
	{kNoItem, 3, 314, "PUT # INTO @"}, // Insert another item into the slot.
};

const Topic kTopics[] = {
	{0, 0, 0, 0, 0, false, true},
	{0, 1, 0, 2, 2, false, true},
	{0, 2, 0, 3, 3, false, true},
	{0, 3, 0, 10, 10, false, true},
	{0, 4, 0, 12, 12, false, true},
	{0, 5, 0, 13, 13, false, true},
	{0, 6, 0, 15, 15, false, true},
	{0, 7, 255, 20, 20, true, true},
	{0, 8, 0, 23, 23, false, true},
	{0, 9, 255, 24, 24, true, false},
};

void useCard(RunawayEngine &vm) {
	const byte times = vm.flag(kUsedCard);
	if (times < 2)
		vm.say(13, times ? 3 : 0);
	vm.approach(739, 482, 7);
	vm.movie(!times ? 481 : vm.flag(kPlacedMarbles) ? 483 : 482);
	vm.changeFlag(kCubeOpen);
	if (!times) {
		vm.approach(739, 482, 4);
		vm.say(13, 1);
		vm.approach(660, 415, 4);
		vm.say(13, 2);
	} else if (times == 1) {
		vm.say(13, 4);
	}
	vm.setFlag(kUsedCard, times ? 2 : 1);
}

void useGlove(RunawayEngine &vm) {
	if (!vm.flag(kCubeOpen) || !vm.flag(kPlacedMarbles)) {
		vm.say(17, vm.flag(kCubeOpen));
		return;
	}
	if (!vm.has(kCatalyzingGlove)) {
		vm.say(17, 8);
		return;
	}
	if (!vm.flag(kTriedGlove))
		vm.say(17, 2);
	vm.approach(643, 415, 7);
	vm.animate(23, 1, 26);
	vm.movie(50);
	vm.changeFlag(kUsedBall);
	if (vm.has(kAmoebaChart)) {
		if (vm.flag(kTriedGlove) < 2)
			vm.say(17, 7);
		vm.setFlag(kTriedGlove, 2);
		vm.converse();
	} else if (!vm.flag(kTriedGlove)) {
		vm.say(17, 3);
		vm.animate(25, 0, 68);
		vm.animate(25, 69, 113, true);
		vm.say(17, 4);
		vm.approach(643, 415, 4);
		vm.say(17, 5);
		vm.setFlag(kTriedGlove);
	} else {
		vm.say(17, 6);
	}
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{10, RoomGraphic::kMask}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kAnimation},
	{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kAnimation}, {19, RoomGraphic::kAnimation},
	{21, RoomGraphic::kAnimation}, {23, RoomGraphic::kAnimation}, {25, RoomGraphic::kAnimation},
	{27, RoomGraphic::kAnimation}, {29, RoomGraphic::kAnimation}, {31, RoomGraphic::kAnimation}
};

static const Scene7060 kBallRoomScene;

const Room kScene7060 = {
	// The extra 100 pixels on the right and bottom are for Brian's offscreen walk.
	kBallRoom, 1124, 700, 33, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 303, 80, kBallRoomScene
};

uint Scene7060::backgroundChunk(const RunawayEngine &vm) const {
	return vm.flag(kCubeOpen) ? (vm.flag(kPlacedMarbles) ? 9 : 4) : (vm.flag(kPlacedMarbles) ? 8 : 0);
}

bool Scene7060::loadMap(RunawayEngine &vm) const {
	return vm.loadWalkMap(vm._archive, vm.flag(kCubeOpen) ? 5 : 1);
}

void Scene7060::init(RunawayEngine &vm, bool restore) const {
	if (!vm.flag(kTriedSlot))
		vm._templeActions.slot = 0;
	if (restore || vm._entry != 7062)
		vm._overlayFrame = 39;
}

void Scene7060::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 7060) {
		vm.setPosition(739, 482, 7);
		return;
	}
	if (entry == 7062) {
		if (vm.flag(kGotProbes) && !vm.has(kProbes)) {
			vm.setPosition(643, 415, 7);
			vm.say(0, 7);
			vm.queueTake(kCatalyzingGlove);
			vm.animate(25, 125, 125);
			vm.effect(67);
			vm.animate(25, 124, 115);
			vm.setPosition(643, 415, 7);
			vm.say(0, 8);
			vm.receive(kProbes, 0, 9);
			vm.approach(643, 415, 4);
			vm.say(0, 10);
		} else {
			vm.setPosition(685, 391, 7);
			vm.animate(31, 0, 25);
			vm.setPosition(685, 391, 7);
			if (vm.flag(kCoveVisits) == 1)
				vm.say(0, 4);
			if (vm.flag(kCoveQuestion)) {
				if (vm.flag(kCoveVisits) == 1)
					vm.delay(600);
				vm.say(0, vm.flag(kCoveVisits) == 1 ? 5 : 6);
			}
		}
		return;
	}
	vm._position = Common::Point(1115, 650);
	vm._facing = 7;
	if (!vm.flag(kVisitedBallRoom)) {
		if (!vm.flag(kVisitedCrypt)) {
			vm.sayGlobal(vm._restoredContent && vm.randomVariant(2) ? 220 : 234);
			vm.delay(1000);
		}
		vm.say(0);
		vm.approach(739, 482, 7);
		vm.say(0, 1);
		vm.animate(15, 145, 212);
		vm.setPosition(739, 482, 7);
		vm.say(0, 2);
		vm.setFlag(kVisitedBallRoom);
	} else {
		if (vm.flag(kVisitedBallRoom) == 1 && vm.flag(kUsedCard) == 1) {
			vm.say(0, 3);
			vm.setFlag(kVisitedBallRoom, 2);
		}
		if (vm.flag(kCoveVisits) == 2)
			vm.setFlag(kOperationDone);
		vm.approach(820, 475, 7);
	}
}

void Scene7060::onFlagChange(RunawayEngine &vm, Flag id) const {
	if (id != kCubeOpen && id != kPlacedMarbles)
		return;
	if (!vm.loadBackground(backgroundChunk(vm)) || (id == kCubeOpen && !loadMap(vm)))
		vm._error = Common::Error(Common::kReadingFailed, "Cannot load the Runaway 2 ball room");
}

void Scene7060::updateAmbient(RunawayEngine &vm, uint elapsed) const {
	if (!vm._inventory && vm._roomTime % 1000 < elapsed && vm.flag(kTriedSlot) && !vm.randomVariant(3))
		vm._templeActions.slot = vm.randomVariant(3);
}

void Scene7060::advance(RunawayEngine &vm) const {
	if (vm.flag(kUsedBall)) {
		// The right portal stays open. The left one opens on the way back from the cove.
		++vm._npcFrame;
		if (vm._animation == 27 || vm._heldAnimation == 27) {
			if (vm._overlayFrame)
				--vm._overlayFrame;
		} else {
			vm._overlayFrame += vm._npcDirection;
			if (vm._overlayFrame == 77 || (vm._overlayFrame == 39 && vm._npcDirection < 0))
				vm._npcDirection = -vm._npcDirection;
		}
	}
}

void Scene7060::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	static const byte lights[][4] = {
		{100, 100, 100, 100}, {80, 75, 75, 100}, {70, 66, 66, 100}, {60, 56, 56, 100},
		{50, 47, 47, 100}
	};
	if (light < ARRAYSIZE(lights)) {
		memcpy(params.light, lights[light], 3);
		params.shadowStrength = lights[light][3];
	}
}

int Scene7060::speechPose(uint animation, uint frame) const {
	if ((animation == 19 && frame == 11) ||
			(animation == 27 && frame == 4))
		return frame;
	return -1;
}

void Scene7060::draw(RunawayEngine &vm) const {
	// Brian's first line on returning with the probes plays in darkness.
	if (vm._entry == 7062 && vm.flag(kGotProbes) && !vm.has(kProbes) && vm.has(kCatalyzingGlove)) {
		vm._screen.fillRect(Common::Rect(0, kRunawayViewportTop, vm._screen.w, kRunawayViewportTop + kRunawayViewportHeight), 0);
		return;
	}
#ifdef USE_BINK
	// The centre section of the glove close-up loops while the player picks a destination.
	if (vm._gloveMovie) {
		if (vm._gloveMovie->endOfVideo()) {
			vm._gloveFrame = nullptr;
			if (!vm._gloveMovie->seekToFrame(0)) {
				vm._error = Common::Error(Common::kReadingFailed, "Cannot repeat the Runaway 2 glove movie");
				return;
			}
		}
		if (!vm._gloveFrame || vm._gloveMovie->needsUpdate())
			vm._gloveFrame = vm._gloveMovie->decodeNextFrame();
		if (!vm._gloveFrame) {
			vm._error = Common::Error(Common::kReadingFailed, "Cannot decode the Runaway 2 glove movie");
			return;
		}
		vm._screen.copyRectToSurface(*vm._gloveFrame, 0, kRunawayViewportTop, Common::Rect(vm._gloveFrame->w, vm._gloveFrame->h));
		return;
	}
#endif
	if (vm.flag(kUsedBall)) {
		vm.drawGraphic(13, 39 + vm.oscillatingFrame(vm._npcFrame, 38));
		vm.drawGraphic(11, vm._overlayFrame);
	}
	vm.drawActor();
	vm.drawGraphic(10);
}

void Scene7060::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{15, 1, 739, 0, {155, 210}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{15, 156, 61, 1}, {15, 166, 61, 1}, {15, 182, 60, 1},
		{15, 186, 60, 1}, {15, 191, 60, 1},
		{17, 18, 57, 1}, {17, 32, 57, 1}, {17, 50, 57, 1},
		{21, 10, 62, 1}, {21, 44, 63, 1},
		{25, 20, 66, 1}, {25, 68, 67, 1}, {25, 83, 69, 1},
		{25, 95, 70, 1}, {25, 127, 66, 1},
		{27, 1, 65, 1}, {27, 33, 67, 1},
		{31, 2, 65, 1}, {31, 5, 67, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);

	if (vm._animation == 27 && !first)
		vm._overlayFrame = 39;
}

int Scene7060::actorHeight(const RunawayEngine &, Common::Point p) const {
	return 283 + (p.y - 504) * 47 / 91;
}

void Scene7060::adjustApproach(const RunawayEngine &vm, byte id, uint, HotspotApproach &walk) const {
	if (id == 2 && vm.flag(kCubeOpen))
		walk.lookAt = Common::Point(615, 395);
	walk.facing = 7;
}

Common::U32String Scene7060::hotspotName(const RunawayEngine &vm, byte id) const {
	if (vm.has(kAmoebaChart)) {
		if (id == 2 || id == 6)
			return vm._strings.translate("AMOEBA");
		if (id == 4 || id == 5)
			return vm._strings.translate(id == 4 ? "POINT A" : "POINT B");
	}
	return RunawayScene::hotspotName(vm, id);
}

byte Scene7060::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 7 || id == 8)
		return vm.flag(kPlacedMarbles) ? (id == 7 ? 2 : 6) : 0;
	if ((id == 2 || id == 6) && vm.flag(kPlacedMarbles))
		return 0;
	if ((id == 4 || id == 5) && !vm.flag(kUsedBall))
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene7060::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 2 && use && vm.flag(kCubeOpen) && vm.flag(kPlacedMarbles))
		return "PUT HAND IN #";
	if (id == 3 && use && vm._templeActions.slot == 2)
		return "TOUCH SLOT";
	if ((id == 4 || id == 5) && vm.has(kAmoebaChart))
		return id == 4 ? (use ? "PUT HAND IN POINT A" : "LOOK AT POINT A") : (use ? "PUT HAND IN POINT B" : "LOOK AT POINT B");
	return nullptr;
}

bool Scene7060::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look into the adjacent room.
		vm.say(1);
		break;
	case 302: // Return to the adjacent room.
		vm.goTo(7022);
		break;
	case 303: // Look at the ball or amoeba.
		vm.say(3, vm.flag(kPlacedMarbles) ? 2 + vm.flag(kTriedGlove) : vm.randomVariant(2));
		break;
	case 304: // Move the ball or put a hand in the amoeba.
		if (!vm.flag(kCubeOpen)) {
			switch (vm.flag(kTriedBall) ? vm.randomVariant(3) : 0) {
			case 0: vm.say(4); break;
			case 1: vm.sayGlobal(5); break;
			case 2: vm.sayGlobal(6, vm.randomVariant(2)); break;
			}
			vm.setFlag(kTriedBall);
		} else if (!vm.flag(kPlacedMarbles)) {
			vm.say(4, vm.flag(kTriedBareBall) ? 9 : 1);
			vm.approach(643, 415, 7);
			vm.animate(21, 1, 82);
			vm.setPosition(643, 415, 7);
			vm.say(4, vm.flag(kTriedBareBall) && vm.randomVariant(2) ? 10 : 2);
			vm.setFlag(kTriedBareBall);
		} else {
			const bool first = !vm.has(kAmoebaChart) && !vm.flag(kLiftedBall);
			vm.say(4, vm.has(kAmoebaChart) ? 7 + vm.randomVariant(2) : first ? 3 : 6);
			vm.approach(643, 415, 7);
			vm.animate(19, 1, 11);
			vm.delay(first ? 1000 : 800);
			vm.say(4, 4);
			if (first) {
				vm.delay(1500);
				vm.say(4, 5);
			}
			vm.animate(19, 11, 1);
			vm.setFlag(kLiftedBall);
		}
		break;
	case 305: // Look at the slot.
		vm.say(5, (vm.flag(kUsedCard) ? 2 : 0) + vm.randomVariant(2));
		break;
	case 306: // Put a hand in the slot or touch it.
		vm.say(6, vm.templeActions().slot);
		vm.setFlag(kTriedSlot);
		break;
	case 307: // Look at the black hole at point A.
		vm.say(7, vm.has(kAmoebaChart));
		break;
	case 308: { // Put a hand in point A.
		const bool first = !vm.flag(kTriedPointA);
		const bool joke = !first && vm.randomVariant(2);
		if (!joke)
			vm.say(8, first ? 0 : 3);
		vm.animate(25, 115, 133);
		vm.animate(25, 134, 170, true);
		vm.say(8, first ? 1 : joke ? 7 : 4 + vm.randomVariant(3));
		vm.animate(25, 132, 131);
		vm.effect(67);
		vm.animate(25, 130, 115);
		vm.setPosition(643, 415, 7);
		if (first || joke)
			vm.say(8, first ? 2 : 8);
		vm.setFlag(kTriedPointA);
		break;
	}
	case 309: // Look at the black hole at point B.
		if (vm.has(kAmoebaChart)) {
			vm.say(9, 2);
		} else if (vm.randomVariant(2)) {
			vm.say(9, 1);
		} else {
			vm.sayGlobal(2);
			vm.delay(1000);
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(9);
		}
		break;
	case 310: // Put a hand in point B.
		vm.animate(29, 1, 25);
		vm.animate(29, 9, 1);
		vm.setPosition(643, 415, 7);
		vm.say(10, vm.has(kAmoebaChart) ? 2 : vm.flag(kTriedPointB) ? vm.randomVariant(2) : 0);
		vm.setFlag(kTriedPointB);
		break;
	case 311: // Put the marbles into the holes in the ball.
		if (!vm.flag(kCubeOpen)) {
			vm.say(11);
			break;
		}
		vm.approach(643, 415, 7);
		vm.say(11, 1);
		vm.animate(17, 1, 64);
		vm.movie(49);
		vm.queueTake(kMarbles);
		vm.changeFlag(kPlacedMarbles);
		vm.setPosition(643, 415, 7);
		vm.say(11, 4);
		break;
	case 312: // Put the ball in the ultra-strong bag.
		vm.say(12);
		if (!vm.flag(kCubeOpen)) {
			vm.delay(1000);
			vm.say(12, 1);
		}
		break;
	case 313: // Insert the card into the slot.
		useCard(vm);
		break;
	case 314: { // Insert another item into the slot.
		const uint choice = vm.randomVariant(100);
		if (choice < 66)
			vm.say(14, choice < 33 ? 0 : 1);
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		break;
	}
	case 315: // Tape up the slot.
		vm.sayGlobal(14, vm.randomVariant(3));
		break;
	case 317: // Use a glove on the ball or amoeba.
		useGlove(vm);
		break;
	default:
		return false;
	}
	return true;
}

void Scene7060::beginDialogue(RunawayEngine &vm, uint) const {
	// In addition to the cove, the glove offers two random destinations and one rescue attempt.
	static const byte places[] = {0, 2, 12, 13, 15, 23};
	const uint first = vm.randomVariant(ARRAYSIZE(places));
	vm.enableQuestion(places[first]);
	vm.enableQuestion(places[(first + 1 + vm.randomVariant(ARRAYSIZE(places) - 1)) % ARRAYSIZE(places)]);
	vm.enableQuestion(vm.flag(kVisitedColiseum) && vm.randomVariant(2) ? 10 : 3);
}

void Scene7060::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	switch (topic.question) {
	case 20:
		if (vm.flag(kCoveVisits) == 2 && !vm.flag(kOperationDone)) {
			vm.say(80, 30);
			break;
		}
		vm.say(80, !vm.flag(kCoveVisits) ? 20 : vm.flag(kCoveVisits) == 1 ? 22 : 31);
		vm.movie(504);
		if (vm.flag(kCoveVisits) < 2)
			vm.effect(59);
		vm.animate(27, 0, 0);
		vm.delay(24 * 80);
		vm.animate(27, 1, 4);
		vm.delay(12 * 80);
		if (!vm.flag(kCoveVisits)) {
			vm.say(80, 25);
			vm.say(80, 21);
		}
		vm.animate(27, 16, 39);
		vm.goTo(7120);
		return;
	case 24:
		vm.say(80, 24);
		vm.movie(504);
		return;
	case 3: case 10: {
		const Flag attempted = topic.question == 3 ? kTriedCamp : kTriedCage;
		vm.say(80, vm.flag(attempted) ? 4 : topic.question);
		vm.say(80, topic.question == 3 ? 5 : 11);
		vm.setFlag(attempted);
		break;
	}
	default:
		vm.say(80, topic.question);
		if (topic.question == 0 || topic.question == 13)
			vm.say(80, topic.question + 1);
		break;
	}
	vm.converse(255);
}

void Scene7060::cancelDialogue(RunawayEngine &vm) const {
	vm.farewell(24);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
