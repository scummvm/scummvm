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

#ifndef NGI_POPOVICH_FRAMEWORK_H
#define NGI_POPOVICH_FRAMEWORK_H

#include "common/scummsys.h"

#include "common/array.h"
#include "common/hashmap.h"
#include "common/hash-str.h"
#include "common/path.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/anihandler.h"
#include "ngi/behavior.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"

// Declarations of the code of popovich.exe; names are those of the IDB (tracking/idb/popovich.csv).
// One section per lane, append-only: // ---- <lane> ---- ... // ---- end <lane> ----

namespace Common {
class SeekableReadStream;
}

namespace NGI {

class AniObject;
class Background;
class BaseModalObject;
class BigPicture;
class Command;
class CursorController;
class GameLoader;
class GameVar;
class Interact;
class InteractionController;
class Inventory2;
class MctlCompound;
class MessageQueue;
class MotionController;
class Movement;
class NGIArchive;
class Phase;
class PictureObject;
class ReactPolygonal;
class Scene;
class Sound;
class SoundList;
class Statics;
class Texture;
class VisibleObject;
struct Bitmap;
struct Entrance;
struct PicAniInfo;
class Sc2;
struct WinPreloadItem;

namespace Popovich {

// ---- E1 ----

class PSound;

// The engine classes are the engine's; what popovich adds to them is declared in their headers.

// texture.cpp: the constructors of popovich (the engine constructors are the same objects)
Texture *Texture_ctorDefault();
Texture *Texture_ctorFromBitmap(Bitmap *bitmap);
Texture *Texture_ctor(const Common::String &name, bool archive);
BigPicture *BigPicture_ctor(const Common::String &name);
PictureObject *PictureObject_ctor(const Common::String &name, bool archive);
PictureObject *PictureObject_ctorFromBitmap(Bitmap *bitmap);
// Texture_toRle (42AE70), Texture_toRaw (42AEA0): the engine keeps one decoded form
void Texture_toRle(Texture *texture);
void Texture_toRaw(Texture *texture);

// gridobject.cpp: GridObject (0x44), the grid of cells of a scene (GRIDOBJECT of the scene XML)
class GridObject : public VisibleObject {
public:
	// GridObject_ctor (42B460)
	GridObject();

	// GridObject_loadFromVar (42B4E0): the GRIDOBJECT node
	bool loadFromVar(GameVar *node);
	// GridObject_getCellValue (42B770): the cell at the point, 0 outside
	int getCellValue(int x, int y) const;
	// the virtual setPos (42B180) and getPos (42B1A0)
	void setPos(int x, int y);
	Common::Point getPos() const { return Common::Point(static_cast<int>(_x), static_cast<int>(_y)); }

	// the position (_x, _y) and nZ (_z) are those of the VisibleObject
	int _cellWidth; // csCellX
	int _cellHeight; // csCellY
	int _xCells; // nXCells
	Common::Array<int> _cells;
};

// GridObjectList (0x1C): the grid objects of a scene
class GridObjectList {
public:
	~GridObjectList();

	// GridObjectList_clear (42B890)
	void clear();
	// GridObjectList_getById (42B8C0)
	GridObject *getById(int16 id) const;
	// GridObjectList_loadFromVar (42B900): the GRIDOBJECT children of the node
	bool loadFromVar(GameVar *node);

	Common::Array<GridObject *> _list;
};

class PSoundList;

// scene.cpp: the scene of popovich (Scene 0xE4: the grid objects and the dialog controller)
class PopScene : public Scene {
public:
	// Scene_ctorDefault (42CD00)
	PopScene();

	// Scene_findGridObjectAtPos (42CAE0), Scene_getGridObjectById (42CB30)
	GridObject *findGridObjectAtPos(int x, int y) const;
	GridObject *getGridObjectById(int16 id) const;
	// Scene_updateAnis (42D9E0): vtable slot 6; Scene_draw (42DA20): vtable slot 5
	bool update(int counterdiff) override;
	void draw() override;
	void render(bool clear = true) override;
	// Scene_initAnisSecond (42DB50): the movements of every animation are loaded
	void initAnisSecond();
	// Scene_setLibHandle (42DB70), Scene_restoreLibHandle (42DB90)
	void setLibHandle(NGIArchive *archive);
	void restoreLibHandle();

	~PopScene() override;

