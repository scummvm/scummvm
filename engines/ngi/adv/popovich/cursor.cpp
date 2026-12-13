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

#include "common/scummsys.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/inventory.h"
#include "ngi/scene.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

InputController::InputController() : _borderWidth(0), _defaultCursor(0), _itnCursor(0), _goLeftCursor(0),
	_goRightCursor(0), _moveCursor(0), _sceneId(0), _currentContext(-1), _hero(nullptr), _sceneWidth(0),
	_sceneHeight(0), _callback(nullptr) {
}

InputController *inputController(GameLoader *loader) {
	return static_cast<InputController *>(loader->_inputController);
}

// input_setInputFlags (447F30)
int input_setInputFlags(int flags) {
	if (!g_ngi->_inputController)
		return 0;

	g_ngi->_inputController->setInputDisabled(flags != 0);

	return 1;
}

// CursorController_freeItems (448900)
void CursorController_freeItems(InputController *ctrl) {
	ctrl->_contexts.clear();

	for (uint i = 0; i < ctrl->_cursorsArray.size(); i++)
		delete ctrl->_cursorsArray[i];

	ctrl->_cursorsArray.clear();
}

// CursorController_loadXml (448460)
int CursorController_loadXml(InputController *ctrl, GameVar *var) {
	CursorController_freeItems(ctrl);

	ctrl->_sceneId = var->getAttrAsInt("nIdScene");

	Scene *scene = GameLoader_getOrLoadScene(g_ngi->_gameLoader.get(), ctrl->_sceneId);

	ctrl->_borderWidth = var->getAttrAsInt("nBorderWidth");

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		if (scumm_stricmp(child->_varName.c_str(), "CURSOR"))
			continue;

		Cursor cursor;

		cursor.pictureId = child->getAttrAsInt("id");
		cursor.ofsX = child->getAttrAsInt("ptHotSpotX");
		cursor.ofsY = child->getAttrAsInt("ptHotSpotY");
		cursor.itemPictureOffsX = child->getAttrAsInt("ptAttachOfsX");
		cursor.itemPictureOffsY = child->getAttrAsInt("ptAttachOfsY");

		// guard: the original reads the picture without a test
		PictureObject *picture = scene ? scene->findPictureObjectById(cursor.pictureId, 0) : nullptr;

		if (!picture || !picture->_picture) {
			warning("CursorController_loadXml: no picture %d in scene %d", cursor.pictureId, ctrl->_sceneId);
			continue;
		}

		cursor.picture = picture->_picture;

		ctrl->addCursor(&cursor);

		const char *flags = child->getAttrAsString("flags");

		if (flags) {
			if (strstr(flags, "CURSOR_DEFAULT"))
				ctrl->_defaultCursor = cursor.pictureId;

			if (strstr(flags, "CURSOR_ITN"))
				ctrl->_itnCursor = cursor.pictureId;

			if (strstr(flags, "CURSOR_MOVE"))
				ctrl->_moveCursor = cursor.pictureId;

			if (strstr(flags, "CURSOR_GOLEFT"))
				ctrl->_goLeftCursor = cursor.pictureId;

			if (strstr(flags, "CURSOR_GORIGHT"))
				ctrl->_goRightCursor = cursor.pictureId;
		}
	}

	return 1;
}

// CursorController_findContext (4488D0)
int CursorController_findContext(InputController *ctrl, int sceneId) {
	for (uint i = 0; i < ctrl->_contexts.size(); i++) {
		if (ctrl->_contexts[i]._sceneId == sceneId)
			return i;
	}

	return -1;
}

