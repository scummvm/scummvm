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

#ifndef NGI_MOTION_H
#define NGI_MOTION_H

#include "ngi/anihandler.h"
#include "ngi/region.h"

namespace NGI {

class MctlConnectionPoint;
class MovGraph;
class MovGraphLink;
class MctrlMessageQueue;
class MessageQueue;
class XmlNode;
struct GrPathDesc;
struct PathDesc;

int startWalkTo(int objId, int objKey, int x, int y, int a5);
bool doSomeAnimation(int objId, int objKey, int a3);
bool doSomeAnimation2(int objId, int objKey);

class MotionController : public CObject {
public:
	Scene *_scene = nullptr; // CMotionController +4
	bool _isEnabled;

public:
	MotionController() : _isEnabled(true) {}
	/** CMotionController::CMotionController(CScene *) (1AD93C) */
	MotionController(Scene *scene) : _scene(scene), _isEnabled(true) {}
	/** CMotionController::CMotionController(CXmlNode &, CScene *) (1AD960) */
	MotionController(const XmlNode &node, Scene *scene) : _scene(scene), _isEnabled(true) {}
	~MotionController() override {}
	bool load(MfcArchive &file) override;
	virtual void methodC() {}
	virtual void method10() {}
	virtual void deactivate() { _isEnabled = false; }
	virtual void activate() { _isEnabled = true; }
	virtual void attachObject(AniObject *obj) {}
	virtual int detachObject(AniObject *obj) { return 0; }
	virtual void detachAllObjects() {}
	virtual Common::Array<PathDesc *> *getPaths(AniObject *ani, float x, float y, int flag1, int *rescount) { return 0; }
	virtual bool setPosImmediate(AniObject *obj, float x, float y) { return false; }
	// Android CMotionController::StartMove(CAniObject *, ulong): empty stub, never overridden
	virtual int method30() { return 0; }
	virtual MessageQueue *startMove(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) { return 0; }
	virtual void setSelFunc(GrPathDesc *(*_callback1)(AniObject *ani, Common::Array<PathDesc *> *items, signed int counter)) {}
	virtual bool resetPosition(AniObject *ani, int flag) { return 0; }
	virtual int checkCurrentPath() { return 0; }
	virtual bool canDropInventory(AniObject *ani, float x, float y) { return false; }
	virtual bool checkPoint(float x, float y) { return false; }
	// CMovGraph/CMctlCompound::GetNearestPoint(vector2): nearest graph point, (-1, -1) if none
	virtual Vector2 getNearestWalkPoint(float x, float y) {
		Vector2 point;
		point.x = -1.0f;
		point.y = -1.0f;
		return point;
	}
	virtual int getStopStatics(AniObject *ani, float x, float y) { return -1; }
	virtual MessageQueue *makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) { return 0; }

	void lockLink(const char *linkName, bool enable);
	// CMotionController::GetGraphLink (1ACC2E), slot 21
	virtual MovGraphLink *getGraphLink(const char *name) { return nullptr; }
	// CMotionController::OnRender (1ACC1E), slot 2: debug drawing, empty in the base
	virtual void onRender(Vector2 offset) {}
	// CMotionController::StartMotionQueue (1AD984): not virtual, no callers
	int startMotionQueue(AniObject *ani, MctrlMessageQueue *queue) { return 0; }
	// CMotionController::GetZone (1AA278), slot 19
	virtual int getZone() { return 0; }
	// CMotionController::GetUtmostPoint (1ACC44), slot 23: the point itself
	virtual Vector2 getUtmostPoint(bool flag, float x, float y) {
		Vector2 point;
		point.x = x;
		point.y = y;
		return point;
	}
};

class MovGraphReact : public CObject {
public:
	/** the points of the polygon (CReactPolygonal +20, CReactParallel +32, floats as the original) */
	Common::Array<Vector2> _points;
	/** CMovGraphReact +4: the region that HitTest reads */
	Region _region;

public:
	virtual void setAnchorPoints(float x1, float y1, float x2, float y2) {}
	virtual void create() {}
	virtual bool hitTest(float x, float y);
};

class MctlItem : public CObject {
public:
	Common::ScopedPtr<MotionController> _motionControllerObj;
	Common::ScopedPtr<MovGraphReact> _movGraphReactObj;
	Common::Array<MctlConnectionPoint *> _connectionPoints;
	float _ofsX;
	float _ofsY;
	float _ofsZ;

public:
	MctlItem() : _ofsX(0), _ofsY(0), _ofsZ(0) {}
	~MctlItem() override;
};

