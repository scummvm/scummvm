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
#include "ngi/font.h"

#include "ngi/objects.h"
#include "ngi/input.h"
#include "ngi/gfx.h"
#include "ngi/scene.h"
#include "ngi/gameloader.h"
#include "ngi/statics.h"
#include "ngi/interaction.h"
#include "ngi/xmlnode.h"
#include "ngi/fullpipe/constants.h"

namespace NGI {

CursorController::CursorController() {
	g_ngi->_inputController = this;

	_flag = 0;
	_cursorHandle = 0;
	_hCursor = 0;
	_field_14 = 0;
	_cursorId = 0;
	_cursorIndex = -1;
	_inputFlags = 1;

	_cursorBounds.left = 0;
	_cursorBounds.top = 0;
	_cursorBounds.right = 0;
	_cursorBounds.bottom = 0;

	_cursorItemPicture = nullptr;
}

CursorController::~CursorController() {
	removeMessageHandler(126, -1);

	g_ngi->_inputController = nullptr;

	for (uint i = 0; i < _cursorsArray.size(); i++)
		delete _cursorsArray[i];
}

void CursorController::setInputDisabled(bool state) {
	_flag = state;
	g_ngi->_inputDisabled = state;
}

void setInputDisabled(bool state) {
	g_ngi->_inputController->setInputDisabled(state);
}

void CursorController::addCursor(Cursor *cursor) {
	Cursor *newc = new Cursor(*cursor);
	const Dims dims = cursor->picture->getDimensions();

	newc->width = dims.x;
	newc->height = dims.y;

	newc->picture->_x = -1;
	newc->picture->_y = -1;

	_cursorsArray.push_back(newc);
}

void CursorController::setCursorMode(bool enabled) {
	if (enabled)
		_inputFlags |= 1;
	else
		_inputFlags &= ~1;
}

// CCursorController::Render (F5330)
void CursorController::render() {
	if (_object && _objectVisible) {
		if (_object->_objtype == kObjTypePictureObject)
			static_cast<PictureObject *>(_object)->renderAtPos(_screenX + _objectOffsetX, _screenY + _objectOffsetY);
		else
			warning("STUB/untested: CCursorController::Render of an object that is not a picture");
	}
	if (_pointerShown) {
		for (Cursor *cursor : _cursorsArray) {
			if (cursor->_type == _cursorType && cursor->_object)
				cursor->render(_screenX, _screenY);
		}
	}
	if (!_text.empty())
		_textFont->printAligned(g_ngi->_backgroundSurface, _text, _screenX + _textOfsX, _screenY + _textOfsY, BitmapFont::kAlignCenter, 100.0f);
}

// CCursorController::SetText (F5622)
void CursorController::setText(const Common::String &text, float ofsX, float ofsY, const BitmapFont *font) {
	_text = text;
	_textOfsX = ofsX;
	_textOfsY = ofsY;
	_textFont = font;
}

// CCursor::CCursor (F5150)
Cursor::Cursor(const XmlNode &node) {
	_type = node.attrInt("type", 0);
	_offsetX = node.attrFloat("ofsX", 0.0f);
	_offsetY = node.attrFloat("ofsY", 0.0f);
	_sceneName = node.attrStr("scene", "");
	_objectName = node.attrStr("id", "");
	_frame = -1;
	_move = node.attrStr("move", "");
}

// CCursor::Init (F5258), FindVis (F7B86)
void Cursor::init() {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	Scene *scene = g_ngi->findScene(ids.find(_sceneName.c_str()));
	_object = scene ? scene->findVisibleObject(ids.find(_objectName.c_str()), 0) : nullptr;
	if (!_object)
		warning("CCursor::Init: the picture %s of the pointer %d was not found", _objectName.c_str(), _type);
	// the virtual StartMovement of a picture does not exist: only an animation moves
	if (!_move.empty() && _object && _object->_objtype == kObjTypeStaticANIObject) {
		static_cast<AniObject *>(_object)->startMovement(ids.find(_move.c_str()), 0, -1, false, true, false, -1, false);
		_frame = 0;
	}
}

// CCursor::Render (F52FC)
void Cursor::render(float x, float y) {
	if (_object->_objtype == kObjTypePictureObject)
		static_cast<PictureObject *>(_object)->renderAtPos(x - _offsetX, y - _offsetY);
	else
		warning("STUB/untested: CCursor::Render of an object that is not a picture");
}

// CCursor::Load (F5498)
uint Cursor::load() {
	if (_object && _object->_objtype == kObjTypePictureObject)
		return static_cast<PictureObject *>(_object)->load();
	if (_object && _object->_objtype == kObjTypeStaticANIObject)
		return static_cast<AniObject *>(_object)->load();
	return 0;
}

// CCursor::Unload (F54A8)
uint Cursor::unload() {
	if (_object && _object->_objtype == kObjTypePictureObject)
		return static_cast<PictureObject *>(_object)->unload();
	if (_object && _object->_objtype == kObjTypeStaticANIObject)
		return static_cast<AniObject *>(_object)->unload();
	return 0;
}

// CCursor::Update (F54B8)
bool Cursor::update(uint32 elapsed) {
	if (_frame < 0)
		return false;
	// Init sets the frame only for an animation
	AniObject *ani = static_cast<AniObject *>(_object);
	ani->update(elapsed);
	const int curFrame = ani->getCurFrame();
	if (curFrame == _frame)
		return false;
	_frame = curFrame;
	return true;
}

// CCursorController::Create (F5F88)
void CursorController::create(const XmlNode &node) {
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		if (child.name() == "CURSOR")
			_cursorsArray.push_back(new Cursor(child));
	}
}

