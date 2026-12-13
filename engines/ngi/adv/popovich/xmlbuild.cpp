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

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/sound.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

namespace {

// GameVar_getAttrInt (439670), GameVar_getAttrString (4396A0): a missing node or attribute gives 0
int varInt(GameVar *node, const char *name) {
	return node ? node->getAttrAsInt(name) : 0;
}

const char *varString(GameVar *node, const char *name) {
	return node ? node->getAttrAsString(name) : nullptr;
}

// CString::CString(const char *): a null pointer is the empty string
Common::String varText(GameVar *node, const char *name) {
	const char *text = varString(node, name);

	return text ? text : "";
}

bool isNamed(GameVar *node, const char *name) {
	return !strcmp(node->_varName.c_str(), name);
}

// GameVar_countSubVarsByName (439520)
int countSubVarsByName(GameVar *node, const char *name) {
	int count = 0;

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (!scumm_stricmp(child->_varName.c_str(), name))
			count++;
	}

	return count;
}

} // End of anonymous namespace

// GameObject::initFromXml (454A70): the position goes through the virtual SetPos
void GameObject_initFromXml(VisibleObject *object, GameVar *node) {
	object->_id = static_cast<int16>(varInt(node, "id"));

	const int y = varInt(node, "y");
	const int x = varInt(node, "x");

	object->setPos(x, y);
	object->_z = varInt(node, "z");
	object->setFlags(static_cast<int16>(varInt(node, "dwFlags")));
	object->_objectFlags = varInt(node, "dwPersistFlags");
	object->_title = varText(node, "title");
}

// PictureObject (XML) (454B10)
PictureObject *PictureObject_createFromXml(GameVar *node, const char *base) {
	const Common::String fileName = Common::String::format("%s%08i.dib", base, varInt(node, "id"));
	PictureObject *picture = PictureObject_ctor(fileName.c_str(), 0);

	GameObject_initFromXml(picture, node);

	const byte alpha = static_cast<byte>(varInt(node, "nAlpha"));

	if (alpha)
		picture->_picture->setAlpha(alpha);

	picture->setOXY2();

	return picture;
}

// Command (XML) (454BF0): the iId 63 makes the command of the states of the objects
Command *Command_createFromXml(GameVar *node) {
	const int kind = varInt(node, "iId");
	Command *command;

	if (kind == 63) {
		ObjstateCommand *state = new ObjstateCommand();

		state->_objCommandName = varText(node, "sObject");
		state->_value = varInt(node, "dwState");
		command = state;
	} else {
		command = new Command();
		command->_objtype = kObjTypeExCommand;
	}

	command->_cmd = kind;
	command->_parentId = static_cast<int16>(varInt(node, "oWho"));
	command->_x = varInt(node, "cpXY.x");
	command->_y = varInt(node, "cpXY.y");
	command->_sceneClickX = varInt(node, "cpXYStep.x");
	command->_sceneClickY = varInt(node, "cpXYStep.y");
	command->_oneShot = varInt(node, "cpReserved.x");
	command->_armed = varInt(node, "cpReserved.y");
	command->_z = varInt(node, "iZ");
	command->_invId = varInt(node, "iZStep");
	command->_param = varInt(node, "iReserved");
	command->_auxParam = varInt(node, "iReserved2");
	command->_messageNum = varInt(node, "iNum");
	command->_excFlags = varInt(node, "dwFlags");
	command->_parId = varInt(node, "dwParent");
	command->_wait = varInt(node, "bWait");
	command->_field_3C = varInt(node, "bFree");

	return command;
}

