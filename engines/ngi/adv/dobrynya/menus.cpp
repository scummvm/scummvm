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
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/ui.h"

namespace NGI {

namespace Dobrynya {

// The ids of the authors (gameobj.h)
enum {
	ANI_SC_EXITMENU_ZMEI = 1199,
	MV_SCEXIT_ZMEY_YES = 1200,
	ST_SCEXIT_ZMEY = 1201,
	MV_SCEXIT_ZMEY_TONO = 1202,
	ST_SCEXIT_ZMEY_NO = 1203,
	MV_SCEXIT_ZMEY_NO = 1204,
	MV_SCEXIT_ZMEY_FROMNO = 1205
};

// yesNoDlg_ctor (4226D0)
YesNoDialog::YesNoDialog(int sceneId, int yesId, int noId) {
	_yesId = yesId;
	_noId = noId;
	_hover = 0;
	_serpent = nullptr;
	_scene = g_ngi->findScene(sceneId);

	// the original leaves the serpent unset when the scene is missing
	if (!_scene)
		return;

	addWidget(new HoverButton(_scene, yesId, this));
	addWidget(new HoverButton(_scene, noId, this));

	_serpent = _scene->findAniObjectById(ANI_SC_EXITMENU_ZMEI, -1);
}

// yesNoDlg_handleMessage (422940)
bool YesNoDialog::handleMessage(Command *cmd) {
	if (UiScreen::handleMessage(cmd))
		return true;

	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum == _yesId) {
		_result = _yesId;
		return true;
	}

	if (cmd->_messageNum == _noId) {
		_result = 0;
		return true;
	}

	if (cmd->_messageNum == kMsgHoverOn) {
		if (cmd->_param == _yesId)
			_hover |= 2;
		else if (cmd->_param == _noId)
			_hover |= 1;

		return true;
	}

	if (cmd->_messageNum == kMsgHoverOff) {
		if (cmd->_param == _yesId)
			_hover &= ~2;
		else if (cmd->_param == _noId)
			_hover &= ~1;

		return true;
	}

	return false;
}

// yesNoDlg_init (422A00)
bool YesNoDialog::init(int counterdiff) {
	if (!_serpent)
		return UiScreen::init(counterdiff);

	_serpent->update(counterdiff);

	if (_hover & 1) {
		if (!_serpent->currMovement()) {
			if (_serpent->getStaticsId() == ST_SCEXIT_ZMEY) {
				_serpent->startMovement(MV_SCEXIT_ZMEY_YES, 0, -1);

				return UiScreen::init(counterdiff);
			}

			_serpent->startMovement(MV_SCEXIT_ZMEY_FROMNO, 0, -1);
		}
	} else if (_hover & 2) {
		if (!_serpent->currMovement()) {
			if (_serpent->getStaticsId() == ST_SCEXIT_ZMEY_NO)
				_serpent->startMovement(MV_SCEXIT_ZMEY_NO, 0, -1);
			else
				_serpent->startMovement(MV_SCEXIT_ZMEY_TONO, 0, -1);
		}
	} else if (!_serpent->currMovement() && _serpent->getStaticsId() == ST_SCEXIT_ZMEY_NO) {
		_serpent->startMovement(MV_SCEXIT_ZMEY_FROMNO, 0, -1);
	}

	return UiScreen::init(counterdiff);
}

} // End of namespace Dobrynya

} // End of namespace NGI
