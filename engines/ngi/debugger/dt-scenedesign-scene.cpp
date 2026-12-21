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

// The provider of the shared Scene: fullpipe, pilot7, popovich, dobrynya and the XML games
// (201501 on)

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/statics.h"
#include "ngi/zcontroller.h"
#include "ngi/aw/pilot7/framework.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-graphics-data.h"
#include "ngi/debugger/dt-scenedesign-data.h"

namespace NGI {

// the friend of the engine classes that keep what the tool shows private (interaction.h,
// sceneobjects.h)
struct SceneDesignAccess {
	static void interactionsOf(InteractionController *controller, int sceneId, Common::Array<Interact *> &result) {
		if (g_ngi->_gameVersion >= 201501) {
			for (uint i = 0; i < controller->_scenes.size(); i++) {
				if (controller->_scenes[i]._sceneId != sceneId)
					continue;

				for (uint j = 0; j < controller->_scenes[i]._objects.size(); j++) {
					for (uint k = 0; k < controller->_scenes[i]._objects[j]._interacts.size(); k++)
						result.push_back(controller->_scenes[i]._objects[j]._interacts[k]);
				}
			}

			return;
		}

		for (InteractionController::InteractionList::iterator it = controller->_interactions.begin(); it != controller->_interactions.end(); ++it) {
			if ((*it)->_sceneId == sceneId)
				result.push_back(*it);
		}
	}

	static void motion8Grid(Scene *scene, DT::SceneGrid &grid, Common::String &text) {
		if (!scene->_motion8Controller || !scene->_motion8Controller->_grid)
			return;

		const Motion8Grid *source = scene->_motion8Controller->_grid.get();
		const int cols = source->_width;

		if (cols <= 0)
			return;

		const int rows = source->_cells.size() / cols;

		grid._name = "Motion8Grid";
		grid.makeRegular(source->_startX, source->_startY, source->_sizeX, source->_sizeY, cols, rows);

		for (int i = 0; i < cols * rows; i++) {
			const int pass = source->_cells[i]._pass;

			grid._values[i] = pass;
			grid._colors[i] = pass == 2 ? DT::sdColor(60, 200, 90, 70) : (pass == 1 ? DT::sdColor(220, 220, 220, 30) : DT::sdColor(220, 40, 60, 110));
		}

		text = Common::String::format("cells %d x %d of %g x %g from %g, %g (pass 2 free, 1 weak, 0 blocked: the colors of the debug draw of the game)", cols, rows, source->_sizeX, source->_sizeY, source->_startX, source->_startY);
	}
};

namespace DT {

namespace {

const SdFlagName kPictureFlags[] = {
	{ 1, "style 2" }, { 2, "tile x" }, { 4, "visible" }, { 8, "wrap x" }, { 0x10, "wrap y" }, { 0x20, "tile y" }, { 0, nullptr }
};

const SdFlagName kAniFlags[] = {
	{ 4, "visible" }, { 8, "mirror" }, { 0, nullptr }
};

const SdFlagName kLinkFlags[] = {
	{ 0x4000000, "0x4000000" }, { 0x10000000, "open" }, { 0x20000000, "locked" }, { 0x80000000, "mark" }, { 0, nullptr }
};

Scene *currentScene() {
	return g_ngi ? g_ngi->_game->runningScene() : nullptr;
}

Common::String nameOf(GameObject *object) {
	return toUtf8(object->getName());
}

// the name of the scene; a scene without one has the tag of the project (SceneTag_load)
Common::String sceneNameOf(Scene *scene) {
	if (!scene->_sceneName.empty() || !g_ngi->_gameProject || !g_ngi->_gameProject->_sceneTagList || g_ngi->usesXMLProject())
		return toUtf8(scene->_sceneName);

	for (const SceneTag &tag : *g_ngi->_gameProject->_sceneTagList) {
		if (tag._sceneId == scene->_sceneId)
			return toUtf8(tag._tag);
	}

	return Common::String();
}

// the motion controller of the scene: Sc2 of the loader before the XML games, the scene
// itself after
MotionController *sceneMotion(Scene *scene) {
	if (g_ngi->_gameVersion >= 201501)
		return scene->_motionController.get();

	if (!g_ngi->_gameLoader)
		return nullptr;

	for (uint i = 0; i < g_ngi->_gameLoader->_sc2array.size(); i++) {
		if (g_ngi->_gameLoader->_sc2array[i]._sceneId == scene->_sceneId)
			return g_ngi->_gameLoader->_sc2array[i]._motionController;
	}

	return nullptr;
}

const Common::Array<Entrance> *sceneEntrances(Scene *scene) {
	if (g_ngi->_gameVersion >= 201501)
		return &scene->_entrances;

	if (!g_ngi->_gameLoader)
		return nullptr;

	for (uint i = 0; i < g_ngi->_gameLoader->_sc2array.size(); i++) {
		if (g_ngi->_gameLoader->_sc2array[i]._sceneId == scene->_sceneId)
			return &g_ngi->_gameLoader->_sc2array[i]._entranceData;
	}

	return nullptr;
}

Common::Point cameraOf(Scene *scene) {
	if (g_ngi->_gameVersion >= 201501)
		return scene->getPixelScroll();

	return Common::Point(g_ngi->_sceneRect.left, g_ngi->_sceneRect.top);
}

struct Collector {
	SceneDesign &_design;
	Scene *_scene;

	Collector(SceneDesign &design, Scene *scene) : _design(design), _scene(scene) {}