	GridObjectList _gridList; // +60
	NGIArchive *_lib; // +224, not owned
	int _lowDetailId = 0; // +212 (word): the scene of the low detail level, LowDetailId
	PSoundList *_sounds; // the sounds of the scene (SoundList_ctor), owned
};

// GameProject_ctorDefault (42E240): the project of popovich.xml, the picture scale is 8
GameProject *GameProject_ctorDefault();
// SceneTagList_addScene (42E7E0), SceneTagList_add (42E850)
void SceneTagList_addScene(SceneTagList *list, Scene *scene);
void SceneTagList_add(SceneTagList *list, SceneTag *tag);
// findScene (431670): the scene of the id, loaded through the game loader when the tag has none
Scene *findScene(int sceneId);
// findSceneTag (4316E0)
SceneTag *findSceneTag(int sceneId);

// the file names of the library and of the sounds (431900 .. 4319F0)
Common::String genNlFileName(int id); // "%08i.nl"
Common::String genSceneAssetPath(int sceneId, int number); // "%08i\\%08i.%03i"
Common::String genNlsFileName(int id); // "%08i.nls"
// genSoundFileName (431960): SOUNDS\<name of dirId>\[TALKS\]<id>_<title>.wav, TALKS with the flag 2
Common::String genSoundFileName(int dirId, int id, const char *title, int flags);
Common::String genWavFileName(int id); // "%08i.wav"

// MessageQueue_next (430A40, MessageQueue::wrapDialogRun in messagequeue.cpp): the flag 0x80 of the
// dialog animations around the say commands

// ---- end E1 ----

// ---- E2 ----

// ---- E2: GameVar (438C60 to 439CD0): children are _subVars, attributes _firstChild
// The originals take a null node (result 0), the GameVar members do not
inline GameVar *GameVar_getAttr(GameVar *var, const char *name) { // 439630
	return var ? var->getAttr(name) : nullptr;
}

inline int GameVar_getAttrInt(GameVar *var, const char *name) { // 439670
	return var ? var->getAttrAsInt(name) : 0;
}

inline const char *GameVar_getAttrString(GameVar *var, const char *name) { // 4396A0
	return var ? var->getAttrAsString(name) : nullptr;
}

inline bool GameVar_addAttr(GameVar *var, GameVar *attr) { // 4396D0
	return var ? var->addAttr(attr) : false;
}

inline bool GameVar_setAttrInt(GameVar *var, const char *name, int value) { // 439720
	return var ? var->setAttrAsInt(name, value) : false;
}

inline bool GameVar_addSubVar(GameVar *var, GameVar *sub) { // 439390
	return var ? var->addSubVar(sub) : false;
}

// 439420: the first child whose attribute `attr` is the string, 439480: the int
GameVar *GameVar_findSubVarByAttrString(GameVar *var, const char *attr, const char *value);
GameVar *GameVar_findSubVarByAttrInt(GameVar *var, const char *attr, int value);
// 439520: how many children have the name
int GameVar_countSubVarsByName(GameVar *var, const char *name);
// 439310: a new node of the type int
GameVar *GameVar_createInt(const char *name, int value);
// 438E80: a deep copy of the node, its attributes, optionally its children and its next siblings
GameVar *GameVar_ctorCopy(const GameVar *src, bool copyChildren, bool copySiblings);
// 439CD0: the var tree of an archive file, null without the file
GameVar *var_loadArchive(const Common::Path &path);

// The font reader of Ngi32.dll (eft.cpp): FONTnn.EFT files, see the header comment there
struct FontInfo {
	/** [0] height of a glyph row set, header +4 */
	int _height = 0;
	/** [1] spacing added to every glyph advance, header +8 */
	int _spacing = 0;
	/** [2] colour 0x00RRGGBB, ngiGetFntInfo sets 0xFFFF */
	uint32 _color = 0xFFFF;
	/** [3] the file */
	const byte *_file = nullptr;
	/** [4] header +12 */
	int _field4 = 0;
};

// ngiGetFntInfo (Ngi32 10001010F0): the file stays owned by the caller
void ngiGetFntInfo(const byte *file, FontInfo *info);
// ngiGetTextWidth (Ngi32 10006F20)
int ngiGetTextWidth(const FontInfo *info, const char *text);
// vrtPutText (Ngi32 10006DF0): the glyphs are drawn into the screen surface at (x, y)
void vrtPutText(const FontInfo *info, const char *text, int x, int y);

// ---- E2: dialogs (436D60 to 438510, 440230)
// A line of a dialog part, a (CString, int) pair of the original
struct DialogItem {
	Common::String _text; // +0
	int _soundId = 0; // +4
};

// CDialogPart (0x40 bytes, 436E80 and 436EF0): the lines of one speech and who says them
class DialogPart {
public:
	DialogPart();
	// CDialogPart_ctorFromVar (436EF0): dwFlags, nAniId, nId, nMoveId, a child per line
	explicit DialogPart(GameVar *var);

	// CDialogPart_getNextItem (4371D0): a new copy of the next line, the caller deletes it
	DialogItem *getNextItem();
	// CDialogPart_getRandomIndex (4372D0)
	int getRandomIndex();
	// CDialogPart_getRandomAniMovement (437310): null without movements
	Movement *getRandomAniMovement();
	// CDialogPart_saveState (437140), loadState (437190): the last line, for the flags 2 and 4
	bool saveState(GameVar *var);
	void loadState(GameVar *var);

	int _id = 0; // +4 nId
	int _flags = 0; // +8 dwFlags: 1 not blocking, 2 cycled, 4 once, 8 special
	int _aniId = 0; // +12 nAniId
	int _movementId = 0; // +16 nMoveId
	Common::Array<Movement *> _movements; // +20 the movements that are started at random while it talks, not owned
	Common::Array<DialogItem> _items; // +40
	int _lastIndex = -1; // +60
};

// The record of the talk queue of the controller (20 bytes)
struct DialogQueueEntry {
	int _queueId = 0; // +0 the message queue that waits for the talk
	AniObject *_ani = nullptr; // +4
	DialogPart *_part = nullptr; // +8
	int _counter = 0; // +12
	PSound *_sound = nullptr; // +16
};

// CDialogController (0x68 bytes, 437350 and 437410); it is the member +208 of the Scene
class DialogController {
public:
	DialogController();
	// CDialogController_ctorFromVar (437410): a part per child and the font of sFontName
	explicit DialogController(GameVar *var);
	~DialogController();