// CCursorController::Init (F556C)
void CursorController::initPointers() {
	for (Cursor *cursor : _cursorsArray)
		cursor->init();
}

// CCursorController::Load (F55FC)
uint CursorController::load() {
	uint size = 0;
	for (Cursor *cursor : _cursorsArray)
		size += cursor->load();
	return size;
}

// CCursorController::Unload (F55D6)
uint CursorController::unload() {
	uint size = 0;
	for (Cursor *cursor : _cursorsArray)
		size += cursor->unload();
	return size;
}

// CCursorController::CalcCursorType (F5802); PP_SetSystemCursor is empty on Android
void CursorController::calcCursorType() {
	if (g_ngi->_sceneSetting) {
		_cursorType = 7;
	} else {
		_cursorType = g_ngi->getCurrentScene()->getCursorType(_hotSceneX, _hotSceneY);
		if (g_ngi->isInventoryEnabled()) {
			const int inventoryType = g_ngi->_inventory->getCursorType(_hotScreenX, _hotScreenY);
			if (inventoryType != -1)
				_cursorType = inventoryType;
		}
	}
	_objectVisible = true;
	if (g_ngi->_sceneSetting)
		return;
	_objectVisible = g_ngi->getCurrentScene()->isCursorObjectRender(_hotSceneX, _hotSceneY);
	if (g_ngi->isInventoryEnabled())
		_objectVisible = _objectVisible && g_ngi->_inventory->Scene::isCursorObjectRender(_hotSceneX, _hotSceneY);
}

// CCursorController::Update (F5C6C)
void CursorController::update(uint32 elapsed) {
	repopulateHitObjects(nullptr);
	calcCursorType();
	for (Cursor *cursor : _cursorsArray) {
		if (cursor->_type == _cursorType)
			cursor->update(elapsed);
	}
}

void CursorController::render(int x, int y) {
	if (_cursorIndex == -1)
		return;

	_cursorBounds.left = g_ngi->_sceneRect.left + x - _cursorsArray[_cursorIndex]->ofsX;
	_cursorBounds.top = g_ngi->_sceneRect.top + y - _cursorsArray[_cursorIndex]->ofsY;
	_cursorBounds.right = _cursorBounds.left + _cursorsArray[_cursorIndex]->width;
	_cursorBounds.bottom = _cursorBounds.top + _cursorsArray[_cursorIndex]->height;

	_cursorsArray[_cursorIndex]->picture->render(_cursorBounds.left, _cursorBounds.top, 0, 0);

	if (_cursorItemPicture)
		_cursorItemPicture->render(_cursorBounds.left + _cursorsArray[_cursorIndex]->itemPictureOffsX,
								 _cursorBounds.top + _cursorsArray[_cursorIndex]->itemPictureOffsY, 0, 0);
}

