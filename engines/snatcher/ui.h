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


#ifndef SNATCHER_UI_H
#define SNATCHER_UI_H


#include "common/scummsys.h"
#include "snatcher/saveflags.h"
#include "snatcher/state.h"

namespace Common {
class SeekableReadStream;
class SeekableWriteStream;
} // namespace Common

namespace Snatcher {

class CmdQueue;
class FanTranslationHandler;
class GraphicsEngine;
class ResourcePointer;
class ScriptArray;

class UI {
	friend class SCDInputHandler;

public:
	UI(GraphicsEngine *gfx, CmdQueue *que, ResourcePointer *scd, FanTranslationHandler *translator);
	~UI();

	void setControllerConfig(uint8 cfg) { _controllerCfg = cfg; }
	void setScriptTextResource(const uint8 *textResource) { _scriptTextResource = textResource; }

	bool displayDialog(int sceneInfo, int sceneTextOffset, uint16 inputFlags);

	bool drawVerbs();
	bool verbsTabInputPrompt(const InputState &input);
	void moveFlashLight();

	void setScriptVerbsArray(const ScriptArray *verbsArray) { _scriptVerbsArray = verbsArray; }
	void setScriptSentenceArray(const ScriptArray *sentenceArray) { _scriptSentenceArray = sentenceArray; }

	int8 getSelectedVerb() const { return (int8)_selectedVerb; }

	void resetVerbSelection() { _prevSelectedVerb = 0; }

	struct FlashLightStatus {
		uint16 inputFlags = 0;
		int32 posX = 0;
		int32 posY = 0;
		uint8 posData = 0;
	};

	const FlashLightStatus &getFlashLightStatus() const { return _flashLight; }

	void setVerbInterfaceMode(uint16 mode);
	void setInterpreterMode(uint16 mode) { _verbsInterpreterMode = mode; }
	void setVideoPhoneMode(uint16 enable) { _videoPhoneMode = enable; }
	void setInputStringLength(uint16 length) { _textInputColumnMax = length; }
	void setHeadLineYOffset(int16 offs) { _headLineYOffset = offs; };

	void loadState(Common::SeekableReadStream *in, SaveFlags flags);
	void saveState(Common::SeekableWriteStream *out, SaveFlags flags);
	bool canSaveHere() const;

private:
	void printDialogStringHead();
	void printDialogStringBody();
	bool checkStringPrintProgress();
	bool waitWithCursorAnim(uint16 inputFlags);

	uint8 _textColor = 0;
	uint8 _textY = 0;
	int16 _headLineYOffset = 0;
	uint8 _sceneId = 0;
	uint8 _textLineBreak = 0;
	uint8 _textLineEnd = 0;
	uint16 _sceneTextOffsCur = 0;
	uint16 _sceneInfo = 0;
	uint16 _sceneTextOffset = 0;
	uint16 _sceneTextOffsStart = 0;
	uint8 _waitCursorFrame = 0;
	uint8 _waitCursorAnimDelay = 0;
	uint8 *_dialogTextBuffer = nullptr;
	const uint8 *_scriptTextResource = nullptr;
	const uint8 *_scriptCurText = nullptr;
	uint8 _controllerCfg = 0;
	int16 _progress = -1;

private:
	uint8 drawVerb(uint8 id);
	void drawHiliteVerb(uint8 id);
	bool drawUnderscoreString();
	void drawUnderscoreCursor();
	void verbSelect2setResult();
	void verbsTabHandleInput(const InputState &input);
	bool verbsTabMoveHilite(int &pos);
	void adjustHilitePos();
	void verbTabSwapPage();
	void verbSelect();
	bool verbSelect2();
	void virtKeybBackspace();
	void virtKeybStart();
	bool verbSelect2checkSelection(uint16 val);
	void virtKeybPrint();
	uint8 checkFlashLightPos(int16 x, int16 y);
	void moveFlashLight(int32 offsX, int32 offsY);

	uint16 _verbsInterpreterMode = 0;
	uint8 _lastVerbFirstPage = 0;
	uint8 _verbIdOffsetLastPage = 0;
	uint8 _numVerbsLastPage = 0;
	uint8 _lastPageWrapPos = 0;
	uint8 _prevSelectedVerb = 0;
	uint8 _numVerbsMax = 0;
	uint8 _verbsTabCurPage = 0;
	int16 _videoPhoneMode = 0;
	uint8 _textInputMarginLeft = 0;
	int16 _textInputColumnCur = 0;
	int16 _textInputColumnMax = 0;
	uint8 _textInputCursorState = 0;
	uint8 _textInputCursorBlinkCnt = 0;
	uint8 _selectedVerb = 0;
	uint8 _vkeybPosTotal = 0;
	uint8 _vkeybColumnWidth = 0;
	uint8 _verbsTabOffsX = 0;
	uint8 _verbsTabOffsY = 0;

	int8 _lastHiliteVerb = 0;
	int8 _savedHiliteVerb = 0;
	int8 _hiliteVerb = 0;
	uint8 _lastVerbDrawn = 0;
	uint8 *_verbTextBuffer = nullptr;
	uint8 *_underscoreStr = nullptr;
	uint8 *_textInputStr = nullptr;
	const uint8 *_verbsTabLayoutMap = nullptr;
	uint16 _verbInterfaceMode = 0;
	int16 _hilitePosX = 0;
	int16 _hilitePosY = 0;
	bool _vkeybVisible = false;
	const ScriptArray *_scriptVerbsArray = nullptr;
	const ScriptArray *_scriptSentenceArray = nullptr;
	int16 _progress2 = -1;

	FlashLightStatus _flashLight;

private:
	GraphicsEngine *_gfx = nullptr;
	CmdQueue *_que = nullptr;
	ResourcePointer *_scd = nullptr;
	FanTranslationHandler *_translator = nullptr;
};

} // End of namespace Snatcher

#endif // SNATCHER_UI_H
