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

#ifndef NGI_NEWBARMALEI_PARROT_H
#define NGI_NEWBARMALEI_PARROT_H

#include "common/array.h"
#include "common/rect.h"

#include "ngi/ngi.h"

namespace NGI {

namespace Newbarmalei {

class Game;

/** The parrot of scene 429 that follows the hero (448980..44AF00) */
class Parrot {
public:
	explicit Parrot(Game &game);

	/** Parrot_place (4487D0): the parrot stands at the point, the draw depth is the argument */
	int place(int depth, int x, int y);
	/** Parrot_release (448900) */
	void release();
	/** Parrot_attach (448940) */
	void attach();
	/** Parrot_activate (44AC00): the parrot takes off */
	void activate();
	/** Parrot_onMovementEnd (448980): the message 1012 of the parrot; true for 1037 and 1038 */
	bool onMovementEnd(Message *message);
	/** Parrot_restartMovement (44AA90) */
	void restartMovement(int movementId);
	/** Parrot_setSpeechList (44ADB0): the sounds it says, the gate of the sounds (0 = not allowed) */
	void setSpeechList(int count, const uint16 *ids, const int *gate);

	/** Parrot_setMode (44AB70) */
	void setMode(int mode);
	/** The one-line setters 44AA50 to 44AF00 */
	void setRightLimit(int value) { _rightLimit = value; }
	void setLeftLimit(int value) { _leftLimit = value; }
	void setRightEdgeFree(int value) { _rightEdgeFree = value; }
	void setLeftEdgeFree(int value) { _leftEdgeFree = value; }
	void setFollowDistance(int value) { _followDist = value; }
	void setTalkChance(int value) { _talkChance = value; }
	void setHoverOffset(int value) { _hoverOffset = value; }
	void setPerch(int x, int tolerance) {
		_perchX = x;
		_perchTol = tolerance;
	}
	void setFallStep(int value) { _fallStep = value; }
	void setAltPose(int value) { _altPose = value; }
	void setTopLimit(int value) { _ceilingY = value; }
	void setSpeed(int value) { _speed = value; }
	void setSpeechEnabled(int value) { _speechEnabled = value; }

	/** parrot_ani: the parrot, none while it is not attached */
	AniObject *ani() const { return _ani; }
	int mode() const { return _mode; }
	int activated() const { return _activated; }
	int airborne() const { return _airborne; }
	int queueBusy() const { return _queueBusy; }
	int loopCount() const { return _loopCount; }
	int perchX() const { return _perchX; }
	int speechCount() const { return _speechCount; }
	int ceilingY() const { return _ceilingY; }
	int fallLimitY() const { return _fallLimitY; }

private:
	enum {
		kSpeechMax = 10
	};

	/** Parrot_pickSpeech (44A660): the sound that it says and the times its movement repeats */
	int pickSpeech(uint16 &soundId, int movementId);
	/** Parrot_flyInFromLeft (44A840): the parrot flies in from the left edge, or goes on */
	void flyInFromLeft(int leftward);
	/** The movement of the parrot starts (AniObject_startAnim with no queue) */
	void start(int movementId);
	/** The parrot says something while a movement repeats: the sound message, the repeat count */
	void talk(int movementId, int speechMovementId);
	/** The parrot lands at the perch and goes (the label that releases it) */
	void land();
	bool tooRight(int x, int heroX) const;
	bool tooLeft(int x, int heroX) const;
	bool nearPerch(int x) const;
	Common::Rect view() const;

	Game &_game;

	AniObject *_ani = nullptr;
	int _activated = 0;
	int _mode = 0;
	int _airborne = 0;
	int _leftEdgeFree = 0;
	int _rightEdgeFree = 0;
	int _speechEnabled = 0;
	int _loopCount = 0;
	int _altPose = 0;
	int _speechCount = 0;
	const uint16 *_speechIds = nullptr;
	const int *_speechGate = nullptr;
	int _speechUsed[kSpeechMax] = {};
	int _queueBusy = 0;

	int _ceilingY = 120;
	int _fallLimitY = 120;
	int _followDist = 120;
	int _leftLimit = 50;
	int _rightLimit = 1000;
	int _hoverOffset = 48;
	int _fallStep = 8;
	int _perchX = -1;
	int _perchTol = -1;
	int _talkChance = 8;
	int _speed = 5;
	uint16 _fallbackSpeech[2] = { 1318, 1319 };
};

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif
