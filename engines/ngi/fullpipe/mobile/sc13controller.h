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

#ifndef NGI_FULLPIPE_SC13CONTROLLER_H
#define NGI_FULLPIPE_SC13CONTROLLER_H

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

/** CSc13Controller (guard, bridge, whirligig, gum); sceneHandler13 runs the scene until wired */
class Sc13Controller : public FPController {
public:
	explicit Sc13Controller(int sceneId);
	~Sc13Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	int getCursorType(float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void updateScroll() override;
	void onUpdate(uint32 elapsed) override;

	void enableSwitchToL(bool enable);
	void enableSwitchToR(bool enable);
	void doShowGum();
	void doEatGum();
	void doPluuGum();
	void doUneatGum();
	void testOpening();
	void doCloseBridge();
	void testClosing();
	void doOpenBridge();
	void doOpenFast();
	void doCloseFast();
	void doUpdateBridge();
	void doStopWhirlgig();
	void doStartWhirlgig();

private:
	AniObject *_guard = nullptr; // +216: ANI_STOROZH
	AniObject *_whirligig = nullptr; // +220: ANI_WHIRLGIG_13
	AniObject *_handleR = nullptr; // +224: ANI_HANDLE_R
	AniObject *_handleL = nullptr; // +228: ANI_HANDLE_L
	AniObject *_bridge = nullptr; // +232: ANI_BRIDGE
	bool _heroLeft = true; // +240: the hero is left of x 1022
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC13CONTROLLER_H
