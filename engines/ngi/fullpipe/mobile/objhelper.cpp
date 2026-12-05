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

#include "common/debug.h"
#include "common/ptr.h"

#include "common/serializer.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/mobile/objhelper.h"

namespace NGI {

namespace {

// CIDList::FindId: 0 for an unknown name
int findId(const char *name) {
	uint32 id = 0;
	if (name[0])
		g_ngi->_gameProject->_objectIds.findId(name, id);
	return id;
}

// the conversion of a float to unsigned int of the ARM code: a negative value gives 0
uint32 floatToUint(float value) {
	if (!(value > 0.0f))
		return 0;
	return static_cast<uint32>(value);
}

// CScene::GetObjectsAmount (1224D8): objects with that id in the scene (copies count from 0)
int objectsAmount(Scene *scene, int objectId) {
	int amount = -1;
	do {
		amount++;
	} while (scene->findVisibleObject(objectId, amount));
	return amount;
}

// CScene::AddAni(scene, ani, 0) (122E60): the copy id is the number of objects with that id
void addAniCopy(Scene *scene, AniObject *ani) {
	ani->_copyId = objectsAmount(scene, ani->_id);
	scene->addAni(ani, true);
}

// CScene::FindVisibleObjectAllCopy (1235B0): pictures, selections, animations with the id
void findVisibleObjectAllCopy(Scene *scene, int objectId, Common::Array<GameObject *> &result) {
	for (PictureObject *picture : scene->_pictureObjects) {
		if (picture->_id == objectId)
			result.push_back(picture);
	}
	for (PictureObject *picture : scene->_roamingPictures) {
		if (picture->_id == objectId)
			result.push_back(picture);
	}
	for (Selection *selection : scene->_selections) {
		if (selection->_id == objectId)
			result.push_back(selection);
	}
	const Common::Array<AniObject *> &anis = scene->_roamingObjects.empty() ? scene->_aniObjects : scene->_renderableAnis;
	for (AniObject *ani : anis) {
		if (ani->_id == objectId)
			result.push_back(ani);
	}
}

// CAniObject::FindMovement(0): the first movement (the original keeps a map ordered by id)
Movement *firstMovement(AniObject *ani) {
	Movement *first = nullptr;
	for (Movement *movement : ani->_movements) {
		if (!first || movement->_id < first->_id)
			first = movement;
	}
	return first;
}

// Command type of the Android build (the "cmd" of objhints.xml, CCommand +32), as in the queues
// (renames/command_kinds.csv, docs/command-kinds.md); -1 when the engine has no kind for it
int commandKind(int androidType) {
	switch (androidType) {
	case 1:
		return kCmdShow;
	case 2:
		return kCmdHide;
	case 3:
		return kCmdStartMovement;
	case 5:
		return kCmdMessage;
	case 6:
		return kCmdSetScene;
	case 7:
		return kCmdSound;
	case 9:
		return kCmdStartSliding;
	case 12:
		return kCmdUser;
	case 14:
		return kCmdAddInvItem;
	case 15:
		return kCmdRemoveInvItem;
	case 20:
		return kCmdSetFlags;
	case 22:
		return kCmdPause;
	case 24:
		return kCmdQueue;
	case 25:
		return kCmdSetStatic;
	default:
		warnOnce("CObjHelperHint: the command type of objhints.xml has no kind in the engine");
		return -1;
	}
}

} // End of anonymous namespace

// CObjHelper::CObjHelper (160A6C)
ObjHelper::ObjHelper() {
}

void ObjHelper::reset() {
	_x = 0;
	_y = 0;
	_delay = 0;
	_time = 0;
	_percent = 0;
	_innerLeft = 0;
	_innerRight = 0;
}

// CObjHelper::Init (160AD0)
void ObjHelper::init(const XmlNode &node) {
	const Common::String name = node.name();
	_delay = node.attrInt("delay", 0);
	_percent = node.attrInt("percent", 0);
	if (name == "SCENE_INFO") {
		_fallUpType = node.attrBool("fallUpType", false);
		if (_fallUpType) {
			_offsetX = node.attrFloat("fallUpOffsetX", 0.0f);
			_offsetY = node.attrFloat("fallUpOffsetY", 0.0f);
		}
		if (node.checkAttr("fallUpLeftBorder"))
			_fallUpLeftBorder = node.attrFloat("fallUpLeftBorder", 0.0f);
		else
			_fallUpLeftBorder = 0.0f;
		if (node.checkAttr("fallUpRightBorder"))
			_fallUpRightBorder = node.attrFloat("fallUpRightBorder", 0.0f);
		else
			_fallUpRightBorder = 0.0f;
		if (node.checkAttr("innerLeft")) {
			_innerLeft = node.attrInt("innerLeft", 0);
			_innerRight = node.attrInt("innerRight", 0);
		}
	}
}

// CObjHelper::ChanceToShowObjHelper (160A80)
bool ObjHelper::chanceToShowObjHelper() {
	const uint32 chance = random31() % 100;
	if (_percent < chance) {
		_time = 0;
		return false;
	}
	return true;
}

// CObjHelper::TimeCounting (160A9C)
bool ObjHelper::timeCounting(uint32 elapsed) {
	if (_time < _delay) {
		_time = elapsed + _time;
		return true;
	}
	return false;
}

// CObjHelper::RefreshPos (1610F4)
bool ObjHelper::refreshPos(Scene *scene, uint32 a3, uint32 a4, uint32 a5, bool a6) {
	_x = static_cast<float>(random31() % a5 + a3);
	const int random = random31();
	_y = static_cast<float>(a4) - static_cast<float>(random % g_ngi->_objHelperManager->getOffsetY());
	if (a6) {
		if (_fallUpLeftBorder > _x)
			_x = _fallUpLeftBorder;
		const float sceneX = static_cast<float>(scene->_x);
		const float right = (sceneX + static_cast<float>(g_ngi->gameWidth())) - _fallUpRightBorder;
		if (right < _x)
			_x = right;
	}
	if (static_cast<float>(_innerLeft) <= _x)
		return static_cast<float>(_innerRight) < _x;
	return true;
}

// CObjHelperManager::CObjHelperManager (16104C): the CGObject base is not ported
ObjHelperManager::ObjHelperManager() {
	Scene *common = g_ngi->findScene(SC_COMMON);
	if (common)
		_helperAni = common->findAniObjectById(ANI_OBJHELPER, 0);
	_helperType = 0;
	_sceneId = 0;
	// +44: new CGuiText (CGuiText::CGuiText, 0x5C bytes)
	warnOnce("CObjHelperManager::CObjHelperManager: the CGuiText of the count (+44) is not created (the GUI of the engine has no text that is made at run time)");
}

// CObjHelperManager::~CObjHelperManager (160FE4): the map is erased and the text is deleted
ObjHelperManager::~ObjHelperManager() {
}

// CObjHelperManager::Init (161594)
void ObjHelperManager::init(const char *path) {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(path));
	if (!document) {
		warning("Could not read %s", path);
		return;
	}
	const XmlNode &root = document->first();
	_action = root.attrInt("action", 0);
	_zone = root.attrInt("zone", 0);
	_leftBorder = root.attrInt("leftBorder", 0);
	_rightBorder = root.attrInt("rightBorder", 0);
	_offsetY = root.attrInt("offsetY", 0);
	const XmlNode &defInfo = root.child("DEF_INFO");
	// the original CObjHelper is one local: fields after +21 keep the last iteration's values
	ObjHelper helper;
	for (uint i = 0; i < root.childCount(); i++) {
		// the original's CXmlNode::AppendAttr attributes are appended to the child
		XmlNode &node = const_cast<XmlNode &>(root[i]);
		const Common::String name = node.name();
		helper.reset();
		if (name == "SCENE_INFO") {
			if (!node.checkAttr("innerLeft")) {
				node.appendAttr("delay", defInfo.attrStr("delay", ""));
				node.appendAttr("percent", defInfo.attrStr("percent", ""));
			}
			node.appendAttr("fallUpOffsetX", defInfo.attrStr("fallUpOffsetX", ""));
			node.appendAttr("fallUpOffsetY", defInfo.attrStr("fallUpOffsetY", ""));
			if (!node.checkAttr("fallUpType"))
				node.appendAttr("fallUpType", defInfo.attrStr("fallUpType", ""));
		}
		helper.init(node);
		uint32 key = 0;
		if (name == "SCENE_INFO")
			key = findId(node.attrStr("scene", ""));
		// std::map::insert: an entry that exists stays
		if (!_helpers.contains(key))
			_helpers[key] = helper;
	}
	debugC(1, kDebugXML, "Loaded %u object helper settings from %s", _helpers.size(), path);
}

