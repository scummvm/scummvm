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

#ifndef NGI_LOSTPILOTS_CLASSES_H
#define NGI_LOSTPILOTS_CLASSES_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/scummsys.h"
#include "common/array.h"
#include "common/rect.h"

#include "ngi/aw/lostpilots/physics.h"
#include "ngi/adv/popovich/sound.h"

#include "common/array.h"
#include "common/list.h"
#include "common/str.h"

#include "ngi/ngi32.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/aw/lostpilots/lostpilots.h"

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/messages.h"
#include "ngi/ngi32.h"

#include "ngi/aw/lostpilots/render.h"

// The classes of lostpilots.exe from its RTTI records and vtables, one block per class.
// Declared are the virtual slots that a class introduces or overrides (IDB name of the target).
// The argument count of a slot is the stack size of its targets, the types are mapped from the
// prototypes (int, double, void *).

namespace Video {
class AVIDecoder;
}

namespace NGI {

class Command;
class AniObject;
class Command;
struct DialogItem;
class DialogPart;
class GameVar;
class Scene;
class Texture;

namespace Lostpilots {

struct ClassInfo;
class CScene;
class CAwModalObject;
class CAwInvStock;
class CAwInvItem;
class CHero;
class CHeroBase;
class CMovingBlock;
class CDialogSequence;
class CCharacter;
class CDxMovement;
class CRepository;
class CRegion;
class CPhysicalObject;
class CScrollBinder;
class CVisibleObject;
class CBeamReflector;
class CMovementId;
class CReflectorState;
class CSignalBeam;
class CDoorLamp;
class CDialogSequence;
class CPathItem;

// ---- CSerializable ----
// base -, size 0x4, vtable 0x4f6f80, create 0x450930
class CSerializable {
public:
	CSerializable() {} // Serializable_ctor (450EC0)
	virtual ~CSerializable() {}
	// the MFC GetRuntimeClass: the class record of the object (registry.cpp)
	virtual const ClassInfo *getRuntimeClass() const;
	// Serializable_serialize (450ED0): the node remembers its object
	virtual int serialize(GameVar *node, int save, int flag);
};
// ---- end CSerializable ----

// ---- CInputController ----
// base CSerializable, size 0x18, vtable 0x4f7580, create 0x45c6b0
class CKeyToMessage;

class CInputController : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	// +4 CObArray of CKeyToMessage (data +8, count +12)
	Common::Array<CKeyToMessage *> _keys;
	// 200605 +24: the indexes of the keys that are held (CInputController_addPressed 465F40)
	Common::Array<int> _pressed;

	CInputController();
	CInputController(const CInputController &) = delete;
	CInputController &operator=(const CInputController &) = delete;
	~CInputController();

	virtual int serialize(GameVar *node, int save, int flag); // CInputController_vf5 (45C970)

	// CInputController_onKey (45C7E0): msg is WM_KEYDOWN (256) or WM_KEYUP (257), key the VK code
	void onKey(int msg, int key, int a4);
	// CInputController_clear (45CF50)
	void clear();
	// CInputController_copyFrom (45CFA0)
	void copyFrom(const CInputController &src);
	// CInputController_setUpperBound (45D1E0): keeps the bindings 0..index
	void setUpperBound(int index);
	// CInputController_registryIO (45CBF0): the values keyNNNN (message id) of Input Settings
	void loadSettings();
	void saveSettings() const;
	// CInputController_getKeyName (45D340)
	Common::String getKeyName(int index) const;
	// CInputController_findByMessage (45D4C0), CInputController_findByKey (45D4F0): -1 when none
	int findByMessage(int idMessage) const;
	int findByKey(int key) const;
	// CInputController_addPressed (465F40), removePressed (4660D0), isPressed (466120): 200605
	void addPressed(int index);
	void removePressed(int index);
	bool isPressed(int value, int byMessage) const;
};
// ---- end CInputController ----

// ---- CStaticGameObject ----
// base CSerializable, size 0x14, vtable 0x4f6f98, create 0x450ad0
class CStaticGameObject : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	int _unusedType;        // +4: 0, copied by the clones, read nowhere
	int _id;                // m_nId (+8)
	int _flags;             // m_nFlags (+12)
	Common::String _name;   // m_sName (+16)

	CStaticGameObject();                                // StaticGameObject_ctor (450EE0)
	CStaticGameObject(const CStaticGameObject &src);    // StaticGameObject_ctorCopy (450F60)

	// StaticGameObject_getId (451030)
	int getId() const {
		return _id;
	}
	// StaticGameObject_setFlags (451050)
	void setFlags(int flags) {
		_flags = flags;
	}
	void setName(const char *name);                     // StaticGameObject_setName (451130)

	virtual int serialize(GameVar *node, int save, int flag); // StaticGameObject_serialize (451060)
};
// ---- end CStaticGameObject ----

// ---- CFloatPoint ----
// base CSerializable, size 0x20, vtable 0x4f709c, create 0x452410
class CFloatPoint : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	double _x;  // +8
	double _y;  // +16
	double _z;  // +24

	CFloatPoint() : _x(0), _y(0), _z(0) {}                                  // FloatPoint_ctorDefault (4524A0)
	CFloatPoint(const CFloatPoint &src) : CSerializable(), _x(src._x), _y(src._y), _z(src._z) {} // 4524F0
	CFloatPoint(double x, double y) : _x(x), _y(y), _z(0) {}                // FloatPoint_ctor2 (452530)
	CFloatPoint(double x, double y, double z) : _x(x), _y(y), _z(z) {}      // FloatPoint_ctor3 (452570)
	explicit CFloatPoint(const WinPoint &p) : _x((double)p.x), _y((double)p.y), _z(0) {} // vladimir 45BC50

	CFloatPoint &operator=(const CFloatPoint &src);                         // FloatPoint_assign (452690)
	void fromIntPoint(const WinPoint &p);                                   // FloatPoint_fromIntPoint (4526E0)
	void setAll(double v);                                                  // FloatPoint_setAll (452710)
	CFloatPoint add(const CFloatPoint &p) const;                            // FloatPoint_add (452740)
	CFloatPoint sub(const CFloatPoint &p) const;                            // FloatPoint_sub (4527E0)
	CFloatPoint scale(double f) const;                                      // FloatPoint_scale (452880)
	void normalize();                                                       // FloatPoint_normalize (452920)
	void scaleSelf(double f);                                               // FloatPoint_scaleSelf (452980)
	WinPoint toIntPoint() const;                                            // FloatPoint_toIntPoint (4529B0)

	virtual int serialize(GameVar *node, int save, int flag); // FloatPoint_serialize (4525C0)
};
// ---- end CFloatPoint ----

// ---- CFloatRect ----
// base CSerializable, size 0x28, vtable 0x4f70b4, create 0x452a20
class CFloatRect : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	double _left;       // +8
	double _top;        // +16
	double _right;      // +24
	double _bottom;     // +32

	CFloatRect() : _left(0), _top(0), _right(0), _bottom(0) {}              // FloatRect_ctorDefault (452AA0)
	CFloatRect(double l, double t, double r, double b) : _left(l), _top(t), _right(r), _bottom(b) {} // 452AF0
	CFloatRect(const CFloatRect &src) : CSerializable(), _left(src._left), _top(src._top), _right(src._right), _bottom(src._bottom) {} // 452B40
	explicit CFloatRect(const WinRect &r);                                  // FloatRect_ctorFromRect (452B90)

	CFloatRect &operator=(const CFloatRect &src);                           // FloatRect_assign (452DA0)
	WinRect toRect() const;                                                 // FloatRect_toRect (452CD0)
	bool equalsRect(const WinRect &r) const;                                // vladimir CFloatRect_equalsRect (45C5D0)
	void offset(const CFloatPoint &p);                                      // FloatRect_offset (452E00)
	CFloatPoint center() const;                                             // FloatRect_center (452E30)

	virtual int serialize(GameVar *node, int save, int flag); // FloatRect_serialize (452BD0)
};
// ---- end CFloatRect ----

// ---- CRegion ----
// base CSerializable, size 0xF0, vtable 0x4f6ff4, create 0x4509b0
class CRegion : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	int _type;                  // m_nType (+4)
	CFloatRect _data;         // m_rcData, the local rectangle (+8)
	CFloatPoint _pos;         // m_ptPos, the origin (+48)
	CFloatPoint _points[5];     // the four corners and the first again (+80)

	CRegion();                                          // Region_ctor (4515B0)

	CFloatRect getWorldPointRect() const;               // Region_getWorldPointRect (451870)
	CFloatPoint getOrigin() const;                      // Region_getOrigin (451910)
	WinRect getBoundsRect() const;                      // Region_getBoundsRect (451930)
	WinPoint getTopLeft() const;                        // Region_getTopLeft (451A10)
	void setPos(int x, int y);                          // Region_setPos (451A80)
	void setOrigin(const CFloatPoint &origin);          // Region_setRect (451AA0)
	void updateBounds();                                // Region_updateBounds (451B10)
	bool hitTest(int x, int y) const;                   // Region_hitTest (451D00)
	int getZ() const;                                   // Region_getZ (451DE0)
	void setZ(int z);                                   // Region_setZ (451DF0)
	bool intersectsRect(const WinRect &rect) const;     // Region_intersectsRect (451E00)

	virtual int serialize(GameVar *node, int save, int flag); // Region_serialize (4516D0)
	virtual void unused(int a1); // nullsub_5 (4516C0)
};
// ---- end CRegion ----

// ---- CGameObject ----
// base CStaticGameObject, size 0x110, vtable 0x4f7010, create 0x450be0
class CGameObject : public CStaticGameObject {
	LP_RUNTIME_CLASS()
public:
	CRegion _region;        // m_Rgn (+24)
	int _unusedId;          // +264: -1, copied by the clones, read nowhere

	CGameObject();                                      // CGameObject_ctorDefault (451E30)
	CGameObject(const CGameObject &src);                // GameObject_ctorCopy (451EB0)

	void setBounds(int left, int top, int right, int bottom); // Region_setBounds (452090)
	void removeFromProject();                           // GameObject_removeFromProject (4545A0)

	virtual int serialize(GameVar *node, int save, int flag); // GameObject_serialize (451FD0)
	virtual int handleMessage(Command *cmd, int parId); // common_returnFalse (451FC0)
	virtual int onTick(int dt); // nullsub_5 (4516C0)
	virtual int update(int ms); // nullsub_5 (4516C0)
	virtual int debugDraw(void *screen, WinPoint *offset); // nullsub_12 (489DD0)
	// (x, y) of the position in the float origin of the region
	virtual int setPosition(int x, int y); // CGameObject_setPosition (401000)
	// the position as two ints in the out point (a1 is a WinPoint), returns it
	virtual void *getPosition(void *out); // CGameObject_getPosition (401020)
	virtual int hitTest(int x, int y); // GameObject_hitTest (4520D0)
	virtual int postLoad(); // common_returnTrue (4520C0)
	virtual CGameObject *clone(); // CGameObject_clone (401090)
	virtual int restartSound(); // nullsub_1 (401A30)
	// vladimir slot 29 (407810): true when removeFromProject may go on, CCharacter posts message 116
	virtual int onRemove();
};
// ---- end CGameObject ----

// ---- CCollision ----
// the record that the scene hands to onContact (44CBB0): a point, two vectors, the other object
struct CCollision {
	int _pointX;
	int _pointY;
	LPPoint _a;
	LPPoint _b;
	CGameObject *_other;
};
// ---- end CCollision ----

// ---- CAwModalObject ----
// base CGameObject, size 0x110, vtable 0x4f6d50, create 0x448460
class CAwModalObject : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	virtual int stepPhysics(int ms); // nullsub_24 (48A710)
	virtual void updateFrame(int ms); // nullsub_24 (48A710)
	virtual void *getScrollPos(void *out); // AwDialog_vfn18_initPoint (4484C0)
	virtual int draw(void *screen); // nullsub_24 (48A710)
};
// ---- end CAwModalObject ----

// ---- CMoviePlayer ----
// base CAwModalObject, size 0x160, vtable 0x4f9740, create 0x487d40
class CMoviePlayer : public CAwModalObject {
	LP_RUNTIME_CLASS()
public:
	int _playing;                 // +272: the movie runs
	int _opened;                  // +276: the movie was opened (or failed to)
	Video::AVIDecoder *_decoder;  // +280..: the DirectShow graph is the ScummVM decoder
	Graphics::ManagedSurface *_frame; // +320: the renderer filter, the last frame
	int _start;                   // +324: the file is opened by the next update
	Command *_onEnd;              // +340: posted when the movie has ended
	Common::String _fileName;     // +344

	CMoviePlayer();
	CMoviePlayer(const Common::String &fileName, int start);
	~CMoviePlayer();

	virtual int handleMessage(Command *cmd, int parId); // MoviePlayer_onMessage (488150)
	virtual int update(int ms); // MoviePlayer_update (4880A0)
	virtual int draw(void *screen); // MoviePlayer_draw (4883C0)
	virtual int load(); // MoviePlayer_vfn20 (488620)

	// MoviePlayer_reset (487FE0)
	void reset();
	// MoviePlayer_stop (488310), MoviePlayer_pollEvents (488350)
	void stop();
	void pollEvents();
	// MoviePlayer_openFile (488730): true when the movie plays (the original returns an HRESULT)
	bool openFile(const Common::String &fileName);
	// MoviePlayer_releaseGraph (4881C0)
	void releaseGraph();
};
// ---- end CMoviePlayer ----

// ---- CScene ----
// base CAwModalObject, size 0x3B0, vtable 0x4f6da4, create 0x4485d0
class CScene : public CAwModalObject {
	LP_RUNTIME_CLASS()
public:
	virtual int serialize(GameVar *node, int save, int flag); // Scene_serialize (448FC0)
	virtual int handleMessage(Command *cmd, int parId); // Scene_handleMessage (448EF0)
	virtual int onTick(int dt); // AwModalObject_updateChildren (448EB0)
	virtual int update(int ms); // Scene_update (448E00)
	virtual int debugDraw(void *screen, WinPoint *offset); // Scene_drawDebug (44A240)
	virtual int postLoad(); // Scene_leave (44E3F0)
	virtual int restartSound(); // AwModalObject_leaveChildren (44F980)
	virtual int stepPhysics(int ms); // Scene_sortAndCollide (44CBB0): the physics step in pieces of at most 10 ms
	virtual void updateFrame(int ms); // Scene_update2 (44C150): the camera and the scroll world
	virtual void *getScrollPos(void *out); // Scene_getScrollPos (4489C0)
	virtual int draw(void *screen); // CScene_draw (44A1B0)
	virtual int load(); // Scene_load (44E350)
	virtual int unload(); // Scene_unload (44E3C0)
	virtual void setScroll(int x, int y); // CScene_vf23 (vladimir 453C10): the scroll rectangle to (x, y)

	// the cell of the object grid (+648): one array of objects
	struct Cell {
		Common::Array<CGameObject *> _objects;
	};

	// a sound queue of the scene (CPtrListHolder, 0x30 bytes): the buffers that play at (x, y)
	struct Queue {
		int _x;
		int _y;
		int _id;
		int _keep;
		Common::List<Popovich::SoundSlot *> _slots;
	};

	// one entry of the sound timer of the scene (20 bytes) and one list of them (16 bytes)
	struct BehaviorItem {
		int _idSound;
		int _delay;
		int _percent;
		int _flags;
	};

	struct Behavior {
		int _id;
		Common::Array<BehaviorItem> _items;
		int _flags;
	};

	CScene(); // Scene_ctor (448650)
	~CScene(); // CScene_dtor (448A00)

	int clear(); // Scene_clear (44B080): the two ODE worlds are made again and every body attached
	void updateObjects(int ms); // Scene_updateObjects (44C8F0): the world of the scroll binders
	bool isHeroAtRest(); // Scene_isHeroAtRest (44FD00)
	void heroInView(); // Scene_heroInView (44FDA0)
	void resetHud(); // Scene_resetHud (44FC90)
	void resetHud2(); // Scene_resetHud2 (44FCC0)
	CGameObject *findObjectInCell(int x, int y, const char *className, CGameObject *exclude, int mask); // Scene_findObjectInCell (44B820)
	CPhysicalObject *resolveContact(CPhysicalObject *a, CPhysicalObject *b); // Scene_resolveContact (44E770)

	int saveXmlNode(); // Scene_saveXmlNode (449880): the tree of the scene in memory, the checkpoint
	int loadScene(); // Scene_load (449B30): the reload of the scene from its tree
	void sortChildren(); // Scene_sortChildren (44A630)
	void buildGrid(); // Scene_buildGrid (44A8C0)
	void rebuildGrid(); // Scene_rebuildGrid (44AAF0)
	bool insertInGrid(CGameObject *obj); // Scene_insertInGrid (44AB70)
	void sortGridCells(); // Scene_sortGridCells (44AE90)
	void sortByDepth(); // Scene_sortByDepth (44B270)
	void updateStaticList(); // Scene_updateStaticList (44B2F0)
	void addChild(CGameObject *child); // Scene_addChild (44B4C0)
	void removeChild(CGameObject *child); // Scene_removeChild (44DF30)
	void removeChildrenByFlags(int mask); // Scene_removeChildrenByFlags (44E0B0)
	CGameObject *getChildById(int id) const; // Scene_getChildById (44D570)
	CGameObject *getChild(int index) const; // Scene_getChild (44B250): null out of range
	CGameObject *getVisibleById(int id) const; // Scene_getVisibleById (44D5C0)
	CGameObject *getCurrentHero() const; // Scene_getCurrentHero (44E1A0)
	CGameObject *bringToFront(CGameObject *current); // Scene_bringToFront (44E1B0): the next CHero
	void setCursor(CGameObject *hero, int flag); // Scene_setCursor (44E130)
	void setCursorId(CGameObject *obj); // Scene_setCursorId (44D560)
	void setDebug(int value); // Scene_setDebug (44FE60)
	void toggleDebug(); // Scene_toggleDebug (44FDF0)
	CGameObject *findObjectAtPoint(int x, int y, const char *className, CGameObject *except); // Scene_findObjectAtPoint (44B720)
	CGameObject *findObjectAtPoint2(int x, int y, const char *className, CGameObject *except); // Scene_findObjectAtPoint2 (44B7A0)
	CGameObject *findObjectInRowOfCells(const WinRect &rect, const char *className, CGameObject *exclude, int mask); // Scene_findObjectInRowOfCells (44B8C0)
	int findObjectsInRect(const WinRect &rect, Common::Array<CGameObject *> *objects, const char *className, CGameObject *exclude); // Scene_findObjectsInRect (44BA10)
	int findObjectInRect(const WinRect &rect, Common::Array<CGameObject *> *objects, const char *className, CGameObject *exclude); // Scene_findObjectInRect (44BCB0)
	int countActiveObjects(); // Scene_countActiveObjects (44E300)
	CGameObject *findActiveObjectById(int id); // Scene_findActiveObjectById (44E2B0)
	void resetControlled(); // Scene_resetControlled (44FF20)
	int anyControlledAvailable(); // Scene_anyControlledAvailable (44FED0)
	int regionOfObjects(const int *pos, int heroX, int mask); // Scene_regionOfObjects (44BDE0)
	int findPathBlocker(int x, int y, int heroId, int itemId); // Scene_findPathBlocker (44D610)
	CGameObject *collectObjectsInRect(const WinRect &rect, CGameObject *source, const char *className, int damage, int a7, int mask, int flag); // Scene_collectObjectsInRect (44D8F0)
	CGameObject *findPhysObjectInRect(const WinRect &rect, CGameObject *source, int damage, int a7, int mask); // Scene_findPhysObjectInRect (44D8A0)
	bool intersectsRect(const WinRect &rect) const; // Scene_intersectsRect (44E460)

	// the sound queues (44F220 .. 44F930)
	int createQueue(); // Scene_createQueue (44F540)
	void deleteQueue(int id); // Scene_deleteQueue (44F760)
	Queue *findQueueById(int id); // Scene_findQueueById (44F470)
	void queueAddCommand(int id, Popovich::SoundSlot *slot); // Scene_queueAddCommand (44F4B0)
	void setQueueParams(int id, int x, int y); // Scene_setQueueParams (44F740)
	void clampToViewport(int x, int y, int *volume, int *pan); // Scene_clampToViewport (44F820)
	void runQueueCommands(int id); // Scene_runQueueCommands (44F930)
	int processQueue(Queue *queue); // Scene_processQueue (44F2C0)
	void processQueues(); // Scene_processQueues (44F220)
	void freeEvents(); // Scene_freeEvents (44F9B0)
	void resetBlinkTimer(); // Scene_resetBlinkTimer (44FA80)
	unsigned int pickNextFrame(); // Scene_pickNextFrame (44FAE0)
	void tickFrames(int ms); // Scene_tickFrames (44FB30)
	void updateBehaviors(const Behavior &behavior); // Scene_updateBehaviors (44FB80)

	PhysWorld *_world;			// +272
	PhysJointGroup *_contactGroup;		// +276
	PhysContactBuf _contacts;		// +280
	PhysWorld *_scrollWorld;		// +440
	WinRect _scroll;			// +444
	LPPoint _prevScrollPos;			// +464
	LPPoint _scrollPos;			// +496
	int _sceneWidth;			// +528
	int _sceneHeight;			// +532
	Common::Array<CPhysicalObject *> _physObjects;	// +536
	Common::Array<CVisibleObject *> _visible;	// +556
	Common::Array<void *> _floaters;		// +924
	Common::Array<CScrollBinder *> _scrollBinders;	// +576
	Common::Array<CGameObject *> _children;	// +596
	int _cellWidth;				// +636
	int _cellHeight;			// +640
	Common::Array<Cell *> _grid;		// +644
	int _gridColumns;			// +668
	int _idRepo = 0;			// +680: Scene_getId (44B260)
	GameVar *_xml;				// +684: the tree of the scene (Scene_saveXmlNode), null
	int _heroId;				// +688
	int _gridRows;				// +672
	int _gridCells;				// +676: the cells less one
	CPhysicalObject *_cursorObject;		// +664
	int _limitX;				// +692
	int _limitY;				// +696
	LPPoint _camVel;			// +704
	double _camAccX;			// +744
	double _camAccY;			// +752
	int _forceX;				// +768
	int _forceY;				// +772
	CPhysicalObject *_hero;			// +776
	int _frames;				// +788
	int _fps;				// +792
	int _contactCount;			// +796
	int _contactAvg;			// +800
	int _statA;				// +804
	int _statB;				// +808
	unsigned int _statMs;			// +812
	unsigned int _statMs2;			// +816
	int _hudX;				// +900
	int _hudY;				// +904
	int _hudTimer;				// +908
	int _hudFlags;				// +912
	int _updateFrames;			// +784
	int _updateMs;				// +820
	double _updateFps;			// +824
	int _queueSounds;			// +832
	Common::Array<Queue *> _queues;		// +616
	Common::Array<Behavior> _behaviors;	// +840
	int _blinkA;				// +860
	int _blinkB;				// +864
	int _blinkC;				// +868
	int _blinkCounter;			// +872
	unsigned int _blinkLimit;		// +876
	int _blinkD;				// +880
	int _blinkE;				// +884
	int _blinkInit;				// +896
	int _debugFlag;				// +916
	Common::String _introAvi;		// +920
};
// ---- end CScene ----

// ---- CAwDialog ----
// base CScene, size 0x3E0, vtable 0x4f6738, create 0x4447a0
class CAwDlgItem;

class CAwDialog : public CScene {
	LP_RUNTIME_CLASS()
public:
	// +944 CObArray of the items (data +948, count +952)
	Common::Array<CAwDlgItem *> _items;
	int _result;           // +964: -1 while the dialog runs
	int _deleteOnClose;    // +968: Project_removeModal flag
	CAwDialog *_parent;    // +972
	int _opened;           // +976
	int _mouseControlled;  // +980: m_bMouseControlled
	int _selected;         // +984: the selected item, -1 when none

	CAwDialog();

	virtual int serialize(GameVar *node, int save, int flag); // AwDialog_serialize (444FD0)
	virtual int handleMessage(Command *cmd, int parId); // AwDialog_handleMessage (444AA0)
	virtual int update(int ms); // AwDialog_updateHover (444940)
	virtual int debugDraw(void *screen, WinPoint *offset); // nullsub_12 (489DD0)
	virtual int stepPhysics(int ms); // nullsub_24 (48A710)
	virtual void updateFrame(int ms); // AwDialog_tickItems (444A60)
	virtual void *getScrollPos(void *out); // AwDialog_vfn18_initPoint (4484C0)
	virtual int draw(void *screen); // AwDialog_draw (444900)
	virtual int open(int deleteOnClose, CAwDialog *parent); // AwDialog_open (444D40)
	virtual int onResult(); // common_returnTrue (4520C0)
	virtual int linkItems(); // AwDialog_linkItems (444E10)

	// AwDialog_onKey (444BE0), AwDialog_selectItem (444C60)
	int onKey(int key);
	void selectItem(int step);
	// AwDialog_close (444D00), AwDialog_closeChain (444D20)
	void close(int deleteOnClose);
	void closeChain();
	// AwDialog_setSliderTarget (445A40): the sound of every button
	void setButtonSounds(int idSnd);
};
// ---- end CAwDialog ----

// ---- CDlgLoadMenu ----
// base CAwDialog, size 0x3E0, vtable 0x4f4500, create 0x4010f0
class CDlgLoadMenu : public CAwDialog {
	LP_RUNTIME_CLASS()
public:

	virtual int draw(void *screen); // CDlgLoadMenu_vf19 (401410)
	virtual int linkItems(); // CDlgLoadMenu_refreshSlots (4011E0)
};
// ---- end CDlgLoadMenu ----

