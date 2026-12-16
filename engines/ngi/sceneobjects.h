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

#ifndef NGI_SCENEOBJECTS_H
#define NGI_SCENEOBJECTS_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/list.h"
#include "common/ptr.h"
#include "common/str.h"

#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/statics.h"
#include "ngi/vector2.h"
#include "ngi/xmlnode.h"

namespace NGI {

// Android scene object types: XML-built objects, the 8 direction grid, compositions.
// The data of no build has a SELECTION, MOVEANI, MOVELINEANI or MOTIONCONTROLLER node.

class Selection;
class Texture;
class HitregionObject;
class VisComposition;
class MoveAniObject;
class MoveLineAniObject;
class MoveCircleAniObject;
class BezierSpline;
class Motion8Controller;
class Motion8Grid;

/** Android SSelectionParams: CSelection +120 .. +151 */
struct SelectionParams {
	int _parent = 0;
	XmlColor _color;
	int _radius = 0;
	float _intensity = 1.0f;
	float _sigma = 0.0f;
};

/** Android CSelection: XML SELECTION: a blurred, colored copy of a picture (a glow) */
class Selection : public VisibleObject {
public:
	/** CSelection::CSelection (124508) */
	explicit Selection(Scene *scene);
	/** CSelection::CSelection (124580): the id and the parameters */
	Selection(Scene *scene, int id, const SelectionParams &params);
	/** CSelection::~CSelection (1244C8): the texture goes first */
	~Selection() override;
	/** CSelection::GetTexture (1243CA) */
	Texture *getTexture() const override { return _texture; }
	/** CSelection::GetFullSize (1243CE): the texture, scaled */
	Vector2 getFullSizeF() const override;
	/** CSelection::RemoveThis (124402) */
	void removeThis() override;
	uint load() override; // 124418
	void setParam(const SelectionParams &params); // 12444E
	void setRadius(int arg2); // 124476
	void setSigma(float arg2); // 12447C
	void setColor(); // 124482
	uint unload() override; // 1244B8
	/** CSelection::BlurTexture (124810), RecreateTexture (12486E) */
	void blurTexture();
	void recreateTexture();
	/** CSelection::Init (124904) */
	void init(const XmlNode &node) override;
	bool update(int counterdiff) override; // 1249E0

	Texture *_texture = nullptr; // +112: made by RecreateTexture
	VisibleObject *_source = nullptr; // +116: the object it glows around
	SelectionParams _params; // +120: the parent id, the color, radius, intensity, sigma
};

/** Android CHitregionObject: XML HITREGION: the clickable region of an object */
class HitregionObject : public GObject {
public:
	/** CHitregionObject::CHitregionObject (104C44) */
	explicit HitregionObject(VisibleObject *owner);
	/** CHitregionObject::CHitregionObject (104C78) */
	explicit HitregionObject(HitregionObject *src);
	~HitregionObject() override {}
	/** CHitregionObject::SetXmlData (104B14) and GetXmlData (104B88) */
	void setXmlData(const XmlNode &node) override;
	void getXmlData(Common::String &text) override;
	Vector2 calcPos() const; // 104CC4
	Vector2 calcSize() const; // 104D04
	bool hit(float x, float y) const; // 104D64
	Vector2 getCenter() const; // 104DD4
	void renderDbg(float arg2, float arg3); // 104E1C
	/** CHitregionObject::Init (104EDC): CGObject::Init, the four margins and the type */
	void init(const XmlNode &node);

	VisibleObject *_owner = nullptr; // +8
	float _left = 0; // +12
	float _top = 0; // +16
	float _right = 0; // +20
	float _bottom = 0; // +24
	bool _rect = false; // +28, XML type "rect"
};

/** Android CVisComposition: objects moved together (+112 the objects, +124 their offsets) */
class VisComposition : public VisibleObject {
public:
	Common::Array<VisibleObject *> _objects;
	Common::Array<Vector2> _offsets;