void CursorController::setCursor(int cursorId) {
	if (_cursorIndex == -1 || _cursorsArray[_cursorIndex]->pictureId != cursorId) {
		_cursorIndex = -1;

		for (uint i = 0; i < _cursorsArray.size(); i++) {
			if (_cursorsArray[i]->pictureId == cursorId) {
				_cursorIndex = i;
				break;
			}
		}
	}
}

void NGIEngine::setCursor(int id) {
	if (_inputController)
		_inputController->setCursor(id);
}

const char *input_cheats[] = {
	"HELP",
	"STUFF",
	"FASTER",
	"OHWAIT",
	"MUSOFF",
	""
};

void NGIEngine::defHandleKeyDown(int key) {
	if (_currentCheat == -1) {
		for (int i = 0; input_cheats[i][0]; i++)
			if (toupper(key) == input_cheats[i][0]) {
				_currentCheat = i;
				_currentCheatPos = 1;
			}

		return;
	}

	if (toupper(key) != input_cheats[_currentCheat][_currentCheatPos]) {
		_currentCheat = -1;

		return;
	}

	_currentCheatPos++;

	if (!input_cheats[_currentCheat][_currentCheatPos]) {
		switch (_currentCheat) {
		case 0:								// HELP
			winArcade();
			break;
		case 1:								// STUFF
			getAllInventory();
			break;
		case 2:								// FASTER
			_normalSpeed = !_normalSpeed;
			break;
		case 3:								// OHWAIT
			_gamePaused = true;
			_flgGameIsRunning = false;
			break;
		case 4:								// MUSOFF
			if (_musicAllowed & 2)
				setMusicAllowed(_musicAllowed & 0xFFFFFFFD);
			else
				setMusicAllowed(_musicAllowed | 2);
			break;
		default:
			break;
		}

		_currentCheatPos = 0;
		_currentCheat = -1;
	}
}

void NGIEngine::winArcade() {
	Command *ex = new Command(0, kCmdMessage, MSG_CMN_WINARCADE, 0, 0, 0, 1, 0, 0, 0);
	ex->_excFlags |= 3;

	ex->postMessage();

}

void NGIEngine::updateCursorCommon() {
	VisibleObject *ani = _currentScene->findAniObjectAtPos(_mouseVirtX, _mouseVirtY);

	PictureObject *pic = _currentScene->findPictureObjectAtPos(_mouseVirtX, _mouseVirtY);
	if (!ani || (pic && pic->_z < ani->_z))
		ani = pic;

	int selId = getGameLoaderInventory()->getSelectedItemId();

	_objectAtCursor = ani;

	if (ani) {
		_objectIdAtCursor = ani->_id;

		if (!selId && ani->_id >= _minCursorId && ani->_id <= _maxCursorId) {
			selId = _objectIdCursors[ani->_id - _minCursorId];
			if (selId) {
				_cursorId = selId;
				return;
			}
		}
		if (canInteractAny(_aniMan, ani, selId)) {
			_cursorId = selId > 0 ? PIC_CSR_ITN_INV : PIC_CSR_ITN;
			return;
		}
		if (selId) {
			_cursorId = PIC_CSR_DEFAULT_INV;
			return;
		}
		if (_objectIdAtCursor == ANI_LIFTBUTTON && ani->_objtype == kObjTypeStaticANIObject && lift_getButtonIdP(static_cast<AniObject *>(ani)->currStatics()->_staticsId)) {
			_cursorId = PIC_CSR_LIFT;
			return;
		}
		if (_sceneRect.right - _mouseVirtX < 47 && _sceneRect.right < _sceneWidth - 1) {
			_cursorId = PIC_CSR_GOFAR_R;
			return;
		}
		if (_mouseVirtX - _sceneRect.left < 47 && _sceneRect.left > 0) {
			_cursorId = PIC_CSR_GOFAR_L;
			return;
		}
		_cursorId = PIC_CSR_DEFAULT;
		return;
	} else {
		_objectIdAtCursor = 0;

		if (selId) {
			_cursorId = PIC_CSR_DEFAULT_INV;
			return;
		}
		if (_sceneRect.right - _mouseVirtX < 47 && _sceneRect.right < _sceneWidth - 1) {
			_cursorId = PIC_CSR_GOFAR_R;
			return;
		}
		if (_mouseVirtX - _sceneRect.left < 47 && _sceneRect.left > 0) {
			_cursorId = PIC_CSR_GOFAR_L;
			return;
		}
	}

	_cursorId = PIC_CSR_DEFAULT;
}

