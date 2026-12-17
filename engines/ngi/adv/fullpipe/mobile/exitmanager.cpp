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

#include "common/serializer.h"

#include "ngi/ngi.h"
#include "ngi/pathmanager.h"
#include "ngi/xmlwriter.h"
#include "ngi/utils.h"
#include "ngi/font.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/soundmanager.h"
#include "ngi/statics.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/exitmanager.h"

namespace NGI {

namespace Fullpipe {

namespace {

bool sceneTagLess(const SceneTag *a, const SceneTag *b) {
	return static_cast<uint16>(a->_sceneId) < static_cast<uint16>(b->_sceneId);
}

// FindVis (F7BB4): the first scene that has the object, in the order of the scene map (by id)
PictureObject *findVis(int id) {
	Common::Array<SceneTag *> tags;
	for (SceneTag &tag : *g_ngi->_gameProject->_sceneTagList) {
		if (tag._scene)
			tags.push_back(&tag);
	}
	Common::sort(tags.begin(), tags.end(), sceneTagLess);
	for (SceneTag *tag : tags) {
		if (VisibleObject *object = tag->_scene->findVisibleObject(id, 0))
			return static_cast<PictureObject *>(object);
	}
	return nullptr;
}

} // End of anonymous namespace

// CExit::CExit
Exit::Exit() {
}

// CExit::~CExit
Exit::~Exit() {
}

// CExit::GetSceneId (143E36)
int Exit::getSceneId() const {
	return _scene->_sceneId;
}

bool Exit::hitPicture(float x, float y) const {
	return _picture->visibleHit(x, y);
}

// CExit::GetVisId (143ECE)
int Exit::getVisId() const {
	return _picture->_id;
}

// center of the hit region, else of the picture (CHitregionObject / CVisibleObject::GetCenter)
Vector2 Exit::pictureCenter() const {
	if (_picture->_hitregion)
		return _picture->_hitregion->getCenter();
	return _picture->getCenterF();
}

// CExit::CreateAndAddInScene (144258): copies of the SC_COMMON arrow and its pressed picture go in
void Exit::createAndAddInScene() {
	Scene *common = g_ngi->findScene(SC_COMMON);
	int arrowId = 0;
	int pictureId = 0;
	if (_type == 0) {
		arrowId = ANI_ARROW;
		pictureId = PIC_ARROW_RED;
	} else if (_type == 1) {
		arrowId = ANI_ARROW_CHAPTER;
		pictureId = PIC_ARROW_CHAPTER_PRESS;
	}
	AniObject *arrow = common->findAniObjectById(arrowId, 0);
	PictureObject *picture = common->findPictureObjectById(pictureId, 0);
	_arrow = new AniObject(arrow);
	_scene->addAni(_arrow, false);
	_arrowCopyId = _arrow->_copyId;
	_pressed = new PictureObject(picture);
	_scene->addPicture(_pressed);
}

// CExit::Init (144688)
bool Exit::init(const XmlNode &node) {
	_picture = findVis(g_ngi->_gameProject->_objectIds.find(node.attrStr("vis_dst", "")));
	_angle = node.attrFloat("angle", 0.0f);
	const ExitState state = static_cast<ExitState>(node.attrInt("state", kExitShown));
	_type = node.attrInt("type", 0);
	_offsetX = node.attrFloat("offsetX", 0.0f);
	_offsetY = node.attrFloat("offsetY", 0.0f);
	_intersect = node.attrBool("intersect", false);
	if (!_picture || !_picture->_scene)
		return false;
	_scene = _picture->_scene;
	createAndAddInScene();
	setAngle(_angle);
	if (node.checkAttr("z")) {
		_fixedZ = true;
		_arrow->_z = node.attrFloat("z", 0.0f);
	} else {
		_arrow->_z = _picture->_z - 1;
	}
	const Vector2 center = pictureCenter();
	_centerX = center.x;
	_centerY = center.y;
	_arrow->setCenterF(_centerX + _offsetX, _centerY + _offsetY);
	setState(state);
	return true;
}

// CExit::LoadParam (1447DC)
void Exit::loadParam(const XmlNode &node) {
	_picture = findVis(g_ngi->_gameProject->_objectIds.find(node.attrStr("vis_dst", "")));
	_angle = node.attrFloat("angle", 0.0f);
	const ExitState state = static_cast<ExitState>(node.attrInt("state", kExitShown));
	_offsetX = node.attrFloat("offsetX", 0.0f);
	_offsetY = node.attrFloat("offsetY", 0.0f);
	_type = node.attrInt("type", 0);
	_intersect = node.attrBool("intersect", false);
	const Vector2 center = pictureCenter();
	_centerX = center.x;
	_centerY = center.y;
	if (!_scene->findAniObjectById(_type != 0 ? ANI_ARROW_CHAPTER : ANI_ARROW, _arrowCopyId))
		createAndAddInScene();
	if (node.checkAttr("z")) {
		_fixedZ = true;
		_arrow->_z = node.attrFloat("z", 0.0f);
	} else {
		_arrow->_z = _picture->_z - 1;
	}
	_arrow->setCenterF(_centerX + _offsetX, _centerY + _offsetY);
	setAngle(_angle);
	setState(state);
}

// CExit::OnHide (143C70)
void Exit::onHide() {
	_arrow->stopMovement();
	_arrow->_flags &= ~4;
	_pressed->_flags &= ~4;
	_releaseTime = -1;
	_hint.clear();
	_hintTime = -1;
}

// CExit::OnShow (143F6C)
void Exit::onShow() {
	if (_state == kExitShown) {
		_arrow->_flags |= 4;
		if (_type == 0)
			_arrow->startMovement(MOV_ARROW_UP, 0, -1, false, true);
		else if (_type == 1)
			_arrow->startMovement(MOV_ARROW_CHAPTER, 0, -1, false, true);
	} else if (_state == kExitPressed) {
		setState(kExitShown);
		_pressed->_flags &= ~4;
	}
}

// CExit::SetState (143F40)
void Exit::setState(ExitState state) {
	_state = state;
	if (state == kExitShown) {
		onShow();
	} else if (state == kExitPressed) {
		onHide();
		initPicPressed();
	} else if (state == kExitHidden) {
		onHide();
	}
}

// CExit::SetAngle (143E40)
void Exit::setAngle(float angle) {
	_angle = angle;
	_arrow->_rotation = static_cast<float>(angle * M_PI / 180.0);
}

// CExit::SetNewAngle (143E8C)
void Exit::setNewAngle(float angle) {
	_newAngle = angle;
	_turnAngle = _angle;
}

// CExit::InitPicPressed (143EE0): the pressed arrow is where the arrow is
void Exit::initPicPressed() {
	const Vector2 center = _arrow->getCenterF();
	_pressed->setCenterF(center.x, center.y);
	_pressed->_rotation = static_cast<float>(_angle * M_PI / 180.0);
	_pressed->_z = _arrow->_z;
	_pressed->_flags |= 4;
}

// CExit::StopRotate (14401C)
void Exit::stopRotate() {
	setAngle(_newAngle);
	setState(kExitShown);
	_newAngle = 0;
	_turnAngle = 0;
}

// CExit::SetOffset (1442EC)
void Exit::setOffset(float x, float y) {
	_offsetX = x;
	_offsetY = y;
	if (_arrow) {
		const Vector2 center = pictureCenter();
		_centerX = center.x;
		_centerY = center.y;
		_arrow->setCenterF(_centerX, _centerY);
		_arrow->setCenterF(_centerX + _offsetX, _centerY + _offsetY);
	}
}

// CExit::RemoveFromScene (143E94)
void Exit::removeFromScene() {
	_scene->removeAni(_arrow);
	_scene->removePicture(_pressed);
}

// CExit::DeleteArrow (143EAA): the objects leave the scene and are not owned any more
void Exit::deleteArrow() {
	delete _arrow;
	delete _pressed;
	_arrow = nullptr;
	_pressed = nullptr;
}

// CExit::OnUpdate (144038)
void Exit::onUpdate(uint32 elapsed, float heroZ) {
	if (_state == kExitRotating) {
		bool up;
		float angle;
		if (_newAngle <= _turnAngle) {
			angle = _turnAngle - elapsed * 0.4f;
			up = false;
		} else {
			angle = _turnAngle + elapsed * 0.4f;
			up = true;
		}
		_turnAngle = angle;
		setAngle(_turnAngle);
		if (up ? _turnAngle >= _newAngle : _turnAngle <= _newAngle)
			stopRotate();
	}
	if (!_fixedZ) {
		float z = heroZ + 1.0f;
		if (_intersect) {
			const float pictureZ = _picture->_z;
			if (z >= pictureZ && (_picture->_flags & 4))
				z = pictureZ - 1.0f;
		}
		_arrow->_z = z;
	}
	if (_hintTime >= 0)
		_hintTime += elapsed;
	if (_hintTime > 1999) {
		_hintTime = -1;
		_hint.clear();
	}
	if (_releaseTime != -1) {
		_releaseTime += elapsed;
		if (_releaseTime > 82) {
			_releaseTime = -1;
			setState(kExitShown);
			_pressed->_flags &= ~4;
		}
	}
}

// CExit::OnRender (143CAC): the hint of a new level
void Exit::onRender(float scrollX, float scrollY) {
	if (_hint.empty())
		return;
	float offsetY = -30.0f;
	float offsetX = 0;
	if (_angle == 0.0f || _angle == 180.0f) {
		offsetY = -45.0f;
		offsetX = -20.0f;
	} else if (_angle == -90.0f) {
		offsetX = -25.0f;
	}
	if ((_arrow->topLeftYF() - scrollY) + offsetY < 50.0f)
		offsetY = 100.0f;
	const BitmapFont *font = g_ngi->getFont("impact_20.fnt");
	if (font)
		font->print(g_ngi->_backgroundSurface, _hint, (_arrow->topLeftXF() - scrollX) + offsetX, (_arrow->topLeftYF() - scrollY) + offsetY, 120.0f, 0, BitmapFont::kAlignCenter, 0, XmlColor(), 0);
}

// CExit::OnMouseLKeyDown (144150)
void Exit::onMouseLKeyDown(float x, float y) {
	if (_state == kExitHidden)
		return;
	if (_state == kExitRotating)
		stopRotate();
	if (_picture->visibleHit(x, y)) {
		g_ngi->_soundManager.play(SND_CMN_080, 0, -1.0f, -1.0f, 0);
		setState(kExitPressed);
	}
	if (_arrow->visibleHit(x, y) && _type == 1) {
		_hint = g_ngi->_textContainer->getText("STR_HINTS_NEWLEVEL");
		_hintTime = 0;
	}
}

// CExit::OnMouseLKeyUp (143E28)
void Exit::onMouseLKeyUp(float x, float y) {
	if (_state == kExitPressed)
		_releaseTime = 0;
}

// CExit::OnMouseMove (143FE0)
void Exit::onMouseMove(float x, float y) {
	if (_state == kExitHidden)
		return;
	if (_picture->visibleHit(x, y)) {
		setState(kExitPressed);
	} else if (_state == kExitPressed) {
		setState(kExitShown);
		_pressed->_flags &= ~4;
	}
}

// CExitManager::CExitManager
ExitManager::ExitManager() {
}

// CExitManager::~CExitManager
ExitManager::~ExitManager() {
	clear();
}

// CExitManager::Clear (14448A)
void ExitManager::clear() {
	for (uint i = 0; i < _exits.size(); i++)
		delete _exits[i];
	_exits.clear();
	_sceneExits.clear();
}

// CExitManager::Init (144DBC)
void ExitManager::init(const char *path) {
	if (!_document) {
		_document.reset(loadXmlDocument(path));
		if (!_document) {
			warning("Could not read %s", path);
			return;
		}
	}
	const XmlNode &root = *_document->first();
	for (uint i = 0; i < root.childCount(); i++) {
		if (root[i].name() != "EXIT")
			continue;
		const int pictureId = g_ngi->_gameProject->_objectIds.find(root[i].attrStr("vis_dst", ""));
		Exit *exit = find(pictureId);
		if (exit) {
			exit->loadParam(root[i]);
		} else {
			exit = new Exit();
			if (exit->init(root[i])) {
				_exits.push_back(exit);
				// the state of a loaded game (CExitManager::SetXmlData) is applied when the exit exists
				if (_saved.contains(pictureId)) {
					applySaved(pictureId, _saved[pictureId]);
					_saved.erase(pictureId);
				}
			} else {
				delete exit;
			}
		}
	}
}

// CExitManager::OnUpdate (144388)
void ExitManager::onUpdate(uint32 elapsed, float heroZ) {
	for (uint i = 0; i < _sceneExits.size(); i++)
		_sceneExits[i]->onUpdate(elapsed, heroZ);
}

// CExitManager::GetState (1443B0): 2 when an exit is pressed
ExitState ExitManager::getState() const {
	for (uint i = 0; i < _sceneExits.size(); i++) {
		if (_sceneExits[i]->getState() == kExitPressed)
			return kExitPressed;
	}
	return kExitHidden;
}

// CExitManager::OnRender (1443D6)
void ExitManager::onRender(float scrollX, float scrollY) {
	for (uint i = 0; i < _sceneExits.size(); i++)
		_sceneExits[i]->onRender(scrollX, scrollY);
}

// CExitManager::OnMouseLKeyDown (144400)
void ExitManager::onMouseLKeyDown(float x, float y) {
	_pressed = true;
	for (uint i = 0; i < _sceneExits.size(); i++)
		_sceneExits[i]->onMouseLKeyDown(x, y);
}

// CExitManager::OnMouseLKeyUp (14442E)
void ExitManager::onMouseLKeyUp(float x, float y) {
	_pressed = false;
	for (uint i = 0; i < _sceneExits.size(); i++)
		_sceneExits[i]->onMouseLKeyUp(x, y);
}

// CExitManager::OnMouseMove (14445A)
void ExitManager::onMouseMove(float x, float y) {
	for (uint i = 0; i < _sceneExits.size(); i++) {
		if (_pressed)
			_sceneExits[i]->onMouseMove(x, y);
	}
}

// CExitManager::Find (14450C)
Exit *ExitManager::find(uint pictureId) const {
	for (uint i = 0; i < _exits.size(); i++) {
		if ((uint)_exits[i]->getVisId() == pictureId)
			return _exits[i];
	}
	return nullptr;
}

// CExitManager::GetExitState (14453A)
ExitState ExitManager::getExitState(uint pictureId) const {
	if (Exit *exit = find(pictureId))
		return exit->getState();
	return kExitHidden;
}

// CExitManager::GetExitAngle (14454C)
float ExitManager::getExitAngle(uint pictureId) const {
	if (Exit *exit = find(pictureId))
		return exit->getAngle();
	return -1.0f;
}

// CExitManager::GetExitDestAngle (144564)
float ExitManager::getExitDestAngle(uint pictureId) const {
	if (Exit *exit = find(pictureId))
		return exit->getDestAngle();
	return -1.0f;
}

// CExitManager::ResetExitIntersect (14457C)
void ExitManager::resetExitIntersect(uint pictureId, bool intersect) {
	if (Exit *exit = find(pictureId))
		exit->resetIntersect(intersect);
}

// CExitManager::SetExitState (144590)
void ExitManager::setExitState(uint pictureId, ExitState state) {
	if (Exit *exit = find(pictureId))
		exit->setState(state);
}

// CExitManager::SetExitAngle (1445A4)
void ExitManager::setExitAngle(uint pictureId, float angle) {
	if (Exit *exit = find(pictureId))
		exit->setAngle(angle);
}

// CExitManager::SetExitOffset (1445B8)
void ExitManager::setExitOffset(uint pictureId, float x, float y) {
	if (Exit *exit = find(pictureId))
		exit->setOffset(x, y);
}

// CExitManager::SetFixedZ (1445D0)
void ExitManager::setFixedZ(uint pictureId, bool fixedZ) {
	if (Exit *exit = find(pictureId))
		exit->setFixedZ(fixedZ);
}

// CExitManager::RotateArrow (1445E4): MSG_TOLADDER turns the arrow around, MSG_FROMLADDER back
void ExitManager::rotateArrow(uint pictureId, const Common::String &where) {
	Exit *exit = find(pictureId);
	if (!exit)
		return;
	float angle = 0.0f;
	if (where == "MSG_TOLADDER") {
		angle = exit->getAngle() + 180.0f;
		if (angle >= 360.0f)
			angle -= 360.0f;
	} else if (where == "MSG_FROMLADDER") {
		angle = exit->getAngle() - 180.0f;
		if (angle < 0.0f)
			angle += 360.0f;
	}
	if (angle != exit->getAngle()) {
		exit->setNewAngle(angle);
		exit->setState(kExitRotating);
	}
}

// CExitManager::OnShow (144D5C): the exits of the scene
void ExitManager::onShow(int sceneId) {
	_pressed = false;
	for (uint i = 0; i < _sceneExits.size(); i++)
		_sceneExits[i]->onHide();
	_sceneExits.clear();
	for (uint i = 0; i < _exits.size(); i++) {
		if (_exits[i] && sceneId == _exits[i]->getSceneId()) {
			_exits[i]->onShow();
			_sceneExits.push_back(_exits[i]);
		}
	}
}

// CExitManager::ReLoad (144F98)
void ExitManager::reLoad(int sceneId) {
	for (uint i = 0; i < _exits.size(); i++) {
		_exits[i]->removeFromScene();
		_exits[i]->deleteArrow();
	}
	clear();
	init("data/exits.xml");
	onShow(sceneId);
}

// CExitManager::GetExitNum (16246A)
Exit *ExitManager::getExitNum(int index) const {
	if ((int)_exits.size() <= index)
		return nullptr;
	return _exits[index];
}

// CExitManager::SetXmlData (144AE8)
void ExitManager::setXmlData(const XmlNode &node) {
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() != "EXIT")
			continue;
		const int id = g_ngi->_gameProject->_objectIds.find(node[i].attrStr("vis_dst", ""));
		setExitState(id, static_cast<ExitState>(node[i].attrInt("curState", kExitShown)));
		setExitAngle(id, node[i].attrFloat("angle", 0.0f));
		resetExitIntersect(id, node[i].attrBool("intersect", false));
		const XmlVector2 offset = node[i].attrVector2("offset", 0, 0);
		setExitOffset(id, offset.x, offset.y);
	}
}

