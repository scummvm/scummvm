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

#ifndef NGI_FULLPIPE_SC38CONTROLLER_H
#define NGI_FULLPIPE_SC38CONTROLLER_H

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

/** CSc38Controller: the lift floor with the domino gang */
class Sc38Controller : public FPController {
public:
	explicit Sc38Controller(int sceneId);

	void cleanXml() override;
	bool canSwipeMan(float x, float y) override;
	void checkTutorial() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	void countBehavior(uint32 elapsed);
	void onHmrKick();
	void onPostHmrKick();
	void onDrink();
	void onPropose();
	void onHand();
	void onTryTakeBottle();
	void testBottle();

private:
	/** same as the counters: last queue of a character, how often it came, the next one */
	struct Chatter {
		int _counter = 0; // the milliseconds the character is idle
		int _lastQueue = 0;
		int _repeats = 0;
	};

	/** +216: the seconds since the scene was shown while a tutorial waits, -1 when none */
	float _tutorialTime = -1;
	/** +220: the next tutorial of the scene */
	Common::String _tutorial;
	AniObject *_boss = nullptr; // +224: ANI_GLAVAR
	AniObject *_tally = nullptr; // +228: ANI_DYLDA
	AniObject *_shorty = nullptr; // +232: ANI_MALYSH
	AniObject *_domino0 = nullptr; // +236: ANI_DOMINO38
	AniObject *_domino1 = nullptr; // +240: ANI_DOMINO38, the copy 1
	AniObject *_dominos = nullptr; // +244: ANI_DOMINOS
	AniObject *_bottle = nullptr; // +248: ANI_BOTTLE38
	Chatter _bossChatter; // +252, +256, +260
	Chatter _tallyChatter; // +264, +268, +272
	Chatter _shortyChatter; // +276, +280, +284
	bool _bossWaits = false; // +288: MSG_SC38_TAKEDOMINO

	/** the start of the same idle queue is limited to two times in a row (CountBehavior) */
	bool repeatsAllowed(Chatter &chatter, int queueId);
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC38CONTROLLER_H