void NGIEngine::initArcadeKeys(const char *varname) {
	_arcadeKeys.clear();

	GameVar *var = getGameLoaderGameVar()->getSubVarByName(varname)->getSubVarByName("KEYPOS");

	if (!var)
		return;

	int cnt = var->getSubVarsCount();
	_arcadeKeys.resize(cnt);
	for (int i = 0; i < cnt; i++) {
		Common::Point &point = _arcadeKeys[i];
		GameVar *sub = var->getSubVarByIndex(i);
		point.x = sub->getSubVarAsInt("X");
		point.y = sub->getSubVarAsInt("Y");
	}
}

void NGIEngine::processArcade(Command *cmd) {
	if (!g_ngi->_aniMan2)
		return;

	int idx;

	if (cmd->_sceneClickX <= g_ngi->_aniMan2->pivotX()) {
		for (idx = (int)_arcadeKeys.size() - 1; idx >= 0; idx--) {
			if (_arcadeKeys[idx].x < g_ngi->_aniMan2->pivotX())
				break;
		}

		if (idx < 0)
			return;
	} else {
		for (idx = 0; idx < (int)_arcadeKeys.size(); idx++) {
			if (_arcadeKeys[idx].x > g_ngi->_aniMan2->pivotX())
				break;
		}

		if (idx >= (int)_arcadeKeys.size())
			return;
	}

	cmd->_sceneClickX = _arcadeKeys[idx].x;
	cmd->_sceneClickY = _arcadeKeys[idx].y;

	cmd->_x = cmd->_sceneClickX - g_ngi->_sceneRect.left;
	cmd->_y = cmd->_sceneClickY - g_ngi->_sceneRect.top;
}

void NGIEngine::setArcadeOverlay(int picId) {
	_arcadeOverlayX = 800;
	_arcadeOverlayY = 545;

	_arcadeOverlayHelper = findScene(SC_INV)->findPictureObjectById(PIC_CSR_HELPERBGR, 0);
	_arcadeOverlay = findScene(SC_INV)->findPictureObjectById(picId, 0);

	const Dims dims = _arcadeOverlay->getFullSize();
	const Dims dims2 = _arcadeOverlayHelper->getFullSize();

	// TODO: Only Y gets abs?
	_arcadeOverlayMidX = (dims2.x - dims.x) / 2;
	_arcadeOverlayMidY = abs(dims2.y - dims.y) / 2;
}

int NGIEngine::drawArcadeOverlay(int adjust) {
	_arcadeOverlayHelper->renderAtPos(_sceneRect.left + _arcadeOverlayX, _sceneRect.top + _arcadeOverlayY);
	_arcadeOverlay->renderAtPos(_sceneRect.left + _arcadeOverlayX + _arcadeOverlayMidX, _sceneRect.top + _arcadeOverlayY + _arcadeOverlayMidY);

	if (adjust) {
		if (_arcadeOverlayX > 745) {
			_arcadeOverlayX -= 15;

			if (_arcadeOverlayX < 745)
				_arcadeOverlayX = 745;
		}

		return 1;
	}

	if (_arcadeOverlayX >= 800) {
		return 0;
	} else {
		_arcadeOverlayX += 15;

		if (_arcadeOverlayX <= 800)
			return 1;

		_arcadeOverlayX = 800;
	}

	return 1;
}

// CCursorController::OnMouseMove (F57C0)
void CursorController::onMouseMove(float x, float y) {
	_screenX = x * _scaleX + _offsetX;
	_screenY = y * _scaleY + _offsetY;
	recalcCursorPos();
}

