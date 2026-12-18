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

#ifndef NGI_DT_SCENEDESIGN_DATA_H
#define NGI_DT_SCENEDESIGN_DATA_H

// The data layer of the Scene design tool: plain structs, no ImGui. A provider of a game
// family reads the current scene of the game and fills a SceneDesign; the window draws
// the elements generically.

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"

namespace Graphics {
class ManagedSurface;
}

namespace NGI {

struct Bitmap;

namespace DT {

/** The layers of the window, in drawing order (a later layer is drawn over an earlier one) */
enum SceneLayer {
	kSdPicture,      // picture objects: bounds and z
	kSdAnimation,    // animated objects (and the objects of the arcade scenes)
	kSdHit,          // hit regions and grid objects
	kSdInteraction,  // interactions of the scene: the object and the point where the hero stands
	kSdWalkZone,     // regions of the motion controllers
	kSdWalkGrid,     // cells of the walk grids
	kSdWalkLink,     // links of the motion graph
	kSdWalkNode,     // nodes of the motion graph
	kSdLadder,       // ladders
	kSdConnection,   // connection points between the motion controllers
	kSdExit,         // exits to other scenes and the entrances
	kSdDepth,        // depth list, z controller, scroll layers, perspective
	kSdPhysics,      // ODE geoms of the arcade games
	kSdTrigger,      // zones, triggers and controllers without a picture
	kSdScroll,       // scroll binders, camera limits
	kSdHero,         // the hero
	kSdCamera,       // the screen rectangle
	kSdLayerCount
};

/** An RGBA color as the ImGui IM_COL32 packs it (red in the low byte) */
constexpr uint32 sdColor(uint r, uint g, uint b, uint a = 255) {
	return r | (g << 8) | (b << 16) | (a << 24);
}

struct SceneLayerInfo {
	const char *_name;
	uint32 _color; // the default color of the layer
};

const SceneLayerInfo &sceneLayerInfo(int layer);

struct SdPoint {
	float x;
	float y;

	SdPoint() : x(0), y(0) {}
	SdPoint(float px, float py) : x(px), y(py) {}
};

/** The shape of an element in scene coordinates. kRect has two points (top left, bottom right) */
struct SceneShape {
	enum Kind {
		kNone,     // no place in the scene (an entrance without a position)
		kPoint,    // one point
		kRect,     // two points
		kPolyline, // an open line
		kPolygon,  // a closed polygon
		kCircle    // one point and a radius
	};

	Kind _kind = kNone;
	Common::Array<SdPoint> _points;
	float _radius = 0;

	static SceneShape point(float x, float y);
	static SceneShape rect(float left, float top, float right, float bottom);
	static SceneShape line(float x1, float y1, float x2, float y2);
	static SceneShape circle(float x, float y, float radius);

	/** The box around the shape; false for kNone */
	bool bounds(float &left, float &top, float &right, float &bottom) const;
	/** The distance of the point to the shape: 0 inside a rect, polygon or circle, else to
	    the outline */
	float distance(float x, float y) const;
};

/** One thing of the scene that the window can show */
struct SceneElement {
	SceneLayer _layer = kSdPicture;
	int _id = 0;
	int _copy = 0;
	Common::String _name;    // UTF-8, the symbolic or the title name of the game, may be empty
	Common::String _kind;    // the class or the kind of the element
	SceneShape _shape;
	float _z = 0;
	bool _hasZ = false;
	uint32 _flags = 0;
	Common::String _flagsText;
	uint32 _color = 0;       // 0: the color of the layer
	int _grid = -1;          // the cells of this element in SceneDesign::_grids
	Common::Array<Common::String> _details;

	void detail(const char *format, ...) GCC_PRINTF(2, 3);
};

/** A grid of cells: the cell (col, row) is the quad of four corners of the lattice, a color
    0 is not drawn */
struct SceneGrid {
	Common::String _name;
	int _cols = 0;
	int _rows = 0;
	Common::Array<SdPoint> _corners;  // (cols + 1) * (rows + 1) points, row by row
	Common::Array<uint32> _colors;    // cols * rows, an alpha 0 is a cell that is not drawn
	Common::Array<int> _values;       // cols * rows, the value of the cell as the game keeps it