	void pictures();
	void animations();
	void hitAreas();
	void pictureGrids();
	void queues();
	void interactions();
	void entrances();
	void walk();
	void walkController(MotionController *controller, float ofsX, float ofsY, const Common::String &path);
	void walkGraph(MovGraph *graph, float ofsX, float ofsY, const Common::String &path);
	void walkGrid(Popovich::MctlGrid *grid, const Common::String &path);
	void depth();
	void hero();
	void screen();
};

void describePicture(SceneElement &element, PictureObject *picture) {
	element._id = static_cast<uint16>(picture->_id);
	element._copy = picture->_copyId;
	element._name = nameOf(picture);
	element._z = picture->_z;
	element._hasZ = true;
	element._flags = static_cast<uint16>(picture->_flags);
	element._flagsText = sdFlagsText(element._flags, kPictureFlags);

	const Common::Rect bounds = picture->getBounds();

	element._shape = SceneShape::rect(bounds.left, bounds.top, bounds.right, bounds.bottom);

	if (picture->_picture)
		element.detail("texture %s, %d x %d", picture->_picture->getFileName().toString().c_str(), picture->_picture->getDimensions().x, picture->_picture->getDimensions().y);

	element.detail("position %g, %g  object flags 0x%x", picture->_x, picture->_y, picture->_objectFlags);

	if (picture->_scaleX != 1.0f || picture->_scaleY != 1.0f || picture->_rotation != 0.0f)
		element.detail("scale %g, %g  rotation %g", picture->_scaleX, picture->_scaleY, picture->_rotation);
}

void describeAni(SceneElement &element, AniObject *ani) {
	element._id = static_cast<uint16>(ani->_id);
	element._copy = ani->_copyId;
	element._name = nameOf(ani);
	element._z = ani->_z;
	element._hasZ = true;
	element._flags = static_cast<uint16>(ani->_flags);
	element._flagsText = sdFlagsText(element._flags, kAniFlags);

	Common::Rect bounds = ani->getBounds();

	// the 2000 scenes are not started: an object without a statics shows its first one
	if (g_ngi->usesEngine2000() && !ani->currStatics() && !ani->currMovement() && !ani->_staticsList.empty()) {
		const Statics *first = ani->_staticsList[0];
		const Dims size = first->getDimensions();
		const Common::Point corner = Common::Point(ani->pivotX(), ani->pivotY()) - first->getSomeXY();

		bounds = Common::Rect(corner.x, corner.y, corner.x + size.x, corner.y + size.y);
	}

	element._shape = SceneShape::rect(bounds.left, bounds.top, bounds.right, bounds.bottom);

	element.detail("pivot %d, %d  top left %d, %d", ani->pivotX(), ani->pivotY(), ani->topLeft().x, ani->topLeft().y);

	if (ani->currMovement())
		element.detail("movement %d, frame %d of %u", ani->currMovement()->_id, ani->currMovement()->_curFrame, ani->currMovement()->_phases.size());
	else if (ani->currStatics())
		element.detail("statics %d", ani->currStatics()->_id);

	element.detail("statics %u, movements %u  object flags 0x%x", ani->_staticsList.size(), ani->_movements.size(), ani->_objectFlags);

	if (g_ngi->_gameVersion >= 201501 ? ani->_queue != nullptr : ani->_messageQueueId != 0)
		element.detail("runs a queue (%d)", g_ngi->_gameVersion >= 201501 ? ani->_queue->_id : ani->_messageQueueId);
}

void Collector::pictures() {
	for (uint i = 0; i < _scene->_pictureObjects.size(); i++) {
		PictureObject *picture = _scene->_pictureObjects[i];
		SceneElement &element = _design.add(kSdPicture, i == 0 ? "PictureObject (base)" : "PictureObject");

		describePicture(element, picture);
	}

	for (uint i = 0; i < _scene->_roamingObjects.size(); i++) {
		VisibleObject *object = _scene->_roamingObjects[i];

		if (object->_objtype != kObjTypePictureObject)
			continue;

		SceneElement &element = _design.add(kSdPicture, "PictureObject (roaming)");

		describePicture(element, static_cast<PictureObject *>(object));
	}

	if (_scene->_bigPictureXDim) {
		_design._notes.push_back(Common::String::format("background: %u x %u big pictures", _scene->_bigPictureXDim, _scene->_bigPictureYDim));
	}
}

void Collector::animations() {
	for (uint i = 0; i < _scene->_aniObjects.size(); i++) {
		SceneElement &element = _design.add(kSdAnimation, "AniObject");

		describeAni(element, _scene->_aniObjects[i]);
	}

	const Common::Array<AniObject *> roaming = _scene->getRoamingAnis();

	for (uint i = 0; i < roaming.size(); i++) {
		SceneElement &element = _design.add(kSdAnimation, "AniObject (roaming)");

		describeAni(element, roaming[i]);
	}
}

void addRegion(SceneDesign &design, const Region &region, const char *kind, const Common::String &name, float ofsX, float ofsY, SceneLayer layer, SceneElement **result) {
	SceneElement &element = design.add(layer, kind);

	element._name = name;
	element._shape._kind = SceneShape::kPolygon;

	for (uint i = 0; i < region._points.size(); i++)
		element._shape._points.push_back(SdPoint(region._points[i].x + ofsX, region._points[i].y + ofsY));

	if (result)
		*result = &element;
}

void Collector::hitAreas() {
	Common::Array<VisibleObject *> owners;

	for (uint i = 0; i < _scene->_pictureObjects.size(); i++)
		owners.push_back(_scene->_pictureObjects[i]);

	for (uint i = 0; i < _scene->_aniObjects.size(); i++)
		owners.push_back(_scene->_aniObjects[i]);

	for (uint i = 0; i < owners.size(); i++) {
		VisibleObject *object = owners[i];

		if (!object->_hitregion || !object->_hitregion->_rect)
			continue;

		const Vector2 pos = object->_hitregion->calcPos();
		const Vector2 size = object->_hitregion->calcSize();
		SceneElement &element = _design.add(kSdHit, "HitregionObject");

		element._id = static_cast<uint16>(object->_id);
		element._name = nameOf(object);
		element._shape = SceneShape::rect(pos.x, pos.y, pos.x + size.x, pos.y + size.y);
		element.detail("hit region of object %d, margins %g, %g, %g, %g", static_cast<uint16>(object->_id), object->_hitregion->_left, object->_hitregion->_top, object->_hitregion->_right, object->_hitregion->_bottom);
	}

	for (uint i = 0; i < _scene->_gridObjects.size(); i++) {
		GridObject *grid = _scene->_gridObjects[i];
		const Vector4 rect = grid->getRealRect();
		SceneElement &element = _design.add(kSdHit, "GridObject");

		element._id = static_cast<uint16>(grid->_id);
		element._copy = grid->_copyId;
		element._name = nameOf(grid);
		element._z = grid->_z;
		element._hasZ = true;
		element._shape = SceneShape::rect(rect.x, rect.y, rect.z, rect.w);
		element.detail("invisible hit rectangle, flags 0x%x", grid->_flags);
	}

	// popovich and dobrynya: the GRIDOBJECT cells of the scene
	Popovich::PopScene *popScene = dynamic_cast<Popovich::PopScene *>(_scene);

	if (popScene) {
		for (uint i = 0; i < popScene->_gridList._list.size(); i++) {
			Popovich::GridObject *grid = popScene->_gridList._list[i];

			if (grid->_xCells <= 0)
				continue;

			SceneGrid cells;
			const int rows = grid->_cells.size() / grid->_xCells;

			cells._name = "GridObject";
			cells.makeRegular(grid->_x, grid->_y, grid->_cellWidth, grid->_cellHeight, grid->_xCells, rows);

			uint used = 0;

			for (int j = 0; j < grid->_xCells * rows; j++) {
				const int value = grid->_cells[j];

				cells._values[j] = value;
				cells._colors[j] = value ? sdColor(255, 90 + (value * 53) % 160, 200 - (value * 29) % 150, 90) : 0;

				if (value)
					used++;
			}

			_design._grids.push_back(cells);

			SceneElement &element = _design.add(kSdHit, "GridObject (cells)");

			element._id = static_cast<uint16>(grid->_id);
			element._z = grid->_z;
			element._hasZ = true;
			element._grid = _design._grids.size() - 1;
			element._shape = SceneShape::rect(grid->_x, grid->_y, grid->_x + grid->_cellWidth * grid->_xCells, grid->_y + grid->_cellHeight * rows);
			element.detail("cells %d x %d of %d x %d, %u not empty", grid->_xCells, rows, grid->_cellWidth, grid->_cellHeight, used);
		}
	}
}

// the object id of every cell of a picture (its hit table); a cell is the picture scale
void Collector::pictureGrids() {
	const int tile = g_ngi->_pictureScale;

	if (tile <= 0)
		return;

	for (uint i = 0; i < _scene->_pictureObjects.size(); i++) {
		PictureObject *picture = _scene->_pictureObjects[i];

		if (!picture->_picture)
			continue;

		const Dims size = picture->_picture->getDimensions();
		const int cols = Texture::gridCells(size.x);
		const int rows = Texture::gridCells(size.y);

		if (cols <= 0 || rows <= 0)
			continue;

		SceneGrid cells;
		uint used = 0;

		cells._name = "Hit table";
		cells.makeRegular(picture->_x, picture->_y, tile, tile, cols, rows);

		for (int row = 0; row < rows; row++) {
			for (int col = 0; col < cols; col++) {
				const int value = static_cast<uint16>(picture->_picture->getPixelAtPosEx(col, row));

				cells._values[row * cols + col] = value;
				cells._colors[row * cols + col] = value ? sdColor(255, 90 + (value * 53) % 160, 200 - (value * 29) % 150, 90) : 0;
				used += value != 0;
			}
		}

		if (!used)
			continue;

		_design._grids.push_back(cells);

		SceneElement &element = _design.add(kSdHit, "Hit table");

		element._id = static_cast<uint16>(picture->_id);
		element._name = nameOf(picture);
		element._z = picture->_z;
		element._hasZ = true;
		element._grid = _design._grids.size() - 1;
		element._shape = SceneShape::rect(picture->_x, picture->_y, picture->_x + cols * tile, picture->_y + rows * tile);
		element.detail("cells %d x %d of %d x %d, %u with an object id (the id of the object in the cell)", cols, rows, tile, tile, used);
	}
}

// the message queues of the scene have no place: the commands are the details
void Collector::queues() {
	for (uint i = 0; i < _scene->_messageQueues.size(); i++) {
		MessageQueue *queue = _scene->_messageQueues[i];
		SceneElement &element = _design.add(kSdTrigger, "MessageQueue");

		element._id = static_cast<uint16>(queue->_id);
		element._name = nameOf(queue);
		element.detail("%u commands, flags 0x%x", queue->getCount(), queue->_objectFlags);

		for (uint j = 0; j < queue->getCount() && j < 40; j++) {
			const Command *command = queue->getCommandByIndex(j);

			if (command)
				element.detail("%u: kind %d parent %d message %d at %d, %d, %d param %d", j, command->_cmd, command->_parentId, command->_messageNum, command->_x,
					command->_y, command->_z, command->_param);
		}

		if (queue->getCount() > 40)
			element.detail("(%u more)", queue->getCount() - 40);
	}
}

// the commands of a queue that leave the scene
void queueExits(MessageQueue *queue, Common::Array<Common::String> &exits) {
	if (!queue)
		return;

	for (uint i = 0; i < queue->getCount(); i++) {
		Command *command = queue->getCommandByIndex(i);

		if (!command)
			continue;

		if (command->_cmd == kCmdSetScene) {
			exits.push_back(Common::String::format("scene %s entrance %s%s", command->getParamString("scene", "").c_str(), command->getParamString("entr", "").c_str(),
				command->getParamInt("push", 0) ? " (pushed)" : ""));
		} else if (command->_cmd == kCmdMessage && (command->_messageNum == kMsgSetScene || command->_messageNum == kMsgPreloadScene)) {
			exits.push_back(Common::String::format("%s scene %d entrance %d", command->_messageNum == kMsgSetScene ? "goes to" : "preloads", command->_parentId, command->_param));
		}
	}
}

// the place of an object of the scene: a visible object, else a grid object (hit area) of that id
bool objectRect(Scene *scene, int id, int copy, VisibleObject *&object, SceneShape &shape, float &z, bool &hasZ) {
	object = scene->findVisibleObject(id, copy);

	if (object) {
		const Common::Rect bounds = object->getBounds();

		shape = SceneShape::rect(bounds.left, bounds.top, bounds.right, bounds.bottom);
		z = object->_z;
		hasZ = true;
		return true;
	}

	for (uint i = 0; i < scene->_gridObjects.size(); i++) {
		if (scene->_gridObjects[i]->_id == id) {
			const Vector4 rect = scene->_gridObjects[i]->getRealRect();

			shape = SceneShape::rect(rect.x, rect.y, rect.z, rect.w);
			return true;
		}
	}

	Popovich::PopScene *popScene = dynamic_cast<Popovich::PopScene *>(scene);

	if (popScene) {
		for (uint i = 0; i < popScene->_gridList._list.size(); i++) {
			Popovich::GridObject *grid = popScene->_gridList._list[i];

			if (grid->_id == id && grid->_xCells > 0) {
				const int rows = grid->_cells.size() / grid->_xCells;

				shape = SceneShape::rect(grid->_x, grid->_y, grid->_x + grid->_cellWidth * grid->_xCells, grid->_y + grid->_cellHeight * rows);
				return true;
			}
		}
	}

	return false;
}

void Collector::interactions() {
	InteractionController *controller = g_ngi->_gameLoader ? g_ngi->_gameLoader->_interactionController : nullptr;

	if (!controller)
		return;

	Common::Array<Interact *> list;

	SceneDesignAccess::interactionsOf(controller, _scene->_sceneId, list);

	for (uint i = 0; i < list.size(); i++) {
		Interact *interact = list[i];
		const bool xml = g_ngi->_gameVersion >= 201501;
		VisibleObject *object = nullptr;
		SceneShape place;
		float placeZ = 0;
		bool placeHasZ = false;
		const bool found = objectRect(_scene, interact->_objectId, xml ? interact->_copy : 0, object, place, placeZ, placeHasZ);

		SceneElement &element = _design.add(kSdInteraction, "Interact");

		element._id = interact->_objectId;
		element._copy = xml ? interact->_copy : 0;
		element._name = toUtf8(interact->_actionName);
		element._flags = interact->_flags;
		element._flagsText = Common::String::format("0x%x", interact->_flags);

		if (found) {
			element._shape = place;
			element._z = placeZ;
			element._hasZ = placeHasZ;
		}

		if (element._name.empty() && object)
			element._name = nameOf(object);

		element.detail("object %d%s, inventory item %d, weight %d", interact->_objectId, found ? "" : " (not in the scene)", interact->_cursorObjectId, interact->_weight);
		element.detail("hero %d, statics hero %d object %d, states %d %d", interact->_heroId, interact->_heroStaticId, interact->_objectStaticId, interact->_objectState1, interact->_objectState2);

		if (xml)
			element.detail("hero point %g, %g  cursor %d  activity %g  importance %g", interact->_heroX, interact->_heroY, interact->_cursor, interact->_activity, interact->_importance);
		else
			element.detail("hero offset %d, %d%s  activity %g", interact->_heroOffsetX, interact->_heroOffsetY, interact->_heroMirror ? " mirrored" : "", interact->_activity);

		if (!interact->_description.empty())
			element.detail("description: %s", toUtf8(interact->_description).c_str());

		// XML: the center of the object (in its current statics) plus the offset; Windows:
		// the pivot plus the offset
		SdPoint heroPoint;

		if (xml && object) {
			float cx = object->_x;
			float cy = object->_y;

			if (object->_objtype == kObjTypeStaticANIObject) {
				const Vector2 center = static_cast<AniObject *>(object)->getCenterF();

				cx = center.x;
				cy = center.y;
			}

			heroPoint = SdPoint(cx + interact->_heroX, cy + interact->_heroY);
		} else if (object) {
			heroPoint = SdPoint(object->pivotX() + interact->_heroOffsetX, object->pivotY() + interact->_heroOffsetY);
		}

		const bool hasHeroPoint = object && (xml ? interact->_type == kInteractHero : interact->_heroId != 0);

		if (hasHeroPoint) {
			SceneElement &stand = _design.add(kSdInteraction, "Interact (hero point)");

			stand._id = interact->_objectId;
			stand._name = element._name;
			stand._shape = SceneShape::point(heroPoint.x, heroPoint.y);
			stand.detail("where hero %d stands to use object %d", interact->_heroId, interact->_objectId);
		}

		Common::Array<Common::String> exits;

		queueExits(interact->_messageQueue, exits);

		for (uint j = 0; j < exits.size(); j++) {
			SceneElement &exit = _design.add(kSdExit, "Exit");

			exit._id = interact->_objectId;
			exit._name = element._name;
			exit._shape = element._shape;
			exit._z = element._z;
			exit._hasZ = element._hasZ;
			exit.detail("%s", exits[j].c_str());
			exit.detail("by the interaction of object %d", interact->_objectId);
		}
	}
}

void Collector::entrances() {
	const Common::Array<Entrance> *list = sceneEntrances(_scene);

	if (!list)
		return;

	for (uint i = 0; i < list->size(); i++) {
		const Entrance &entrance = (*list)[i];
		SceneElement &element = _design.add(kSdExit, "Entrance");

		element._id = static_cast<uint16>(entrance._id);
		element._name = toUtf8(entrance._title);
		element.detail("scene %d, queue %d, hero %d", entrance._sceneId, entrance._queueId, entrance._heroId);

		if (entrance._fromSaveQueueId)
			element.detail("queue from a save %d", entrance._fromSaveQueueId);
	}

	if (g_ngi->_gameLoader && g_ngi->_gameVersion < 201501) {
		const PreloadItems &items = g_ngi->_gameLoader->_preloadItems;

		for (uint i = 0; i < items.size(); i++) {
			if (items[i].preloadId1 != _scene->_sceneId)
				continue;

			SceneElement &element = _design.add(kSdExit, "Preload item");

			element._id = items[i].preloadId2;
			element.detail("entrance %d loads scene %d (param %d)", items[i].preloadId2, items[i].sceneId, items[i].param);
		}
	}
}

void Collector::walkGrid(Popovich::MctlGrid *grid, const Common::String &path) {
	if (grid->_cols <= 0 || grid->_rows <= 0)
		return;

	SceneGrid cells;
	Dobrynya::MctlGrid *dobrynya = dynamic_cast<Dobrynya::MctlGrid *>(grid);

	cells._name = path + " grid";
	cells.makeRegular(0, 0, grid->_cellWidth, grid->_cellHeight, grid->_cols, grid->_rows);

	if (dobrynya) {
		// a perspective grid has no regular lattice: the corners are asked for
		for (int row = 0; row <= grid->_rows; row++) {
			for (int col = 0; col <= grid->_cols; col++) {
				int point[2] = { 0, 0 };

				if (dobrynya->cellFractionToPoint(point, col, row, 0.0f, 0.0f))
					cells._corners[row * (grid->_cols + 1) + col] = SdPoint(point[0], point[1]);
			}
		}
	}

	uint blocked = 0;

	for (int i = 0; i < grid->_cols * grid->_rows && i < (int)grid->_cells.size(); i++) {
		const int value = grid->_cells[i];

		cells._values[i] = value;
		cells._colors[i] = value ? sdColor(230, 60, 60, 40) : sdColor(60, 220, 90, 90);

		if (value)
			blocked++;
	}

	_design._grids.push_back(cells);

	SceneElement &element = _design.add(kSdWalkGrid, dobrynya ? (dynamic_cast<Dobrynya::MctlPerspectiveGrid *>(grid) ? "MctlPerspectiveGrid" : "MctlGrid (dobrynya)") : "MctlGrid");

	element._name = path;
	element._grid = _design._grids.size() - 1;

	float left;
	float top;
	float right;
	float bottom;

	if (SceneShape::rect(cells._corners[0].x, cells._corners[0].y, cells._corners.back().x, cells._corners.back().y).bounds(left, top, right, bottom))
		element._shape = SceneShape::rect(left, top, right, bottom);

	element.detail("cells %d x %d of %d x %d, %u with a value not 0 (blocked for the path search)", grid->_cols, grid->_rows, grid->_cellWidth, grid->_cellHeight, blocked);

	// which values the cells hold (the first eight)
	Common::Array<int> kinds;
	Common::Array<uint> amounts;

	for (uint i = 0; i < grid->_cells.size(); i++) {
		uint k = 0;

		while (k < kinds.size() && kinds[k] != grid->_cells[i])
			k++;

		if (k == kinds.size()) {
			if (kinds.size() >= 8)
				continue;

			kinds.push_back(grid->_cells[i]);
			amounts.push_back(0);
		}

		amounts[k]++;
	}

	Common::String histogram;

	for (uint k = 0; k < kinds.size(); k++)
		histogram += Common::String::format("%s%d x %u", k ? ", " : "", kinds[k], amounts[k]);

	element.detail("values: %s (cells stored %u)", histogram.c_str(), grid->_cells.size());
	element.detail("walking objects %u, click offset y %d", grid->_records.size(), grid->_clickOffsetY);

	Dobrynya::MctlPerspectiveGrid *perspective = dynamic_cast<Dobrynya::MctlPerspectiveGrid *>(grid);

	if (perspective) {
		Dobrynya::PerspectiveParams params;

		if (perspective->getParams(&params)) {
			element.detail("perspective rows %d to %d, scale %g to %g", params._startRow, params._endRow, params._startScale, params._endScale);
			element.detail("offsets %d, %d, main offset y %d", params._offsetX, params._offsetY, params._mainOffsetY);
		}

		const Common::Point top2 = perspective->getTopPixel();
		const Common::Point bottomRight = perspective->getBottomRightPixel();

		element.detail("top pixel %d, %d  bottom right pixel %d, %d", top2.x, top2.y, bottomRight.x, bottomRight.y);
	}
}

void Collector::walkGraph(MovGraph *graph, float ofsX, float ofsY, const Common::String &path) {
	const bool isMctlGraph = dynamic_cast<MctlGraph *>(graph) != nullptr;
	Common::Array<MovGraphNode *> nodes;

	// a Windows project has no node ids: the place in the list is the number
	for (MovGraph::NodeList::iterator it = graph->_nodes.begin(); it != graph->_nodes.end(); ++it)
		nodes.push_back(*it);

	for (uint index = 0; index < nodes.size(); index++) {
		MovGraphNode *node = nodes[index];
		const int number = g_ngi->_gameVersion >= 201501 ? node->_id : (int)index;
		SceneElement &element = _design.add(kSdWalkNode, "MovGraphNode");

		element._id = number;
		element._name = Common::String::format("%s node %d", path.c_str(), number);
		element._shape = SceneShape::point(node->_x + ofsX, node->_y + ofsY);
		element._z = node->_z;
		element._hasZ = true;
		element._flags = node->_flags;
		element._flagsText = Common::String::format("0x%x", node->_flags);
		element.detail("node %d at %g, %g, %g  field %d", number, node->_x, node->_y, node->_z, node->_field_10);
	}

	uint index = 0;

	for (MovGraph::LinkList::iterator it = graph->_links.begin(); it != graph->_links.end(); ++it, index++) {
		MovGraphLink *link = *it;

		if (!link->_graphSrc || !link->_graphDst)
			continue;

		SceneElement &element = _design.add(kSdWalkLink, isMctlGraph ? "MovGraphLink (MctlGraph)" : "MovGraphLink");

		element._id = index;
		element._name = toUtf8(link->_title);
		element._shape = SceneShape::line(link->_graphSrc->_x + ofsX, link->_graphSrc->_y + ofsY, link->_graphDst->_x + ofsX, link->_graphDst->_y + ofsY);
		element._flags = link->_flags;
		element._flagsText = sdFlagsText(link->_flags, kLinkFlags);

		if (link->_flags & 0x20000000)
			element._color = sdColor(255, 70, 70);
		else if (!(link->_flags & 0x10000000))
			element._color = sdColor(150, 150, 150);

		int from = -1;
		int to = -1;

		for (uint i = 0; i < nodes.size(); i++) {
			if (nodes[i] == link->_graphSrc)
				from = g_ngi->_gameVersion >= 201501 ? nodes[i]->_id : (int)i;

			if (nodes[i] == link->_graphDst)
				to = g_ngi->_gameVersion >= 201501 ? nodes[i]->_id : (int)i;
		}

		element.detail("%s: node %d to node %d, length %g, angle %g", path.c_str(), from, to, link->_length, link->_angle);
		element.detail("movements %u, statics %u", link->_movementIds.size(), link->_staticsIds.size());

		Common::String ids;

		for (uint i = 0; i < link->_movementIds.size() && i < 8; i++)
			ids += Common::String::format("%s%d%s", i ? " " : "", link->_movementIds[i], i < link->_movementMirrors.size() && link->_movementMirrors[i] ? "m" : "");

		if (!ids.empty())
			element.detail("movement ids: %s%s", ids.c_str(), link->_movementIds.size() > 8 ? " ..." : "");

		if (link->_movGraphReact && !link->_movGraphReact->_region._points.empty()) {
			SceneElement *zone = nullptr;

			addRegion(_design, link->_movGraphReact->_region, "Link region", Common::String::format("%s link %u", path.c_str(), index), ofsX, ofsY, kSdWalkZone, &zone);
			zone->_id = index;
			zone->detail("the hit region of link %u (%s)", index, toUtf8(link->_title).c_str());
		}
	}

	_design._notes.push_back(Common::String::format("%s: motion graph, %u nodes, %u links", path.c_str(), nodes.size(), index));
}

void Collector::walkController(MotionController *controller, float ofsX, float ofsY, const Common::String &path) {
	if (!controller)
		return;

	if (MctlCompound *compound = dynamic_cast<MctlCompound *>(controller)) {
		for (uint i = 0; i < compound->_motionControllers.size(); i++) {
			MctlItem *item = compound->_motionControllers[i];
			const Common::String itemPath = Common::String::format("%s/%u", path.c_str(), i);
			MotionController *child = item->_motionControllerObj.get();
			// the offsets of a Windows project are the leftovers of the original (garbage)
			// and the engine never uses them
			const float ox = ofsX;
			const float oy = ofsY;

			if (item->_movGraphReactObj) {
				const MovGraphReact *react = item->_movGraphReactObj.get();
				const char *kind = dynamic_cast<const ReactPolygonal *>(react) ? "ReactPolygonal" : (dynamic_cast<const ReactParallel *>(react) ? "ReactParallel" : (dynamic_cast<const ReactElliptic *>(react) ? "ReactElliptic" : "MovGraphReact"));
				SceneElement *zone = nullptr;

				if (!react->_region._points.empty()) {
					addRegion(_design, react->_region, kind, Common::String::format("zone of controller %s", itemPath.c_str()), ox, oy, kSdWalkZone, &zone);
				} else {
					zone = &_design.add(kSdWalkZone, kind);
					zone->_name = Common::String::format("zone of controller %s", itemPath.c_str());
					zone->_shape._kind = SceneShape::kPolygon;

					for (uint j = 0; j < react->_points.size(); j++)
						zone->_shape._points.push_back(SdPoint(react->_points[j].x + ox, react->_points[j].y + oy));
				}

				zone->_id = i;
				zone->detail("where controller %u of the compound works (stored offset %g, %g is not used)", i, item->_ofsX, item->_ofsY);
			}

			walkController(child, ox, oy, itemPath);

			for (uint j = 0; j < item->_connectionPoints.size(); j++) {
				MctlConnectionPoint *point = item->_connectionPoints[j];
				SceneElement &element = _design.add(kSdConnection, "MctlConnectionPoint");

				element._id = j;
				element._name = Common::String::format("%s point %u", itemPath.c_str(), j);
				element._shape = SceneShape::point(point->_x + ox, point->_y + oy);
				element._flags = point->_flags;
				element._flagsText = Common::String::format("0x%x", point->_flags);
				element.detail("at %g, %g, statics %d%s", point->_x, point->_y, point->_static, point->_mirror ? " mirrored" : "");

				int target = -1;

				for (uint k = 0; k < compound->_motionControllers.size(); k++) {
					if (point->_motionControllerObj && compound->_motionControllers[k]->_motionControllerObj.get() == point->_motionControllerObj)
						target = k;
				}

				element.detail("goes to controller %d, queue %d%s", target, point->_messageQueueObj ? point->_messageQueueObj->_id : 0, point->_messageQueueObj ? "" : " (none)");
			}
		}

		return;
	}

	if (MovGraph *graph = dynamic_cast<MovGraph *>(controller)) {
		walkGraph(graph, ofsX, ofsY, path);
		return;
	}

	if (MctlLadder *ladder = dynamic_cast<MctlLadder *>(controller)) {
		SceneElement &element = _design.add(kSdLadder, "MctlLadder");

		element._name = path;
		element._shape = SceneShape::line(ladder->_x + ofsX, ladder->_y + ofsY, ladder->_x + ofsX + ladder->_stepX, ladder->_y + ofsY + ladder->_stepY);
		element._z = ladder->_z;
		element._hasZ = true;
		element.detail("starts at %g, %g, one step is %g, %g (the line is one step)", ladder->_x, ladder->_y, ladder->_stepX, ladder->_stepY);
		element.detail("entry offset %g, %g, animations %u", ladder->_entryOffsetX, ladder->_entryOffsetY, ladder->_ladmovements.size());
		return;
	}

	if (Popovich::MctlGrid *grid = dynamic_cast<Popovich::MctlGrid *>(controller)) {
		walkGrid(grid, path);
		return;
	}

	SceneElement &element = _design.add(kSdWalkZone, "MotionController (unknown class)");

	element._name = path;
	element.detail("no provider for this class of motion controller");
}

void Collector::walk() {
	walkController(sceneMotion(_scene), 0, 0, "mctl");

	if (_scene->_motion8Controller) {
		SceneGrid grid;
		Common::String text;

		SceneDesignAccess::motion8Grid(_scene, grid, text);

		if (grid._cols) {
			_design._grids.push_back(grid);

			SceneElement &element = _design.add(kSdWalkGrid, "Motion8Grid");

			element._name = "motion8";
			element._grid = _design._grids.size() - 1;
			element._shape = SceneShape::rect(grid._corners[0].x, grid._corners[0].y, grid._corners.back().x, grid._corners.back().y);
			element.detail("%s", text.c_str());
		}
	}
}

void Collector::depth() {
	if (_scene->_zController) {
		const Common::Array<ZController::Item> &items = _scene->_zController->getItems();

		for (uint i = 0; i < items.size(); i++) {
			const Common::Rect bounds = items[i].object->getBounds();
			SceneElement &element = _design.add(kSdDepth, "ZController item");

			element._id = static_cast<uint16>(items[i].object->_id);
			element._name = nameOf(items[i].object);
			element._shape = SceneShape::line(bounds.left, items[i].startY, bounds.right, items[i].startY);
			element.detail("sorts by the bottom edge y %g%s%s", items[i].startY, items[i].changeZ ? ", sets z" : "", items[i].changeY ? ", edge follows the object" : "");
		}
	}

	Pilot7::ScrollScene *scroll = dynamic_cast<Pilot7::ScrollScene *>(_scene);

	if (scroll) {
		for (uint i = 0; i < scroll->_layers.size(); i++) {
			const Pilot7::ScrollLayer &layer = scroll->_layers[i];
			SceneElement &element = _design.add(kSdDepth, "ScrollLayer");

			element._id = layer._id;
			element._name = Common::String::format("layer %u", i);
			element._shape = SceneShape::rect(layer._posX, layer._posY, layer._posX + layer._width, layer._posY + layer._height);
			element.detail("object %d, step %d every %d ms, cycle %d steps of distance %d, flags 0x%x", layer._id, layer._step, layer._interval, layer._cycleTicks, layer._cycleDistance, layer._flags);
		}

		_design._notes.push_back(Common::String::format("ScrollScene: scroll %d, %d, mode 0x%x", scroll->_scrollX, scroll->_scrollY, scroll->_mode));
	}

	Pilot7::SplitScene *split = dynamic_cast<Pilot7::SplitScene *>(_scene);

	if (split) {
		const Pilot7::SplitViewports &views = split->_viewports;
		const int (*sources[2])[4] = { &views._src1, &views._src2 };
		const int (*destinations[2])[4] = { &views._dest1, &views._dest2 };

		for (int i = 0; i < 2; i++) {
			SceneElement &element = _design.add(kSdDepth, "SplitScene viewport");

			element._id = i + 1;
			element._name = Common::String::format("view %d", i + 1);
			element._shape = SceneShape::rect((*sources[i])[0], (*sources[i])[1], (*sources[i])[2], (*sources[i])[3]);
			element.detail("source of the view, drawn at %d, %d - %d, %d of the screen", (*destinations[i])[0], (*destinations[i])[1], (*destinations[i])[2], (*destinations[i])[3]);
		}
	}

	// dobrynya: the depth lists of the scene objects (empty in the other games)
	Common::Array<Dobrynya::SceneObject *> &objects = Dobrynya::sceneObjects();

	for (uint i = 0; i < objects.size(); i++) {
		Dobrynya::DepthList *list = dynamic_cast<Dobrynya::DepthList *>(objects[i]);

		if (!list)
			continue;

		for (uint j = 0; j < list->_entries.size(); j++) {
			const Dobrynya::DepthEntry *entry = list->_entries[j];

			if (!entry->_object)
				continue;

			const Common::Rect bounds = entry->_object->getBounds();
			SceneElement &element = _design.add(kSdDepth, "DepthEntry");

			element._id = static_cast<uint16>(entry->_object->_id);
			element._name = nameOf(entry->_object);
			element._shape = SceneShape::line(bounds.left, entry->_y, bounds.right, entry->_y);
			element._z = entry->_object->_z;
			element._hasZ = true;
			element.detail("depth list, %s, y %d, type %d%s", entry->_type & 1 ? "picture" : "animation", entry->_y, entry->_type, list->_enabled ? "" : " (sort off)");
		}
	}
}

void Collector::hero() {
	AniObject *hero = g_ngi->_aniMan;

	// the games without a global hero: the hero of the first interaction of the scene
	if (!hero && g_ngi->_gameLoader && g_ngi->_gameLoader->_interactionController) {
		Common::Array<Interact *> list;

		SceneDesignAccess::interactionsOf(g_ngi->_gameLoader->_interactionController, _scene->_sceneId, list);

		for (uint i = 0; i < list.size() && !hero; i++) {
			VisibleObject *object = list[i]->_heroId ? _scene->findVisibleObject(list[i]->_heroId, 0) : nullptr;

			if (object && object->_objtype == kObjTypeStaticANIObject)
				hero = static_cast<AniObject *>(object);
		}
	}

	if (!hero)
		return;

	_design._hasHero = true;
	_design._hero = SdPoint(hero->pivotX(), hero->pivotY());

	SceneElement &element = _design.add(kSdHero, "Hero");

	element._id = static_cast<uint16>(hero->_id);
	element._name = nameOf(hero);
	element._shape = SceneShape::point(hero->pivotX(), hero->pivotY());
	element._z = hero->_z;
	element._hasZ = true;
	element._flags = static_cast<uint16>(hero->_flags);
	element._flagsText = sdFlagsText(element._flags, kAniFlags);
	element.detail("pivot %d, %d  z %g%s", hero->pivotX(), hero->pivotY(), hero->_z, (hero->_flags & 8) ? "  mirrored" : "");

	if (hero->currMovement())
		element.detail("movement %d, frame %d", hero->currMovement()->_id, hero->currMovement()->_curFrame);
	else if (hero->currStatics())
		element.detail("statics %d", hero->currStatics()->_id);
}

void Collector::screen() {
	SceneElement &element = _design.add(kSdCamera, "Screen");

	element._name = "screen";
	element._shape = SceneShape::rect(_design._screen.left, _design._screen.top, _design._screen.right, _design._screen.bottom);
	element.detail("what the game shows: %d, %d, %d x %d", _design._screen.left, _design._screen.top, _design._screen.width(), _design._screen.height());
}

} // End of anonymous namespace

uint64 sceneFamilySceneKey() {
	Scene *scene = currentScene();

	if (!scene)
		return 0;

	return (static_cast<uint64>(static_cast<uint16>(scene->_sceneId)) << 48) ^ static_cast<uint64>(reinterpret_cast<uintptr_t>(scene) & 0xFFFFFFFFFFFFULL);
}

bool sceneFamilySceneCamera(Common::Rect &screen, Common::Point &toScreen) {
	Scene *scene = currentScene();

	if (!scene)
		return false;

	if (g_ngi->_gameVersion >= 201501) {
		const Common::Point scroll = cameraOf(scene);
		const int wide = g_ngi->_wideOfs;

		toScreen = Common::Point(wide, 0);
		screen = Common::Rect(scroll.x, scroll.y, scroll.x + g_ngi->_backgroundSurface.w - 2 * wide, scroll.y + g_ngi->_backgroundSurface.h);
	} else if (g_ngi->usesEngine2000()) {
		// the scenes play in the area of the display that the game gives (_sceneRect is inclusive)
		const Common::Rect &view = g_ngi->_sceneRect;

		toScreen = g_ngi->_game->playOrigin();
		screen = Common::Rect(view.left, view.top, view.right + 1, view.bottom + 1);
	} else {
		toScreen = Common::Point();
		screen = g_ngi->_sceneRect;
	}

	return true;
}

bool sceneFamilySceneCollect(SceneDesign &design) {
	Scene *scene = currentScene();

	if (!scene)
		return false;

	design._key = sceneFamilySceneKey();
	design._gid = g_ngi->getGameGID();
	design._sceneId = scene->_sceneId;
	design._sceneName = sceneNameOf(scene);
	design._family = "Scene";

	sceneFamilySceneCamera(design._screen, design._toScreen);

	if (g_ngi->_gameVersion >= 201501) {
		design._width = scene->_dims.x;
		design._height = scene->_dims.y;
	} else if (!scene->_pictureObjects.empty() && scene->_pictureObjects[0]->_picture) {
		const Dims size = scene->_pictureObjects[0]->getFullSize();

		design._width = size.x;
		design._height = size.y;
	}

	if (design._width <= 0)
		design._width = design._screen.right;

	if (design._height <= 0)
		design._height = design._screen.bottom;

	Collector collector(design, scene);

	collector.pictures();
	collector.animations();
	collector.hitAreas();

	if (g_ngi->usesEngine2000()) {
		collector.pictureGrids();
		collector.queues();
	}

	collector.interactions();
	collector.entrances();
	collector.walk();
	collector.depth();
	collector.hero();
	collector.screen();

	design._notes.push_back(Common::String::format("game version %d, scene %d", g_ngi->_gameVersion, design._sceneId));

	return true;
}

namespace {

// pictures in the order the engine draws them: the greater z first; equal z in the order of
// the list
void sortByZ(Common::Array<VisibleObject *> &list) {
	for (uint i = 1; i < list.size(); i++) {
		VisibleObject *object = list[i];
		uint j = i;

		while (j > 0 && !(list[j - 1]->_z > object->_z || (list[j - 1]->_z == object->_z && list[j - 1]->_cnum <= object->_cnum))) {
			list[j] = list[j - 1];
			j--;
		}

		list[j] = object;
	}
}

void drawTexture(Graphics::ManagedSurface &target, Texture *texture, int x, int y) {
	if (!texture)
		return;

	// the 1997 and 2000 pictures are drawn from the file data by the Graphics decoder
	if (g_ngi->usesEngine1997() || g_ngi->usesEngine2000()) {
		Scene *scene = currentScene();
		GfxPicture picture;

		if (scene && gfxDecodeTexture(texture, scene->_sceneId, &scene->_palette, picture) && picture.valid()) {
			Graphics::ManagedSurface surface;

			gfxPictureToSurface(picture, false, surface);
			sdBlitSurface(target, surface, x, y);
		}

		return;
	}

	const Bitmap *bitmap = texture->getPixelData();

	if (bitmap)
		sdBlitBitmap(target, *bitmap, x, y);
}

void drawObject(Graphics::ManagedSurface &target, VisibleObject *object) {
	Texture *texture = object->getTexture();

	if (!texture)
		return;

	if (g_ngi->_gameVersion >= 201501) {
		texture->loadIfNeeded();
		texture->blitTo(target, Common::Point(static_cast<int>(object->_x), static_cast<int>(object->_y)), object->getRenderParams((object->_flags & 8) != 0));
		return;
	}

	if (object->_objtype == kObjTypePictureObject) {
		drawTexture(target, texture, static_cast<int>(object->_x), static_cast<int>(object->_y));
		return;
	}

	AniObject *ani = static_cast<AniObject *>(object);
	StaticPhase *phase = ani->currMovement() && ani->currMovement()->_curPhase ? static_cast<StaticPhase *>(ani->currMovement()->_curPhase) : static_cast<StaticPhase *>(ani->currStatics());

	if (phase) {
		const Common::Point topLeft = ani->topLeft();

		drawTexture(target, phase->getTexture(), topLeft.x, topLeft.y);
	}
}

} // End of anonymous namespace

bool sceneFamilySceneBackground(const SceneDesign &design, const SceneBackgroundOptions &options, Graphics::ManagedSurface &surface) {
	Scene *scene = currentScene();

	if (!scene || sceneFamilySceneKey() != design._key)
		return false;

	surface.create(design._width, design._height, Graphics::PixelFormat::createFormatRGBA32());
	surface.clear(0);

	// the big pictures: the background of the Windows games from 200502 and of fullpipe
	if (g_ngi->_gameVersion < 201501 && scene->_bigPictureXDim && scene->_bigPictureYDim) {
		int y = 0;

		for (uint row = 0; row < scene->_bigPictureYDim; row++) {
			int x = 0;
			int rowHeight = 0;

			for (uint col = 0; col < scene->_bigPictureXDim; col++) {
				BigPicture *big = scene->getBigPicture(col, row);

				if (!big)
					continue;

				const Dims size = big->getDimensions();

				drawTexture(surface, big, x, y);
				x += size.x;
				rowHeight = MAX<int>(rowHeight, size.y);
			}

			y += rowHeight;
		}
	}

	Common::Array<VisibleObject *> list;
	const bool isOldLine = g_ngi->usesEngine1997() || g_ngi->usesEngine2000();
	const uint start = (g_ngi->usesEngine2005() || isOldLine || g_ngi->_gameVersion >= 201501 || options._hiddenPictures) ? 0 : 1;

	for (uint i = start; i < scene->_pictureObjects.size(); i++)
		list.push_back(scene->_pictureObjects[i]);

	for (uint i = 0; i < scene->_roamingObjects.size(); i++) {
		if (scene->_roamingObjects[i]->_objtype == kObjTypePictureObject)
			list.push_back(scene->_roamingObjects[i]);
	}

	if (options._animations) {
		for (uint i = 0; i < scene->_aniObjects.size(); i++)
			list.push_back(scene->_aniObjects[i]);

		const Common::Array<AniObject *> roaming = scene->getRoamingAnis();

		for (uint i = 0; i < roaming.size(); i++)
			list.push_back(roaming[i]);
	}

	sortByZ(list);

	for (uint i = 0; i < list.size(); i++) {
		VisibleObject *object = list[i];

		// Scene_draw (40F380, 199705) draws every picture whatever its flags
		if (!(object->_flags & 4) && !options._hiddenPictures && !(isOldLine && object->_objtype == kObjTypePictureObject))
			continue;

		drawObject(surface, object);

		// a picture that repeats along x
		if (object->_objtype == kObjTypePictureObject && g_ngi->_gameVersion < 201501 && (object->_flags & 2) && object->getBounds().width() > 0) {
			const int width = object->getBounds().width();

			for (int x = static_cast<int>(object->_x) - width; x + width > 0; x -= width)
				drawTexture(surface, object->getTexture(), x, static_cast<int>(object->_y));

			for (int x = static_cast<int>(object->_x) + width; x < design._width; x += width)
				drawTexture(surface, object->getTexture(), x, static_cast<int>(object->_y));
		}
	}

	return true;
}

} // namespace DT
} // namespace NGI
