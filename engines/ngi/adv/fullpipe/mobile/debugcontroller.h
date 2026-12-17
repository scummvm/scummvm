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

#ifndef NGI_FULLPIPE_DEBUGCONTROLLER_H
#define NGI_FULLPIPE_DEBUGCONTROLLER_H

#include "ngi/scenecontroller.h"

namespace NGI {

class PictureObject;

namespace Fullpipe {


/** CDebugController (0x10 bytes): SC_DBGMENU, the list of scenes; no CFPController */
class DebugController : public ISceneController {
public:
	/** CDebugController::CDebugController (197A74) */
	explicit DebugController(int sceneId);

	/** CDebugController::OnShow (197A00) */
	void onShow() override;
	/** CDebugController::OnKeyUp (197A34) */
	void onKeyUp(uint32 key) override;
	/** CDebugController::OnMouseLKeyUp (1979B8): nothing, the interaction of the picture starts */
	bool onMouseLKeyUp(uint32 id, float x, float y) override { return false; }
	/** CDebugController::OnMouseMove (197AE4): the selector goes to the picture under the pointer */
	bool onMouseMove(uint32 id, float x, float y) override;
	/** CDebugController::GetCursorType (197B2E) */
	int getCursorType(float x, float y) override;

private:
	/** CDebugController::GetSelection (197A98): the first picture under the point */
	PictureObject *getSelection(float x, float y) const;

	PictureObject *_selector = nullptr; // +12
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif
