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

#ifndef HOLLYWOOD_TNBT_SCENES_SCENE601_H
#define HOLLYWOOD_TNBT_SCENES_SCENE601_H

#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

class Scene601 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	bool isCovered(byte cover, Common::Point position, byte zone) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

	// From the bridge in the cave one sees them too.
	static void setUpSleepers(NextBigThingEngine &vm);
	static void advanceZelssius(NextBigThingEngine &vm);
	static void advanceSleepingLiz(NextBigThingEngine &vm);

private:
	// Whoever has been called stays there until the end of the action.
	static bool isCalled(const NextBigThingEngine &vm, uint who) { return vm._busy && vm._sceneValues[who]; }
	static void updateRoom(NextBigThingEngine &vm);
	static void drawCaptives(NextBigThingEngine &vm);
	static void restInLaboratory(NextBigThingEngine &vm, uint who);
	static void advanceCagedFly(NextBigThingEngine &vm);
	static void advanceTiedDan(NextBigThingEngine &vm);
	static void climbStairs(NextBigThingEngine &vm);
	static void comeDownStairs(NextBigThingEngine &vm);
	static void cageAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void leverAction(NextBigThingEngine &vm, Verb verb);
	static void switchAction(NextBigThingEngine &vm, Verb verb);
	static void sleepingLizAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void setUpCagedFlyDialogue(NextBigThingEngine &vm);
	static void talkToCagedFly(NextBigThingEngine &vm);
	static void cagedFlyReply(NextBigThingEngine &vm, uint menu, uint option);
	static void lookForZelssius(NextBigThingEngine &vm);
	static void setUpZelssiusDialogue(NextBigThingEngine &vm);
	static void talkToZelssius(NextBigThingEngine &vm);
	static void escapeFromLaboratory(NextBigThingEngine &vm);
};

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
