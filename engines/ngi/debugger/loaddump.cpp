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

#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/file.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/dialogcontroller.h"
#include "ngi/font.h"
#include "ngi/gameloader.h"
#include "ngi/guimanager.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/preloadmanager.h"
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/sound.h"
#include "ngi/statics.h"
#include "ngi/zcontroller.h"
#include "ngi/adv/fullpipe/mobile/splashscreen.h"
#include "ngi/adv/fullpipe/mobile/statemanager.h"
#include "ngi/adv/fullpipe/mobile/waitscreen.h"
#include "ngi/debugger/testmode.h"

namespace NGI {

// --start-movie=dumpload=DIR: one canonical text file per scene (docs/test-mode.md): floats with
// three decimals, ids with names, lists in engine order, no pointers and no run counters
struct LoadDump {
	Common::String _text;

	static Common::String fl(double value);
	static Common::String num(double value);
	static Common::String idName(int id);
	static Common::String quoted(const Common::String &text);
	static Common::String rectText(const Common::Rect &rect);
	static Common::String pathText(const MemoryObject &object);
	static Common::String textureText(const Texture &texture);

	void line(const Common::String &text);
	void dumpCommand(const Command *cmd, int index);
	void dumpQueue(const char *kind, MessageQueue *queue);
	void dumpObject(const VisibleObject &object);
	void dumpHitregion(const VisibleObject &object);
	void dumpPicture(PictureObject *picture);
	void dumpPhase(const Phase *phase, int index, const Movement *movement);
	void dumpStatics(const Statics *statics);
	void dumpMovement(const Movement *movement);
	void dumpAni(AniObject *ani);
	void dumpBehavior(const BehaviorController *controller);
	void dumpInteractions(const Scene &scene);
	void dumpReact(const MovGraphReact *react, const char *indent);
	void dumpMotionController(const MotionController *controller, const char *indent);
	void dumpGui(const GuiManager *gui);
	void dumpRoamingState(const Scene &scene);
	void dumpScene(Scene &scene, const Common::String &tag);
	void dumpInventory(Inventory &inventory);
	void dumpProject(const GameProject &project);
	bool write(const Common::String &dir, const Common::String &name);
};

Common::String LoadDump::fl(double value) {
	if (value == 0.0)
		value = 0.0; // no negative zero
	return Common::String::format("%.3f", value);
}

Common::String LoadDump::num(double value) {
	// a whole number as an integer (the lines of the int members read the same), else three decimals
	if (value == floor(value) && fabs(value) < 1.0e10)
		return Common::String::format("%.0f", value == 0.0 ? 0.0 : value);
	return fl(value);
}

Common::String LoadDump::idName(int id) {
	// the ids are 16 bit in the engine: 63010 is stored as -2526; -1 and 0 stay as they are
	if (id < -1)
		id = static_cast<uint16>(id);
	const Common::String symbol = g_ngi->_gameProject && id > 0 ? g_ngi->_gameProject->_objectIds.findName(id) : Common::String();
	return symbol.empty() ? Common::String::format("%d", id) : Common::String::format("%d:%s", id, symbol.c_str());
}

Common::String LoadDump::quoted(const Common::String &text) {
	return "'" + text + "'";
}

Common::String LoadDump::rectText(const Common::Rect &rect) {
	return Common::String::format("%d,%d,%d,%d", rect.left, rect.top, rect.right, rect.bottom);
}

Common::String LoadDump::pathText(const MemoryObject &object) {
	return object._memfilename.empty() ? Common::String("-") : object._memfilename.toString('/');
}

Common::String LoadDump::textureText(const Texture &texture) {
	const Dims size = texture.getDimensions();
	return Common::String::format("%s %dx%d", pathText(texture).c_str(), size.x, size.y);
}

void LoadDump::line(const Common::String &text) {
	_text += text;
	_text += "\n";
}

void LoadDump::dumpCommand(const Command *cmd, int index) {
	Common::Array<Common::String> keys;
	for (const auto &arg : cmd->_args)
		keys.push_back(arg._key);
	Common::sort(keys.begin(), keys.end());
	Common::String args;
	for (const Common::String &key : keys) {
		if (!args.empty())
			args += " ";
		args += key + "=" + quoted(cmd->_args.getVal(key));
	}
	line(Common::String::format("\t\tCMD %d kind %d parent %s xyz %d,%d,%d click %d,%d inv %d wait %d param %d aux %d oneShot %d armed %d name %s mirror %d reverse %d msgNum %d f3c %d exc %d parId %d args {%s}",
		index, cmd->_cmd, idName(cmd->_parentId).c_str(), cmd->_x, cmd->_y, cmd->_z, cmd->_sceneClickX, cmd->_sceneClickY, cmd->_invId, cmd->_wait, cmd->_param, cmd->_auxParam,
		cmd->_oneShot, cmd->_armed, quoted(cmd->_messageName).c_str(), cmd->_mirror, cmd->_reverse, cmd->_messageNum, cmd->_freeWithQueue, cmd->_excFlags, cmd->_parId, args.c_str()));
}

void LoadDump::dumpQueue(const char *kind, MessageQueue *queue) {
	line(Common::String::format("QUEUE %s queue %s title %s flags %d key %u interrupt %d state %d cur %d flag1 %d finished %d parId %d deleteAfter %d interact %s commands %u",
		kind, idName(queue->_id).c_str(), quoted(queue->_title).c_str(), queue->_objectFlags, queue->_sceneKey, queue->_interruptState, queue->_state, queue->_curIndex, queue->_flag1,
		queue->_isFinished, queue->_parId, queue->_deleteAfter, queue->_interact ? idName(queue->_interact->_objectId).c_str() : "-", queue->getCount()));
	for (uint i = 0; i < queue->getCount(); i++)
		dumpCommand(queue->getCommandByIndex(i), i);
}

void LoadDump::dumpObject(const VisibleObject &object) {
	line(Common::String::format("\tbase id %s copy %d title %s flags %d objflags %d z %s rot %s scale %s,%s window %s,%s,%s,%s hitAlpha %d filter %d",
		idName(object._id).c_str(), object._copyId, quoted(object._title).c_str(), object._flags, object._objectFlags, fl(object._z).c_str(), fl(object._rotation).c_str(),
		fl(object._scaleX).c_str(), fl(object._scaleY).c_str(), fl(object._windowLeft).c_str(), fl(object._windowTop).c_str(), fl(object._windowRight).c_str(),
		fl(object._windowBottom).c_str(), object._hitAlpha, object._filter));
	dumpHitregion(object);
}

void LoadDump::dumpHitregion(const VisibleObject &object) {
	if (!object._hitregion)
		return;
	const HitregionObject &region = *object._hitregion;
	line(Common::String::format("\thitregion rect %d ltrb %s,%s,%s,%s", region._rect, fl(region._left).c_str(), fl(region._top).c_str(), fl(region._right).c_str(), fl(region._bottom).c_str()));
}

void LoadDump::dumpPicture(PictureObject *picture) {
	line(Common::String::format("PIC %s copy %d cnum %u xy %s,%s", idName(picture->_id).c_str(), picture->_copyId, picture->_cnum, fl(picture->_x).c_str(), fl(picture->_y).c_str()));
	dumpObject(*picture);
	if (picture->_picture)
		line(Common::String::format("\ttexture %s xy %d,%d", textureText(*picture->_picture).c_str(), picture->_picture->_x, picture->_picture->_y));
}

void LoadDump::dumpPhase(const Phase *phase, int index, const Movement *movement) {
	const char *shared = "";
	if (phase == movement->_prevStatic)
		shared = " prev-statics";
	else if (phase == movement->_nextStatic)
		shared = " next-statics";
	line(Common::String::format("\t\tPHASE %d xy %s,%s some %d,%d delay %d relative %d sound %u loop %d flags %d rect %s tex %s delayTicks %d msg %d%s", index, num(phase->getX()).c_str(), num(phase->getY()).c_str(), phase->_someX,
		phase->_someY, phase->_delayMs, phase->_delayRelative, (uint)phase->_soundId, phase->_loopSound, phase->_flags, rectText(phase->_rect).c_str(), textureText(*phase->getTexture()).c_str(), phase->_delay,
		phase->_messageNum, shared));
	if (phase->_command)
		dumpCommand(phase->_command.get(), index);
}

void LoadDump::dumpStatics(const Statics *statics) {
	line(Common::String::format("\tSTATICS %s name %s xy %d,%d some %d,%d delay %d relative %d sound %u loop %d flags %d rect %s tex %s picture %s",
		idName(statics->_id).c_str(), quoted(statics->_title).c_str(), statics->_x, statics->_y, statics->_someX, statics->_someY, statics->_delayMs, statics->_delayRelative,
		(uint)statics->_soundId, statics->_loopSound, statics->_flags, rectText(statics->_rect).c_str(), textureText(*statics->getTexture()).c_str(), textureText(statics->_picture).c_str()));
}

void LoadDump::dumpMovement(const Movement *movement) {
	line(Common::String::format("\tMOVEMENT %s title %s flags %d objflags %d xyz %s,%s,%s rot %s hitAlpha %d filter %d", idName(movement->_id).c_str(), quoted(movement->_title).c_str(),
		movement->_flags, movement->_objectFlags, fl(movement->_x).c_str(), fl(movement->_y).c_str(), fl(movement->_z).c_str(), fl(0.0f).c_str(), 128,
		0));
	line(Common::String::format("\t\tlink prev %s next %s mirrorPrev %d mirrorNext %d dxt %d cycled %d reverse %d prevStep %d,%d nextStep %d,%d link %d loopDelay %d some %d,%d phases %u",
		movement->_prevStatic ? idName(movement->_prevStatic->_id).c_str() : "-", movement->_nextStatic ? idName(movement->_nextStatic->_id).c_str() : "-",
		movement->_mirrorPrev, movement->_mirrorNext, movement->_dxt, movement->_cycled, movement->_reverse, movement->_prevStepX, movement->_prevStepY, movement->_nextStepX,
		movement->_nextStepY, movement->_link, movement->_loopDelay, movement->_somePoint.x, movement->_somePoint.y, movement->_phases.size()));
	Common::String offsets;
	for (const Common::Point &point : movement->_framePosOffsets)
		offsets += Common::String::format(" %d,%d", point.x, point.y);
	line("\t\toffsets" + offsets);
	for (uint i = 0; i < movement->_phases.size(); i++)
		dumpPhase(movement->_phases[i], i, movement);
}

void LoadDump::dumpAni(AniObject *ani) {
	line(Common::String::format("ANI %s copy %d cnum %u tl %s,%s pivot %s,%s oldAni %d scene %d statics %s movement %s lastMovement %s", idName(ani->_id).c_str(), ani->_copyId, ani->_cnum,
		fl(ani->topLeftXF()).c_str(), fl(ani->topLeftYF()).c_str(), fl(ani->pivotXF()).c_str(), fl(ani->pivotYF()).c_str(), ani->_oldAni, ani->_sceneId,
		ani->currStatics() ? idName(ani->currStatics()->_id).c_str() : "-", ani->currMovement() ? idName(ani->currMovement()->_id).c_str() : "-", idName(ani->_lastMovementId).c_str()));
	dumpObject(*ani);
	for (const Statics *statics : ani->_staticsList)
		dumpStatics(statics);
	for (const Movement *movement : ani->_movements)
		dumpMovement(movement);
}

// the id of a queue key (copy << 16 | queue) as name or name#copy
static Common::String queueKeyName(int key) {
	const uint copy = static_cast<uint>(key) >> 16;
	Common::String name = LoadDump::idName(key & 0xFFFF);
	return copy ? Common::String::format("%s#%u", name.c_str(), copy) : name;
}

void LoadDump::dumpBehavior(const BehaviorController *controller) {
	line(Common::String::format("BEHAVIOR anis %u sounds %u music %u", controller->_behaviors.size(), controller->_sounds.size(), controller->_music.size()));
	for (const BehaviorAni &ani : controller->_behaviors) {
		line(Common::String::format("\tBHVR_ANI flags %d items %u", ani._flags, ani._items.size()));
		for (uint i = 0; i < ani._items.size(); i++) {
			const BehaviorAniItem &item = ani._items[i];
			line(Common::String::format("\t\tITEM %u ani %s copy %d active %d moves %u", i, idName(item._ani->_id).c_str(), item._ani->_copyId, item._active, item._moves.size()));
			for (const BehaviorMove &move : item._moves) {
				line(Common::String::format("\t\t\tMOVE static %s movement %s queue %s delay %d percent %u enabled %d mirror %d timer %u", idName(move._staticId).c_str(), idName(move._movementId).c_str(),
					queueKeyName(move._queueId).c_str(), move._delay, move._percent, move.isEnabled(), move._mirror, move._timer));
			}
		}
	}
	for (int music = 0; music < 2; music++) {
		const Common::Array<BehaviorSound> &list = music ? controller->_music : controller->_sounds;
		for (const BehaviorSound &sound : list)
			line(Common::String::format("\t%s sound %u delay %u percent %u loop %d enabled %d", music ? "BHVR_MUSIC" : "BHVR_SOUND", (uint)sound._soundId, sound._delay, sound._percent, sound._loop, sound._enabled));
	}
}

// scene of the hero of an interaction: 0 its own, -1 none found
static int heroSceneOf(const Interact &interact) {
	if (!interact._heroId)
		return 0;
	if (!interact._hero)
		return -1;
	for (const SceneTag &tag : *g_ngi->_gameProject->_sceneTagList) {
		if (tag._scene && tag._sceneId != interact._sceneId && tag._scene->findAniObjectById(interact._heroId, 0) == interact._hero)
			return tag._sceneId;
	}
	return 0;
}

void LoadDump::dumpInteractions(const Scene &scene) {
	InteractionController *controller = getGameLoaderInteractionController();
	if (!controller)
		return;
	for (const SceneInteractions &interactions : controller->_scenes) {
		if (interactions._sceneId != scene._sceneId)
			continue;
		for (const ObjectInteractions &object : interactions._objects) {
			for (const Interact *interact : object._interacts) {
				line(Common::String::format("INTERACT object %s key %d hero %s heroScene %d cursorObj %d objStatic %s heroStatic %s state %d,%d heroOfs %d,%d heroMirror %d scene %d weight %d flags %u name %s act %s description %s cursor %d copy %d weightOrig %d actOrig %s importance %s importanceOrig %s queue %s",
					idName(interact->_objectId).c_str(), object._key, idName(interact->_heroId).c_str(), heroSceneOf(*interact), interact->_cursorObjectId, idName(interact->_objectStaticId).c_str(),
					idName(interact->_heroStaticId).c_str(), interact->_objectState1, interact->_objectState2, interact->_heroOffsetX, interact->_heroOffsetY, interact->_heroMirror,
					interact->_sceneId, interact->_weight, interact->_flags, quoted(interact->_actionName).c_str(), fl(interact->_activity).c_str(), quoted(interact->_description).c_str(),
					interact->_cursor, interact->_copy, interact->_weightOriginal, fl(interact->_activityOriginal).c_str(), fl(interact->_importance).c_str(), fl(interact->_importanceOriginal).c_str(),
					interact->_messageQueue ? Common::String::format("%u commands", interact->_messageQueue->getCount()).c_str() : "-"));
			}
		}
	}
}

void LoadDump::dumpReact(const MovGraphReact *react, const char *indent) {
	if (!react) {
		line(Common::String(indent) + "react -");
		return;
	}
	// the elliptic react keeps its points only in the region
	const Common::Array<Vector2> &regionPoints = dynamic_cast<const ReactElliptic *>(react) ? react->_region._points : react->_points;
	Common::String points;
	for (const Vector2 &point : regionPoints)
		points += Common::String::format(" %s,%s", num(point.x).c_str(), num(point.y).c_str());
	if (const ReactParallel *parallel = dynamic_cast<const ReactParallel *>(react)) {
		line(Common::String::format("%sreact parallel p1 %s,%s p2 %s,%s left %d right %d points%s", indent, num(parallel->_x1).c_str(), num(parallel->_y1).c_str(), num(parallel->_x2).c_str(),
			num(parallel->_y2).c_str(), parallel->_left, parallel->_right, points.c_str()));
	} else if (const ReactElliptic *elliptic = dynamic_cast<const ReactElliptic *>(react)) {
		line(Common::String::format("%sreact elliptic center %d,%d radius %s,%s points%s", indent, elliptic->_centerX, elliptic->_centerY, fl(elliptic->_radiusX).c_str(), fl(elliptic->_radiusY).c_str(), points.c_str()));
	} else if (const ReactPolygonal *polygonal = dynamic_cast<const ReactPolygonal *>(react)) {
		line(Common::String::format("%sreact polygonal center %s,%s bbox %s points%s", indent, num(polygonal->_centerX).c_str(), num(polygonal->_centerY).c_str(), rectText(polygonal->_bbox).c_str(),
			points.c_str()));
	} else {
		line(Common::String::format("%sreact other points%s", indent, points.c_str()));
	}
}

void LoadDump::dumpMotionController(const MotionController *controller, const char *indent) {
	const Common::String more = Common::String(indent) + "\t";
	if (const MovGraph *graph = dynamic_cast<const MovGraph *>(controller)) {
		line(Common::String::format("%sGRAPH nodes %u links %u", indent, (uint)graph->_nodes.size(), (uint)graph->_links.size()));
		for (const MovGraphNode *node : graph->_nodes)
			line(Common::String::format("%sNODE id %d xyz %s,%s,%s f10 %d flags %d", more.c_str(), node->_id, num(node->_x).c_str(), num(node->_y).c_str(), num(node->_z).c_str(), node->_field_10,
				node->_flags));
		for (const MovGraphLink *link : graph->_links) {
			Common::String movements;
			for (uint i = 0; i < link->_movementIds.size(); i++)
				movements += Common::String::format(" %s%s", idName(link->_movementIds[i]).c_str(), i < link->_movementMirrors.size() && link->_movementMirrors[i] ? "/m" : "");
			Common::String statics;
			for (uint i = 0; i < link->_staticsIds.size(); i++)
				statics += Common::String::format(" %s%s", idName(link->_staticsIds[i]).c_str(), i < link->_staticsMirrors.size() && link->_staticsMirrors[i] ? "/m" : "");
			line(Common::String::format("%sLINK title %s src %d dst %d flags %u f38 %d f3C %d length %s angle %s", more.c_str(), quoted(link->_title).c_str(), link->_graphSrc ? link->_graphSrc->_id : -1,
				link->_graphDst ? link->_graphDst->_id : -1, link->_flags, link->_field_38, link->_field_3C, fl(link->_length).c_str(), fl(link->_angle).c_str()));
			line(Common::String(more) + "\tmovements" + movements);
			line(Common::String(more) + "\tstatics" + statics);
			dumpReact(link->_movGraphReact, (more + "\t").c_str());
		}
	} else if (const MctlLadder *ladder = dynamic_cast<const MctlLadder *>(controller)) {
		line(Common::String::format("%sLADDER xyz %g,%g,%d step %g,%g entry %g,%g anis %u", indent, ladder->_x, ladder->_y, ladder->_z, ladder->_stepX, ladder->_stepY, ladder->_entryOffsetX,
			ladder->_entryOffsetY, ladder->_ladmovements.size()));
	} else if (controller) {
		line(Common::String(indent) + "OTHER controller");
	} else {
		line(Common::String(indent) + "no controller");
	}
}

void LoadDump::dumpGui(const GuiManager *gui) {
	line(Common::String::format("GUI elements %u", gui->_renderables.size()));
	for (const GuiElement *element : gui->_renderables) {
		const char *type = "GuiElement";
		if (dynamic_cast<const GuiCheckbox *>(element))
			type = "GuiCheckbox";
		else if (dynamic_cast<const GuiButton *>(element))
			type = "GuiButton";
		else if (dynamic_cast<const GuiSlider *>(element))
			type = "GuiSlider";
		else if (dynamic_cast<const GuiProgressBar *>(element))
			type = "GuiProgressBar";
		else if (dynamic_cast<const GuiText *>(element))
			type = "GuiText";
		line(Common::String::format("\t%s id %s pos %g,%g size %g,%g z %g cursor %d hitAlpha %d active %d visible %d scrolling %d filter %d", type, quoted(element->_id).c_str(),
			element->_pos.x, element->_pos.y, element->_size.x, element->_size.y, element->_z, element->_cursor, element->_hitAlpha, element->isActive(), element->isVisible(), element->_scrolling,
			element->_filter));
	}
}

static uint countRoaming(const Scene &scene, int type) {
	uint count = 0;
	for (const VisibleObject *object : scene._roamingObjects)
		count += object->_objtype == type;
	return count;
}

void LoadDump::dumpScene(Scene &scene, const Common::String &tag) {
	line(Common::String::format("SCENE %s file %s", idName(scene._sceneId).c_str(), quoted(tag).c_str()));
	line(Common::String::format("scene name %s bg %s xy %s,%s dims %d,%d putPrev %d picNotLoad %d waitscreen %d drawOffset %d entrance %d hero %s loadingTotal %u",
		quoted(scene._sceneName).c_str(), quoted(scene._bgname).c_str(), fl(scene._x).c_str(), fl(scene._y).c_str(), scene._dims.x, scene._dims.y, scene._putPrev, scene._picNotLoad,
		scene._waitscreen, scene._drawOffset, scene._currentEntranceId, idName(scene._heroId).c_str(), scene._loadingTotal));
	line(Common::String::format("scene2 serializable %d align %s printTextOnCursor %d cursorFont %d textOnCursorOfs %s,%s",
		scene._serializable, quoted(scene._align).c_str(), scene._printTextOnCursor, scene._cursorFont != nullptr, fl(scene._textOnCursorOfsX).c_str(), fl(scene._textOnCursorOfsY).c_str()));
	line(Common::String::format("counts pictures %u anis %u renderables %u roamingPictures %u roamingAnis %u queues %u made %u interactionQueues %u entrances %u selections %u",
		scene._pictureObjects.size(), scene._aniObjects.size(), scene._renderables.size(), countRoaming(scene, kObjTypePictureObject), countRoaming(scene, kObjTypeStaticANIObject),
		scene._messageQueues.size(), scene._madeQueues.size(), scene._interactionQueues.size(), scene._entrances.size(), scene._selections.size()));
	line(Common::String::format("parts physics %d motion8 %d zcontroller %d motionController %d behavior %d sounds %d gui %d", scene._physListener != nullptr, scene._motion8Controller != nullptr,
		scene._zController != nullptr, scene._motionController != nullptr, scene._behaviorController != nullptr, scene._soundList != nullptr, scene._guiManager != nullptr));

	for (PictureObject *picture : scene._pictureObjects)
		dumpPicture(picture);
	for (AniObject *ani : scene._aniObjects)
		dumpAni(ani);
	for (const Selection *selection : scene._selections) {
		line(Common::String::format("SELECTION %s copy %d xy %s,%s", idName(selection->_id).c_str(), selection->_copyId, fl(selection->_x).c_str(), fl(selection->_y).c_str()));
		dumpObject(*selection);
	}

	for (const GridObject *grid : scene._gridObjects) {
		line(Common::String::format("GRID %s copy %d xy %s,%s size %s,%s", idName(grid->_id).c_str(), grid->_copyId, fl(grid->_x).c_str(), fl(grid->_y).c_str(), fl(grid->_width).c_str(), fl(grid->_height).c_str()));
		dumpObject(*grid);
	}

	Common::String order;
	for (const VisibleObject *object : scene._renderables)
		order += Common::String::format(" %d/%d", object->_id, object->_copyId);
	line("RENDERORDER" + order);

	for (MessageQueue *queue : scene._messageQueues)
		dumpQueue("scene", queue);
	for (MessageQueue *queue : scene._madeQueues)
		dumpQueue("made", queue);
	for (MessageQueue *queue : scene._interactionQueues)
		dumpQueue("interaction", queue);
	dumpInteractions(scene);

	for (const Entrance &entrance : scene._entrances)
		line(Common::String::format("ENTRANCE scene %d id %s queue %s hero %s copy %d", entrance._sceneId, idName(entrance._id).c_str(), idName(entrance._queueId).c_str(), idName(entrance._heroId).c_str(), entrance._copyId));

	if (scene._soundList) {
		for (int i = 0; i < scene._soundList->getCount(); i++) {
			const Sound &sound = scene._soundList->getSoundByIndex(i);
			line(Common::String::format("SOUND id %d object %d flags %d path %s", sound.getId(), sound._objectId, sound.getFlags(), pathText(sound).c_str()));
		}
	}

	if (scene._behaviorController)
		dumpBehavior(scene._behaviorController.get());

	if (scene._motionController) {
		line(Common::String::format("MCTL_COMPOUND items %u", scene._motionController->_motionControllers.size()));
		for (const MctlItem *item : scene._motionController->_motionControllers) {
			line(Common::String::format("\tMCTL_ITEM ofs %s,%s,%s points %u", num(item->_ofsX).c_str(), num(item->_ofsY).c_str(), num(item->_ofsZ).c_str(), item->_connectionPoints.size()));
			for (const MctlConnectionPoint *point : item->_connectionPoints)
				line(Common::String::format("\t\tPOINT xy %s,%s flags %d static %d mirror %d graph %d", num(point->_x).c_str(), num(point->_y).c_str(), point->_flags, point->_static, point->_mirror,
					point->_motionControllerObj != nullptr && point->_motionControllerObj == item->_motionControllerObj.get()));
			dumpMotionController(item->_motionControllerObj.get(), "\t\t");
			dumpReact(item->_movGraphReactObj.get(), "\t\t");
		}
	}

	if (scene._zController) {
		for (const ZController::Item &item : scene._zController->_items)
			line(Common::String::format("ZITEM object %s startY %s changeZ %d changeY %d", item.object ? idName(item.object->_id).c_str() : "-", num(item.startY).c_str(), item.changeZ, item.changeY));
	}

	if (g_ngi->_preloadManager) {
		for (const PreloadItem &entry : g_ngi->_preloadManager->_items) {
			if (static_cast<int>(entry.sceneId) == scene._sceneId)
				line(Common::String::format("PRELOAD scene %u ani %s movement %s", entry.sceneId, idName(entry.aniId).c_str(), idName(entry.movementId).c_str()));
		}
	}

	if (scene._guiManager)
		dumpGui(scene._guiManager.get());

	for (const VisibleObject *object : scene._roamingObjects) {
		if (object->_objtype == kObjTypePictureObject)
			line(Common::String::format("ROAMINGPIC %s copy %d", idName(object->_id).c_str(), object->_copyId));
	}
	for (const VisibleObject *object : scene._roamingObjects) {
		if (object->_objtype == kObjTypeStaticANIObject)
			line(Common::String::format("ROAMINGANI %s copy %d", idName(object->_id).c_str(), object->_copyId));
	}
	dumpRoamingState(scene);
}

// the key of the roaming map of CScene (+156): id | copy << 16
static uint32 roamingKey(const VisibleObject &object) {
	return static_cast<uint16>(object._id) | static_cast<uint32>(object._copyId) << 16;
}

struct RoamingEntry {
	uint32 _key;
	const VisibleObject *_object;
	const AniObject *_ani;
};

static bool roamingEntryLess(const RoamingEntry &a, const RoamingEntry &b) {
	return a._key < b._key;
}

// the roaming pictures and animations as one list in key order, like the map +156
static Common::Array<RoamingEntry> roamingList(const Scene &scene) {
	Common::Array<RoamingEntry> list;
	for (const VisibleObject *object : scene._roamingObjects) {
		if (object->_objtype == kObjTypePictureObject)
			list.push_back({roamingKey(*object), object, nullptr});
		else
			list.push_back({roamingKey(*object), object, static_cast<const AniObject *>(object)});
	}
	Common::sort(list.begin(), list.end(), roamingEntryLess);
	return list;
}

// D14 13f-0: the lines that the roaming rewrite changes, after the lines above
void LoadDump::dumpRoamingState(const Scene &scene) {
	line(Common::String::format("ROAMPARAMS count %u", scene._roamingParams.size()));
	for (const RoamingParamItem &item : scene._roamingParams) {
		const uint key = item._key;
		const RoamingObjectParam &param = item._param;
		line(Common::String::format("\tROAMPARAM key %u center %s,%s z %s static %s mirror %d flags %d", key, fl(param._center.x).c_str(), fl(param._center.y).c_str(), fl(param._z).c_str(),
			idName(param._staticId).c_str(), param._mirror, param._flags));
	}

	// the hero as CScene::Init finds it: own animations, then roaming ones (121F54)
	const AniObject *hero = nullptr;
	const char *where = "none";
	for (const AniObject *ani : scene._aniObjects) {
		if (ani->_id == scene._heroId && ani->_copyId == 0) {
			hero = ani;
			where = "own";
			break;
		}
	}
	if (!hero) {
		for (const VisibleObject *object : scene._roamingObjects) {
			if (object->_objtype == kObjTypeStaticANIObject && object->_id == scene._heroId && object->_copyId == 0) {
				hero = static_cast<const AniObject *>(object);
				where = "roaming";
				break;
			}
		}
	}
	line(Common::String::format("HEROPTR id %s found %s object-scene %d", idName(scene._heroId).c_str(), where, hero ? hero->_sceneId : -1));

	// the roaming list as the map +156
	const Common::Array<RoamingEntry> list = roamingList(scene);
	line(Common::String::format("ROAMLIST count %u", list.size()));
	for (const RoamingEntry &entry : list) {
		line(Common::String::format("\tROAMKEY %u id %s copy %d class %s scene %d", entry._key, idName(entry._object->_id).c_str(), entry._object->_copyId,
			entry._ani ? (entry._ani->_oldAni ? "OLDANI" : "ANI") : "PIC", entry._ani ? entry._ani->_sceneId : -1));
	}

	// the behavior items: one per animation and copy
	uint total = 0;
	if (scene._behaviorController) {
		for (const BehaviorAni &beh : scene._behaviorController->_behaviors)
			total += beh._items.size();
	}
	line(Common::String::format("BHVR_ITEMS count %u", total));
	if (scene._behaviorController) {
		const BehaviorController &controller = *scene._behaviorController;
		for (uint i = 0; i < controller._behaviors.size(); i++) {
			for (uint j = 0; j < controller._behaviors[i]._items.size(); j++) {
				const BehaviorAniItem &item = controller._behaviors[i]._items[j];
				line(Common::String::format("\tBHVR_ITEM %u.%u ani %s copy %d scene %d active %d", i, j, idName(item._ani->_id).c_str(), item._ani->_copyId, item._ani->_sceneId, item._active));
			}
		}
	}
}

void LoadDump::dumpInventory(Inventory &inventory) {
	dumpScene(inventory, "inventory.xml");
	line(Common::String::format("INVENTORY area %s,%s,%s,%s firstVisible %d interval %s items %u visible %u assemblies %u assemblyPictures %u", fl(inventory._areaX).c_str(), fl(inventory._areaY).c_str(),
		fl(inventory._areaWidth).c_str(), fl(inventory._areaHeight).c_str(), inventory._firstVisible, fl(inventory._interval).c_str(), inventory._items.size(), inventory._visibleItems.size(),
		inventory._assemblies.size(), inventory._assemblyPictures.size()));
	line(Common::String::format("INVENTORY assembly show %d flash %d sounds add %d assembly %d click %d unclick %d error %d autoCombine %d clearOnHide %d mode %d", inventory._assemblyShowTime,
		inventory._assemblyFlashes, inventory._soundAddItem, inventory._soundAssembly, inventory._soundClickItem, inventory._soundUnclickItem, inventory._soundAssemblyError,
		inventory._autoCombine, inventory._clearOnHide, inventory._mode));
	for (const InventoryItem *item : inventory._items) {
		line(Common::String::format("ITEM %s offset %s,%s pictures %s,%s,%s cursor %d cursorOfs %s,%s counter %d clickable %d addNext %d autoCombine %d scale %s,%s,%s speed %s", quoted(item->_id).c_str(),
			fl(item->_offsetX).c_str(), fl(item->_offsetY).c_str(), item->_picture ? idName(item->_picture->_id).c_str() : "-", item->_pictureSelected ? idName(item->_pictureSelected->_id).c_str() : "-",
			item->_picturePlate ? idName(item->_picturePlate->_id).c_str() : "-", item->_cursor, fl(item->_cursorOfsX).c_str(), fl(item->_cursorOfsY).c_str(), item->_counter, item->_clickable,
			item->_addNext, item->_autoCombine, fl(item->_scaleX).c_str(), fl(item->_maxScale).c_str(), fl(item->_minScale).c_str(), fl(item->_scaleSpeed).c_str()));
		line(Common::String::format("\tcolors counter %s,%s,%s,%s text %s,%s,%s,%s", fl(item->_counterColor.r).c_str(), fl(item->_counterColor.g).c_str(), fl(item->_counterColor.b).c_str(),
			fl(item->_counterColor.a).c_str(), fl(item->_textColor.r).c_str(), fl(item->_textColor.g).c_str(), fl(item->_textColor.b).c_str(), fl(item->_textColor.a).c_str()));
		Common::String consists;
		for (const auto &part : item->_consists)
			consists += Common::String::format(" %s*%d", part.first.c_str(), part.second);
		line("\tconsists" + consists);
		Common::String partOf;
		for (const Common::String &name : item->_isPartOf)
			partOf += " " + name;
		line("\tisPartOf" + partOf);
	}
	Common::String visible;
	for (const InventoryItem *item : inventory._visibleItems)
		visible += " " + item->_id;
	line("VISIBLE" + visible);
}

void LoadDump::dumpProject(const GameProject &project) {
	// the window size is what the project gave to initScreen, without the margins of the wide screen
	line(Common::String::format("PROJECT size %d,%d create_inv %d create_waitscreen %d dbg_font %s start %s", g_ngi->gameWidth(), g_ngi->_backgroundSurface.h,
		project._createInventory, project._createWaitScreen, quoted(project._debugFont).c_str(), idName(project._startSceneId).c_str()));
	line(Common::String::format("WINDOW screen %d,%d fullscreen %d trueFullscreen %d adjust %d koef %s,%s title %s", project._screenWidth, project._screenHeight, project._fullscreen,
		project._trueFullscreen, project._adjust, fl(project._minKoef).c_str(), fl(project._maxKoef).c_str(), quoted(project._title).c_str()));
	line(Common::String::format("START entrance %d", project._startEntranceId));
	for (const SceneTag &tag : *project._sceneTagList)
		line(Common::String::format("SCENE id %s file %s", idName(tag._sceneId).c_str(), quoted(tag._tag).c_str()));
	if (g_ngi->_inputController) {
		const CursorsArray &pointers = g_ngi->_inputController->_cursorsArray;
		for (uint i = 0; i < pointers.size(); i++) {
			const Cursor &spec = *pointers[i];
			line(Common::String::format("CURSOR %u type %d ofs %s,%s scene %s id %s move %s", i, spec._type, fl(spec._offsetX).c_str(), fl(spec._offsetY).c_str(), quoted(spec._sceneName).c_str(),
				quoted(spec._objectName).c_str(), quoted(spec._move).c_str()));
		}
		for (uint i = 0; i < pointers.size(); i++)
			line(Common::String::format("POINTER %u type %d picture %s copy %d ofs %s,%s frame %d", i, pointers[i]->_type, pointers[i]->_object ? idName(pointers[i]->_object->_id).c_str() : "-",
				pointers[i]->_object ? pointers[i]->_object->_copyId : 0, fl(pointers[i]->_offsetX).c_str(), fl(pointers[i]->_offsetY).c_str(), pointers[i]->_frame));
	}
	const DialogControllerParams &dialog = g_ngi->dialogController()._defaultParams;
	line(Common::String::format("DIALOG render %d font %s color %s,%s,%s,%s xywh %s,%s,%s,%s space %d stopIfSoundStopped %d playSound %d scene %u bgrScene %u bgrPicture %u", dialog._render,
		dialog._font ? Common::String::format("%d/%d", dialog._font->getFontHeight(), dialog._font->getMaxCharWidth()).c_str() : "-", fl(dialog._color.r).c_str(), fl(dialog._color.g).c_str(),
		fl(dialog._color.b).c_str(), fl(dialog._color.a).c_str(), fl(dialog._x).c_str(), fl(dialog._y).c_str(), fl(dialog._width).c_str(), fl(dialog._height).c_str(), dialog._spaceEnabled,
		dialog._stopIfSoundStopped, dialog._playSound, dialog._sceneId, dialog._bgrSceneId, dialog._bgrPictureId));
	if (InteractionController *interaction = getGameLoaderInteractionController())
		line(Common::String::format("INTERACTION cursor %d", interaction->_cursor));
}

bool LoadDump::write(const Common::String &dir, const Common::String &name) {
	Common::DumpFile file;
	if (!file.open(Common::Path(dir + "/" + name, '/'), true)) {
		warning("LOADDUMP: cannot write %s/%s", dir.c_str(), name.c_str());
		return false;
	}
	file.write(_text.c_str(), _text.size());
	file.close();
	_text.clear();
	return true;
}

// --start-movie=dumpentry=FILE: roaming objects and hero right after CGame::DoSetScene (13f-0)
static Common::String entryAniText(const char *kind, const AniObject &ani) {
	return Common::String::format("%s %s copy %d scene %d class %s tl %s,%s pivot %s,%s z %s flags %d objflags %d statics %s mirror %d movement %s frame %d", kind,
		LoadDump::idName(ani._id).c_str(), ani._copyId, ani._sceneId, ani._oldAni ? "OLDANI" : "ANI", LoadDump::fl(ani.topLeftXF()).c_str(), LoadDump::fl(ani.topLeftYF()).c_str(),
		LoadDump::fl(ani.pivotXF()).c_str(), LoadDump::fl(ani.pivotYF()).c_str(), LoadDump::fl(ani._z).c_str(), ani._flags, ani._objectFlags,
		ani.currStatics() ? LoadDump::idName(ani.currStatics()->_id).c_str() : "-", (ani._flags & 8) != 0, ani.currMovement() ? LoadDump::idName(ani.currMovement()->_id).c_str() : "-",
		ani.currMovement() ? ani.currMovement()->_curFrame : -1);
}

// the state of the hero and of the roaming list of the current scene, as runEntryDump writes it
static Common::String entryDumpText(const Scene &scene) {
	LoadDump dump;
	dump.line(Common::String::format("ENTRY scene %s entrance %d camera %s,%s hero %s", LoadDump::idName(scene._sceneId).c_str(), scene._currentEntranceId, LoadDump::fl(scene._x).c_str(),
		LoadDump::fl(scene._y).c_str(), LoadDump::idName(scene._heroId).c_str()));
	// the hero of the game, and the animations of the roaming list in key order (pictures with them)
	if (g_ngi->_aniMan)
		dump.line(entryAniText("HERO", *g_ngi->_aniMan));
	else
		dump.line("HERO none");
	const Common::Array<RoamingEntry> list = roamingList(scene);
	dump.line(Common::String::format("ROAMLIST count %u", list.size()));
	for (const RoamingEntry &entry : list) {
		if (entry._ani) {
			dump.line(entryAniText("ROAMANI", *entry._ani));
		} else {
			const PictureObject &picture = static_cast<const PictureObject &>(*entry._object);
			dump.line(Common::String::format("ROAMPIC %s copy %d tl %s,%s z %s flags %d objflags %d", LoadDump::idName(picture._id).c_str(), picture._copyId, LoadDump::fl(picture._x).c_str(),
				LoadDump::fl(picture._y).c_str(), LoadDump::fl(picture._z).c_str(), picture._flags, picture._objectFlags));
		}
	}
	Common::String order;
	for (const VisibleObject *object : scene._renderables)
		order += Common::String::format(" %d/%d", object->_id, object->_copyId);
	dump.line("RENDERORDER" + order);
	return dump._text;
}

static bool writeEntryDump(const Common::String &file, const Scene &scene) {
	const Common::String text = entryDumpText(scene);
	Common::DumpFile out;
	if (!out.open(Common::Path(file, '/'), true)) {
		warning("ENTRYDUMP: cannot write %s", file.c_str());
		return false;
	}
	out.write(text.c_str(), text.size());
	out.close();
	warning("ENTRYDUMP: scene %d written to %s", scene._sceneId, file.c_str());
	return true;
}

void runEntryDump(const Common::String &file) {
	Scene *scene = g_ngi->_currentScene;
	if (!scene) {
		warning("ENTRYDUMP: no current scene");
		g_ngi->quitGame();
		return;
	}
	writeEntryDump(file, *scene);
	g_ngi->quitGame();
}

// dumprevisit=DIR (13f-3): entry dump of the boot scene (first), when no queue runs (leave),
// then another scene and the boot scene again by the same entrance (second)
static Common::String *g_revisitDir = nullptr;
static int g_revisitScene = 0;
static int g_revisitEntrance = 0;
static bool g_revisitLeft = false;
static bool g_revisitDone = false;

void startRevisitDump(const Common::String &dir) {
	Scene *scene = g_ngi->_currentScene;
	if (!scene) {
		warning("REVISITDUMP: no current scene");
		g_ngi->quitGame();
		return;
	}
	g_revisitDir = new Common::String(dir);
	g_revisitScene = scene->_sceneId;
	g_revisitEntrance = scene->_currentEntranceId;
	writeEntryDump(dir + Common::String::format("/scene_%d_first.txt", g_revisitScene), *scene);
}

void updateRevisitDump(int frame) {
	if (!g_revisitDir || frame < 2 || g_revisitDone)
		return;
	GameLoader *loader = g_ngi->_gameLoader.get();
	if (!g_revisitLeft) {
		// leave when no queue runs (+5 clear: OnHide stores the parameters), at update 80 at the latest
		if (g_ngi->_currentScene->_snapshotTaken && frame < 80)
			return;
		writeEntryDump(*g_revisitDir + Common::String::format("/scene_%d_leave.txt", g_revisitScene), *g_ngi->_currentScene);
		const int other = g_revisitScene == 301 ? 303 : 301;
		if (!loader->setScene(other, 0))
			warning("REVISITDUMP: cannot enter the scene %d", other);
		g_revisitLeft = true;
		return;
	}
	if (!loader->setScene(g_revisitScene, g_revisitEntrance))
		warning("REVISITDUMP: cannot enter the scene %d again", g_revisitScene);
	writeEntryDump(*g_revisitDir + Common::String::format("/scene_%d_second.txt", g_revisitScene), *g_ngi->_currentScene);
	g_revisitDone = true;
	g_ngi->quitGame();
}

void runLoadDump(const Common::String &dirArg, bool clean) {
	Common::String dir = dirArg;
	if (dir.empty() || dir == "1")
		dir = ConfMan.hasKey("screenshotpath") ? ConfMan.get("screenshotpath") : Common::String("dumpload");
	if (!g_ngi->_gameProject || !g_ngi->usesXMLProject()) {
		warning("LOADDUMP: only the XML project (fullpipe-android) is dumped");
		g_ngi->quitGame();
		return;
	}
	GameProject &project = *g_ngi->_gameProject;
	LoadDump dump;
	uint written = 0;
	if (clean) {
		// the order of CMainMenu::RestartGame: CGame::CleanXml, then the managers (SetStartStates)
		g_ngi->cleanXml(true);
		if (g_ngi->_stateManager)
			g_ngi->_stateManager->cleanXml();
	}
	for (SceneTag &tag : *project._sceneTagList) {
		if (!tag._scene) {
			warning("LOADDUMP: scene %d (%s) did not load", tag._sceneId, tag._tag.c_str());
			continue;
		}
		dump.line("dumpload 1");
		dump.dumpScene(*tag._scene, tag._tag);
		if (dump.write(dir, Common::String::format("scene_%d.txt", tag._sceneId)))
			written++;
	}
	if (g_ngi->_waitScreen) {
		dump.line("dumpload 1");
		dump.dumpScene(*g_ngi->_waitScreen, "");
		if (dump.write(dir, "waitscreen.txt"))
			written++;
	}
	if (g_ngi->_inventory) {
		dump.line("dumpload 1");
		dump.dumpInventory(*g_ngi->_inventory);
		if (dump.write(dir, "inventory.txt"))
			written++;
	}
	// the splash scene of the start (CGame::CreateSplashScreen), made here when the run skipped it
	const bool madeSplash = !g_ngi->_splashScreen && Fullpipe::createSplashScreen();
	if (g_ngi->_splashScreen) {
		dump.line("dumpload 1");
		dump.dumpScene(*g_ngi->_splashScreen, "splash.xml");
		if (dump.write(dir, "splash.txt"))
			written++;
		if (madeSplash)
			g_ngi->_splashScreen.reset();
	}
	dump.line("dumpload 1");
	dump.dumpProject(project);
	if (dump.write(dir, "project.txt"))
		written++;
	warning("LOADDUMP: %u files written to %s", written, dir.c_str());
	g_ngi->quitGame();
}

} // End of namespace NGI
