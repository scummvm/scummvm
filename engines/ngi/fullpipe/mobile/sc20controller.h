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

#ifndef NGI_FULLPIPE_SC20CONTROLLER_H
#define NGI_FULLPIPE_SC20CONTROLLER_H

#include "common/ptr.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/floaters.h"

namespace NGI {

/** CSc20Controller (grandma, stool, flies); sceneHandler20 runs the scene until wired */
class Sc20Controller : public FPController {
public:
	explicit Sc20Controller(int sceneId);
	~Sc20Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	void onUpdate(uint32 elapsed) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	void tryFly();
	void updateLockable();

private:
	AniObject *_grandma = nullptr; // +216: ANI_GRANDMA_20
	AniObject *_stool = nullptr; // +220: ANI_STOOL_20
	Common::ScopedPtr<FlyPack> _flyPack; // +224
	int _flyTimer = 0; // +228: the milliseconds until the next fly
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC20CONTROLLER_H
