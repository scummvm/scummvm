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
#include "ngi/xmlnode.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/querydlg.h"
#include "ngi/fullpipe/mobile/savegamedlg.h"
#include "ngi/fullpipe/mobile/settings.h"

namespace NGI {

// CSaveGameDlg::CSaveGameDlg (19A9A0)
SaveGameDlgController::SaveGameDlgController(int sceneId) : FPGuiController(sceneId) {
}

// CSaveGameDlg::Init (19C308)
bool SaveGameDlgController::init(bool saving) {
	warning("STUB/untested: CSaveGameDlg::Init: the scene SC_SAVELOAD is not in the data");

	_items.clear();
	_digitsD.clear();
	_digitsL.clear();
	_isSaving = saving;

	int emptyLId;
	if (saving) {
		_bgr = _scene->findPictureObjectById(PIC_MSV_BGR, 0);
		_okD = _scene->findPictureObjectById(PIC_MSV_OK_D, 0);
		_okL = _scene->findPictureObjectById(PIC_MSV_OK_L, 0);
		_cancelD = _scene->findPictureObjectById(PIC_MSV_CANCEL_D, 0);
		_cancelL = _scene->findPictureObjectById(PIC_MSV_CANCEL_L, 0);
		_emptyD = _scene->findPictureObjectById(PIC_MSV_EMPTY_D, 0);
		emptyLId = PIC_MSV_EMPTY_L;
	} else {
		_bgr = _scene->findPictureObjectById(PIC_MLD_BGR, 0);
		_okD = _scene->findPictureObjectById(PIC_MLD_OK_D, 0);
		_okL = _scene->findPictureObjectById(PIC_MLD_OK_L, 0);
		_cancelD = _scene->findPictureObjectById(PIC_MLD_CANCEL_D, 0);
		_cancelL = _scene->findPictureObjectById(PIC_MLD_CANCEL_L, 0);
		_emptyD = _scene->findPictureObjectById(PIC_MSV_EMPTY_D, 0);
		emptyLId = PIC_MSV_EMPTY_D;
	}
	_emptyL = _scene->findPictureObjectById(emptyLId, 0);
	_fullD = _scene->findPictureObjectById(PIC_MSV_FULL_D, 0);
	_fullL = _scene->findPictureObjectById(PIC_MSV_FULL_L, 0);
	_selected = -1;

	// the digits 0 to 9, then ':', '.' and ' '
	static const int digitsD[13] = {
		PIC_MSV_0_D, PIC_MSV_1_D, PIC_MSV_2_D, PIC_MSV_3_D, PIC_MSV_4_D, PIC_MSV_5_D, PIC_MSV_6_D,
		PIC_MSV_7_D, PIC_MSV_8_D, PIC_MSV_9_D, PIC_MSV_DOTS_D, PIC_MSV_DOT_D, PIC_MSV_SPACE_D
	};
	static const int digitsL[13] = {
		PIC_MSV_0_L, PIC_MSV_1_L, PIC_MSV_2_L, PIC_MSV_3_L, PIC_MSV_4_L, PIC_MSV_5_L, PIC_MSV_6_L,
		PIC_MSV_7_L, PIC_MSV_8_L, PIC_MSV_9_L, PIC_MSV_DOTS_L, PIC_MSV_DOT_L, PIC_MSV_SPACE_L
	};
	for (int i = 0; i < 13; i++) {
		_digitsD.push_back(_scene->findPictureObjectById(digitsD[i], 0));
		_digitsL.push_back(_scene->findPictureObjectById(digitsL[i], 0));
	}

	const Vector2 bgrPos = _bgr->getPositionF();
	const int centerX = static_cast<int>(bgrPos.x + _bgr->getSizeF().x * 0.5f);
	int y = static_cast<int>(bgrPos.y) + 90;

	for (int i = 0; i < 7; i++) {
		Item item;
		if (!printTime(i, item))
			item.empty = true;

		int width;
		if (item.empty) {
			width = static_cast<int>(_emptyD->getSizeF().x);
		} else {
			width = 0;
			for (int k = 0; k < 16; k++)
				width += static_cast<int>(_digitsD[item.digits[k]]->getSizeF().x) + 2;
		}

		item.left = centerX - width / 2;
		item.right = centerX + width / 2;
		item.top = y;
		item.bottom = y + static_cast<int>(_emptyD->getSizeF().y);
		_items.push_back(item);
		y = item.bottom + 3;
	}

	return true;
}

// CSaveGameDlg::DoModal (19A9F4)
bool SaveGameDlgController::doModal(Scene *scene) {
	warning("STUB/untested: CSaveGameDlg::DoModal: nothing pushes SC_SAVELOAD");

	_menuScene = scene;
	_selected = -1;
	return true;
}

// CSaveGameDlg::GetRetVal (19AA00)
Common::String SaveGameDlgController::getRetVal() const {
	// the original builds a std::string from a null char pointer without a choice
	if (_selected <= 0)
		return Common::String();

	return _items[_selected - 1].name;
}

// CSaveGameDlg::PrintTime (19B840)
bool SaveGameDlgController::printTime(int index, Item &item) const {
	const Common::String time = g_ngi->settings().getTimeForSave(index);
	if (time.empty())
		return false;

	// "YYYY_MM_DD_HH_MM"; a part that is missing reads as 0 (the original reads past the vector)
	const Common::Array<Common::String> parts = ppSplit(time, '_');
	int part[5];
	for (int i = 0; i < 5; i++)
		part[i] = static_cast<uint>(i) < parts.size() ? atoi(parts[i].c_str()) : 0;

	// the original writes bytes at +257 (the digits of the day, month, year, hour, minute)
	byte *d = item.digits;
	d[0] = part[2] / 10;
	d[1] = part[2] - 10 * d[0];
	d[2] = 11;
	d[3] = part[1] / 10;
	d[4] = part[1] - 10 * d[3];
	d[5] = 11;
	d[6] = part[0] / 1000;
	d[7] = (part[0] - 1000 * d[6]) / 100;
	d[8] = (part[0] - 1000 * d[6] - 100 * d[7]) / 10;
	d[9] = 24 * d[6] - 100 * d[7] - 10 * d[8] + part[0]; // the last digit, as the byte arithmetic of the original
	d[10] = 12;
	d[11] = part[3] / 10;
	d[12] = part[3] - 10 * d[11];
	d[13] = 10;
	d[14] = part[4] / 10;
	d[15] = part[4] - 10 * d[14];
	return true;
}

// CSaveGameDlg::OnKeyUp (19A6DA)
void SaveGameDlgController::onKeyUp(uint32 key) {
	if (key == 4)
		_selected = 0;
}

// CSaveGameDlg::OnMessage (19A7EA)
void SaveGameDlgController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (_queryDlg)
		_queryDlg->onMessage(message, param, queue);
}

