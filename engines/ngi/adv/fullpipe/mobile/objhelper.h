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

#ifndef NGI_FULLPIPE_OBJHELPER_H
#define NGI_FULLPIPE_OBJHELPER_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/str.h"

#include "ngi/gobject.h"
#include "ngi/xmlnode.h"

namespace Common {
class Serializer;
}

namespace NGI {

class AniObject;
class VisibleObject;
class Interact;
class Scene;

namespace Fullpipe {


/** CObjHelper: settings of one scene of objhelpers.xml (SCENE_INFO) or the defaults (DEF_INFO) */
class ObjHelper {
public:
	ObjHelper();

	/** CObjHelper::CObjHelper (160A6C): clears the fields up to +21 */
	void reset();
	/** CObjHelper::Init (160AD0) */
	void init(const XmlNode &node);
	/** CObjHelper::ChanceToShowObjHelper (160A80) */
	bool chanceToShowObjHelper();
	/** CObjHelper::TimeCounting (160A9C): true while the delay has not run out */
	bool timeCounting(uint32 elapsed);
	/** CObjHelper::RefreshPos (1610F4): false when the new x is inside the inner zone */
	bool refreshPos(Scene *scene, uint32 a3, uint32 a4, uint32 a5, bool a6);
	float getX() const { return _x; }
	float getY() const { return _y; }
	void setDelay(uint32 delay) { _delay = delay; }
	void setTime(uint32 time) { _time = time; }
	void setPercent(uint16 percent) { _percent = percent; }
	void setInnerLeft(uint16 innerLeft) { _innerLeft = innerLeft; }
	void setInnerRight(uint16 innerRight) { _innerRight = innerRight; }
	bool needFallUp() const { return _fallUpType; }
	/** CObjHelper::GetOffset: the offset of the glow that falls up (fallUpOffsetX, fallUpOffsetY) */
	void getOffset(float &x, float &y) const {
		x = _offsetX;
		y = _offsetY;
	}
	float getFallUpLeftBorder() const { return _fallUpLeftBorder; }
	float getFallUpRightBorder() const { return _fallUpRightBorder; }

private:
	float _x = 0; // +0
	float _y = 0; // +4
	uint32 _delay = 0; // +8: "delay", ms between two glows
	uint32 _time = 0; // +12: ms since the last one
	uint16 _percent = 0; // +16: "percent", the chance to show it
	uint16 _innerLeft = 0; // +18: "innerLeft"
	uint16 _innerRight = 0; // +20: "innerRight"
	bool _fallUpType = false; // +22: "fallUpType"
	float _offsetX = 0; // +24: "fallUpOffsetX"
	float _offsetY = 0; // +28: "fallUpOffsetY"
	float _fallUpLeftBorder = 0; // +32
	float _fallUpRightBorder = 0; // +36
};

/** CObjHelperManager (CSingleton), objhelpers.xml; field offsets as in the original */
class ObjHelperManager {
public:
	ObjHelperManager();
	~ObjHelperManager();

	/** CObjHelperManager::Init (161594): reads objhelpers.xml */
	void init(const char *path);

	/** CObjHelperManager::GetSavePath (160F48, vtable slot 6): the file of the saved state */
	Common::String getSavePath(bool temp);
	/** CObjHelperManager::GetXmlData (1609F0, slot 7) */
	void getXmlData(Common::String &text);
	/** CObjHelperManager::SetXmlData (160E20, slot 8): "objHelperCount" */
	void setXmlData(const XmlNode &node);
	/** GetXmlData and SetXmlData for the savegames */
	void syncGame(Common::Serializer &s);

