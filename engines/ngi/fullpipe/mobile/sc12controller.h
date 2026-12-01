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

#ifndef NGI_FULLPIPE_SC12CONTROLLER_H
#define NGI_FULLPIPE_SC12CONTROLLER_H

#include "common/ptr.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/floaters.h"

namespace NGI {

/** CSc12Controller (the elephant girl and the fly); sceneHandler12 runs the scene until wired */
class Sc12Controller : public FPController {
public:
	explicit Sc12Controller(int sceneId);
	~Sc12Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	void startFly();

private:
	Common::ScopedPtr<FlyPack> _flyPack; // +216
	bool _flyPending = false; // +220: a fly has to start when the timer is over
	int _flyTimer = 0; // +224: the milliseconds until the fly starts
	AniObject *_elephant = nullptr; // +228: ANI_SLONIK
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC12CONTROLLER_H
