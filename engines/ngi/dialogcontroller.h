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

#ifndef NGI_DIALOGCONTROLLER_H
#define NGI_DIALOGCONTROLLER_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "ngi/vector2.h"
#include "ngi/xmlnode.h"

namespace NGI {

class BitmapFont;
class PictureObject;
class Scene;

/** DialogControllerParams: how the dialog text is shown (project default or per scene) */
class DialogControllerParams {
public:
	/** DialogControllerParams::DialogControllerParams (F66EC) */
	DialogControllerParams();

	/** DialogControllerParams::Init (F6998): the DIALOGCONTROLLER of the project */
	void init(const XmlNode &node);
	/** DialogControllerParams::InitForScene (F6B28): what the node lacks comes from the defaults */
	void initForScene(const XmlNode &node, const DialogControllerParams &defaults, uint sceneId);
	/** DialogControllerParams::GetTextSize (F6734) */
	Vector2 getTextSize(const Common::String &text) const;
	/** DialogControllerParams::RecalcBgr (F675C): the strip under the text, at the screen bottom */
	void recalcBgr(const Common::String &text);
	/** DialogControllerParams::Print (F67DC) */
	void print(const Common::String &text) const;
	/** DialogControllerParams::GetBgr (F681E): looked up once, in bgr_scene, else in the scene */
	PictureObject *getBgr();

	bool _render; // +0
	const BitmapFont *_font; // +4
	XmlColor _color; // +8
	float _x; // +24
	float _y;
	float _width;
	float _height;
	bool _spaceEnabled; // +40
	bool _stopIfSoundStopped; // +41
	bool _playSound; // +42
	uint _sceneId; // +44
	uint _bgrSceneId; // +48
	uint _bgrPictureId; // +52
	PictureObject *_bgr; // +56
};

/** DialogItem: one line of a part, its text and the sound that says it */
struct DialogItem {
	Common::String _text; // +0
	uint _soundId; // +4
};

/** CDialogPart: the lines of one speech, how they follow each other and who says them */
class DialogPart {
public:
	/** CDialogPart::CDialogPart (F700C) */
	explicit DialogPart(const XmlNode &node);
	/** CDialogPart::~CDialogPart (F65C4) */
	~DialogPart();

	/** CDialogPart::GetCurItem (F65FC) */
	DialogItem *getCurItem() const;
	/** CDialogPart::ResetCurItem (F661A) */
	void resetCurItem() { _curItem = -1; }
	/** CDialogPart::GetNextItem (F6624): sequence 0 random, 1 cycled, 2 up to the last, 3 once */
	DialogItem *getNextItem();
	/** CDialogPart::GetAllItems (F66E8) */
	Common::Array<DialogItem *> &getAllItems() { return _items; }

	uint _id; // +0
	uint _aniId; // +4
	int _copyId; // +8
	uint _movementId; // +12
	uint _sceneId; // +16: the scene of the last StartItem

private:
	Common::Array<DialogItem *> _items; // +20
	int _sequence; // +32
	int _curItem; // +36
};

/** CDialogController (CSingleton): the speech of the scenes, started by the TALK command */
class DialogController {
	friend struct XmlCheck;
	friend struct LoadDump;

public:
	/** CDialogController::CDialogController (F731C) */
	DialogController();
	/** CDialogController::~CDialogController (F7280) */
	~DialogController();

	/** CDialogController::Init (F6B1C): the DIALOGCONTROLLER of the project */
	void init(const XmlNode &node);
	/** CDialogController::InitForScene (F6CDC): the DIALOGCONTROLLER attributes of a scene */
	void initForScene(const XmlNode &node, uint sceneId);
	/** CDialogController::AddDialogParts (F7670): the DIALOGPART children */
	void addDialogParts(const XmlNode &node);
	/** CDialogController::OnSetScene (F73F6): the parameters of the scene, else the defaults */
	void onSetScene(uint sceneId);

	/** CDialogController::GetPart (F7458) */
	/** D6516: the texts of the dialog items in the language of the game */
	void relocalize();
	DialogPart *getPart(uint partId) const;
	/** CDialogController::GetAllParts (F6942) */
	const Common::HashMap<uint, DialogPart *> &getAllParts() const { return _parts; }
	/** CDialogController::IsTalked (F685A): 0 asks for any part */
	bool isTalked(uint partId) const;
	/** CDialogController::GetCurTalkId (F6876) */
	uint getCurTalkId() const;
	/** CDialogController::GetCurTalkText (F6884) */
	Common::String getCurTalkText() const;
	/** CDialogController::SetSpaceEnabled (F6936) and IsSpaceEnabled (F693C): of the defaults */
	void setSpaceEnabled(bool enabled);
	bool isSpaceEnabled() const;
	/** CDialogController::SetRender (F6946): of the defaults */
	void setRender(bool render);
	/** The byte +40 of the controller, the render flag of the defaults (CBaseSettings::GetXmlData) */
	bool getRender() const { return _defaultParams._render; }

	/** CDialogController::Say (F7484): the part starts, the one that talks stops */
	void say(uint partId, Scene *scene);
	/** CDialogController::Stop (F74EC): the part of the id, 0 is the current one */
	void stop(uint partId);
	/** CDialogController::StopCurrent (F6EA4) */
	void stopCurrent();
	/** CDialogController::Pause (F750A) and Resume (F7540): 0 is the current part */
	void pause(uint partId);
	void resume(uint partId);
	/** CDialogController::ResetTalkId (F758E) and IncrementCycledTalkId (F759E) */
	void resetTalkId(uint partId);
	void incrementCycledTalkId(uint partId);
	/** CDialogController::SetAniAndMovement (F75AE) */
	void setAniAndMovement(uint partId, uint aniId, uint movementId, int copyId);

	/** CDialogController::OnKeyDown (F6F40) */
	void onKeyDown(uint key);
	/** CDialogController::OnMouseLKeyDown (F692E), OnMouseRKeyDown (F6930), OnMouseLKeyUp (F6932),
	 * OnMouseRKeyUp (F6934): empty in the original */
	void onMouseLKeyDown(uint id);
	void onMouseRKeyDown(uint id);
	void onMouseLKeyUp(uint id);
	void onMouseRKeyUp(uint id);
	/** CDialogController::Update (F6F56) */
	void update(uint elapsed);
	/** CDialogController::Render (F68B0) */
	void render(float offsetX, float offsetY);

private:
	/** CDialogController::StartItem (F6D90) */
	void startItem(Scene *scene);
	/** CDialogController::Stop (F6E6C): the movement and the sound of the part */
	void stopPart(DialogPart *part);

	DialogPart *_current; // +8
	Common::HashMap<uint, DialogPart *> _parts; // +12
	DialogControllerParams *_params; // +36: the defaults or the entry of the current scene
	DialogControllerParams _defaultParams; // +40
	Common::HashMap<uint, DialogControllerParams> _sceneParams; // +100
};

} // End of namespace NGI

#endif // NGI_DIALOGCONTROLLER_H