// Movement (XML) (454EA0): a mirror movement is not stored, the end statics replaces the last phase
Movement *Movement_createFromXml(GameVar *node, const char *base, AniObject *ani) {
	if (varInt(node, "nIdMirror"))
		return nullptr;

	Movement *movement = new Movement();

	movement->_id = static_cast<int16>(varInt(node, "id"));
	movement->_title = varText(node, "title");

	const int prevId = varInt(node, "nIdPrev");
	const int nextId = varInt(node, "nIdNext");

	for (uint i = 0; i < ani->_staticsList.size(); i++) {
		Statics *statics = ani->_staticsList[i];

		if (prevId == static_cast<uint16>(statics->_id))
			movement->_prevStatic = statics;

		if (nextId == static_cast<uint16>(statics->_id))
			movement->_nextStatic = statics;

		if (movement->_prevStatic && movement->_nextStatic)
			break;
	}

	movement->_prevStepX = varInt(node, "nPrevStepX");
	movement->_prevStepY = varInt(node, "nPrevStepY");
	movement->_nextStepX = varInt(node, "nNextStepX");
	movement->_nextStepY = varInt(node, "nNextStepY");
	movement->_loopDelay = varInt(node, "dwLoopDelay");

	if (varInt(node, "bUseAuto") != 1)
		movement->_link = 0;

	const int numPhases = varInt(node, "dwNumPhases");
	const Common::String folder = Common::String::format("%s%08i\\", base, static_cast<uint16>(movement->_id));
	int count = 0;

	// the original makes the array of the steps with dwNumPhases entries
	movement->_framePosOffsets.resize(MAX(numPhases, 0) + 2);

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (!isNamed(child, "PHASE"))
			continue;

		if (static_cast<uint>(count) >= movement->_framePosOffsets.size())
			movement->_framePosOffsets.resize(count + 2);

		movement->_framePosOffsets[count].x = varInt(child, "csStep.x");
		movement->_framePosOffsets[count].y = varInt(child, "csStep.y");

		const Common::String fileName = Common::String::format("%s%08i.%03i", folder.c_str(), static_cast<uint16>(movement->_id), count);
		Phase *phase = new Phase(Common::Path(fileName));

		GameVar *first = child->_subVars;

		if (first && isNamed(first, "COMMAND"))
			phase->setCommand(Command_createFromXml(first));

		phase->_delay = static_cast<int16>(varInt(child, "iPouse"));
		movement->_phases.push_back(phase);
		count++;
	}

	// the last phase of the file is the end statics
	if (!movement->_phases.empty()) {
		delete movement->_phases.back();
		movement->_phases.pop_back();
	}

	movement->_phases.push_back(movement->_nextStatic);

	// Movement_setFrame (433BD0) with the current frame
	movement->updateCurrDynamicPhase();

	return movement;
}

// Statics (XML) (455210)
Statics *Statics_createFromXml(GameVar *node, const char *base) {
	if (varInt(node, "nIdMirror"))
		return nullptr;

	const int id = varInt(node, "id");
	const Common::String fileName = Common::String::format("%s%08i.dib", base, id);
	Statics *statics = new Statics(Common::Path(fileName));

	statics->_title = varText(node, "title");
	statics->_id = static_cast<uint16>(id);

	return statics;
}

// StaticANIObject (XML) (4552F0)
AniObject *StaticANIObject_createFromXml(GameVar *node, const char *base) {
	if (varInt(node, "iCopy"))
		return nullptr;

	AniObject *ani = new AniObject();

	GameObject_initFromXml(ani, node);

	const Common::String folder = Common::String::format("%s%08i\\", base, static_cast<uint16>(ani->_id));

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (isNamed(child, "STATICS")) {
			Statics *statics = Statics_createFromXml(child, folder.c_str());

			if (statics)
				ani->_staticsList.push_back(statics);
		} else if (isNamed(child, "MOVEMENT")) {
			Movement *movement = Movement_createFromXml(child, folder.c_str(), ani);

			if (movement)
				ani->_movements.push_back(movement);
		}
	}

	if (ani->_objectFlags & 0x10000)
		ani->setFlags(ani->_flags | 4);

	return ani;
}

