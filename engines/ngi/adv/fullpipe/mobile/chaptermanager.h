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


#ifndef NGI_CHAPTERMANAGER_H
#define NGI_CHAPTERMANAGER_H

#include "common/array.h"
#include "common/path.h"
#include "common/str.h"
#include "common/str-array.h"

#include "ngi/gobject.h"

namespace Common {
class Serializer;
}

namespace NGI {

class XmlNode;

namespace Fullpipe {


// A chapter of the 2015 revision (CChapter, data/chapter.xml): dialog texts, catalog characters
class Chapter {
public:
	Common::String _id;
	Common::String _startTextId, _finishTextId;
	bool _isStart = false;   // which dialog was shown last
	int _number = 0;         // 1, 2, ... in the order of chapter.xml
	int _countShow = 0;      // 1: the start dialog was shown, 2: the finish dialog
	Common::StringArray _characters;

	// CChapter::GetText: the text id of the dialog that is shown
	const Common::String &getTextId() const { return _isStart ? _startTextId : _finishTextId; }
	bool isFinal() const { return _id == "CHAPTER_FINAL"; }

	// CChapter::Init and LoadParam: the CHAPTER node of chapter.xml
	void init(const XmlNode &node);
	void loadParam(const XmlNode &node);

	// CChapter::EnableChapterCharacters: ENABLE_CHARACTER for every character in the current scene
	void enableChapterCharacters();
	/** CChapter::GetXmlData (147624), SetXmlData (147764) */
	void getXmlData(Common::String &text) const;
	void setXmlData(const XmlNode &node);
	void syncGame(Common::Serializer &s);
};

// CChapterManager
class ChapterManager : public GObject {
public:
	ChapterManager();
	~ChapterManager() override;

	// CChapterManager::Init: known chapters only reload their count (CChapter::LoadParam)
	bool init(const Common::Path &path);
	void clear();
	void cleanXml() override;
	/** CChapterManager::GetSavePath (147F60), GetXmlData (147698), SetXmlData (14777C) */
	Common::String getSavePath(bool temp) override;
	void getXmlData(Common::String &text) override;
	void setXmlData(const XmlNode &node) override;

	Chapter *findChapter(const Common::String &id) const;
	Chapter *findChapter(int number) const;

	int getActiveChapter() const { return _activeChapter; }
	// Only moves forward. Ending a chapter makes its characters available.
	void setActiveChapter(int chapter);

	// CChapterManager::ShowChapterDialog: each dialog (start, finish) of a chapter is shown once
	void showChapterDialog(const Common::String &id, bool isStart);

	void syncGame(Common::Serializer &s);

private:
	friend struct NGI::XmlCheck;

	Common::Array<Chapter *> _chapters;
	int _activeChapter = 0;
	uint32 _timeStart = 0; // start of the chapter (analytics of the original: time spent)
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_CHAPTERMANAGER_H