// CObjHelperManager::GetSavePath (160F48): the path of the saves (CPathManager) and "objhelper.sav"
Common::String ObjHelperManager::getSavePath() const {
	warnOnce("CObjHelperManager::GetSavePath: CPathManager is not ported, only the file name is given");
	return "objhelper.sav";
}

// CObjHelperManager::GetXmlData (1609F0): OBJHELPER with objHelperCount (CXmlSerializer)
void ObjHelperManager::getXmlData() {
	warnOnce("CObjHelperManager::GetXmlData: the XML serializer of CGObject::SaveXml is not ported, objhelper.sav is not written");
}

// CObjHelperManager::SetXmlData (160E20)
void ObjHelperManager::setXmlData(const XmlNode &node) {
	_count = node.attrInt("objHelperCount", 0);
	hidePipeAction();
	hidePipeZone();
	showPipeAction();
	showPipeZone();
}

// CObjHelperManager::GetXmlData (1609F0), SetXmlData (160E20)
void ObjHelperManager::syncGame(Common::Serializer &s) {
	s.syncAsUint16LE(_count);
	if (s.isLoading()) {
		hidePipeAction();
		hidePipeZone();
		showPipeAction();
		showPipeZone();
	}
}

// CObjHelperManager::IsHitObjHelper (160C0A): circle of the glow width sitting on its bottom edge
bool ObjHelperManager::isHitObjHelper(Scene *scene, float x, float y) const {
	if (!_helperAni)
		return false;
	if (!(_helperAni->_flags & 4))
		return false;
	// CVisibleObject::GetX / GetY (vtable 96, 100): top left of the texture
	const Common::Point position = _helperAni->getPosition();
	const Common::Point size = _helperAni->getSize();
	const float centerX = static_cast<float>(position.x) + static_cast<float>(size.x) * 0.5f;
	const float bottom = static_cast<float>(position.y) + static_cast<float>(size.y);
	const float centerY = bottom - static_cast<float>(size.x) * 0.5f;
	const float distance = sqrtf((x - centerX) * (x - centerX) + (y - centerY) * (y - centerY));
	return distance < static_cast<float>(size.x) * 0.5f;
}