// ---- CDefineKeysDialog ----
// base CAwDialog, size 0x400, vtable 0x4f4564, create 0x401420
class CNewKeyDialog;

class CDefineKeysDialog : public CAwDialog {
	LP_RUNTIME_CLASS()
public:
	CInputController _keys;        // +992
	CNewKeyDialog *_newKeyDialog;  // +1016
	int _curKey;                   // +1020
	int _idSndWarn;                // 200605 +1044: m_nIdSndWarn, played for a key that is in use

	CDefineKeysDialog();

	virtual int serialize(GameVar *node, int save, int flag); // CDefineKeysDialog_vf5 (4015B0), 200605
	virtual int handleMessage(Command *cmd, int parId); // CDefineKeysDialog_vf6 (4017C0)
	virtual int update(int ms); // CDefineKeysDialog_vf8 (4015F0)
	virtual int open(int deleteOnClose, CAwDialog *parent); // CDefineKeysDialog_vf22 (4015B0)
	virtual int onResult(); // CDefineKeysDialog_vf23 (401B00)

	// CDefineKeysDialog_createButtons (4018E0), CDefineKeysDialog_refreshLabels (401A70)
	void createButtons();
	void refreshLabels();
	// CDefineKeysDialog_resetKeys (401B60), CDefineKeysDialog_loadKeys (401C40)
	void resetKeys();
	void loadKeys();
};
// ---- end CDefineKeysDialog ----

// ---- CAwMultiLineMessage ----
// base CAwDialog, size 0x408, vtable 0x4f6ae0, create 0x446e40
class CAwMultiLineMessage : public CAwDialog {
	LP_RUNTIME_CLASS()
public:
	Common::Array<Common::String> _lines; // +992 CStringArray (data +996, count +1000)
	int _width;                           // +1012
	int _height;                          // +1016
	int _x;                               // +1020
	int _y;                               // +1024
	const FontInfo *_font;                // +1028

	CAwMultiLineMessage();

	virtual int draw(void *screen); // AwMultiLineMessage_draw (4470A0)
	virtual int open(int deleteOnClose, CAwDialog *parent); // AwMultiLineMessage_open (447000)
};
// ---- end CAwMultiLineMessage ----

// ---- CNewKeyDialog ----
// base CAwMultiLineMessage, size 0x408, vtable 0x4f4628, create 0x401c70
class CNewKeyDialog : public CAwMultiLineMessage {
	LP_RUNTIME_CLASS()
public:
	CNewKeyDialog();

	virtual int handleMessage(Command *cmd, int parId); // CNewKeyDialog_vf6 (401EC0)
	virtual int update(int ms); // CNewKeyDialog_vf8 (401F40)
	virtual int draw(void *screen); // CNewKeyDialog_vf19 (401EB0)
	virtual int open(int deleteOnClose, CAwDialog *parent); // CNewKeyDialog_vf22 (401DF0)
	virtual int onResult(); // CNewKeyDialog_vf23 (401F20)
};
// ---- end CNewKeyDialog ----

// ---- CVisibleObject ----
// base CGameObject, size 0x118, vtable 0x4f7050, create 0x450c60
class CVisibleObject : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	int _idVis;             // m_nIdVis (+272)
	int _visibleFlag;       // +276: 1, the picture draws only with it (m_bVisible)

	CVisibleObject();                                   // VisibleObject_ctorDefault (4520F0)
	CVisibleObject(const CVisibleObject &src);          // VisibleObject_ctorCopy (452140)

	// VisibleObject_setIdVis (452370)
	void setIdVis(int id) {
		_idVis = id;
	}
	// VisibleObject_getIdVis (452380)
	int getIdVis() const {
		return _idVis;
	}
	void getRect(WinRect *rect) const;                  // CVisibleObject_getRect (402060)

	virtual int serialize(GameVar *node, int save, int flag); // VisibleObject_serialize (452300)
	virtual int debugDraw(void *screen, WinPoint *offset); // VisibleObject_drawDebugRect (4521C0)
	virtual int load(); // common_returnTrue (4520C0)
	virtual int unload(); // nullsub_2 (403E10)
	virtual int draw(void *screen, const WinPoint *offset); // nullsub_12 (489DD0)
};
// ---- end CVisibleObject ----

// ---- CAwPicture ----
// base CVisibleObject, size 0x150, vtable 0x4f75ac, create 0x45d570
class CAwPicture : public CVisibleObject {
	LP_RUNTIME_CLASS()
public:
	// Members
	CAwPicture();
	CAwPicture(const CAwPicture &src);
	~CAwPicture();
	Texture *_texture = nullptr; // +280 the NGI picture of the software path
	int _useDirectX = 0;
	int _copy288[4] = { 0, 0, 0, 0 };
	int _n304 = 0;
	Common::String _file;
	Common::Array<DxTile> _tiles; // +316
	// CAwPicture_loadTiles (45DA80), CAwPicture_setFile (45E040), CAwPicture_drawTile (45E070)
	bool loadTiles();
	bool setFile(const Common::String &file);
	void drawTile(int index, float x, float y);
	virtual int serialize(GameVar *node, int save, int flag); // CAwPicture_vf5 (45D9E0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CAwPicture_vf9 (45E260)
	virtual int load(); // CAwPicture_vf16 (45D840)
	virtual int unload(); // CAwPicture_vf17 (45E510)
	virtual int draw(void *screen, const WinPoint *offset); // CAwPicture_vf18 (45D8C0)
};
// ---- end CAwPicture ----

// ---- CAwDlgItem ----
// base CAwPicture, size 0x158, vtable 0x4f682c, create 0x445a90
class CAwDlgItem : public CAwPicture {
	LP_RUNTIME_CLASS()
public:
	CAwDialog *_dialog;    // +336
	uint32 _itemFlags;     // +340: m_dwItemFlags, 1 hot, 2 closes the dialog, 4 closes the chain, 6 both
	int _idSndHot;         // 200605 +344: m_nIdSndHot, the sound of the item that gets hot

	CAwDlgItem();

	virtual int serialize(GameVar *node, int save, int flag); // AwDlgItem_serialize (445B70)
	virtual int onLButtonDown(); // nullsub_1 (401A30)
	virtual int onLButtonUp(); // nullsub_1 (401A30)
	virtual void onRButtonDown(); // nullsub_1 (401A30)
	virtual void tick(int ms); // nullsub_24 (48A710)
	virtual int isSelectable(); // CLoc1Guard_vf31 (405670)

};
// ---- end CAwDlgItem ----

// ---- CAwDlgButton ----
// base CAwDlgItem, size 0x1A8, vtable 0x4f688c, create 0x445be0
class CAwDlgButton : public CAwDlgItem {
	LP_RUNTIME_CLASS()
public:
	Command _event;        // +344: m_Event, posted by a click
	int _idSnd;            // +416: m_nIdSnd

	CAwDlgButton();

	virtual int serialize(GameVar *node, int save, int flag); // AwDlgButton_serialize (445E50)
	virtual int hitTest(int x, int y); // AwDlgButton_hitTest2 (445F30)
	virtual int postLoad(); // AwDlgButton_updateRect (445F90)
	virtual int draw(void *screen, const WinPoint *offset); // AwDlgButton_hitTest (445D60), the name is wrong: it is the draw
	virtual int onLButtonDown(); // AwDlgButton_onClick (445DD0)

	// AwDlgButton_getRectPtr (445E40): the event
	Command *getRectPtr() { return &_event; }
	// AwDlgButton_setImagePos (445FD0)
	void setImagePos(const Common::Point &pos);
};
// ---- end CAwDlgButton ----

// ---- CKeyButton ----
// base CAwDlgButton, size 0x1A8, vtable 0x4f45c8, create 0x401f70
class CKeyButton : public CAwDlgButton {
	LP_RUNTIME_CLASS()
public:
	virtual int draw(void *screen, const WinPoint *offset); // CKeyButton_vf43 (402000)
};
// ---- end CKeyButton ----

// ---- CAnimatedObject ----
// base CVisibleObject, size 0x148, vtable 0x4f77e8, create 0x461430
class CAnimatedObject : public CVisibleObject {
	LP_RUNTIME_CLASS()
public:
	CAnimatedObject();
	CAnimatedObject(const CAnimatedObject &src);
	~CAnimatedObject();
	// Members
	int _idBaseStatics = 0; // +280
	int _offX = 0; // +284
	int _offY = 0;
	int _idCycledMove = 0; // +292
	int _curFrame = -1; // +296
	int _curMoveId = 0;
	int _curStaticsId = 0;
	int _cycled = 0;
	int _queueId = 0; // +312
	int _idCycledSnd = 0;
	AniObject *_ani = nullptr; // +320
	int _disableDirec = 0; // +324 (200605): m_bDisableDirectX, the movements of the repository are not wrapped
	// CAnimatedObject_syncOffset (4616F0) ... runQueue (4620C0)
	void syncOffset(int x, int y);
	// 200605: getCurPhaseIndex (476620), setAniPos (4767A0), syncOffset (476650), release (476BB0)
	int getCurPhaseIndex() const;
	void setAniPos(int x, int y);
	void syncPhaseOffset();
	void releaseFromRepo();
	bool hasMovement() const;
	bool setFrame(int frame);
	int startMovement(int movementId);
	int getMovementFrameCount(int movementId);
	void resetToStatics();
	void setStatics(int staticsId);
	void setStaticsOfMovement(int movementId);
	void playMovementSound();
	bool startSound(int soundId, int flag);
	bool runQueue();
	virtual int serialize(GameVar *node, int save, int flag); // CAnimatedObject_vf5 (461970)
	virtual int update(int ms); // CAnimatedObject_vf8 (461880)
	virtual int debugDraw(void *screen, WinPoint *offset); // CAwDynamicDxPicture_vf9 (45EA20)
	virtual int postLoad(); // CAnimatedObject_vf13 (461BB0)
	virtual int load(); // CAnimatedObject_vf16 (461AF0)
	virtual int unload(); // 476B80 (200605)
	virtual int draw(void *screen, const WinPoint *offset); // CAnimatedObject_vf18 (461670)
	virtual int playMovement(int movementId, int cycled); // CAnimatedObject_vf19 (461CC0)
	virtual int createAni(CRepository *repo); // CAnimatedObject_vf20 (461B60)
};
// ---- end CAnimatedObject ----

// ---- CPhysObjState ----
// base CSerializable, size 0x78, vtable 0x4f70cc, create 0x452ec0
class CPhysObjState : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	CPhysObjState();

	virtual int serialize(GameVar *node, int save, int flag); // PhysObjState_serialize (453130)

	void assign(const CPhysObjState &src); // PhysObjState_assign (453310): the speed owner is not copied

	LPPoint _pos;		// +8
	LPPoint _vel;		// +40
	LPPoint _force;		// +72
	float _speedX;		// +104
	int _speedDir;		// +108
	int _speedOwner;	// +112
};
// ---- end CPhysObjState ----
// ---- CPhysicalObject ----
// base CAnimatedObject, size 0x1D8, vtable 0x4f70e4, create 0x4533a0
class CPhysicalObject : public CAnimatedObject {
	LP_RUNTIME_CLASS()
public:
	CPhysicalObject();
	CPhysicalObject(const CPhysicalObject &src); // PhysicalObject_ctorCopy (4534C0)

	virtual int serialize(GameVar *node, int save, int flag); // PhysicalObject_serialize (453640)
	virtual int update(int ms); // PhysicalObject_updateFromBody (4539A0)
	virtual int debugDraw(void *screen, WinPoint *offset); // PhysicalObject_draw2 (454340)
	virtual int setPosition(int x, int y); // PhysicalObject_setPos (453E20)
	virtual void *getPosition(void *out); // PhysicalObject_getPosInt (453EC0)
	virtual int postLoad(); // PhysicalObject_applyState (4541F0)
	virtual int draw(void *screen, const WinPoint *offset); // PhysicalObject_draw (453950)
	virtual int activate(int invId); // MotionController_defReturn0_b (4545F0)
	virtual int attachBody(PhysWorld *world); // PhysicalObject_attachBody (453F30)
	virtual int afterMove(int ms); // PhysicalObject_updateBounds (453A20)
	virtual int onContact(CCollision *info); // nullsub_5 (4516C0)
	virtual void setPositionExact(const LPPoint &pos); // PhysicalObject_setPosVel (453D00)
	virtual int takeDamage(int damage, int type); // common_returnFalse (451FC0)
	virtual void moveBodyTo(int x, int y); // PhysicalObject_setPos3 (454630)
	virtual void *getGridRect(void *out); // PhysicalObject_getRect (453EF0)

	LPPoint getPos() const; // PhysicalObject_getVel (453CD0): the position of the state
	void setVelState(const LPPoint &v); // PhysicalObject_setPrevPos (453DC0): the velocity of the state
	void setForce(const LPPoint &f); // PhysicalObject_setVel (454260): the force of the state
	LPPoint getForce() const; // PhysicalObject_getVelCopy (454290)
	LPPoint getVelocity() const; // vladimir PhysicalObject_getVelocity (45D460): the velocity of the state
	void dampHorizontalSpeed(float limit, float factor); // vladimir CPhysicalObject_dampHorizontalSpeed (45DAD0)
	void stop(); // PhysicalObject_stop (4542C0)
	int setSpeedX(float speed, int dir, int owner); // PhysicalObject_setSpeedX (454790)
	void releaseBody(); // PhysicalObject_releaseBody (454A40)
	void setGravityMode(int mode); // PhysicalObject_setBodyEnabled (454AE0): dBodySetGravityMode

	CPhysObjState _curState;	// +328
	int _categoryBits;		// +448
	int _collideBits;		// +452
	PhysJoint *_plane;		// +456
	PhysBody *_body;		// +460
	PhysGeom *_geom;		// +464
	int _gravityOff;		// +468
};
// ---- end CPhysicalObject ----

// ---- CLine ----
// base CPhysicalObject, size 0x1E0, vtable 0x4f7228, create 0x454c80
class CLine : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	CLine();
	CLine(const CLine &src); // Line_ctorCopy (454D40)

	virtual int serialize(GameVar *node, int save, int flag); // Line_serialize (454D80)
	virtual int update(int ms); // Line_vfn8 (455100)
	virtual CGameObject *clone(); // CLine_clone (402430)
	virtual int draw(void *screen, const WinPoint *offset); // CBullet_vf18 (4704E0)
	virtual int attachBody(PhysWorld *world); // Line_attachBody (454E00)
	virtual int afterMove(int ms); // Line_updateBounds (455110)
	virtual void moveBodyTo(int x, int y); // Line_setPos3 (455270)

	int _contactDepth;		// +472
};
// ---- end CLine ----

// ---- CSlugaLine ----
// base CLine, size 0x200, vtable 0x4f468c, create 0x402310
class CSlugaLine : public CLine {
	LP_RUNTIME_CLASS()
public:
	int _active = 0;		// +480
	int _count = 0;			// +484: the heroes on the line
	CHero *_hero = nullptr;		// +488
	WinRect _anchor;		// +492: the query box above the line

	CSlugaLine();
	~CSlugaLine(); // CSlugaLine_dtorBody (4024F0)
	void updateAnchor();		// CSlugaLine_updateAnchor (402690)
	void applyHeroScale();		// CSlugaLine_applyHeroScale (402700)

	virtual int serialize(GameVar *node, int save, int flag); // CSlugaLine_vf5 (402550)
	virtual int postLoad(); // CSlugaLine_vf13 (402570)
	virtual int afterMove(int ms); // CSlugaLine_vf23 (402590)
	virtual int onContact(CCollision *info); // CSlugaLine_vf24 (4027A0)
};
// ---- end CSlugaLine ----

// ---- CBullet ----
// base CPhysicalObject, size 0x200, vtable 0x4f7e9c, create 0x46fff0
class CBullet : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _bulletSpeedX = 0;	// +472: m_ptSpeed
	int _bulletSpeedY = 0;	// +476
	int _startX = 0;	// +480: the position at the start (CBullet_vf5 load with flag)
	int _startY = 0;	// +484
	int _state = 0;		// +488: 0 flying, 1 exploding
	int _idMoveFly = 0;	// +492: m_nIdMoveFly
	int _idMoveExplode = 0;	// +496: m_nIdMoveExplode
	int _attackHitpoints = 0; // +500: m_nAttackHitpoints
	int _idExplodeSnd = 0;	// +504: m_nIdExplodeSnd
	// 200605 (vladimir 536 bytes): the movements by key and the start offset
	Common::Array<CSerializable *> _moveIds;	// +476: CMovementId (key +4, id +8), owned
	int _startOfsX = 0;	// +508: m_ptStartOfs
	int _startOfsY = 0;	// +512

	CBullet();
	CBullet(const CBullet &src);	// CBullet_copyCtor (47F510)
	~CBullet();
	virtual int explode(CGameObject *other); // CBullet_explode (470790, 480250 slot 31 from 200605)
	int sendHit(CGameObject *other);	// CBullet_sendHit (480310)
	void setSpeed(int x, int y);	// CBullet_setSpeed (47F6A0)
	int getState() const;		// CBullet_getState (480240)
	int findMoveId(int key) const;	// CBullet_findMoveId (4802D0)
	int dropJointsTo(PhysBody *other);	// MassiveBullet_dropJointsTo (483570, 45E150)

	virtual int serialize(GameVar *node, int save, int flag); // CBullet_vf5 (470300)
	virtual int handleMessage(Command *cmd, int parId); // CBullet_vf7 (480420), 200605
	virtual int update(int ms); // CBullet_vf8 (470560)
	virtual int debugDraw(void *screen, WinPoint *offset); // CBullet_vf9 (470500)
	virtual int draw(void *screen, const WinPoint *offset); // CBullet_vf18 (4704E0)
	virtual int attachBody(PhysWorld *world); // CBullet_vf22 (470520)
	virtual int afterMove(int ms); // CBullet_vf23 (4705D0)
	virtual int onContact(CCollision *info); // CBullet_vf24 (4706D0)
	virtual int assign(void *src); // CBullet_vf29 (470190)
	virtual int isOutOfRange(); // CBullet_vf30 (470700)
};
// ---- end CBullet ----

// ---- CShefBullet ----
// base CBullet, size 0x200, vtable 0x4f4700, create 0x4027e0
class CShefBullet : public CBullet {
	LP_RUNTIME_CLASS()
public:
	virtual int isOutOfRange(); // CShefBullet_vf30 (4028E0)
};
// ---- end CShefBullet ----

// ---- CCharacter ----
// base CPhysicalObject, size 0x270, vtable 0x4f7958, create 0x4635a0
class CCharacter : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	// a behaviour entry (20 bytes, +0 id, +8 delay, +12 percent, +16 flags) and a group (16 bytes)
	struct BehaviorEntry {
		int _id;
		int _unused;
		uint32 _delay;
		uint32 _percent;
		int _flags;
	};
	struct BehaviorGroup {
		int _id;
		int _flags;
		Common::Array<BehaviorEntry> _entries;
	};

	int _curHitpoints = 0;		// +472: m_nCurHitpoints
	int _goForce = 0;		// +476: m_nGoForce
	int _jumpForce = 0;		// +480
	int _jumpVel = 0;		// +484
	int _ladderForce = 0;		// +488
	int _maxHitpoints = 0;		// +492
	int _attackHitpoints = 0;	// +496
	int _attackLimits = 0;		// +500
	int _checkOffsetX = 0;		// +504: m_ptCheckOffset
	int _checkOffsetY = 0;		// +508
	Common::Array<CMovementId *> _moveIds; // +512: m_aMoveIds
	Common::Array<BehaviorGroup> _behavior; // +532: m_aBehavior
	int _curGroup = 0;		// +560: the statics id of the behaviour
	int _behaviorCount = 0;		// +564
	uint32 _minTrigger = 0;		// +568
	int _behaviorFlags = 0;		// +572
	int _curGroupIndex = -1;	// +576
	Common::Array<CRegion *> _geoms; // +596: m_aGeoms
	DialogPart *_dialog = nullptr;	// +612
	DialogItem *_dialogItem = nullptr;	// +616: a copy, deleted by clearDialog
	AniObject *_aniCache = nullptr;	// +556 (200605): the AniObject of the object, 46C650 sets it

	CCharacter();
	CCharacter(const CCharacter &src);	// CCharacter_copyCtor (463710)
	~CCharacter();
	void resetBehavior();			// CCharacter_resetBehavior (465260)
	uint32 getMinBehaviorValue() const;	// CCharacter_getMinBehaviorValue (4654D0)
	void clearDialog();			// CCharacter_clearDialog (465890)
	bool dialogFlag0Clear() const;		// CCharacter_dialogFlag0Clear (465880)
	void updateBehavior(int ms);		// CCharacter_updateBehavior (4652D0)
	bool isTalking();			// CCharacter_isTalking (465820)
	void endDialogLine(int stopSound);	// CCharacter_endDialogLine (4657D0)
	bool stopTalking();			// CCharacter_stopTalking (465800)
	void startDialog();			// CCharacter_startDialog (465780)
	void setDialog(DialogPart *dialogPart);	// CCharacter_setDialog (465760)
	void setDialogById(int id);		// CCharacter_setDialogById (465730)
	void updateGeoms();			// CCharacter_updateGeoms (464C70)
	void pickBehavior(const BehaviorGroup &group);	// CCharacter_pickBehavior (4653F0)
	bool isInActiveArea();			// CCharacter_isInActiveArea (4655F0)

	virtual int serialize(GameVar *node, int save, int flag); // CCharacter_vf5 (463AB0)
	virtual int update(int ms); // CCharacter_vf8 (464520)
	virtual int debugDraw(void *screen, WinPoint *offset); // CCharacter_vf9 (464560)
	virtual int postLoad(); // CCharacter_vf13 (464FD0)
	virtual int draw(void *screen, const WinPoint *offset); // CBullet_vf18 (4704E0)
	virtual int attachBody(PhysWorld *world); // CCharacter_vf22 (464830)
	virtual int getMoveId(int role, int reverse); // CCharacter_vf29 (4647A0)
	virtual int startTalkMovement(); // nullsub_2 (403E10)
	// 200605: CCharacter_vf18 (46CD20) and CCharacter_vf29 (46BEF0)
	virtual int unload();
	virtual int onRemove();
};
// ---- end CCharacter ----

// ---- CHeroBase ----
// the part of a hero that the shared code uses: the flags and the hooks of the scene and project
class CHeroBase : public CCharacter {
public:
	int _heroFlags = 6;		// the state flags

	virtual int resetState();		// CHero_vf32 (469120): the reset of the hero
	virtual int goIdle();		// CHero_vf33 (4685F0): back to the idle state
	virtual int onControlLost();		// CHero_vf37 (4693D0): the scene takes the cursor away (vladimir: nullsub_8, slot 36)
	virtual int copyState(CHeroBase *src);	// CHero_vf38 (465BA0): the state is copied from another hero
	virtual int setInvincible(int on);	// vladimir slot 37 (CHeroKnyazVladimir_vf37, 405E20)
	virtual int pickUp(CAwInvItem *item);	// vladimir slot 35 (CHeroKnyazVladimir_vf35, 4041E0)
};
// ---- end CHeroBase ----

// ---- CHero ----
// base CHeroBase, size 0x400, vtable 0x4f79d4, create 0x4658d0
class CHero : public CHeroBase {
	LP_RUNTIME_CLASS()
public:
	CAwInvItem *_inv[4];		// +628: the inventory slots
	int _curSlot = 0;		// +644
	CAnimatedObject _hud;		// +648: the HUD object
	int _jumpPushMs = 0;		// +980: the ms of the upward push of the jump (to 200)
	int _idIconLive = 0;		// +984: m_nIdIconLive
	int _idIconDead = 0;		// +988: m_nIdIconDead
	Texture *_iconLive = nullptr;	// +992
	Texture *_iconDead = nullptr;	// +996
	int _idleOffX = 0;		// +1000: the offset of the idle sprite (m_nOffX off the ladder)
	int _idleOffY = 0;		// +1004: m_nOffY off the ladder
	int _ladderGripHeight = 0;		// +1008: the height of the ladder grip above the feet
	int _idEndJumpSnd = 0;		// +1012: m_nIdEndJumpSnd
	int _idEndFastJumpSnd = 0;	// +1016: m_nIdEndFastJumpSnd

	CHero();
	CAwInvItem *getInvItem(int slot) const;	// CHero_getInvItem (4684E0)
	int addInvItem(const CAwInvItem *item);	// CHero_addInvItem (4683F0)
	int removeInvItem(int slot);		// CHero_removeInvItem (468500)
	int removeInvItemById(const CAwInvItem *item); // CHero_removeInvItemById (468580)
	int cycleInvItem(int step);		// CHero_cycleInvItem (4685B0)
	void normalizeFlags();			// CHero_normalizeFlags (466580)
	void setIdleStatics(int stop);		// CHero_setIdleStatics (468640)
	int getStateMovementId(int state);	// CHero_getStateMovementId (469000)
	void endDialogIfTalking(int stopSound);	// CHero_endDialogIfTalking (469470)
	void checkFastFall();			// CHero_checkFastFall (467F30)
	bool isActionLocked(int key);		// CHero_isActionLocked (4671F0)
	void setCommandState(int state);	// CHero_setCommandState (467250)
	void startJump(int state);		// CHero_startJump (468690)
	void onKeyDown(int key);		// CHero_onKeyDown (4674D0)
	void onKeyUp(int key);			// CHero_onKeyUp (467730)
	int calcClimbSpeed(CGameObject *ladder, int down); // CHero_calcClimbSpeed (467130)
	bool ladderInDirection();		// CHero_ladderInDirection (468000)
	CGameObject *findLadderAtHero();	// CHero_findLadderAtHero (468120)

