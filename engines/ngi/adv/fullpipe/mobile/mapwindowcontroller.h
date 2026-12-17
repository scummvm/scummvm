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

#ifndef NGI_FULLPIPE_MAPWINDOWCONTROLLER_H
#define NGI_FULLPIPE_MAPWINDOWCONTROLLER_H

#include "common/str.h"

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

class VisibleObject;
class PictureObject;

namespace Fullpipe {


// CMapWindow (CFPGuiController): the SC_MAP controller, the world map
// Named MapWindowController because the Windows map (modal.h) is a class of its own
class MapWindowController : public FPGuiController {
public:
	explicit MapWindowController(int sceneId);

	/** CMapWindow::CleanXml (155F40) */
	void cleanXml() override;
	/** The tutorial that CMap saves (MAPTUTORIAL state) and CMap::SetXmlData restores */
	const Common::String &tutorial() const { return _tutorial; }
	void setTutorial(const Common::String &tutorial) { _tutorial = tutorial; }
	/** The picture under the finger (+56), set by CTutorialController::PassMouseActions */
	void setHitObject(VisibleObject *object) { _hitObject = object; }

	/** CMapWindow::GetSceneId (156470): the scene of a map picture (PIC_MAP_S01 ... S38) */
	int getSceneId(int pictureId) const;
	/** CMapWindow::GetCurrentScene (156680): the map picture of the scene shown below the map */
	PictureObject *getCurrentScene() const;
	/** CMapWindow::GetEntrId (156990): the entrance (TrubaLeft ...) of the picture's scene */
	int getEntrId(int pictureId) const;
	/** CMapWindow::GetVisibleCount (156AA0): the pictures of the map that are shown */
	int getVisibleCount() const;
	/** CMapWindow::BlockScenes (156AD0): the scenes the player may not enter now */
	void blockScenes();
	/** CMapWindow::UnblockAllScenes (156EDC) */
	void unblockAllScenes();
	/** CMapWindow::SetScroll (156FB4): the map is scrolled, the scroll stays inside the scene */
	void setScroll(float x, float y);
	/** CMapWindow::CheckTutorial (1570D4): TUTORIAL_USE_MAP, then EXTRA_TUTORIAL_USE_MAP */
	void checkTutorial();

	void onShow() override;
	void onHide() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	int getCursorType(float x, float y) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseRKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseRKeyUp(uint32 id, float x, float y) override;
	bool onMouseMove(uint32 id, float x, float y) override;

private:
	/** CMapWindow::OnTouchesDown (1579E0) and OnTouchesUp (1578DC), called by the mouse handlers */
	bool onTouchesDown(uint32 id, float x, float y);
	bool onTouchesUp(uint32 id, float x, float y);

	Common::String _tutorial = "TUTORIAL_USE_MAP"; // +16: the next tutorial of the map
	float _tutorialTime = -1.0f; // +20: seconds since the map was shown while an extra tutorial waits
	PictureObject *_marker = nullptr; // +24: PIC_MAP_I01, blinks over the scene that was left
	PictureObject *_selection = nullptr; // +28: PIC_MAP_SEL, the frame around the touched picture
	bool _touching = false; // +32: the finger is down and drags the map
	float _touchX = 0; // +36: where it went down (the screen)
	float _touchY = 0; // +40
	float _scrollStartX = 0; // +44: the scroll of the map when it did
	float _scrollStartY = 0; // +48
	int _blinkTime = 996; // +52: the time in ms until the marker blinks again
	VisibleObject *_hitObject = nullptr; // +56: the picture that was under the finger when it went down
	PictureObject *_stopSign = nullptr; // +60: PIC_MAP_STOP
	bool _stopShown = false; // +64: the stop sign is drawn over the picture under the finger
	bool _blockAll = false; // +65: MSG_SC_MAP_BLOCK_ALL_SCENES
	float _scrollX = 0; // +68: the last scroll (SetScroll)
	float _scrollY = 0; // +72
	int _touchCount = 0; // +76: the fingers that are down
	bool _multiTouch = false; // +80: more than one finger went down, the touch is not a tap
	bool _pointerMoved = false; // +81: OnMouseMove with an id other than 0, no dragging
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_MAPWINDOWCONTROLLER_H
