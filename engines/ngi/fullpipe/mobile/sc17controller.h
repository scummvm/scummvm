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

#ifndef NGI_FULLPIPE_SC17CONTROLLER_H
#define NGI_FULLPIPE_SC17CONTROLLER_H

#include "common/ptr.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/floaters.h"

namespace NGI {

/** CSc17Controller (usher's hand, sugar, bottle, fly); sceneHandler17 runs the scene until wired */
class Sc17Controller : public FPController {
public:
	explicit Sc17Controller(int sceneId);
	~Sc17Controller() override;

	void cleanXml() override;
	void checkTutorial() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void updateScroll() override;
	void onUpdate(uint32 elapsed) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	void doShowSugar();
	void doHideSugar();
	void doShowBottle();
	void doTakeSugar();
	void doTestHand();
	void doTestTruba();
	void doDrop();
	void startFly();
	void doFillBottle();

private:
	/** +216: the next tutorial of the scene */
	Common::String _tutorial;
	bool _sugarShown = false; // +220
	int _heroX = 0; // +224: the center of the hero
	bool _handAsks = true; // +228: asks for the coin (hero right of x 410): ASK queue on, cycle off
	AniObject *_hand = nullptr; // +232: ANI_HAND17
	Common::ScopedPtr<FlyPack> _flyPack; // +236
	int _flyTimer = 0; // +240: the milliseconds until the fly starts
	int _flyState = 1; // +244: the state "Муха_17" (1 .. 3)
	bool _flyPending = false; // +248: the fly has to start when the timer is over
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC17CONTROLLER_H
