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
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/interaction.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/xmlnode.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/mobile/help.h"

namespace NGI {

namespace {

// CIDList::FindId: 0 for an unknown name
int findId(const char *name) {
	uint32 id = 0;
	if (name[0])
		g_ngi->_gameProject->_objectIds.findId(name, id);
	return id;
}

// CScene::GetFirstPictureObject (11F79C): first of the picture map, ordered by id | copy << 16
PictureObject *firstPictureObject(Scene *scene) {
	PictureObject *first = nullptr;
	uint32 firstKey = 0;
	for (PictureObject *picture : scene->_pictureObjects) {
		const uint32 key = (uint16)picture->_id | ((uint32)(uint16)picture->_copyId << 16);
		if (!first || key < firstKey) {
			first = picture;
			firstKey = key;
		}
	}
	return first;
}

} // End of anonymous namespace

// CHelpItem::CHelpItem (1516EC)
HelpItem::HelpItem(uint id) {
	Scene *scene = g_ngi->findScene(SC_HELP);
	_object = scene->findVisibleObject(id, 0);
	_enabled = true;
	_chapter = 0;
}

// CHelpItem::~CHelpItem (15173C): the logic states and the lists are freed with the arrays
HelpItem::~HelpItem() {
}

// CHelpItem::AddInteraction (1521EC): scenes load on first use here, so an interaction that is not
// found is looked up again when the item is tried
void HelpItem::addInteraction(const Common::String &name) {
	HelpInteraction interaction;
	interaction._name = name;
	interaction._interaction = getGameLoaderInteractionController()->findInteractionByName(name);
	if (!interaction._interaction)
		warnOnce("CHelpItem::AddInteraction: an interaction of a scene that is not loaded yet is looked up when the help is shown");
	_interactions.push_back(interaction);
}

// CHelpItem::AddLogicState (15204C)
void HelpItem::addLogicState(const Common::String &title, const Common::String &state) {
	LogicState logicState;
	logicState._name = title;
	logicState._value = g_ngi->getStateValue(title, state.c_str());
	_logicStates.push_back(logicState);
}

// CHelpItem::SetXmlData (151920)
void HelpItem::setXmlData(const XmlNode &node) {
	_enabled = node.attrBool("enable", false);
}

// CHelpItem::GetXmlData (151808)
void HelpItem::syncGame(Common::Serializer &s) {
	s.syncAsByte(_enabled);
}

// CHelpItem::Hide (151A44): the visible flag of the picture (Android bit 1, flag 4 here) is cleared
void HelpItem::hide() {
	_object->_flags &= ~4;
}

// CHelpItem::TryShow (151C50): an enabled item shows when an interaction can run now
// (CInteract::CanBeRunnedNow(1)) or a logic state is the state of its object
bool HelpItem::tryShow() {
	if (!_enabled)
		return false;

	bool canRun = false;
	for (uint i = 0; i < _interactions.size(); i++) {
		if (!_interactions[i]._interaction)
			_interactions[i]._interaction = getGameLoaderInteractionController()->findInteractionByName(_interactions[i]._name);
		if (_interactions[i]._interaction && _interactions[i]._interaction->canBeRunNow(true)) {
			canRun = true;
			break;
		}
	}
	for (uint i = 0; i < _logicStates.size(); i++) {
		if (_logicStates[i]._value == g_ngi->getStateId(_logicStates[i]._name)) {
			_object->_flags |= 4;
			return true;
		}
	}
	if (canRun) {
		_object->_flags |= 4;
		return true;
	}
	return false;
}

// CHelpController::CHelpController (151A50)
HelpController::HelpController(int sceneId) : ISceneController(sceneId) {
}

// CHelpController::OnSceneInit (1516C0): the hero (FindAni(SC_COMMON, ANI_MAN)) and the size of
// the first picture of the scene
void HelpController::onSceneInit() {
	_hero = g_ngi->_aniMan;
	const Common::Point size = firstPictureObject(_scene)->getSize();
	_width = size.x;
	_height = size.y;
}

// CHelpController::CalculationPostHelp (151CF4): help centered over the hero, kept 5 px inside
// the game screen (CRender +36, +40); the result is the negative scroll of the help
void HelpController::calculationPostHelp(float &x, float &y, float centerX, float centerY, float sizeX, float sizeY, float scrollX, float scrollY) const {
	const int screenHeight = g_ngi->_backgroundSurface.h; // CRender +40
	const int screenWidth = g_ngi->gameWidth(); // CRender +36

	x = centerX - scrollX;
	const float halfHeight = _height * 0.5f;
	y = (centerY - scrollY) - (sizeY * 0.5f) - halfHeight;
	const float resultY = y;
	const float halfWidth = _width * 0.5f;
	if (x >= halfWidth + 5.0f) {
		const float limit = ((float)screenWidth - halfWidth) - 5.0f;
		if (x > limit)
			x = limit;
	} else {
		x = halfWidth + 5.0f;
	}
	float limitY = halfHeight + 5.0f;
	if (resultY < limitY) {
		y = limitY;
	} else {
		limitY = ((float)screenHeight - halfHeight) - 5.0f;
		if (resultY > limitY)
			y = limitY;
	}
	x = -x;
	y = -y;
}

// CHelpController::OnShow (151DEC)
void HelpController::onShow() {
	if (!_sceneInitDone) {
		_sceneInitDone = true;
		onSceneInit();
	}
	const Common::Point center = _hero->getCenter();
	const Common::Point size = _hero->getSize();
	Scene *below = g_ngi->getSceneInStack(0);
	float x;
	float y;
	calculationPostHelp(x, y, center.x, center.y, size.x, size.y, below->_x, below->_y);
	_scene->_x = (int)x;
	_scene->_y = (int)y;
}

// CHelpController::OnUpdate (151B78): the scene below goes on
void HelpController::onUpdate(uint32 elapsed) {
	g_ngi->getSceneInStack(0)->update(elapsed);
}

// CHelpController::OnMessage (151BF8): the scene below gets the messages
void HelpController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	g_ngi->getSceneInStack(0)->message(message, param, queue);
}