// hot spot of the cursor object: half its size plus the offset, halved again (F5718, F5B1C)
static Vector2 hotSpotF(const VisibleObject *object, float offsetX, float offsetY) {
	const Vector2 size = object->getSizeF();
	Vector2 hot;
	hot.x = (size.x * 0.5f + offsetX) * 0.5f;
	hot.y = (size.y * 0.5f + offsetY) * 0.5f;
	return hot;
}

// CCursorController::RecalcCursorPos (F5718)
void CursorController::recalcCursorPos() {
	Scene *scene = g_ngi->getCurrentScene();
	_sceneX = _screenX + scene->_x;
	_sceneY = _screenY + scene->_y;
	_hotScreenX = _screenX;
	_hotScreenY = _screenY;
	_hotSceneX = _sceneX;
	_hotSceneY = _sceneY;
	if (_object) {
		const Vector2 hot = hotSpotF(_object, _objectOffsetX, _objectOffsetY);
		_hotScreenX += hot.x;
		_hotScreenY += hot.y;
		_hotSceneX += hot.x;
		_hotSceneY += hot.y;
	}
}

// CCursorController::RecalcPos (F563E)
void CursorController::recalcPos(int x, int y, float &gameX, float &gameY) const {
	float px = x;
	float py = y;
	if (_object) {
		const Vector2 hot = hotSpotF(_object, _objectOffsetX, _objectOffsetY);
		px += hot.x;
		py += hot.y;
		px = px > 0.0f ? floorf(px) : 0.0f;
		py = py > 0.0f ? floorf(py) : 0.0f;
	}
	gameX = px * _scaleX + _offsetX;
	gameY = py * _scaleY + _offsetY;
}

// CCursorController::SetCursorPos (F5CA4)
void CursorController::setCursorPos(float x, float y) {
	_screenX = x;
	_screenY = y;
	_sceneX = x;
	_sceneY = y;
	if (Scene *scene = g_ngi->getCurrentScene()) {
		_sceneX += scene->_x;
		_sceneY += scene->_y;
	}
	_hotScreenX = _screenX;
	_hotScreenY = _screenY;
	_hotSceneX = _sceneX;
	_hotSceneY = _sceneY;
	if (_object) {
		const Vector2 hot = hotSpotF(_object, _objectOffsetX, _objectOffsetY);
		_hotScreenX += hot.x;
		_hotScreenY += hot.y;
		_hotSceneX += hot.x;
		_hotSceneY += hot.y;
	}
	// PP_SetCursorPos(...) moves the pointer of the system: not ported
	repopulateHitObjects(nullptr);
}

// CCursorController::SetObject (F57F4)
void CursorController::setObject(VisibleObject *object, float offsetX, float offsetY) {
	_object = object;
	_objectOffsetX = offsetX;
	_objectOffsetY = offsetY;
	recalcCursorPos();
}

int CursorController::getObjectId() const {
	return _object ? _object->getKey() : 0;
}

// CCursorController::GetObjectPos (F55AA)
Vector2 CursorController::getObjectPos(const VisibleObject &object) const {
	Vector2 pos;
	pos.x = _screenX + _objectOffsetX;
	pos.y = _screenY + _objectOffsetY;
	return pos;
}

void CursorController::adjustCursor(float offsetX, float offsetY, float scaleX, float scaleY) {
	_offsetX = offsetX;
	_offsetY = offsetY;
	_scaleX = scaleX;
	_scaleY = scaleY;
}

