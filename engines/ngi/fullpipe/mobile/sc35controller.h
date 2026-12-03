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

#ifndef NGI_FULLPIPE_SC35CONTROLLER_H
#define NGI_FULLPIPE_SC35CONTROLLER_H

#include "common/ptr.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/floaters.h"

namespace NGI {

/** CSc35Controller (lift, hose, flag, flies); sceneHandler35 runs the scene until wired */
class Sc35Controller : public FPController {
public:
	explicit Sc35Controller(int sceneId);
	~Sc35Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void updateScroll() override;

	void onShrink();
	void tryFly();
	void startFlagLeft();
	void startFlagRight();
	void testHose();
	void stopFlow();

private:
	AniObject *_hose = nullptr; // +216: ANI_HOSE
	AniObject *_bellows = nullptr; // +220: ANI_PUZODUV
	AniObject *_flag = nullptr; // +224: ANI_FLAG
	int _flyTimer = 0; // +228: ms since the last flies
	int _flowTimer = 0; // +232: updates until the tap is turned off
	Common::ScopedPtr<FlyPack> _flyPack; // +236
	bool _flagStarts = false; // +240: the flag waves
	bool _flagStops = false; // +241: the flag has to stop
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC35CONTROLLER_H
