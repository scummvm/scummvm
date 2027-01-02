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


#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

enum { kDanChunk = 3, kDanSighsChunk, kDanLaughsChunk, kKnifeOverChunk, kKnifeOnLeftChunk, kKnifeOnRightChunk, kKnifeInAppleChunk };
enum { kKnifeChunk, kKnifeX, kKnifeY };
enum { kDanWithApple, kFlyingKnife };
// Dan has the apple on his head. Now and then he looks at it, or he moves.
enum {
	kDanIsStill, kDanTakesApple, kDanLooksAtApple, kDanStares, kDanLooksDown, kDanMoves, kDanWinces, kDanKeepsStill, kDanLooksAgain,
	kDanSighs, kDanHasSighed, kDanLaughs, kDanHasLaughed
};
enum { kKnifeIsInHand, kKnifeFlies, kKnifeGoesInApple, kKnifeIsStill, kKnifeIsInApple };
enum { kAppleX = 960, kAppleY = 508, kAppleRadius = 100 };

class Scene512 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte, Verb, byte) const override { throwKnife(vm); }
	// Liz always has a knife in her hand.
	bool canSave() const override { return false; }

private:
	static void guideKnife(NextBigThingEngine &vm);
	static void throwKnife(NextBigThingEngine &vm);
};

static const Scene512 kTreeRingsScene;

const Room kScene512 = {kTreeRings, -1, {}, {}, nullptr, 0, nullptr, 0, kTreeRingsScene};

void Scene512::init(NextBigThingEngine &vm) const {
	static const AnimationState danStates[] = {
		{38, 38, 0}, {0, 37, 0}, {39, 46, 3}, {46, 46, 4}, {54, 57, 0}, {59, 68, 0}, {70, 75, 7}, {75, 75, 8}, {84, 84, 9},
		{0, 18, 10}, {18, 18, 10}, {0, 23, 12}, {23, 23, 12}
	};
	static const AnimationState knifeStates[] = {{0, 0, 0}, {1, 8, 3}, {1, 48, 4}, {8, 8, 3}, {48, 48, 4}};
	vm._actors[kDanWithApple].setStates(danStates);
	vm._actors[kFlyingKnife].setStates(knifeStates);
	for (uint spot = 1; spot < 3; ++spot)
		vm._room.hotspots[spot].itemApproaches[kKnife] = RoomInfo::kStay;
	vm._held = kKnife;
}

void Scene512::enter(NextBigThingEngine &vm, uint, bool) const {
	vm._actors[kDanWithApple].set(kDanTakesApple);
	vm.waitForActor(kDanWithApple, kDanIsStill);
	vm._actors[kDanWithApple].pause(36 + vm._random.getRandomNumber(23));
}

void Scene512::draw(NextBigThingEngine &vm) const {
	const Actor &dan = vm._actors[kDanWithApple], &knife = vm._actors[kFlyingKnife];
	vm.drawAnimation(dan.state() < kDanSighs ? kDanChunk : dan.state() < kDanLaughs ? kDanSighsChunk : kDanLaughsChunk,
		dan.frame());
	if (knife.state() == kKnifeIsInHand)
		return;
	// It starts from the hand of Liz, and then it goes where the player wants.
	const bool goes = knife.frame() > 1;
	const Common::Point shift(goes ? vm._sceneValues[kKnifeX] : 0, goes ? vm._sceneValues[kKnifeY] : 0);
	vm.drawAnimation(vm._sceneValues[kKnifeChunk], knife.frame(), 255, shift);
}

void Scene512::advance(NextBigThingEngine &vm) const {
	const bool hasMagnet = vm._state.flags[kMagnetizedApple510];
	Actor &dan = vm._actors[kDanWithApple];
	const byte state = dan.state();
	if (state == kDanIsStill) {
		if (!dan.isPaused())
			dan.set(vm._random.getRandomBit() ? kDanLooksAtApple : kDanMoves);
	} else if (state == kDanLooksAgain) {
		dan.set(hasMagnet ? kDanLaughs : kDanSighs);
	} else if ((state != kDanStares && state != kDanKeepsStill) || !dan.isPaused()) {
		dan.advance();
		if (dan.state() == kDanIsStill)
			dan.pause(36 + vm._random.getRandomNumber(23));
		else if (dan.state() == kDanStares || dan.state() == kDanKeepsStill)
			dan.pause(dan.state() == kDanStares ? 6 : 7);
	}
	// The knife gets there, and then one hears what it has hit.
	if (dan.state() == kDanWinces && dan.frame() > 73)
		vm.playEffect(dan.frame() == 74 ? 148 : 146 + hasMagnet, 0.47f);
	else if (dan.state() == kDanLaughs && dan.frame() == 16)
		vm.playEffect(149, 0.47f);
	vm._actors[kFlyingKnife].advance();
	if (!vm._busy) {
		// Nobody can put the knife away.
		vm._held = kKnife;
		guideKnife(vm);
	}
}

void Scene512::guideKnife(NextBigThingEngine &vm) {
	// Liz does not want to hit the apple: her hand goes away from it. With the magnet the knife goes there by itself.
	const Common::Point apple(kAppleX, kAppleY), way = vm._mouse - apple;
	const float distance = sqrt((float)apple.sqrDist(vm._mouse));
	float wanted = distance;
	if (!vm._state.flags[kMagnetizedApple510])
		wanted = MAX<float>(distance, kAppleRadius + 1);
	else if (distance >= kAppleRadius && distance < 450)
		wanted = distance - 10;
	if (wanted == distance)
		return;
	vm._mouse = apple +
		(distance ? Common::Point(way.x * wanted / distance, way.y * wanted / distance) : Common::Point(wanted, 0));
	vm._system->warpMouse(vm._mouse.x, vm._mouse.y);
}

void Scene512::throwKnife(NextBigThingEngine &vm) {
	// It gets to the left of Dan, over him or to his right. Each of these pictures has a point of its own.
	static const struct {
		int16 end, x, y, left, top, right, bottom;
	} sides[] = {{811, 696, 525, -140, -260, 114, 134}, {1184, 947, 258, -136, -140, 236, 70}, {1920, 1232, 520, -48, -260, 140, 134}};
	const bool hasMagnet = vm._state.flags[kMagnetizedApple510];
	guideKnife(vm);
	uint side = 0;
	while (vm._mouse.x >= sides[side].end)
		++side;
	static const byte chunks[] = {kKnifeOnLeftChunk, kKnifeOverChunk, kKnifeOnRightChunk};
	vm._sceneValues[kKnifeChunk] = hasMagnet ? (uint)kKnifeInAppleChunk : chunks[side];
	vm._sceneValues[kKnifeX] = hasMagnet ? 0 : CLIP<int>(vm._mouse.x - sides[side].x, sides[side].left, sides[side].right);
	vm._sceneValues[kKnifeY] = hasMagnet ? 0 : CLIP<int>(vm._mouse.y - sides[side].y, sides[side].top, sides[side].bottom);
	vm._held = 0;

	vm._actors[kDanWithApple].set(kDanWinces);
	vm.wait(NextBigThingEngine::kFrameTime);
	vm._actors[kFlyingKnife].set(hasMagnet ? kKnifeGoesInApple : kKnifeFlies);
	vm.playEffect(145, 0.47f);
	vm.waitForActor(kDanWithApple, hasMagnet ? kDanHasLaughed : kDanHasSighed);
	if (hasMagnet)
		vm._state.flags[kVisitedRoom512] = 2;
	vm.enter(kOtherJungle, 2);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