	virtual int serialize(GameVar *node, int save, int flag); // CHero_vf5 (465E50)
	virtual int handleMessage(Command *cmd, int parId); // CHero_vf6 (4664A0)
	virtual int update(int ms); // CHero_vf8 (4665C0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CHero_vf9 (4681B0)
	virtual int postLoad(); // CHero_vf13 (469350)
	virtual int load(); // CHero_vf16 (468A20)
	virtual int unload(); // CHero_vf17 (468AA0)
	virtual int draw(void *screen, const WinPoint *offset); // CHero_vf18 (4682E0)
	virtual int afterMove(int ms); // CHero_vf23 (467CE0)
	virtual int onContact(CCollision *info); // CHero_vf24 (4693E0)
	virtual int takeDamage(int damage, int type); // CHero_vf26 (467B10)
	virtual int startTalkMovement(); // CHero_vf30 (469430)
	virtual int useItem(CAwInvItem *item); // MotionController_defReturn0_b (4545F0): use the item, 1 when used
	virtual int resetState(); // CHero_vf32 (469120)
	virtual int goIdle(); // CHero_vf33 (4685F0)
	virtual void onAction1(); // nullsub_2 (403E10)
	virtual void onAction2(); // nullsub_2 (403E10)
	virtual int onAction1Up(); // nullsub_2 (403E10)
	virtual int onControlLost(); // CHero_vf37 (4693D0)
	virtual int copyState(CHeroBase *src); // CHero_vf38 (465BA0)
	virtual int pushWall(); // CHero_vf39 (468990)
	virtual int beginWalk(int direction); // CHero_vf40 (468B10)
	virtual int stopWalk(int direction); // CHero_vf41 (468CA0)
	virtual int startClimb(int direction); // CHero_vf42 (468D60)
	virtual int standIdle(); // CHero_vf43 (4694A0)
	virtual int land(); // CHero_vf44 (468830)
	virtual int startAirMove(int direction); // CHero_vf45 (468900)
};
// ---- end CHero ----

// ---- CHeroShef ----
// base CHero, size 0x808, vtable 0x4f4788, create 0x4029b0
class CHeroShef : public CHero {
	LP_RUNTIME_CLASS()
public:
	int _bullStartX = 0;		// +1024: m_ptBullStart
	int _bullStartY = 0;		// +1028
	CShefBullet _bulletLeft;	// +1032: m_BulletLeft
	CShefBullet _bulletRight;	// +1544: m_BulletRight

	CHeroShef();
	void shoot();			// CHeroShef_shoot (402EB0)
	void melee();			// CHeroShef_melee (4030D0)

	virtual int serialize(GameVar *node, int save, int flag); // CHeroShef_vf5 (402B80)
	virtual int handleMessage(Command *cmd, int parId); // CHeroShef_vf6 (403260)
	virtual int onTick(int dt); // CHeroShef_vf7 (4032A0)
	virtual int useItem(CAwInvItem *item); // CHeroShef_vf31 (4032D0)
	virtual int resetState(); // CHeroShef_vf32 (403360)
	virtual void onAction1(); // CHeroShef_vf34 (402D90)
	virtual void onAction2(); // CHeroShef_vf35 (402E40)
	virtual int onControlLost(); // CHeroShef_vf37 (403340)
};
// ---- end CHeroShef ----

// ---- CHeroSluga ----
// base CHero, size 0x6F8, vtable 0x4f4840, create 0x403380
class CHeroSluga : public CHero {
	LP_RUNTIME_CLASS()
public:
	CSlugaLine _lineTemplate;	// +1024: m_Line
	CSlugaLine *_line = nullptr;	// +1536: the spawned line
	CFloatRect _boxes[6];		// +1544: line box, normal box, line sub boxes (2), normal sub boxes (2)

	CHeroSluga();
	void setIdleMovement();		// CHeroSluga_setIdleMovement (403E20)
	void spawnLine();		// CHeroSluga_spawnLine (403E70)
	bool canMove(int a, int b, int c); // CHeroSluga_canMove (403FE0)
	void useNormalBoxes();		// CHeroSluga_useNormalBoxes (4040E0)
	void useLineBoxes();		// CHeroSluga_useLineBoxes (404200)

	virtual int serialize(GameVar *node, int save, int flag); // CHeroSluga_vf5 (403A80)
	virtual int handleMessage(Command *cmd, int parId); // CHeroSluga_vf6 (403B80)
	virtual int update(int ms); // CHeroSluga_vf8 (4037D0)
	virtual int postLoad(); // CHeroSluga_vf13 (403B50)
	virtual int afterMove(int ms); // CHeroSluga_vf23 (403830)
	virtual int getMoveId(int role, int reverse); // CHeroSluga_vf29 (403CF0)
	virtual int useItem(CAwInvItem *item); // CHeroShef_vf31 (4032D0)
	virtual void onAction1(); // CHeroSluga_vf34 (403D90)
	virtual int startClimb(int direction); // CHeroSluga_vf42 (4042C0)
	virtual int standIdle(); // CHeroSluga_vf43 (4042F0)
	virtual int land(); // CHeroSluga_vf44 (403FA0)
};
// ---- end CHeroSluga ----

// ---- CHeroKollega ----
// base CHero, size 0x418, vtable 0x4f4908, create 0x404310
class CHeroKollega : public CHero {
	LP_RUNTIME_CLASS()
public:
	int _delayBeforeRun = 0;	// +1024: m_nDelayBeforeRun
	int _extraForceRun = 0;		// +1028: m_nExtraForceRun
	int _extraVelJump = 0;		// +1032: m_nExtraVelJump
	int _jumpFlags = 0;		// +1036: m_dwJumpFlags
	int _timeLeft = 0;		// +1040: m_nTimeLeft

	CHeroKollega();
	void endAction();		// CHeroKollega_endAction (4045A0)

	virtual int serialize(GameVar *node, int save, int flag); // CHeroKollega_vf5 (404410)
	virtual int handleMessage(Command *cmd, int parId); // CHeroKollega_vf6 (405190)
	virtual int update(int ms); // CHeroKollega_vf8 (4045D0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CHeroKollega_vf9 (4049C0)
	virtual int afterMove(int ms); // CHeroKollega_vf23 (4048D0)
	virtual int useItem(CAwInvItem *item); // CHeroShef_vf31 (4032D0)
	virtual int goIdle(); // CHeroKollega_vf33 (4054A0)
	virtual void onAction1(); // CHeroKollega_vf34 (404AF0)
	virtual void onAction2(); // CHeroKollega_vf35 (4050A0)
	virtual int onAction1Up(); // CHeroKollega_vf36 (405170)
	virtual int pushWall(); // CHeroKollega_vf39 (405350)
	virtual int beginWalk(int direction); // CHeroKollega_vf40 (4052A0)
	virtual int stopWalk(int direction); // CHeroKollega_vf41 (4052E0)
	virtual int startClimb(int direction); // CHeroKollega_vf42 (405310)
	virtual int land(); // CHeroKollega_vf44 (405280)
	virtual int startAirMove(int direction); // CHeroKollega_vf45 (405380)
	virtual int copyStateFrom(CHero *src); // CHeroKollega_vf46 (404560)
};
// ---- end CHeroKollega ----

// ---- CShooterEnemy ----
// base CCharacter, size 0x2A0, vtable 0x4f7ba0, create 0x46a710
class CShooterEnemy : public CCharacter {
	LP_RUNTIME_CLASS()
public:
	int _idLeftItem = 0;			// +624
	int _idRightItem = 0;			// +628
	int _attackDelayMax = 0;			// +632
	int _checkDelay = 0;			// +636
	int _bullStartX = 0;			// +640
	int _bullStartY = 0;			// +644
	CGameObject *_limitLeft = nullptr;	// +648
	CGameObject *_limitRight = nullptr;	// +652
	CGameObject *_target = nullptr;	// +656
	int _delay = 0;			// +660
	int _enemyFlags = 133;		// +664

	CShooterEnemy();				// CShooterEnemy_ctor (46A790)
	CShooterEnemy(const CShooterEnemy &src);	// CShooterEnemy_copyCtor (46A820)
	int tryShoot();					// CShooterEnemy_tryShoot (46B0C0)
	void turnAround();				// CShooterEnemy_turnAround (46B310)
	void startWalk();				// CShooterEnemy_startWalk (46B4C0)

	virtual int serialize(GameVar *node, int save, int flag); // CShooterEnemy_vf5 (46A8D0)
	virtual int handleMessage(Command *cmd, int parId); // CWalkerEnemy_vf6 (469E00)
	virtual int update(int ms); // CShooterEnemy_vf8 (46AC00)
	virtual int debugDraw(void *screen, WinPoint *offset); // CShooterEnemy_vf9 (46B000)
	virtual int postLoad(); // CShooterEnemy_vf13 (46B360)
	virtual int load(); // CShooterEnemy_vf16 (46B340)
	virtual int afterMove(int ms); // CShooterEnemy_vf23 (46AE70)
	virtual int takeDamage(int damage, int type); // CShooterEnemy_vf26 (46AB30)
	virtual int loadBullets(); // CLoc1Guard_vf31 (405670)
	virtual int fireBullet(); // nullsub_2 (403E10)
	virtual int startAttack(); // CShooterEnemy_vf33 (46B470)
	virtual int startPatrol(); // CShooterEnemy_vf34 (46B4A0)
};
// ---- end CShooterEnemy ----

// ---- CLoc1Guard ----
// base CShooterEnemy, size 0x6A0, vtable 0x4f4a18, create 0x405570
class CLoc1Guard : public CShooterEnemy {
	LP_RUNTIME_CLASS()
public:
	CBullet _bulletLeft;	// +672
	CBullet _bulletRight;	// +1184

	CLoc1Guard();	// CLoc1Guard_ctor (405600)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc1Guard_vf5 (405710)
	virtual int fireBullet(); // CLoc1Guard_vf32 (405880)
};
// ---- end CLoc1Guard ----

// ---- CSearchRect ----
// base CFloatRect, size 0x30, vtable 0x4f7cd8, create 0x46d170
class CSearchRect : public CFloatRect {
	LP_RUNTIME_CLASS()
public:
	CGameObject *_owner = nullptr;	// +40: the object whose position the nearest search measures from

	CGameObject *findNearest(int mask);	// CSearchRect_findNearest (46D320)

	virtual int serialize(GameVar *node, int save, int flag); // CSearchRect_vf5 (46D300)
};
// ---- end CSearchRect ----

// ---- CSearchRects ----
// base CSerializable, size 0x1C, vtable 0x4f7cf0, create 0x46d4a0
class CSearchRects : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	Common::Array<CSerializable *> _rects;	// +4 CObArray of CSearchRect
	CGameObject *_owner = nullptr;			// +24

	CGameObject *findNearest(int mask);					// CSearchRects_findNearest (46D9C0)
	void debugDraw(void *screen, const WinPoint *offset);		// CSearchRects_debugDraw (46D8A0)

	virtual int serialize(GameVar *node, int save, int flag); // CSearchRects_vf5 (46D620)
};
// ---- end CSearchRects ----

// ---- CChasingEnemy ----
// base CCharacter, size 0x2E8, vtable 0x4f7c2c, create 0x46b520
class CChasingEnemy : public CCharacter {
	LP_RUNTIME_CLASS()
public:
	int _attackDelayMax = 0;				// +624
	int _checkDelay = 0;				// +628
	Common::Array<CSerializable *> _pathItems;	// +632 CObArray of CPathItem
	int _delay = 0;				// +652
	int _enemyFlags = 0;				// +656
	CGameObject *_curTarget = nullptr;		// +660
	CGameObject *_pathTarget = nullptr;		// +664
	CGameObject *_chaseTarget = nullptr;		// +668
	Common::Array<CGameObject *> _pathObjects;	// +672 the scene objects of m_aPathItems
	int _leftBound = 0;				// +692
	int _rightBound = 0;				// +696
	int _scanLimits = 0;				// +700
	int _chaseTolerance = 10;			// +704
	int _abortFrame = -1;				// +708
	CSearchRects _searchRects;			// +712

	CChasingEnemy();				// CChasingEnemy_ctor (46B5A0)
	CChasingEnemy(const CChasingEnemy &src);	// CChasingEnemy_copyCtor (46B6C0)

	virtual int serialize(GameVar *node, int save, int flag); // CChasingEnemy_vf5 (46BA60)
	virtual int handleMessage(Command *cmd, int parId); // CChasingEnemy_vf6 (46CA70)
	virtual int update(int ms); // CChasingEnemy_vf8 (46C0F0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CChasingEnemy_vf9 (46CAC0)
	virtual int postLoad(); // CChasingEnemy_vf13 (46BF40)
	virtual CGameObject *clone(); // CChasingEnemy_clone (405A90)
	virtual int afterMove(int ms); // CChasingEnemy_vf23 (46C6A0)
	virtual int takeDamage(int damage, int type); // CChasingEnemy_vf26 (46C970)
	virtual int canAttack(); // CChasingEnemy_vf31 (46CED0)
	virtual int strike(); // CChasingEnemy_vf32 (46CDC0)
	virtual CGameObject *switchPathTarget(); // CChasingEnemy_vf33 (46D140)
	virtual CGameObject *findChaseTarget(); // CChasingEnemy_vf34 (46CF40)
	virtual int onDeathEnd(); // nullsub_2 (403E10)
	virtual void setDefaults(); // CChasingEnemy_vf36 (4079C0)
	virtual int startPathWalk(); // CChasingEnemy_vf37 (46C060)
};
// ---- end CChasingEnemy ----

// ---- CLoc1Rat ----
// base CChasingEnemy, size 0x2F0, vtable 0x4f4aa4, create 0x4059d0
class CLoc1Rat : public CChasingEnemy {
	LP_RUNTIME_CLASS()
public:
	int _scanDownLength = 0;	// +744

	CLoc1Rat();			// CLoc1Rat_ctor (405A60)
	int scanDown();			// CLoc1Rat_scanDown (4063F0)
	void swapPatrolPoint();		// CLoc1Rat_swapPatrolPoint (4063C0)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc1Rat_vf5 (405B30)
	virtual int handleMessage(Command *cmd, int parId); // CLoc1Rat_vf6 (408320)
	virtual int update(int ms); // CLoc1Rat_vf8 (405BA0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CLoc1Rat_vf9 (406150)
	virtual int postLoad(); // CLoc1Rat_vf13 (406290)
	virtual int afterMove(int ms); // CLoc1Rat_vf23 (405ED0)
	virtual void setDefaults(); // CLoc1Rat_vf36 (405AF0)
	virtual int startPathWalk(); // CLoc1Rat_vf37 (406320)
};
// ---- end CLoc1Rat ----

// ---- CFixedBeam ----
// base CPhysicalObject, size 0x1F0, vtable 0x4f4b3c, create 0x4064b0
class CFixedBeam : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	Common::Array<int> _objectIds;	// +472: the CArray of ids (data +476, count +480)

	virtual int serialize(GameVar *node, int save, int flag); // CFixedBeam_vf5 (406620)
	virtual int postLoad(); // CFixedBeam_vf13 (4068B0)
};
// ---- end CFixedBeam ----

// ---- CAwWeight ----
// base CPhysicalObject, size 0x1E0, vtable 0x4f826c, create 0x472fd0
class CAwWeight : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	float _relMass = 1.0f;	// +472

	CAwWeight();	// CAwWeight_ctor (473050)

	virtual int serialize(GameVar *node, int save, int flag); // CAwWeight_vf5 (4730B0)
	virtual int update(int ms); // CAwWeight_vf8 (4731C0)
	virtual int attachBody(PhysWorld *world); // CAwWeight_vf22 (473120)
};
// ---- end CAwWeight ----

// ---- CLoc1Weight ----
// base CAwWeight, size 0x1E0, vtable 0x4f4bc4, create 0x406940
class CLoc1Weight : public CAwWeight {
	LP_RUNTIME_CLASS()
public:
	CLoc1Weight();	// CLoc1Weight_ctor (4069E0)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc1Weight_vf5 (406A30)
	virtual int handleMessage(Command *cmd, int parId); // CAwBridge_vf6 (474A30)
	virtual int activate(int invId); // CLoc1Weight_vf21 (406A50)
};
// ---- end CLoc1Weight ----

// ---- CLoc1Intro ----
// base CAnimatedObject, size 0x180, vtable 0x4f4c38, create 0x406ae0
class CLoc1Intro : public CAnimatedObject {
	LP_RUNTIME_CLASS()
public:
	int _idBgr = 0;			// +328
	int _idPart1 = 0;			// +332
	int _idPart2 = 0;			// +336
	int _state = 0;				// +340
	CDialogSequence *_dialog = nullptr;	// +344 (embedded in the original)
	CAwPicture *_bgr = nullptr;		// +380

	CLoc1Intro();				// CLoc1Intro_ctor (406B70)
	~CLoc1Intro();				// CLoc1Intro_dtorBody (406C00)
	void finish();				// CLoc1Intro_finish (407050)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc1Intro_vf5 (406C70)
	virtual int handleMessage(Command *cmd, int parId); // CLoc1Intro_vf6 (406E40)
	virtual int update(int ms); // CLoc1Intro_vf8 (406E80)
	virtual int postLoad(); // CLoc1Intro_vf13 (406DF0)
	virtual int draw(void *screen, const WinPoint *offset); // CLoc1Intro_vf18 (407010)
};
// ---- end CLoc1Intro ----

// ---- CLoc2GravityBullet ----
// base CBullet, size 0x200, vtable 0x4f4c8c, create 0x407110
class CLoc2GravityBullet : public CBullet {
	LP_RUNTIME_CLASS()
public:
	virtual int serialize(GameVar *node, int save, int flag); // CLoc2GravityBullet_vf5 (407210)
	virtual int attachBody(PhysWorld *world); // CLoc2GravityBullet_vf22 (407230)
	virtual int afterMove(int ms); // CLoc2GravityBullet_vf23 (407320)
};
// ---- end CLoc2GravityBullet ----

// ---- CLoc2Nean ----
// base CShooterEnemy, size 0x6A0, vtable 0x4f4d18, create 0x407390
class CLoc2Nean : public CShooterEnemy {
	LP_RUNTIME_CLASS()
public:
	CLoc2GravityBullet _bulletLeft;	// +672
	CLoc2GravityBullet _bulletRight;	// +1184

	CLoc2Nean();				// CLoc2Nean_ctor (407420)
	CLoc2Nean(const CLoc2Nean &src);	// CLoc2Nean_ctorCopy (407550)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc2Nean_vf5 (407650)
	virtual CGameObject *clone(); // CLoc2Nean_clone (4074A0)
	virtual int loadBullets(); // CLoc2Nean_vf31 (407500)
	virtual int fireBullet(); // CLoc2Nean_vf32 (4077C0)
};
// ---- end CLoc2Nean ----

// ---- CLoc2Knight ----
// base CChasingEnemy, size 0x2E8, vtable 0x4f4da4, create 0x407910
class CLoc2Knight : public CChasingEnemy {
	LP_RUNTIME_CLASS()
public:
	CLoc2Knight();					// CLoc2Knight_ctor (4079A0)
	CLoc2Knight(const CLoc2Knight &src);		// CLoc2Knight_ctorCopy (407A60)

	virtual CGameObject *clone(); // CLoc2Knight_clone (4079D0)
	virtual int canAttack(); // CLoc2Knight_vf31 (407A90)
};
// ---- end CLoc2Knight ----

// ---- CLoc2Mummy ----
// base CChasingEnemy, size 0x300, vtable 0x4f4e3c, create 0x407af0
class CLoc2Mummy : public CChasingEnemy {
	LP_RUNTIME_CLASS()
public:
	Common::Array<CGameObject *> _seen;	// +744 CObArray, the objects that came into view

	CLoc2Mummy();				// CLoc2Mummy_ctor (407B80)
	CLoc2Mummy(const CLoc2Mummy &src);	// CLoc2Mummy_ctorCopy (407C60)
	void startGoingOut();			// CLoc2Mummy_startGoingOut (408470)

	virtual int handleMessage(Command *cmd, int parId); // CLoc1Rat_vf6 (408320)
	virtual int update(int ms); // CLoc2Mummy_vf8 (407EB0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CLoc2Mummy_vf9 (4081D0)
	virtual int postLoad(); // CLoc2Mummy_vf13 (408350)
	virtual CGameObject *clone(); // CLoc2Mummy_clone (407BD0)
	virtual int afterMove(int ms); // CLoc2Mummy_vf23 (4081A0)
	virtual void setDefaults(); // CLoc2Mummy_vf36 (407C30)
	virtual int startPathWalk(); // CLoc2Mummy_vf37 (4083B0)
};
// ---- end CLoc2Mummy ----

// ---- CLoc2Brick ----
// base CPhysicalObject, size 0x1E8, vtable 0x4f4ee8, create 0x4084c0
class CLoc2Brick : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _idMovementDestroy = 0;	// +472
	int _brickFlags = 0;		// +476: 1 falling fast, 2 hit the ground
	float _brickFrict = 1.0f;	// +480
	PhysJoint *_joint = nullptr;	// +484

	CLoc2Brick();	// CLoc2Brick_ctor (408550)

	void pressButtonBelow();	// CLoc2Brick_pressButtonBelow (408860)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc2Brick_vf5 (4085D0)
	virtual int update(int ms); // CLoc2Brick_vf8 (408740)
	virtual int attachBody(PhysWorld *world); // CLoc2Brick_vf22 (408670)
	virtual int afterMove(int ms); // CLoc2Brick_vf23 (4086B0)
	virtual int onContact(CCollision *info); // CLoc2Brick_vf24 (4088C0)
};
// ---- end CLoc2Brick ----

// ---- CFloatingPlatform ----
// base CPhysicalObject, size 0x228, vtable 0x4f7d34, create 0x46e030
class CFloatingPlatform : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	double _floatForce = 0;				// +472
	Common::Array<CSerializable *> _pathItems;		// +480: CMovementId (role +4, id +8)
	int _numDiving = -1;					// +500
	Common::Array<CGameObject *> _items;			// +504: the scene objects, the last one is the current item
	int _curNum = 0;					// +524
	int _platformFlags = 0;				// +528
	int _curItemNum = 2;					// +532
	int _idSnd = 0;					// +536
	CLine *_line = nullptr;				// +540
	int _timer = 0;					// +544

	CFloatingPlatform();					// CFloatingPlatform_ctor (46E100)

	void carryRider(const CFloatPoint &force);		// CFloatingPlatform_carryRider (47DA30)

	virtual int serialize(GameVar *node, int save, int flag); // CFloatingPlatform_vf5 (46E2A0)
	virtual int handleMessage(Command *cmd, int parId); // CFloatingPlatform_vf6 (46F110)
	virtual int update(int ms); // CFloatingPlatform_vf8 (46EA80)
	virtual int debugDraw(void *screen, WinPoint *offset); // CFloatingPlatform_vf9 (46F0A0)
	virtual int postLoad(); // CFloatingPlatform_vf13 (46EB70)
	virtual int attachBody(PhysWorld *world); // CFloatingPlatform_vf22 (46EB40)
	virtual int afterMove(int ms); // CFloatingPlatform_vf23 (46E6E0)
	virtual int nextItem(); // CFloatingPlatform_vf29 (46EF50)
	virtual int createLine(); // CFloatingPlatform_vf30 (46ED90)
	virtual int removeLine(); // CFloatingPlatform_vf31 (46EF30)
};
// ---- end CFloatingPlatform ----

// ---- CLoc2Floating ----
// base CFloatingPlatform, size 0x238, vtable 0x4f4f78, create 0x408920
class CLoc2Floating : public CFloatingPlatform {
	LP_RUNTIME_CLASS()
public:
	int _idPassiveEnemy = 0;		// +552
	int _idPathItem = 0;			// +556
	CGameObject *_passiveEnemy = nullptr;	// +560

	virtual int serialize(GameVar *node, int save, int flag); // CLoc2Floating_vf5 (408A10)
	virtual int postLoad(); // CLoc2Floating_vf13 (408AE0)
	virtual int nextItem(); // CLoc2Floating_vf29 (408AB0)
};
// ---- end CLoc2Floating ----

// ---- CLoc2Water ----
// base CAnimatedObject, size 0x150, vtable 0x4f4ff8, create 0x408b10
class CLoc2Water : public CAnimatedObject {
	LP_RUNTIME_CLASS()
public:
	// Members
	int _animating = 0; // +328
	int _delay = 0;
	// CLoc2Water_setActive (408CF0)
	void setActive(int flags);
	virtual int serialize(GameVar *node, int save, int flag); // CLoc2Water_vf5 (408BF0)
	virtual int handleMessage(Command *cmd, int parId); // CLoc2Water_vf6 (408CC0)
	virtual int update(int ms); // CLoc2Water_vf8 (408D70)
	virtual int postLoad(); // CLoc2Water_vf13 (408C90)
	virtual int draw(void *screen, const WinPoint *offset); // CLoc2Water_vf18 (408D30)
};
// ---- end CLoc2Water ----

// ---- CLoc3Sniper ----
// base CShooterEnemy, size 0x6A8, vtable 0x4f504c, create 0x408e20
class CLoc3Sniper : public CShooterEnemy {
	LP_RUNTIME_CLASS()
public:
	CBullet _bulletLeft;		// +672
	CBullet _bulletRight;		// +1184
	int _rayHeight = 0;		// +1696