class MctlCompound : public MotionController {
public:
	/** list items are owned */
	Common::Array<MctlItem *> _motionControllers;

	MctlCompound() { _objtype = kObjTypeMctlCompound; }
	/** CMctlCompound::CMctlCompound(CXmlNode &, CScene *) (1A9F18) */
	MctlCompound(const XmlNode &node, Scene *scene);
	~MctlCompound() override;

	bool load(MfcArchive &file) override;
	bool checkPoint(float x, float y) override;
	Vector2 getNearestWalkPoint(float x, float y) override;
	MovGraphLink *getGraphLink(const char *name) override;

	void attachObject(AniObject *obj) override;
	int detachObject(AniObject *obj) override;
	void detachAllObjects() override;
	MessageQueue *startMove(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;
	MessageQueue *makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;

	void initMctlGraph();
	MctlConnectionPoint *getNextPoint(float ox, float oy, int destIndex, float connectionX, float connectionY, int sourceIndex, double *minDistancePtr);
	void replaceNodeX(int from, int to);

	uint getNumChildren() { return _motionControllers.size(); }
	MotionController *getChild(int num) { return _motionControllers[num]->_motionControllerObj.get(); }
};

struct MctlLadderMovementVars {
	int upGoId;
	int downGoId;
	int upStopId;
	int downStopId;
	int upStartId;
	int downStartId;
};

struct LmctlAni {
	int aniId;
	int staticIdCount;
	MctlLadderMovementVars *movementIds;
	int *staticIds;
};

/** the 201509 graphs and ladders use the one CSingleton<CAniHandler>, the Windows ones their own */
AniHandler &sharedAniHandler(AniHandler &own);

class MctlLadder : public MotionController {
public:
	float _x;
	float _y;
	int _z;
	float _stepX;
	float _stepY;
	float _entryOffsetX;
	float _entryOffsetY;
	Common::Array<LmctlAni *> _ladmovements;
	AniHandler _ownAniHandler;
	AniHandler &_aniHandler = sharedAniHandler(_ownAniHandler);

	void freeMovements();

public:
	MctlLadder();
	/** CMctlLadder::CMctlLadder (1ACCDC), with the scene */
	explicit MctlLadder(Scene *scene);
	~MctlLadder() override;
	int getCurrentStep(AniObject *man);

	void attachObject(AniObject *obj) override;
	int detachObject(AniObject *obj) override { return 1; }
	void detachAllObjects() override;
	MessageQueue *startMove(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;
	MessageQueue *makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;

	MessageQueue *makeQueue(AniObject *ani, int off);
	MessageQueue *makeQueue(AniObject *ani, int index, int from, int to);

private:
	int findIndex(AniObject *obj);
	bool fillData(AniObject *ani, LmctlAni *movement);
};

class MovGraphNode : public CObject {
public:
	int _id = 0;
	float _x;
	float _y;
	float _z;
	int16 _field_10;
	int _flags;

public:
	MovGraphNode() : _x(0), _y(0), _z(0), _field_10(0), _flags(0) { _objtype = kObjTypeMovGraphNode; }
	/** CMovGraphNode::CMovGraphNode(CXmlNode &) (1AFAF4) */
	explicit MovGraphNode(const XmlNode &node);
	bool load(MfcArchive &file) override;
};

class ReactParallel : public MovGraphReact {
	friend struct LoadDump;
	//CRgn _rgn;
	float _x1;
	float _y1;
	float _x2;
	float _y2;
	int _left;
	int _right;

public:
	ReactParallel(int left = 0, int right = 0);
	/** CReactParallel::CReactParallel(CXmlNode &) (1B07B8) */
	explicit ReactParallel(const XmlNode &node);
	bool load(MfcArchive &file) override;

	void setAnchorPoints(float x1, float y1, float x2, float y2) override;
	void create() override;
};

class ReactPolygonal : public MovGraphReact {
	friend struct LoadDump;
	Common::Rect _bbox;
	float _centerX;
	float _centerY;

public:
	ReactPolygonal(int centerX = 0, int centerY = 0);
	/** CReactPolygonal::CReactPolygonal(CXmlNode &) (1B086C) */
	explicit ReactPolygonal(const XmlNode &node);

	bool load(MfcArchive &file) override;

	void setAnchorPoints(float x1, float y1, float x2, float y2) override;
	void create() override;