// CObjHelperManager::ShowObjHelperCount (160CD8): no caller in the Android build
void ObjHelperManager::showObjHelperCount() {
	warnOnce("CObjHelperManager::ShowObjHelperCount: the CGuiText of the count is not ported");
}

// CObjHelperManager::UpdateObjHelperCount (160E04): CGuiText::SetText(count)
void ObjHelperManager::updateObjHelperCount() {
	warnOnce("CObjHelperManager::UpdateObjHelperCount: the CGuiText of the count is not ported");
}

// CObjHelperManager::ShowObjHelperActionMessage (160E50): caller CInventoryController::OnGuiEvent
void ObjHelperManager::showObjHelperActionMessage() {
	hidePipeAction();
	hidePipeZone();
	warnOnce("CHelp::Show (CObjHelperManager::ShowObjHelperActionMessage): CHelp is not ported");
}

// CObjHelperManager::ShowObjHelperZoneMessage (160E94): no caller in the Android build
void ObjHelperManager::showObjHelperZoneMessage(Scene *scene) {
	const uint16 zone = _zone;
	const uint16 count = _count;
	if (zone <= count) {
		_count = count - zone;
		hidePipeZone();
		hidePipeAction();
		if (g_ngi->_objHelperHint)
			g_ngi->_objHelperHint->showObjHelperHint(scene);
	}
}

// CObjHelperManager::GetHelperType (160EF0)
void ObjHelperManager::getHelperType() {
	const uint32 random = random31();
	_helperType = random % 2 != 0;
}

// CObjHelperManager::SetWinParam (160F18): CRender +36 is the width of the base screen
void ObjHelperManager::setWinParam(Scene *scene) {
	const uint32 width = g_ngi->gameWidth();
	_areaWidth = width - _rightBorder;
	_areaLeft = floatToUint(static_cast<float>(_leftBorder) + static_cast<float>(scene->_x));
	_areaTop = floatToUint(static_cast<float>(scene->_y));
}

// CObjHelperManager::SetScId (161212)
void ObjHelperManager::setScId(Scene *scene) {
	const uint32 sceneId = scene->_sceneId;
	if (!_helpers.contains(sceneId))
		_sceneId = 0;
	else
		_sceneId = sceneId;
}