	// CDialogController_saveState (437650) and loadState (4376B0): the DIALOGPART_STATE nodes
	void saveState(GameVar *var);
	void loadState(GameVar *var);
	// CDialogController_isTalking (437710): 0 asks for any speech, else for one that is not special
	bool isTalking(int mode);
	// CDialogController_isObjectTalking (437760), isFirstSpeechBlocking (4377A0), isPartSpecial
	bool isObjectTalking(int aniId);
	bool isFirstSpeechBlocking();
	bool isPartSpecial(const DialogPart *part);
	// CDialogController_getPart (437830), getPartAniId (437860)
	DialogPart *getPart(int partId);
	int getPartAniId(int partId);
	// CDialogController_wrapText (437890): the lines of the current text, 766 pixels wide
	void wrapText();
	// CDialogController_say (437AC0), startItem (437B50): queueId is the message queue that waits
	int say(int partId, int queueId);
	int startItem(DialogPart *part, int queueId, bool newItem);
	// CDialogController_stopTalk (438110), removeEntry (4381E0)
	int stopTalk(int aniId);
	int removeEntry(int index);
	// CDialogController_update (4382E0), render (438440), resetEntry (438490)
	void update();
	void render();
	static int resetEntry(DialogQueueEntry *entry);

	Common::Array<DialogPart *> _parts; // +0 (CPtrList), owned
	Common::Array<DialogQueueEntry> _queue; // +28
	DialogItem *_current = nullptr; // +48 the line that is shown, owned
	int _currentAniId = 0; // +52 the ani that says it
	FontInfo _fontInfo; // +56 the record of ngiGetFntInfo (the height of a line is the first)
	Common::String _fontName; // +76 sFontName
	Common::Array<char *> _lines; // +80 the wrapped lines, they point into _current
	int _showText = 0; // +100 the subtitles are on
};

// 440230: the translucent box (alpha 127) under the text and its lines, the last one ends at y2
void dialog_drawTextBox(const FontInfo *fontInfo, char **lines, int count, int x1, int bottom, int x2, int color, int textDx, int pad);
// The dialogs of a scene are Scene::_popovichDialogs (+208); the scene deletes them
void Scene_freeDialogController(Scene *scene);

// ---- E2: message handlers (43ABC0, 443420, 440400); 43A330, 43ACA0 are in messagehandlers.cpp
int global_messageHandler3(Command *cmd);
int global_messageHandler4_sound(Command *cmd);
// Unk3_sub_4477A0 (440400): the group of an id gets the flag, the table is never filled
int Unk3_sub_4477A0(int id, int flag);
// 443C10, 443C30: the loader calls that need a loader
bool gameLoaderPreloadScene(int sceneId, int entranceId);
bool gameLoaderSetScene(int sceneId, int entranceId);
// 443CA0: the walking controller of the current scene
MctlCompound *getSc2MctlCompoundForCurrentScene();
// 443D30: the hero animation, from the current scene or the global ones
AniObject *getGameLoaderFieldFAAni();

// ---- E2: sprite scaling (43BFE0 to 43C6E0): 32 bit ARGB images, mode 0 box, 1 nearest, 2 bilinear
void bitmap_scaleRowNearest(uint32 *dst, const uint32 *src, int srcWidth, int dstWidth);
void bitmap_scaleNearest(uint32 *dst, const uint32 *src, int width, int height, double scale);
void bitmap_scaleBox(uint32 *dst, const uint32 *src, int width, int height, float scale);
void bitmap_scaleBilinear(uint32 *dst, const uint32 *src, int width, int height, float scale);

enum {
	kBitmapTypeARGB32 = 0x43428888 // 'CB' 0x88 0x88, the type of the bitmaps that bitmap_scale takes
};

// The scaled copy (the 32 byte footer of the original after the pixels is this record)
struct ScaledBitmap {
	uint32 *_pixels = nullptr; // _width * _height pixels, malloc, the caller frees
	int _x = 0;
	int _y = 0;
	int _width = 0;
	int _height = 0;
	int _type = 0;
	int _dataSize = 0; // 4 * _width * _height
};

// bitmap_scale (43C6E0): false if the type is not ARGB32; x and y of the source are copied
bool bitmap_scale(int x, int y, int width, int height, const uint32 *pixels, int type, float scale, int mode,
		ScaledBitmap *result);

// ---- E2: colours and files (43AE90 to 43B240)
void palette_rgb565to555_array(uint32 *palette); // 43AE90, 256 entries
void palette_rgb555to565_array(uint32 *palette); // 43AED0, 256 entries
uint32 color_rgb565to888(uint32 color); // 43AF10, the low 16 bits
uint32 color_rgb888to565(uint32 color); // 43AF40
// 43B160: the whole file, null without it; the caller frees it
byte *loadFileRaw(const Common::Path &path);
// 43B240
void writeFile(const Common::Path &path, const byte *data, uint32 size);
// ---- end E2 ----

// ---- X ----
// The project and the scenes are GameVar trees (children _subVars, attributes _firstChild);
// the functions of the loader take the GameLoader as the first argument (the original's this)

// The id table of gameobj.h (CSymbolTable 43CBF0, loaded by idNames_loadHeader 43CFE0)
class CSymbolTable {
public:
	// idNames_loadHeader (43CFE0)
	void loadHeader(const Common::Path &header);
	// CMapStringToWord_Lookup (43D870)
	bool lookup(const char *name, uint16 &id) const;

private:
	Common::HashMap<Common::String, uint16> _ids;
};

// var_loadXml (439AF0) with xml_startElement, xml_endElement, xml_createElementW, xml_addAttrsW and
// xml_addAttrW (439A80, 439AD0, 439A00, 4399C0, 4398A0); the file is read by an own reader
GameVar *var_loadXml(const Common::Path &fileName, const Common::Path &header);

// GameLoader (443DC0..447C40); the Sc2 record is the 312-byte tag of the original
bool GameLoader_loadXml(GameLoader *loader, const Common::Path &fileName); // 446E40
bool GameLoader_loadSceneXml(GameLoader *loader, int sceneId); // 447280
Scene *GameLoader_getOrLoadScene(GameLoader *loader, int sceneId); // 4473B0
bool GameLoader_loadScene(GameLoader *loader, int sceneId); // 444D20
bool GameLoader_unloadScene(GameLoader *loader, int sceneId); // 444C60
bool GameLoader_setScene(GameLoader *loader, int sceneId, int entranceId); // 446540
bool GameLoader_preloadScene(GameLoader *loader, int sceneId, int entranceId); // 445F00
bool GameLoader_updateContent(GameLoader *loader, int counterdiff); // 4468D0
bool GameLoader_saveScenePicAniInfos(GameLoader *loader, int sceneId); // 4453B0
bool GameLoader_writeSavegame(GameLoader *loader, Scene *scene, const char *fileName, const Common::String &description,
	bool isAutosave); // 445510
bool GameLoader_readSavegame(GameLoader *loader, Common::SeekableReadStream &stream); // 4459E0
void GameLoader_addVar(GameVar *var, GameVar *subvar); // 4458C0
void GameLoader_addScene(GameLoader *loader, Scene *scene); // 444850
void GameLoader_addSceneTagByFile(GameLoader *loader, int sceneId, const char *fileName); // 444B00
Sc2 *GameLoader_getSceneTag(GameLoader *loader, int sceneId); // 444C10
// the GameVar tree of popovich.xml (this+396); the logic tree (this+400) is GameLoader::_gameVar
GameVar *GameLoader_getGameVar(); // 446890
GameVar *GameLoader_getUserDataVar(); // 4477C0
// frees what the original keeps in the loader beyond the engine class: the project tree,
// the dialog states of the scenes and the global anis (GameLoader_dtor_ 443F90)
void GameLoader_dtor_(GameLoader *loader);
void GameLoader_freeSc2Extra(GameLoader *loader); // 4477E0

// The persistent anis that travel between the scenes (list at this+412)
bool GameLoader_addGlobalAni(GameLoader *loader, int sceneId, int aniId, int flags); // 447460
void GameLoader_detachGlobalAnis(GameLoader *loader); // 447660
void GameLoader_attachGlobalAnis(GameLoader *loader, Scene *scene); // 4476B0
AniObject *GameLoader_findGlobalAniById(GameLoader *loader, int aniId); // 447770

// openArchive (43BCB0): opens the library and makes it the current one
NGIArchive *openArchive(const Common::String &fileName);

// The logic variables: the children of the logic tree, found by their attribute "name" (stricmp)
int logicVar_inc(const char *name); // 449500
int logicVar_dec(const char *name); // 449530
void logicVar_set(const char *name, int value); // 449560
int logicVar_get(const char *name); // 449590
int logicVar_getState(const char *name, const char *state); // 4495C0

// The builders (454A70..4568B0); base is the path of the folder of the scene or of the animation
void GameObject_initFromXml(VisibleObject *object, GameVar *node); // 454A70
PictureObject *PictureObject_createFromXml(GameVar *node, const char *base); // 454B10
Command *Command_createFromXml(GameVar *node); // 454BF0
Movement *Movement_createFromXml(GameVar *node, const char *base, AniObject *ani); // 454EA0
Statics *Statics_createFromXml(GameVar *node, const char *base); // 455210
AniObject *StaticANIObject_createFromXml(GameVar *node, const char *base); // 4552F0
MessageQueue *MessageQueue_createFromXml(GameVar *node); // 455490
void Entrance_loadXml(Entrance &entrance, GameVar *node); // 4555B0
void PicAniInfo_loadXml(PicAniInfo &info, GameVar *node); // 455680
ReactPolygonal *ReactPolygonal_createFromXml(GameVar *node); // 455750
MctlCompound *MctlCompound_createFromXml(GameVar *node); // 455820
void Scene_createFromXml(GameLoader *loader, GameVar *node); // 455C00
WinPreloadItem PreloadItem_createFromXml(GameVar *node); // 4563B0
void InteractionController_loadXml(GameVar *node, InteractionController *controller); // 456400
void Inventory_loadXml(GameVar *node, Inventory2 *inventory); // 456590

// ---- end X ----

// ---- M ----

// heroYOffset (dword_47C218): the hero is this many pixels above the scene y in the grid space
const int heroYOffset = 80;

// CInputController, 0x8C bytes (IDB names CursorController_*), on the engine's CursorController
// Offsets in the comments are those of the original
class InputController : public CursorController {
public:
	// 28 bytes: the cursor per object id of a scene and its border points
	struct Context {
		int _sceneId; // +0
		int _count; // +4: ids _minId .. _maxId
		Common::Array<int> _cursors; // +8: the cursor id per object id, 0 for none
		Common::Array<Common::Point> _borderPoints; // +12 count, +16 points
		uint _minId; // +20
		uint _maxId; // +24