	CLoc3Sniper();				// CLoc3Sniper_ctor (408EB0)
	CLoc3Sniper(const CLoc3Sniper &src);	// CLoc3Sniper_ctorCopy (408FB0)
	void buildRay();			// CLoc3Sniper_buildRay (409670)
	bool isAttackable();			// CLoc3Sniper_isAttackable (409980)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc3Sniper_vf5 (4090C0)
	virtual int update(int ms); // CLoc3Sniper_vf8 (409240)
	virtual int debugDraw(void *screen, WinPoint *offset); // CLoc3Sniper_vf9 (409A00)
	virtual CGameObject *clone(); // CLoc3Sniper_clone (408F30)
	virtual int takeDamage(int damage, int type); // CLoc3Sniper_vf26 (409870)
	virtual int fireBullet(); // CLoc3Sniper_vf32 (409460)
	virtual int startAttack(); // CLoc3Sniper_vf33 (4095B0)
	virtual int startPatrol(); // CLoc3Sniper_vf34 (409620)
};
// ---- end CLoc3Sniper ----

// ---- CLoc3Bomb ----
// base CPhysicalObject, size 0x200, vtable 0x4f50e0, create 0x409a70
class CLoc3Bomb : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _attackHitpoints = 1;			// +472
	Common::Array<CSerializable *> _movementIds;	// +476 CObArray of CMovementId
	int _explodes = 0;				// +496
	double _vel = 0.0;				// +504

	CLoc3Bomb();					// CLoc3Bomb_ctor (409B00)
	CLoc3Bomb(const CLoc3Bomb &src);		// CLoc3Bomb_ctorCopy (409B90)
	void setDirection(double dir);			// CLoc3Bomber_setDirection (40A810), the IDB name is wrong

	virtual int serialize(GameVar *node, int save, int flag); // CLoc3Bomb_vf5 (409ED0)
	virtual int update(int ms); // CLoc3Bomb_vf8 (40A3B0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CLoc3Bomb_vf9 (40A780)
	virtual int afterMove(int ms); // CLoc3Bomb_vf23 (40A3E0)
	virtual int onContact(CCollision *info); // CLoc3Bomb_vf24 (40A260)
	virtual int assign(void *src); // CLoc3Bomb_vf29 (40A440)
};
// ---- end CLoc3Bomb ----

// ---- CLoc3Bomber ----
// base CPhysicalObject, size 0x420, vtable 0x4f516c, create 0x40a850
class CLoc3Bomber : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _idLeftUpItem = 0;			// +472
	int _idRightDnItem = 0;			// +476
	Common::Array<CSerializable *> _movementIds;	// +480 CObArray of CMovementId
	int _hitPoints = 3;				// +500
	int _forceHorz = 0;				// +504
	int _forceVert = 0;				// +508
	int _attackDelayMax = 0;				// +512
	int _bombOffsetX = 0;			// +516
	int _bombOffsetY = 0;			// +520
	CLoc3Bomb _bomb;				// +528
	CGameObject *_rightDn = nullptr;		// +1040
	CGameObject *_leftUp = nullptr;		// +1044
	int _delay = 0;				// +1048
	int _enemyFlags = 0x10000001;		// +1052

	CLoc3Bomber();					// CLoc3Bomber_ctor (40A8E0)
	CLoc3Bomber(const CLoc3Bomber &src);		// CLoc3Bomber_ctorCopy (40AA40)
	void setState(int mask, int value);		// CLoc3Bomber_setState (40B4B0)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc3Bomber_vf5 (40AE10)
	virtual int handleMessage(Command *cmd, int parId); // CLoc3Bomber_vf6 (40BB40)
	virtual int update(int ms); // CLoc3Bomber_vf8 (40B630)
	virtual int debugDraw(void *screen, WinPoint *offset); // CLoc3Bomber_vf9 (40BDB0)
	virtual int postLoad(); // CLoc3Bomber_vf13 (40B400)
	virtual CGameObject *clone(); // CLoc3Bomber_clone (40A9C0)
	virtual int afterMove(int ms); // CLoc3Bomber_vf23 (40BA80)
	virtual int takeDamage(int damage, int type); // CLoc3Bomber_vf26 (40BB70)
	virtual int dropBomb(); // CLoc3Bomber_vf29 (40BC60)
};
// ---- end CLoc3Bomber ----

// ---- CAwDoor ----
// base CPhysicalObject, size 0x200, vtable 0x4f8008, create 0x4713d0
class CAwDoor : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _idAnimOpened = 0;	// +472
	int _idAnimClosed = 0;	// +476
	int _idSndOpened = 0;		// +480
	int _idSndClosed = 0;		// +484
	int _opened = 0;		// +488
	int _doorOpenedZ = 0;		// +492
	int _doorClosedZ = 0;		// +496
	int _idLamp = 0;		// +500
	CDoorLamp *_lamp = nullptr;	// +504

	CAwDoor();			// CAwDoor_ctor (471450)

	// CAwDoor_toggle (4717A0), CAwDoor_open (4717C0), CAwDoor_close (471830)
	int toggle();
	int open();
	int close();

	virtual int serialize(GameVar *node, int save, int flag); // CAwDoor_vf5 (471570)
	virtual int handleMessage(Command *cmd, int parId); // CAwDoor_vf6 (471770)
	virtual int postLoad(); // CAwDoor_vf13 (4718A0)
	virtual CGameObject *clone(); // CAwDoor_clone (40BF30)
};
// ---- end CAwDoor ----

// ---- CLoc3Door ----
// base CAwDoor, size 0x290, vtable 0x4f51e4, create 0x40be30
class CLoc3Door : public CAwDoor {
	LP_RUNTIME_CLASS()
public:
	Command _event1;	// +512
	Command _event2;	// +584

	virtual int serialize(GameVar *node, int save, int flag); // CLoc3Door_vf5 (40C020)
	virtual int handleMessage(Command *cmd, int parId); // CLoc3Door_vf6 (40C140)
};
// ---- end CLoc3Door ----

// ---- CAwButton ----
// base CPhysicalObject, size 0x248, vtable 0x4f7db4, create 0x46f1a0
class CAwButton : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _btnFlags = 0;		// +472
	int _numStates = 2;		// +476
	int _curStateId = 0;		// +480
	int _idAnimto1 = 0;		// +484
	int _idAnimto0 = 0;		// +488
	int _idSndto1 = 0;		// +492
	int _idSndto0 = 0;		// +496
	Command _event;		// +500
	int _idInvItem = 0;		// +572
	int _timer = 500;		// +576
	int _side = -1;		// +580

	CAwButton();			// CAwButton_ctor (46F220)
	CAwButton(const CAwButton &src);	// CAwButton_copyCtor (46F2E0)

	// CAwButton_showWrongKeyHint (46F880)
	void showWrongKeyHint();

	virtual int serialize(GameVar *node, int save, int flag); // CAwButton_vf5 (46F620)
	virtual int handleMessage(Command *cmd, int parId); // CAwButton_vf6 (46FA90)
	virtual int update(int ms); // CAwButton_vf8 (46F460)
	virtual int postLoad(); // CAwButton_vf13 (46FAD0)
	virtual int activate(int invId); // CAwButton_vf21 (46F960)
	virtual int attachBody(PhysWorld *world); // CAwButton_vf22 (46F440)
	virtual int afterMove(int ms); // CLoc4Doberman_vf23 (40E770)
};
// ---- end CAwButton ----

// ---- CLoc3CycledButton ----
// base CAwButton, size 0x248, vtable 0x4f5258, create 0x40c220
class CLoc3CycledButton : public CAwButton {
	LP_RUNTIME_CLASS()
public:
	// CLoc3CycledButton_advance (40C640)
	void advance();

	virtual int postLoad(); // CLoc3CycledButton_vf13 (40C300)
	virtual int playMovement(int movementId, int cycled); // CLoc3CycledButton_vf19 (40C2F0)
};
// ---- end CLoc3CycledButton ----

// ---- CLoc3DoubleButton ----
// base CLoc3CycledButton, size 0x248, vtable 0x4f52cc, create 0x40c470
class CLoc3DoubleButton : public CLoc3CycledButton {
	LP_RUNTIME_CLASS()
public:
	virtual int handleMessage(Command *cmd, int parId); // CLoc3DoubleButton_vf6 (40C5F0)
	virtual int activate(int invId); // CLoc3DoubleButton_vf21 (40C560)
};
// ---- end CLoc3DoubleButton ----

// ---- CLoc3Robot ----
// base CChasingEnemy, size 0x2E8, vtable 0x4f5340, create 0x40c720
class CLoc3Robot : public CChasingEnemy {
	LP_RUNTIME_CLASS()
public:
	CLoc3Robot();	// CLoc3Robot_ctor (40C7B0)

	virtual int update(int ms); // CLoc3Robot_vf8 (40C810)
	virtual int takeDamage(int damage, int type); // CLoc3Robot_vf26 (40CEA0)
};
// ---- end CLoc3Robot ----

// ---- CLoc3SignalLamp ----
// base CPhysicalObject, size 0x1E0, vtable 0x4f53d8, create 0x40cee0
class CLoc3SignalLamp : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	// Members
	int _idMoveOn = 0; // +472
	int _idMoveOff = 0;
	virtual int serialize(GameVar *node, int save, int flag); // CLoc3SignalLamp_vf5 (40CFC0)
	virtual int handleMessage(Command *cmd, int parId); // CLoc3SignalLamp_vf6 (40D060)
};
// ---- end CLoc3SignalLamp ----

// ---- CLoc4Sniper ----
// base CShooterEnemy, size 0x6A0, vtable 0x4f544c, create 0x40d110
class CLoc4Sniper : public CShooterEnemy {
	LP_RUNTIME_CLASS()
public:
	CBullet _bulletLeft;		// +672
	CBullet _bulletRight;		// +1184

	CLoc4Sniper();				// CLoc4Sniper_ctor (40D2F0)
	CLoc4Sniper(const CLoc4Sniper &src);	// CLoc4Sniper_ctorCopy (40D4F0)
	void buildRay();			// CLoc4Sniper_buildRay (40DB50)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc1Guard_vf5 (405710)
	virtual int update(int ms); // CLoc4Sniper_vf8 (40D5F0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CLoc4Sniper_vf9 (40D770)
	virtual CGameObject *clone(); // CLoc4Sniper_clone (40D470)
	virtual int takeDamage(int damage, int type); // CLoc4Sniper_vf26 (40DAC0)
	virtual int fireBullet(); // CLoc4Sniper_vf32 (40D870)
	virtual int startAttack(); // CLoc4Sniper_vf33 (40D9C0)
	virtual int startPatrol(); // CLoc4Sniper_vf34 (40DA50)
};
// ---- end CLoc4Sniper ----

// ---- CLoc4Doberman ----
// base CChasingEnemy, size 0x2F0, vtable 0x4f54d8, create 0x40dd50
class CLoc4Doberman : public CChasingEnemy {
	LP_RUNTIME_CLASS()
public:
	byte _jumpPhase = 0;			// +744
	float _minFlyingSpeed = 4.0f;		// +748

	CLoc4Doberman();			// CLoc4Doberman_ctor (40DDE0)
	CLoc4Doberman(const CLoc4Doberman &src);	// CLoc4Doberman_ctorCopy (40DEB0)
	void jump();				// CLoc4Doberman_jump (40E250)
	CGameObject *findTarget();		// CLoc4Doberman_findTarget (40E8B0)
	bool isTargetInReach(CGameObject *target);	// CLoc4Doberman_isTargetInReach (40E970)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc4Doberman_vf5 (40DF00)
	virtual int update(int ms); // CLoc4Doberman_vf8 (40DFF0)
	virtual int postLoad(); // CLoc4Doberman_vf13 (40DFC0)
	virtual CGameObject *clone(); // CLoc4Doberman_clone (40DE20)
	virtual int activate(int invId); // CLoc4Doberman_vf21 (40E840)
	virtual int afterMove(int ms); // CLoc4Doberman_vf23 (40E770)
	virtual int takeDamage(int damage, int type); // CLoc4Doberman_vf26 (40E780)
	virtual int canAttack(); // CLoc4Doberman_vf31 (40E9F0)
	virtual int startPathWalk(); // CLoc4Doberman_vf37 (40E860)
};
// ---- end CLoc4Doberman ----

// ---- CLoc4BlockDestructor ----
// base CPhysicalObject, size 0x1E0, vtable 0x4f5570, create 0x40eac0
class CLoc4BlockDestructor : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	PhysJoint *_joint = nullptr;	// +472
	int _fixed = 1;		// +476

	CLoc4BlockDestructor();	// CLoc4BlockDestructor_ctor (40EB60)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc4BlockDestructor_vf5 (40EC50)
	virtual int update(int ms); // CLoc4BlockDestructor_vf8 (40ECC0)
	virtual int postLoad(); // CLoc4BlockDestructor_vf13 (40EBD0)
	virtual int onContact(CCollision *info); // CLoc4BlockDestructor_vf24 (40ED90)
};
// ---- end CLoc4BlockDestructor ----

// ---- CLoc4Prisoner ----
// base CChasingEnemy, size 0x448, vtable 0x4f55e4, create 0x40edf0
class CLoc4Prisoner : public CChasingEnemy {
	LP_RUNTIME_CLASS()
public:
	Common::Array<CSerializable *> _inventory;	// +744 CObArray of CAwInvItem
	CAnimatedObject _nimb;				// +768

	CLoc4Prisoner();				// CLoc4Prisoner_ctor (40EE90)
	CLoc4Prisoner(const CLoc4Prisoner &src);	// CLoc4Prisoner_ctorCopy (40EF90)
	void updateLinked();				// CLoc4Prisoner_updateLinked (40F8D0)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc4Prisoner_vf5 (40F0D0)
	virtual int update(int ms); // CLoc4Prisoner_vf8 (40F690)
	virtual int postLoad(); // CLoc4Prisoner_vf13 (40F4B0)
	virtual CGameObject *clone(); // CLoc4Prisoner_clone (40EF10)
	virtual int load(); // CLoc4Prisoner_vf16 (40F440)
	virtual int unload(); // CLoc4Prisoner_vf17 (40F460)
	virtual int draw(void *screen, const WinPoint *offset); // CLoc4Prisoner_vf18 (40F500)
	virtual int activate(int invId); // CLoc4Prisoner_vf21 (40F9C0)
	virtual int takeDamage(int damage, int type); // CLoc4Prisoner_vf26 (40F6D0)
	virtual int strike(); // CLoc4Prisoner_vf32 (40F750)
	virtual int onDeathEnd(); // CLoc4Prisoner_vf35 (40F870)
};
// ---- end CLoc4Prisoner ----

// ---- CDestructableObject ----
// base CPhysicalObject, size 0x1E8, vtable 0x4f8d0c, create 0x47f3d0
class CDestructableObject : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _destroyed = 0;		// +472
	int _dstWithBullet = 0;	// +476
	int _idDestroyMove = 0;	// +480
	int _idLinkedObject = 0;	// +484

	CDestructableObject();	// DestructableObject_ctorDefault (47F450)

	virtual int serialize(GameVar *node, int save, int flag); // DestructableObject_serialize (47F4C0)
	virtual int update(int ms); // DestructableObject_update (47F5B0)
	virtual int onContact(CCollision *info); // DestructableObject_onContact (47F660)
	virtual int destroy(); // DestructableObject_destroy (47F600)
};
// ---- end CDestructableObject ----

// ---- CLoc4DestructableBase ----
// base CDestructableObject, size 0x200, vtable 0x4f5690, create 0x40f9e0
class CLoc4DestructableBase : public CDestructableObject {
	LP_RUNTIME_CLASS()
public:
	Common::Array<CSerializable *> _blocks;	// +488: the CObArray of animated objects (data +492)
	int _idSndDestroy = 0;			// +508

	CLoc4DestructableBase();	// CLoc4DestructableBase_ctor (40FA80)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc4DestructableBase_vf5 (40FBB0)
	virtual int update(int ms); // CLoc4DestructableBase_vf8 (410010)
	virtual int postLoad(); // CLoc4DestructableBase_vf13 (40FF60)
	virtual int load(); // CLoc4DestructableBase_vf16 (40FF20)
	virtual int draw(void *screen, const WinPoint *offset); // CLoc4DestructableBase_vf18 (40FFA0)
	virtual int destroy(); // CLoc4DestructableBase_vf29 (40FEC0)
};
// ---- end CLoc4DestructableBase ----

// ---- CLoc4Destructable ----
// base CLoc4DestructableBase, size 0x248, vtable 0x4f571c, create 0x4100a0
class CLoc4Destructable : public CLoc4DestructableBase {
	LP_RUNTIME_CLASS()
public:
	Command _event;	// +512

	virtual int serialize(GameVar *node, int save, int flag); // CLoc4Destructable_vf5 (410200)
	virtual int destroy(); // CLoc4Destructable_vf29 (4102C0)
};
// ---- end CLoc4Destructable ----

// ---- CLoc4VisCntrl ----
// base CGameObject, size 0x138, vtable 0x4f5794, create 0x4102f0
class CLoc4VisCntrl : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	Common::Array<int> _objectIds;	// +276 IntArray
	Common::Array<int> _idVis;		// +292 the idVis of the objects, filled by postLoad

	virtual int serialize(GameVar *node, int save, int flag); // CLoc4VisCntrl_vf5 (4104C0)
	virtual int handleMessage(Command *cmd, int parId); // CLoc4VisCntrl_vf6 (410950)
	virtual int postLoad(); // CLoc4VisCntrl_vf13 (410750)
};
// ---- end CLoc4VisCntrl ----

// ---- CVolumeBullet ----
// base CBullet, size 0x218, vtable 0x4f9314, create 0x4847c0
class CVolumeBullet : public CBullet {
	LP_RUNTIME_CLASS()
public:
	int _attackRad = 0;		// +512
	int _maxAttackHitpoints = 0;	// +516
	WinRect _attack;		// +520

	void calcAttackRect();		// VolumeBullet_calcAttackRect (484C90)
	virtual int explode(CGameObject *victim);	// VolumeBullet_explode (484A60, 4975C0)

	virtual int serialize(GameVar *node, int save, int flag); // VolumeBullet_serialize (484980)
	virtual int update(int ms); // VolumeBullet_update (484D20)
	virtual int debugDraw(void *screen, WinPoint *offset); // VolumeBullet_drawDebug (484D90)
	virtual int postLoad(); // VolumeBullet_postLoad (484C70)
	virtual int onContact(CCollision *info); // VolumeBullet_onContact (484A20)
	virtual int assign(void *src); // VolumeBullet_copyFrom (484930)
};
// ---- end CVolumeBullet ----

// ---- CLoc5Rocketer ----
// base CLoc4Sniper, size 0xAD0, vtable 0x4f57d4, create 0x410a90
class CLoc5Rocketer : public CLoc4Sniper {
	LP_RUNTIME_CLASS()
public:
	CVolumeBullet _rocketLeft;	// +1696 (m_BulletLeft of the node)
	CVolumeBullet _rocketRight;	// +2232 (m_BulletRight of the node)

	CLoc5Rocketer();				// CLoc5Rocketer_ctor (410B30)
	CLoc5Rocketer(const CLoc5Rocketer &src);	// CLoc5Rocketer_ctorCopy (410D10)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc5Rocketer_vf5 (410E40)
	virtual CGameObject *clone(); // CLoc5Rocketer_clone (410C60)
	virtual int loadBullets(); // CLoc5Rocketer_vf31 (410CC0)
	virtual int fireBullet(); // CLoc5Rocketer_vf32 (410FB0)
};
// ---- end CLoc5Rocketer ----

// ---- CLoc5Sceleton ----
// base CChasingEnemy, size 0x2E8, vtable 0x4f5860, create 0x411100
class CLoc5Sceleton : public CChasingEnemy {
	LP_RUNTIME_CLASS()
public:
	CLoc5Sceleton();				// CLoc5Sceleton_ctor (411190)
	CLoc5Sceleton(const CLoc5Sceleton &src);	// CLoc5Sceleton_ctorCopy (411230)

	virtual int handleMessage(Command *cmd, int parId); // CLoc5Sceleton_vf6 (411270)
	virtual CGameObject *clone(); // CLoc5Sceleton_clone (4111B0)
};
// ---- end CLoc5Sceleton ----

// ---- CLoc5Jumper ----
// base CLoc4Doberman, size 0x2F0, vtable 0x4f58f8, create 0x4112a0
class CLoc5Jumper : public CLoc4Doberman {
	LP_RUNTIME_CLASS()
public:
	CLoc5Jumper();	// CLoc5Jumper_ctor (411330)
};
// ---- end CLoc5Jumper ----

// ---- CLoc5DelaySwitch ----
// base CGameObject, size 0x168, vtable 0x4f5990, create 0x411390
class CLoc5DelaySwitch : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	int _delay = 0;		// +272
	int _countdown = 0;		// +276
	Command _event;		// +280
	int _activated = 0;		// +352

	CLoc5DelaySwitch();		// CLoc5DelaySwitch_ctor (411420)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc5DelaySwitch_vf5 (411510)
	virtual int handleMessage(Command *cmd, int parId); // CLoc5DelaySwitch_vf6 (411660)
	virtual int update(int ms); // CLoc5DelaySwitch_vf8 (4116A0)
	virtual int postLoad(); // CLoc5DelaySwitch_vf13 (411630)
};
// ---- end CLoc5DelaySwitch ----

// ---- CLoc5TetrisController ----
// base CGameObject, size 0x140, vtable 0x4f59d0, create 0x411700
class CLoc5TetrisController : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	Common::Array<int> _sourceIds;	// +276 IntArray
	Common::Array<int> _heights;		// +292 the height of every stack, made by postLoad
	int _current = 0;			// +312
	int _maxStackHeight = 0;		// +316

	void pickNextPiece();			// CLoc5TetrisController_pickNextPiece (411D90)
	void spawnPiece();			// CLoc5TetrisController_spawnPiece (411EE0)
	void postPieceCommand(int flag);	// CLoc5TetrisController_postPieceCommand (411EF0)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc5TetrisController_vf5 (4118D0)
	virtual int handleMessage(Command *cmd, int parId); // CLoc5TetrisController_vf6 (411D40)
	virtual int postLoad(); // CLoc5TetrisController_vf13 (411B90)
};
// ---- end CLoc5TetrisController ----

// ---- CLoc5PairedShooterController ----
// base CGameObject, size 0x120, vtable 0x4f5a28, create 0x411f90
class CLoc5PairedShooterController : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	int _idFirst = 0;		// +272
	int _idSecond = 0;		// +276
	int _attackDelayMax = 0;		// +280
	int _countdown = 0;		// +284

	void fireNext();		// CLoc5PairedShooterController_fireNext (4121C0)

	virtual int serialize(GameVar *node, int save, int flag); // CLoc5PairedShooterController_vf5 (412080)
	virtual int update(int ms); // CLoc5PairedShooterController_vf8 (412160)
};
// ---- end CLoc5PairedShooterController ----

// ---- CHeroTrigger ----
// base CGameObject, size 0x170, vtable 0x4f8130, create 0x471f20
class CHeroTrigger : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	Common::String _objectClass = "CHero";	// +272: the class name of the CRuntimeClass at +272
	int _heroesNeed = 0;			// +276
	int _maxActivations = 0;		// +280
	int _eventsLeft = 0;			// +284
	Command _event;			// +288
	int _timeElapsed = 0;		// +360
	int _heroesCount = 0;			// +364

	virtual int serialize(GameVar *node, int save, int flag); // CHeroTrigger_vf5 (4720A0)
	virtual int update(int ms); // CHeroTrigger_vf8 (472230)
	virtual int debugDraw(void *screen, WinPoint *offset); // CHeroTrigger_vf9 (472390)
	virtual int fire(); // CHeroTrigger_vf16 (472370)
};
// ---- end CHeroTrigger ----

// ---- CDialogTrigger ----
// base CHeroTrigger, size 0x198, vtable 0x4f8174, create 0x4724e0
class CDialogTrigger : public CHeroTrigger {
	LP_RUNTIME_CLASS()
public:
	CDialogSequence *_dialog = nullptr;	// +368 (embedded in the original)

	CDialogTrigger();			// CDialogTrigger_ctor (472560)
	~CDialogTrigger();			// CDialogTrigger_dtor (4725D0)

	virtual int serialize(GameVar *node, int save, int flag); // CDialogTrigger_vf5 (472670)
	virtual int handleMessage(Command *cmd, int parId); // CDialogTrigger_vf6 (4727C0)
	virtual int update(int ms); // CDialogTrigger_vf8 (472770)
	virtual int postLoad(); // CDialogTrigger_vf13 (472640)
	virtual int fire(); // CDialogTrigger_vf16 (472740)
};
// ---- end CDialogTrigger ----

// ---- CLoc5FinalTrigger ----
// base CDialogTrigger, size 0x1A0, vtable 0x4f5a68, create 0x412280
class CLoc5FinalTrigger : public CDialogTrigger {
	LP_RUNTIME_CLASS()
public:
	Common::String _outroAviName;		// +408
	CMoviePlayer *_movie = nullptr;	// +412

	virtual int serialize(GameVar *node, int save, int flag); // CLoc5FinalTrigger_vf5 (412400)
	virtual int handleMessage(Command *cmd, int parId); // CLoc5FinalTrigger_vf6 (412470)
	virtual int update(int ms); // CLoc5FinalTrigger_vf8 (412570)
};
// ---- end CLoc5FinalTrigger ----

// ---- CJumpDebugger ----
// base CVisibleObject, size 0x138, vtable 0x4f5ad8, create 0x4140c0
class CJumpDebugger : public CVisibleObject {
	LP_RUNTIME_CLASS()
public:
	int _idControlledHero = 0;		// +280
	Common::Array<WinPoint> _trail;		// +284: the positions of the hero (CArray of 8 byte elements)
	CHeroBase *_hero = nullptr;		// +304

	CJumpDebugger();			// CJumpDebugger_ctor (414150)

