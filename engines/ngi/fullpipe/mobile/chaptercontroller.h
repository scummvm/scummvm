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

#ifndef NGI_FULLPIPE_CHAPTERCONTROLLER_H
#define NGI_FULLPIPE_CHAPTERCONTROLLER_H

#include "common/ptr.h"
#include "common/str.h"

#include "ngi/font.h"
#include "ngi/scenecontroller.h"

namespace NGI {

namespace Fullpipe {

class Chapter;

/** CChapterController: the scene SC_CHAPTER (title and text); field offsets as in the original */
class ChapterController : public ISceneController {
public:
	explicit ChapterController(int sceneId);

	/** CChapterController::ShowDialog */
	void showDialog(Chapter *chapter, bool isStart);

	void onShow() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onKeyUp(uint32 key) override;
	int getCursorType(float x, float y) override { return 6; }
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	/** CChapterController::CleanXml (147474): the chapter is forgotten */
	void cleanXml() override;

private:
	friend struct NGI::XmlCheck;

	/** CChapterController::ReadSettingsXml: CHAPTER_CONTROLLER of chapter.xml */
	void readSettingsXml();
	/** CChapterController::TrySkip: everything is shown and the fade out starts */
	void trySkip();

	const BitmapFont *_fontFinal; // +12: task_dlg_25.fnt
	const BitmapFont *_fontText; // +16: task_dlg_30.fnt
	const BitmapFont *_fontTitleRu; // +20: task_dlg_38.fnt
	Chapter *_chapter = nullptr; // +24
	Common::String _title; // +28: the shown part of the title
	Common::String _fullTitle; // +32
	Common::String _text; // +36: the shown part of the text
	Common::String _fullText; // +40
	int _charElapsed = 0; // +44
	int _charCount = 0; // +48
	bool _titleShown = false; // +52
	bool _textAppearance = false; // +53
	int _fadeIn = 0; // +56
	int _fadeOut = 0; // +60
	int _soundDelay = 0; // +64
	int _charDelay = 0; // +68
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_CHAPTERCONTROLLER_H