// MessageQueue (XML) (455490)
MessageQueue *MessageQueue_createFromXml(GameVar *node) {
	MessageQueue *queue = new MessageQueue();

	queue->_title = varText(node, "title");
	queue->_id = static_cast<int16>(varInt(node, "iDataId"));
	queue->setFlags(varInt(node, "dwFlags"));
	queue->_parId = varInt(node, "iParentId");

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (!isNamed(child, "COMMAND"))
			continue;

		Command *command = Command_createFromXml(child);

		command->_excFlags |= 2;
		queue->addCommandToEnd(command);
	}

	return queue;
}

// Entrance (XML) (4555B0): the function name of entrFunct (+12) is not kept, nothing reads it
void Entrance_loadXml(Entrance &entrance, GameVar *node) {
	entrance._title = varText(node, "title");
	entrance._sceneId = varInt(node, "nIdScene");
	entrance._id = varInt(node, "nIdHint");
	entrance._queueId = varInt(node, "nIdQueue");
	entrance._heroId = 0;
}

// PicAniInfo (XML) (455680)
void PicAniInfo_loadXml(PicAniInfo &info, GameVar *node) {
	info.type = varInt(node, "dwObjType");
	info.objectId = static_cast<int16>(varInt(node, "nId"));
	info.copyId = varInt(node, "iCopy");
	info.sceneId = static_cast<int16>(varInt(node, "nParentScene"));
	info.ox = varInt(node, "x");
	info.oy = varInt(node, "y");
	info.priority = varInt(node, "z");
	info.staticsId = static_cast<int16>(varInt(node, "nIdStatics"));
	info.movementId = static_cast<int16>(varInt(node, "nIdMovement"));
	info.curFrame = static_cast<int16>(varInt(node, "nMovementPhase"));
	info.flags = static_cast<int16>(varInt(node, "wFlags"));
	info.objectFlags = varInt(node, "dwExFlags");
	info.targetFrame = varInt(node, "nStopPhase");
}

// ReactPolygonal (XML) (455750)
ReactPolygonal *ReactPolygonal_createFromXml(GameVar *node) {
	ReactPolygonal *react = new ReactPolygonal();
	const int numPoints = varInt(node, "iNumPoints");

	react->_points.resize(MAX(numPoints, 0));

	uint i = 0;

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj, i++) {
		// the original writes every child into the array of iNumPoints points
		if (i >= react->_points.size())
			break;

		react->_points[i].x = varInt(child, "x");
		react->_points[i].y = varInt(child, "y");
	}

	react->create();

	return react;
}

// MctlCompound (XML) (455820): an item takes a MCTLREACTZONE with the MCTLGRID that follows it
MctlCompound *MctlCompound_createFromXml(GameVar *node) {
	MctlCompound *compound = new MctlCompound();
	GameVar *current = node->_subVars;
	const int numChildren = varInt(node, "nNumChildren");

	for (int i = 0; i < numChildren; i++) {
		MctlItem *item = new MctlItem();

		if (current) {
			if (isNamed(current, "MCTLREACTZONE")) {
				item->_movGraphReactObj.reset(ReactPolygonal_createFromXml(current));
				current = current->_nextVarObj;

				if (current && isNamed(current, "MCTLGRID")) {
					MctlGrid *grid = new MctlGrid(800, 600);

					grid->loadXml(current);
					item->_motionControllerObj.reset(grid);
				}
			} else if (isNamed(current, "MCTLGRID")) {
				MctlGrid *grid = new MctlGrid(800, 600);

				grid->loadXml(current);
				item->_motionControllerObj.reset(grid);
			}
		}

		compound->_motionControllers.push_back(item);

		// the original reads the next node of a missing node
		if (!current)
			break;

		current = current->_nextVarObj;
	}

	return compound;
}