	VisComposition();
	~VisComposition() override;
	/** CVisComposition::Render (1263C0), vtable slot 28 */
	void render(Common::Point scroll) override;
	/** CVisComposition::RenderAtPos (1263F8), slot 35 */
	void renderAtPos(float x, float y, float z);
	/** CVisComposition::Hit (1264E0), slot 26 */
	bool visibleHit(float x, float y) override;
	/** CVisComposition::Remove (1265D8) */
	void remove(VisibleObject *object);
	/** CVisComposition::GetSizeCompos (12664C), GetPosCompos (12681C) */
	Vector2 getSizeCompos();
	Vector2 getPosCompos();
	/** CVisComposition::SortRenderables (12693C), CheckId (1269B8) */
	void sortRenderables();
	bool checkId(int id) const;
	/** CVisComposition::Add (126A60, 126AC4) */
	void add(VisibleObject *object, float offsetX, float offsetY);
	void add(VisibleObject *object);
};

/** Android CMoveAniObject: XML MOVEANI */
class MoveAniObject : public AniObject {
public:
	/** CMoveAniObject::CMoveAniObject (1116B8) */
	MoveAniObject(MoveAniObject *src, uint32 id);
	/** CMoveAniObject::CMoveAniObject (112148) */
	explicit MoveAniObject(Scene *scene);
	/** CMoveAniObject::CMoveAniObject (1122D8) */
	MoveAniObject(AniObject *src, uint32 id);
	~MoveAniObject() override {}
	/** CMoveAniObject::Centr (1117B0): the offset of the anchor point in the picture */
	Vector2 centr() const;
	/** CMoveAniObject::SetXY (111848): moves the anchor point to x, y */
	void setXY(double x, double y, bool clamp);
	/** CMoveAniObject::GetXY (111C58) */
	Vector2 getXY() const;
	/** CMoveAniObject::Move (111C80), vtable slot 40 */
	virtual void move(uint32 elapsed);
	/** CMoveAniObject::Init (1123F4): CAniObject::Init */
	void init(const XmlNode &node) override;
	/** CMoveAniObject::Update (112438) */
	bool update(int counterdiff) override;

protected:
	int _minY = 0;             // +176
	int _maxX = 0;             // +180
	int _maxY = 0;             // +184
	int _minX = 0;             // +188
	int _stepTime = 21;        // +192
	double _speed = 0.0;       // +200
	double _velocityX = 0.0;   // +208, pixels per second
	double _velocityY = 0.0;   // +216
	int _anchor = -1;          // +224: 1..9 for the picture grid, else the center
	double _restX = 0.0;       // +232
	double _restY = 0.0;       // +240
	int _stepTimer = 0;        // +248

private:
	void initFields();
};

/** Android CMoveLineAniObject: XML MOVELINEANI */
class MoveLineAniObject : public MoveAniObject {
public:
	/** CMoveLineAniObject::CMoveLineAniObject (111F80) */
	MoveLineAniObject(MoveLineAniObject *src, uint32 id);
	/** CMoveLineAniObject::CMoveLineAniObject (1121F8) */
	explicit MoveLineAniObject(Scene *scene);
	~MoveLineAniObject() override {}
	/** CMoveLineAniObject::ChangeTraekt (1115D8), vtable slot 42: runs the line backwards */
	virtual void changeTraekt();
	/** CMoveLineAniObject::ChangeLine (111B40), vtable slot 41 */
	virtual void changeLine(Vector2 start, Vector2 end, bool atStart);
	/** CMoveLineAniObject::Move (111D28) */
	void move(uint32 elapsed) override;
	/** CMoveLineAniObject::Init (1123FC): CMoveAniObject::Init */
	void init(const XmlNode &node) override;

private:
	double _directionX = 0.0;  // +256
	double _directionY = 0.0;  // +264
	Vector2 _start = Vector2(); // +272
	Vector2 _end = Vector2();   // +280
};

/** Android CMoveCircleAniObject */
class MoveCircleAniObject : public MoveAniObject {
public:
	/** CMoveCircleAniObject::CMoveCircleAniObject (1120B4) */
	MoveCircleAniObject(MoveCircleAniObject *src, uint32 id);
	/** CMoveCircleAniObject::CMoveCircleAniObject (1122A8) */
	explicit MoveCircleAniObject(Scene *scene);
	/** CMoveCircleAniObject::CMoveCircleAniObject (112398) */
	MoveCircleAniObject(AniObject *src, uint32 id);
	~MoveCircleAniObject() override {}
	/** CMoveCircleAniObject::Move (111E18) */
	void move(uint32 elapsed) override;
	/** CMoveCircleAniObject::GetRadius (112020) */
	float getRadius() const;
	/** CMoveCircleAniObject::SetCenterCircle (112026): the radius is the distance to the center */
	float setCenterCircle(Vector2 center);
	/** CMoveCircleAniObject::GetCenterCircle (112096) */
	Vector2 getCenterCircle() const;
	/** CMoveCircleAniObject::SetAngle (1120A8), GetAngle (1120AE) */
	void setAngle(float angle);
	float getAngle() const;
	/** CMoveCircleAniObject::SetStop (112138), IsStopped (11213E) */
	void setStop(bool stop);
	bool isStopped() const;
	/** CMoveCircleAniObject::Init (112404) */
	void init(const XmlNode &node) override;

private:
	float _radius = 0.0f;      // +252
	float _angle = 0.0f;       // +256
	Vector2 _center = Vector2(); // +260
	bool _stopped = false;     // +268
};

/** Android CBezierSpline: a cubic curve in count + 1 points; no vtable, nothing calls it */
class BezierSpline {
public:
	/** CBezierSpline::CBezierSpline (F4DCE) */
	BezierSpline(Vector2 first, Vector2 control1, Vector2 control2, Vector2 last, int count);
	/** CBezierSpline::SetParams (F4E02) */
	void setParams(Vector2 first, Vector2 control1, Vector2 control2, Vector2 last, int count);
	/** CBezierSpline::CalculateBezierPoint (F4E30) */
	Vector2 calculateBezierPoint(float t) const;
	/** CBezierSpline::GetDrawPoints (F4F1C) */
	const Common::Array<Vector2> &getDrawPoints() const { return _drawPoints; }
	/** CBezierSpline::GetPointFirst (F4F20), GetControlPoint1 (F4F2A) */
	Vector2 getPointFirst() const;
	Vector2 getControlPoint1() const;
	/** CBezierSpline::GetControlPoint2 (F4F34), GetPointLast (F4F3E) */
	Vector2 getControlPoint2() const;
	Vector2 getPointLast() const;
	/** CBezierSpline::CalcDrawPoints (F500C) */
	void calcDrawPoints();
	/** CBezierSpline::RenderDbg (F5070) */
	void renderDbg();

private:
	Vector2 _first;    // +0
	Vector2 _control1; // +8
	Vector2 _control2; // +16
	Vector2 _last;     // +24
	int _count;        // +32
	Common::Array<Vector2> _drawPoints; // +36
};

/** CMotion8Cell: a CELL of the grid (20 bytes) */
struct Motion8Cell {
	/** +0, +4, +8: the cell before on the path and the direction of the step into this one */
	int _field0 = -1;
	int _field1 = -1;
	int _field2 = -1;
	/** +12: the search has been here */
	bool _flag = false;
	int _pass = 2;
};

/** Move8Item: a MOVEITEM of the grid, the value of the map by "dir" */
struct Move8Item {
	Common::String _id;
	Common::String _static;
	float _halfWidth = 0.0f;
	float _height = 0.0f;
	Common::String _stepXName;
	Common::String _stepYName;
	float _stepX = 0.0f;
	float _stepY = 0.0f;
};

/** CPath8Item: a step of the path of the grid, the cell and the direction (12 bytes) */
struct Path8Item {
	int _x = 0;
	int _y = 0;
	int _dir = 0;

