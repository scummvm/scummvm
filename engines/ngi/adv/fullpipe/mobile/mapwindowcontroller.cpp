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

#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/mobile/arcadeinterface.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/map.h"
#include "ngi/adv/fullpipe/mobile/mapwindowcontroller.h"
#include "ngi/adv/fullpipe/objectnames.h"
#include "ngi/adv/fullpipe/mobile/tutorialmanager.h"

namespace NGI {

namespace Fullpipe {

namespace {

// CGame::SetScene(sceneId, entranceId)
void setScene(int sceneId, int entranceId) {
	g_ngi->_gameLoader->preloadScene(sceneId, entranceId);
}

// CStateManager::GetState(object) == the state
bool hasState(const char *object, const char *state) {
	return g_ngi->getState(object) == state;
}

} // End of anonymous namespace

// CMapWindow::CMapWindow (1563E0)
MapWindowController::MapWindowController(int sceneId) : FPGuiController(sceneId) {
}

// CMapWindow::CleanXml (155F40)
void MapWindowController::cleanXml() {
	_tutorial = "TUTORIAL_USE_MAP";
}

// CMapWindow::GetSceneId (156470): word_2D4F54, pictures from PIC_MAP_S01 (5223) on
int MapWindowController::getSceneId(int pictureId) const {
	static const int16 scenes[40] = {
		SC_1, SC_2, SC_3, SC_4, SC_5, SC_6, SC_7, SC_9, SC_8, SC_10,
		SC_11, SC_12, SC_13, SC_14, SC_15, SC_16, SC_17, SC_18, SC_20, SC_21,
		SC_22, SC_23, SC_23, SC_24, SC_25, SC_26, SC_27, SC_28, SC_29, SC_30,
		SC_31, SC_31, SC_32, SC_32, SC_33, SC_34, SC_35, SC_36, SC_37, SC_38
	};
	const uint index = pictureId - PIC_MAP_S01;
	if (index < ARRAYSIZE(scenes))
		return scenes[index];
	return 0;
}

// CMapWindow::GetCurrentScene (156680): SC_18 and SC_19 share a picture, the last scene uses 38's
PictureObject *MapWindowController::getCurrentScene() const {
	int pictureId;
	switch (g_ngi->getSceneInStack(0)->_sceneId) {
	case SC_1:
		pictureId = PIC_MAP_S01;
		break;
	case SC_2:
		pictureId = PIC_MAP_S02;
		break;
	case SC_3:
		pictureId = PIC_MAP_S03;
		break;
	case SC_4:
		pictureId = PIC_MAP_S04;
		break;
	case SC_5:
		pictureId = PIC_MAP_S05;
		break;
	case SC_6:
		pictureId = PIC_MAP_S06;
		break;
	case SC_7:
		pictureId = PIC_MAP_S07;
		break;
	case SC_8:
		pictureId = PIC_MAP_S08;
		break;
	case SC_9:
		pictureId = PIC_MAP_S09;
		break;
	case SC_10:
		pictureId = PIC_MAP_S10;
		break;
	case SC_11:
		pictureId = PIC_MAP_S11;
		break;
	case SC_12:
		pictureId = PIC_MAP_S12;
		break;
	case SC_13:
		pictureId = PIC_MAP_S13;
		break;
	case SC_14:
		pictureId = PIC_MAP_S14;
		break;
	case SC_15:
		pictureId = PIC_MAP_S15;
		break;
	case SC_16:
		pictureId = PIC_MAP_S16;
		break;
	case SC_17:
		pictureId = PIC_MAP_S17;
		break;
	case SC_18:
	case SC_19:
		pictureId = PIC_MAP_S1819;
		break;
	case SC_20:
		pictureId = PIC_MAP_S20;
		break;
	case SC_21:
		pictureId = PIC_MAP_S21;
		break;
	case SC_22:
		pictureId = PIC_MAP_S22;
		break;
	case SC_23:
		pictureId = PIC_MAP_S23_1;
		break;
	case SC_24:
		pictureId = PIC_MAP_S24;
		break;
	case SC_25:
		pictureId = PIC_MAP_S25;
		break;
	case SC_26:
		pictureId = PIC_MAP_S26;
		break;
	case SC_27:
		pictureId = PIC_MAP_S27;
		break;
	case SC_28:
		pictureId = PIC_MAP_S28;
		break;
	case SC_29:
		pictureId = PIC_MAP_S29;
		break;
	case SC_30:
		pictureId = PIC_MAP_S30;
		break;
	case SC_31:
		pictureId = PIC_MAP_S31_1;
		break;
	case SC_32:
		pictureId = PIC_MAP_S32_1;
		break;
	case SC_33:
		pictureId = PIC_MAP_S33;
		break;
	case SC_34:
		pictureId = PIC_MAP_S34;
		break;
	case SC_35:
		pictureId = PIC_MAP_S35;
		break;
	case SC_36:
		pictureId = PIC_MAP_S36;
		break;
	case SC_37:
		pictureId = PIC_MAP_S37;
		break;
	case SC_38:
	case SC_FINAL1:
		pictureId = PIC_MAP_S38;
		break;
	default:
		return nullptr;
	}
	return _scene->findPictureObjectById(pictureId, 0);
}

// CMapWindow::GetEntrId (156990): scenes 13 and 25 depend on the scene below, 29 on its left pipe
int MapWindowController::getEntrId(int pictureId) const {
	const int below = g_ngi->getSceneInStack(0)->_sceneId;
	switch (pictureId) {
	case PIC_MAP_S01:
	case PIC_MAP_S08:
	case PIC_MAP_S12:
	case PIC_MAP_S14:
	case PIC_MAP_S20:
	case PIC_MAP_S28:
	case PIC_MAP_S30:
	case PIC_MAP_S31_1:
	case PIC_MAP_S31_2:
	case PIC_MAP_S32_1:
	case PIC_MAP_S32_2:
	case PIC_MAP_S36:
	case PIC_MAP_S37:
		return TrubaRight;
	case PIC_MAP_S02:
	case PIC_MAP_S03:
	case PIC_MAP_S04:
	case PIC_MAP_S05:
	case PIC_MAP_S07:
	case PIC_MAP_S09:
	case PIC_MAP_S10:
	case PIC_MAP_S11:
	case PIC_MAP_S16:
	case PIC_MAP_S1819:
	case PIC_MAP_S21:
	case PIC_MAP_S27:
	case PIC_MAP_S33:
	case PIC_MAP_S35:
		return TrubaLeft;
	case PIC_MAP_S06:
	case PIC_MAP_S15:
	case PIC_MAP_S17:
	case PIC_MAP_S26:
	case PIC_MAP_S34:
		return TrubaUp;
	case PIC_MAP_S13:
		if (below == SC_11)
			return TrubaUp;
		return TrubaLeft;
	case PIC_MAP_S22:
	case PIC_MAP_S23_1:
	case PIC_MAP_S23_2:
	case PIC_MAP_S24:
		return TrubaDown;
	case PIC_MAP_S25:
		if (below != SC_27)
			return TrubaUp;
		return TrubaRight;
	case PIC_MAP_S29:
		if (hasState(sO_LeftPipe_29, sO_IsOpened))
			return TrubaLeft;
		return TrubaUp;
	case PIC_MAP_S38:
		return TrubaUp1;
	default:
		return 0;
	}
}

// CMapWindow::GetVisibleCount (156AA0)
int MapWindowController::getVisibleCount() const {
	Map *map = g_ngi->_map.get();
	int count = 0;
	for (int i = 0; i < map->getNumItems(); i++)
		count += map->getObjState(i) == 1;
	return count;
}

// CMapWindow::BlockScenes (156AD0): needs the hero in the scene
void MapWindowController::blockScenes() {
	Scene *below = g_ngi->getSceneInStack(0);
	if (!below)
		return;
	if (!below->findAniObjectById(ANI_MAN, 0))
		return;

	Map *map = g_ngi->_map.get();
	const int sceneId = below->_sceneId;
	const int count = map->getNumItems();

	if (sceneId == SC_27) {
		for (int i = 0; i < count; i++) {
			const int objectId = map->getObjId(i);
			const int scene = getSceneId(objectId);
			map->setDontEnter(objectId, !(scene == SC_25 || scene == SC_27));
		}
		return;
	}

	if (sceneId == SC_25) {
		bool block = false;
		if (hasState(sO_Pool, sO_HalfFull) || hasState(sO_Pool, sO_Empty))
			block = _blockAll;
		if (block) {
			for (int i = 0; i < count; i++) {
				const int objectId = map->getObjId(i);
				map->setDontEnter(objectId, getSceneId(objectId) != SC_25);
			}
			return;
		}
	}

	if (sceneId == SC_25) {
		bool halfFull = false;
		if (hasState(sO_Pool, sO_HalfFull))
			halfFull = !_blockAll;
		if (halfFull) {
			for (int i = 0; i < count; i++) {
				const int objectId = map->getObjId(i);
				map->setDontEnter(objectId, getSceneId(objectId) == SC_27);
			}
			return;
		}
	}

	if (sceneId == SC_13 && map->getFirstEnterToSc13() == 1) {
		for (int i = 0; i < count; i++) {
			const int objectId = map->getObjId(i);
			map->setDontEnter(objectId, getSceneId(objectId) != SC_13);
		}
	} else if (hasState(sO_Pool, sO_Full) || hasState(sO_Pool, sO_Overfull)) {
		for (int i = 0; i < count; i++) {
			const int objectId = map->getObjId(i);
			const int scene = getSceneId(objectId);
			map->setDontEnter(objectId, scene == SC_25 || scene == SC_27);
		}
	} else {
		for (int i = 0; i < count; i++) {
			const int objectId = map->getObjId(i);
			map->setDontEnter(objectId, getSceneId(objectId) == SC_27);
		}
	}
}

// CMapWindow::UnblockAllScenes (156EDC)
void MapWindowController::unblockAllScenes() {
	Map *map = g_ngi->_map.get();
	for (int i = 0; i < map->getNumItems(); i++)
		map->setDontEnter(map->getObjId(i), false);
}

// CMapWindow::SetScroll (156FB4): stays inside the scene unless the wide bars are shown
void MapWindowController::setScroll(float x, float y) {
	_scrollY = y;
	_scrollX = x;
	_scene->_x = x;
	_scene->_y = y;
	if (g_ngi->_render._widescreen)
		return;

	const Render &render = g_ngi->_render;
	if (_scene->_x < render._offsetX)
		_scene->_x = render._offsetX;
	if (_scene->_y < render._offsetY)
		_scene->_y = render._offsetY;
	// the sizes are converted as unsigned, as the original does
	const float maxX = static_cast<float>(static_cast<uint32>(_scene->_dims.x - render._width)) - render._offsetX;
	if (_scene->_x > maxX)
		_scene->_x = maxX;
	const float maxY = static_cast<float>(static_cast<uint32>(_scene->_dims.y - render._height)) - render._offsetY;
	if (_scene->_y > maxY)
		_scene->_y = maxY;
}

// CMapWindow::CheckTutorial (1570D4)
void MapWindowController::checkTutorial() {
	if ((!g_ngi->_tutorialManager->isActive() && _tutorial != "EXTRA_TUTORIAL_USE_MAP") || _tutorial == "UNDEF")
		return;
	if (g_ngi->_sceneStack.size() != 2 || getVisibleCount() <= 2)
		return;
	if (_tutorial == "TUTORIAL_USE_MAP") {
		if (!g_ngi->_tutorialManager->activateTutorial(_tutorial))
			_tutorial = "UNDEF";
	} else if (_tutorialTime >= 5.0f) {
		if (!g_ngi->_tutorialManager->activateTutorial(_tutorial))
			_tutorial = "UNDEF";
	}
}

// CMapWindow::OnShow (1571B8); the analytics events (CFlurryEventManager) are not ported
void MapWindowController::onShow() {
	_touching = false;
	_stopShown = false;
	_touchCount = 0;
	_multiTouch = false;

	Map *map = g_ngi->_map.get();
	const int count = map->getNumItems();
	for (int i = 0; i < count; i++) {
		const int objectId = map->getObjId(i);
		if (objectId == -1)
			continue;
		PictureObject *picture = _scene->findPictureObjectById(objectId, 0);
		if (picture) {
			if (map->getObjState(i) == 1)
				picture->_flags |= 4;
			else
				picture->_flags &= ~4;
		}
	}

	_stopSign = _scene->findPictureObjectById(PIC_MAP_STOP, 0);
	PictureObject *current = getCurrentScene();
	if (current) {
		// the scroll puts the picture of the scene below into the middle of the screen
		const float positionX = current->_x;
		const float positionY = current->_y;
		const Vector2 size = current->getSizeF();
		const float scrollX = (positionX + size.x * 0.5f) - (float)(g_ngi->gameWidth() >> 1);
		const float scrollY = (positionY + size.y * 0.5f) - (float)(g_ngi->_render._height >> 1);
		setScroll(scrollX, scrollY);

		// PIC_MAP_I02 and PIC_MAP_I01 (1 pixel higher) mark the scene below, SetPos keeps their z
		_marker = _scene->findPictureObjectById(PIC_MAP_I02, 0);
		Vector2 markerSize = _marker->getSizeF();
		_marker->setPositionF((positionX + size.x * 0.5f) - markerSize.x * 0.5f, ((positionY + size.y) - markerSize.y * 0.5f) - 24.0f);
		_marker->_flags |= 4;

		_marker = _scene->findPictureObjectById(PIC_MAP_I01, 0);
		markerSize = _marker->getSizeF();
		_marker->setPositionF((positionX + size.x * 0.5f) - markerSize.x * 0.5f, (((positionY + size.y) - markerSize.y * 0.5f) - 24.0f) - 1.0f);
		_marker->_flags |= 4;
	}
	_hitObject = nullptr;
	blockScenes();

	if (_tutorial != "UNDEF" && _tutorial != "AFTER_TUTORIAL_USE_MAP") {
		if (g_ngi->_tutorialManager->isTutorialCompleted()) {
			_tutorial = "EXTRA_TUTORIAL_USE_MAP";
			_tutorialTime = 0;
		}
	}
	_selection = _scene->findPictureObjectById(PIC_MAP_SEL, 0);
}

// CMapWindow::OnHide (156F0C)
void MapWindowController::onHide() {
	_touchCount = 0;
	_multiTouch = false;
	unblockAllScenes();
}

// CMapWindow::OnUpdate (1576B0)
void MapWindowController::onUpdate(uint32 elapsed) {
	if (_tutorialTime != -1.0f)
		_tutorialTime = _tutorialTime + (float)elapsed / 1000.0f;

	g_ngi->arcadeInterface().update(elapsed);

	const float hotX = g_ngi->_inputController->_hotScreenX; // CCursorController +64
	const float hotY = g_ngi->_inputController->_hotScreenY; // +68
	if (_touching && !_pointerMoved) {
		const float previousTouchY = _touchY;
		const float x = _scrollStartX - (hotX - _touchX);
		const float y = _scrollStartY - (hotY - previousTouchY);
		if (x < 0.0f)
			_touchX = _touchX - x;
		if (y < 0.0f)
			_touchY = previousTouchY - y;
		// the sizes are converted as unsigned, as the original does
		const Render &render = g_ngi->_render;
		if (x > static_cast<float>(static_cast<uint32>(_scene->_dims.x - render._width)))
			_touchX = ((_touchX + static_cast<float>(_scene->_dims.x)) - static_cast<float>(static_cast<uint32>(render._width))) - x;
		if (y > static_cast<float>(static_cast<uint32>(_scene->_dims.y - render._height)))
			_touchY = ((_touchY + static_cast<float>(_scene->_dims.y)) - static_cast<float>(static_cast<uint32>(render._height))) - y;
		setScroll(x, y);
	}

	_blinkTime -= elapsed;
	if (_blinkTime <= 0) {
		_blinkTime = 996;
		if (_marker) {
			if (_marker->_flags & 4)
				_marker->_flags &= ~4;
			else
				_marker->_flags |= 4;
		}
	}
	checkTutorial();
}

// CMapWindow::OnRender (156490): 5 pixel frame around the picture under the finger, the stop sign
void MapWindowController::onRender(Common::Point scroll) {
	if (_hitObject && getSceneId(_hitObject->_id) != 0) {
		const float left = _hitObject->_x;
		const float top = _hitObject->_y;
		const float right = (left + _hitObject->getSizeF().x) - 5.0f;
		const float bottom = (top + _hitObject->getSizeF().y) - 5.0f;

		// SetPos (11F648) with z -1001 keeps the z of the selection
		// the top
		_selection->setPositionF(left, top);
		_selection->_scaleX = (right - left) / _selection->getSizeF().x;
		_selection->_scaleY = 5.0f / _selection->getSizeF().y;
		_selection->render(scroll);
		_selection->_scaleX = 1.0f;
		_selection->_scaleY = 1.0f;

		// the right side
		_selection->setPositionF(right, top);
		const float rightScaleX = 5.0f / _selection->getSizeF().x;
		const float height = _hitObject->getSizeF().y;
		_selection->_scaleY = height / _selection->getSizeF().y;
		_selection->_scaleX = rightScaleX;
		_selection->render(scroll);
		_selection->_scaleX = 1.0f;
		_selection->_scaleY = 1.0f;

		// the bottom
		_selection->setPositionF(left, bottom);
		_selection->_scaleX = (right - left) / _selection->getSizeF().x;
		_selection->_scaleY = 5.0f / _selection->getSizeF().y;
		_selection->render(scroll);
		_selection->_scaleX = 1.0f;
		_selection->_scaleY = 1.0f;

		// the left side
		_selection->setPositionF(left, top);
		const float leftScaleX = 5.0f / _selection->getSizeF().x;
		const float leftHeight = _hitObject->getSizeF().y;
		_selection->_scaleY = leftHeight / _selection->getSizeF().y;
		_selection->_scaleX = leftScaleX;
		_selection->render(scroll);
		_selection->_scaleX = 1.0f;
		_selection->_scaleY = 1.0f;
	}
	if (_stopShown)
		_stopSign->render(scroll);
}

// CMapWindow::OnMessage (156F20)
void MapWindowController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	Map *map = g_ngi->_map.get();
	if (message == "MSG_SC_MAP_BLOCK_ALL_SCENES") {
		_blockAll = true;
	} else if (message == "MSG_SC_MAP_UNBLOCK_ALL_SCENES") {
		_blockAll = false;
	} else if (message == "MSG_SCMAP_FIRST_ENTER_SC13") {
		if (map->getFirstEnterToSc13() == 0)
			map->setFirstEnterToSc13(1);
	} else if (message == "MSG_SCMAP_SECOND_ENTER_SC13") {
		if (map->getFirstEnterToSc13() == 1) {
			map->setFirstEnterToSc13(2);
			unblockAllScenes();
		}
	}
}

// CMapWindow::GetCursorType (1578A8): the hand over the picture of a scene that can be entered
int MapWindowController::getCursorType(float x, float y) {
	VisibleObject *hit = g_ngi->_inputController->getHitObject();
	if (hit && getSceneId(hit->_id) != 0 && !g_ngi->_map->isDontEnter(hit->_id))
		return 1;
	return -1;
}

// CMapWindow::OnTouchesDown (1579E0)
bool MapWindowController::onTouchesDown(uint32 id, float x, float y) {
	_touchCount = id + 1;
	if (_touchCount > 1) {
		_multiTouch = true;
		_touching = false;
	}
	if (_multiTouch)
		return false;

	_hitObject = g_ngi->_inputController->getHitObject();
	bool stop = false;
	if (_hitObject && getSceneId(_hitObject->_id) != 0) {
		if (g_ngi->_map->isDontEnter(_hitObject->_id)) {
			const Vector2 center = _hitObject->getCenterF();
			_stopSign->setCenterF(center.x, center.y);
			stop = true;
		}
	}
	_stopShown = stop;

	_touching = true;
	_touchY = g_ngi->_inputController->_hotScreenY;
	_touchX = g_ngi->_inputController->_hotScreenX;
	_scrollStartX = _scene->_x;
	_scrollStartY = _scene->_y;
	_scrollX = _scene->_x;
	_scrollY = _scene->_y;
	return true;
}

// CMapWindow::OnTouchesUp (1578DC): a tap (under 6 pixels) on an enterable picture goes there
bool MapWindowController::onTouchesUp(uint32 id, float x, float y) {
	if (_touchCount <= 0) {
		if (_touchCount == 0) {
			_touching = false;
			return false;
		}
	} else {
		_touchCount = _touchCount - id - 1;
		if (_multiTouch && _touchCount <= 0)
			_multiTouch = false;
	}
	if (_multiTouch) {
		_touching = false;
		return false;
	}

	CursorController *cursor = g_ngi->_inputController;
	if (ABS(_touchX - cursor->_hotScreenX) < 6.0f && ABS(_touchY - cursor->_hotScreenY) < 6.0f) {
		VisibleObject *hit = cursor->getHitObject();
		if (hit && !g_ngi->_map->isDontEnter(hit->_id)) {
			const int sceneId = getSceneId(hit->_id);
			const int entranceId = getEntrId(hit->_id);
			if (sceneId == 0 || sceneId == g_ngi->getSceneInStack(0)->_sceneId) {
				g_ngi->popScene();
			} else {
				if (g_ngi->_gameVersion >= 201611) // 1.0.4 162B0C
					g_ngi->onStartQueue(0, g_ngi->getSceneInStack(0)->_sceneId);
				setScene(sceneId, entranceId);
				_tutorial = "AFTER_TUTORIAL_USE_MAP";
			}
		}
	}
	_touching = false;
	return true;
}

// CMapWindow::OnMouseLKeyDown (157A82), OnMouseRKeyDown (157A8A)
bool MapWindowController::onMouseLKeyDown(uint32 id, float x, float y) {
	return onTouchesDown(id, x, y);
}

bool MapWindowController::onMouseRKeyDown(uint32 id, float x, float y) {
	return onTouchesDown(id, x, y);
}

// CMapWindow::OnMouseLKeyUp (1579D8), OnMouseRKeyUp (1579D0)
bool MapWindowController::onMouseLKeyUp(uint32 id, float x, float y) {
	return onTouchesUp(id, x, y);
}

bool MapWindowController::onMouseRKeyUp(uint32 id, float x, float y) {
	return onTouchesUp(id, x, y);
}

// CMapWindow::OnMouseMove (155F34)
bool MapWindowController::onMouseMove(uint32 id, float x, float y) {
	_pointerMoved = id != 0;
	return true; // the original returns the address of the flag
}

} // End of namespace Fullpipe

} // End of namespace NGI
