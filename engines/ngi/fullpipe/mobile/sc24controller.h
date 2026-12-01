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

#ifndef NGI_FULLPIPE_SC24CONTROLLER_H
#define NGI_FULLPIPE_SC24CONTROLLER_H

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

/** CSc24Controller (pool, water, jet, drop); sceneHandler24 runs the scene until wired */
class Sc24Controller : public FPController {
public:
	explicit Sc24Controller(int sceneId);
	~Sc24Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

private:
	AniObject *_water = nullptr; // +216: ANI_WATER24
	AniObject *_jet = nullptr; // +220: ANI_JET24
	AniObject *_drop = nullptr; // +224: ANI_DROP_24
	bool _poolFilled = true; // +228: the pool is full or more
	bool _waterLowers = false; // +229: the water flows in the lower position
	bool _jetFlows = true; // +230
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC24CONTROLLER_H
