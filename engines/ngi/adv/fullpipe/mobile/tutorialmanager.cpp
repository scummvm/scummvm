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
#include "ngi/font.h"
#include "ngi/objects.h"
#include "ngi/pathmanager.h"
#include "ngi/scene.h"
#include "ngi/xmlwriter.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/tutorialmanager.h"

namespace NGI {

namespace Fullpipe {

// CTutorial::CTutorial
Tutorial::Tutorial() {
}

void TutorialManager::relocalize() {
	for (Tutorial *tutorial : _tutorials)
		tutorial->_text = g_ngi->retranslate(tutorial->_text);
}

// CTutorial::Init (1A5800)
bool Tutorial::init(const XmlNode &node) {
	_id = node.attrStr("id", "");
	_sceneId = g_ngi->_gameProject->_objectIds.find(node.attrStr("scene", ""));
	_text = g_ngi->_textContainer->getText(node.attrStr("text_id", ""));
	_isExtra = node.attrBool("isExtra", false);
	_isArcade = node.attrBool("isArcade", false);
	_deferredFinish = node.attrBool("deferredFinish", false);
	_leftOffset = 0;
	_topOffset = 0;
	_rightOffset = 0;
	_bottomOffset = 0;
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		if (child.name() == "BEARDED") {
			_isMirror = child.attrBool("isMirror", false);
			_beardedX = child.attrFloat("posX", 0.0f);
			_beardedY = child.attrFloat("posY", 0.0f);
		} else if (child.name() == "CLOUD") {
			_isButton = child.attrBool("isButton", false);
			_viewButton = child.attrInt("viewButton", 0);
			_view = child.attrInt("view", 0);
		} else if (child.name() == "TEXT") {
			_leftOffset = child.attrFloat("left_offset", 0.0f);
			_topOffset = child.attrFloat("top_offset", 0.0f);
			_rightOffset = child.attrFloat("right_offset", 0.0f);
			_bottomOffset = child.attrFloat("bottom_offset", 0.0f);
		} else if (child.name() == "ARROW") {
			TutorialArrow arrow;
			arrow.shown = child.attrBool("is", false);
			arrow.x = child.attrFloat("posX", 0.0f);
			arrow.y = child.attrFloat("posY", 0.0f);
			// "fitTo" moves the arrow by the margin of the wide screen (CRender +8 + +24)
			const Common::String fitTo = child.attrStr("fitTo", "");
			if (fitTo == "left")
				arrow.x -= g_ngi->_render._marginX + g_ngi->_render._offsetX;
			if (fitTo == "right")
				arrow.x += g_ngi->_render._marginX + g_ngi->_render._offsetX;
			if (child.checkAttr("obj"))
				arrow.objectId = g_ngi->_gameProject->_objectIds.find(child.attrStr("obj", ""));
			if (child.checkAttr("scene"))
				arrow.sceneId = g_ngi->_gameProject->_objectIds.find(child.attrStr("scene", ""));
			if (child.checkAttr("offset")) {
				const XmlVector2 offset = child.attrVector2("offset", 0, 0);
				arrow.offsetX = offset.x;
				arrow.offsetY = offset.y;
			}
			arrow.view = child.attrInt("view", 0);
			arrow.angle = child.attrInt("angle", 0);
			_arrows.push_back(arrow);
		}
	}
	_state = 1;
	return true;
}

// CTutorial::SetXmlData (1A2C14): the state 3 is read back as 2
void Tutorial::setXmlData(const XmlNode &node) {
	const int state = node.attrInt("curState", 0);
	_state = state == 3 ? 2 : state;
}

// CTutorialManager::CTutorialManager
TutorialManager::TutorialManager() {
}

// CTutorialManager::~CTutorialManager
TutorialManager::~TutorialManager() {
	for (uint i = 0; i < _tutorials.size(); i++)
		delete _tutorials[i];
}

// CTutorialManager::Init (1A6578)
void TutorialManager::init(const char *path) {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(path));
	if (!document) {
		warning("Could not read %s", path);
		return;
	}
	const XmlNode &root = *document->first();
	for (uint i = 0; i < root.childCount(); i++) {
		if (root[i].name() != "TUTORIAL")
			continue;
		Tutorial *tutorial = findTutorial(root[i].attrStr("id", ""));
		if (!tutorial) {
			tutorial = new Tutorial();
			_tutorials.push_back(tutorial);
		}
		tutorial->init(root[i]);
	}
	debugC(1, kDebugXML, "Loaded %u tutorials from %s", _tutorials.size(), path);
}

// CTutorialManager::FindTutorial (1A2CE2)
Tutorial *TutorialManager::findTutorial(const Common::String &id) const {
	for (uint i = 0; i < _tutorials.size(); i++) {
		if (_tutorials[i]->_id == id)
			return _tutorials[i];
	}
	return nullptr;
}

// CTutorialManager::CleanXml (1A2D44): the tutorials wait again, TUTORIAL_LAST is for the scene 3
void TutorialManager::cleanXml() {
	_active = true;
	for (uint i = 0; i < _tutorials.size(); i++)
		_tutorials[i]->setState(1);
	if (Tutorial *last = findTutorial("TUTORIAL_LAST"))
		last->_sceneId = SC_3;
}

