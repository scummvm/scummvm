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

#ifndef NGI_FULLPIPE_CREDITSCONTROLLER_H
#define NGI_FULLPIPE_CREDITSCONTROLLER_H

#include "common/array.h"

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

class MessageQueue;
class PictureObject;

namespace Fullpipe {


/** CCreditsController (0x40 bytes): SC_TITLES, the pictures of the credits move up the screen */
class CreditsController : public FPGuiController {
public:
	/** CCreditsController::CCreditsController (198BFC) */
	explicit CreditsController(int sceneId);

	void onShow() override;
	void onHide() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	void onKeyUp(uint32 key) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void executeUserCmd(Command *cmd, MessageQueue *queue) override;
	bool updateUserCmd(Command *cmd, uint32 elapsed) override;

private:
	/** QueueMainMenu (198F14), ExitToMainMenu (1990B0) */
	void layoutPictures();
	void queueMainMenu();
	void exitToMainMenu(bool leave);

	Common::Array<PictureObject *> _pictures; // +16: the four pictures of the credits, one under the other
	Common::Array<PictureObject *> _hidden; // +28: shown by OnHide and OnRender, nothing fills it
	MessageQueue *_queue = nullptr; // +40
	bool _onScreen = true; // +44: a picture is on the screen
	bool _flag45 = false; // +45
	float _y = 459.0f; // +48: the top of the first picture
	float _target = 0; // +52: _y when the last picture has left
	float _speed = 0; // +56: ms to pixels, negative goes up
	float _x = 0; // +60
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_CREDITSCONTROLLER_H