	Common::Rect getBBox();
};

class ReactElliptic : public MovGraphReact {
	friend struct LoadDump;
	// CReactElliptic +8 and +12 (read as centerY, centerX), +16 and +20 (read as radiusX, radiusY)
	int _centerY;
	int _centerX;
	float _radiusX;
	float _radiusY;

public:
	/** CReactElliptic::CReactElliptic(CXmlNode &) (1B0738) */
	explicit ReactElliptic(const XmlNode &node);

	void setAnchorPoints(float x1, float y1, float x2, float y2) override;
	void create() override;
};

class MovGraphLink : public CObject {
 public:
	MovGraphNode *_graphSrc;
	MovGraphNode *_graphDst;
	DWordArray _movementIds;
	DWordArray _staticsIds;
	// XML stores the facing separately from the movement or statics ID.
	Common::Array<bool> _movementMirrors;
	Common::Array<bool> _staticsMirrors;
	uint32 _flags;
	int _field_38;
	int _field_3C;
	double _length;
	double _angle;
	MovGraphReact *_movGraphReact;
	Common::String _title;

  public:
	MovGraphLink();
	/** CMovGraphLink::CMovGraphLink(CXmlNode &, CMovGraph *) (1AFEA8) */
	MovGraphLink(const XmlNode &node, MovGraph *graph);
	~MovGraphLink() override;

	bool load(MfcArchive &file) override;

	void recalcLength();
};
typedef Common::Array<MovGraphLink *> MovGraphLinkList;

struct MovStep {
	int reverse;
	MovGraphLink *link;
};

struct GrPathDesc {
	Common::Array<MovStep *> _steps;
	int _stepCount;
	int _afield_8;
	MovGraphLink *_link;
	double _linkFraction;
	Common::Point _position;
};

struct PathDesc {
	GrPathDesc *path;
	int _length;
	int _mfield_8;
	int _mfield_C;
};

struct NavDatum {
	AniObject *ani;
	int field_4;
	GrPathDesc currentPath;
	Common::Array<PathDesc *> *candidatePaths;
	int candidatePathCount;
	int field_30;
	int field_34;
	int field_38;
	int field_3C;

	NavDatum();
	void clearPathList();
};

class MovGraph : public MotionController {
friend class MctlCompound;
friend class MctlGraph;
friend class MotionController;
public:
	typedef ObList<MovGraphNode> NodeList;
	typedef ObList<MovGraphLink> LinkList;
	NodeList _nodes;
	LinkList _links;

private:
	void init();

	int _linkItemOffset;
	Common::Array<NavDatum> _items;
	GrPathDesc *(*_selFunc)(AniObject *ani, Common::Array<PathDesc *> *items, signed int counter);
	AniHandler _ownAniHandler;
	AniHandler &_aniHandler = sharedAniHandler(_ownAniHandler);

public:
	MovGraph();
	/** CMovGraph::CMovGraph(CXmlNode &, CScene *) (1AF950) */
	MovGraph(const XmlNode &node, Scene *scene);
	~MovGraph() override;

	static int messageHandler(Command *cmd);

	bool load(MfcArchive &file) override;

	Vector2 getNearestWalkPoint(float x, float y) override;
	MovGraphLink *getGraphLink(const char *name) override;
	void attachObject(AniObject *obj) override;
	int detachObject(AniObject *obj) override;
	void detachAllObjects() override;
	Common::Array<PathDesc *> *getPaths(AniObject *ani, float x, float y, int flag1, int *rescount) override;
	bool setPosImmediate(AniObject *obj, float x, float y) override;
	MessageQueue *startMove(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;
	void setSelFunc(GrPathDesc *(*_selFunc)(AniObject *ani, Common::Array<PathDesc *> *items, signed int counter)) override;
	bool resetPosition(AniObject *ani, int flag) override;
	bool canDropInventory(AniObject *ani, float x, float y) override;
	MessageQueue *makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;
	virtual MessageQueue *startMove(AniObject *ani, GrPathDesc *movarr, int staticsId);

	double putToLink(Common::Point *point, MovGraphLink *link, int fuzzyMatch);
	/** CMovGraph::PutToLink (1AEA58) */
	double putToLink(Vector2 *point, MovGraphLink *link, int fuzzyMatch);
	void recalcLinkParams();
	bool getNearestPoint(int unusedArg, Common::Point *p, GrPathDesc *movarr);
	MovGraphNode *findNearestNode(int ox, int oy);
	MovGraphNode *getNodeById(int id) const;
	int getObjectIndex(AniObject *ani);
	Common::Array<GrPathDesc *> *getHitPoints(int x, int y, int *arrSize, int flag1, int flag2);
	void findAllPaths(MovGraphLink *lnk, MovGraphLink *lnk2, MovGraphLinkList &tempObList1, MovGraphLinkList &tempObList2);
	Common::Array<PathDesc *> *getPaths(GrPathDesc *movarr1, GrPathDesc *movarr2, int *listCount);
	void genMovItem(PathDesc *movitem, MovGraphLink *grlink, GrPathDesc *movarr1, GrPathDesc *movarr2);
	bool getHitPoint(int idx, int x, int y, GrPathDesc *arr, int a6);
	MessageQueue *sub1(AniObject *ani, int x, int y, int a5, int x1, int y1, int a8, int a9);
	MessageQueue *makeWholeQueue(AniObject *ani, GrPathDesc *movarr, int staticsId);
	void setEnds(MovStep *step1, MovStep *step2);
};

class Movement;
class ObjectIdList;

struct MG2I {
	int _movementId;
	Movement *_movement;
	float _deltaX;
	float _deltaY;
	bool _mirror;