// CSaveGameDlg::OnUpdate (19AC50)
void SaveGameDlgController::onUpdate(uint32 elapsed) {
	warning("STUB/untested: CSaveGameDlg::OnUpdate");

	Settings &settings = g_ngi->settings();

	if (!_queryDlg) {
		if (_selected == 0) {
			g_ngi->popScene();
			return;
		}
		if (_selected <= 0)
			return;

		if (!_isSaving) {
			settings.setCurPlayer(_selected - 1);
			settings.load();
			// the load may have emptied the stack
			if (g_ngi->_sceneStack.size() < 2)
				return;
			g_ngi->popScene();
			return;
		}
	} else {
		if (_queryDlg->getRetVal() == 0)
			_selected = -1;
		_queryDlg = nullptr;
		if (_selected <= 0)
			return;
		settings.deletePlayer(_selected - 1);
	}

	settings.setCurPlayer(_selected - 1);
	settings.save();
	g_ngi->popScene();
}

// CSaveGameDlg::OnMouseLKeyUp (19AD20)
bool SaveGameDlgController::onMouseLKeyUp(uint32 id, float x, float y) {
	warning("STUB/untested: CSaveGameDlg::OnMouseLKeyUp");

	for (uint i = 0; i < _items.size(); i++) {
		const Item &item = _items[i];
		const bool inside = x >= static_cast<float>(item.left) && x <= static_cast<float>(item.right) &&
			y >= static_cast<float>(item.top) && y <= static_cast<float>(item.bottom);

		if (_isSaving) {
			if (!inside)
				continue;

			_selected = i + 1;
			if (!item.empty) {
				Scene *query = g_ngi->findScene(SC_YESNO);
				if (!query) // the original reads the controller of a scene that is not there
					return true;
				_queryDlg = static_cast<QueryDlgController *>(query->_controller.get());
				_queryDlg->init(PIC_MOV_BGR);
				g_ngi->pushScene(SC_YESNO);
			}
			break;
		}

		if (!item.empty && inside) {
			_selected = i + 1;
			break;
		}
	}

	if (_cancelL->visibleHit(x, y))
		_selected = 0;

	return true;
}

// CSaveGameDlg::OnRender (19AF20)
void SaveGameDlgController::onRender(Common::Point scroll) {
	if (_menuScene)
		_menuScene->render();

	_bgr->render(scroll);

	// function statics of the original: the cursor stays where it was while the question is shown
	static float cursorX = 0.0f;
	static float cursorY = 0.0f;
	if (!_queryDlg) {
		cursorX = g_ngi->_inputController->_hotSceneX;
		cursorY = g_ngi->_inputController->_hotSceneY;
	}

	for (uint i = 0; i < _items.size(); i++) {
		const Item &item = _items[i];
		const float top = static_cast<float>(item.top);
		const bool hover = cursorX >= static_cast<float>(item.left) && cursorX <= static_cast<float>(item.right) &&
			cursorY >= top && cursorY <= static_cast<float>(item.bottom);

		if (item.empty) {
			PictureObject *empty = hover ? _emptyL : _emptyD;
			empty->setPositionF(static_cast<float>(item.left), top);
			empty->render(Common::Point());
			continue;
		}

		// position and picture come from the list of the state, the width always from the D list
		const Common::Array<PictureObject *> &digits = hover ? _digitsL : _digitsD;
		int x = item.left;
		for (int k = 0; k < 16; k++) {
			PictureObject *digit = digits[item.digits[k]];
			digit->setPositionF(static_cast<float>(x + 1), top);
			digit->render(Common::Point());
			x += static_cast<int>(_digitsD[item.digits[k]]->getSizeF().x) + 2;
		}
	}

	if (!_queryDlg) {
		if (_cancelL->visibleHit(cursorX, cursorY))
			_cancelL->render(Common::Point());
		else if (_okL->visibleHit(cursorX, cursorY))
			_okL->render(Common::Point());
	}
}

} // End of namespace NGI
