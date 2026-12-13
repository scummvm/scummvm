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
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/adv/popovich/sound.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	kCmdRemoveAllItems = 66,
	kSoundPlay = 1,
	kSoundStop = 2,
	kSoundStopFirst = 4,
	kHiddenFlag = 0x80,
	kBusyFlag = 0x100
};

// the table of the groups of ids, dword_4803B8 (440310 to 440450); nothing fills it
struct Unk3Table {
	Common::Array<Common::Array<uint16> > _groups;
	Common::Array<int> _flags;
};

Unk3Table &unk3() {
	static Unk3Table table;

	return table;
}

// Unk3_sameGroup (440380)
bool Unk3_sameGroup(uint16 first, uint16 second) {
	bool result = false;

	for (uint i = 0; i < unk3()._groups.size(); i++) {
		const Common::Array<uint16> &group = unk3()._groups[i];
		bool hasFirst = false;
		bool hasSecond = false;

		for (uint j = 0; j < group.size(); j++) {
			if (group[j] == first) {
				hasFirst = true;
				break;
			}
		}

		if (!hasFirst)
			continue;

		for (uint j = 0; j < group.size(); j++) {
			if (group[j] == second) {
				hasSecond = true;
				break;
			}
		}

		if (hasSecond)
			result = true;
	}

	return result;
}

// Unk3_findGroup (440450)
int Unk3_findGroup(uint16 id) {
	for (uint i = 0; i < unk3()._groups.size(); i++) {
		if (Unk3_sameGroup(id, unk3()._groups[i][0]))
			return i;
	}

	return -1;
}

bool isFree(AniObject *ani) {
	return ani->isIdle() && !(ani->_flags & kHiddenFlag) && !(ani->_flags & kBusyFlag);
}

} // End of anonymous namespace

// Unk3_sub_4477A0 (440400): nullsub_2 (453D70) does nothing
int Unk3_sub_4477A0(int id, int flag) {
	const int group = Unk3_findGroup(id);

	if (group <= -1)
		return 0;

	unk3()._flags[group] = flag;

	return 1;
}

// gameLoaderPreloadScene (443C10)
bool gameLoaderPreloadScene(int sceneId, int entranceId) {
	if (!g_ngi->_gameLoader)
		return false;

	return g_ngi->_gameLoader->preloadScene(sceneId, entranceId);
}

// gameLoaderSetScene (443C30)
bool gameLoaderSetScene(int sceneId, int entranceId) {
	if (!g_ngi->_gameLoader)
		return false;

	return g_ngi->_gameLoader->setScene(sceneId, entranceId);
}

// getSc2MctlCompoundForCurrentScene (443CA0)
MctlCompound *getSc2MctlCompoundForCurrentScene() {
	if (!g_ngi->_currentScene)
		return nullptr;

	return getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId);
}

// getGameLoaderFieldFAAni (443D30)
AniObject *getGameLoaderFieldFAAni() {
	GameLoader *loader = g_ngi->_gameLoader.get();

	if (!loader)
		return nullptr;

	Scene *scene = g_ngi->findSceneEnsureLoaded(loader->_field_F8);

	if (!scene)
		return GameLoader_findGlobalAniById(loader, loader->_heroId);

	AniObject *ani = scene->findAniObjectByCopy(loader->_heroId, 0);

	if (!ani)
		return GameLoader_findGlobalAniById(loader, loader->_heroId);

	return ani;
}

// global_messageHandler4_sound (43ABC0): flag 1 plays, 2 stops, 4 stops first
int global_messageHandler4_sound(Command *cmd) {
	if (!g_ngi->_soundEnabled)
		return 0;

	PSound *sound = sound_findById(cmd->_messageNum);

	if (!sound)
		return 0;

	if (!(cmd->_z & kSoundPlay)) {
		if (cmd->_z & kSoundStop)
			sound->stop();

		return 0;
	}

	if (!g_ngi->_flgSoundList && (cmd->_z & kSoundStopFirst))
		sound->free();

	sound->play(cmd->_param, cmd->_sceneClickX, cmd->_sceneClickY);

	return 0;
}