	/** CObjHelperManager::SetObjHelperCount */
	void setObjHelperCount(uint16 count) { _count = count; }
	/** CObjHelperManager::IsHitObjHelper (160C0A) */
	bool isHitObjHelper(Scene *scene, float x, float y) const;
	/** CObjHelperManager::ShowObjHelperCount (160CD8) */
	void showObjHelperCount();
	/** CObjHelperManager::UpdateObjHelperCount (160E04) */
	void updateObjHelperCount();
	/** CObjHelperManager::ShowPipeAction, HidePipeAction, ShowPipeZone, HidePipeZone: empty */
	void showPipeAction() {}
	void hidePipeAction() {}
	void showPipeZone() {}
	void hidePipeZone() {}
	/** CObjHelperManager::ShowObjHelperActionMessage (160E50) */
	void showObjHelperActionMessage();
	/** CObjHelperManager::ShowObjHelperZoneMessage (160E94) */
	void showObjHelperZoneMessage(Scene *scene);
	/** CObjHelperManager::GetOffsetY */
	int getOffsetY() const { return _offsetY; }
	/** CObjHelperManager::GetHelperType (160EF0): the type is chosen at random */
	void getHelperType();
	/** CObjHelperManager::SetWinParam (160F18) */
	void setWinParam(Scene *scene);
	/** CObjHelperManager::SetScId (161212): the defaults (key 0) when the scene has no settings */
	void setScId(Scene *scene);
	/** CObjHelperManager::ShowObjHelper (161238) */
	void showObjHelper(Scene *scene);
	/** CObjHelperManager::HideObjHelper (1613E8) */
	void hideObjHelper(Scene *scene);
	/** CObjHelperManager::CatchObjHelper (161434): a tap on the glow */
	bool catchObjHelper(Scene *scene, float x, float y);
	/** CObjHelperManager::UpdateObjHelper (161460): no caller in the Android build */
	void updateObjHelper(Scene *scene, uint32 elapsed, bool a3, bool a4);

private:
	ObjHelper *findHelper(uint32 sceneId);

	int _helperType = 0; // +8: 0 falls down, 1 falls up
	uint32 _sceneId = 0; // +12: the key of the settings of the scene
	AniObject *_helperAni = nullptr; // +16: ANI_OBJHELPER of SC_COMMON
	Common::HashMap<uint32, ObjHelper> _helpers; // +20: std::map, DEF_INFO is the key 0
		// +44: the CGuiText of the count (not ported)
	uint16 _count = 0; // +48: "objHelperCount"
	uint16 _action = 0; // +50: "action", the count that the action message costs
	uint16 _zone = 0; // +52: "zone", the count that the hint costs
	uint16 _leftBorder = 0; // +54: "leftBorder"
	uint16 _rightBorder = 0; // +56: "rightBorder"
	uint32 _areaWidth = 0; // +60: the width where the glow falls (SetWinParam)
	uint32 _areaLeft = 0; // +64: its left edge
	uint32 _areaTop = 0; // +68: the top of the visible part of the scene
	int _offsetY = 0; // +72: "offsetY"
};

/** ObjHelperHintItem: one OBJ of objhints.xml */
struct ObjHelperHintItem {
	int objectId; // +0: "id"
	int command; // +4: "cmd", the command type of the Android build
};

/** CObjHelperHint (CSingleton), objhints.xml: glow (ANI_REACT) on objects that give items */
class ObjHelperHint : public GObject {
public:
	ObjHelperHint();
	~ObjHelperHint() override;

	/** CObjHelperHint::Init (160824): reads objhints.xml */
	void init(const char *path);
	/** CObjHelperHint::CheckHintable (1603D4) */
	bool checkHintable(Interact *interaction);
	/** CObjHelperHint::InitAniObjs (160404) */
	void initAniObjs(Scene *scene);
	/** CObjHelperHint::ShowObjHelperHint (160578) */
	void showObjHelperHint(Scene *scene);
	/** CObjHelperHint::HideObjHelperHint (1605DA) */
	void hideObjHelperHint(Scene *scene);
	/** CObjHelperHint::ClearAniObjs (160628) */
	void clearAniObjs();
	/** CObjHelperHint::CheckObjHelperHint (16064A): called by CFPController::OnUpdate */
	void checkObjHelperHint(Scene *scene);

private:
	/** one glow copy and the object it is shown on */
	struct HintAni {
		VisibleObject *object;
		AniObject *ani;
	};

	AniObject *_template = nullptr; // +8: ANI_REACT of SC_COMMON
	Common::Array<HintAni> _aniObjs; // +12: std::map<CVisibleObject *, CAniObject *>, the size is +32
	Common::Array<ObjHelperHintItem> _items; // +36: std::vector<ObjHelperHintItem>
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_OBJHELPER_H
