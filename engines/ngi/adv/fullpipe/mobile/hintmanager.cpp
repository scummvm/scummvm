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
#include "ngi/guimanager.h"
#include "ngi/objects.h"
#include "ngi/pathmanager.h"
#include "ngi/scene.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"
#include "ngi/adv/fullpipe/mobile/hintmanager.h"

namespace NGI {

namespace Fullpipe {

// CHintManager::CHintManager
HintManager::HintManager() {
}

// CHintManager::~CHintManager
HintManager::~HintManager() {
}

// CHintManager::Init (153098): the hint time (+24) is not set there, CleanXml makes it -1
void HintManager::relocalize() {
	for (auto &scene : _hints) {
		for (HintInfo &info : scene.second)
			info._text = g_ngi->retranslate(info._text);
	}
}

void HintManager::init(const char *path) {
	g_ngi->getFont("impact_20.fnt");
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(path));
	if (!document) {
		warning("Could not read %s", path);
		return;
	}
	const XmlNode &root = *document->first();
	for (uint i = 0; i < root.childCount(); i++) {
		if (root[i].name() != "HINT")
			continue;
		HintInfo info;
		info._text = g_ngi->getText(root[i].attrStr("text_id", ""));
		const XmlVector2 pos = root[i].attrVector2("pos", 150, 550);
		info._x = pos.x;
		info._y = pos.y;
		const XmlVector2 size = root[i].attrVector2("size", 520, 50);
		info._width = size.x;
		info._height = size.y;
		info._font = g_ngi->getFont(root[i].attrStr("font", "impact_20.fnt"));
		info._shown = false;
		info._hideCondition = false;
		const uint32 sceneId = g_ngi->_gameProject->_objectIds.find(root[i].attrStr("scene", ""));
		_hints[sceneId].push_back(info);
	}
	debugC(1, kDebugXML, "Loaded the hints of %u scenes from %s", (uint)_hints.size(), path);
}

// CHintManager::CleanXml (1525BA)
void HintManager::cleanXml() {
	for (auto &entry : _hints) {
		Common::Array<HintInfo> &hints = entry.second;
		for (uint i = 0; i < hints.size(); i++) {
			hints[i]._shown = false;
			hints[i]._time = -1;
			hints[i]._hideCondition = false;
		}
	}
}

// CHintManager::SetXmlData (152DEC). The index num is checked here (the original does not)
void HintManager::setXmlData(const XmlNode &node) {
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() != "HINT")
			continue;
		const uint32 sceneId = g_ngi->_gameProject->_objectIds.find(node[i].attrStr("scene", ""));
		auto it = _hints.find(sceneId);
		if (it == _hints.end())
			continue;
		it->second[node[i].attrInt("num", 0)]._shown = node[i].attrInt("show", 0) != 0;
	}
}

// CHintManager::GetSavePath (1527B8)
Common::String HintManager::getSavePath(bool temp) {
	return PathManager::savePath(temp) + "/hints.sav";
}

// CHintManager::GetXmlData (152660): the scene, the number and "show" of every hint
void HintManager::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "HINTS");
	xmlStartChildren(text);
	for (auto &entry : _hints) {
		for (uint i = 0; i < entry.second.size(); i++) {
			xmlOpenNodeWithAttr(text, "HINT");
			xmlSerializeString(text, "scene", g_ngi->_gameProject->_objectIds.findName(entry.first));
			xmlSerializeInt(text, "num", i);
			xmlSerializeInt(text, "show", entry.second[i]._shown);
			xmlCloseNodeWithAttr(text);
		}
	}
	xmlCloseNode(text, "HINTS");
}

// the part of the ScummVM savegame
void HintManager::syncGame(Common::Serializer &s) {
	for (auto &entry : _hints) {
		Common::Array<HintInfo> &hints = entry.second;
		for (uint i = 0; i < hints.size(); i++)
			s.syncAsByte(hints[i]._shown);
	}
}

// CHintManager::OnUpdate (15286C): after 10 s (9999 ms) with the hide condition (+29) it hides
void HintManager::onUpdate(uint32 elapsed) {
	for (auto &entry : _hints) {
		Common::Array<HintInfo> &hints = entry.second;
		for (uint i = 0; i < hints.size(); i++) {
			HintInfo &hint = hints[i];
			if (hint._time < 0)
				continue;
			hint._time += elapsed;
			if (hint._time > 9999 && hint._hideCondition) {
				hideHint(g_ngi->findScene(entry.first));
				hint._time = -1;
				hint._hideCondition = false;
			}
		}
	}
}

// CHintManager::ShowHint (152B70): a hint that was shown (SetShown) does not show again
void HintManager::showHint(Scene *scene, int num, int time) {
	if (!scene)
		return;
	if (_hints.find(scene->_sceneId) == _hints.end())
		return;
	if (_hints[scene->_sceneId][num]._shown)
		return;

	GuiText *element = static_cast<GuiText *>(scene->_guiManager->getElement("HINT_TEXT"));
	_hints[scene->_sceneId][num]._time = time;
	const HintInfo info = _hints[scene->_sceneId][num];
	if (!element) {
		element = new GuiText(*scene);
		element->_id = "HINT_TEXT";
		element->setAlign(BitmapFont::kAlignCenter);
		element->setVerticalAlign(BitmapFont::kVerticalBottom);
		scene->_guiManager->addGuiElement(element);
	}
	element->setFont(info._font);
	element->setText(info._text);
	element->setSize(info._width, info._height);
	element->setPos(info._x, info._y);
	element->show();
}

// CHintManager::HideHint (152834)
void HintManager::hideHint(Scene *scene) {
	if (!scene)
		return;
	if (GuiElement *element = scene->_guiManager->getElement("HINT_TEXT"))
		element->hide();
}

// CHintManager::SetShown (152CCC)
void HintManager::setShown(Scene *scene, int num) {
	if (!scene)
		return;
	if (_hints.find(scene->_sceneId) != _hints.end())
		_hints[scene->_sceneId][num]._shown = true;
}

// CHintManager::SetHideCondition (152D0C): only a hint that is shown (+24 >= 0) gets it
void HintManager::setHideCondition(Scene *scene, int num) {
	if (!scene)
		return;
	if (_hints.find(scene->_sceneId) == _hints.end())
		return;
	if (_hints[scene->_sceneId][num]._time >= 0)
		_hints[scene->_sceneId][num]._hideCondition = true;
}

} // End of namespace Fullpipe

} // End of namespace NGI
