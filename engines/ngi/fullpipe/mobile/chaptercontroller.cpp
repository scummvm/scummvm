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

#include "ngi/ngi.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/chaptercontroller.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/font.h"
#include "ngi/scene.h"
#include "ngi/sound.h"
#include "ngi/xmlnode.h"

namespace NGI {

// CChapterController::CChapterController
ChapterController::ChapterController(int sceneId) : ISceneController(sceneId) {
	const Common::Path fonts = Common::Path(Common::String("data/res_") + g_ngi->getResourceLocale()).join("Fonts");
	if (!_fontFinal.load(fonts.join("task_dlg_25.fnt")) || !_fontText.load(fonts.join("task_dlg_30.fnt")) || !_fontTitleRu.load(fonts.join("task_dlg_38.fnt")))
		warning("Could not load the fonts of the chapter dialog");
}

// CChapterController::ShowDialog
void ChapterController::showDialog(Chapter *chapter, bool isStart) {
	_chapter = chapter;
	chapter->_isStart = isStart; // CChapter::SetIsStart selects the text of the dialog
	chapter->_countShow = isStart ? 1 : 2; // CChapter::SetCountShow(!isStart + 1)
}

// CChapterController::ReadSettingsXml (148828)
void ChapterController::readSettingsXml() {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(Common::Path("data/chapter.xml")));
	if (!document)
		return;
	const XmlNode &settings = document->child("CHAPTER_CONTROLLER");
	_textAppearance = settings.attrBool("text_appearance", false);
	_charDelay = settings.attrInt("char_delay", 123);
	_fadeIn = settings.attrInt("fadein_delay", 1025);
	_fadeOut = settings.attrInt("fadeout_delay", 1025);
	_soundDelay = settings.attrInt("sound_delay", 4500);
}

// CChapterController::OnShow
void ChapterController::onShow() {
	readSettingsXml();
	_charElapsed = 0;

	TextContainer texts;
	if (!texts.load(Common::Path(Common::String("data/res_") + g_ngi->getResourceLocale())))
		warning("Could not read the texts of the chapter dialog");
	if (_chapter->isFinal()) {
		_fullTitle = texts.getText("STR_CHAPTER_FINAL_1");
	} else {
		_fullTitle = texts.getText("STR_CHAPTER");
		_fullTitle += Common::String::format("%d", _chapter->_number);
	}
	_fullText = texts.getText(_chapter->getTextId());
	if (_textAppearance) {
		_title.clear();
		_text.clear();
	} else {
		_title = _fullTitle;
		_text = _fullText;
	}
	_charCount = 0;
	_titleShown = false;

	const int soundTime = MAX(0, _soundDelay - (_fadeIn + _fadeOut));
	const int textTime = (int)(_fullText.size() + _fullTitle.size()) * _charDelay;
	g_ngi->_fader.startFade(_fadeIn, MAX(soundTime, textTime), _fadeOut);
	debugC(2, kDebugSceneLogic, "ChapterController::onShow: %s, hold %d ms", _chapter->_id.c_str(), MAX(soundTime, textTime));
	// CSoundManager::Play(0x5AE8)
	if (_scene->_soundList) {
		if (Sound *sound = _scene->_soundList->getSound(SND_CHAPTER_DLG))
			sound->play(0);
	}
}

// CChapterController::OnUpdate
void ChapterController::onUpdate(uint32 elapsed) {
	Fader &fader = g_ngi->_fader;
	fader.onUpdate(elapsed);
	if (fader.getState() == Fader::kIdle) {
		g_ngi->popScene();
		return;
	}

	_charElapsed += elapsed;
	if (_charElapsed >= _charDelay) {
		_charCount++;
		_charElapsed = 0;
		if (_title.size() != _fullTitle.size()) {
			_title = _fullTitle.substr(0, _charCount);
			if (_title.size() == _fullTitle.size()) {
				_titleShown = true;
				_charCount = 0;
			}
		}
		if (_titleShown && _text.size() != _fullText.size())
			_text = _fullText.substr(0, _charCount);
	}
}

// CChapterController::OnRender: the fade over the scene, then the title and the text
void ChapterController::onRender(Common::Point) {
	g_ngi->_fader.onRender();

	Graphics::ManagedSurface &frame = g_ngi->_backgroundSurface;
	if (_chapter->isFinal()) {
		_fontFinal.drawCentered(frame, Common::Rect(130, 300, 360, 385), _title);
		_fontFinal.drawCentered(frame, Common::Rect(440, 180, 685, 495), _text);
	} else if (Common::String(g_ngi->getResourceLocale()) == "ru") {
		_fontTitleRu.drawCentered(frame, Common::Rect(130, 300, 360, 385), _title);
		_fontText.drawCentered(frame, Common::Rect(440, 180, 685, 495), _text);
	} else {
		_fontText.drawCentered(frame, Common::Rect(130, 300, 360, 405), _title);
		_fontText.drawCentered(frame, Common::Rect(440, 180, 685, 505), _text);
	}
}

// CChapterController::TrySkip
void ChapterController::trySkip() {
	_title = _fullTitle;
	_text = _fullText;
	if (g_ngi->_fader.getState() != Fader::kFadeOut)
		g_ngi->_fader.setState(Fader::kFadeOut);
}

bool ChapterController::onMouseLKeyUp(uint32 id, float x, float y) {
	trySkip();
	return true;
}

void ChapterController::onKeyUp(uint32 key) {
	if ((key & 0xFFFFFF7F) == 4)
		trySkip();
}

// CChapterController::OnMessage (147B44)
void ChapterController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	g_ngi->getSceneInStack(0)->message(message, param, queue);
}

} // End of namespace NGI