// global_messageHandler3 (443420)
int global_messageHandler3(Command *cmd) {
	int started = 0;
	Scene *scene = g_ngi->_currentScene;

	if (cmd->_cmd == kCmdMessage) {
		switch (cmd->_messageNum) {
		case kMsgLButtonDown:
		case kMsgLButtonUp:
		case kMsgMouseMove:
		case 32:
		case kMsgKeyDown:
			if (g_ngi->_inputDisabled)
				cmd->_cmd = kCmdNone;
			break;
		default:
			break;
		}
	}

	switch (cmd->_cmd) {
	case kCmdMessage:
		switch (cmd->_messageNum) {
		case kMsgLButtonDown: {
			if (scene && scene->_popovichDialogs && scene->_popovichDialogs->isTalking(1))
				return started;

			InteractionController *interaction = g_ngi->_gameLoader->_interactionController;
			AniObject *hero = nullptr;
			VisibleObject *object = nullptr;
			bool interact = false;

			if (interaction->_enabled && scene) {
				hero = scene->findAniObjectByCopy(g_ngi->_gameLoader->_heroId, -1);

				object = scene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
				bool found = object && canInteractAny(hero, object, cmd->_param);

				if (!found)
					object = scene->findPictureObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

				found = (found || object) && canInteractAny(hero, object, cmd->_param);

				if (!found)
					object = static_cast<PopScene *>(scene)->findGridObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

				interact = (found || object) && canInteractAny(hero, object, cmd->_param);
			}

			if (interact) {
				if (g_ngi->_msgObjectId2 == object->_id && g_ngi->_msgId == object->_copyId) {
					cmd->_cmd = kCmdNone;
				} else {
					handleObjectInteraction(hero, object, cmd->_param);
					started = 1;
				}
			} else {
				MctlCompound *compound = getSc2MctlCompoundForCurrentScene();

				if (compound && compound->_isEnabled && cmd->_param <= 0) {
					started = CursorController_adjustToBorderPoint(inputController(g_ngi->_gameLoader.get()), cmd);

					const int x = cmd->_sceneClickX;
					const int y = cmd->_sceneClickY;

					if (g_ngi->_msgX == x && g_ngi->_msgY == y) {
						cmd->_cmd = kCmdNone;
					} else {
						AniObject *walker = scene->findAniObjectByCopy(g_ngi->_gameLoader->_heroId, -1);

						if (!walker || isFree(walker)) {
							started = startWalkTo(g_ngi->_gameLoader->_heroId, -1, x, y, 0);

							if (started) {
								Command *reset = new Command(g_ngi->_gameLoader->_heroId, kCmdMessage, kMsgResetDest, 0, 0, 0, 1, 0, 0, 0);

								reset->_x = x;
								reset->_excFlags |= 3;
								reset->_param = 1;
								reset->_y = y;
								reset->postMessage();
							}
						}
					}
				}
			}

			return started;
		}
		case kMsgPreloadScene:
			return gameLoaderPreloadScene(cmd->_parentId, cmd->_param);
		case kMsgSetScene:
			return gameLoaderSetScene(cmd->_parentId, cmd->_param);
		case kMsgResetDest:
			if (scene && g_ngi->_msgObjectId2
					&& (!(cmd->_param & 4) || g_ngi->_msgObjectId2 != cmd->_z || g_ngi->_msgId != cmd->_invId)) {
				AniObject *ani = scene->findAniObjectByCopy(g_ngi->_msgObjectId2, g_ngi->_msgId);

				if (ani) {
					ani->_flags &= ~kHiddenFlag;
					ani->_flags &= 0xFEFF;
					ani->stopQueue();
				}
			}

			g_ngi->_msgX = 0;
			g_ngi->_msgY = 0;
			g_ngi->_msgObjectId2 = 0;
			g_ngi->_msgId = 0;

			if ((cmd->_param & 1) || (cmd->_param & 2)) {
				g_ngi->_msgX = cmd->_x;
				g_ngi->_msgY = cmd->_y;
			}

			if (cmd->_param & 4) {
				g_ngi->_msgObjectId2 = cmd->_z;
				g_ngi->_msgId = cmd->_invId;
			}

			return started;
		default:
			return started;
		}
	case kCmdStartWalkTo:
		return startWalkTo(cmd->_parentId, cmd->_param, cmd->_x, cmd->_y, cmd->_invId);
	case kCmdDoSomeAnimation:
		return doSomeAnimation(cmd->_parentId, cmd->_param, cmd->_invId);
	case kCmdDoSomeAnimation2:
		return doSomeAnimation2(cmd->_parentId, cmd->_param);
	case kCmdObjectInteraction:
		if (scene) {
			VisibleObject *object;

			if (!cmd->_z)
				object = scene->findPictureObjectById(cmd->_x, cmd->_y);
			else if (cmd->_z == 1)
				object = scene->findAniObjectByCopy(cmd->_x, cmd->_y);
			else
				object = static_cast<PopScene *>(scene)->getGridObjectById(cmd->_x);

			if (object) {
				if (cmd->_z == 1 && scene->_popovichDialogs)
					scene->_popovichDialogs->stopTalk(object->_id);

				AniObject *subject = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);

				handleObjectInteraction(subject, object, cmd->_invId);

				return 1;
			}
		}

		return started;
	case kCmdAddInvItem:
		if (cmd->_auxParam) {
			AniObject *ani = scene ? scene->findAniObjectByCopy(cmd->_parentId, cmd->_param) : nullptr;

			if (ani) {
				getGameLoaderInventory()->addItem2(ani);
				started = 1;
				getGameLoaderInventory()->recalcItemPos();

				return started;
			}
		} else {
			started = 1;
			getGameLoaderInventory()->addItem(cmd->_parentId, 1);
		}

		getGameLoaderInventory()->recalcItemPos();

		return started;
	case kCmdRemoveInvItem:
		if (cmd->_auxParam) {
			if (cmd->_invId) {
				AniObject *hero = scene ? scene->findAniObjectByCopy(g_ngi->_gameLoader->_heroId, -1) : nullptr;

				if (hero) {
					getGameLoaderInventory()->removeItem2(scene, cmd->_parentId, hero->pivotX() + cmd->_x,
							hero->pivotY() + cmd->_y, hero->_z + cmd->_z);
				}
			} else {
				getGameLoaderInventory()->removeItem2(scene, cmd->_parentId, cmd->_x, cmd->_y, cmd->_z);
			}
		} else {
			getGameLoaderInventory()->removeItem(cmd->_parentId, 1);
		}

		getGameLoaderInventory()->recalcItemPos();

		return 1;
	case kCmdSetCursor:
		g_ngi->setCursor(cmd->_param);
		return started;
	case kCmdDisableInput:
		setInputDisabled(1);
		return started;
	case kCmdEnableInput:
		setInputDisabled(0);
		return started;
	case kCmdUser:
		if (cmd->_objtype == kObjTypeObjstateCommand) {
			ObjstateCommand *state = static_cast<ObjstateCommand *>(cmd);

			started = 1;

			if (cmd->_param == 1) {
				logicVar_set(state->_objCommandName.c_str(), state->_value);
			} else if (cmd->_param == 5) {
				logicVar_inc(state->_objCommandName.c_str());
				state->_value++;
			} else if (cmd->_param == 6) {
				logicVar_dec(state->_objCommandName.c_str());
			} else {
				logicVar_set(state->_objCommandName.c_str(), state->_value);
			}
		}

		return started;
	case kCmdRemoveAllItems:
		getGameLoaderInventory()->removeAllItems();
		getGameLoaderInventory()->recalcItemPos();

		return 1;
	default:
		return started;
	}
}

} // End of namespace Popovich

} // End of namespace NGI
