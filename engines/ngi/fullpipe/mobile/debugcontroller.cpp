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

#include "ngi/ngi.h"
#include "ngi/scene.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/debugcontroller.h"

namespace NGI {

// CDebugController::CDebugController (197A74)
DebugController::DebugController(int sceneId) : ISceneController(sceneId) {
}

// CDebugController::OnShow (197A00)
void DebugController::onShow() {
	_selector = _scene->findPictureObjectById(PIC_SCD_SEL, 0);
	_selector->_z = 100.0f;
	for (uint i = 0; i < _scene->_pictureObjects.size(); i++)
		_scene->_pictureObjects[i]->_hitAlpha = 0;
}

// CDebugController::OnKeyUp (197A34): T tests the unloading of the render resources
void DebugController::onKeyUp(uint32 key) {
	if (key == 84)
		warning("STUB/untested: CRender::TestResources (CDebugController::OnKeyUp): the render resources are not ported");
}

// CDebugController::GetSelection (197A98): the pictures are a map by id | copy << 16
PictureObject *DebugController::getSelection(float x, float y) const {
	if (!_scene)
		return nullptr;
	PictureObject *selection = nullptr;
	uint32 selectionKey = 0;
	for (uint i = 0; i < _scene->_pictureObjects.size(); i++) {
		PictureObject *picture = _scene->_pictureObjects[i];
		const uint32 key = static_cast<uint16>(picture->_id) | (static_cast<uint32>(static_cast<uint16>(picture->_copyId)) << 16);
		if ((!selection || key < selectionKey) && picture->visibleHit(x, y) && picture->_id != static_cast<int16>(PIC_SCD_BGR)) {
			selection = picture;
			selectionKey = key;
		}
	}
	return selection;
}

// CDebugController::OnMouseMove (197AE4)
bool DebugController::onMouseMove(uint32 id, float x, float y) {
	PictureObject *selection = getSelection(x, y);
	if (selection) {
		_selector->_flags |= 4;
		_selector->setTopLeftF(selection->_x, selection->_y);
		return true;
	}
	_selector->_flags &= ~4;
	return false;
}

// CDebugController::GetCursorType (197B2E)
int DebugController::getCursorType(float x, float y) {
	return getSelection(x, y) ? 1 : -1;
}

} // End of namespace NGI