	virtual int serialize(GameVar *node, int save, int flag); // CJumpDebugger_vf5 (414240)
	virtual int handleMessage(Command *cmd, int parId); // CJumpDebugger_vf6 (4144C0)
	virtual int update(int ms); // CJumpDebugger_vf8 (414300)
	virtual int postLoad(); // CJumpDebugger_vf13 (4142B0)
	virtual int draw(void *screen, const WinPoint *offset); // CJumpDebugger_vf18 (414520)
};
// ---- end CJumpDebugger ----

// ---- CLoc4MovingBlockDebugger ----
// base CGameObject, size 0x118, vtable 0x4f5b38, create 0x4146f0
class CLoc4MovingBlockDebugger : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	CMovingBlock *_picked = nullptr;	// +272

	CLoc4MovingBlockDebugger();		// CLoc4MovingBlockDebugger_ctor (414780)

	virtual int handleMessage(Command *cmd, int parId); // CLoc4MovingBlockDebugger_vf6 (4147E0)
};
// ---- end CLoc4MovingBlockDebugger ----

// ---- CLoopsDebugger ----
// base CPhysicalObject, size 0x5F0, vtable 0x4f5b78, create 0x414910
class CLoopsDebugger : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	// CLoopsDebugger_record_ctor (414A30): one of the 20 records of 0x34 bytes at +476
	struct Record {
		Common::Array<int> _counts;	// +0
		Common::Array<WinPoint> _points; // +20
		int _totalPhys = 0;		// +40: CntPhysTot
		int _totalLoops = 0;		// +44: CntLoopTot
		byte _putsBefore = 0;		// +48
	};

	byte _cur = 0;				// +472: the record that is filled
	byte _count = 0;			// +473
	Record _records[20];			// +476

	CLoopsDebugger();			// CLoopsDebugger_ctor (4149A0)
	void formatRecord(void *screen);	// CLoopsDebugger_formatRecord (414D70)

	virtual int update(int ms); // CLoopsDebugger_vf8 (414B00)
	virtual int debugDraw(void *screen, WinPoint *offset); // CLoopsDebugger_vf9 (414BC0)
	virtual int afterMove(int ms); // CLoopsDebugger_vf23 (414F10)
};
// ---- end CLoopsDebugger ----

// ---- CAwDlgYesNoParams ----
// base CSerializable, size 0x14, vtable 0x4f67b0, create 0x445450
class CAwDlgYesNoParams : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	int _idBgr;           // +4
	int _idYes;           // +8
	int _idNo;            // +12
	uint32 _flags;       // +16, 2 centers the background

	CAwDlgYesNoParams();

	virtual int serialize(GameVar *node, int save, int flag); // AwDlgYesNoParams_serialize (445560)

	// AwDlgYesNoParams_copy (445540)
	void copy(const CAwDlgYesNoParams &src);
};
// ---- end CAwDlgYesNoParams ----

// ---- CAwDlgYesNo ----
// base CAwDialog, size 0x3F8, vtable 0x4f67c8, create 0x445660
class CAwDlgYesNo : public CAwDialog {
	LP_RUNTIME_CLASS()
public:
	CAwDlgYesNoParams _params; // +992

	CAwDlgYesNo();
	explicit CAwDlgYesNo(const CAwDlgYesNoParams &params);

	// AwDialog_setItemRect (4459E0): the event of the yes button
	void setYesEvent(const Command &event);

	virtual int open(int deleteOnClose, CAwDialog *parent); // AwDlgYesNo_open (4457D0)
};
// ---- end CAwDlgYesNo ----

// ---- CAwDebugButton ----
// base CAwDlgButton, size 0x1A8, vtable 0x4f68ec, create 0x446000
class CAwDebugButton : public CAwDlgButton {
	LP_RUNTIME_CLASS()
public:
	virtual int hitTest(int x, int y); // AwDebugButton_hitTest (4461B0)
	virtual int draw(void *screen, const WinPoint *offset); // AwDebugButton_drawFrame (4460E0)
};
// ---- end CAwDebugButton ----

// ---- CAwDlgButtonYesNo ----
// base CAwDlgButton, size 0x1C0, vtable 0x4f694c, create 0x4461d0
class CAwDlgButtonYesNo : public CAwDlgButton {
	LP_RUNTIME_CLASS()
public:
	CAwDlgYesNoParams _params; // +424

	virtual int serialize(GameVar *node, int save, int flag); // AwDlgButtonYesNo_serialize (4462E0)
	virtual int onLButtonDown(); // AwDlgButtonYesNo_play (4463B0)
};
// ---- end CAwDlgButtonYesNo ----

// ---- CAwDlgLabel ----
// base CAwDlgItem, size 0x158, vtable 0x4f69ac, create 0x4463f0
class CAwDlgLabel : public CAwDlgItem {
	LP_RUNTIME_CLASS()
public:
	virtual int draw(void *screen, const WinPoint *offset); // AwDlgLabel_draw (4464A0)
};
// ---- end CAwDlgLabel ----

// ---- CAwDlgMessage ----
// base CAwDialog, size 0x3F0, vtable 0x4f6a0c, create 0x4464f0
class CAwDlgMessage : public CAwDialog {
	LP_RUNTIME_CLASS()
public:
	Common::String _text;  // +992
	int _x;                // +996
	int _y;                // +1000

	CAwDlgMessage();
	CAwDlgMessage(const Common::String &text, int x, int y);

	virtual int draw(void *screen); // AwDlgMessage_draw (4466D0)
	virtual int open(int deleteOnClose, CAwDialog *parent); // AwDlgMessage_open (446710)
};
// ---- end CAwDlgMessage ----

// ---- CAwDlgSlider ----
// base CAwDlgButton, size 0x1C8, vtable 0x4f6a70, create 0x446890
class CAwDlgSlider : public CAwDlgButton {
	LP_RUNTIME_CLASS()
public:
	int _x1;               // +424: m_nX1
	int _x2;               // +428: m_nX2
	double _cur;           // +432: m_fCur, 0..1
	int _dragging;         // +440
	int _positions;        // +444: m_nPositions, steps of the slider (0 = continuous)
	int _dragOffset;       // +448

	CAwDlgSlider();

	virtual int serialize(GameVar *node, int save, int flag); // AwDlgSlider_serialize (446990)
	virtual int update(int ms); // AwDlgSlider_onMouseMove (446C30)
	virtual int hitTest(int x, int y); // AwDlgSlider_hitTest (446B00)
	virtual int postLoad(); // AwDlgSlider_update (446AA0)
	virtual int draw(void *screen, const WinPoint *offset); // AwDlgSlider_draw (446E20)
	virtual int onLButtonDown(); // AwDlgSlider_beginDrag (446B30)
	virtual int onLButtonUp(); // AwDlgSlider_endDrag (446B70)

	// AwDlgSlider_getValuePtr (446880): the rectangle member
	// AwDlgSlider_applyValue (446BA0), AwDlgSlider_setValue (446DD0)
	void applyValue();
	void setValue(double value);
};
// ---- end CAwDlgSlider ----

// ---- CAwDlgRestartQuerry ----
// base CAwMultiLineMessage, size 0x408, vtable 0x4f6b58, create 0x447110
class CAwDlgRestartQuerry : public CAwMultiLineMessage {
	LP_RUNTIME_CLASS()
public:
	explicit CAwDlgRestartQuerry(const Common::String &heroName);
	CAwDlgRestartQuerry();

	virtual int open(int deleteOnClose, CAwDialog *parent); // AwDlgRestartQuerry_open (4472C0)

	// AwDlgRestartQuerry_setText (447220)
	void setText(const Common::String &heroName);
};
// ---- end CAwDlgRestartQuerry ----

// ---- CAwDlgRestart ----
// base CAwMultiLineMessage, size 0x458, vtable 0x4f6bbc, create 0x447570
class CAwDlgRestart : public CAwMultiLineMessage {
	LP_RUNTIME_CLASS()
public:
	int _timeMs;           // +1032: the time to the restart, 5000
	Command _event;        // +1036

	CAwDlgRestart();

	virtual int handleMessage(Command *cmd, int parId); // AwDlgRestart_handleMessage (447970)
	virtual int update(int ms); // AwDlgRestart_update (447920)
	virtual int open(int deleteOnClose, CAwDialog *parent); // AwDlgRestart_open (4477E0)
	virtual int onResult(); // AwDlgRestart_vfn23 (4479B0)
	virtual void buildLines(); // AwDlgRestart_clearText (4476F0)

	// AwDlgRestart_makeCommand (4478B0)
	void makeCommand();
};
// ---- end CAwDlgRestart ----

// ---- CAwDlgRestartEnd ----
// base CAwDlgRestart, size 0x458, vtable 0x4f6c24, create 0x4479d0
class CAwDlgRestartEnd : public CAwDlgRestart {
	LP_RUNTIME_CLASS()
public:
	CAwDlgRestartEnd();

	virtual void buildLines(); // AwDlgRestartEnd_clearText (447AE0)
};
// ---- end CAwDlgRestartEnd ----

// ---- CDlgCreditsMenu ----
// base CAwDialog, size 0x3E0, vtable 0x4f6c8c, create 0x447c30
class CDlgCreditsMenu : public CAwDialog {
	LP_RUNTIME_CLASS()
public:
	virtual int open(int deleteOnClose, CAwDialog *parent); // AwDlgCreditsMenu_open (447D10)
};
// ---- end CDlgCreditsMenu ----

// ---- CCredits ----
// base CAwDlgItem, size 0x188, vtable 0x4f6cf0, create 0x447d50
class CCredits : public CAwDlgItem {
	LP_RUNTIME_CLASS()
public:
	double _vel[3];        // +352: the x, y, z of the FloatPoint at +344, the speed (0, -fVel, 0)
	float _velScroll;           // +376: m_fVel
	int _begY;            // +380: m_nBegY
	int _endY;            // +384: m_nEndY

	CCredits();

	virtual int serialize(GameVar *node, int save, int flag); // Credits_serialize (447EE0)
	virtual int postLoad(); // Credits_start (447FC0)
	virtual void tick(int ms); // Credits_update (448070)
};
// ---- end CCredits ----

// ---- CHintScreen ----
// base CAwModalObject, size 0x140, vtable 0x4f6ed0, create 0x44eba0
class CAwButtonHint;

class CHintScreen : public CAwModalObject {
	LP_RUNTIME_CLASS()
public:
	Common::String _text;  // +272
	CAwButtonHint *_owner; // +276
	int _x;                // +280
	int _y;                // +284
	const FontInfo *_font; // +288
	Common::Array<char *> _lines; // +292 CObArray of the wrapped lines (data +296, count +300), pointers into _text
	int _delay;            // +312: ms before a key closes it

	CHintScreen();
	CHintScreen(const Common::String &text, CAwButtonHint *owner, int x, int y, const FontInfo *font, int delay);

	virtual int handleMessage(Command *cmd, int parId); // HintScreen_handleMessage (44EE70)
	virtual int update(int ms); // HintScreen_update (44EE50)
	virtual int draw(void *screen); // HintScreen_draw (44EED0)

	// HintScreen_close (44EEA0), HintScreen_setText (44EF10), HintScreen_wrapText (44EFD0)
	void close();
	void setText(int idMessage);
	void wrapText();
};
// ---- end CHintScreen ----

// ---- CLogo ----
// base CAwModalObject, size 0x120, vtable 0x4f6f28, create 0x44ff60
class CFader;

class CLogo : public CAwModalObject {
	LP_RUNTIME_CLASS()
public:
	CAwPicture *_image1;      // +272
	CFader *_image2;          // +276
	int _timeMs;              // +280
	int _finished;            // +284

	CLogo();
	~CLogo();

	virtual int handleMessage(Command *cmd, int parId); // Logo_handleMessage (4501B0)
	virtual int update(int ms); // Logo_onFinish (450120)
	virtual void updateFrame(int ms); // Logo_update (4500D0)
	virtual int draw(void *screen); // Logo_draw (450140)
	virtual int load(); // Logo_load (450240)
	virtual int unload(); // Logo_unload (450210)

	// Logo_setImages (450190)
	void setImages(CAwPicture *image1, CFader *image2);
};
// ---- end CLogo ----

// ---- CMessageParam ----
// base CSerializable, size 0x8, vtable 0x4f6fdc, create 0x450a40
class CMessageParam : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	int _value;     // m_nValue (+4)

	CMessageParam() : _value(0) {} // MessageParam_ctor (451500)

	virtual int serialize(GameVar *node, int save, int flag); // MessageParam_serialize (451550)
};
// ---- end CMessageParam ----

// ---- CMessage ----
// base CStaticGameObject, size 0x28, vtable 0x4f6fb0, create 0x450b50
class CMessage : public CStaticGameObject {
	LP_RUNTIME_CLASS()
public:
	Common::Array<CSerializable *> _params;    // m_aParams (+24)

	CMessage() {}   // CMessage_ctorDefault (451150)

	virtual int serialize(GameVar *node, int save, int flag); // Message_serialize (451280)
};
// ---- end CMessage ----


// ---- CCursorFollower ----
// base CPhysicalObject, size 0x1E8, vtable 0x4f7168, create 0x454840
class CCursorFollower : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	CCursorFollower();

	virtual int serialize(GameVar *node, int save, int flag); // CursorFollower_serialize (454930)
	virtual int update(int ms); // CursorFollower_update (4549D0)

	double _attractParam;		// +472
	double _frictParam;		// +480
};
// ---- end CCursorFollower ----

// ---- CLadder ----
// base CVisibleObject, size 0x118, vtable 0x4f71dc, create 0x454b00
class CLadder : public CVisibleObject {
	LP_RUNTIME_CLASS()
public:
	CLadder();

	virtual int serialize(GameVar *node, int save, int flag); // Ladder_serialize (454C60)
	virtual CGameObject *clone(); // Ladder_clone (454BB0)
};
// ---- end CLadder ----

// ---- CScrollBinder ----
// base CGameObject, size 0x198, vtable 0x4f729c, create 0x455360
class CScrollBinder : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	CScrollBinder();

	virtual int serialize(GameVar *node, int save, int flag); // ScrollBinder_serialize (455520)
	virtual int debugDraw(void *screen, WinPoint *offset); // ScrollBinder_drawDebug (455BD0)
	virtual int setPosition(int x, int y); // ScrollBinder_setPos (455E70)
	virtual int attachBody(PhysWorld *world); // ScrollBinder_attachBody (455600)
	virtual int afterMove(int ms); // ScrollBinder_update (455980)
	virtual void moveBodyTo(int x, int y); // ScrollBinder_setPos3 (455F10)

	void releaseBody(); // ScrollBinder_releaseBody (455920)

	CPhysObjState _curState;	// +272
	PhysBody *_body;		// +392
	PhysGeom *_geom;		// +396
	PhysJoint *_plane;		// +400
	float _angle;			// +404
};
// ---- end CScrollBinder ----

// ---- CComposite ----
// base CPhysicalObject, size 0x1F0, vtable 0x4f7308, create 0x456070
class CComposite : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	CComposite();

	virtual int serialize(GameVar *node, int save, int flag); // Composite_serialize (456210)
	virtual int postLoad(); // Composite_updateBounds (456760)
	virtual int attachBody(PhysWorld *world); // Composite_attachBody (4564D0)

	Common::Array<CRegion *> _geoms;	// +472: the array of m_aGeoms (data +476, count +480)
};
// ---- end CComposite ----

// ---- CSceneContainer ----
// the RTTI table says CSerializable (folded getters); the ctor and serialize use CStaticGameObject
// base CStaticGameObject, size 0x24, vtable 0x4f73c0, create 0x456a00
class CSceneContainer : public CStaticGameObject {
	LP_RUNTIME_CLASS()
public:
	CScene *_scene;             // the loaded scene object (+20)
	Common::String _fileName;   // m_sFilename (+24)
	GameVar *_xml;              // the parse tree of the file (+28)
	int _idRepo;                // m_nIdRepo (+32)

	CSceneContainer();                                  // SceneContainer_ctorDefault (4571F0)
	~CSceneContainer();

	int load();                                         // SceneContainer_load (4573A0)
	int unload();                                       // SceneContainer_unload (457410)
	CScene *getXml();                                   // SceneContainer_getXml (457450)
	// SceneContainer_getRepoId (457470)
	int getRepoId() const {
		return _idRepo;
	}

	virtual int serialize(GameVar *node, int save, int flag); // SceneContainer_serialize (457300)
};
// ---- end CSceneContainer ----

// ---- CPlayerData ----
// base CSerializable, size 0x10, vtable 0x4f7390, create 0x456c20
class CPlayerData : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	int _idFirstLevel;      // m_nIdFirstLevel (+4)
	int _idLastLevel;       // m_nIdLastLevel (+8)
	int _idLastSavedLevel;  // m_nIdLastSavedLevel (+12)

	CPlayerData() : _idFirstLevel(0), _idLastLevel(0), _idLastSavedLevel(0) {} // PlayerData_ctorDefault (456CB0)

	void loadSettings();                            // PlayerData_registryIO (456DD0), the value LastLevel (ConfMan)
	void saveSettings() const;

	virtual int serialize(GameVar *node, int save, int flag); // PlayerData_serialize (456D00)
};
// ---- end CPlayerData ----

// ---- CHelperGraphicIds ----
// base CSerializable, size 0x20, vtable 0x4f73a8, create 0x456f70
class CHelperGraphicIds : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	int _idRestartBgr;          // m_nIdRestartBgr (+4)
	int _idLdrBgr;              // m_nIdLdrBgr (+8)
	int _idRestartBtnInactive;  // m_nIdRestartBtnInactive (+12)
	int _idRestartBtnYes;       // m_nIdRestartBtnYes (+16)
	int _idRestartBtnNo;        // m_nIdRestartBtnNo (+20)
	int _idSaveBgr;             // m_nIdSaveBgr (+24)
	int _idCsr;                 // m_nIdCsr (+28)

	CHelperGraphicIds();                            // HelperGraphicIds_ctorDefault (457000)

	virtual int serialize(GameVar *node, int save, int flag); // HelperGraphicIds_serialize (457060)
};
// ---- end CHelperGraphicIds ----

// ---- CProject ----
// the application derives it (vtable 0x4f5ab8: CGameProject)
// base CSerializable, size 0x280, vtable 0x4f73d8, create 0x456a90
class CProject : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	// a modal stack entry (+192, front is the top): flags 1 = chain of owners, 0x100 = the scene
	struct ModalEntry {
		int _flags;
		CAwModalObject *_object;
	};

	CInputController _inpCtl;                       // m_InpCtl (+4)
	CAwInvStock *_invStock;                         // m_InvStock (+28)
	CPlayerData _playerData;                        // m_PlayerData (+52)
	CHelperGraphicIds _graphicIds;                  // m_GraphicIds (+68)
	Common::String _name;                           // m_sName (+100)
	Common::String _headerFilename;                 // m_sHeaderFilename (+104)
	Common::String _debugFontFilename;              // m_sDebugFontFilename (+108)
	Common::String _gameFontFilename;               // m_sGameFontFilename (+112)
	int _screenCx;                                  // m_nScreenCx (+116)
	int _screenCy;                                  // m_nScreenCy (+120)
	int _fps;                                       // m_nFps (+124)
	Common::Array<CSceneContainer *> _scenes;       // m_aScenes (+132)
	Common::Array<CRepository *> _repos;            // m_aRepos (+152)
	Common::Array<CSerializable *> _passages;       // m_aPassages (+172), CPassage
	Common::List<ModalEntry> _modals;               // the modal stack (+192)
	CRepository *_currentRepo;                      // (+216)
	int _screenBlock;                               // the screen of the original (Block at +220), 1 once the project owns it
	int _idCommonScene;                             // m_nIdCommonScene (+224)
	int _idInvScene;                                // m_nIdInvScene (+228)
	int _idEnterMenuSnd;                            // m_nIdEnterMenuSnd (+232)
	WinPoint _cursorPos;                            // the last cursor position (+236)
	int _frameMs;                                   // 1000 / fps (+292)
	Popovich::CSymbolTable _symbols;                // the ids of the header file (+296)
	int _timeAccum;                                 // ms since the last scene update (+536)
	int _debugFlag;                                 // toggled by the key 31 (+540)
	int _sceneDebugFlag;                            // toggled by Alt+S, handed to Scene_setDebug (+548)
	int _physicsFlag;                               // toggled by the key 32 (+544), 1 at the start
	CGameObject *_draggedHero;                      // the hero of the key 34 (+552)
	GameVar *_music;                                // the MUSIC node of the file (+556)
	int _pendingSceneA;                             // the scene change that Project_update runs (+560)
	int _pendingSceneB;                             // (+564)
	int _enterMenuValue;                            // project_enterMenu argument (+568)
	int _updateAverage;                             // (+572)
	int _updateSum;                                 // (+576)
	int _updateCount;                               // (+580)
	GameVar *_xml;                                  // the parse tree of the project file (+288)
	int _lockFlag;                                  // (+632)
	Texture *_cursorTexture;                        // the cursor picture (+244)
	FontInfo _fontInfo;                             // the debug font (+248)
	byte *_fontData;                                // its file (ngiAlloc'ed in the original)
	FontInfo _fontInfo2;                            // the game font (+268)
	byte *_fontData2;
	Common::Array<Common::String> _debugChannels;   // the 48 byte records at +584, named physics, logic ...

	CProject();                                     // Project_ctor (457480)
	~CProject();                           // Project_dtor (457A90)

	bool loadFile(const Common::String &fileName);                  // Project_loadFile (4589C0)
	CScene *getSceneContainerById(int id);                          // Project_getSceneContainerById (458950)
	WinPoint getScreenSize() const;                                 // Project_getScreenSize (4589A0)
	CSceneContainer *getSceneByRepoId(int id);                      // Project_getSceneByRepoId (4598F0)
	CRepository *getScene(int index);                               // Project_getScene (4598E0)
	CRepository *getSceneById(int id);                              // Project_getSceneById (459980)
	int unloadSceneContainer(int id);                               // Project_getSceneContainerById2 (459000)
	CAwModalObject *getCurrentSceneEntry();                         // Project_getCurrentSceneEntry (459940)
	int getCurrentScene();                                          // Project_getCurrentScene (459960)
	CScene *getCurrentContainer();                                  // Project_getCurrentContainer (459D40)
	// Project_getCursorPos (459810)
	WinPoint getCursorPos() const {
		return _cursorPos;
	}
	void pushModal(CAwModalObject *object, int flags);              // Project_pushModal (459ED0)
	void removeModal(CAwModalObject *object, int doDelete);         // Project_removeModal (459FA0)
	CAwModalObject *getModalAt(int depth);                          // Project_getModalAt (45A0A0)
	bool isMenuScene();                                             // Project_isMenuScene (458D40)
	bool canOpenMenu();                                             // Project_canOpenMenu (458DF0)
	FontInfo *getFontInfo();                                        // Project_getFontInfo (459830)
	FontInfo *getFontInfo2();                                       // Project_getFontInfo2 (459880)
	void loadSceneMusic(int sceneId);                               // the SCENEMUSIC of the scene (vladimir 462A70 and 463230)
	int changeSceneTo(int sceneA, int sceneB);                      // Project_changeSceneTo (459D60)
	int enterScene(int sceneId, int modalFlag = 1);                 // Project_enterScene (458E10)
	int onKey(int key);                                             // Project_onKey (4599E0)
	void hideCursor();                                              // Project_hideCursor (4594C0)
	void showCursor();                                              // Project_showCursor (4594E0)
	void showDialog(const Common::String &movie);                   // Project_showDialog (458EC0)
	void showYesNo(const CAwDlgYesNoParams &params, const Command &event, int idSnd); // Project_showYesNo (458F40)
	void beginDraw(float progress = 0.0f);                          // Project_beginDraw (459300)
	void beginDraw2(float progress = 0.0f);                         // Project_beginDraw2 (459320)
	void update(uint ms);                                           // Project_update (459060)
	void runModalRecursive(CAwModalObject *object);                 // Project_runModalRecursive (459270)
	void runModalChain();                                           // Project_runModalChain (459190)

	virtual int serialize(GameVar *node, int save, int flag); // Project_serialize (457DB0)
	virtual void saveProgress(); // nullsub_1 (401A30)
	virtual int drawNoScene(); // Project_drawNoScene (459220)
	// vladimir: the project handler, the scene change, the loading bar and the hook before it
	virtual int handleMessage(Command *msg, int parId);               // Project_handleMessage (458AB0)
	virtual int changeScene(int sceneId);                           // Project_changeScene (459510)
	virtual void drawModalChain(int idPicture, int x, int y, int mode, float progress = 0.0f); // Project_drawModalChain (459340)
	virtual void beforeSceneChange(int sceneId, int targetId);                    // nullsub (vladimir 461580)
};
// ---- end CProject ----

// ---- CAwInvItem ----
// base CStaticGameObject, size 0x34, vtable 0x4f7470, create 0x45a3e0
class CAwPickable;

class CAwInvItem : public CStaticGameObject {
	LP_RUNTIME_CLASS()
public:
	int _idImageNormal;   // +20
	int _idImageHot;      // +24
	int _idImageSelected; // +28
	Texture *_imageNormal; // +32: the texture of nIdImageNormal (Repository_getTexture)
	Texture *_imageHot;    // +36
	Texture *_imageSelected; // +40
	uint32 _itemFlags;   // +44: 2 hot, 4 selected
	CAwPickable *_pickable; // +48

	CAwInvItem();
	CAwInvItem(const CAwInvItem &src);
	~CAwInvItem();

	virtual int serialize(GameVar *node, int save, int flag); // AwInvItem_serialize (45A6A0)

