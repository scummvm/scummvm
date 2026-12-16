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

// Based on Phantasma code by Thomas Harte (2013),
// available at https://github.com/TomHarte/Phantasma/ (MIT)

#ifndef FREESCAPE_AREA_H
#define FREESCAPE_AREA_H

#include "math/ray.h"
#include "math/vector3d.h"

#include "freescape/language/instruction.h"
#include "freescape/objects/object.h"
#include "freescape/objects/group.h"


namespace Freescape {

typedef Common::HashMap<uint16, Object *> ObjectMap;
typedef Common::Array<Object *> ObjectArray;

class Area {
public:
	enum RenderDepthLayer {
		kRenderDepthAll,
		kRenderDepthBackground,
		kRenderDepthForeground
	};

	Area(uint16 areaID, uint16 areaFlags, ObjectMap *objectsByID, ObjectMap *entrancesByID, bool isCastle);
	virtual ~Area();

	Common::String _name;
	Object *objectWithID(uint16 objectID);
	Object *entranceWithID(uint16 objectID);
	Common::List<int> getEntranceIds();

	void changeObjectID(uint16 objectID, uint16 newObjectID);
	ObjectArray getSensors();
	uint16 getAreaID();
	Common::Array<Object *> &getSortedObjects() { return _sortedObjects; }
	ObjectMap *getObjectsByID() { return _objectsByID; }
	ObjectMap *getEntrancesByID() { return _entrancesByID; }
	uint16 getAreaFlags();
	uint8 getScale();
	void remapColor(int index, int color);
	void unremapColor(int index);
	void draw(Renderer *gfx, uint32 animationTicks, Math::Vector3d camera, Math::Vector3d direction, float roll, bool insideWait, float fov, float aspectRatio, float nearClipPlane, float farClipPlane);
	void drawDepthLayer(Renderer *gfx, uint32 animationTicks, Math::Vector3d camera, Math::Vector3d direction, float roll, bool insideWait, RenderDepthLayer depthLayer, float foregroundDistance, float fov, float aspectRatio, float nearClipPlane, float farClipPlane);
	void drawGroup(Renderer *gfx, Group *group, bool runAnimation);
	void show();

	// lineTolerance: lines are hit when the ray passes this close for each unit of distance
	// pickAsDrawn: flat objects too, and the object drawn last wins, as in a pick from the picture
	Object *checkCollisionRay(const Math::Ray &ray, int raySize, bool skipTransparent = false, float lineTolerance = 0, bool pickAsDrawn = false);
	bool checkInSight(const Math::Ray &ray, float maxDistance);
	Math::Vector3d separateFromWall(const Math::Vector3d &position);
	Math::Vector3d separateCameraFromWall(const Math::Vector3d &eye, float separation);
	ObjectArray checkCollisions(const Math::AABB &boundingBox);
	bool checkIfPlayerWasCrushed(const Math::AABB &boundingBox);
	Math::Vector3d resolveCollisions(Math::Vector3d const &lastPosition, Math::Vector3d const &newPosition, int playerHeight);
	void addObjectFromArea(int16 id, Area *global);
	void addGroupFromArea(int16 id, Area *global);
	void addObject(Object *obj);
	void addFloor(uint8 extraColor = 0);
	void addStructure(Area *global);
	// The original shares the global objects: an area it enters shows the ones of its structure and
	// hides the rest, whatever happened to them before (Total Eclipse ZX: $C2FE)
	void resetStructure();
	void removeObject(int16 id);
	void resetArea();
	void resetAreaGroups();
	bool isOutside();
	bool hasSyntheticFloor() const { return _hasSyntheticFloor; }
	bool hasDrawableObjects() const { return !_drawableObjects.empty(); }
	bool hasActiveGroups();

	Common::Array<Common::String> _conditionSources;
	Common::Array<FCLInstructionVector> _conditions;

	// Serialization
	void saveObjects(Common::WriteStream *stream);
	void loadObjects(Common::SeekableReadStream *stream, Area *global);

	// Driller specific
	Common::Point _gasPocketPosition;
	uint32 _gasPocketRadius;

	// Castle Master specific
	bool _isCastle;

	uint8 _scale;
	uint8 _skyColor;
	uint8 _groundColor;
	uint8 _usualBackgroundColor;
	uint8 _underFireBackgroundColor;
	uint8 _inkColor;
	uint8 _paperColor;
	uint8 _extraColor[4];
	bool _colorCycling; // Amiga/Atari: bit 14 of area header enables COLOR15 cycling
	ColorReMap _colorRemaps;

	uint32 _lastTick;

private:
	Math::Vector3d _lastCameraPosition;
	Math::Vector3d _lastCameraDirection;
	float _lastCameraRoll;
	float _lastFov;
	float _lastAspectRatio;
	float _lastNearClipPlane;
	float _lastFarClipPlane;
	ObjectArray _sortedObjects;
	ObjectArray _depthLayerSortedObjects;
	Math::Vector3d _lastDepthLayerCameraPosition;
	Math::Vector3d _lastDepthLayerCameraDirection;
	float _lastDepthLayerCameraRoll;
	float _lastDepthLayerFov;
	float _lastDepthLayerAspectRatio;
	float _lastDepthLayerNearClipPlane;
	float _lastDepthLayerFarClipPlane;
	RenderDepthLayer _lastRenderDepthLayer;
	float _lastForegroundDistance;
	uint32 _lastDepthLayerTick;

	uint16 _areaID;
	uint16 _areaFlags;
	bool _hasSyntheticFloor;
	ObjectMap *_objectsByID;
	ObjectMap *_entrancesByID;
	ObjectArray _drawableObjects;
	ObjectMap _addedObjects;
	Object *objectWithIDFromMap(ObjectMap *map, uint16 objectID);
};

} // End of namespace Freescape

#endif // FREESCAPE_AREA_H
