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


#ifndef NGI_ANIGAMES_CLIENT_SEALAUNCH_H
#define NGI_ANIGAMES_CLIENT_SEALAUNCH_H

#include "common/ptr.h"

#include "ngi/adv/anigames/interface.h"

namespace NGI {

class AniObject;

namespace AniGames {

class GameSystem;
class SeaWorld;

/** The turns of the boat as the keys and the mouse ask for them (SeaLaunch_turn) */
enum SeaTurn {
	kSeaTurnLeft = 4,
	kSeaTurnRight = 7
};

/** The states of the boat (SeaLaunch +0); the ones from 4 to 9 are named by their animations */
enum SeaLaunchState {
	kLaunchStart = 1,
	kLaunchAccelerate = 2,
	kLaunchSail = 3,
	/** The left turn starts, goes on, ends */
	kLaunchLeftBegin = 4,
	kLaunchLeftHold = 5,
	kLaunchLeftEnd = 6,
	kLaunchRightBegin = 7,
	kLaunchRightHold = 8,
	kLaunchRightEnd = 9
};

/** SeaLaunch (0x70 bytes, ctor 10018D20): the boat of the player */
class SeaLaunch {
public:
	SeaLaunch(GameSystem *system, SeaWorld *world);
	~SeaLaunch();

	/** SeaLaunch_reset (10018F90): the boat is at the start */
	void reset();
	/** SeaLaunch_update (10019010): the animations of the states, the bobbing, then the step */
	void update();
	/** SeaLaunch_turn (100195A0): a turn of the boat; while an obstacle is avoided a forced one */
	void turn(int direction, bool force);
	/** SeaLaunch_checkObstacle (100198A0): the boat turns away from the obstacle that is near */
	bool checkObstacle(uint index);
	/** SeaLaunch_stopSounds (10019980): the sounds of the boat stop, the waves go on */
	void stopSounds();

	/** +0, +44, +48, +56, +64, +72, +76, +80, +84, +16 */
	int state() const { return _state; }
	int x() const { return _x; }
	int y() const { return _y; }
	double headingX() const { return _headingX; }
	double headingY() const { return _headingY; }
	int avoiding() const { return _avoiding; }
	int targetX() const { return _targetX; }
	int targetY() const { return _targetY; }
	int targetIndex() const { return _targetIndex; }
	int counter() const { return _counter; }

	/** The boat and its crew; the bobbing that goes on from game to game and the last step of it */
	AniObject *boat() const { return _boat; }
	AniObject *crewLeft() const { return _crewLeft; }
	AniObject *crewRight() const { return _crewRight; }
	static bool bobUp() { return _bobUp; }
	static uint bobFrame() { return _bobFrame; }
	static float bobLast() { return _bobLast; }
	int bobShift() const { return _bobShift; }

	/** Puts the boat on a place of the sea */
	void setPlace(int x, int y) {
		_x = x;
		_y = y;
	}

private:
	/** SeaLaunch_move (10019720): the heading turns by 5 degrees in the states 5 and 8, then a step */
	void move();
	void bob();
	/** The switch of SeaLaunch_update when the animation of a state is over */
	void endState();
	/** The boat sails on, the crew goes back to its places */
	void sail();
	/** The engines of a turn */
	void turnSounds();

	GameSystem *_system;
	SeaWorld *_world;
	/** +0 */
	int _state = kLaunchStart;
	/** +4, +8, +12: the boat and the crew of the two sides */
	AniObject *_boat;
	AniObject *_crewLeft;
	AniObject *_crewRight;
	/** +16 */
	int _counter = 0;
	int _x = 0;
	int _y = 0;
	double _headingX = 1.0;
	double _headingY = 0.0;
	/** +72: the turn that avoids an obstacle, 0 for none; the obstacle at +76, +80 is the index +84 */
	int _avoiding = 0;
	int _targetX;
	int _targetY;
	int _targetIndex = 0;
	/** the pixels the boat went up in the last frame of the bobbing */
	int _bobShift = 0;
	/** +88 .. +104 */
	Common::ScopedPtr<ISound> _start;
	Common::ScopedPtr<ISound> _engine1;
	Common::ScopedPtr<ISound> _engine2;
	Common::ScopedPtr<ISound> _waves1;
	Common::ScopedPtr<ISound> _waves2;

	/** byte_100995D0, dword_100995D4, flt_100995D8: the bobbing goes on from game to game */
	static bool _bobUp;
	static uint _bobFrame;
	static float _bobLast;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