	// AwInvItem_setIconPos (45A5E0), AwInvItem_setPickable (45A630)
	void setIconPos(int x, int y);
	void setPickable(CAwPickable *pickable);
	// AwInvItem_loadImages (45A890), AwInvItem_freeImages (45A8F0)
	virtual void loadImages();
	virtual void freeImages();
	// AwInvItem_startMove (45A940): draws the icon of the state
	virtual int startMove(void *surface, int x, int y);
};
// ---- end CAwInvItem ----

// ---- CAwInvStock ----
// base CSerializable, size 0x18, vtable 0x4f7488, create 0x45a980
class CAwInvStock : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	// +4 CObArray of CAwInvItem (data +8, count +12)
	Common::Array<CAwInvItem *> _items;

	CAwInvStock();
	CAwInvStock(const CAwInvStock &) = delete;
	CAwInvStock &operator=(const CAwInvStock &) = delete;
	~CAwInvStock();

	virtual int serialize(GameVar *node, int save, int flag); // AwInvStock_serialize (45AB20)

	// CAwInvStock_takeItem (45ADA0), CAwInvStock_loadImages (45AE10)
	int takeItem(CGameObject *hero, int idItem, CAwPickable *pickable);
	void loadImages();
};
// ---- end CAwInvStock ----

// ---- CAwPickable ----
// base CAwPicture, size 0x178, vtable 0x4f74a0, create 0x45ae40
class CAwPickable : public CAwPicture {
	LP_RUNTIME_CLASS()
public:
	int _idInvItem;       // +336
	int _centerX;          // +340: the center of the picture
	int _centerY;          // +344
	int _origX;            // +348
	int _origY;            // +352
	int _origX2;           // +356
	int _bobY;             // +360: the y of the bobbing
	uint32 _pickFlags;   // +364: 1 bobs, 2 up, 4 down
	int _idSnd;           // +368
	// 200605 (vladimir 400 bytes): more points that pick up, and the bonus slot of the generator
	Common::Array<CSerializable *> _offsetPoints;	// +344: CFloatPoint, owned
	int _bonusSlot = 0;	// +336: message 17 / 114
	int _bonusId = 0;	// +340

	CAwPickable();
	CAwPickable(const CAwPickable &src);
	~CAwPickable();

	int tryPick(int x, int y);	// CAwPickable_tryPick (47A4A0)

	virtual int serialize(GameVar *node, int save, int flag); // CAwPickable_vf5 (45B050)
	virtual int update(int ms); // CAwPickable_vf8 (45B130)
	virtual CGameObject *clone(); // CAwPickable_clone (45AF30)
	virtual int load(); // CAwPickable_vf16 (45B2D0)

	// the start of CAwPickable_vf16 and CAwAniPickable_vf16: the position and the bobbing
	void startBobbing();
};
// ---- end CAwPickable ----

// ---- CPassage ----
// base CSerializable, size 0x14, vtable 0x4f7538, create 0x45b9a0
class CPassage : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	int _idSrcScene;      // +4
	int _idSrcHint;       // +8
	int _idDestScene;     // +12
	int _idDestHint;      // +16

	CPassage();

	virtual int serialize(GameVar *node, int save, int flag); // CPassage_vf5 (45BA80)
};
// ---- end CPassage ----

// ---- CKeyToMessage ----
// base CSerializable, size 0x10, vtable 0x4f7568, create 0x45c390
class CKeyToMessage : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	int _key;             // +4: the VK code
	int _idMessage;       // +8: the message id of the key
	Common::String _name; // +12

	CKeyToMessage();
	CKeyToMessage(const CKeyToMessage &src);

	virtual int serialize(GameVar *node, int save, int flag); // CKeyToMessage_vf5 (45C5E0)
};
// ---- end CKeyToMessage ----

// ---- CAwDynamicDxPicture ----
// base CVisibleObject, size 0x148, vtable 0x4f760c, create 0x45e590
class CAwDynamicDxPicture : public CVisibleObject {
	LP_RUNTIME_CLASS()
public:
	// Members
	CAwDynamicDxPicture();
	CAwDynamicDxPicture(int width, int height, uint32 color);
	float _pos[2] = { 0.0f, 0.0f }; // +280
	float _width = 0.0f;
	float _height = 0.0f;
	float _u0 = 0.0f;
	float _v0 = 0.0f;
	float _u1 = 1.0f;
	float _v1 = 1.0f;
	DxTexturePtr _texture; // +312
	uint32 _fillColor = 0; // +320
	int _created = 0; // +324
	// CAwDynamicDxPicture_setAlpha (45ED50)
	bool setAlpha(byte alpha);
	virtual int debugDraw(void *screen, WinPoint *offset); // CAwDynamicDxPicture_vf9 (45EA20)
	virtual int load(); // CAwDynamicDxPicture_vf16 (45EA80)
	virtual int unload(); // CAwDynamicDxPicture_vf17 (45EA40)
	virtual int draw(void *screen, const WinPoint *offset); // CAwDynamicDxPicture_vf18 (45E7E0)
};
// ---- end CAwDynamicDxPicture ----

// ---- CDxPhase ----
// base CSerializable, size 0x38, vtable 0x4f7658, create 0x45ee00
class CDxPhase : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	// Members
	CDxPhase();
	CDxPhase(const CDxPhase &src);
	~CDxPhase();
	int _ofsX = 0;
	int _ofsY = 0;
	int _delay = 0;
	float _left = 0.0f;
	float _top = 0.0f;
	float _width = 0.0f;
	float _height = 0.0f;
	float _u0 = 0.0f;
	float _v0 = 0.0f;
	float _u1 = 0.0f;
	float _v1 = 0.0f;
	DxTexturePtr _texture;
	Common::String _file;
	// vladimir (200605): the alpha of the texture is scaled from a copy of its alpha (+56, +60, +68)
	int _dynAlpha = 0;
	float _alpha = 1.0f;
	DxTexturePtr _alphaCopy;
	// CDxPhase_setAlpha (468AC0)
	int setAlpha(float alpha);
	// CDxPhase_loadTexture (45F140), draw (45F310), drawStretched (45F4E0), release (45F6E0)
	bool loadTexture(const Common::String &file);
	void draw(float x, float y);
	void drawStretched(const WinRect &rect, bool stretchX, bool stretchY);
	void release();
	virtual int serialize(GameVar *node, int save, int flag); // CDxPhase_vf5 (45F010)
	virtual int ensureTexture(); // CDxPhase_vf6 (45F700)
};
// ---- end CDxPhase ----

// ---- CDxMovement ----
// base CStaticGameObject, size 0x34, vtable 0x4f7678, create 0x45f720
class CDxMovement : public CStaticGameObject {
	LP_RUNTIME_CLASS()
public:
	CDxMovement();
	~CDxMovement();
	Common::Array<CDxPhase *> _phases; // +24
	int _loopDelay = 0;
	int _curPhase = 0;
	int _timer = 0;
	float _alpha = 1.0f; // +52 (200605)
	// CDxMovement_setAlpha (469310)
	int setAlpha(float alpha);
	// CDxMovement_clearPhases (45FB50) .. copyFrom (45FC80)
	void clearPhases();
	void draw(const WinPoint *offset);
	void drawStretched(const WinRect &rect, bool stretchX, bool stretchY);
	void advance(int ms);
	void copyFrom(const CDxMovement &src);
	virtual int serialize(GameVar *node, int save, int flag); // CDxMovement_vf5 (45F8A0)
	virtual int ensureTextures(); // CDxMovement_vf6 (45FE80)
};
// ---- end CDxMovement ----

// ---- CMovingPicture ----
// base CAwPicture, size 0x178, vtable 0x4f76a8, create 0x45fec0
class CMovingPicture : public CAwPicture {
	LP_RUNTIME_CLASS()
public:
	// Members
	CMovingPicture();
	CMovingPicture(const CFloatPoint &speed, const Common::Point &position);
	~CMovingPicture();
	CFloatPoint _speed; // +336
	int _posX = 0; // +368
	int _posY = 0;
	virtual int serialize(GameVar *node, int save, int flag); // CMovingPicture_vf5 (4601A0)
	virtual int update(int ms); // CMovingPicture_vf8 (4600F0)
	virtual int postLoad(); // CMovingPicture_vf13 (460270)
};
// ---- end CMovingPicture ----

// ---- CBeam ----
// base CVisibleObject, size 0x140, vtable 0x4f76f4, create 0x4602b0
class CBeam : public CVisibleObject {
	LP_RUNTIME_CLASS()
public:
	CBeam();
	~CBeam();
	CBeam(const CBeam &src);
	// Members
	int _n280 = 0;
	Common::String _file; // +284
	DxTexturePtr _texture; // +292
	int _time = 0; // +296
	float _alpha = 1.0f; // +300
	DxTexturePtr _alphaCopy; // +304
	int _queueId = 0; // +308
	int _idCycledSnd = 0; // +312
	// CBeam_loadTexture (460860), createAlphaCopy (460780) .. runQueue (460CA0)
	bool loadTexture();
	void createAlphaCopy();
	void applyAlpha(float alpha);
	bool startSound(int soundId, int flag);
	bool runQueue();
	virtual int serialize(GameVar *node, int save, int flag); // CBeam_vf5 (4605A0)
	virtual int update(int ms); // CBeam_vf8 (460940)
	virtual int postLoad(); // CBeam_vf13 (460640)
	virtual int load(); // CBeam_vf16 (460740)
	virtual int unload(); // CBeam_vf17 (460820)
	virtual int draw(void *screen, const WinPoint *offset); // CBeam_vf18 (4606A0)
	virtual int buildQuad(float x, float y); // nullsub_12 (489DD0)
	virtual int updateAlpha(); // CBeam_vf20 (4609F0)
};
// ---- end CBeam ----

// ---- CBlinkingPicture ----
// base CBeam, size 0x158, vtable 0x4f7748, create 0x460cc0
class CBlinkingPicture : public CBeam {
	LP_RUNTIME_CLASS()
public:
	CBlinkingPicture();
	~CBlinkingPicture();
	// Members
	float _maxAlpha = 1.0f; // +320
	float _minAlpha = 0.5f;
	float _stepAlpha = 0.05f;
	int _blinkFreq = 1;
	int _rising = 0; // +336
	// CBlinkingPicture_isStatic (461140), setDefaults (461190)
	bool isStatic() const;
	void setDefaults();
	virtual int serialize(GameVar *node, int save, int flag); // CBlinkingPicture_vf5 (460DD0)
	virtual int buildQuad(float x, float y); // CBlinkingPicture_vf19 (460EF0)
	virtual int updateAlpha(); // CBlinkingPicture_vf20 (4610A0)
};
// ---- end CBlinkingPicture ----

// ---- CFader ----
// base CAwDynamicDxPicture, size 0x158, vtable 0x4f779c, create 0x4611d0
class CFader : public CAwDynamicDxPicture {
	LP_RUNTIME_CLASS()
public:
	// Members
	CFader();
	CFader(int width, int height, uint32 color, byte target, int step, int delay);
	byte _targetAlpha = 0; // +328
	byte _curAlpha = 0;
	int _step = 0;
	int _delay = 0;
	int _timer = 0;
	virtual int update(int ms); // CFader_vf8 (461330)
};
// ---- end CFader ----

// ---- CDxAnimatedObject ----
// base CVisibleObject, size 0x150, vtable 0x4f783c, create 0x4620e0
class CDxAnimatedObject : public CVisibleObject {
	LP_RUNTIME_CLASS()
public:
	CDxAnimatedObject();
	~CDxAnimatedObject();
	// Members
	CDxMovement _movement; // +280
	int _dxAniFlags = 19; // +332
	// 200605: CDxAnimatedObject_start (477560), stop (4775B0), setAlpha (4775D0)
	int start(int loop);
	void stop();
	int setAlpha(float alpha);
	void assign(const CDxAnimatedObject &src);
	virtual int serialize(GameVar *node, int save, int flag); // CDxAnimatedObject_vf5 (462250)
	virtual int update(int ms); // CDxAnimatedObject_vf8 (462360)
	virtual int load(); // CDxAnimatedObject_vf16 (4622C0)
	virtual int unload(); // CDxAnimatedObject_vf17 (462350)
	virtual int draw(void *screen, const WinPoint *offset); // CDxAnimatedObject_vf18 (4623B0)
};
// ---- end CDxAnimatedObject ----


// ---- CAwAniPickable ----
// base CAwPickable, size 0x2C8, vtable 0x4f74ec, create 0x45b4c0
class CAwAniPickable : public CAwPickable {
	LP_RUNTIME_CLASS()
public:
	CDxAnimatedObject _dxAni; // +376

	CAwAniPickable();
	CAwAniPickable(const CAwAniPickable &src);
	~CAwAniPickable();

	virtual int serialize(GameVar *node, int save, int flag); // CAwAniPickable_vf5 (45B6E0)
	virtual int update(int ms); // CAwAniPickable_vf8 (45B7B0)
	virtual CGameObject *clone(); // CAwAniPickable_clone (45B5A0)
	virtual int load(); // CAwAniPickable_vf16 (45B7E0)
	virtual int unload(); // CAwAniPickable_vf17 (45B920)
	virtual int draw(void *screen, const WinPoint *offset); // CAwAniPickable_vf18 (45B940)
};
// ---- end CAwAniPickable ----
// ---- CMovingAni ----
// base CAnimatedObject, size 0x168, vtable 0x4f78b0, create 0x462550
class CMovingAni : public CAnimatedObject {
	LP_RUNTIME_CLASS()
public:
	CMovingAni();
	~CMovingAni();
	CMovingAni(const CMovingAni &src);
	// Members
	CFloatPoint _speed; // +328
	virtual int serialize(GameVar *node, int save, int flag); // CMovingAni_vf5 (462730)
	virtual int update(int ms); // CMovingAni_vf8 (462800)
	virtual int debugDraw(void *screen, WinPoint *offset); // CMovingAni_vf9 (4628E0)
};
// ---- end CMovingAni ----

// ---- CFish ----
// base CMovingAni, size 0x190, vtable 0x4f7904, create 0x462970
class CFish : public CMovingAni {
	LP_RUNTIME_CLASS()
public:
	CFish();
	CFish(const CFish &src);
	// Members
	Common::Array<int> _movementIds; // +360
	int _currentDelay = 0; // +380
	int _fishFlags = 0;
	int _targetX = 0; // +388
	int _targetY = 0;
	// CFish_resetDelay (463030), setTarget (4632B0), isActive (463440)
	void resetDelay();
	void setTarget(const Common::Point &target, int divisor);
	bool isActive() const;
	virtual int serialize(GameVar *node, int save, int flag); // CFish_vf5 (462D10)
	virtual int update(int ms); // CFish_vf8 (463070)
	virtual int debugDraw(void *screen, WinPoint *offset); // CFish_vf9 (463190)
	virtual int postLoad(); // CFish_vf13 (463010)
};
// ---- end CFish ----

// ---- CPathItem ----
// base CPhysicalObject, size 0x1F8, vtable 0x4f7a98, create 0x4694b0
class CPathItem : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	CGameObject *_occupied = nullptr;	// +472: the occupant (a 32 bit slot in the exe)
	int _justLeaved = 0;		// +476: m_bJustLeaved
	int _idSnchPathItem = 0;	// +480: m_nIdSnchPathItem
	int _delay = 0;			// +484: m_nDelay
	int _delayBeforeLeave = 0;	// +488: m_nDelayBeforeLeave
	int _canLeave = 0;		// +492: m_bCanLeave
	int _pathItemFlags = 0;		// +496: m_dwPathItemFlags

	CPathItem();
	CGameObject *setOccupied(CGameObject *occupied);	// CPathItem_setOccupied (469890)
	int onLeave(int a1);		// CPathItem_onLeave (4698C0)
	int isLeaveAllowed(int a1);	// CPathItem_isLeaveAllowed (4698F0)
	bool isBusy() const;		// CPathItem_isBusy (469950)
	bool isReady() const;		// CPathItem_isReady (469990)
	void setCanLeave();		// CPathItem_setCanLeave (4699E0)

	virtual int serialize(GameVar *node, int save, int flag); // CPathItem_vf5 (469680)
	virtual int update(int ms); // CPathItem_vf8 (4699B0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CPathItem_vf9 (469810)
	virtual CGameObject *clone(); // CPathItem_clone (469580)
};
// ---- end CPathItem ----

// ---- CMovementId ----
// base CSerializable, size 0xC, vtable 0x4f7b0c, create 0x4699f0
class CMovementId : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	int _idName = 0;	// +4: m_nIdName
	int _id = 0;		// +8: m_nId

	CMovementId();
	virtual int serialize(GameVar *node, int save, int flag); // CMovementId_vf5 (469B00)
};
// ---- end CMovementId ----

// ---- CWalkerEnemy ----
// base CCharacter, size 0x290, vtable 0x4f7b24, create 0x469b90
class CWalkerEnemy : public CCharacter {
	LP_RUNTIME_CLASS()
public:
	int _delay = 0;			// +624
	int _enemyFlags = 5;			// +628
	CGameObject *_limit1 = nullptr;	// +632
	CGameObject *_limit2 = nullptr;	// +636
	CGameObject *_target = nullptr;	// +640
	int _idItem1 = 0;			// +644
	int _idItem2 = 0;			// +648
	int _attackDelayMax = 0;			// +652

	CWalkerEnemy();					// CWalkerEnemy_ctor (469C20)
	bool isObstacleAhead();				// CWalkerEnemy_isObstacleAhead (46A490)
	CGameObject *findTargetInFront();		// CWalkerEnemy_findTargetInFront (46A620)

	virtual int serialize(GameVar *node, int save, int flag); // CWalkerEnemy_vf5 (469CA0)
	virtual int handleMessage(Command *cmd, int parId); // CWalkerEnemy_vf6 (469E00)
	virtual int update(int ms); // CWalkerEnemy_vf8 (469E30)
	virtual int debugDraw(void *screen, WinPoint *offset); // CWalkerEnemy_vf9 (46A3D0)
	virtual int postLoad(); // CWalkerEnemy_vf13 (46A2E0)
	virtual int afterMove(int ms); // CWalkerEnemy_vf23 (46A150)
	virtual int takeDamage(int damage, int type); // CWalkerEnemy_vf26 (46A560)
};
// ---- end CWalkerEnemy ----

// ---- CDialogSequence ----
// base CSerializable, size 0x24, vtable 0x4f7d1c, create 0x46da90
class CDialogSequence : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	int _playing = 0;		// +4 (byte): 0 idle, 1 playing, 2 finished
	CCharacter *_speaker = nullptr;	// +8
	Common::Array<int> _dialogPartIds; // +16: m_aDialogPartIds
	int _index = 0;			// +32

	void reset();			// CDialogSequence_reset (46DDF0)
	void playNext();		// CDialogSequence_playNext (46DE00)
	void skip();			// CDialogSequence_skip (46DEB0)
	void update();			// CDialogSequence_update (46DED0)

	virtual int serialize(GameVar *node, int save, int flag); // CDialogSequence_vf5 (46DBA0)
};
// ---- end CDialogSequence ----

// ---- CActiveZone ----
// base CPhysicalObject, size 0x1E0, vtable 0x4f7e28, create 0x46fca0
class CActiveZone : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _idButton = 0;		// +472
	CGameObject *_button = nullptr;	// +476

	CActiveZone();			// CActiveZone_ctor (46FD30)

	virtual int serialize(GameVar *node, int save, int flag); // CActiveZone_vf5 (46FE70)
	virtual int handleMessage(Command *cmd, int parId); // CActiveZone_vf6 (46FEE0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CActiveZone_vf9 (46FF40)
	virtual CGameObject *clone(); // CActiveZone_clone (46FDA0)
};
// ---- end CActiveZone ----

// ---- CPassiveEnemyBase ----
// base CPhysicalObject, size 0x1F8, vtable 0x4f7f18, create 0x4708f0
class CPassiveEnemyBase : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _idMoveShoot = 0;		// +472
	int _attackDelayMax = 0;		// +476
	int _delay = 0;		// +480
	int _bullStartX = 0;		// +484
	int _bullStartY = 0;		// +488
	int _shooting = 0;		// +492
	int _enemyFlags = 6;		// +496: 1 active, 2 pending, 4 counting, 8 always

	CPassiveEnemyBase();	// CPassiveEnemyBase_ctor (470980)

	void trigger();	// QueryDlg_getRetVal (471330): _delay = 1

	virtual int serialize(GameVar *node, int save, int flag); // CPassiveEnemyBase_vf5 (470AE0)
	virtual int handleMessage(Command *cmd, int parId); // CPassiveEnemyBase_vf6 (470E50)
	virtual int update(int ms); // CPassiveEnemyBase_vf8 (470D10)
	virtual int debugDraw(void *screen, WinPoint *offset); // CPassiveEnemyBase_vf9 (470C90)
	virtual CGameObject *clone(); // CPassiveEnemyBase_clone (4709E0)
	virtual int activate(int invId); // CPassiveEnemyBase_vf21 (470E90)
	virtual int fire(); // nullsub_2 (403E10)
};
// ---- end CPassiveEnemyBase ----

// ---- CPassiveEnemy ----
// base CPassiveEnemyBase, size 0x3F8, vtable 0x4f7f90, create 0x470f10
class CPassiveEnemy : public CPassiveEnemyBase {
	LP_RUNTIME_CLASS()
public:
	CBullet _bullet;	// +504: the template of the shots

	CPassiveEnemy();	// CPassiveEnemy_ctor (470FA0)
	CPassiveEnemy(const CPassiveEnemy &src);	// CPassiveEnemy_copyCtor (471090)

	void postShotMessage();	// CPassiveEnemy_postShotMessage (471340)

	virtual int serialize(GameVar *node, int save, int flag); // CPassiveEnemy_vf5 (471160)
	virtual CGameObject *clone(); // CPassiveEnemy_clone (471010)
	virtual int fire(); // CPassiveEnemy_vf29 (471230)
};
// ---- end CPassiveEnemy ----

// ---- CAwDelayDoor ----
// base CAwDoor, size 0x210, vtable 0x4f807c, create 0x471910
class CAwDelayDoor : public CAwDoor {
	LP_RUNTIME_CLASS()
public:
	int _workingDelay = 0;	// +512
	int _delay = 0;		// +516
	int _toggles = 0;		// +520

	virtual int serialize(GameVar *node, int save, int flag); // CAwDelayDoor_vf5 (471AA0)
	virtual int handleMessage(Command *cmd, int parId); // CAwDelayDoor_vf6 (471B10)
	virtual int update(int ms); // CAwDelayDoor_vf8 (471B60)
	virtual CGameObject *clone(); // CAwDelayDoor_clone (4719D0)
};
// ---- end CAwDelayDoor ----

// ---- CProximityTrigger ----
// base CGameObject, size 0x168, vtable 0x4f80f0, create 0x471bc0
class CProximityTrigger : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	Common::String _objectClass;	// +272
	int _maxActivations = 0;	// +280
	int _activationsLeft = 0;	// +284
	Command _event;		// +288

	// CProximityTrigger_fire (471F00)
	void fire(CGameObject *object);

	virtual int serialize(GameVar *node, int save, int flag); // CProximityTrigger_vf5 (471D60)
	virtual int update(int ms); // CProximityTrigger_vf8 (471EA0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CHeroTrigger_vf9 (472390)
};
// ---- end CProximityTrigger ----

// ---- CSpawner ----
// base CGameObject, size 0x128, vtable 0x4f81b8, create 0x472800
class CSpawner : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	int _spawnFlags = 0;		// +272
	int _idSrcObject = 0;		// +276
	int _idSrcScene = 0;		// +280
	int _maxSpawns = 0;		// +284
	int _spawnsLeft = 0;		// +288
	int _heroFlags = 0;		// +292

	// CSpawner_spawn (472B30), CSpawner_findOrAddSource (472C20)
	void spawn();
	void findOrAddSource();

	virtual int serialize(GameVar *node, int save, int flag); // CSpawner_vf5 (472900)
	virtual int debugDraw(void *screen, WinPoint *offset); // CSpawner_vf9 (472A60)
	virtual int postLoad(); // CSpawner_vf13 (472CD0)
};
// ---- end CSpawner ----

// ---- CAwContactKiller ----
// base CPhysicalObject, size 0x1F0, vtable 0x4f81f8, create 0x472cf0
class CAwContactKiller : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _attackHitpoints = 0;	// +472
	int _attackDelayMax = 0;		// +476
	int _attackType = 2;		// +488
	int _idCycledSnd = 0;		// +492

	CAwContactKiller();	// CAwContactKiller_ctor (472D70)

	virtual int serialize(GameVar *node, int save, int flag); // CAwContactKiller_vf5 (472DF0)
	virtual int postLoad(); // CAwContactKiller_vf13 (472F70)
	virtual int restartSound(); // CAwContactKiller_vf15 (472FA0)
	virtual int attachBody(PhysWorld *world); // CAwContactKiller_vf22 (472F10)
	virtual int onContact(CCollision *info); // CAwContactKiller_vf24 (472F40)
};
// ---- end CAwContactKiller ----

