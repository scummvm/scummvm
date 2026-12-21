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

#ifndef M4_RIDDLE_ROOMS_DEMO_ROOM204_H
#define M4_RIDDLE_ROOMS_DEMO_ROOM204_H

#include "m4/riddle/rooms/demo/demo_room.h"

namespace M4 {
namespace Riddle {
namespace Rooms {
namespace Demo {

class Room204 : public Room {
private:
	// Rip's animation state machine
	int32 _ripState = 0;
	int32 _ripActive = 0;
	int32 _ripStop = 0;
	int32 _ripPose = 0;
	int32 _ripTrigger7 = -1;
	int32 _ripTrigger8 = -1;
	int32 _ripTrigger = -1;
	int32 _ripTrigger2 = -1;
	int32 _ripTrigger3 = -1;
	int32 _ripTrigger4 = -1;
	int32 _ripTrigger5 = -1;
	int32 _ripTrigger6 = -1;

	// Mei's state machine
	int32 _meiOrder = 0;
	int32 _meiSide = 0;
	int32 _meiX = 0;
	int32 _meiTargetX = 0;
	int32 _meiNewX = 0;
	int32 _meiFacing = 0;
	int32 _meiDone = 0;
	int32 _meiPose = 0;
	int32 _meiPrevPose = -1;
	int32 _meiTrigger5 = -1;
	int32 _meiTrigger6 = -1;
	int32 _meiTrigger = -1;
	int32 _meiTrigger2 = -1;
	int32 _meiTrigger3 = -1;
	int32 _meiTrigger4 = -1;

	// Acolyte and priest
	int32 _acolyteOrder = 0;
	int32 _acolyteState = 0;
	int32 _acolyteTrigger = -1;
	int32 _priestFlag = 0;
	int32 _priestPose = 0;
	int32 _priestTrigger = -1;
	machine *_priestMach = nullptr;
	machine *_acolyteMach = nullptr;

	// Walking the mallet back
	int32 _malletActive = 0;
	int32 _savedX = 0;
	int32 _savedY = 0;
	int32 _savedFacing = 0;

	int32 _handSeries = 0;
	int32 _bangSeries = 0;
	int32 _talkSeries = 0;
	machine *_meiWalker = nullptr;
	machine *_meiMach = nullptr;
	machine *_meiShadow = nullptr;
	machine *_ripMach = nullptr;
	machine *_ripShadow = nullptr;
	int32 _ripDropsSeries = 0;
	int32 _meiPassesSeries = 0;
	int32 _headTurnSeries = 0;
	int32 _haltSeries = 0;
	int32 _lowReachSeries = 0;
	int32 _talk3Series = 0;
	int32 _talk4Series = 0;
	int32 _mcTurnSeries = 0;
	int32 _meiHandOutSeries = 0;
	int32 _meiTalkLoopSeries = 0;
	int32 _meiReadSeries = 0;
	int32 _grabSeries = 0;
	int32 _priestSeries = 0;
	machine *_malletMach = nullptr;
	machine *_butterflyMach = nullptr;

	void convHandler();
	void initWalkerSeries();
	void addMeiHotspot();
	void deleteMeiHotspot();
	bool parseMeiTablets();
	void meiTalksAboutTablet();
	const char *meiTabletSound() const;
	void placeMeiOffScreen();
	void addPriestHotspot();
	void fireTrigger(int32 &trigger);
	void ripAnim(int series, int first, int last, int hold1, int hold2);
	void meiAnim(int series, int first, int last, int hold1, int hold2);
	void acolyteAnim(int series, int first, int last, int trigger, int hold);
	void startRip(bool absolute);
	void ripDispatch();
	void ripPoseStep();
	void startMei();
	void meiDispatch();
	void meiPoseStep();
	void startAcolyte();
	void acolyteStep();
	void startPriest();
	void priestStep();

public:
	Room204() : Room() {}
	~Room204() override {}

	void preload() override;
	void init() override;
	void daemon() override;
	void parser() override;
};

} // namespace Demo
} // namespace Rooms
} // namespace Riddle
} // namespace M4

#endif