ObjHelper *ObjHelperManager::findHelper(uint32 sceneId) {
	Common::HashMap<uint32, ObjHelper>::iterator it = _helpers.find(sceneId);
	if (it == _helpers.end())
		return nullptr;
	return &it->_value;
}

// CObjHelperManager::ShowObjHelper (161238)
void ObjHelperManager::showObjHelper(Scene *scene) {
	const uint32 random = random31();
	ObjHelper *found = findHelper(_sceneId);
	if (!found) {
		warning("STUB/untested: CObjHelperManager::ShowObjHelper: no settings for the scene %u (not even the defaults)", _sceneId);
		return;
	}
	// the original copies the settings (10 words) into a local CObjHelper
	ObjHelper helper = *found;
	if (helper.needFallUp())
		getHelperType();
	else
		_helperType = 0;
	if (helper.refreshPos(scene, _areaLeft, _areaTop, _areaWidth, _helperType == 1)) {
		int side = random & 1;
		addAniCopy(scene, _helperAni);
		const int type = _helperType;
		if (type == 0) {
			_helperAni->setPosition(Common::Point(static_cast<int>(helper.getX()), static_cast<int>(helper.getY())));
			scene->runQueueWithAni(side == 0 ? QU_OBJHELPER_STARTBEARDED_UPDOWN : QU_OBJHELPER_STARTBEARDED_UPDOWN_MIRROR, _helperAni, 3);
			_helperAni->_flags |= 4;
			return;
		}
		if (type != 1)
			return;
		const float x = helper.getX();
		const float sceneX = static_cast<float>(scene->_x);
		float offsetX;
		float offsetY;
		helper.getOffset(offsetX, offsetY);
		const float left = sceneX + offsetX;
		const bool leftOfRange = x < left + helper.getFallUpLeftBorder();
		int newSide = 0;
		bool inRange = false;
		if (!leftOfRange) {
			const float x2 = helper.getX();
			const float sceneX2 = static_cast<float>(scene->_x);
			const float right = sceneX2 + static_cast<float>(g_ngi->gameWidth());
			helper.getOffset(offsetX, offsetY);
			const float limit = right - offsetX;
			if (x2 <= limit - helper.getFallUpRightBorder())
				inRange = true;
			else
				newSide = type;
		}
		if (!inRange)
			side = newSide;
		const float x3 = helper.getX();
		helper.getOffset(offsetX, offsetY);
		_helperAni->setPosition(Common::Point(static_cast<int>(x3), static_cast<int>(offsetY)));
		scene->runQueueWithAni(QU_OBJHELPER_STARTBEARDED + side, _helperAni, 3);
		_helperAni->_flags |= 4;
	}
}

// CObjHelperManager::HideObjHelper (1613E8)
void ObjHelperManager::hideObjHelper(Scene *scene) {
	// CVisibleObject::StopQueue
	if (MessageQueue *queue = _helperAni->getMessageQueue())
		queue->stop(false);
	_helperAni->_flags &= ~4;
	_helperAni->setStatic(ST_OBJHELPER_EMPTY, false);
	scene->removeAni(_helperAni);
	if (ObjHelper *helper = findHelper(_sceneId))
		helper->setTime(0);
}

// CObjHelperManager::CatchObjHelper (161434): called by CFPController::OnMouseLKeyUpTop
bool ObjHelperManager::catchObjHelper(Scene *scene, float x, float y) {
	const bool hit = isHitObjHelper(scene, x, y);
	if (hit) {
		++_count;
		hideObjHelper(scene);
		showPipeAction();
		showPipeZone();
	}
	return hit;
}

// CObjHelperManager::UpdateObjHelper (161460): no caller in the Android build, flags unknown
void ObjHelperManager::updateObjHelper(Scene *scene, uint32 elapsed, bool a3, bool a4) {
	setScId(scene);
	if (_helperAni->_flags & 4) {
		if (!_helperAni->getMessageQueue())
			hideObjHelper(scene);
	} else if (!a3 && a4) {
		ObjHelper *helper = findHelper(_sceneId);
		if (helper && !helper->timeCounting(elapsed)) {
			helper = findHelper(_sceneId);
			if (helper->chanceToShowObjHelper())
				showObjHelper(scene);
		}
	}
	setWinParam(scene);
	updateObjHelperCount();
}

