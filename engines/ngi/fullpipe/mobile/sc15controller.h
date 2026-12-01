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

#ifndef NGI_FULLPIPE_SC15CONTROLLER_H
#define NGI_FULLPIPE_SC15CONTROLLER_H

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

class PictureObject;

/** CSc15Controller (lift, grandma, chanting); sceneHandler15 runs the scene until wired */
class Sc15Controller : public FPController {
public:
	explicit Sc15Controller(int sceneId);
	~Sc15Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

private:
	AniObject *_plusMinus = nullptr; // +216: ANI_PLUSMINUS (copy 2)
	PictureObject *_ladder = nullptr; // +220: PIC_SC15_LADDER
	AniObject *_boot = nullptr; // +224: ANI_BOOT_15
	int _chantTimer = 0; // +228: updates until the chanting starts again
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC15CONTROLLER_H