		Context() : _sceneId(0), _count(0), _minId(0), _maxId(0) {}
	};

	int _borderWidth; // +52: nBorderWidth
	int _defaultCursor; // +72: CURSOR_DEFAULT
	int _itnCursor; // +76: CURSOR_ITN
	int _goLeftCursor; // +80: CURSOR_GOLEFT
	int _goRightCursor; // +84: CURSOR_GORIGHT
	int _moveCursor; // +88: CURSOR_MOVE
	int _sceneId; // +96: nIdScene of the cursor table
	Common::Array<Context> _contexts; // +100
	int _currentContext; // +120: index in the contexts, -1 for none
	AniObject *_hero; // +124
	int _sceneWidth; // +128
	int _sceneHeight; // +132
	int (*_callback)(int *cursorId, int objectId, CObject *object); // +136

	InputController();
};

typedef int (*CursorCallback)(int *cursorId, int objectId, CObject *object);

// the input controller of the loader (made by GameLoader::GameLoader for popovich)
InputController *inputController(GameLoader *loader);

// 447F30: the input flags of the controller, 0 without a controller
int input_setInputFlags(int flags);
// 448460: the cursor table of the node (nIdScene, nBorderWidth, CURSOR children)
int CursorController_loadXml(InputController *ctrl, GameVar *var);
// 448600: CURSORCONTEXT and BORDERPOINT children for a scene
int CursorController_loadContextXml(InputController *ctrl, int sceneId, GameVar *var);
// 4488D0: index of the context of the scene, -1 for none
int CursorController_findContext(InputController *ctrl, int sceneId);
// 448900
void CursorController_freeItems(InputController *ctrl);
// 448980
int CursorController_update(InputController *ctrl);
// 448BE0
void CursorController_setCursorCallback(InputController *ctrl, CursorCallback callback);
// 448BF0
void CursorController_setScene(InputController *ctrl, int sceneId);
// 448C50: the command is a click, its position goes to the nearest border point
int CursorController_adjustToBorderPoint(InputController *ctrl, Command *cmd);

// 4509F0: an interaction of the current scene can run for the objects
bool interaction_canInteract(AniObject *subject, VisibleObject *object, int invId);

// A point of a path of CMctlGrid (12 bytes), the direction is 0..7 (N, E, S, W, NW, NE, SE, SW)
struct GridPathPoint {
	int _x;
	int _y;
	int _dir;
};

// The path found for one walk (40 bytes in the original)
struct GridPathInfo {
	int _objIndex; // +0
	int _startX; // +4
	int _startY; // +8
	int _targetX; // +12
	int _targetY; // +16
	int _dir; // +20
	int _targetDir; // +24
	Common::Array<GridPathPoint> _points; // +28 points, +32 count
	int _flag; // +36
};

// CMctlGrid, 0x54 bytes: the walk grid of popovich, cells of 20 x 20 px and a breadth first search
class MctlGrid : public MotionController {
public:
	// one of the 8 directions of an animation (24 bytes)
	struct Direction {
		int _staticsA; // +0: the statics of the movement
		int _staticsB; // +4: nIdStatics
		int _movementId; // +8: nIdMovement
		Movement *_movement; // +12
		int _stepX; // +16
		int _stepY; // +20

