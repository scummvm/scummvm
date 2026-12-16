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

#ifndef NGI_FULLPIPE_EXITMANAGER_H
#define NGI_FULLPIPE_EXITMANAGER_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/gobject.h"
#include "ngi/xmlnode.h"

namespace Common {
class Serializer;
}

namespace NGI {

class AniObject;
class PictureObject;
class Scene;

namespace Fullpipe {


/** CExitState of CExit::SetState (143F40) and CExitManager::SetExitState (144590) */
enum ExitState {
	kExitHidden = 0,
	kExitShown = 1,
	kExitPressed = 2,
	kExitRotating = 3 // turning to a new angle (0.4 degree per ms)
};

/** CExit, the arrow over a picture that leads into another scene (exits.xml EXIT) */
class Exit {
public:
	Exit();
	~Exit();

	/** CExit::Init: false when the picture is not in a scene that is loaded */
	bool init(const XmlNode &node);
	/** CExit::LoadParam: reads the parameters of an exit that exists */
	void loadParam(const XmlNode &node);
	/** CExit::GetXmlData (144940) */
	void getXmlData(Common::String &text) const;
	void onHide();
	void onShow();
	void onRender(float scrollX, float scrollY);
	void onUpdate(uint32 elapsed, float heroZ);
	void onMouseLKeyDown(float x, float y);
	void onMouseLKeyUp(float x, float y);
	void onMouseMove(float x, float y);
	int getSceneId() const;
	ExitState getState() const { return _state; }
	void setState(ExitState state);
	void setAngle(float angle);
	float getAngle() const { return _angle; }
	float getDestAngle() const { return _state == kExitRotating ? _newAngle : _angle; }
	void setNewAngle(float angle);
	void removeFromScene();
	void deleteArrow();
	int getVisId() const;
	void resetIntersect(bool intersect) { _intersect = intersect; }
	void initPicPressed();
	void stopRotate();
	void setOffset(float x, float y);
	bool getIntersect() const { return _intersect; }
	float getOffsetX() const { return _offsetX; }
	float getOffsetY() const { return _offsetY; }
	void setFixedZ(bool fixedZ) { _fixedZ = fixedZ; }
	/** CVisibleObject::Hit of the picture of the exit */
	bool hitPicture(float x, float y) const;

private:
	AniObject *_arrow = nullptr; // +0
	PictureObject *_picture = nullptr; // +4: "vis_dst"
	PictureObject *_pressed = nullptr; // +8: the arrow when it is pressed
	Scene *_scene = nullptr; // +12
	float _centerX = 0; // +16: the center of the picture
	float _centerY = 0; // +20
	float _offsetX = 0; // +24
	float _offsetY = 0; // +28
	float _angle = 0; // +32
	float _newAngle = 0; // +36
	float _turnAngle = 0; // +40: the angle while it turns
	ExitState _state = kExitHidden; // +44
	bool _intersect = false; // +48
	bool _fixedZ = false; // +49: "z" is given
	int _arrowCopyId = 0; // +52
	int _type = 0; // +56: 0 the arrow, 1 the arrow of a new level
	int _releaseTime = -1; // +60
	Common::String _hint; // +64
	int _hintTime = -1; // +68

	void createAndAddInScene();
	Vector2 pictureCenter() const;
};

/** CExitManager (CSingleton, NGIEngine::_exitManager): the exits of all scenes */
class ExitManager : public GObject {
public:
	ExitManager();
	~ExitManager() override;

	/** CExitManager::Init (144DBC): the EXIT nodes of exits.xml, over the scenes that exist */
	void init(const char *path);
	void onUpdate(uint32 elapsed, float heroZ);
	ExitState getState() const;
	void onRender(float scrollX, float scrollY);
	void onMouseLKeyDown(float x, float y);
	void onMouseLKeyUp(float x, float y);
	void onMouseMove(float x, float y);
	void clear();
	Exit *find(uint pictureId) const;
	ExitState getExitState(uint pictureId) const;
	float getExitAngle(uint pictureId) const;
	float getExitDestAngle(uint pictureId) const;
	void resetExitIntersect(uint pictureId, bool intersect);
	void setExitState(uint pictureId, ExitState state);
	void setExitAngle(uint pictureId, float angle);
	void setExitOffset(uint pictureId, float x, float y);
	void setFixedZ(uint pictureId, bool fixedZ);
	void rotateArrow(uint pictureId, const Common::String &where);
	/** CExitManager::OnShow: the exits of the scene are the ones of the controller */
	void onShow(int sceneId);
	void reLoad(int sceneId);
	Exit *getExitNum(int index) const;
	uint getNumExits() const { return _exits.size(); }
	/** CExitManager::SetXmlData and CleanXml: the saved state */
	void setXmlData(const XmlNode &node) override;
	void cleanXml() override;
	/** CExitManager::GetSavePath (144C40) and GetXmlData (144A68) */
	Common::String getSavePath(bool temp) override;
	void getXmlData(Common::String &text) override;
	/** CExitManager::GetXmlData and SetXmlData for the savegames (_saved: scenes not loaded yet) */
	void syncGame(Common::Serializer &s);

private:
	struct SavedExit {
		int state = 0;
		float angle = 0;
		bool intersect = false;
		float offsetX = 0;
		float offsetY = 0;
	};

	void applySaved(uint pictureId, const SavedExit &saved);

	Common::HashMap<int, SavedExit> _saved;
	Common::Array<Exit *> _exits; // +8
	Common::Array<Exit *> _sceneExits; // +20
	bool _pressed = false; // +32
	Common::ScopedPtr<XmlNode> _document; // exits.xml
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_EXITMANAGER_H