// ---- CAwBalance ----
// base CPhysicalObject, size 0x4E0, vtable 0x4f82e8, create 0x473290
class CAwBalance : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _idLeftPlatform = 0;		// +472
	int _idRightPlatform = 0;		// +476
	int _idLever = 0;			// +480
	int _idLeft = 0;			// +484
	int _idRight = 0;			// +488
	CPhysicalObject *_leftPlatform = nullptr;	// +492
	CPhysicalObject *_rightPlatform = nullptr;	// +496
	CPhysicalObject *_lever = nullptr;		// +500
	CPhysicalObject *_left = nullptr;		// +504
	CPhysicalObject *_right = nullptr;		// +508
	int _centerY = 0;			// +512
	int _leftDelta = 0;			// +516
	int _rightDelta = 0;			// +520
	float _balanceFriction = 0.0f;	// +524
	float _k = 0.0f;			// +528
	float _mass = 0.0f;			// +532
	float _minSpeed = 0.0f;		// +536
	float _stopERP = 0.0f;		// +540
	float _stopCFM = 0.0f;		// +544
	int _sliderParamsUsed = 0;		// +548
	CAnimatedObject _blLight;		// +552
	CAnimatedObject _arrow;		// +880
	Common::Array<CSerializable *> _lamps;	// +1208: the CObArray of lamps (data +1212, count +1216)
	int _balanceFlags = 0;		// +1228
	int _litLamps = 0;			// +1232
	PhysJoint *_leftSlider = nullptr;	// +1236
	int _idSnd = 0;			// +1240

	void dampPlatform(CPhysicalObject *platform);	// CAwBalance_dampPlatform (473DD0)
	void updateSound();				// CAwBalance_updateSound (473E50)
	void setPlatformMass(PhysBody *body);		// CAwBalance_setPlatformMass (473F00)
	void setJointParams(PhysJoint *joint);		// CAwBalance_setJointParams (473F90)
	void updateLeverFrame();			// CAwBalance_updateLeverFrame (4747D0)
	void updateContacts();				// CAwBalance_updateContacts (474810)

	virtual int serialize(GameVar *node, int save, int flag); // CAwBalance_vf5 (473520)
	virtual int update(int ms); // CAwBalance_vf8 (473C90)
	virtual int debugDraw(void *screen, WinPoint *offset); // CAwBalance_vf9 (474620)
	virtual int postLoad(); // CAwBalance_vf13 (473FE0)
	virtual int load(); // CAwBalance_vf16 (4746A0)
	virtual int unload(); // CAwBalance_vf17 (474700)
	virtual int draw(void *screen, const WinPoint *offset); // CAwBalance_vf18 (474750)
	virtual int afterMove(int ms); // CAwBalance_vf23 (473EC0)
};
// ---- end CAwBalance ----

// ---- CAwBridge ----
// base CAwButton, size 0x250, vtable 0x4f8390, create 0x4748d0
class CAwBridge : public CAwButton {
	LP_RUNTIME_CLASS()
public:
	int _idHor = 0;			// +584
	CGameObject *_hor = nullptr;		// +588

	CAwBridge();				// CAwBridge_ctor (474960)

	virtual int serialize(GameVar *node, int save, int flag); // CAwBridge_vf5 (4749C0)
	virtual int handleMessage(Command *cmd, int parId); // CAwBridge_vf6 (474A30)
	virtual int activate(int invId); // CAwBridge_vf21 (474A60)
};
// ---- end CAwBridge ----

// ---- CAwCylinderKiller ----
// base CAwContactKiller, size 0x1F0, vtable 0x4f8404, create 0x474af0
class CAwCylinderKiller : public CAwContactKiller {
	LP_RUNTIME_CLASS()
public:
	CAwCylinderKiller();	// CAwCylinderKiller_ctor (474B80)

	virtual int attachBody(PhysWorld *world); // CAwCylinderKiller_vf22 (474BD0)
};
// ---- end CAwCylinderKiller ----

// ---- CSwPool ----
// base CPhysicalObject, size 0x3D8, vtable 0x4f8478, create 0x474fa0
class CSwPool : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	// Members
	CSwPool();
	~CSwPool();
	int _maxDepth = 0; // +472
	int _minDepth = 0;
	float _fillingSpeed = 0.0f;
	int _attackHitpoints = 0; // +484
	int _attackDelayMax = 0;
	int _attackTimer = 0; // +492
	int _idSwimmingWall = 0; // +496
	int _swPoolFlags = 1; // +500
	Common::Array<int> _idPlatforms; // +504
	Common::String _file; // +524
	DxTexturePtr _texture; // +532
	int _idUp = 0; // +536
	int _idDown = 0;
	CGameObject *_child = nullptr; // +544
	CGameObject *_child2 = nullptr; // +548
	CFish _fishRef; // +552
	int _numFishes = 0; // +952
	int _minTimeCross = 0;
	int _maxTimeCross = 0;
	Common::Array<CFish *> _fishes; // +964
	// CSwPool_randomPointInWater (475920) .. syncChild (4765D0)
	WinPoint randomPointInWater();
	void steerFish(int index);
	void drawQuad(float x, float y);
	void setFlags(int flags);
	void syncChild();
	void updateGeom();			// CSwPool_updateGeom (475DC0)
	virtual int serialize(GameVar *node, int save, int flag); // CSwPool_vf5 (475290)
	virtual int handleMessage(Command *cmd, int parId); // CSwPool_vf6 (4758E0)
	virtual int update(int ms); // CSwPool_vf8 (475A80)
	virtual int debugDraw(void *screen, WinPoint *offset); // CSwPool_vf9 (476540)
	virtual int postLoad(); // CSwPool_vf13 (475FC0)
	virtual int load(); // CSwPool_vf16 (476190)
	virtual int unload(); // CSwPool_vf17 (4761B0)
	virtual int draw(void *screen, const WinPoint *offset); // CSwPool_vf18 (476470)
	virtual int activate(int invId); // CSwPool_vf21 (475D10)
	virtual void *getGridRect(void *out); // CSwPool_vf28 (476140)
};
// ---- end CSwPool ----

// ---- CPump ----
// base CPhysicalObject, size 0x208, vtable 0x4f8500, create 0x476640
class CPump : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _idSwPool = 0;			// +472
	int _reverse = 0;			// +476
	Common::Array<CSerializable *> _moveIds;	// +480: the CObArray of CMovementId (data +484, count +488)
	int _curStateId = -1;			// +500
	int _idSndSwitching = 0;		// +504
	int _idSndCycledOut = 0;		// +508
	int _idSndCycledIn = 0;		// +512

	int getMoveId(int role, int reverse);	// CPump_getMoveId (476DA0)
	int nextState();			// CPump_nextState (476E70)
	void stepState();			// CPump_stepState (476EA0)

	virtual int serialize(GameVar *node, int save, int flag); // CPump_vf5 (476810)
	virtual int handleMessage(Command *cmd, int parId); // CPump_vf6 (476C70)
	virtual int update(int ms); // CPump_vf8 (476D50)
	virtual int postLoad(); // CPump_vf13 (476F20)
	virtual int activate(int invId); // CPump_vf21 (476CB0)
	virtual int onPush(int flags); // CPump_vf29 (476E30)
};
// ---- end CPump ----

// ---- CPumpEx ----
// base CPump, size 0x238, vtable 0x4f8578, create 0x476f80
class CPumpEx : public CPump {
	LP_RUNTIME_CLASS()
public:
	int _idSwPool2 = 0;				// +520
	Common::Array<CGameObject *> _effectedPumps;	// +524: the CObArray of the pumps (data +528, count +532)
	Common::Array<int> _idEffectedPumps;		// +544: the CArray of ids (data +548, count +552)

	virtual int serialize(GameVar *node, int save, int flag); // CPumpEx_vf5 (4770F0)
	virtual int postLoad(); // CPumpEx_vf13 (4773B0)
	virtual int activate(int invId); // CPumpEx_vf21 (4775A0)
	virtual int onPush(int flags); // CPumpEx_vf29 (477840)
};
// ---- end CPumpEx ----

// ---- CLift ----
// base CPhysicalObject, size 0x228, vtable 0x4f8604, create 0x477950
class CLift : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	double _floatForce = 0;				// +472
	Common::Array<CSerializable *> _pathItems;		// +480: CMovementId (role +4, id +8)
	Common::Array<CGameObject *> _items;			// +500: the scene objects, the last one is the current item
	int _liftFlags = 0;					// +520
	PhysJoint *_slider = nullptr;				// +524
	int _baseY = 0;					// +528
	int _curItem = 0;					// +532
	int _idStartSnd = 0;					// +536
	int _idCycledSnd = 0;					// +540
	int _idStopSnd = 0;					// +544

	CLift();						// CLift_ctor (4779E0)

	// CLift_checkArrived (478470), getPathItem (478590), nextStopUp (4785D0), nextStopDown (478640)
	void checkArrived();
	CGameObject *getPathItem(int role);
	CGameObject *nextStopUp();
	CGameObject *nextStopDown();
	// CLift_startUp (4786B0), startDown (478750), stop (4787F0), startToItem1 (478860)
	void startUp();
	void startDown();
	void stop();
	void startToItem1();
	// CLift_hasObjectAbove (4788F0), CLift_getHeroOnLift (478940)
	bool hasObjectAbove();
	bool getHeroOnLift();
	// the current stop: the last item of _items
	CGameObject *&currentItem();

	virtual int serialize(GameVar *node, int save, int flag); // CLift_vf5 (477B70)
	virtual int debugDraw(void *screen, WinPoint *offset); // CLift_vf9 (4782F0)
	virtual int postLoad(); // CLift_vf13 (477F30)
	virtual int restartSound(); // CLift_vf15 (478130)
	virtual int afterMove(int ms); // CLift_vf23 (478160)
};
// ---- end CLift ----

// ---- CControlledLift ----
// base CLift, size 0x228, vtable 0x4f8678, create 0x4789c0
class CControlledLift : public CLift {
	LP_RUNTIME_CLASS()
public:
	virtual int serialize(GameVar *node, int save, int flag); // CControlledLift_vf5 (478AA0)
	virtual int handleMessage(Command *cmd, int parId); // CWaitedLift_vf6 (479350)
	virtual int update(int ms); // CControlledLift_vf8 (478AC0)
};
// ---- end CControlledLift ----

// ---- CAutoLift ----
// base CLift, size 0x228, vtable 0x4f86ec, create 0x478b30
class CAutoLift : public CLift {
	LP_RUNTIME_CLASS()
public:
	virtual int serialize(GameVar *node, int save, int flag); // CAutoLift_vf5 (478C10)
	virtual int handleMessage(Command *cmd, int parId); // CAutoLift_vf6 (478D20)
	virtual int update(int ms); // CAutoLift_vf8 (478C80)
};
// ---- end CAutoLift ----

// ---- CAutoReturnedLift ----
// base CLift, size 0x230, vtable 0x4f8760, create 0x478dc0
class CAutoReturnedLift : public CLift {
	LP_RUNTIME_CLASS()
public:
	int _nameRetItem = -1;	// +552

	virtual int serialize(GameVar *node, int save, int flag); // CAutoReturnedLift_vf5 (478EA0)
	virtual int handleMessage(Command *cmd, int parId); // CWaitedLift_vf6 (479350)
	virtual int update(int ms); // CAutoReturnedLift_vf8 (478F10)
};
// ---- end CAutoReturnedLift ----

// ---- CEmptyReturnedLift ----
// base CLift, size 0x228, vtable 0x4f87d4, create 0x479020
class CEmptyReturnedLift : public CLift {
	LP_RUNTIME_CLASS()
public:
	virtual int handleMessage(Command *cmd, int parId); // CWaitedLift_vf6 (479350)
	virtual int update(int ms); // CEmptyReturnedLift_vf8 (4790E0)
};
// ---- end CEmptyReturnedLift ----

// ---- CWaitedLift ----
// base CLift, size 0x228, vtable 0x4f8848, create 0x479190
class CWaitedLift : public CLift {
	LP_RUNTIME_CLASS()
public:
	CWaitedLift();	// CWaitedLift_ctor (479220)

	virtual int serialize(GameVar *node, int save, int flag); // CControlledLift_vf5 (478AA0)
	virtual int handleMessage(Command *cmd, int parId); // CWaitedLift_vf6 (479350)
	virtual int update(int ms); // CWaitedLift_vf8 (479270)
};
// ---- end CWaitedLift ----

// ---- CKillingBeam ----
// base CBeam, size 0x198, vtable 0x4f88bc, create 0x4793b0
class CKillingBeam : public CBeam {
	LP_RUNTIME_CLASS()
public:
	// Members
	CKillingBeam();
	~CKillingBeam();
	int _delayOn = 0; // +320
	int _delayOff = 0;
	int _delayStart = 0;
	int _curDelay = 0; // +332
	int _idBeamEnd = 0;
	Texture *_end = nullptr; // +340 the picture of the two ends
	int _end1X = 0; // +344
	int _end1Y = 0;
	int _end2X = 0;
	int _end2Y = 0;
	int _fireTimer = 0; // +360
	int _idFire = 0;
	AniObject *_fire = nullptr; // +368
	int _fireStartX = 0; // +372
	int _fireStartY = 0;
	int _fireEndX = 0;
	int _fireEndY = 0;
	int _fireX = 0; // +388
	int _fireY = 0;
	int _idStartingSnd = 0; // +396
	int _idEndSnd = 0;
	// CKillingBeam_createEnd (479EA0) .. updateFire (47A4F0)
	void createEnd();
	void createFire();
	void drawEnd(const WinPoint *offset);
	void drawFire(const WinPoint *offset);
	void updateFire(int ms);
	virtual int serialize(GameVar *node, int save, int flag); // CKillingBeam_vf5 (479570)
	virtual int handleMessage(Command *cmd, int parId); // CKillingBeam_vf6 (4798E0)
	virtual int update(int ms); // CKillingBeam_vf8 (4797E0)
	virtual int debugDraw(void *screen, WinPoint *offset); // CKillingBeam_vf9 (479A80)
	virtual int postLoad(); // CKillingBeam_vf13 (479770)
	virtual int restartSound(); // CKillingBeam_vf15 (4797B0)
	virtual int load(); // CKillingBeam_vf16 (4799F0)
	virtual int draw(void *screen, const WinPoint *offset); // CKillingBeam_vf18 (479A30)
	virtual int buildQuad(float x, float y); // CKillingBeam_vf19 (479B90)
	virtual int toggle(int flag); // CKillingBeam_vf21 (479940)
};
// ---- end CKillingBeam ----

// ---- CSignalBeam ----
// base CBeam, size 0x170, vtable 0x4f892c, create 0x47a640
class CSignalBeam : public CBeam {
	LP_RUNTIME_CLASS()
public:
	// Members
	CSignalBeam();
	CSignalBeam(const CSignalBeam &src);
	~CSignalBeam();
	int _stepX = 0; // +320
	int _stepY = 0;
	int _maxLength = 300; // +328
	int _hitId = 0; // +332
	CGameObject *_hit = nullptr; // +336
	CBeamReflector *_reflector = nullptr; // +340 the reflector that made the beam
	CSignalBeam *_child = nullptr; // +344
	int _curX = 0; // +348
	int _curY = 0;
	int _startX = 0; // +356
	int _startY = 0;
	int _collideBits = -1025; // +364
	// CSignalBeam_retrace (47A950), trace (47A9F0), removeChain (47B0D0), clearChain (47B1B0)
	void retrace();
	void trace(int post);
	void removeChain(int post);
	void clearChain(int post);
	virtual int serialize(GameVar *node, int save, int flag); // CSignalBeam_vf5 (47A7D0)
	virtual int handleMessage(Command *cmd, int parId); // CSignalBeam_vf6 (47A990)
	virtual int update(int ms); // CSignalBeam_vf8 (47A930)
	virtual int debugDraw(void *screen, WinPoint *offset); // CSignalBeam_vf9 (47AC70)
	virtual int postLoad(); // CSignalBeam_vf13 (47B060)
	virtual int buildQuad(float x, float y); // CSignalBeam_vf19 (47AD60)
};
// ---- end CSignalBeam ----

// ---- CReflectorState ----
// base CSerializable, size 0x24, vtable 0x4f8984, create 0x47b1e0
class CReflectorState : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	// Members
	Common::Point _reflectFromLeft; // +4
	Common::Point _reflectFromRight;
	Common::Point _reflectFromTop;
	Common::Point _reflectFromBottom;
	// CReflectorState_reflect (47B530)
	Common::Point reflect(const Common::Point &direction) const;
	virtual int serialize(GameVar *node, int save, int flag); // CReflectorState_vf5 (47B2C0)
};
// ---- end CReflectorState ----

// ---- CBeamReflector ----
// base CPhysicalObject, size 0x218, vtable 0x4f899c, create 0x47b5d0
class CBeamReflector : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	// Members
	CBeamReflector();
	~CBeamReflector();
	Common::Array<CMovementId *> _moveIds; // +472
	Common::Array<CSignalBeam *> _hits; // +492
	Common::Array<CReflectorState *> _reflectorStates; // +512
	int _currentState = 0; // +532
	// CBeamReflector_addHit (47BDC0), removeHit (47BF40), reflectBeam (47BFB0)
	void addHit(CSignalBeam *beam);
	bool removeHit(CSignalBeam *beam);
	void reflectBeam(CSignalBeam *beam);
	virtual int serialize(GameVar *node, int save, int flag); // CBeamReflector_vf5 (47B830)
	virtual int handleMessage(Command *cmd, int parId); // CBeamReflector_vf6 (47BC90)
	virtual int update(int ms); // CBeamReflector_vf8 (47BC80)
	virtual int activate(int invId); // CBeamReflector_vf21 (47BD10)
};
// ---- end CBeamReflector ----

// ---- CBeamDetector ----
// base CPhysicalObject, size 0x270, vtable 0x4f8a38, create 0x47c0a0
class CBeamDetector : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	Command _cmdBeamStart;		// +472
	Command _cmdBeamStop;		// +544
	int _idMoveStart = 0;		// +616
	int _idMoveStop = 0;		// +620

	CBeamDetector();			// CBeamDetector_ctor (47C120)
	CBeamDetector(const CBeamDetector &src);	// CBeamDetector_copyCtor (47C220)

	virtual int serialize(GameVar *node, int save, int flag); // CBeamDetector_vf5 (47C340)
	virtual int handleMessage(Command *cmd, int parId); // CBeamDetector_vf6 (47C4F0)
	virtual CGameObject *clone(); // CBeamDetector_clone (47C1A0)
};
// ---- end CBeamDetector ----

// ---- CBeamDetectorEx ----
// base CBeamDetector, size 0x300, vtable 0x4f8aac, create 0x47c590
class CBeamDetectorEx : public CBeamDetector {
	LP_RUNTIME_CLASS()
public:
	Command _cmdBeamStartEx;	// +624
	Command _cmdBeamStopEx;	// +696

	CBeamDetectorEx();			// CBeamDetectorEx_ctor (47C630)
	CBeamDetectorEx(const CBeamDetectorEx &src);	// CBeamDetectorEx_copyCtor (47C730)

	virtual int serialize(GameVar *node, int save, int flag); // CBeamDetectorEx_vf5 (47C840)
	virtual int handleMessage(Command *cmd, int parId); // CBeamDetectorEx_vf6 (47C970)
	virtual CGameObject *clone(); // CBeamDetectorEx_clone (47C6B0)
};
// ---- end CBeamDetectorEx ----

// ---- CParticle ----
// base CVisibleObject, size 0x180, vtable 0x4f8b20, create 0x47ca50
class CParticle : public CVisibleObject {
	LP_RUNTIME_CLASS()
public:
	// Members
	CParticle();
	CParticle(const CParticle &src);
	~CParticle();
	CFloatPoint _speed; // +280
	int _life = 0; // +312
	int _particleFlags = 0;
	int _lifeMin = 0;
	int _lifeMax = 0;
	int _lifeLeft = 0; // +328
	CDxMovement _movement; // +332
	// CParticle_copyMovement (47D0B0), CParticle_getLife (47D160)
	void copyMovement(const CParticle &src);
	int getLife() const;
	virtual int serialize(GameVar *node, int save, int flag); // CParticle_vf5 (47CCB0)
	virtual int update(int ms); // CParticle_vf8 (47CF50)
	virtual int debugDraw(void *screen, WinPoint *offset); // CParticle_vf9 (47CE80)
	virtual int load(); // CParticle_vf16 (47D080)
	virtual int unload(); // CParticle_vf17 (47D0D0)
	virtual int draw(void *screen, const WinPoint *offset); // CParticle_vf18 (47CE30)
	virtual int restartLife(); // CParticle_vf19 (47D0E0)
};
// ---- end CParticle ----

// ---- CParticleSystem ----
// base CPhysicalObject, size 0x380, vtable 0x4f8b70, create 0x47d170
class CParticleSystem : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	// Members
	CParticleSystem();
	~CParticleSystem();
	double _generationFreq = 0.0; // +472
	int _timer = 0; // +480
	CParticle _particleRef; // +488
	Common::Array<CParticle *> _particles; // +872
	int _psysFlags = 0; // +892
	// CParticleSystem_clear (47DA10)
	void clear();
	virtual int serialize(GameVar *node, int save, int flag); // CParticleSystem_vf5 (47D340)
	virtual int handleMessage(Command *cmd, int parId); // CParticleSystem_vf6 (47DAC0)
	virtual int update(int ms); // CParticleSystem_vf8 (47D690)
	virtual int debugDraw(void *screen, WinPoint *offset); // CParticleSystem_vf9 (47D4F0)
	virtual int postLoad(); // CParticleSystem_vf13 (47DA90)
	virtual int load(); // CParticleSystem_vf16 (47DB20)
	virtual int unload(); // CParticleSystem_vf17 (47DB70)
	virtual int draw(void *screen, const WinPoint *offset); // CParticleSystem_vf18 (47D480)
	virtual int activate(int invId); // CParticleSystem_vf21 (47DAF0)
	virtual int afterMove(int ms); // CParticleSystem_vf23 (47D960)
};
// ---- end CParticleSystem ----

// ---- CMovingBlock ----
// base CFloatingPlatform, size 0x2C8, vtable 0x4f8bf8, create 0x47dbb0
class CMovingBlock : public CFloatingPlatform {
	LP_RUNTIME_CLASS()
public:
	PhysJoint *_slider = nullptr;		// +552
	PhysJointFeedback _feedback;		// +560
	int _contacts = 0;			// +688
	WinRect _moveRect;			// +692

	CMovingBlock();				// CMovingBlock_ctor (47DC50)

	// CMovingBlock_attachObject (47DF50), MovingBlock_pause (47E650), MovingBlock_resume (47E680)
	int attachObject(CGameObject *object);
	void pause();
	void resume();
	// MovingBlock_getItemDelta (47E750), MovingBlock_calcMoveRect (47E7F0)
	CFloatPoint getItemDelta();
	void calcMoveRect();

	virtual int update(int ms); // MovingBlock_update (47E400)
	virtual int debugDraw(void *screen, WinPoint *offset); // MovingBlock_drawDebug (47E9E0)
	virtual int postLoad(); // CMovingBlock_vf13 (47DCB0)
	virtual int activate(int invId); // MovingBlock_toggle (47EB90)
	virtual int attachBody(PhysWorld *world); // CMovingBlock_vf22 (47DEE0)
	virtual int afterMove(int ms); // CMovingBlock_vf23 (47E290)
	virtual int onContact(CCollision *info); // CMovingBlock_vf24 (47E120)
	virtual int nextItem(); // MovingBlock_nextItem (47E580)
	virtual int createLine(); // nullsub_1 (401A30)
	virtual int removeLine(); // nullsub_1 (401A30)
};
// ---- end CMovingBlock ----

// ---- CScrollBindingZone ----
// base CGameObject, size 0x118, vtable 0x4f8c78, create 0x47ebc0
class CScrollBindingZone : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	int _bindingX = 0;	// +272
	int _bindingY = 0;	// +276

	virtual int serialize(GameVar *node, int save, int flag); // ScrollBindingZone_serialize (47ECA0)
	virtual int debugDraw(void *screen, WinPoint *offset); // ScrollBindingZone_drawDebug (47ED70)
};
// ---- end CScrollBindingZone ----

// ---- CScrollBindingController ----
// base CGameObject, size 0x128, vtable 0x4f8cb8, create 0x47ee70
class CScrollBindingController : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	Common::Array<CSerializable *> _zones;	// +276: CScrollBindingZone

	virtual int serialize(GameVar *node, int save, int flag); // ScrollBindingController_serialize (47F010)
	virtual int update(int ms); // ScrollBindingController_update (47F2D0)
	virtual int debugDraw(void *screen, WinPoint *offset); // ScrollBindingController_drawDebug (47F390)
};
// ---- end CScrollBindingController ----

// ---- CSynchItemStore ----
// base CSerializable, size 0x30, vtable 0x4f8d84, create 0x47f6a0
class CSynchItemStore : public CSerializable {
	LP_RUNTIME_CLASS()
public:
	Common::Array<CSerializable *> _synItemIds;	// +4: CMovementId (id +8)
	Common::Array<CGameObject *> _items;		// +24: CPathItem
	int _currentSynch = 0;			// +44

	// SynchItemStore_nextItem (47FD00), getCurrentItem (47FD20), setCurrent (47FD30)
	void nextItem();
	CGameObject *getCurrentItem();
	int setCurrent(CGameObject *item);

	virtual int serialize(GameVar *node, int save, int flag); // SynchItemStore_serialize (47F860)
	virtual int resolveItems(); // SynchItemStore_resolveItems (47FB20)
};
// ---- end CSynchItemStore ----

// ---- CSynchronizer ----
// base CGameObject, size 0x128, vtable 0x4f8da0, create 0x47fd80
class CSynchronizer : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	Common::Array<CSerializable *> _synItems;	// +272: CSynchItemStore
	int _synchFlags = 0;				// +292

	virtual int serialize(GameVar *node, int save, int flag); // Synchronizer_serialize (47FF20)
	virtual int handleMessage(Command *cmd, int parId); // Synchronizer_onMessage (480430)
	virtual int update(int ms); // Synchronizer_update (480270)
	virtual int debugDraw(void *screen, WinPoint *offset); // Synchronizer_drawDebug (480300)
	virtual int postLoad(); // Synchronizer_postLoad (480230)
	virtual int toggle(int flag); // Synchronizer_toggle (480460)
};
// ---- end CSynchronizer ----