		Direction() : _staticsA(0), _staticsB(0), _movementId(0), _movement(nullptr), _stepX(0), _stepY(0) {}
	};

	// the walk data of one animation (200 bytes)
	struct AniRecord {
		int _objectId; // +0
		AniObject *_ani; // +4
		Direction _dirs[8]; // +8

		AniRecord() : _objectId(0), _ani(nullptr) {}
	};

	Common::Array<AniRecord> _records; // +16
	Common::Array<int> _cells; // +36
	int _cellWidth; // +52
	int _cellHeight; // +56
	int _cols; // +60
	int _rows; // +64
	AniHandler _aniHandler; // +72

	// 449940
	MctlGrid(int width = 800, int height = 600);
	~MctlGrid() override;

	// 449CF0
	void attachObject(AniObject *ani) override;
	// 449D50
	int detachObject(AniObject *ani) override;
	// 449D90
	void detachAllObjects() override;
	// 449DC0
	MessageQueue *startMove(AniObject *ani, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;
	// 449F10
	MessageQueue *makeQueue(AniObject *ani, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;

	// 449B00
	Common::Point getSizePx() const;
	// 449B20
	void setGridSize(int width, int height);
	// 44A6B0
	MessageQueue *makePathQueue(const GridPathInfo &info);
	// 44A800
	MessageQueue *makeSegmentQueue(int objIndex, int fromX, int fromY, int toX, int toY, int dir, int endDir);
	// 44AB10
	int getObjIndex(int objectId) const;
	// 44AB40
	static int fillData(AniObject *ani, AniRecord &record);
	// 44ABB0
	void clearCells();
	// 44AD10
	void setCellSize(int width, int height);
	// 44AD50
	int setCell(int x, int y, int value);
	// 44AD90
	int fillCells(int x0, int y0, int x1, int y1, int value);
	// 44AE50
	int getCell(int x, int y) const;
	// 44AE90: 0 path found, 1 no path, 2 start or target blocked
	int findPath(int startX, int startY, int targetX, int targetY, int flag, Common::Array<GridPathPoint> &points);
	// 44B820
	Common::Point lineStepCell(int x1, int y1, int x2, int y2) const;
	// 44B8C0
	void buildSearchTable();
	// 44BB10
	Common::Point pointToCell(int x, int y) const;
	// 44BC00
	int getDirByStatics(int index, int staticsId) const;
	// 44BC30
	int getDirByMovement(int index, int movementId) const;
	// 44BC60
	int getNearestDirByAni(int index, AniObject *ani);
	// 44BCE0
	static void setPathPoints(GridPathInfo &info, const Common::Array<GridPathPoint> &points);
	// 44BDF0
	Common::Point cellCenter(int col, int row) const;
	// 44BE20
	static int getDirection(int x1, int y1, int x2, int y2);
	// 44BEA0
	int isSameOrNeighbourCell(int x1, int y1, int x2, int y2) const;
	// 44BF20
	void buildPathPoints(int startX, int startY, int targetX, int targetY, int flag, Common::Array<GridPathPoint> &points,
		const Common::Array<GridPathPoint> &cellPath);
	// 44C2B0
	Common::Point snapToCell(int x, int y, int col, int row) const;
	// 44C670
	void shiftCells(int rows);
	// 44C750: nCellX, nCellY, gridX, gridY and the CELLS, ANIDESC children
	int loadXml(GameVar *var);
	// 44C850: ANIDESC with 8 MOVEMENTDIR children
	int loadAniDesc(GameVar *var);
};

// 44FD60 (MctlCompound::startMove of popovich): the first controller of the compound
MessageQueue *MctlCompound_startMove(MctlCompound *compound, AniObject *ani, float x, float y, int fuzzyMatch, int staticsId);
// 44FD90 (MctlCompound::makeQueue of popovich)
MessageQueue *MctlCompound_makeQueue(MctlCompound *compound, AniObject *ani, float x, float y, int fuzzyMatch, int staticsId);
// 450650
MotionController *MctlCompound_getMotionController(MctlCompound *compound, int index);

// 452090: the interactions of the scene sorted by scene, object id and state
void InteractionController_sortInteractions(InteractionController *controller, int sceneId);
// 4510A0
int InteractionController_handleInteraction(InteractionController *controller, AniObject *subject, VisibleObject *object, int invId);

// BehaviorController: the records are the engine's, the BEHAVIOR vars of the scenes are in a map
// 4525A0: returns dwPercent
int BehaviorMove_init(BehaviorMove *move, GameVar *var, Scene *scene);
// 4526E0: the smallest delay of the moves
uint BehaviorEntry_init(BehaviorAnim *entry, GameVar *var, Scene *scene, AniObject *ani);
// 4527B0
void BehaviorAni_initObjectBehavior(BehaviorAni *behavior, GameVar *var, Scene *scene, AniObject *ani);
// 452870
void BehaviorAni_initAmbientBehavior(BehaviorAni *behavior, GameVar *var, Scene *scene);
// 452940: the BEHAVIOR var of the scene is the one added by BehaviorController_addSceneVar
void BehaviorController_initBehavior(BehaviorController *controller, Scene *scene);
// 452E70
void BehaviorController_clearSceneVars();
// 452EC0
void BehaviorController_updateStaticAniBehavior(AniObject *ani, uint counter, const BehaviorAnim &entry);
// 453110: the move of the animation, the statics id and the queue (or movement) id
BehaviorMove *BehaviorController_getAniQueue(BehaviorController *controller, AniObject *ani, int staticsId, int queueId);
// 453240
void BehaviorController_updateBehavior(BehaviorAni *behavior, BehaviorAnim &entry);
// 453460
int BehaviorController_resetSceneVars(GameVar *var);
// 453470: index in the map of the scene vars, -1 for none
int BehaviorController_findSceneVar(int sceneId);
// 4534A0: the BEHAVIOR child of the scene node is copied into the map
int BehaviorController_addSceneVar(int sceneId, GameVar *var);

// ---- end M ----

// ---- F1 ----
// `this` of the originals is the first argument of the free functions; the IDB names are kept.


// The entry points of the engine (ngi.cpp, scenes.cpp, scene.cpp, input.cpp, messages.cpp)
// loadGam (401FE0): the start of the game, boot is the boot parameter (0 = default start scene)
bool load(int boot);
// doSetScene (402690)
bool doSetScene(const Entrance &entrance);
// game_newGame (402260)
bool restartGame();
// game_free (402370)
void GameLoader_freeMem();
// updateEvents: the events of the window (mainWindowProc 4091D0)
bool updateEvents();
// updateGame (40A790): true when a frame has to be run, elapsedMs since the last one
bool updateDue(uint32 elapsedMs);
extern int g_frameMs; // the dt given to GameLoader::updateContent, set per scene by setFrameRate
// The scene object of a scene id (the factory in dword_480008, 4013F0)
Scene *createSceneObject(int sceneId);
// The cursor update has no counterpart of its own: CursorController calls game_cursorCallback (M)
void updateCursorCommon();
// messageQueueCallback1 (401450)
void messageQueueCallback1(MessageQueue *queue, int par);
void messageQueueCallback1(int par);
// updateScreen (408FC0): the modal on top is over
void modalClosed();
// Saves, on the ScummVM slots: game_saveToFile (403A30), game_loadFromFile (403AE0)
bool saveGame(int slot, const Common::String &description);
bool loadGame(int slot);
bool canSaveGame();
// settings_loadFromRegistry (408A60), settings_storeToRegistry (408CD0): ConfMan
void loadVolumeFromRegistry();
void storeVolumeToRegistry();

// Globals of the framework (addresses of the original)
extern AniObject *g_alesha; // 47D1E0: ANI_ALESHA 317
extern AniObject *g_tihonAni; // 47D1F0: ANI_TIHON 400
extern AniObject *g_heroAni; // 47D1C0
extern Scene *g_inventoryScene; // 47D1B8
extern Scene *g_loadingScene; // 47D1BC: SC_LDR 10000
extern int g_scrollSpeed; // 47B568: 4, 6 after doSetScene (read by Scene_updateScrolling, scenes 46 and 48)
extern MotionController *g_sceneMctl; // 47EF0C: set by scene22_initScene, used by alesha_makeWalkQueue
extern bool g_autosaveArmed; // 47AA84: armed by message 111
extern bool g_frameThrottle; // 47AA14: cheat FASTER
extern bool g_debugMenu; // 47D1F8: cheat GUBED, read by the main menu
// The callbacks of the scene that doSetScene set (47D1CC, 47D1D0, 47EC80)
extern int (*g_sceneCursorCallback)(int *cursor, int objectId, CObject *arg3);
extern bool (*g_sceneEnterCallback)(Scene *scene, GameVar *var);
extern void (*g_sceneFrameCallback)();

// Frame rate (409FD0, 40A090)
void setFrameRate(int fps);
void initTiming();

// Settings (4015C0 to 4015F0)
void settings_setDetailLevel(int level);
int settings_getDetailLevel();
int settings_getShowSubtitles();
void settings_setShowSubtitles(int value);

// The game (401370 to 403B10)
int game_cursorCallback(int *cursor, int objectId, CObject *arg3);
void game_openMenu();
void cheat_typeKey(char key);
int game_messageHandler(Command *cmd);
void gameVars_resetTopValues();
void preload_init();
bool game_newGame();
void preload_unloadAniMovements(AniObject *ani);
void preload_unloadUnused();
void scene_preloadMovements(int sceneId);
bool preloadCallback(WinPreloadItem &pre, int flag);
bool game_saveToFile(const Common::String &fileName, const Common::String &description);
bool game_loadFromFile(const Common::String &fileName);
void savetemp_arm();
void savetemp_write(Command *cmd);
void savegame_setEntrance(int entranceId);

// Scenes (404380 to 404C10)
void scene_showPictures(Scene *scene, bool show);
bool AniObject_hitTestAlpha(AniObject *ani, int x, int y);
void scene_setDetailLevel(Scene *scene, int level);
void scene_loadBackgroundTiles(int sceneId, int lowSceneId);
void movement_loadTracked(AniObject *ani, int movementId);

// A 32 bit image (the DIB of Ngi32): the thumbnail and the backdrop of the menus (4048C0 to 404C10)
struct DibImage {
	int _width = 0;
	int _height = 0;
	Common::Array<uint32> _pixels;
};
uint32 pixel_average(uint32 a, uint32 b);
void image_scaleDown(DibImage &dst, const DibImage &src, double factor);
bool dib_scale(DibImage &dst, const DibImage &src, double factor);
void screen_makeThumbnail(DibImage &result);
void menu_makeBackdrop(Scene *scene, const DibImage *picture);
// inventory_joinItems (404B60): items a and b become item c
void inventory_joinItems(int a, int b, int c);

// Tihon, the follower (405750 to 406030): the controller object Block (47D1E8), 0x50 bytes
struct TihonSpot {
	int _x;
	int _y;
	int16 _staticsId;
};

struct Tihon {
	Common::Array<TihonSpot> _spots; // +4, +8
	int _idleTicks = 0; // +20
	int _idleLimit = 250; // +24
	int _walking = 0; // +28
	MctlGrid *_cellGrid = nullptr; // +32
	MotionController *_motion = nullptr; // +36
	int _tolX = 80; // +40
	int _tolY = 20; // +44
	int _aleshaX = 0; // +48
	int _aleshaY = 0; // +52
	int _tihonX = 0; // +56
	int _tihonY = 0; // +60
	int _targetX = 0; // +64
	int _targetY = 0; // +68
	int _flag72 = 0; // +72
	int _flag76 = 0; // +76
};

extern Tihon *g_tihon; // 47D1E8
void tihon_ctor(Tihon *tihon);
void tihon_dtor(Tihon *tihon);
void tihon_loadScenePositions(Tihon *tihon, int sceneId);
void tihon_clearPositions(Tihon *tihon);
void tihon_setCellGrid(Tihon *tihon, MctlGrid *grid);
void tihon_setMotion(Tihon *tihon, MotionController *motion);
void tihon_update(Tihon *tihon);
void tihon_updateBlockedCells(AniObject *ani, MctlGrid *grid);
void tihon_fixZ();
bool tihon_isFarFromTargetAndHero(Tihon *tihon, int x, int y);
void tihon_tickWander(Tihon *tihon);
void tihon_pickRandomSpot(Tihon *tihon);
void tihon_retarget(Tihon *tihon);
bool tihon_isOutsideBox(Tihon *tihon, int x, int y, int boxX, int boxY);
bool tihon_canWander(Tihon *tihon);
void tihon_decideWander(Tihon *tihon);
void tihon_startWalk(Tihon *tihon, int x, int y, int staticsId, Command *first, Command *last);
Common::Point tihon_getSpotForStatic(Tihon *tihon, int16 staticsId);
// the original name: Tihon is the one that talks (400) while the scene dialog runs
bool tihon_isScrollObject();

// The talking horse (404E40 to 405710): a modal object, ANI_HORSE 1676
class Horse : public BaseModalObject {
public:
	Horse();
	~Horse() override;

	// slot 5: the original has none
	bool pollEvent() override { return false; }
	// horse_handleMessage (405710)
	bool handleMessage(Command *cmd) override;
	// horse_init (4056B0)
	bool init(int counterdiff) override;
	// horse_update (4055B0)
	void update() override;
	void saveload() override {}

	// horse_getAppearFadeIds (4050F0)
	bool getAppearFadeIds(int16 talkId, int16 &appear, int16 &fade) const;
	// horse_getAnchorPos (4055F0)
	Common::Point getAnchorPos(int direction) const;
	// Scene_runQueueByIdWithAni (404000): the horse dtor runs a queue of the scene
	static bool runQueueCopy(int queueId, int flags);
	// horse_startTalk (405150)
	bool startTalk(int direction, uint talkId, int16 pictureId);

	int _aniId = 1676; // +20
	PictureObject *_picture = nullptr; // +16
	MessageQueue *_queue = nullptr; // +8
	AniObject *_ani = nullptr; // +24
	int _anchorOfsX = 60; // +28
	int _anchorOfsY = 40; // +32
	int _movements[4][5]; // +36: per direction appear, talk1 to talk3 and fade
};

extern Horse *g_horse; // 47D1E4

// The hint button of the HUD (406450 to 406630), 0x2C bytes
struct HintButton {
	Common::Array<PictureObject *> _pictures; // the CPtrList: head 2490 normal, tail 2491 hover
	int _x = 700; // +28
	int _y = 530; // +32
	PictureObject *_marker = nullptr; // +36
	PictureObject *_current = nullptr; // +40
};

extern HintButton *g_hintButton; // 47D1EC
void hintButton_ctor(HintButton *button);
void hintButton_dtor(HintButton *button);
void hintButton_setState(HintButton *button, int state);
void hintButton_render(HintButton *button);
void hintButton_setPos(HintButton *button, int x, int y);
void hintButton_resetPos(HintButton *button);

// The debug object filter (406070 to 406420), cheat ILTER: the global 47D420
struct DbgFilter {
	int _selectedId = 0; // +4
	int _backgroundSounds = 0; // +8
	int _enabled = 0; // +12
	char _name[260] = ""; // +16, the name of the selected object
	Scene *_scene = nullptr; // +20
};

extern DbgFilter g_dbgFilter;
int dbgFilter_messageHandler(Command *cmd);
void dbgFilter_setEnabled(DbgFilter *filter, bool enabled);
void dbgFilter_selectNext(DbgFilter *filter);
void dbgFilter_selectPrev(DbgFilter *filter);
void dbgFilter_setBackgroundSounds(DbgFilter *filter, int value);
bool dbgFilter_filter(DbgFilter *filter, Command *cmd);
void dbgFilter_setScene(DbgFilter *filter, Scene *scene);
void dbgFilter_updateName(DbgFilter *filter);
bool dbgFilter_isEnabled(const DbgFilter *filter);
int dbgFilter_getBackgroundSounds(const DbgFilter *filter);
void dbgFilter_selectObject(DbgFilter *filter, AniObject *ani);

// Alesha (40FD60, 40FE00), shared by the scenes
void alesha_alignToMovementEnd(int staticsId);
MessageQueue *alesha_makeWalkQueue(int x, int y, int align, Command *extra);

// The music and the sound streams on the mixer (406990 to 4071A0)
bool initSound();
bool stopAllSoundStreams();
void music_onTrackEnd();
bool startSoundStream1(const Common::Path &path);
bool music_playTrack(int index);
bool stopSoundStream2();
bool setMusicVolume(int volume);
int getMusicVolume();
bool snd_toggleMute(bool mute);
bool music_sameTrackList(GameVar *musicVar);
bool music_load(GameVar *musicVar);
void music_tick();
bool music_setTrackEnabled(int index, bool enabled);
// the music state that the credits keep (47D468, 0xB6C bytes) and bring back
void *music_saveState();
void music_restoreState(void *saved);


// ---- end F1 ----

// ---- F2 ----

// UI framework, menus, dialogs, credits, intro, logo (ui.cpp, menus.cpp, ui.h)
// credits_create (422C50): the credits modal on top
int credits_create();
// uiScreen_initRuntimeStruct (423210)
int uiScreen_initRuntimeStruct(int *cursor, int objectId, CObject *arg3);
// intro_messageHandler (423220): message handler of the intro movies, registered by loadGam
int intro_messageHandler(Command *cmd);
// intro_playIntro1 (423440)
int intro_playIntro1();
// the black screen that vrtRectangle and vrtFlush make before a video (video.cpp)
void video_clearScreen();

// The Sound (0xD8) and the SoundList (0x18) of popovich: PSound, PSoundList (sound.cpp)
class PSound;
class PSoundList;
// sound_findById (4292B0)
PSound *sound_findById(int id);
// sound_playById (4292F0): (id, DirectSound flags, ani id, ani copy id); 1 when it exists
int sound_playById(int id, int flags, int aniId, int aniCopyId);
// sound_stopById (429320)
int sound_stopById(int id);
// soundLists_updatePanAll (429350)
void soundLists_updatePanAll();
// soundLists_stopAll (4293A0)
void soundLists_stopAll();
// soundLists_fadeOutAndStop (4293F0)
void soundLists_fadeOutAndStop(uint ms);
// soundLists_pauseAll (429450), soundLists_resumeAll (4294A0)
void soundLists_pauseAll();
void soundLists_resumeAll();
// preload_unloadSounds (402450) of every list: the sounds that are not in the array are freed
void soundLists_freeExcept(const Common::Array<PSound *> &kept);
// SoundList_ctor (428E30), SoundList_loadFromVar (429050): a list registers itself globally
PSoundList *SoundList_create();
bool SoundList_loadFromVar(PSoundList *list, int sceneId, GameVar *var);
// SoundList deleting dtor (428EB0, 428ED0): leaves the global array
void SoundList_destroy(PSoundList *list);
void SoundList_updateVolume(PSoundList *list);
PSound *SoundList_getSound(PSoundList *list, int id);



// ---- end F2 ----

} // End of namespace Popovich

} // End of namespace NGI

#endif
