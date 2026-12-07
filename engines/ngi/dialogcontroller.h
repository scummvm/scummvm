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

/** CDialogController (CSingleton): the dialogs; only the scene node is read, untested */
class DialogController {
public:
	/** CDialogController::InitForScene (F6CDC): the DIALOGCONTROLLER attributes of a scene */
	void initForScene(const XmlNode &node, uint sceneId);
	/** CDialogController::AddDialogParts (F7670): the DIALOGPART children (CDialogPart F700C) */
	void addDialogParts(const XmlNode &node);
	/** CDialogController::Stop (F74EC): the part of the id, 0 is the current one */
	void stop(uint partId);
};

} // End of namespace NGI

#endif // NGI_DIALOGCONTROLLER_H
