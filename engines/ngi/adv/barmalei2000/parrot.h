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

#ifndef NGI_BARMALEI2000_PARROT_H
#define NGI_BARMALEI2000_PARROT_H

#include "common/rect.h"

#include "ngi/ngi.h"

namespace NGI {

namespace Barmalei {

class Core;

}

namespace Barmalei2000 {

/** The parrot of Barmaley Returns that follows the hero (42C980..42F600) */
class Parrot {
public:
	explicit Parrot(Barmalei::Core &game);
	virtual ~Parrot() {}

	/** Parrot_start (42C980): the parrot with the id stands at the point */
	int start(int depth, int id, int x, int y);
	/** Parrot_release (42CAE0) */
	void release();
	/** Parrot_attach (42CB10) */
	void attach();
	/** Parrot_leave (42F040): the parrot takes off */
	void leave();
	/** Parrot_onMovementEnd (42CE10): the message 1012 of the parrot; true for 1037 and 1038 */
	bool onMovementEnd(Message *message);
	/** Parrot_forceMovement (42EEB0): the parrot starts the movement from its first statics */
	void forceMovement(int movementId);
	/** Parrot_reactQueue (42F390): the parrot reacts to something at x */
	void reactQueue(int x, int value);
	/** Parrot_setMode (42EFB0) */
	void setMode(int mode);
	/** Parrot_setSpeechList (42F220): the sounds it says, the gate of the sounds (0 = not allowed) */
	void setSpeechList(int count, const uint16 *ids, const int *gate);
	/** Parrot_chooseSpeechSet (42F500): the list of the part of the game */
	void chooseSpeechSet(bool progress, bool other);
	/** Parrot_playNextSpeech (42CB50): the sound that it says and the times its movement repeats;
	 *  the animation for the repeat count is the parrot when none is given */
	int playNextSpeech(uint16 &soundId, int movementId, AniObject *ani = nullptr);

	/** The one-line setters 42EE70 to 42F370 */
	void setRightLimit(int value) { _rightLimit = value; }
	void setLeftLimit(int value) { _leftLimit = value; }
	void setRightEdgeFree(int value) { _rightEdgeFree = value; }
	void setLeftEdgeFree(int value) { _leftEdgeFree = value; }
	void setFollowDistance(int value) { _followDist = value; }
	void setSpeechFlags(int value) { _speechFlags = value; }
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
	int hoverOffset() const { return _hoverOffset; }
	int followDistance() const { return _followDist; }
	int leftLimit() const { return _leftLimit; }
	int rightLimit() const { return _rightLimit; }
	int leftEdgeFree() const { return _leftEdgeFree; }
	int rightEdgeFree() const { return _rightEdgeFree; }
	int speechFlags() const { return _speechFlags; }
	int altPose() const { return _altPose; }

protected:
	enum {
		kSpeechMax = 17
	};

	/** The effects on the animation and the dice: separate calls so that a test can record them */
	virtual int rollDice();
	virtual void startMovement(AniObject *ani, int movementId);
	virtual void stepMove(AniObject *ani, int stepX, int stepY);
	virtual void setStatic(AniObject *ani, int staticsId);
	virtual void setPosition(AniObject *ani, int x, int y);
	virtual void placeAt(AniObject *ani, int x, int y, int movementId);
	virtual void updateAni(AniObject *ani);
	virtual void runQueue(AniObject *ani, MessageQueue *queue);
	/** The copy of a queue of the library scene (Project_getSceneById 429, Scene_findMessageQueue) */
	virtual MessageQueue *libraryQueue(int queueId, int flag);
	/** Sound_getDurationMs of the sound, -1 without one */
	virtual int soundDuration(int soundId);
	/** HeroTable_anyEnabled: a hero is talking */
	virtual bool heroSpeaks();
	/** heroGroup_fadeOut */
	virtual void fadeOut(int aniId);
	/** The message goes to the handler of the stage */
	virtual void post(Message *message);

	/** Parrot_flyInFromLeft (42EC60): the parrot flies in from the left edge, or goes on */
	void flyInFromLeft(int leftward);
	/** The parrot starts the movement (AniObject_startAnim of the parrot) */
	void startAnim(int movementId);
	/** The parrot says the next sound; the result is the repeat count */
	int speak(int speechMovementId);
	/** The parrot rests at its perch, the queue is stopped and the parrot is gone */
	void land();
	/** The queue of the library scene that the parrot plays, on the right or on the left */
	void playLibraryQueue(int queueId);
	bool tooRight(int x, int heroX) const;
	bool tooLeft(int x, int heroX) const;
	Common::Rect view() const;

	Barmalei::Core &_game;

	AniObject *_ani = nullptr;
	int _activated = 0;
	int _mode = 0;
	int _airborne = 0;
	int _leftEdgeFree = 0;
	int _rightEdgeFree = 0;
	int _loopCount = 0;
	int _altPose = 0;
	int _speechCount = 0;
	int _speechIndex = 0;
	int _speechFlags = 0;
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
};

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