// CursorController_loadContextXml (448600)
int CursorController_loadContextXml(InputController *ctrl, int sceneId, GameVar *var) {
	int index = CursorController_findContext(ctrl, sceneId);

	if (index < 0) {
		InputController::Context context;

		context._sceneId = sceneId;
		ctrl->_contexts.push_back(context);
		index = CursorController_findContext(ctrl, sceneId);
	}

	InputController::Context &context = ctrl->_contexts[index];

	context._cursors.clear();
	context._borderPoints.clear();

	// the ids are compared as unsigned numbers, the minimum follows the last id while it is below 1
	uint minId = 0;
	uint maxId = 0;

	if (var->_subVars) {
		for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
			if (child->_varName != "CURSORCONTEXT")
				continue;

			const uint id = child->getAttrAsInt("nIdObject");

			if (id < minId || static_cast<int>(minId) < 1)
				minId = id;

			if (id > maxId)
				maxId = id;
		}

		if (static_cast<int>(maxId) > 0) {
			context._count = maxId - minId + 1;
			context._cursors.resize(context._count);

			for (int i = 0; i < context._count; i++)
				context._cursors[i] = 0;
		}
	}

	int borderPoints = 0;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		if (!scumm_stricmp(child->_varName.c_str(), "BORDERPOINT"))
			borderPoints++;
	}

	context._borderPoints.resize(borderPoints);

	for (int i = 0; i < borderPoints; i++) {
		context._borderPoints[i].x = 0;
		context._borderPoints[i].y = 0;
	}

	int point = 0;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		if (child->_varName == "CURSORCONTEXT") {
			const int cursorId = child->getAttrAsInt("nIdCursor");
			const uint slot = child->getAttrAsInt("nIdObject") - minId;

			// guard: the table is as long as the range
			if (slot < context._cursors.size())
				context._cursors[slot] = cursorId;
		} else if (child->_varName == "BORDERPOINT") {
			// guard: the count is of the children with this name, the test is case blind
			if (point < borderPoints) {
				context._borderPoints[point].x = child->getAttrAsInt("x");
				context._borderPoints[point].y = child->getAttrAsInt("y");
			}

			point++;
		}
	}

	context._minId = minId;
	context._maxId = maxId;

	return 1;
}

// CursorController_update (448980)
int CursorController_update(InputController *ctrl) {
	NGIEngine *e = g_ngi;
	const int x = e->_sceneRect.left + e->_mouseScreenPos.x;
	const int y = e->_sceneRect.top + e->_mouseScreenPos.y;
	Scene *scene = e->_currentScene;

	// guard: the original reads the scene without a test
	if (!scene)
		return 0;

	VisibleObject *object = scene->findAniObjectAtPos(x, y);
	VisibleObject *picture = scene->findPictureObjectAtPos(x, y);
	VisibleObject *grid = static_cast<PopScene *>(scene)->findGridObjectAtPos(x, y);
	VisibleObject *top = object;

	if (!object || (picture && picture->_z < object->_z)) {
		object = picture;
		top = picture;
	}

	if (!top || (grid && grid->_z < top->_z))
		object = grid;

	const int16 selected = getGameLoaderInventory()->getSelectedItemId();
	int cursorId = ctrl->_defaultCursor;
	int objectId = 0;

	if (object) {
		const uint id = static_cast<uint16>(object->_id);

		objectId = id;

		int tableCursor = 0;

		if (ctrl->_currentContext >= 0 && !selected) {
			const InputController::Context &context = ctrl->_contexts[ctrl->_currentContext];

			// guard: no table without a range
			if (id >= context._minId && id <= context._maxId && id - context._minId < context._cursors.size())
				tableCursor = context._cursors[id - context._minId];
		}

		if (!tableCursor) {
			if (interaction_canInteract(ctrl->_hero, object, selected)) {
				cursorId = ctrl->_itnCursor;
			} else {
				const int border = ctrl->_borderWidth;

				if (e->_sceneRect.right - x >= border || e->_sceneRect.right >= ctrl->_sceneWidth - 1) {
					if (x - e->_sceneRect.left < border && e->_sceneRect.left > 0)
						cursorId = ctrl->_goLeftCursor;
				} else {
					cursorId = ctrl->_goRightCursor;
				}
			}
		} else {
			cursorId = tableCursor;
		}
	} else if (selected) {
		cursorId = ctrl->_defaultCursor;
	} else {
		const int border = ctrl->_borderWidth;

		if (e->_sceneRect.right - x >= border || e->_sceneRect.right >= ctrl->_sceneWidth - 1) {
			if (x - e->_sceneRect.left >= border || e->_sceneRect.left <= 0) {
				MctlCompound *compound = getSc2MctlCompoundBySceneId(scene->_sceneId);

				// guard: the scene has a compound with a grid
				MctlGrid *motion = compound && compound->getNumChildren() ? static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)) : nullptr;

				if (motion) {
					const Common::Point cell = motion->pointToCell(x, y);

					if (motion->getCell(cell.x, cell.y) == 0)
						cursorId = ctrl->_moveCursor;
				}
			} else {
				cursorId = ctrl->_goLeftCursor;
			}
		} else {
			cursorId = ctrl->_goRightCursor;
		}
	}

	if (ctrl->_callback)
		ctrl->_callback(&cursorId, objectId, object);

	ctrl->setCursor(cursorId);

	return 1;
}