	bool setMovement(AniObject *ani, int id, const ObjectIdList *ids);
};

struct MctlAniSub {
	int _nextStaticId;
	int _prevStaticId;
	MG2I _walk[3];
	MG2I _turn[4];
	MG2I _turnS[4];
};

struct LinkOrNode {
	MovGraphLink *link;
	MovGraphNode *node;
};

struct GmctlPathItem {
	int direction;
	int x;
	int y;
	int z;
};

struct GmctlMqStruct {
	int objectIndex;
	/** floats in the original (CGmctlMqStruct +4 .. +16) */
	Vector2 sourcePos;
	Vector2 destPos;
	int sourceZ;
	int destZ;
	int sourceDir;
	int destDir;
	Common::Array<GmctlPathItem> items;
	int flags;

	GmctlMqStruct() { clear(); }
	void clear();
};

struct GmctlAni { // 744
	int _objectId;
	AniObject *_ani;
	MctlAniSub _directions[4];  // 184
};

class MctlGraph : public MovGraph {
public:
	Common::Array<GmctlAni> _aniData;

public:
	MctlGraph() {}
	/** CMctlGraph::CMctlGraph(CXmlNode &, CScene *) (1AA384) */
	MctlGraph(const XmlNode &node, Scene *scene) : MovGraph(node, scene) {}
	bool checkPoint(float x, float y) override;
	void attachObject(AniObject *obj) override;
	int detachObject(AniObject *obj) override;
	void detachAllObjects() override;
	using MovGraph::startMove;
	MessageQueue *startMove(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;
	MessageQueue *makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;
	void resetObjMove(AniObject *ani, int movementId, Vector2 center, int frame);

	int getObjIndex(int objectId);
	int getDirByStatics(int index, int staticsId, bool mirror = false);
	int getDirByMovement(int index, int movId, bool mirror = false);
	int getDirByTurn(int index, int movId, bool mirror = false);
	int getDirByPoint(int idx, AniObject *ani);

	int getDirBySize(MovGraphLink *lnk, int x, int y);
	int getLinkDir(MovGraphLinkList *linkList, int idx, Common::Rect *a3, Common::Point *a4);

	bool fillData(AniObject *obj, GmctlAni &item);
	void generateList(GmctlMqStruct &movinfo, MovGraphLinkList *linkList, LinkOrNode *lnkSrc, LinkOrNode *lnkDst);
	MessageQueue *makeWholeQueue(GmctlMqStruct &mctlMQ);

	MovGraphNode *getHitNode(int x, int y, int strictMatch);
	MovGraphLink *getHitLink(int x, int y, int idx, int fuzzyMatch);
	MovGraphLink *getNearestLink(int x, int y);
	double iterate(LinkOrNode *linkInfoSource, LinkOrNode *linkInfoDest, MovGraphLinkList *listObj);

	MessageQueue *makeLineQueue(GmctlMqStruct *movinfo);
	/** CMctlGraph::MakeLineQueue (1AB174), run by makeLineQueue from 201509 on */
	MessageQueue *makeLineQueueAndroid(GmctlMqStruct *info);
};

class MctlConnectionPoint : public CObject {
public:
	float _x;
	float _y;
	int _flags;
	int _static;
	int16 _mirror;
	Common::ScopedPtr<MessageQueue> _messageQueueObj;
	MotionController *_motionControllerObj = nullptr;

	MctlConnectionPoint();
};

} // End of namespace NGI

#endif /* NGI_MOTION_H */
