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

class AniObject;
class BitmapFont;
class GameVar;
class Movement;
class PictureObject;
class Scene;
struct FontInfo;

namespace Popovich {
class PSound;
}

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
	/** CDialogPart_ctorFromVar (200502 436EF0): dwFlags, nAniId, nId, nMoveId, a child per line */
	explicit DialogPart(GameVar *var);
	/** CDialogPart_copyCtor (200611 425E60): the ids, the flags and the lines of the part */
	explicit DialogPart(const DialogPart *src);
	/** CDialogPart::~CDialogPart (F65C4) */
	~DialogPart();

	/** CDialogPart::GetCurItem (F65FC) */
	DialogItem *getCurItem() const;
	/** CDialogPart::ResetCurItem (F661A) */
	void resetCurItem() { _curItem = -1; }
	/** CDialogPart::GetNextItem (F6624): sequence 0 random, 1 cycled, 2 up to the last, 3 once;
	 * 200502 (4371D0): the flags of dwFlags choose, a new copy of the line (the caller deletes it) */
	DialogItem *getNextItem();
	/** CDialogPart_getRandomIndex (200502 4372D0): not the last line again */
	int getRandomIndex();
	/** CDialogPart_getRandomAniMovement (200502 437310): null without movements */
	Movement *getRandomAniMovement();
	/** CDialogPart_saveState (200502 437140) and loadState (437190): the last line, cycled or once */
	bool saveState(GameVar *var);
	void loadState(GameVar *var);
	/** CDialogPart::GetAllItems (F66E8) */
	Common::Array<DialogItem *> &getAllItems() { return _items; }

	uint _id; // +0
	uint _aniId; // +4
	int _copyId; // +8
	uint _movementId; // +12
	uint _sceneId; // +16: the scene of the last StartItem
	/** 200502 +8 dwFlags: 1 not blocking, 2 cycled, 4 once, 8 special (Android: _sequence) */
	int _flags;
	/** 200502 +20: the movements that are started at random while the part talks, not owned */
	Common::Array<Movement *> _movements;

private:
	Common::Array<DialogItem *> _items; // +20 (200502 +40)
	int _sequence; // +32
	int _curItem; // +36 (200502 +60, the last line)
};

/** 200502: the record of the talk queue of the controller (20 bytes) */
struct DialogQueueEntry {
	int _queueId = 0; // +0: the message queue that waits for the talk
	AniObject *_ani = nullptr; // +4
	DialogPart *_part = nullptr; // +8
	int _counter = 0; // +12
	Popovich::PSound *_sound = nullptr; // +16
};

/** CDialogController: the speech, started by the TALK command. Android: one for the project
 * (CSingleton, g_ngi->dialogController()). 200502 (usesEngine2005, 0x68 bytes): one per scene
 * (Scene::_dialogs) with a talk queue and a text box, its members are marked 200502 */
class DialogController {
	friend struct XmlCheck;
	friend struct LoadDump;

public:
	/** CDialogController::CDialogController (F731C) */
	DialogController();
	/** CDialogController_ctorFromVar (200502 437410): a part per child and the font of sFontName */
	explicit DialogController(GameVar *var);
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

	/** D6516: the texts of the dialog items in the language of the game */
	void relocalize();
	/** GetPart (F7458); 200502 (437830): the last part if none matches, 200611: none */
	DialogPart *getPart(uint partId) const;
	/** 200611: the part is appended to the list, the controller owns it (CPtrList::AddTail) */
	void addPart(DialogPart *part);
	/** 200611 (luntik 4268C0): the part at the index of the list, counted from 1 */
	DialogPart *getPartByIndex(uint index) const;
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
	/** CDialogController::Update (F6F56); 200502 (4382E0): no argument */
	void update(uint elapsed = 0);
	/** CDialogController::Render (F68B0); 200502 (438440): no arguments */
	void render(float offsetX = 0.0f, float offsetY = 0.0f);

	/** 200502: the ordered parts, as the loader and the horse look through them */
	const Common::Array<DialogPart *> &getPartList() const { return _partList; }
	/** 200502 CDialogController_saveState (437650), loadState (4376B0): the DIALOGPART_STATE nodes */
	void saveState(GameVar *var);
	void loadState(GameVar *var);
	/** 200502 CDialogController_isTalking (437710): 0 any speech, else one that is not special */
	bool isTalking(int mode) const;
	/** 200502 CDialogController_isObjectTalking (437760), isFirstSpeechBlocking (4377A0),
	 * isPartSpecial (4377E0) */
	bool isObjectTalking(int aniId) const;
	bool isFirstSpeechBlocking() const;
	bool isPartSpecial(const DialogPart *part) const;
	/** 200502 CDialogController_getPartAniId (437860) */
	int getPartAniId(int partId) const;
	/** 200502 CDialogController_say (437AC0): queueId is the message queue that waits for the talk */
	int say(int partId, int queueId);
	/** 200502 CDialogController_stopTalk (438110): 0 stops the first speech */
	int stopTalk(int aniId);

private:
	/** CDialogController::StartItem (F6D90) */
	void startItem(Scene *scene);
	/** CDialogController::Stop (F6E6C): the movement and the sound of the part */
	void stopPart(DialogPart *part);

	/** 200502 CDialogController_wrapText (437890): the lines of the current text, 766 pixels wide */
	void wrapText();
	/** 200502 CDialogController_startItem (437B50) */
	int startItem(DialogPart *part, int queueId, bool newItem);
	/** 200502 CDialogController_removeEntry (4381E0) */
	int removeEntry(int index);
	/** 200502 CDialogController_resetEntry (438490) */
	static int resetEntry(DialogQueueEntry *entry);
	/** 200502 CDialogController_update (4382E0) and render (438440) */
	void update2005();
	void render2005();

	DialogPart *_current; // +8
	Common::HashMap<uint, DialogPart *> _parts; // +12
	DialogControllerParams *_params; // +36: the defaults or the entry of the current scene
	DialogControllerParams _defaultParams; // +40
	Common::HashMap<uint, DialogControllerParams> _sceneParams; // +100

	/** 200502 +0 (CPtrList): the parts in the order of the file, owned (Android: _parts) */
	Common::Array<DialogPart *> _partList;
	/** 200502 +28: the talk queue */
	Common::Array<DialogQueueEntry> _queue;
	/** 200502 +48: the line that is shown, a copy that is owned; the Android build has _current */
	DialogItem *_currentItem = nullptr;
	/** 200502 +52: the ani that says it */
	int _currentAniId = 0;
	/** 200502 +56: the record of ngiGetFntInfo, owned (Android: the font of the params) */
	FontInfo *_fontInfo = nullptr;
	/** 200502 +76 sFontName */
	Common::String _fontName;
	/** 200502 +80: the wrapped lines, they point into _currentItem */
	Common::Array<char *> _lines;
	// 200502 +100, the subtitles switch of the options, is _defaultParams._render
};

} // End of namespace NGI

#endif // NGI_DIALOGCONTROLLER_H
