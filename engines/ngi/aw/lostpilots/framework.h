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

#ifndef NGI_LOSTPILOTS_FRAMEWORK_H
#define NGI_LOSTPILOTS_FRAMEWORK_H

#include "common/scummsys.h"

#include "common/array.h"
#include "common/path.h"
#include "common/rect.h"
#include "common/str.h"
#include "common/stream.h"

#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/aw/lostpilots/lostpilots.h"
#include "ngi/aw/lostpilots/physics.h"
#include "ngi/aw/lostpilots/classes.h"
#include "ngi/adv/popovich/sound.h"

// Code of lostpilots.exe; names are those of its IDB
// The classes are in classes.h.

namespace Graphics {
class ManagedSurface;
}

namespace NGI {

class Command;
class GameVar;
class Message;
class MessageQueue;
struct MessageHandler;
class Scene;
struct Entrance;

namespace Lostpilots {

// The entry points of the engine (ngi.cpp, scenes.cpp, scene.cpp, input.cpp, messages.cpp)
// game_init (412770): the start of the game, boot is the boot parameter (0 = default start)
bool load(int boot);
// the project has no doSetScene: the entry only keeps the engine from running the Full Pipe code
bool doSetScene(const Entrance &entrance);
bool restartGame();
void GameLoader_freeMem();
// updateEvents: the events of the window (mainWindowProc 4091D0)
bool updateEvents();
// frame_tick (413DF0): true when a frame has to be run, elapsedMs since the last one
bool updateDue(uint32 elapsedMs);
// frame_tick (413DF0) with project_update (413DD0) and frame_render (413D00)
void updateScreen(uint32 elapsedMs);
// dword_5161C0: the step mode of the debug key
extern int g_stepMode;
extern int g_frameMs; // the measured frame time that is handed to the update (the physics step is ms * 0.001)
// The scene object of a scene id
Scene *createSceneObject(int sceneId);
void updateCursorCommon();
// messageQueueCallback1
void messageQueueCallback1(MessageQueue *queue, int par);
// the modal object on top has closed
void modalClosed();
// The original has no saves: the level select is the registry value LastLevel
bool canSaveGame();
// settings_save: the volumes and the key table
void storeVolumeToRegistry();
// genSoundFileName (421620): the directory of the sounds of a scene is its name in the header
Common::String soundDirName(int sceneId);

// The XML data layer: the nodes of lostpilots.axml, repo*.xml and scene*.xml are GameVar trees
// (popovich/xmlreader.cpp), children are _subVars, attributes _firstChild.
// Every class reads its m_* members in serialize (slot 5, load direction only).
// Serializable_memberName (450CE0): the attribute of a member, "m_nId" is "nId"
const char *Serializable_memberName(const char *name);
// Serializable_className (450D50): the node name of a class, "CAwPicture" is "AWPICTURE"
const char *Serializable_className(const char *name);
// Serializable_createByName (450EA0, 450DB0): the object of the class of a node name, or null
CSerializable *Serializable_createByName(const char *nodeName);
// isKindOf (451140): the MFC IsKindOf with the class name of the CRuntimeClass
bool isKindOf(const CSerializable *object, const char *className);
// the sub node of a member: GameVar_findSubVarByAttrString(node, className, "sName", memberName)
GameVar *Serializable_findMember(GameVar *node, const char *member);
// the load direction of an embedded object: the member node is serialized if it is there
void Serializable_loadMember(GameVar *node, const char *member, CSerializable *object, int flag);
// the load direction of an ARRAY node: one object per child, made by the node name
void Serializable_loadArray(GameVar *node, const char *member, Common::Array<CSerializable *> &array, int flag);
// GameVar_getAttrInt (415EE0), GameVar_getAttrAsFloat (415F30), GameVar_getAttrString (415F60)
int Serializable_getInt(GameVar *node, const char *member);
double Serializable_getFloat(GameVar *node, const char *member);
// null becomes the empty string (CString::operator= of a null pointer)
Common::String Serializable_getString(GameVar *node, const char *member);

// The project (CProject, global at 5161C4)
CProject *getProject();                                 // 456B20
void setProject(CProject *project);                     // 456B40
CAwModalObject *getCurrentSceneEntry();                 // 456B30
int getProjectFlags();                                  // 456B50
WinPoint getCursorPos();                                // 456B70
// vrtPutText with the font 1 / font 2 of the project (456BA0, 456BD0)
void drawText(const char *text, int x, int y);
void drawText2(const char *text, int x, int y);
// project_sendKey (456C00): the message handler 16727 of the project
int project_sendKey(Command *message);
// getMessageHandlerByIndex (41E590)
MessageHandler *getMessageHandlerByIndex(int index);
// dword_5150B4: the sound volume of the effects, -10000 to 0
extern int g_sfxVolume;
// dbl_516060
extern double g_vectorLength;
// dist2d (452390)
double dist2d(const WinPoint &a, const WinPoint &b);
// nextPowerOfTwo (48B140), randomRange (48B1C0)
int nextPowerOfTwo(int value);
int randomRange(int a, int b);

// Accessors of the base classes (the IDB name and address in the comment)
inline int CGameObject_getFlags(const CGameObject *obj) { // InteractionController_enable (451040)
	return obj->_flags;
}

inline void CGameObject_setFlags(CGameObject *obj, int flags) { // StaticGameObject_setFlags (451050)
	obj->setFlags(flags);
}

inline CRegion *CGameObject_getRegion(CGameObject *obj) { // the region at +24
	return &obj->_region;
}

inline bool CGameObject_isKindOf(const CGameObject *obj, const char *className) { // isKindOf (451140)
	return isKindOf(obj, className);
}

inline void Region_getOrigin(const CRegion *region, LPPoint *out) { // 451910
	const CFloatPoint p = region->getOrigin();
	out->x = p._x;
	out->y = p._y;
	out->z = p._z;
}

inline void Region_getWorldPointRect(const CRegion *region, LPRect *out) { // 451870
	const CFloatRect r = region->getWorldPointRect();
	out->left = r._left;
	out->top = r._top;
	out->right = r._right;
	out->bottom = r._bottom;
}

inline void Region_setOrigin(CRegion *region, const LPPoint &origin) { // Region_setRect (451AA0)
	region->setOrigin(CFloatPoint(origin.x, origin.y, origin.z));
}

inline void Region_setPos(CRegion *region, int x, int y) { // 451A80
	region->setPos(x, y);
}

inline void CVisibleObject_getRect(const CGameObject *obj, WinRect *out) { // 402060
	static_cast<const CVisibleObject *>(obj)->getRect(out);
}

inline void CRegion_getRcData(const CGameObject *obj, LPRect *out) { // 409430 on the region at +24
	out->left = obj->_region._data._left;
	out->top = obj->_region._data._top;
	out->right = obj->_region._data._right;
	out->bottom = obj->_region._data._bottom;
}

inline void getCursorPos(int *x, int *y) { // 456B70
	const WinPoint p = getCursorPos();
	*x = p.x;
	*y = p.y;
}

// UI, input, sound and inventory entry points
// messageBox (448180): a message over the dialog parent
void messageBox(const Common::String &text, int x, int y, CAwDialog *parent);
// AwDlgCreditsMenu_open (447D10): the body of CDlgCreditsMenu::open
int AwDlgCreditsMenu_open(CAwDialog *dialog, int a1, CAwDialog *a2);
// sound_findById (41F680), sound_playById (41F6C0), sound_stopById (41F700): popovich lists
Popovich::PSound *sound_findById(int id);
int sound_playById(int id, int flags, int aniId, int aniCopyId);
int sound_stopById(int id);
// soundCmd_execute (48B160): the SOUND command of a queue; volume and pan -1 follow the ani
int soundCmd_execute(Command *cmd, int aniId, int volume, int pan);
// the TGA textures of the .nl packs as 0xAARRGGBB surfaces (D3DX), null when missing
Graphics::ManagedSurface *loadTga(Common::SeekableReadStream &stream);
Graphics::ManagedSurface *loadTga(const Common::Path &name);

// Functions of the other classes that the UI code calls (the IDB name and address in the comment)
// ExCommand_initFromXml (418BD0): the fields of a command from its node
void ExCommand_initFromXml(Command *cmd, GameVar *node);

// the scene on top (456B30 returns the modal object, which is a CScene here)
inline CScene *getCurrentScene() {
	return static_cast<CScene *>(getCurrentSceneEntry());
}

// CProject: the graphic id of the index of CHelperGraphicIds (project +68), 1 nIdRestartBgr,
// 2 nIdLdrBgr, 3 nIdRestartBtnInactive, 4 nIdRestartBtnYes,
// 5 nIdRestartBtnNo, 6 nIdSaveBgr, 7 nIdCsr
int Project_getGraphicId(CProject *project, int index);
// Project_getCurrentSceneRepo (459D10): the repository of the scene container, null when none
CRepository *Project_getCurrentSceneRepo(CProject *project);
// Project_showCursor (4594E0), Project_showYesNo (458F40)

// Repository_getTexture (48B6D0) and findTextureById (48BA70)
Texture *Repository_getTexture(CRepository *repo, int id);
Texture *findTextureById(int id);
// Scene_ctorFromXml (4256F0): the NGI scene of a repository file
Popovich::PopScene *Scene_ctorFromXml(GameVar *node);

// CScene: the children array (+596), the id of the repository (+680)
int Scene_getId(CScene *scene);                              // 44B260
uint Scene_getChildCount(CScene *scene);                     // 44B240
CGameObject *Scene_getChild(CScene *scene, int index);       // 44B250, null out of range
CGameObject *Scene_getChildById(CScene *scene, int id);
CGameObject *Scene_getCurrentHero(CScene *scene);
void Scene_addChild(CScene *scene, CGameObject *child);      // 44B4C0
void Scene_removeChild(CScene *scene, CGameObject *child);
void Scene_sortChildren(CScene *scene);                      // 44A630
void Scene_sortByDepth(CScene *scene);
void Scene_setIdRepo(CScene *scene, int id);                 // +680
void Scene_setSceneSize(CScene *scene, int cx, int cy);      // +528
void Scene_setBinSize(CScene *scene, int cx, int cy);        // +636
void Scene_pushChild(CScene *scene, CGameObject *child);     // the append of the children array (+596)

// CVisibleObject, CRegion, CStaticGameObject: the methods of the classes
inline void Region_setBounds(CGameObject *obj, int left, int top, int right, int bottom) { // 452090
	obj->setBounds(left, top, right, bottom);
}

inline void Region_updateBounds(CGameObject *obj) {          // 451B10
	obj->_region.updateBounds();
}

inline WinRect Region_getBoundsRect(CGameObject *obj) {      // 451930
	return obj->_region.getBoundsRect();
}

inline void Region_setZ(CGameObject *obj, int z) {           // 451DF0
	obj->_region.setZ(z);
}

inline WinPoint Region_getTopLeft(CGameObject *obj) {        // 451A10
	return obj->_region.getTopLeft();
}

inline void Region_getOrigin(CGameObject *obj, double *xyz) { // 451910
	const CFloatPoint p = obj->_region.getOrigin();

	xyz[0] = p._x;
	xyz[1] = p._y;
	xyz[2] = p._z;
}

inline void Region_setOrigin(CGameObject *obj, const double *xyz) { // Region_setRect (451AA0)
	obj->_region.setOrigin(CFloatPoint(xyz[0], xyz[1], xyz[2]));
}

inline WinRect CVisibleObject_getRect(const CVisibleObject *obj) { // 402060: the world rectangle
	WinRect rect;

	obj->getRect(&rect);

	return rect;
}

inline void VisibleObject_setIdVis(CVisibleObject *obj, int id) { // 452370
	obj->setIdVis(id);
}

inline int VisibleObject_getIdVis(const CVisibleObject *obj) { // 452380
	return obj->getIdVis();
}

inline int VisibleObject_getVisible(const CVisibleObject *obj) { // +276
	return obj->_field276;
}

inline void VisibleObject_setVisibleFlag(CGameObject *obj, int visible) { // +276
	CVisibleObject *visibleObject = dynamic_cast<CVisibleObject *>(obj);

	if (visibleObject)
		visibleObject->_field276 = visible;
}

inline void StaticGameObject_setName(CStaticGameObject *obj, const Common::String &name) { // 451130
	obj->setName(name.c_str());
}

inline const Common::String &StaticGameObject_getName(const CStaticGameObject *obj) { // +16
	return obj->_name;
}

inline int StaticGameObject_getId(const CStaticGameObject *obj) { // 451030
	return obj->getId();
}

inline uint32 StaticGameObject_getFlags(const CStaticGameObject *obj) { // 451040
	return obj->_flags;
}

inline void StaticGameObject_setFlags(CStaticGameObject *obj, uint32 flags) { // 451050
	obj->setFlags(flags);
}

// CAwPicture, CAwDynamicDxPicture, CFader, CDxAnimatedObject: load() makes the image (+280)
bool CAwPicture_hasImage(CAwPicture *pic);
Common::Point CAwPicture_getImageSize(CAwPicture *pic);
void CAwPicture_setImagePos(CAwPicture *pic, int x, int y);
bool CAwPicture_isPixelOpaque(CAwPicture *pic, int x, int y); // Texture_isPixelOpaqueAtPos (422FB0)
// the center at pos: image (size / 2 + pos) or the first D3D tile (pos + size * 0.5); false if none
bool CAwPicture_getCenter(CAwPicture *pic, const int *pos, int *center);
void CAwPicture_setFile(CAwPicture *pic, const Common::String &file);
CAwDynamicDxPicture *CAwDynamicDxPicture_ctorSized(int width, int height, uint32 color);
bool CFader_isFinished(CFader *fader);
void CDxAnimatedObject_getFrameSize(CDxAnimatedObject *dxAni, float *size);

// CHero, CCharacter
int CHero_addInvItem(CHero *hero, CAwInvItem *item);
int CHero_cycleInvItem(CHero *hero, int step);
CAwInvItem *CHero_getCurInvItem(CHero *hero);
int CHero_removeInvItemById(CHero *hero, CAwInvItem *item);
CAwInvItem *CHero_getInvItem(CHero *hero, int slot);         // +628, 4 slots
int CHero_getCurSlot(CHero *hero);                           // +644
void CHero_drawIcon(CHero *hero, int x, int y, int flag);    // 468AC0
int CCharacter_getHitpoints(CCharacter *character);          // +472

// dword_51499C: the debug frames of the dialog items
extern int g_debugDraw;

// The repository files, the scene queues and the scene queries

// loadRepositoryFile (48BB00): the file of a repository; freed by ngiFree
byte *loadRepositoryFile(const char *name, int *size);
void freeRepositoryFile(byte *data);
// Repository_getTexture (48B6D0): the common repository, else the current scene (45D840)
Texture *lrGetTexture(int id);
// Repository_createAniObject (48B620) in the same order (CAnimatedObject_vf16 461AF0)
AniObject *lrCreateAniObject(int id);
// Repository_copyMovement (48B960) into dest (CDxAnimatedObject_vf16 4622C0)
bool lrCopyMovement(int id, CDxMovement *dest);
// the sound queues of the scene (Scene_createQueue 44F540 ...)
int Scene_createQueue(CScene *scene);
void Scene_deleteQueue(CScene *scene, int queueId);
void Scene_setQueueParams(CScene *scene, int queueId, int x, int y);
void Scene_runQueueCommands(CScene *scene, int queueId);
// Scene_clampToViewport (44F820): the pan and volume of a sound at (x, y)
void Scene_clampToViewport(CScene *scene, int x, int y, int *volume, int *pan);
// sound_findById, Sound_play (41EE20), Scene_queueAddCommand (44F4B0): false without the sound
bool Scene_playSoundInQueue(CScene *scene, int soundId, int flag, int queueId, int volume, int pan);
// Scene_findObjectAtPoint2 (44B7A0): the first child of a class at the point, not the one given
CGameObject *Scene_findObjectAtPoint2(CScene *scene, int x, int y, const char *className, CGameObject *except);
// CHeroTrigger +284: the flag that SaveIndicator tests
int CHeroTrigger_getFlag284(CGameObject *trigger);
// Scene_raycast (44BEE0): the number of distinct objects of the class that touch the rectangle
int Scene_raycast(CScene *scene, int x1, int y1, int x2, int y2, const char *className);
// Scene_moveObjectChecked (44D720): the damage message of the beam rectangle, [G] the last three
// CMovementId +8: the movement id of the reflector state
int CMovementId_getId(CMovementId *movement);
int Scene_moveObjectChecked(CScene *scene, const WinRect &rect, CGameObject *source, int a5, int a6, int mask);
// the viewport of the scene (+444)
inline WinRect Scene_getViewport(const CScene *scene) {
	return scene->_scroll;
}

// IntersectRect: false for an empty intersection
inline bool intersectRect(const WinRect &a, const WinRect &b, WinRect *out) {
	out->left = MAX(a.left, b.left);
	out->top = MAX(a.top, b.top);
	out->right = MIN(a.right, b.right);
	out->bottom = MIN(a.bottom, b.bottom);

	return out->left < out->right && out->top < out->bottom;
}

// GameVar_findSubVarByAttrString (415C90): the child node of a class with sName = member
GameVar *findSubVar(GameVar *node, const char *className, const char *member);

// Scene and repository functions that the hero code calls (STUB bodies until they are ported)
void *Repository_getDialogPart(CRepository *repo, int id);			// 48B810: a CDialogPart
int CDialogPart_getMovementId(void *part);					// +16
int CDialogPart_getFlags(void *part);						// +8
int CDialogPart_getSpeakerId(void *part);					// +12
void *CDialogPart_getNextItem(void *part);					// the next line item
int CDialogItem_getSoundId(void *item);						// +4
bool Scene_isQueuePlaying(CScene *scene, int queueId);				// Scene_findQueueById, a command with bit 0
CGameObject *Scene_findActiveObjectById(CScene *scene, int id);
void Scene_setCursor(CScene *scene, CGameObject *object, int flag);
// Scene_findObjectsInRect (44BA..): the objects of a class in the box, true when there is one
bool Scene_findObjectsInRect(CScene *scene, const WinRect &rect, Common::Array<CGameObject *> &out, const char *className,
		CGameObject *exclude);
// Scene_findPathBlocker (44D610): the number of objects at the hero position that take message 100
int Scene_findPathBlocker(CScene *scene, int x, int y, int heroId, int itemId);
// Scene_anyControlledAvailable: 1 when a controlled object takes the dialog
int Scene_anyControlledAvailable(CScene *scene);
// Scene_countActiveObjects (44E300): the number of active objects of the scene
int Scene_countActiveObjects(CScene *scene);
// Scene_regionOfObjects (44BDE0): 1 when the spawn position of a bullet is free
int Scene_regionOfObjects(CScene *scene, const int *pos, int heroX, int category);
// Scene_collectObjectsInRect (44D8F0): the damage message to the objects of a class in the rect
void Scene_collectObjectsInRect(CScene *scene, const WinRect &rect, CGameObject *except, const char *className, int damage, int a6, int a7, int a8);
// Scene_findObjectInRowOfCells (44B8C0)
CGameObject *Scene_findObjectInRowOfCells(CScene *scene, const WinRect &rect, const char *className, CGameObject *except,
		int mask);
// enemyNames_construct (4634F0): the movement names of the enemies (8 global CStrings, 516218)
extern const char *const g_enemyNames[8];

// The scene function of the enemies; enemies.cpp has the stand-in
// Scene_findPhysObjectInRect (44D8A0): a physical object of a type in the rectangle
CGameObject *Scene_findPhysObjectInRect(CScene *scene, int left, int top, int right, int bottom, CGameObject *except, int type, int a7, int a8);

// Scene queries and the members of CPathItem, CMovementId, CDialogSequence and CHero

// Scene_findObjectAtPoint (44B720): the first visible object of the class under the point
CGameObject *Scene_findObjectAtPoint(CScene *scene, int x, int y, const char *className, CGameObject *exclude);
// Scene_findObjectsInRect (44BA10): fills the array, the result is 1 when an object was added
int Scene_findObjectsInRect(CScene *scene, const WinRect &rect,
		Common::Array<CGameObject *> *objects, const char *className,
		CGameObject *exclude);
// Scene_findObjectInRowOfCells (44B8C0): the first object of the class in the rectangle cells
CGameObject *Scene_findObjectInRowOfCells(CScene *scene, const WinRect &rect,
		const char *className,
		CGameObject *exclude,
		int mask);
// Scene_raycast (44BEE0) as CHeroTrigger_vf8 uses it: the objects of the class in the rectangle
int Scene_raycastCount(CScene *scene, const WinRect &rect, const char *className);
int Scene_countActiveObjects(CScene *scene);                          // 44E300
void Scene_resetControlled(CScene *scene);                            // 44FF20
void Scene_setCursorId(CScene *scene, CGameObject *object);           // 44D560
void Scene_setCursor(CScene *scene, CGameObject *object, int flag);   // 44E130

// CPathItem: the methods and the members at +472 (occupant) and +496 (m_dwPathItemFlags)
void CPathItem_setOccupied(CGameObject *item, CGameObject *occupant); // 469890
int CPathItem_isLeaveAllowed(CGameObject *item, CGameObject *by);     // 4698F0
void CPathItem_onLeave(CGameObject *item, CGameObject *by);           // 4698C0
void CPathItem_setCanLeave(CGameObject *item);                        // 4699E0
int CPathItem_isReady(CGameObject *item);                             // 469990
CGameObject *CPathItem_getOccupant(CGameObject *item);                // +472
int CPathItem_getFlags(CGameObject *item);                            // m_dwPathItemFlags (+496)
// CMovementId: the fields +4 (nIdName, role of the path item) and +8 (nId, CMovementId_getId)
int CMovementId_getIdName(CMovementId *movement);

// CDialogSequence
void CDialogSequence_reset(CDialogSequence *dialog);                  // 46DDF0
void CDialogSequence_playNext(CDialogSequence *dialog);               // 46DE00
void CDialogSequence_skip(CDialogSequence *dialog);                   // 46DEB0
void CDialogSequence_update(CDialogSequence *dialog);                 // 46DED0
int CDialogSequence_getState(CDialogSequence *dialog);                // the byte at +4: 1 plays, 2 is over
// CHero: the member at +976 (the CSpawner sets it)
void CHero_setHeroFlags(CGameObject *hero, int flags);

// OffsetRect, InflateRect
inline void offsetRect(WinRect *rect, int dx, int dy) {
	rect->left += dx;
	rect->right += dx;
	rect->top += dy;
	rect->bottom += dy;
}

inline void inflateRect(WinRect *rect, int dx, int dy) {
	rect->left -= dx;
	rect->right += dx;
	rect->top -= dy;
	rect->bottom += dy;
}

// the four sides of a rectangle (the debug draws)
void drawRectLines(uint32 color, const WinRect &rect);

// The scene hit messages and the platform adapters

// Scene_moveObject (44DC20): hit messages to the heroes in the rectangle, nearest first; the count
int Scene_moveObject(CScene *scene, const WinRect &rect, Common::Array<CGameObject *> *objects, CGameObject *source, int hitpoints, int a6, int a7);
// CFloatingPlatform: the current item, the fifth entry of the item array at +504
CGameObject *CFloatingPlatform_getCurrentItem(CFloatingPlatform *platform);
// CHero: the flags at +976
int CHero_getHeroFlags(CGameObject *hero);

} // End of namespace Lostpilots

} // End of namespace NGI

#endif