// CObjHelperHint::CObjHelperHint (160714)
ObjHelperHint::ObjHelperHint() {
	Scene *common = g_ngi->findScene(SC_COMMON);
	if (common)
		_template = common->findAniObjectById(ANI_REACT, 0);
}

// CObjHelperHint::~CObjHelperHint (1606AC): the copies are not deleted
ObjHelperHint::~ObjHelperHint() {
}

// CObjHelperHint::Init (160824)
void ObjHelperHint::init(const char *path) {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(path));
	if (!document) {
		warning("Could not read %s", path);
		return;
	}
	const XmlNode &root = document->first();
	for (uint i = 0; i < root.childCount(); i++) {
		const Common::String name = root[i].name();
		if (name == "OBJ") {
			Item item;
			item.objectId = findId(root[i].attrStr("id", ""));
			item.command = root[i].attrInt("cmd", 14);
			_items.push_back(item);
		}
	}
	debugC(1, kDebugXML, "Loaded %u object hints from %s", _items.size(), path);
}

// CObjHelperHint::CheckHintable (1603D4)
bool ObjHelperHint::checkHintable(Interact *interaction) {
	for (const Item &item : _items) {
		if (interaction->_objectId == item.objectId) {
			const int kind = commandKind(item.command);
			if (interaction->_messageQueue && kind != -1 && interaction->_messageQueue->getCommandNumByType(kind) != -1)
				return true;
		}
	}
	return false;
}

// CObjHelperHint::InitAniObjs (160404)
void ObjHelperHint::initAniObjs(Scene *scene) {
	Common::Array<Interact *> interactions;
	getGameLoaderInteractionController()->getAllRunnableInteractions(scene, interactions);
	for (Interact *interaction : interactions) {
		if (!checkHintable(interaction))
			continue;
		GameObject *object = interaction->getObject();
		if (!object)
			continue;
		Common::Array<GameObject *> targets;
		findVisibleObjectAllCopy(scene, object->_id, targets);
		for (GameObject *target : targets) {
			// ordered by object address; one already in the map keeps its glow (the original loses it)
			uint pos = 0;
			while (pos < _aniObjs.size() && reinterpret_cast<uintptr>(_aniObjs[pos].object) < reinterpret_cast<uintptr>(target))
				pos++;
			if (pos < _aniObjs.size() && _aniObjs[pos].object == target)
				continue;
			if (!_template) {
				warning("STUB/untested: CObjHelperHint::InitAniObjs: ANI_REACT of SC_COMMON is not there");
				return;
			}
			AniObject *ani = new AniObject(_template);
			const Vector2 center = target->getCenterF();
			ani->setCenterF(center.x, center.y);
			HintAni entry;
			entry.object = target;
			entry.ani = ani;
			_aniObjs.insert_at(pos, entry);
		}
	}
}

// CObjHelperHint::ShowObjHelperHint (160578)
void ObjHelperHint::showObjHelperHint(Scene *scene) {
	initAniObjs(scene);
	for (const HintAni &entry : _aniObjs) {
		AniObject *ani = entry.ani;
		if (Movement *movement = firstMovement(ani))
			ani->startMovement(movement->_id, 0, -1);
		addAniCopy(scene, ani);
		ani->_flags |= 4;
	}
}

// CObjHelperHint::HideObjHelperHint (1605DA)
void ObjHelperHint::hideObjHelperHint(Scene *scene) {
	for (const HintAni &entry : _aniObjs) {
		entry.ani->_flags &= ~4;
		scene->removeAni(entry.ani);
	}
}

// CObjHelperHint::ClearAniObjs (160628): the copies are not deleted
void ObjHelperHint::clearAniObjs() {
	if (!_aniObjs.empty())
		_aniObjs.clear();
}

// CObjHelperHint::CheckObjHelperHint (16064A): glows of invisible objects stop, all stop when idle
void ObjHelperHint::checkObjHelperHint(Scene *scene) {
	if (!_aniObjs.empty()) {
		bool allStopped = true;
		for (const HintAni &entry : _aniObjs) {
			if (!(entry.object->_flags & 4))
				entry.ani->stopMovement();
			if (entry.ani->_movement)
				allStopped = false;
			else
				entry.ani->_flags &= ~4;
		}
		if (allStopped) {
			hideObjHelperHint(scene);
			clearAniObjs();
		}
	}
}

} // End of namespace NGI