void ExitManager::applySaved(uint pictureId, const SavedExit &saved) {
	setExitState(pictureId, static_cast<ExitState>(saved.state));
	setExitAngle(pictureId, saved.angle);
	resetExitIntersect(pictureId, saved.intersect);
	setExitOffset(pictureId, saved.offsetX, saved.offsetY);
}

// CExit::GetXmlData (144940)
void Exit::getXmlData(Common::String &text) const {
	xmlOpenNodeWithAttr(text, "EXIT");
	xmlSerializeString(text, "vis_dst", g_ngi->_gameProject->_objectIds.findName(getVisId()));
	xmlSerializeU32(text, "curState", _state);
	xmlSerializeFloat(text, "angle", _angle);
	xmlSerializeU32(text, "intersect", _intersect);
	Vector2 offset;
	offset.x = _offsetX;
	offset.y = _offsetY;
	xmlSerializeVector2(text, "offset", offset);
	xmlCloseNodeWithAttr(text);
}

// CExitManager::GetSavePath (144C40)
Common::String ExitManager::getSavePath(bool temp) {
	return PathManager::savePath(temp) + "/exits.sav";
}

// CExitManager::GetXmlData (144A68)
void ExitManager::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "EXITS");
	xmlStartChildren(text);
	for (const Exit *exit : _exits)
		exit->getXmlData(text);
	xmlCloseNode(text, "EXITS");
}

