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


#include "common/archive.h"
#include "common/debug.h"
#include "common/serializer.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/pathmanager.h"
#include "ngi/xmlwriter.h"
#include "ngi/gameloader.h"
#include "ngi/objects.h"
#include "ngi/anihandler.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/mobile/chaptermanager.h"
#include "ngi/adv/fullpipe/mobile/chaptercontroller.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/fpcontroller.h"
#include "ngi/scene.h"
#include "ngi/messages.h"
#include "ngi/xmlnode.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/adv/fullpipe/mobile/taskmanager.h"

namespace NGI {

namespace Fullpipe {

// CChapter::Init (1480BC): always answers 1
void Chapter::init(const XmlNode &node) {
	_id = node.attrStr("id", "");
	_countShow = node.attrInt("m_countShow", 0);
	for (uint i = 0; i < node.childCount(); i++) {
		const Common::String &name = node[i].name();
		if (name == "START") {
			_startTextId = node[i].attrStr("text_id", "");
		} else if (name == "FINISH") {
			_finishTextId = node[i].attrStr("text_id", "");
		} else if (name == "CHARACTERS") {
			for (uint j = 0; j < node[i].childCount(); j++) {
				if (node[i][j].name() == "CHARACTER")
					_characters.push_back(node[i][j].attrStr("id", ""));
			}
		}
	}
}

// CChapter::LoadParam (147878)
void Chapter::loadParam(const XmlNode &node) {
	_countShow = node.attrInt("countShow", 0);
}

// CChapter::EnableChapterCharacters
void Chapter::enableChapterCharacters() {
	for (const Common::String &character : _characters) {
		Command cmd(kCmdUser);
		cmd.setParamString("type", "ENABLE_CHARACTER");
		cmd.setParamString("persId", character);
		g_ngi->getCurrentScene()->execCmd(&cmd, 1);
	}
}

void Chapter::syncGame(Common::Serializer &s) {
	s.syncAsSint32LE(_countShow);
}

ChapterManager::ChapterManager() {
	_timeStart = g_system->getMillis();
}

ChapterManager::~ChapterManager() {
	clear();
}

void ChapterManager::clear() {
	for (Chapter *chapter : _chapters)
		delete chapter;
	_chapters.clear();
}

// CChapterManager::Init (148AF8)
bool ChapterManager::init(const Common::Path &path) {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(SearchMan.createReadStreamForMember(path), path.toString()));
	if (!document)
		return false;

	const XmlNode &chapters = *document->first();
	int number = 0;
	for (uint i = 0; i < chapters.childCount(); i++) {
		if (chapters[i].name() != "CHAPTER")
			continue;
		Chapter *chapter = findChapter(Common::String(chapters[i].attrStr("id", "")));
		if (chapter) {
			chapter->loadParam(chapters[i]);
		} else {
			chapter = new Chapter;
			chapter->init(chapters[i]);
			chapter->_number = ++number; // CChapter::SetNumberChapter
			_chapters.push_back(chapter);
		}
	}

	return true;
}

// CChapterManager::CleanXml (148CD0): back to the start of the game
void ChapterManager::cleanXml() {
	_activeChapter = 0;
	init(Common::Path("data/chapter.xml"));
}

Chapter *ChapterManager::findChapter(const Common::String &id) const {
	for (Chapter *chapter : _chapters) {
		if (chapter->_id == id)
			return chapter;
	}
	return nullptr;
}

Chapter *ChapterManager::findChapter(int number) const {
	for (Chapter *chapter : _chapters) {
		if (chapter->_number == number)
			return chapter;
	}
	return nullptr;
}

// CChapterManager::SetActiveChapter
void ChapterManager::setActiveChapter(int chapter) {
	if (_activeChapter >= chapter)
		return;

	// the ending chapter gets its counters (ACHIEVEMENT_CHAPTER_n, ACHIEVEMENT_HELPLESS_CHAPTER_n)
	if (g_ngi->_achievementsManager) { // the chapter is set while loading, before the manager exists
		g_ngi->_achievementsManager->addActivatingCounter(Common::String::format("ACHIEVEMENT_CHAPTER_%d", _activeChapter), 100, "UNDEF");
		g_ngi->_achievementsManager->addActivatingCounter(Common::String::format("ACHIEVEMENT_HELPLESS_CHAPTER_%d", _activeChapter), 100, "UNDEF");
	}

	if (_activeChapter != 0) {
		// (the original reports the time spent and the hints used to its analytics here)
		_timeStart = g_system->getMillis();
		if (Chapter *ended = findChapter(_activeChapter))
			ended->enableChapterCharacters();
	}

	_activeChapter = chapter;

	const Chapter *started = findChapter(_activeChapter);
	notifyNotebook("ACTIVE_CHAPTER_CHANGED", started ? started->_id : Common::String());
}

void ChapterManager::showChapterDialog(const Common::String &id, bool isStart) {
	Chapter *chapter = findChapter(id);
	if ((chapter->_countShow == 1 && isStart) || (chapter->_countShow == 2 && !isStart))
		return;

	// the controller of the scene SC_CHAPTER gets the chapter, then the scene is pushed
	Scene *scene = g_ngi->findScene(SC_CHAPTER);
	static_cast<ChapterController *>(scene->_controller.get())->showDialog(chapter, isStart);
	g_ngi->pushScene(SC_CHAPTER);
}

// CChapter::GetXmlData (147624)
void Chapter::getXmlData(Common::String &text) const {
	xmlOpenNodeWithAttr(text, "CHAPTER");
	xmlSerializeU32(text, "countShow", _countShow);
	xmlCloseNodeWithAttr(text);
}

// CChapter::SetXmlData (147764)
void Chapter::setXmlData(const XmlNode &node) {
	_countShow = node.attrInt("countShow", 0);
}

// CChapterManager::GetSavePath (147F60)
Common::String ChapterManager::getSavePath(bool temp) {
	return PathManager::savePath(temp) + "/chapter.sav";
}

// CChapterManager::GetXmlData (147698): "timeStart" is the time spent in the chapter
void ChapterManager::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "CHAPTERS");
	xmlSerializeInt(text, "activeChapter", _activeChapter);
	xmlSerializeInt(text, "timeStart", static_cast<int>(g_system->getMillis() - _timeStart));
	xmlStartChildren(text);
	for (const Chapter *chapter : _chapters)
		chapter->getXmlData(text);
	xmlCloseNode(text, "CHAPTERS");
}

// CChapterManager::SetXmlData (14777C): the children are in the order of chapter.xml
void ChapterManager::setXmlData(const XmlNode &node) {
	_activeChapter = node.attrInt("activeChapter", 0);
	_timeStart = g_system->getMillis() - node.attrInt("timeStart", 0);
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "CHAPTER")
			_chapters[i]->setXmlData(node[i]);
	}
}

// the part of the ScummVM savegame
void ChapterManager::syncGame(Common::Serializer &s) {
	s.syncAsSint32LE(_activeChapter);
	uint32 elapsed = g_system->getMillis() - _timeStart;
	s.syncAsUint32LE(elapsed);
	_timeStart = g_system->getMillis() - elapsed;
	for (Chapter *chapter : _chapters)
		chapter->syncGame(s);
}

} // End of namespace Fullpipe

} // End of namespace NGI