// Scene (XML) (455C00): a SCENE with szXmlFile names the file, the scene is made when loaded
void Scene_createFromXml(GameLoader *loader, GameVar *node) {
	const char *fileName = varString(node, "szXmlFile");

	if (fileName) {
		GameLoader_addSceneTagByFile(loader, static_cast<int16>(varInt(node, "id")), fileName);
		return;
	}

	PopScene *scene = new PopScene();

	scene->_sceneName = varText(node, "title");
	scene->_sceneId = static_cast<int16>(varInt(node, "id"));
	scene->_lowDetailId = static_cast<int16>(varInt(node, "LowDetailId"));

	const int numStates = countSubVarsByName(node, "OBJSTATE");
	const int numEntrances = countSubVarsByName(node, "ENTRANCE");
	PicAniInfoList defPicAniInfos;
	Common::Array<Entrance> entrances;

	defPicAniInfos.resize(numStates);
	entrances.resize(numEntrances);

	const int partsX = varInt(node, "nPartsX");
	const int partsY = varInt(node, "nPartsY");
	int width = 0;
	int height = 0;
	bool alpha = false;

	scene->setBigPictureGrid(partsX, partsY);

	for (int x = 0; x < partsX; x++) {
		int tileWidth = 0;

		height = 0;

		for (int y = 0; y < partsY; y++) {
			BigPicture *tile = new BigPicture(Common::Path(genSceneAssetPath(scene->_sceneId, x + y * partsX)));

			scene->setBigPicture(tile, x, y);

			const Dims size = tile->getDimensions();

			tileWidth = size.x;
			height += size.y;

			const Bitmap *bitmap = tile->getPixelData();

			// the formats with an alpha channel
			if (bitmap && (bitmap->_type == 0x43428888 || bitmap->_type == 0x43428008 || bitmap->_type == 0x43420888))
				alpha = true;
		}

		width += tileWidth;
	}

	// the picture of the size of the whole background, without pixels
	Bitmap *bitmap = new Bitmap();

	bitmap->_x = 0;
	bitmap->_y = 0;
	bitmap->_width = width;
	bitmap->_height = height;
	bitmap->_type = alpha ? 0x43428888 : 0x43420565;

	PictureObject *background = new PictureObject(bitmap);

	background->_picture->setFlag1(true);
	scene->_pictureObjects.insert_at(0, background);

	const Common::String folder = Common::String::format("%08i\\", static_cast<uint16>(scene->_sceneId));
	MctlCompound *compound = nullptr;
	uint stateIndex = 0;
	uint entranceIndex = 0;

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (isNamed(child, "PICTURE")) {
			scene->_pictureObjects.push_back(PictureObject_createFromXml(child, folder.c_str()));
		} else if (isNamed(child, "ANI")) {
			AniObject *ani = StaticANIObject_createFromXml(child, folder.c_str());

			if (ani) {
				ani->_sceneId = scene->_sceneId;
				scene->addStaticAni(ani, true);
			}
		} else if (isNamed(child, "ENTRANCE")) {
			if (entranceIndex < entrances.size())
				Entrance_loadXml(entrances[entranceIndex], child);

			entranceIndex++;
		} else if (isNamed(child, "QUEUE")) {
			MessageQueue *queue = MessageQueue_createFromXml(child);

			queue->_sceneKey = queue->_id;
			scene->_messageQueues.push_back(queue);
		} else if (isNamed(child, "OBJSTATE")) {
			if (stateIndex < defPicAniInfos.size())
				PicAniInfo_loadXml(defPicAniInfos[stateIndex], child);

			stateIndex++;
		} else if (isNamed(child, "MCTLCOMPOUND")) {
			compound = MctlCompound_createFromXml(child);
		} else if (isNamed(child, "DIALOGS")) {
			scene->_popovichDialogs = new DialogController(child);
		}
	}

	if (!scene->_sounds)
		scene->_sounds = SoundList_create();

	SoundList_loadFromVar(scene->_sounds, scene->_sceneId, node);

	if (!scene->_popovichDialogs)
		scene->_popovichDialogs = new DialogController();

	// the record of the scene in the loader and the tag of the project
	Sc2 *record = GameLoader_getSceneTag(loader, scene->_sceneId);

	if (record) {
		record->_scene = scene;

		SceneTag *tag = g_ngi->_gameProject->findSceneTag(scene->_sceneId);

		if (tag)
			tag->_scene = scene;
	} else {
		GameLoader_addScene(loader, scene);
		record = GameLoader_getSceneTag(loader, scene->_sceneId);
	}

	record->_defPicAniInfos = defPicAniInfos;
	record->_entranceData = entrances;
	record->_motionController = compound;

	GameVar *grids = node->getSubVarByName("GRIDOBJECTSLIST");

	if (grids)
		scene->_gridList.loadFromVar(grids);
}