// CHelpController::OnMouseLKeyUp (151BBC)
bool HelpController::onMouseLKeyUp(uint32 id, float x, float y) {
	g_ngi->_help->hide();
	return true;
}

// CHelp::CHelp (151A7C): the controller of the scene SC_HELP is looked up, the chapter is 0
Help::Help() {
	if (Scene *scene = g_ngi->findScene(SC_HELP))
		_controller = scene->_controller.get();
}

// CHelp::~CHelp (151788)
Help::~Help() {
	for (uint i = 0; i < _items.size(); i++)
		delete _items[i];
}

// CHelp::Init (15226C): every HELP of the file is an item with its interactions and logic states
void Help::init(const char *path) {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(path));
	if (!document) {
		warning("Could not read %s", path);
		return;
	}
	const XmlNode &root = document->first();
	for (uint i = 0; i < root.childCount(); i++) {
		if (root[i].name() != "HELP")
			continue;
		HelpItem *item = new HelpItem(findId(root[i].attrStr("id", "")));
		_items.push_back(item);
		for (uint j = 0; j < root[i].childCount(); j++) {
			const XmlNode &child = root[i][j];
			if (child.name() == "INTERACTION")
				item->addInteraction(child.attrStr("id", ""));
			else if (child.name() == "LOGICSTATE")
				item->addLogicState(child.attrStr("title", ""), child.attrStr("state", ""));
		}
		item->_chapter = root[i].attrInt("enableChapter", 0);
	}
	debugC(1, kDebugXML, "Loaded %u help items from %s", _items.size(), path);
}

// CHelp::CleanXml (151A1E)
void Help::cleanXml() {
	_chapter = 0;
	for (uint i = 0; i < _items.size(); i++)
		_items[i]->cleanXml();
}

// CHelp::SetXmlData (151938): child i is item i (the index is checked here, not in the original)
void Help::setXmlData(const XmlNode &node) {
	_chapter = node.attrInt("chapter", 0);
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "HELP" && i < _items.size())
			_items[i]->setXmlData(node[i]);
	}
}

// CHelp::GetXmlData (15187C)
void Help::syncGame(Common::Serializer &s) {
	s.syncAsSint32LE(_chapter);
	for (uint i = 0; i < _items.size(); i++)
		_items[i]->syncGame(s);
}

// CHelp::SetChapter (151AE8)
void Help::setChapter(int chapter) {
	if (_chapter < chapter)
		_chapter = chapter;
}

// CHelp::DisableHelpWithId (151AF4)
void Help::disableHelpWithId(uint id) {
	for (uint i = 0; i < _items.size(); i++) {
		if ((uint)_items[i]->_object->_id == id)
			_items[i]->_enabled = false;
	}
}

// CHelp::OnShowScene (151B1C): the scenes of the arcades of the chapters 6 to 9 have their own help
void Help::onShowScene(int sceneId) {
	switch (sceneId) {
	case SC_27:
		disableHelpWithId(PIC_HELP_6_02);
		break;
	case SC_30:
		disableHelpWithId(PIC_HELP_7_02);
		break;
	case SC_34:
		disableHelpWithId(PIC_HELP_8_02);
		break;
	case SC_37:
		disableHelpWithId(PIC_HELP_9_02);
		break;
	case SC_FINAL1:
		disableHelpWithId(PIC_HELP_9_03);
		break;
	default:
		break;
	}
}

// CHelp::Hide (151B90)
void Help::hide() {
	for (uint i = 0; i < _items.size(); i++)
		_items[i]->hide();
	g_ngi->popScene();
}

// CHelp::Show (151E3C): if the first scene's controller allows help (CanShowHelp) the first item
// that shows pushes SC_HELP, widescreen margins follow the scene below, sounds resume
void Help::show() {
	if (g_ngi->_sceneStack.empty())
		return;
	Scene *scene = g_ngi->getSceneInStack(0);
	if (!sceneController(*scene).canShowHelp())
		return;
	for (uint i = 0; i < _items.size(); i++) {
		if (_items[i]->_chapter != _chapter)
			continue;
		if (_items[i]->tryShow()) {
			g_ngi->pushScene(SC_HELP);
			// CRender::SetSrcRect(width, height, "", drawOffset of the scene below): the black bars flag
			// comes from the scene on top (Scene::hasWidescreenBars)
			warnOnce("CHelp::Show: CRender::SetSrcRect with the size of the scene below is not ported (the widescreen bars follow the help scene)");
			g_ngi->_soundManager.resumeAll();
			return;
		}
	}
}

} // End of namespace NGI