// CursorController_setCursorCallback (448BE0)
void CursorController_setCursorCallback(InputController *ctrl, CursorCallback callback) {
	ctrl->_callback = callback;
}

// CursorController_setScene (448BF0)
void CursorController_setScene(InputController *ctrl, int sceneId) {
	ctrl->_currentContext = CursorController_findContext(ctrl, sceneId);
	ctrl->_hero = getGameLoaderFieldFAAni();

	Scene *scene = GameLoader_getOrLoadScene(g_ngi->_gameLoader.get(), sceneId);

	// guard: a scene without a picture
	if (scene && !scene->_pictureObjects.empty()) {
		const Common::Point size = scene->_pictureObjects.front()->getFullSize();

		ctrl->_sceneWidth = size.x;
		ctrl->_sceneHeight = size.y;
	}
}

// CursorController_adjustToBorderPoint (448C50)
int CursorController_adjustToBorderPoint(InputController *ctrl, Command *cmd) {
	const Common::Rect &rc = g_ngi->_sceneRect;

	if (ctrl->_currentContext < 0)
		return 0;

	const int clickX = cmd->_sceneClickX;
	const int border = ctrl->_borderWidth;

	if ((clickX > rc.right || rc.right - clickX >= border || rc.right >= ctrl->_sceneWidth - 1)
			&& (clickX < rc.left || clickX - rc.left >= border || rc.left <= 0))
		return 0;

	if (!ctrl->_hero)
		return 0;

	const int heroX = ctrl->_hero->pivotX();
	const Common::Array<Common::Point> &points = ctrl->_contexts[ctrl->_currentContext]._borderPoints;
	const int count = points.size();
	int found = -1;

	if (clickX > heroX) {
		for (int i = 0; i < count; i++) {
			if (points[i].x > clickX) {
				found = i;
				break;
			}
		}

		if (found < 0) {
			for (int i = 0; i < count; i++) {
				if (points[i].x > heroX) {
					found = i;
					break;
				}
			}
		}
	} else {
		for (int i = count - 1; i >= 0; i--) {
			if (points[i].x < clickX) {
				found = i;
				break;
			}
		}

		if (found < 0) {
			for (int i = count - 1; i >= 0; i--) {
				if (points[i].x < heroX) {
					found = i;
					break;
				}
			}
		}
	}

	if (found < 0)
		return 0;

	cmd->_sceneClickX = points[found].x;
	cmd->_sceneClickY = points[found].y;
	cmd->_x = cmd->_sceneClickX - rc.left;
	cmd->_y = cmd->_sceneClickY - rc.top;

	return 1;
}

} // End of namespace Popovich

} // End of namespace NGI
