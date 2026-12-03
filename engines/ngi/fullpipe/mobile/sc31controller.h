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

#ifndef NGI_FULLPIPE_SC31CONTROLLER_H
#define NGI_FULLPIPE_SC31CONTROLLER_H

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

/** CSc31Controller (cactus, pull switch); sceneHandler31 runs the scene until wired */
class Sc31Controller : public FPController {
public:
	explicit Sc31Controller(int sceneId);
	~Sc31Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	void doTestCactus(MessageQueue *queue);

private:
	AniObject *_cactus = nullptr; // +216: ANI_CACTUS_31
	AniObject *_plusMinus = nullptr; // +220: ANI_PLUSMINUS (copy 3)
	int _chantTimer = 0; // +224: updates until the chanting starts again
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC31CONTROLLER_H
