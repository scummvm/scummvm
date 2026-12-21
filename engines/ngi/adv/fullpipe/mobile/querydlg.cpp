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
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/querydlg.h"

namespace NGI {

namespace Fullpipe {

// CQueryDlg::CQueryDlg (19AB10)
QueryDlgController::QueryDlgController(int sceneId) : FPGuiController(sceneId) {
}

// CQueryDlg::Init (19AB40)
bool QueryDlgController::init(int pictureId) {
	// the only caller is CSaveGameDlg::OnMouseLKeyUp, SC_SAVELOAD is never pushed
	int cancelId;
	if (pictureId == PIC_MEX_BGR) {
		_bgr = _scene->findPictureObjectById(PIC_MEX_BGR, 0);
		if (!_bgr)
			return false;
		_ok = _scene->findPictureObjectById(PIC_MEX_OK, 0);
		if (!_ok)
			return false;
		cancelId = PIC_MEX_CANCEL;
	} else if (pictureId == PIC_MOV_BGR) {
		_bgr = _scene->findPictureObjectById(PIC_MOV_BGR, 0);
		if (!_bgr)
			return false;
		_ok = _scene->findPictureObjectById(PIC_MOV_OK, 0);
		if (!_ok)
			return false;
		cancelId = PIC_MOV_CANCEL;
	} else {
		return false;
	}

	_cancel = _scene->findPictureObjectById(cancelId, 0);
	if (!_cancel)
		return false;

	_result = -1;
	return true;
}

// the visible bit of CVisibleObject +8 is bit 4 of _flags here (D62, D85)
static void setVisible(PictureObject *object, bool visible) {
	if (visible) {
		object->_objectFlags |= 1;
		object->_flags |= 4;
	} else {
		object->_objectFlags &= ~1;
		object->_flags &= ~4;
	}
}

// CQueryDlg::OnHide (19A6F8)
void QueryDlgController::onHide() {
	setVisible(_bgr, false);
	setVisible(_cancel, false);
	setVisible(_ok, false);
}

// CQueryDlg::OnRender (19A714)
void QueryDlgController::onRender(Common::Point scroll) {
	_bgr->render(Common::Point());
	if (_ok->_flags & 4)
		_ok->render(Common::Point());
	if (_cancel->_flags & 4)
		_cancel->render(Common::Point());
}

// CQueryDlg::OnUpdate (19AEA0)
void QueryDlgController::onUpdate(uint32 elapsed) {
	const CursorController *cursor = g_ngi->_inputController;
	const float x = cursor->_hotSceneX;
	const float y = cursor->_hotSceneY;

	setVisible(_ok, _ok->visibleHit(x, y));
	setVisible(_cancel, _cancel->visibleHit(x, y));

	if (_result != -1) {
		g_ngi->popScene();
		if (_bgr->_id == PIC_MEX_BGR && _result == 1)
			g_ngi->quitGame(); // CGame::ExitGame
	}
}

// CQueryDlg::OnMouseLKeyUp (19A96A)
bool QueryDlgController::onMouseLKeyUp(uint32 id, float x, float y) {
	if (_ok->visibleHit(x, y))
		_result = 1;
	else if (_cancel->visibleHit(x, y))
		_result = 0;

	return false;
}

} // End of namespace Fullpipe

} // End of namespace NGI