	/** a regular grid at the origin with the cell size */
	void makeRegular(float x0, float y0, float cellWidth, float cellHeight, int cols, int rows);
};

/** What a provider has found in the current scene: the size, the camera and all the elements */
struct SceneDesign {
	uint64 _key = 0;                  // changes when the game shows another scene (or a new object of it)
	int _gid = 0;
	int _sceneId = 0;
	Common::String _sceneName;
	Common::String _family;           // the provider that made it
	int _width = 0;                   // the size of the scene in pixels
	int _height = 0;
	Common::Rect _screen;             // what the game shows of the scene (the camera), scene coordinates
	Common::Point _toScreen;          // game pixel = scene point - _screen top left + _toScreen (the margin of the wide screens)
	bool _hasHero = false;
	SdPoint _hero;
	Common::Array<SceneElement> _elements;
	Common::Array<SceneGrid> _grids;
	Common::Array<Common::String> _notes;
	uint _counts[kSdLayerCount];

	SceneDesign() { clearCounts(); }
	void clearCounts();
	void clear();
	SceneElement &add(SceneLayer layer, const char *kind);
	void countLayers();
};

/** What the background picture of the scene shows */
struct SceneBackgroundOptions {
	bool _hiddenPictures = false;     // the pictures that the game does not show too
	bool _animations = false;         // the animated objects at their current frame
};

/** The elements under the scene point, the topmost first; layerOn says which layers count
    (null: all). Of the screen rectangle only the outline counts, of a grid the cells with a color */
void sceneDesignPick(const SceneDesign &design, const bool *layerOn, float x, float y, float tolerance, Common::Array<int> &hits);

// ---- the providers (one file per family of games, selected by sceneDesignFamily) ----

enum SceneFamily {
	kSdFamilyNone,
	kSdFamilyScene,  // the shared Scene of all games but the arcade ones (dt-scenedesign-scene.cpp)
	kSdFamilyArcade, // the CScene of lostpilots and vladimir with their ODE bodies (dt-scenedesign-arcade.cpp)
	kSdFamilyScript  // the scenes of the script driven game: grid, objects, characters (dt-scenedesign-newrobinson.cpp)
};

/** The family of the running game, kSdFamilyNone when there is nothing to show */
SceneFamily sceneDesignFamily();
/** The identity of what is shown now (the scene and its object), 0 without a scene; cheap,
    read each frame */
uint64 sceneDesignKey();
/** Fills the design from the current scene; false without one */
bool sceneDesignCollect(SceneDesign &design);
/** What the game shows of the scene right now (cheap, read every frame in the overlay);
    false without a scene */
bool sceneDesignCamera(Common::Rect &screen, Common::Point &toScreen);
/** Draws the pictures of the scene into the surface of design._width x design._height
    (RGBA, transparent where nothing is) */
bool sceneDesignRenderBackground(const SceneDesign &design, const SceneBackgroundOptions &options, Graphics::ManagedSurface &surface);

// the families (the dispatcher is in dt-scenedesign.cpp)
uint64 sceneFamilySceneKey();
bool sceneFamilySceneCollect(SceneDesign &design);
bool sceneFamilySceneCamera(Common::Rect &screen, Common::Point &toScreen);
bool sceneFamilySceneBackground(const SceneDesign &design, const SceneBackgroundOptions &options, Graphics::ManagedSurface &surface);
uint64 sceneFamilyArcadeKey();
bool sceneFamilyArcadeCollect(SceneDesign &design);
bool sceneFamilyArcadeCamera(Common::Rect &screen, Common::Point &toScreen);
bool sceneFamilyArcadeBackground(const SceneDesign &design, const SceneBackgroundOptions &options, Graphics::ManagedSurface &surface);

uint64 sceneFamilyScriptKey();
bool sceneFamilyScriptCollect(SceneDesign &design);
bool sceneFamilyScriptCamera(Common::Rect &screen, Common::Point &toScreen);
bool sceneFamilyScriptBackground(const SceneDesign &design, const SceneBackgroundOptions &options, Graphics::ManagedSurface &surface);

// ---- helpers for the providers ----

/** The pixels of a Bitmap of the engine (any of its surfaces) put at the position: the
    picture as the game draws it */
void sdBlitBitmap(Graphics::ManagedSurface &target, const Bitmap &bitmap, int x, int y);
/** The same with a decoded RGBA picture (alpha 0 is not drawn) */
void sdBlitSurface(Graphics::ManagedSurface &target, const Graphics::ManagedSurface &surface, int x, int y);
/** "0x1234 (visible, ...)" from a table of bit names */
struct SdFlagName {
	uint32 _mask;
	const char *_name;
};
Common::String sdFlagsText(uint32 flags, const SdFlagName *names);
/** A short text of a shape: "x, y, w x h" */
Common::String sdShapeText(const SceneShape &shape);

} // namespace DT
} // namespace NGI

#endif
