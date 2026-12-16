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

#ifndef NGI_FULLPIPE_TUTORIALCONTROLLER_H
#define NGI_FULLPIPE_TUTORIALCONTROLLER_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/scenecontroller.h"

namespace NGI {

class AniObject;
class BitmapFont;
class GuiElement;
class PictureObject;
class XmlNode;

namespace Fullpipe {

class Tutorial;

/** CTutorialController: the scene SC_TUTORIAL; field offsets as in the original.
 * Not ported: CNotebookController::SetAutoFoil, analytics (CFlurryEventManager) */
class TutorialController : public ISceneController {
public:
	explicit TutorialController(int sceneId);
	~TutorialController() override {}

	void onShow() override;
	void onHide() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	void onRenderTop(Common::Point scroll) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onKeyUp(uint32 key) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseMove(uint32 id, float x, float y) override;
	int getCursorType(float x, float y) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	bool isInventoryEnabled() override;
	bool isInventoryRendered() override { return true; }
	/** CTutorialController::GetXmlData (1A2968), SetXmlData and CleanXml: the saved step */
	void getXmlData(Common::String &text) override;
	void setXmlData(const XmlNode &node) override;
	void cleanXml() override;

	/** CTutorialController::OnRenderAfterInventory */
	void onRenderAfterInventory();
	void setTransmitCoord(float x, float y, VisibleObject *object);
	void transmitCoord();
	void finish();
	void start();
	void loadLayout();
	void unloadLayout();
	void unloadArrays();
	void checkArrowPos();
	void addContinueBtnIfNeed(float x, float y, int action);
	bool mouseActions(float x, float y, int action, uint pictureId);
	bool mouseActionsZone(float x, float y, int action, const Common::Rect &zone);
	bool passMouseActions(float x, float y, int action);

	void setInventoryItemsActivity();
	void resetInventoryItemsActivity();
	void setExitManagerActivity();
	void resetExitManagerActivity();
	void setNotebookItemsActivity();
	void resetNotebookItemsActivity();

private:
	AniObject *_man = nullptr; // +12: the bearded man
	Common::Array<AniObject *> _arrows; // +16
	PictureObject *_cloud = nullptr; // +28
	Common::String _text; // +32
	GuiElement *_button = nullptr; // +36: continue, ok or yes
	GuiElement *_buttonNo = nullptr; // +40
	GuiElement *_skipButton = nullptr; // +44: BTN_SKIP of the inventory
	float _textLeft = 0; // +48
	float _textTop = 0; // +52
	float _textRight = 0; // +56
	float _textBottom = 0; // +60
	const BitmapFont *_font = nullptr; // +64
	float _arrowTime = -1; // +68: the seconds since the arrow of TUTORIAL_MAKE_TASK_BOOT was hidden
	int _state = 0; // +72: 1 starting, 2 shown, 3 finishing
	int _step = 0; // +76: the number of the tutorials that were shown
	float _transmitX = -1; // +80: where the touch goes on to the scene below
	float _transmitY = -1; // +84
	VisibleObject *_transmitObject = nullptr; // +88
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_TUTORIALCONTROLLER_H