// the part of the ScummVM savegame
void ExitManager::syncGame(Common::Serializer &s) {
	uint32 count = _exits.size();
	if (s.isSaving()) {
		// the exits of the scenes that did not load yet keep their saved state
		count += _saved.size();
	}
	s.syncAsUint32LE(count);

	if (s.isSaving()) {
		for (uint i = 0; i < _exits.size(); i++) {
			int32 id = _exits[i]->getVisId();
			int32 state = _exits[i]->getState();
			float angle = _exits[i]->getAngle();
			bool intersect = _exits[i]->getIntersect();
			float offsetX = _exits[i]->getOffsetX();
			float offsetY = _exits[i]->getOffsetY();
			s.syncAsSint32LE(id);
			s.syncAsSint32LE(state);
			s.syncAsFloatLE(angle);
			s.syncAsByte(intersect);
			s.syncAsFloatLE(offsetX);
			s.syncAsFloatLE(offsetY);
		}
		for (Common::HashMap<int, SavedExit>::iterator it = _saved.begin(); it != _saved.end(); ++it) {
			int32 id = it->_key;
			int32 state = it->_value.state;
			float angle = it->_value.angle;
			bool intersect = it->_value.intersect;
			float offsetX = it->_value.offsetX;
			float offsetY = it->_value.offsetY;
			s.syncAsSint32LE(id);
			s.syncAsSint32LE(state);
			s.syncAsFloatLE(angle);
			s.syncAsByte(intersect);
			s.syncAsFloatLE(offsetX);
			s.syncAsFloatLE(offsetY);
		}
		return;
	}

	for (uint32 i = 0; i < count; i++) {
		int32 id = 0;
		SavedExit saved;
		s.syncAsSint32LE(id);
		s.syncAsSint32LE(saved.state);
		s.syncAsFloatLE(saved.angle);
		s.syncAsByte(saved.intersect);
		s.syncAsFloatLE(saved.offsetX);
		s.syncAsFloatLE(saved.offsetY);
		if (find(id))
			applySaved(id, saved);
		else
			_saved[id] = saved;
	}
}

// CExitManager::CleanXml (144F64): the exits are read again
void ExitManager::cleanXml() {
	_saved.clear();
	_sceneExits.clear();
	init("data/exits.xml");
}

} // End of namespace Fullpipe

} // End of namespace NGI