// CCursorController::RepopulateHitObjects (F5B1C): with a scene the hot spot is recomputed for it
void CursorController::repopulateHitObjects(Scene *scene) {
	_hitObjects.clear();
	const float savedX = _hotSceneX;
	const float savedY = _hotSceneY;
	if (scene) {
		_hotSceneX = _screenX + scene->_x;
		_hotSceneY = _screenY + scene->_y;
		if (_object) {
			const Vector2 hot = hotSpotF(_object, _objectOffsetX, _objectOffsetY);
			_hotSceneX += hot.x;
			_hotSceneY += hot.y;
		}
	} else {
		scene = g_ngi->getCurrentScene();
	}

	if (scene && !(g_ngi->_gameVersion >= 201509 && g_ngi->_sceneSetting)) {
		Common::Array<VisibleObject *> hit;
		if (g_ngi->_gameVersion >= 201509) {
			// CScene +176 in its list order, CVisibleObject::Hit(x, y, 256)
			for (VisibleObject *object : scene->_renderables) {
				if (!(object->_flags & 4))
					continue;
				if (object->visibleHit(_hotSceneX, _hotSceneY))
					hit.push_back(object);
			}
		} else {
			// shown and hit objects of the scene (flag 2 of the XML objects)
			for (PictureObject *picture : scene->_pictureObjects) {
				if ((picture->_flags & 4) && (picture->_objectFlags & 2) && picture->hit(_hotSceneX, _hotSceneY))
					hit.push_back(picture);
			}
			for (VisibleObject *object : scene->_roamingObjects) {
				if (object->_objtype != kObjTypePictureObject)
					continue;
				PictureObject *picture = static_cast<PictureObject *>(object);
				if ((picture->_flags & 4) && (picture->_objectFlags & 2) && picture->hit(_hotSceneX, _hotSceneY))
					hit.push_back(picture);
			}
			for (AniObject *ani : scene->_renderableAnis) {
				if ((ani->_flags & 4) && (ani->_objectFlags & 2) && ani->hit(_hotSceneX, _hotSceneY))
					hit.push_back(ani);
			}
			for (VisibleObject *object : scene->_roamingObjects) {
				if (object->_objtype != kObjTypeStaticANIObject)
					continue;
				AniObject *ani = static_cast<AniObject *>(object);
				if ((ani->_flags & 4) && (ani->_objectFlags & 2) && ani->hit(_hotSceneX, _hotSceneY))
					hit.push_back(ani);
			}
		}
		// std::multiset with zCompare: ascending z, equal ones in insertion order
		for (VisibleObject *object : hit) {
			uint position = _hitObjects.size();
			while (position > 0 && _hitObjects[position - 1]->_z > object->_z)
				position--;
			_hitObjects.insert_at(position, object);
		}
	}
	_hotSceneX = savedX;
	_hotSceneY = savedY;
}

const Common::Array<VisibleObject *> &CursorController::getHitObjects(Scene *scene) {
	repopulateHitObjects(scene);
	return _hitObjects;
}

VisibleObject *CursorController::getHitObject() {
	repopulateHitObjects(nullptr);
	return _hitObjects.empty() ? nullptr : _hitObjects.front();
}

VisibleObject *CursorController::getInteractHitObject() {
	repopulateHitObjects(nullptr);
	for (VisibleObject *object : _hitObjects) {
		if (!(object->_objectFlags & 8))
			return object;
	}
	return nullptr;
}

int CursorController::getHitObjectId() {
	VisibleObject *object = getHitObject();
	return object ? object->getKey() : 0;
}

int CursorController::getInteractHitObjectId() {
	VisibleObject *object = getInteractHitObject();
	return object ? object->getKey() : 0;
}

bool CursorController::isObjectHit(const VisibleObject *object) {
	repopulateHitObjects(nullptr);
	for (const VisibleObject *hit : _hitObjects) {
		if (hit == object)
			return true;
	}
	return false;
}

// CCursorController::IsObjectHit (F5EA4): CGameObject +12 is id | copy << 16
bool CursorController::isObjectHit(int objectId) {
	repopulateHitObjects(nullptr);
	for (const VisibleObject *hit : _hitObjects) {
		if (static_cast<uint>(objectId) == (static_cast<uint16>(hit->_id) | (static_cast<uint>(static_cast<uint16>(hit->_copyId)) << 16)))
			return true;
	}
	return false;
}

bool CursorController::isObjectCopyHit(int objectId) {
	repopulateHitObjects(nullptr);
	for (const VisibleObject *hit : _hitObjects) {
		if (static_cast<uint16>(hit->_id) == objectId)
			return true;
	}
	return false;
}

} // End of namespace NGI