// ---- CSynchronizerEx ----
// base CSynchronizer (the ctor calls Synchronizer_ctorDefault), size 0x158, vtable 0x4f8df8
class CSynchronizerEx : public CSynchronizer {
	LP_RUNTIME_CLASS()
public:
	Common::Array<CGameObject *> _platforms;	// +296: CFloatingPlatform
	Common::Array<int> _idPlatforms;		// +316
	int _correctFlags = 0;			// +336

	// SynchronizerEx_platformsInPlace (480C10), SynchronizerEx_checkCorrectFlags (480C70)
	int platformsInPlace();
	void checkCorrectFlags(int flags);

	virtual int serialize(GameVar *node, int save, int flag); // SynchronizerEx_serialize (480640)
	virtual int handleMessage(Command *cmd, int parId); // SynchronizerEx_onMessage (480AF0)
	virtual int update(int ms); // SynchronizerEx_update (480B20)
	virtual int postLoad(); // SynchronizerEx_postLoad (480900)
};
// ---- end CSynchronizerEx ----

// ---- CFixedJoint ----
// base CGameObject, size 0x118, vtable 0x4f8e50, create 0x480d00
class CFixedJoint : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	int _firstObjId = 0;		// +272
	int _secondObjId = 0;		// +276

	virtual int serialize(GameVar *node, int save, int flag); // FixedJoint_serialize (480DE0)
	virtual int postLoad(); // FixedJoint_postLoad (480E80)
};
// ---- end CFixedJoint ----

// ---- CSliderJoint ----
// base CGameObject, size 0x120, vtable 0x4f8e90, create 0x480f10
class CSliderJoint : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	int _firstObjId = 0;		// +272
	int _secondObjId = 0;		// +276
	int _vertical = 0;		// +280

	virtual int serialize(GameVar *node, int save, int flag); // SliderJoint_serialize (480FF0)
	virtual int postLoad(); // SliderJoint_postLoad (4810D0)
};
// ---- end CSliderJoint ----

// ---- CTransporter ----
// base CPhysicalObject, size 0x240, vtable 0x4f8ed0, create 0x4811c0
class CTransporter : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	double _force = 0.0;				// +472
	WinRect _zone;				// +480: the belt zone above the object
	WinRect _put;				// +496
	Common::List<CMovingPicture *> _rollList;		// +512: the CPtrList of the rolls, the head is the last made
	int _idPlatform = 0;				// +540
	Common::Array<CSerializable *> _rolls;	// +548
	int _idCycledSnd = 0;				// +564
	int _active = 1;				// +568

	CTransporter();					// Transporter_ctorDefault (4812A0)
	CTransporter(const CTransporter &src);		// Transporter_ctorCopy (4813C0)

	virtual int serialize(GameVar *node, int save, int flag); // Transporter_serialize (481580)
	virtual int handleMessage(Command *cmd, int parId); // Transporter_onMessage (481EB0)
	virtual int update(int ms); // Transporter_update (481F20)
	virtual int debugDraw(void *screen, WinPoint *offset); // Transporter_drawDebug (481DB0)
	virtual int postLoad(); // Transporter_postLoad (481B00)
	virtual CGameObject *clone(); // Transporter_clone (481340)
	virtual int restartSound(); // Transporter_restartSound (481D80)
	virtual int load(); // Transporter_show (482070)
	virtual int unload(); // Transporter_hide (4820D0)
	virtual int draw(void *screen, const WinPoint *offset); // Transporter_draw (482120)
	virtual int afterMove(int ms); // Transporter_updateBounds (481A40)
};
// ---- end CTransporter ----

// ---- CBatut ----
// base CPhysicalObject, size 0x1E8, vtable 0x4f8f68, create 0x482180
class CBatut : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	double _speed = 0.0;		// +472
	int _idMovement = 0;		// +480

	virtual int serialize(GameVar *node, int save, int flag); // Batut_serialize (482310)
	virtual CGameObject *clone(); // Batut_clone (482240)
	virtual int onContact(CCollision *info); // Batut_onContact (4823B0)
};
// ---- end CBatut ----

// ---- CBouncingBullet ----
// base CBullet, size 0x210, vtable 0x4f8fdc, create 0x4824b0
class CBouncingBullet : public CBullet {
	LP_RUNTIME_CLASS()
public:
	int _idMoveReverse = 0;	// +512
	int _collided = 0;		// +516
	int _idLauncher = 0;		// +520

	virtual int serialize(GameVar *node, int save, int flag); // BouncingBullet_serialize (4825E0)
	virtual int update(int ms); // BouncingBullet_update (4829C0)
	virtual int postLoad(); // BouncingBullet_postLoad (4826C0)
	virtual int onContact(CCollision *info); // BouncingBullet_onContact (482730)
	virtual int isOutOfRange(); // BouncingBullet_returnFalse (4829F0)
};
// ---- end CBouncingBullet ----

// ---- CBouncingLauncher ----
// base CPhysicalObject, size 0x408, vtable 0x4f9058, create 0x482a00
class CBouncingLauncher : public CPassiveEnemyBase {
	LP_RUNTIME_CLASS()
public:
	CBouncingBullet _bullet;	// +504

	CBouncingLauncher();	// BouncingLauncher_ctorDefault (482A90)

	virtual int serialize(GameVar *node, int save, int flag); // BouncingLauncher_serialize (482B80)
	virtual int activate(int invId); // BouncingLauncher_start (482D60)
	virtual int fire(); // BouncingLauncher_fire (482C60)
};
// ---- end CBouncingLauncher ----

// ---- CMassiveBullet ----
// base CBullet, size 0x208, vtable 0x4f90d0, create 0x482d90
class CMassiveBullet : public CBullet {
	LP_RUNTIME_CLASS()
public:
	int _bulletFlags = 0;	// +512: 1 hits the ground, 2 turns into a static block, 4 falls fast
	int _sndPlays = 0;		// +516


	virtual int serialize(GameVar *node, int save, int flag); // MassiveBullet_serialize (482EB0)
	virtual int handleMessage(Command *cmd, int parId); // MassiveBullet_onMessage (483380)
	virtual int update(int ms); // MassiveBullet_update (4833B0)
	virtual int postLoad(); // MassiveBullet_postLoad (482F50)
	virtual int attachBody(PhysWorld *world); // MassiveBullet_attachBody (482F80)
	virtual int afterMove(int ms); // MassiveBullet_updateBounds (483290)
	virtual int onContact(CCollision *info); // MassiveBullet_onContact (483030)
	virtual int takeDamage(int damage, int type); // MassiveBullet_hit (483550)
};
// ---- end CMassiveBullet ----

// ---- CMassiveSource ----
// base CPassiveEnemyBase, size 0x410, vtable 0x4f9160, create 0x4835f0
class CMassiveSource : public CPassiveEnemyBase {
	LP_RUNTIME_CLASS()
public:
	CMassiveBullet _bullet;	// +504
	int _maxBulletsNum = -1;	// +1024
	int _curBulletsNum = 0;	// +1028
	int _idSnd = 0;		// +1032
	int _idNotify = 0;		// +1036

	CMassiveSource();	// MassiveSource_ctorDefault (483680)

	virtual int serialize(GameVar *node, int save, int flag); // MassiveSource_serialize (483780)
	virtual int handleMessage(Command *cmd, int parId); // MassiveSource_onMessage (483910)
	virtual int activate(int invId); // MassiveSource_start (483940)
	virtual int fire(); // MassiveSource_fire (483980)
};
// ---- end CMassiveSource ----

// ---- CContactDoor ----
// base CAwDoor, size 0x208, vtable 0x4f91d8, create 0x483b20
class CContactDoor : public CAwDoor {
	LP_RUNTIME_CLASS()
public:
	int _locked = 0;	// +512

	virtual int serialize(GameVar *node, int save, int flag); // ContactDoor_serialize (483C90)
	virtual int handleMessage(Command *cmd, int parId); // ContactDoor_onMessage (483D00)
	virtual int update(int ms); // ContactDoor_update (483DA0)
	virtual CGameObject *clone(); // ContactDoor_clone (483BD0)
	virtual int onContact(CCollision *info); // ContactDoor_onContact (483D50)
};
// ---- end CContactDoor ----

// ---- CDoorLamp ----
// base CAnimatedObject, size 0x168, vtable 0x4f924c, create 0x483e40
class CDoorLamp : public CAnimatedObject {
	LP_RUNTIME_CLASS()
public:
	// Members
	int _curPhaseNum = 0; // +328
	int _openedPhaseNum = 0;
	int _closedPhaseNum = 0;
	int _auto = 0;
	int _open = 0;
	int _delay = 0;
	int _maxDelay = 0;
	// DoorLamp_setOpened (4841B0), setClosed (4841E0), startAuto (484210)
	void setOpened();
	void setClosed();
	void startAuto();
	virtual int serialize(GameVar *node, int save, int flag); // DoorLamp_serialize (483F40)
	virtual int update(int ms); // DoorLamp_update (484130)
	virtual int postLoad(); // DoorLamp_postLoad (484100)
};
// ---- end CDoorLamp ----

// ---- CEater ----
// base CAwContactKiller, size 0x210, vtable 0x4f92a0, create 0x484230
class CEater : public CAwContactKiller {
	LP_RUNTIME_CLASS()
public:
	int _workZoneHeight = 0;	// +496
	float _desiredVel = 0.0f;	// +500
	WinRect _zone;		// +504
	int _active = 1;		// +520
	int _idSnd = 0;		// +524

	CEater();	// Eater_ctorDefault (484320)

	void calcZone();	// the zone rectangle of Eater_postLoad (4844B0)

	virtual int serialize(GameVar *node, int save, int flag); // Eater_serialize (4843A0)
	virtual int handleMessage(Command *cmd, int parId); // Eater_onMessage (484780)
	virtual int debugDraw(void *screen, WinPoint *offset); // Eater_drawDebug (484630)
	virtual int postLoad(); // Eater_postLoad (4844B0)
	virtual int afterMove(int ms); // Eater_updateBounds (484530)
	virtual int onContact(CCollision *info); // Eater_onContact (484750)
};
// ---- end CEater ----

// ---- CBubblePlatform ----
// base CLine, size 0x1F8, vtable 0x4f9390, create 0x484fa0
class CBubblePlatform : public CLine {
	LP_RUNTIME_CLASS()
public:
	PhysJoint *_slider = nullptr;	// +480
	int _timeLeft = 0;		// +484
	int _idSndCycled = 0;		// +488
	int _idSndStart = 0;		// +492
	int _idSndEnd = 0;		// +496

	virtual int serialize(GameVar *node, int save, int flag); // BubblePlatform_serialize (4850F0)
	virtual int update(int ms); // BubblePlatform_update (485310)
	virtual int postLoad(); // BubblePlatform_postLoad (4852A0)
	virtual int restartSound(); // BubblePlatform_restartSound (4852F0)
	virtual int attachBody(PhysWorld *world); // BubblePlatform_attachBody (485200)
};
// ---- end CBubblePlatform ----

// ---- CBubbleSource ----
// base CAnimatedObject, size 0x350, vtable 0x4f9404, create 0x485360
class CBubbleSource : public CAnimatedObject {
	LP_RUNTIME_CLASS()
public:
	CBubblePlatform _platform;	// +328
	int _maxDelay = 0;		// +832
	int _minDelay = 0;		// +836
	int _curDelay = 0;		// +840
	int _stateFlags = 1;		// +844

	virtual int serialize(GameVar *node, int save, int flag); // BubbleSource_serialize (4854E0)
	virtual int update(int ms); // BubbleSource_update (485690)
	virtual int debugDraw(void *screen, WinPoint *offset); // BubbleSource_drawDebug (4857B0)
};
// ---- end CBubbleSource ----

// ---- CSignalLamp ----
// base CAnimatedObject, size 0x150, vtable 0x4f9458, create 0x485840
class CSignalLamp : public CAnimatedObject {
	LP_RUNTIME_CLASS()
public:
	// Members
	int _active = 0; // +328
	virtual int serialize(GameVar *node, int save, int flag); // SignalLamp_serialize (485930)
	virtual int handleMessage(Command *cmd, int parId); // SignalLamp_onMessage (4859A0)
	virtual int postLoad(); // SignalLamp_postLoad (485A10)
	virtual int toggle(int flag); // SignalLamp_toggle (4859D0)
};
// ---- end CSignalLamp ----

// ---- CSignalLampEx ----
// base CSignalLamp, size 0x150, vtable 0x4f94b0, create 0x485a40
class CSignalLampEx : public CSignalLamp {
	LP_RUNTIME_CLASS()
public:
	virtual int handleMessage(Command *cmd, int parId); // SignalLampEx_onMessage (485B00)
};
// ---- end CSignalLampEx ----

// ---- CAwButtonHint ----
// base CAwButton, size 0x268, vtable 0x4f9508, create 0x485b60
class CAwButtonHint : public CAwButton {
	LP_RUNTIME_CLASS()
public:
	int _delay;            // +584
	Common::String _hintText; // +588: m_sHintText
	Common::Array<int> _actionIds; // +592 CDWordArray (data +596, count +600): m_aActionIds

	CAwButtonHint();
	CAwButtonHint(const CAwButtonHint &src);

	virtual int serialize(GameVar *node, int save, int flag); // AwButtonHint_serialize (485FB0)
	virtual int handleMessage(Command *cmd, int parId); // AwButtonHint_onMessage (486230)
	virtual int update(int ms); // AwButtonHint_update (485E30)
	virtual int postLoad(); // AwButtonHint_postLoad (486120)
	virtual CGameObject *clone(); // AwButtonHint_clone (485C90)
	virtual int activate(int invId); // AwButtonHint_press (4861D0)
};
// ---- end CAwButtonHint ----

// ---- CPoolBeam ----
// base CKillingBeam, size 0x198, vtable 0x4f957c, create 0x4862c0
class CPoolBeam : public CKillingBeam {
	LP_RUNTIME_CLASS()
public:
	virtual int update(int ms); // nullsub_5 (4516C0)
	virtual int toggle(int flag); // PoolBeam_toggle (4863B0)
};
// ---- end CPoolBeam ----

// ---- CMovingBlockSwitcher ----
// base CGameObject, size 0x140, vtable 0x4f95d4, create 0x4863e0
class CMovingBlockSwitcher : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	Common::Array<int> _idItems;			// +272
	Common::Array<CGameObject *> _items;		// +292: CPathItem
	int _switcherFlags = 1;			// +312

	virtual int serialize(GameVar *node, int save, int flag); // MovingBlockSwitcher_serialize (4865B0)
	virtual int handleMessage(Command *cmd, int parId); // MovingBlockSwitcher_onMessage (486A80)
	virtual int update(int ms); // MovingBlockSwitcher_update (486AD0)
	virtual int postLoad(); // MovingBlockSwitcher_postLoad (486870)
};
// ---- end CMovingBlockSwitcher ----

// ---- CPressPart ----
// base CPhysicalObject, size 0x1F8, vtable 0x4f9614, create 0x486bb0
class CPressPart : public CPhysicalObject {
	LP_RUNTIME_CLASS()
public:
	int _maxExtend = 0;		// +472
	float _velocity = 0.0f;	// +476
	int _rasedX = 0;		// +480
	float _sliderOfs = 0.0f;	// +484
	int _squeezedId = 0;		// +488: the object that touched the part this frame
	float _extendLength = 0.0f;	// +492
	PhysJoint *_slider = nullptr;	// +496
	int _idSnd = 0;		// +500

	void extend();			// PressPart_extend (486F70)
	void retract();			// PressPart_retract (486FC0)
	bool isExtended();		// PressPart_isExtended (487020)
	bool isRetracted();		// PressPart_isRetracted (487080)

	virtual int serialize(GameVar *node, int save, int flag); // PressPart_serialize (486CB0)
	virtual int update(int ms); // PressPart_update (4871A0)
	virtual int attachBody(PhysWorld *world); // PressPart_attachBody (486E10)
	virtual int onContact(CCollision *info); // PressPart_onContact (4870D0)
};
// ---- end CPressPart ----

// ---- CPress ----
// base CGameObject, size 0x138, vtable 0x4f9690, create 0x4871c0
class CPress : public CGameObject {
	LP_RUNTIME_CLASS()
public:
	int _delayExtended = 0;	// +272
	int _delayRaised = 0;		// +276
	int _counter = 0;		// +280
	int _idLeftPart = 0;		// +284
	int _idRightPart = 0;		// +288
	int _idLinkedPress = 0;	// +292
	CPressPart *_leftPart = nullptr;	// +296
	CPressPart *_rightPart = nullptr;	// +300
	int _trigger = 0;		// +304

	bool bothExtended();		// Press_bothExtended (487600)
	bool bothRetracted();		// Press_bothRetracted (487630)
	void postLinkedMessage();	// Press_postLinkedMessage (487660)

	virtual int serialize(GameVar *node, int save, int flag); // Press_serialize (4872D0)
	virtual int handleMessage(Command *cmd, int parId); // Press_onMessage (4874A0)
	virtual int update(int ms); // Press_update (4874E0)
	virtual int postLoad(); // Press_postLoad (487420)
};
// ---- end CPress ----

// ---- CSaveIndicator ----
// base CAnimatedObject, size 0x150, vtable 0x4f96d0, create 0x4876f0
class CSaveIndicator : public CAnimatedObject {
	LP_RUNTIME_CLASS()
public:
	// Members
	int _idMoveSave = 0; // +328
	int _idSndSave = 0;
	virtual int serialize(GameVar *node, int save, int flag); // SaveIndicator_serialize (487850)
	virtual int handleMessage(Command *cmd, int parId); // SaveIndicator_onMessage (4877D0)
	virtual int postLoad(); // SaveIndicator_postLoad (4878F0)
};
// ---- end CSaveIndicator ----

// ---- CFpsIndicator ----
// base CVisibleObject, size 0x230, vtable 0x4f98e0, create 0x489970
class CFpsIndicator : public CVisibleObject {
	LP_RUNTIME_CLASS()
public:
	char _text[260];       // +280
	uint32 _delay;         // +540: m_dwDelay
	uint32 _lastTime;      // +544
	int _putCount;         // +548
	int _loopCount;        // +552

	CFpsIndicator();

	virtual int serialize(GameVar *node, int save, int flag); // FpsIndicator_serialize (489D60)
	virtual int update(int ms); // FpsIndicator_update (489CB0)
	virtual int debugDraw(void *screen, WinPoint *offset); // nullsub_12 (489DD0)
	virtual int draw(void *screen, const WinPoint *offset); // FpsIndicator_draw (489C50)
};
// ---- end CFpsIndicator ----

// ---- CAwInvDisplay ----
// base CVisibleObject, size 0x538, vtable 0x4f992c, create 0x489a00
class CAwInvDisplay : public CVisibleObject {
	LP_RUNTIME_CLASS()
public:
	Common::String _bgrImage;           // +280
	Common::String _selectionImage;     // +284
	Common::String _heroSelectionImage; // +288
	int _idHitpointImage;               // +292
	CAwPicture _bgrPicture;              // +296
	Texture *_hitpointImage;             // +632: the texture of nIdHitpointImage
	CAwPicture _selectionPicture;        // +640
	CAwPicture _heroSelectionPicture;    // +976
	CHeroBase *_hero;                    // +1312
	int _idHero;                        // +1316
	Common::Point _anotherPos;         // +1320
	int _unusedPad;                     // +1328: 0, copied by the clones, read nowhere

	CAwInvDisplay();
	CAwInvDisplay(const CAwInvDisplay &src);

	CHero *lpHero() const;	// the hero of lostpilots (a vladimir hero is a CHeroBase only)

	virtual int serialize(GameVar *node, int save, int flag); // AwInvDisplay_serialize (48A320)
	virtual int postLoad(); // AwInvDisplay_postLoad (48A670)
	virtual int unload(); // AwInvDisplay_hide (48A590)
	virtual int draw(void *screen, const WinPoint *offset); // AwInvDisplay_draw (48A0F0)
	virtual int removeItem(CAwInvItem *item); // AwInvDisplay_removeInvItemById (48A650), takes the item
	virtual int addItem(CAwInvItem *item); // AwInvDisplay_addInvItem (48A5F0)
	virtual CAwInvItem *getLastItem(); // AwInvDisplay_getLastInvItem (48A630)
	virtual int setHero(CHero *hero); // AwInvDisplay_setHero (489EB0)

	// AwInvDisplay_loadImages (48A530), AwInvDisplay_getCurInvItem (48A5D0)
	void loadImages();
	CAwInvItem *getCurInvItem();
	// AwInvDisplay_cycleInvItem (48A610), AwInvDisplay_swapPosition (48A6A0)
	int cycleInvItem(int step);
	void swapPosition();
};
// ---- end CAwInvDisplay ----

// ---- CAwRecBin ----
// base CAwInvDisplay, size 0x540, vtable 0x4f9988, create 0x489a80
class CAwRecBin : public CAwInvDisplay {
	LP_RUNTIME_CLASS()
public:
	CAwInvItem *_item;     // +1336

	CAwRecBin();

	virtual int serialize(GameVar *node, int save, int flag); // AwRecBin_serialize (48A860)
	virtual int draw(void *screen, const WinPoint *offset); // AwRecBin_draw (48A7B0)
	virtual int removeItem(CAwInvItem *item); // AwRecBin_removeItem (48A900)
	virtual int addItem(CAwInvItem *item); // AwRecBin_setItem (48A880)
	virtual CAwInvItem *getLastItem(); // AwRecBin_getItem (48A940)
	virtual int setHero(CHero *hero); // nullsub_24 (48A710)
};
// ---- end CAwRecBin ----

// ---- CAwInvCtrl ----
// base CScene, size 0x3D0, vtable 0x4f99e4, create 0x489b20
class CAwInvCtrl : public CScene {
	LP_RUNTIME_CLASS()
public:
	int _curDisplay;       // +944: the display of the current hero
	int _selDisplay;       // +948
	CAwInvItem *_selItem;  // +952: the item in hand, null when none
	Common::Array<CAwInvDisplay *> _displays; // +956 CObArray (data +960, count +964)

	CAwInvCtrl();

	virtual int serialize(GameVar *node, int save, int flag); // AwInvCtrl_serialize (48AAC0)
	virtual int handleMessage(Command *cmd, int parId); // AwInvCtrl_onMessage (48AAE0)
	virtual void updateFrame(int ms); // nullsub_24 (48A710)
	virtual int draw(void *screen); // AwInvCtrl_draw (48ADA0)
	virtual int load(); // j_Scene_load (48B120)
	virtual int unload(); // j_Scene_unload (48B130)

	// AwInvCtrl_onKey (48AB10), AwInvCtrl_initFromScene (48AC30), AwInvCtrl_collectDisplays (48ADB0)
	void onKey(int key);
	int initFromScene(CScene *scene);
	void collectDisplays();
	// AwInvCtrl_selectCurrentHero (48AF70), cycleItem (48AFC0), moveSelection (48AFE0)
	void selectCurrentHero();
	void cycleItem(int step);
	void moveSelection(int step);
	// AwInvCtrl_toggleSelectMode (48B070), stepDisplay (48B0C0), cancelSelect (48B100)
	void toggleSelectMode();
	void stepDisplay(int step);
	void cancelSelect();
};
// ---- end CAwInvCtrl ----

// ---- CRepository ----
// base CStaticGameObject, size 0x3C, vtable 0x4f9a50, create 0x48b250
class CRepository : public CStaticGameObject {
	LP_RUNTIME_CLASS()
public:
	Popovich::PopScene *_scene;     // the NGI scene of the repository file (+20)
	GameVar *_var;                  // the parse tree of the file (+24)
	Common::String _fileName;       // m_sFilename (+28)
	Common::Array<CDxMovement *> _movements;    // the movements of the DXMOVEMENTS node (+40)

	CRepository();                                  // Repository_ctorDefault (48B350)
	~CRepository();

	int load();                                     // Repository_load (48B460)
	void clear();                                   // Repository_clear (48B5B0)
	Texture *getTexture(int id);                    // Repository_getTexture (48B6D0)
	AniObject *createAniObject(int id);             // Repository_createAniObject (48B620)
	AniObject *findAniObject(int id);               // Repository_findAniObject (48B770)
	Texture *findBitmap(int id);                    // Repository_findBitmap (48B7C0)
	void resetDialogParts();                        // Repository_resetDialogParts (48B840)
	DialogPart *getDialogPart(int id);              // Repository_getDialogPart (48B810)
	byte *loadFile(const char *name, int *size);    // Repository_loadFile (48B880)
	bool copyMovement(int id, CDxMovement *dest);   // Repository_copyMovement (48B960)
	void loadMovements(GameVar *node);              // Repository_loadMovements (48B9D0)
	// Repository_isLoaded (48B870)
	bool isLoaded() const {
		return _scene != nullptr;
	}

	virtual int serialize(GameVar *node, int save, int flag); // Repository_serialize (48B2E0)
};
// ---- end CRepository ----

// The classes by name (the CRuntimeClass chain of the original)
struct ClassInfo {
	const char *name;
	uint32 size;       // sizeof of the original object
	uint32 createAddr; // CreateObject of the original
	CSerializable *(*create)();
	const char *base;  // the name of the base class (null for CSerializable)
};

extern const ClassInfo g_classInfos[];
// the classes that a game on top of the layer adds or replaces, searched first
extern const ClassInfo *g_extraClassInfos;
extern int g_extraClassCount;
const ClassInfo *findClassInfo(const char *name);
CSerializable *createObject(const char *name);
extern const int kClassCount;

} // End of namespace Lostpilots

} // End of namespace NGI

#endif