// PreloadItem (XML) (4563B0)
WinPreloadItem PreloadItem_createFromXml(GameVar *node) {
	WinPreloadItem item;

	item.preloadId1 = varInt(node, "nIdSrcScene");
	item.preloadId2 = varInt(node, "nIdSrcHint");
	item.sceneId = varInt(node, "nIdDestScene");
	item.param = varInt(node, "nIdDestHint");

	return item;
}

// InteractionController (XML) (456400)
void InteractionController_loadXml(GameVar *node, InteractionController *controller) {
	controller->_defaultHeroId = static_cast<int16>(varInt(node, "nDefaultHeroId"));

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (!isNamed(child, "INTERACTION"))
			continue;

		Interact *interact = new Interact();

		interact->_actionName = varText(child, "title");
		interact->_objectId = static_cast<int16>(varInt(child, "nObjectId"));
		interact->_heroId = static_cast<int16>(varInt(child, "nHeroId"));
		interact->_cursorObjectId = static_cast<int16>(varInt(child, "nInvId"));
		interact->_objectStaticId = static_cast<int16>(varInt(child, "nObjStaticsId"));
		interact->_heroStaticId = static_cast<int16>(varInt(child, "nHeroStaticsId"));
		interact->_objectState2 = varInt(child, "dwHeroStateMask");
		interact->_objectState1 = varInt(child, "dwObjStateMask");
		interact->_heroOffsetX = varInt(child, "ptOfs.x");
		interact->_heroOffsetY = varInt(child, "ptOfs.y");
		interact->_sceneId = varInt(child, "nSceneTag");
		interact->_flags = varInt(child, "dwFlags");

		// the original takes the queue of the first child without a test
		if (child->_subVars)
			interact->_messageQueue = MessageQueue_createFromXml(child->_subVars);

		controller->addInteractWin(interact);
	}
}

// Inventory (XML) (456590)
void Inventory_loadXml(GameVar *node, Inventory2 *inventory) {
	inventory->setSceneId(static_cast<int16>(varInt(node, "InvSceneId")));

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (!isNamed(child, "INVITEM"))
			continue;

		InventoryPoolItem item = InventoryPoolItem();

		item.id = static_cast<int16>(varInt(child, "wId"));
		item.pictureObjectNormal = static_cast<int16>(varInt(child, "wImgInPlace"));
		item.pictureObjectId1 = static_cast<int16>(varInt(child, "wImgOnCursor"));
		item.pictureObjectHover = static_cast<int16>(varInt(child, "wImgInPlaceHot"));
		item.pictureObjectSelected = static_cast<int16>(varInt(child, "wImgInPlaceSelected"));
		item.pictureObjectExtra = static_cast<int16>(varInt(child, "wImgDescription"));
		item.field_A = static_cast<int16>(varInt(child, "wMax"));
		item.field_C = varInt(child, "nState");
		item.flags = varInt(child, "dwFlags");
		inventory->addPoolItem(item);
	}
}

} // End of namespace Popovich

} // End of namespace NGI