// CTutorialManager::FinishTutorial (1A2DA4)
void TutorialManager::finishTutorial(const Common::String &id) {
	if (Tutorial *tutorial = findTutorial(id))
		tutorial->setState(4);
}

// CTutorialManager::IsTutorialCompleted (1A2DDC): all completed when the manager is inactive
bool TutorialManager::isTutorialCompleted() const {
	if (!_active)
		return true;
	return findTutorial("TUTORIAL_LAST")->_state == 4;
}

// CTutorialManager::FindActiveTutorial (1A2E20)
Tutorial *TutorialManager::findActiveTutorial() const {
	for (uint i = 0; i < _tutorials.size(); i++) {
		if (_tutorials[i]->_state == 2)
			return _tutorials[i];
	}
	return nullptr;
}

// CTutorialManager::FinishActiveTutorial (1A2E42): a tutorial that finishes deferred is 3, else 4
void TutorialManager::finishActiveTutorial() {
	if (Tutorial *tutorial = findActiveTutorial())
		tutorial->setState(tutorial->_deferredFinish ? 3 : 4);
}

// CTutorialManager::ShowTutorial (1A2F9C)
bool TutorialManager::showTutorial(Tutorial *tutorial) {
	if (!tutorial || tutorial->_state != 2)
		return false;
	if (_active || tutorial->_isExtra) {
		g_ngi->pushScene(SC_TUTORIAL);
		return true;
	}
	tutorial->setState(4);
	return false;
}

// CTutorialManager::Deactivate (1A2FD8)
void TutorialManager::deactivate(bool sendMessage) {
	_active = false;
	for (uint i = 0; i < _tutorials.size(); i++) {
		if (!_tutorials[i]->_isExtra && !_tutorials[i]->_isArcade)
			_tutorials[i]->setState(4);
	}
	if (sendMessage)
		g_ngi->getSceneInStack(0)->message("MSG_GAMECENTER_TRY", "", nullptr);
}

// CTutorialManager::ActivateTutorialAnyScene (1A3064): when the scene stack has only one scene
bool TutorialManager::activateTutorialAnyScene(const Common::String &id) {
	Tutorial *tutorial = findTutorial(id);
	if (!tutorial)
		return false;
	if (g_ngi->_sceneStack.size() != 1)
		return false;
	if (tutorial->_state == 1) {
		finishActiveTutorial();
		tutorial->setState(2);
		showTutorial(tutorial);
		return true;
	}
	if (tutorial->_state == 2) {
		showTutorial(tutorial);
		return true;
	}
	return false;
}

// CTutorialManager::ActivateTutorial (1A30D6): the tutorial of the current scene
bool TutorialManager::activateTutorial(const Common::String &id) {
	Tutorial *tutorial = findTutorial(id);
	if (!tutorial)
		return false;
	if (tutorial->_state == 1 && g_ngi->getCurrentScene()->_sceneId == tutorial->_sceneId) {
		finishActiveTutorial();
		tutorial->setState(2);
	} else if (!(tutorial->_state == 2 && g_ngi->getCurrentScene()->_sceneId == tutorial->_sceneId)) {
		return false;
	}
	showTutorial(tutorial);
	return true;
}

// CTutorialManager::SetXmlData (1A314C): "isActive" and the state of the tutorials by their index
void TutorialManager::setXmlData(const XmlNode &node) {
	_active = node.attrInt("isActive", 0) != 0;
	for (uint i = 0; i < node.childCount(); i++) {
		if (_tutorials.size() > i && node[i].name() == "TUTORIAL")
			_tutorials[i]->setXmlData(node[i]);
	}
}

// CTutorial::GetXmlData (1A2AFC)
void Tutorial::getXmlData(Common::String &text) const {
	xmlOpenNodeWithAttr(text, "TUTORIAL");
	xmlSerializeU32(text, "curState", _state);
	xmlCloseNodeWithAttr(text);
}

// CTutorialManager::GetSavePath (1A3240)
Common::String TutorialManager::getSavePath(bool temp) {
	return PathManager::savePath(temp) + "/tutorials.sav";
}

// CTutorialManager::GetXmlData (1A2B70)
void TutorialManager::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "TUTORIALS");
	xmlSerializeInt(text, "isActive", _active);
	xmlStartChildren(text);
	for (const Tutorial *tutorial : _tutorials)
		tutorial->getXmlData(text);
	xmlCloseNode(text, "TUTORIALS");
}

// CTutorialManager::GetXmlData, CTutorial::GetXmlData; a loaded state 3 is 2
void TutorialManager::syncGame(Common::Serializer &s) {
	s.syncAsByte(_active);

	uint32 count = _tutorials.size();
	s.syncAsUint32LE(count);
	for (uint32 i = 0; i < count; i++) {
		int32 state = i < _tutorials.size() ? _tutorials[i]->_state : 0;
		s.syncAsSint32LE(state);
		if (s.isLoading() && i < _tutorials.size())
			_tutorials[i]->_state = state == 3 ? 2 : state;
	}
}

} // End of namespace Fullpipe

} // End of namespace NGI
