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

#ifndef NGI_FULLPIPE_SC28CONTROLLER_H
#define NGI_FULLPIPE_SC28CONTROLLER_H

#include "common/ptr.h"

#include "ngi/adv/fullpipe/mobile/fpcontroller.h"
#include "ngi/adv/fullpipe/floaters.h"
#include "ngi/adv/fullpipe/mobile/highlight.h"

namespace NGI {

class Interact;
class PictureObject;

namespace Fullpipe {


/** CSc28Controller (lift cabins, flies) */
class Sc28Controller : public FPController {
public:
	explicit Sc28Controller(int sceneId);
	~Sc28Controller() override;

	void onSceneInit() override;
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void updateScroll() override;

	void doStartWork1();
	void doShowAfter1();
	void tryFlies();
	void doEnterLift6();
	void doEnterLift5();
	void doEnterLift4();
	void doEnterLift3();
	void doEnterLift2();
	void doEnterLift1();
	void doEnterLift0();
	void tryVtorpers();
	void onClickLift(uint lift);
	void makeFaces(MessageQueue *queue);

private:
	PictureObject *_pictureToHide = nullptr; // +216: hidden by the next update
	PictureObject *_pictureToShow = nullptr; // +220: shown by the next update
	AniObject *_potion = nullptr; // +224: ANI_INV_POT
	Interact *_potionInteraction = nullptr; // +228: INT_151_1
	bool _flyPending = true; // +232: TryFlies adds the flies
	bool _vtorpersLeft = true; // +233: the side of the second face group
	bool _headLeft = false; // +234: the side of the first face
	bool _secondGroup = false; // +235: the next TryVtorpers makes the group
	bool _lift6Inside = false; // +236: the hero is in the cabin of lift 6
	Common::ScopedPtr<FlyPack> _flyPack; // +240
	int _timer = -1; // +244: milliseconds since MSG_SC28_START_TIME, -1 stopped
	int _timerLimit = 2000; // +248: the queue QU_SC28_LIFT0_FINISH runs when the timer reaches it
	Common::ScopedPtr<Highlight> _highlight; // +252: PIC_POT_SEL
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC28CONTROLLER_H
