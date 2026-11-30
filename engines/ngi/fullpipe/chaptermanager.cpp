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
#include "common/formats/xmlparser.h"
#include "common/serializer.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/objects.h"
#include "ngi/anihandler.h"
#include "ngi/fullpipe/achievements.h"
#include "ngi/fullpipe/chaptermanager.h"
#include "ngi/fullpipe/chaptercontroller.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/fpcontroller.h"
#include "ngi/scene.h"
#include "ngi/messages.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/taskmanager.h"

namespace NGI {

namespace {

// chapter.xml: CHAPTERS / CHAPTER (START, FINISH, CHARACTERS / CHARACTER); CHAPTER_CONTROLLER is read by the dialog
class ChapterXmlParser : public Common::XMLParser {
public:
	Common::Array<Chapter> _chapters;

private:
	CUSTOM_XML_PARSER(ChapterXmlParser) {
		XML_KEY(CHAPTERS)
			XML_KEY(CHAPTER)
				XML_PROP(id, true)
				XML_PROP(countShow, false)
				XML_KEY(START)
					XML_PROP(text_id, false)
				KEY_END()
				XML_KEY(FINISH)
					XML_PROP(text_id, false)
				KEY_END()
				XML_KEY(CHARACTERS)
					XML_KEY(CHARACTER)
						XML_PROP(id, true)
					KEY_END()
				KEY_END()
			KEY_END()
		KEY_END()
		// a second top-level element after CHAPTERS, read by the dialog (CChapterController::ReadSettingsXml)
		XML_KEY(CHAPTER_CONTROLLER)
			XML_PROP(text_appearance, false)
			XML_PROP(char_delay, false)
			XML_PROP(fadein_delay, false)
			XML_PROP(fadeout_delay, false)
			XML_PROP(sound_delay, false)
		KEY_END()
	} PARSER_END()

	bool parserCallback_CHAPTERS(ParserNode *) { return true; }
	bool parserCallback_CHAPTER_CONTROLLER(ParserNode *) { return true; }

	bool parserCallback_CHAPTER(ParserNode *node) {
		Chapter chapter;
		chapter._id = node->values["id"];
		// countShow of the XML is kept here: CChapterManager::Init reads "m_countShow", which no data has (0), and only
		// CChapter::LoadParam reads "countShow"
		chapter._countShow = atoi(node->values.getValOrDefault("countShow").c_str());
		_chapters.push_back(chapter);
		return true;
	}

	bool parserCallback_START(ParserNode *node) {
		_chapters.back()._startTextId = node->values.getValOrDefault("text_id");
		return true;
	}

	bool parserCallback_FINISH(ParserNode *node) {
		_chapters.back()._finishTextId = node->values.getValOrDefault("text_id");
		return true;
	}

	bool parserCallback_CHARACTERS(ParserNode *) { return true; }

	bool parserCallback_CHARACTER(ParserNode *node) {
		_chapters.back()._characters.push_back(node->values["id"]);
		return true;
	}
};

} // End of anonymous namespace

// CChapter::EnableChapterCharacters
void Chapter::enableChapterCharacters() {
	for (const Common::String &character : _characters) {
		Command cmd;
		cmd._cmd = kCmdUser;
		cmd._messageName = "ENABLE_CHARACTER";
		cmd._args["type"] = "ENABLE_CHARACTER";
		cmd._args["persId"] = character;
		executeUserCommand(&cmd);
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

// CChapterManager::Init
bool ChapterManager::init(const Common::Path &path) {
	_path = path;

	ChapterXmlParser parser;
	if (!parser.loadStream(SearchMan.createReadStreamForMember(path), path.toString()) || !parser.parse())
		return false;

	int number = 0;
	for (const Chapter &loaded : parser._chapters) {
		Chapter *chapter = findChapter(loaded._id);
		if (chapter) {
			chapter->_countShow = loaded._countShow; // CChapter::LoadParam
		} else {
			chapter = new Chapter(loaded);
			chapter->_countShow = 0;
			chapter->_number = ++number;
			_chapters.push_back(chapter);
		}
	}

	return true;
}

// CChapterManager::CleanXml: back to the start of the game
void ChapterManager::cleanXml() {
	_activeChapter = 0;
	init(_path);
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
	if (!chapter) {
		warning("Unknown chapter %s", id.c_str());
		return;
	}

	if ((chapter->_countShow == 1 && isStart) || (chapter->_countShow == 2 && !isStart))
		return;

	// the controller of the scene SC_CHAPTER gets the chapter, then the scene is pushed
	Scene *scene = g_ngi->findScene(SC_CHAPTER);
	if (!scene)
		return;
	if (!scene->_controller)
		createSceneController(SC_CHAPTER);
	static_cast<ChapterController *>(scene->_controller.get())->showDialog(chapter, isStart);
	g_ngi->pushScene(SC_CHAPTER);
}

// CChapterManager::GetXmlData / SetXmlData
void ChapterManager::syncGame(Common::Serializer &s) {
	s.syncAsSint32LE(_activeChapter);
	uint32 elapsed = g_system->getMillis() - _timeStart;
	s.syncAsUint32LE(elapsed);
	_timeStart = g_system->getMillis() - elapsed;
	for (Chapter *chapter : _chapters)
		chapter->syncGame(s);
}

} // End of namespace NGI
