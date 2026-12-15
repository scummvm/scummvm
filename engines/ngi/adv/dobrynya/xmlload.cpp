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

#include "common/scummsys.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

// GameVar_getAttrInt (439500), GameVar_getAttrString (439580): a missing attribute gives 0
int varInt(GameVar *node, const char *name) {
	return node ? node->getAttrAsInt(name) : 0;
}

Common::String varText(GameVar *node, const char *name) {
	const char *text = node ? node->getAttrAsString(name) : nullptr;

	return text ? text : "";
}

bool isNamed(GameVar *node, const char *name) {
	return !strcmp(node->_varName.c_str(), name);
}

// the controller of a MCTLGRID or MCTLPERSPECTIVEGRID node, none for another node or a failed load
MotionController *controllerFromXml(GameVar *node) {
	MctlGrid *grid = nullptr;

	if (isNamed(node, "MCTLGRID"))
		grid = new MctlGrid(800, 600);
	else if (isNamed(node, "MCTLPERSPECTIVEGRID"))
		grid = new MctlPerspectiveGrid(800, 600);

	if (grid && !grid->loadXml(node)) {
		delete grid;
		grid = nullptr;
	}

	return grid;
}

} // End of anonymous namespace

// Entrance_loadXml (455670)
void Entrance_loadXml(Entrance &entrance, GameVar *node) {
	entrance._title = varText(node, "title");
	entrance._sceneId = varInt(node, "nIdScene");
	entrance._id = varInt(node, "nIdHint");
	entrance._queueId = varInt(node, "nIdQueue");
	entrance._heroId = varInt(node, "nIdHero");
	entrance._fromSaveQueueId = varInt(node, "nIdFromSaveQueue");
}

// MctlCompound_createFromXml (455900): the grids may be perspective, a zone takes the next node
MctlCompound *MctlCompound_createFromXml(GameVar *node) {
	MctlCompound *compound = g_ngi->_game->createMctlCompound();
	GameVar *current = node->_subVars;
	const int numChildren = varInt(node, "nNumChildren");

	for (int i = 0; i < numChildren; i++) {
		MctlItem *item = new MctlItem();

		if (current) {
			if (isNamed(current, "MCTLREACTZONE")) {
				item->_movGraphReactObj.reset(Popovich::ReactPolygonal_createFromXml(current));
				current = current->_nextVarObj;

				if (current)
					item->_motionControllerObj.reset(controllerFromXml(current));
			} else {
				item->_motionControllerObj.reset(controllerFromXml(current));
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

// Scene_loadXmlNode (455E40): the scene is made by Scene_ctorFromXml, the entrances are 316 bytes
void Scene_loadXmlNode(GameLoader *loader, GameVar *node) {
	const char *fileName = node->getAttrAsString("szXmlFile");

	if (fileName) {
		Popovich::GameLoader_addSceneTagByFile(loader, static_cast<int16>(varInt(node, "id")), fileName);
		return;
	}

	Popovich::PopScene *scene = Lostpilots::Scene_ctorFromXml(node);

	// the queues of a scene are looked up by their id (the entrance queue)
	for (uint i = 0; i < scene->_messageQueues.size(); i++)
		scene->_messageQueues[i]->_sceneKey = scene->_messageQueues[i]->_id;

	const int numStates = Popovich::GameVar_countSubVarsByName(node, "OBJSTATE");
	const int numEntrances = Popovich::GameVar_countSubVarsByName(node, "ENTRANCE");
	PicAniInfoList defPicAniInfos;
	Common::Array<Entrance> entrances;
	MctlCompound *compound = nullptr;
	uint stateIndex = 0;
	uint entranceIndex = 0;

	defPicAniInfos.resize(numStates);
	entrances.resize(numEntrances);

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (isNamed(child, "ENTRANCE")) {
			if (entranceIndex < entrances.size())
				Entrance_loadXml(entrances[entranceIndex], child);

			entranceIndex++;
		} else if (isNamed(child, "OBJSTATE")) {
			if (stateIndex < defPicAniInfos.size())
				Popovich::PicAniInfo_loadXml(defPicAniInfos[stateIndex], child);

			stateIndex++;
		} else if (isNamed(child, "MCTLCOMPOUND")) {
			compound = MctlCompound_createFromXml(child);
		}
	}

	// the record of the scene in the loader and the tag of the project
	Sc2 *record = Popovich::GameLoader_getSceneTag(loader, scene->_sceneId);

	if (record) {
		record->_scene = scene;

		SceneTag *tag = g_ngi->_gameProject->findSceneTag(scene->_sceneId);

		if (tag)
			tag->_scene = scene;
	} else {
		Popovich::GameLoader_addScene(loader, scene);
		record = Popovich::GameLoader_getSceneTag(loader, scene->_sceneId);
	}

	record->_defPicAniInfos = defPicAniInfos;
	record->_entranceData = entrances;
	record->_motionController = compound;
}

// InteractionController_loadXml (4561A0): the queue comes from MessageQueue_ctorFromXml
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
		interact->_objectState1 = varInt(child, "dwHeroStateMask");
		interact->_objectState2 = varInt(child, "dwObjStateMask");
		interact->_heroOffsetX = varInt(child, "ptOfs.x");
		interact->_heroOffsetY = varInt(child, "ptOfs.y");
		interact->_sceneId = varInt(child, "nSceneTag");
		interact->_flags = varInt(child, "dwFlags");

		// the original takes the queue of the first child without a test
		if (child->_subVars)
			interact->_messageQueue = Lostpilots::queueFromXml(child->_subVars);

		controller->addInteractWin(interact);
	}
}

// Inventory_loadXml (456360): the items carry the recipes of the combinations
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

		for (GameVar *recipeNode = child->_subVars; recipeNode; recipeNode = recipeNode->_nextVarObj) {
			InventoryRecipe recipe;

			recipe.itemId = static_cast<int16>(varInt(recipeNode, "wIdItem"));
			recipe.flags = static_cast<byte>(varInt(recipeNode, "UnionFlags"));

			for (GameVar *result = recipeNode->_subVars; result; result = result->_nextVarObj) {
				InventoryResult made;

				made.itemId = static_cast<int16>(varInt(result, "wIdItemRes"));
				made.count = static_cast<byte>(varInt(result, "nResItemCount"));
				recipe.results.push_back(made);
			}

			item.recipes.push_back(recipe);
		}

		inventory->addPoolItem(item);
	}
}

} // End of namespace Dobrynya

} // End of namespace NGI