	Path8Item() {}
	Path8Item(int x, int y, int dir) : _x(x), _y(y), _dir(dir) {}
};

/** Android CMotion8Grid: XML MOTIONCONTROLLER > GRID */
class Motion8Grid {
	friend struct LoadDump;
	friend struct XmlCheck;
	friend struct SceneDesignAccess;

public:
	/** CMotion8Grid::CMotion8Grid(CScene *, CXmlNode &) (110CD8) */
	Motion8Grid(Scene *scene, const XmlNode &node);
	virtual ~Motion8Grid();
	/** CMotion8Grid::Update (1102FE) */
	void update(uint32 elapsed);
	/** CMotion8Grid::GetCell (11030C): nullptr outside of the grid */
	Motion8Cell *getCell(int x, int y);
	/** CMotion8Grid::GetCellCenter (110354): (0, 0) outside of the grid */
	Vector2 getCellCenter(int x, int y) const;
	/** CMotion8Grid::GetCell8State (1103C8) */
	int getCell8State(int x, int y);
	/** CMotion8Grid::CheckCell (1103D6): the cell next to (x, y) joins the search */
	void checkCell(int x, int y, int dx, int dy, int dir, Common::List<Path8Item> &search);
	/** CMotion8Grid::ClearQueue (110426) */
	void clearQueue();
	/** CMotion8Grid::GetCursorType (11043C) */
	int getCursorType(float x, float y);
	/** CMotion8Grid::RenderDbg (1104A8) */
	void renderDbg();
	/** CMotion8Grid::CreateQueue (11097C) */
	MessageQueue *createQueue();
	/** CMotion8Grid::CalcPath (1112C0): 0 found, 1 no way, 2 start blocked, 3 end outside */
	int calcPath(int startX, int startY, int endX, int endY);
	/** CMotion8Grid::CalcPath (11152C): the points in the scene */
	int calcPath(float startX, float startY, float endX, float endY);

private:
	float _sizeX; // +0
	float _sizeY; // +4
	float _startX; // +8
	float _startY; // +12
	int _width; // +16
	Common::Array<Motion8Cell> _cells; // +20
	Common::Array<Path8Item> _path; // +32
	Common::String _hero; // +44
	Common::HashMap<int, Move8Item> _moveItems; // +48, the std::map by "dir"
	MessageQueue *_queue = nullptr; // +72
	Scene *_scene; // +76
};

/** Android CMotion8Controller: XML MOTIONCONTROLLER: the 8 direction movement on a grid */
class Motion8Controller {
	friend struct LoadDump;
	friend struct XmlCheck;
	friend struct SceneDesignAccess;

public:
	/** CMotion8Controller::CMotion8Controller(CScene *, CXmlNode &) (11121C) */
	Motion8Controller(Scene *scene, const XmlNode &node);
	virtual ~Motion8Controller() {}
	/** CMotion8Controller::Update (11047C), ClearQueue (11048A), GetCursorType (110498) */
	void update(uint32 elapsed);
	void clearQueue();
	int getCursorType(float x, float y);
	/** CMotion8Controller::RenderDbg (1106E4) */
	void renderDbg();
	/** CMotion8Controller::CalcPath (1115AE): 2 without a grid */
	int calcPath(float startX, float startY, float endX, float endY);

private:
	Scene *_scene; // +0
	Common::ScopedPtr<Motion8Grid> _grid; // +4
};

} // End of namespace NGI

#endif // NGI_SCENEOBJECTS_H
