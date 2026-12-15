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

#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/gameloader.h"
#include "ngi/interaction.h"
#include "ngi/motion.h"
#include "ngi/input.h"
#include "ngi/adv/popovich/framework.h"

#include "ngi/adv/fullpipe/constants.h"

namespace NGI {

void global_messageHandler_KickStucco() {
	Movement *mov = g_ngi->_aniMan->getMovement(MV_MAN_HMRKICK);
	int end = mov->_currMovement ? mov->_currMovement->_phases.size() : mov->_phases.size();
	bool flip = false;

	for (int i = 0; i < end; i++) {
		Command *ex = mov->getPhase(i)->getCommand();

		if (ex && ex->_cmd == kCmdSound && ex->_messageNum == SND_CMN_015) {
			if (flip) {
				ex->_messageNum = SND_CMN_055;
			} else {
				ex->_messageNum = SND_CMN_054;
				flip = true;
			}
		}
	}

	mov = g_ngi->_aniMan->getMovement(MV_MAN_HMRKICK_COINLESS);
	end = mov->_currMovement ? mov->_currMovement->_phases.size() : mov->_phases.size();
	flip = false;

	for (int i = 0; i < end; i++) {
		Command *ex = mov->getPhase(i)->getCommand();

		if (ex && ex->_cmd == kCmdSound && ex->_messageNum == SND_CMN_015) {
			if (flip) {
				ex->_messageNum = SND_CMN_055;
			} else {
				ex->_messageNum = SND_CMN_054;
				flip = true;
			}
		}
	}
}

void global_messageHandler_KickMetal() {
	Movement *mov = g_ngi->_aniMan->getMovement(MV_MAN_HMRKICK);
	int end = mov->_currMovement ? mov->_currMovement->_phases.size() : mov->_phases.size();

	for (int i = 0; i < end; i++) {
		Command *ex = mov->getPhase(i)->getCommand();

		if (ex && ex->_cmd == kCmdSound) {
			if (ex->_messageNum == SND_CMN_054 || ex->_messageNum == SND_CMN_055)
				ex->_messageNum = SND_CMN_015;
		}
	}

	mov = g_ngi->_aniMan->getMovement(MV_MAN_HMRKICK_COINLESS);
	end = mov->_currMovement ? mov->_currMovement->_phases.size() : mov->_phases.size();

	for (int i = 0; i < end; i++) {
		Command *ex = mov->getPhase(i)->getCommand();

		if (ex && ex->_cmd == kCmdSound) {
			if (ex->_messageNum == SND_CMN_054 || ex->_messageNum == SND_CMN_055)
				ex->_messageNum = SND_CMN_015;
		}
	}
}

int global_messageHandler1(Command *cmd) {
	debugC(5, kDebugEvents, "global_messageHandler1: %d %d", cmd->_cmd, cmd->_messageNum);

	if (cmd->_excFlags & 0x10000) {
		if (cmd->_messageNum == MV_MAN_TOLADDER)
			cmd->_messageNum = MV_MAN_TOLADDER2;
		if (cmd->_messageNum == MV_MAN_STARTLADDER)
			cmd->_messageNum = MV_MAN_STARTLADDER2;
		if (cmd->_messageNum == MV_MAN_GOLADDER)
			cmd->_messageNum = MV_MAN_GOLADDER2;
		if (cmd->_messageNum == MV_MAN_STOPLADDER)
			cmd->_messageNum = MV_MAN_STOPLADDER2;
	}

	if (g_ngi->_inputDisabled) {
		if (cmd->_cmd == kCmdMessage) {
			switch (cmd->_messageNum) {
			case kMsgLButtonDown:
			case kMsgLButtonUp:
			case kMsgKeyDown:
			case 106:
				cmd->_cmd = kCmdNone;
				break;
			default:
				break;
			}
		}
	}

	if (cmd->_cmd == kCmdMessage) {
		switch (cmd->_messageNum) {
		case MSG_MANSHADOWSON:
			g_ngi->_aniMan->_shadowsOn = 1;
			break;
		case MSG_HMRKICK_STUCCO:
			global_messageHandler_KickStucco();
			break;
		case MSG_MANSHADOWSOFF:
			g_ngi->_aniMan->_shadowsOn = 0;
			break;
		case MSG_DISABLESAVES:
			g_ngi->disableSaves(cmd);
			break;
		case MSG_ENABLESAVES:
			g_ngi->enableSaves();
			break;
		case MSG_HMRKICK_METAL:
			global_messageHandler_KickMetal();
			break;
		case kMsgLButtonDown: // left mouse
			if (g_ngi->_inventoryScene) {
				if (getGameLoaderInventory()->onMouseLKeyDown(cmd))
					cmd->_cmd = kCmdNone;
			}
			break;
		case kMsgRButtonDown: // right mouse
			if (getGameLoaderInventory()->getSelectedItemId()) {
				getGameLoaderInventory()->unselectItem(0);
				cmd->_cmd = kCmdNone;
			}
			break;
		case kMsgKeyDown: // keydown
			switch (cmd->_param) {
			case kActionPause: 
				if (g_ngi->_currentScene) {
					getGameLoaderInventory()->unselectItem(0);
					g_ngi->openMainMenu();
					cmd->_cmd = kCmdNone;
				}
				break;
			case kActionStopSounds:
				g_ngi->stopAllSounds();
				cmd->_cmd = kCmdNone;
				break;
			case kActionToggleMute:
				g_ngi->toggleMute();
				cmd->_cmd = kCmdNone;
				break;
			case kActionInventory:
				if (getGameLoaderInventory()->getIsLocked()) {
					if (getGameLoaderInventory()->getIsInventoryOut()) {
						getGameLoaderInventory()->setIsLocked(0);
					}
				} else {
					getGameLoaderInventory()->slideOut();
					getGameLoaderInventory()->setIsLocked(1);
				}
				break;
			case kActionMapOpen:
				if (g_ngi->_flgCanOpenMap)
					g_ngi->openMap();
				cmd->_cmd = kCmdNone;
				break;
			case kActionHelp:
				if (g_ngi->_flgCanOpenMap)
					g_ngi->openHelp();
				cmd->_cmd = kCmdNone;
				break;
			case Common::KEYCODE_8:
				{
					int num = 32;
					for (uint i = 0; i < g_ngi->_gameLoader->_sc2array[num]._picAniInfos.size(); i++) {
						debug("pic %d, %d:", num, i);
						g_ngi->_gameLoader->_sc2array[num]._picAniInfos[i].print();
					}
				}
				break;
			default:
				g_ngi->defHandleKeyDown(cmd->_param);
				break;
			}
			break;
		case kMsgUpdate:
			if (!g_ngi->_inventoryScene)
				break;

			int invItem;

			if (g_ngi->_updateFlag && (invItem = g_ngi->_inventory2->getItemAtPos(&g_ngi->_mouseScreenPos))) {
				g_ngi->_cursorId = PIC_CSR_ITN;
				if (!g_ngi->_currSelectedInventoryItemId && !g_ngi->_aniMan->currMovement() &&
					!(g_ngi->_aniMan->_flags & 0x100) && g_ngi->_aniMan->isIdle()) {
					int st = g_ngi->_aniMan->currStatics()->_id;
					Command *newex = nullptr;

					if (st == ST_MAN_RIGHT) {
						newex = new Command(g_ngi->_aniMan->_id, kCmdStartMovement, rMV_MAN_LOOKUP, 0, 0, 0, 1, 0, 0, 0);
					} else if (st == (0x4000 | ST_MAN_RIGHT)) {
						newex = new Command(g_ngi->_aniMan->_id, kCmdStartMovement, MV_MAN_LOOKUP, 0, 0, 0, 1, 0, 0, 0);
					}

					if (newex) {
						newex->_param = g_ngi->_aniMan->_copyId;
						newex->_excFlags |= 3;
						newex->postMessage();
					}
				}

				if (g_ngi->_currSelectedInventoryItemId != invItem)
					g_ngi->playSound(SND_CMN_070, 0);

				g_ngi->_currSelectedInventoryItemId = invItem;
				g_ngi->setCursor(g_ngi->_cursorId);
				break;
			}
			if (g_ngi->_updateCursorCallback)
				g_ngi->_updateCursorCallback();

			g_ngi->_currSelectedInventoryItemId = 0;
			g_ngi->setCursor(g_ngi->_cursorId);
			break;
		case kMsgInventory: // open map
			if (cmd->_auxParam == 11 && cmd->_z == ANI_INV_MAP && g_ngi->_flgCanOpenMap)
				g_ngi->openMap();
			break;
		default:
			break;
		}
	}

	if (cmd->_cmd == kCmdAddInvItem) {
		getGameLoaderInventory()->recalcItemPos();

		Command *newex = new Command(0, kCmdSound, SND_CMN_031, 0, 0, 0, 1, 0, 0, 0);

		newex->_z = 1;
		newex->_excFlags |= 3;
		newex->postMessage();

		return 1;
	} else if (cmd->_cmd == kCmdRemoveInvItem) {
		getGameLoaderInventory()->recalcItemPos();

		return 1;
	}

	return 0;
}

void staticANIObjectCallback(int *arg) {
	(*arg)--;
}

int global_messageHandler2(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	int res = 0;
	AniObject *ani;

	switch (cmd->_messageNum) {
	case 0x44c8:
		if (g_ngi->_game->handleUnk3Message(cmd))
			break;
		// Unk3_sub_4477A0 (4477A0) of 1.1.15 does nothing, the table is never filled
		break;

	case kMsgSetAniZ:
		ani = g_ngi->_currentScene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (ani)
			ani->_z = cmd->_z;
		break;

	case kMsgSetAniCallback:
		ani = g_ngi->_currentScene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (ani) {
			if (cmd->_z) {
				ani->setFlags40(true);
				ani->_callback2 = staticANIObjectCallback;
			} else {
				ani->setFlags40(false);
				ani->_callback2 = nullptr; // Really NULL
			}
		}
		break;

	case kMsgClearPhaseMessage:
		ani = g_ngi->_currentScene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (ani) {
			Movement *mov = ani->currMovement();
			if (mov)
				mov->_curPhase->_messageNum = 0;
		}
		break;

	default:
#if 0
		// We never put anything into _defMsgArray
		while (::iterator it = g_ngi->_defMsgArray.begin(); it != g_ngi->_defMsgArray.end(); ++it)
			if (((Command *)*it)->_wait == _messageNum) {
				((Command *)*it)->firef34(v13);
				res = 1;
			}
#endif

		//debug_msg(_messageNum);

		// the 2005 build pans the sounds in GameLoader::updateContent
		if (g_ngi->usesEngine2005())
			return res;

		if (!g_ngi->_soundEnabled || cmd->_messageNum != kMsgUpdate || g_ngi->_currSoundListCount <= 0)
			return res;

		for (int snd = 0; snd < g_ngi->_currSoundListCount; snd++) {
			SoundList *s = g_ngi->_currSoundList1[snd];
			int ms = s->getCount();
			for (int i = 0; i < ms; i++) {
				s->getSoundByIndex(i).setPanAndVolumeByStaticAni();
			}
		}
	}

	return res;
}

int global_messageHandler3(Command *cmd) {
	int result = 0;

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

	AniObject *ani, *ani2;

	switch (cmd->_cmd) {
	case kCmdMessage:
		switch (cmd->_messageNum) {
		case kMsgPreloadScene:
			debugC(0, kDebugEvents, "preload: { %d, %d },", cmd->_parentId, cmd->_param);
			return g_ngi->_gameLoader->preloadScene(cmd->_parentId, cmd->_param);
		case kMsgSetScene:
			return g_ngi->_gameLoader->setScene(cmd->_parentId, cmd->_param);
		case kMsgResetDest:
			if (g_ngi->_currentScene && g_ngi->_msgObjectId2
					&& (!(cmd->_param & 4) || g_ngi->_msgObjectId2 != cmd->_z || g_ngi->_msgId != cmd->_invId)) {
				ani = g_ngi->_currentScene->findAniObjectByCopy(g_ngi->_msgObjectId2, g_ngi->_msgId);
				if (ani) {
					ani->_flags &= 0xFF7F;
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
			return result;
		case kMsgRButtonDown2004:
			if (!g_ngi->usesEngine2004())
				return result;

			// fall through
		case kMsgLButtonDown:
			if (g_ngi->_gameLoader->_interactionController->_enabled && g_ngi->_currentScene) {
				ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
				ani2 = g_ngi->_currentScene->findAniObjectByCopy(g_ngi->_gameLoader->_heroId);

				if (ani) {
					if (g_ngi->_msgObjectId2 == ani->_id && g_ngi->_msgId == ani->_copyId) {
						cmd->_cmd = kCmdNone;
						return result;
					}
					if (canInteractAny(ani2, ani, cmd->_param)) {
						handleObjectInteraction(ani2, ani, cmd->_param);
						return 1;
					}
				} else {
					int id = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
					PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(id, 0);
					if (pic) {
						if (g_ngi->_msgObjectId2 == pic->_id && g_ngi->_msgId == pic->_copyId) {
							cmd->_cmd = kCmdNone;
							return result;
						}
						if (!ani2 || canInteractAny(ani2, pic, cmd->_param)) {
							if (!ani2 || (ani2->isIdle() && !(ani2->_flags & 0x80) && !(ani2->_flags & 0x100)))
								handleObjectInteraction(ani2, pic, cmd->_param);
							return 1;
						}
					}
				}
			}
			if (getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId)->_isEnabled && cmd->_param <= 0) {
				// the 2004 engine adds the scroll offset to the target of the left click and walks with a5 = 1
				int walkX = cmd->_sceneClickX;
				int walkY = cmd->_sceneClickY;
				int walkFlag = 0;

				if (g_ngi->usesEngine2004() && cmd->_messageNum == kMsgLButtonDown) {
					walkX += g_ngi->_clickScrollX;
					walkY += g_ngi->_clickScrollY;
					walkFlag = 1;
				}

				if (g_ngi->_msgX != walkX || g_ngi->_msgY != walkY) {
					ani = g_ngi->_currentScene->findAniObjectByCopy(g_ngi->_gameLoader->_heroId);
					if (!ani || (ani->isIdle() && !(ani->_flags & 0x80) && !(ani->_flags & 0x100))) {
						debugC(0, kDebugPathfinding, "WWW 1");
						result = startWalkTo(g_ngi->_gameLoader->_heroId, -1, walkX, walkY, walkFlag);
						if (result) {
							Command *ex = new Command(g_ngi->_gameLoader->_heroId, kCmdMessage, kMsgResetDest, 0, 0, 0, 1, 0, 0, 0);

							ex->_param = 1;
							ex->_excFlags |= 3;
							ex->_x = walkX;
							ex->_y = walkY;
							ex->postMessage();
						}
					}
				} else {
					cmd->_cmd = kCmdNone;
				}
			}
			return result;
		default:
			return result;
		}
	case kCmdSetCursor:
		g_ngi->setCursor(cmd->_param);
		return result;
	case kCmdDisableInput:
		setInputDisabled(1);
		return result;
	case kCmdEnableInput:
		setInputDisabled(0);
		return result;
	case kCmdAddInvItem:
		if (cmd->_auxParam) {
			ani = g_ngi->_currentScene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
			if (ani) {
				getGameLoaderInventory()->addItem2(ani);
				result = 1;
			}
		} else {
			result = 1;
			getGameLoaderInventory()->addItem(cmd->_parentId, 1);
		}
		getGameLoaderInventory()->recalcItemPos();
		return result;
	case kCmdRemoveInvItem:
		if (cmd->_auxParam) {
			if (!cmd->_invId) {
				getGameLoaderInventory()->removeItem2(g_ngi->_currentScene, cmd->_parentId, cmd->_x, cmd->_y, cmd->_z);
				getGameLoaderInventory()->recalcItemPos();
				return 1;
			}
			ani = g_ngi->_currentScene->findAniObjectByCopy(g_ngi->_gameLoader->_heroId);
			if (ani) {
				getGameLoaderInventory()->removeItem2(g_ngi->_currentScene, cmd->_parentId, ani->pivotX() + cmd->_x, ani->pivotY() + cmd->_y, ani->_z + cmd->_z);
				getGameLoaderInventory()->recalcItemPos();
				return 1;
			}
		} else {
			getGameLoaderInventory()->removeItem(cmd->_parentId, 1);
		}
		getGameLoaderInventory()->recalcItemPos();
		return 1;
	case kCmdObjectInteraction:
		if (g_ngi->_currentScene) {
			VisibleObject *obj;
			if (cmd->_z)
				obj = g_ngi->_currentScene->findAniObjectByCopy(cmd->_x, cmd->_y);
			else
				obj = g_ngi->_currentScene->findPictureObjectById(cmd->_x, cmd->_y);
			handleObjectInteraction(g_ngi->_currentScene->findAniObjectByCopy(cmd->_parentId, cmd->_param), obj, cmd->_invId);
			result = 1;
		}
		return result;
	case kCmdStartWalkTo:
		return startWalkTo(cmd->_parentId, cmd->_param, cmd->_x, cmd->_y, cmd->_invId);
	case kCmdDoSomeAnimation:
		return doSomeAnimation(cmd->_parentId, cmd->_param, cmd->_invId);
	case kCmdDoSomeAnimation2:
		return doSomeAnimation2(cmd->_parentId, cmd->_param);
	case kCmdUser:
		if (cmd->_objtype == kObjTypeObjstateCommand) {
			ObjstateCommand *c = static_cast<ObjstateCommand *>(cmd);
			result = 1;
			g_ngi->setState(c->_objCommandName.c_str(), c->_value);
		}
		return result;
	default:
		return result;
	}
}

// global_messageHandler4_postQueueHead (43E2B0)
static int global_messageHandler4_postQueueHead(Command *cmd) {
	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(cmd->_parentId, cmd->_param);

	if (!ani)
		return 0;

	MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(ani->_messageQueueId);

	if (!mq)
		return 0;

	Command *head = mq->getCommandByIndex(0);

	if (!head)
		return 0;

	mq->removeCommand(0, false);
	head->postMessage();

	return 1;
}

int global_messageHandler4(Command *cmd) {
	AniObject *ani = nullptr;
	Scene *scene = g_ngi->_currentScene;

	switch (cmd->_cmd) {
	case kCmdQueue: {
		MessageQueue *source = scene ? scene->findMessageQueue(cmd->_messageNum) : nullptr;
		if (!source) {
			warning("Could not find message queue %d", cmd->_messageNum);
			if (!(cmd->_excFlags & 1))
				updateGlobalMessageQueue(cmd->_parId, 0);
			break;
		}
		MessageQueue *mq = new MessageQueue(source, cmd->_parId, 0);

		if (cmd->_excFlags & 1)
			mq->_flag1 = 1;
		else
			mq->_flag1 = 0;

		// the 2005 build keeps the wait of the command in the flags of the queue
		if (g_ngi->usesEngine2005() && cmd->_wait)
			mq->setFlags(mq->getFlags() | 1);

		mq->next();
		break;
	}
	case kCmdSetAniQueue:
		if (!scene)
			break;

		ani = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (!ani)
			break;

		ani->trySetMessageQueue(cmd->_messageNum, cmd->_parId);
		break;

	case kCmdStartMovement: {
		if (!scene)
			break;

		ani = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (!ani)
			break;

		// 43A070 of dobrynya: the movement -1 is a random one of the animation
		g_ngi->_game->onStartMovement(cmd);

		int flags = cmd->_z;
		if (flags <= 0)
			flags = -1;

		ani->startMovement(cmd->_messageNum, (cmd->_excFlags & 1) ? 0 : cmd->_parId, flags, cmd->_mirror, false, cmd->_reverse, -1);

		break;
	}
	case kCmdStartAnimEx:
		if (!scene)
			break;

		ani = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (!ani)
			break;

		ani->startAnimEx(cmd->_messageNum, cmd->_parId, -1, -1);
		break;

	case kCmdStartSliding: {
		if (!scene)
			break;

		ani = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (!ani)
			break;

		int flags = cmd->_z;
		if (flags <= 0)
			flags = -1;

		if (cmd->_objtype == kObjTypeExCommand2) {
			ExCommand2 *cmd2 = static_cast<ExCommand2 *>(cmd);

			if (cmd->_excFlags & 1) {
				ani->startSliding(cmd->_messageNum, 0, cmd->_x, cmd->_y, cmd2->_points, flags, cmd->_mirror);
			} else {
				ani->startSliding(cmd->_messageNum, cmd->_parId, cmd->_x, cmd->_y, cmd2->_points, flags, cmd->_mirror);
			}
		}
		break;
	}
	case kCmdPlayIdle:
		if (!scene)
			break;

		ani = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (!ani)
			break;

		ani->setQueue(nullptr);
		ani->playIdle();
		break;
	case kCmdUnused9:
		// Nop in original
		break;
	case kCmdSetSceneY:
		scene->_y = cmd->_messageNum - cmd->_messageNum % g_ngi->_scrollSpeed;
		break;

	case kCmdSetSceneX:
		scene->_x = cmd->_messageNum - cmd->_messageNum % g_ngi->_scrollSpeed;
		break;

	case kCmdMoveToStatic: {
		if (!scene)
			break;
		ani = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (!ani)
			break;

		if (g_ngi->usesXMLProject()) {
			if (cmd->_auxParam)
				ani->_flags |= 4;
			if (!cmd->_messageNum)
				break;
		}
		MessageQueue *mq = ani->getMessageQueue();
		MessageQueue *mq2 = ani->moveToStatic(cmd->_messageNum);

		if (!mq2 || !mq2->getCommandByIndex(0) || !mq)
			break;

		mq2->_parId = mq->_listId;
		mq2->_flag1 = (cmd->_wait == 0);
		break;
	}
	case kCmdSetStatic:
		if (!scene)
			break;

		ani = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (!ani)
			break;

		ani->_flags |= 4;
		ani->setStatic(cmd->_messageNum);
		break;

	case kCmdHide:
		if (!scene)
			break;

		ani = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (!ani) {
			g_ngi->_game->onHideMissingAni(cmd);

			break;
		}

		ani->hide();
		break;

	case kCmdShowFromScene:
		if (!scene || scene->findAniObjectByCopy(cmd->_parentId, cmd->_param) == nullptr) {
			ani = g_ngi->findScene(cmd->_invId)->findAniObjectByCopy(cmd->_parentId);
			if (ani) {
				ani = new AniObject(ani);
				scene->addStaticAni(ani, 1);
			}
		}

		// fall through
	case kCmdShow:
		if (scene)
			ani = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);

		if (!ani) {
			if (scene)
				g_ngi->_game->onShowMissingAni(cmd);

			break;
		}

		// the 2005 build only skips -1
		if (g_ngi->usesEngine2005() ? cmd->_z != -1 : cmd->_z >= 0)
			ani->_z = cmd->_z;

		// the 2005 build does not tie the object to the queue when the command does not wait (43A92D)
		ani->show1(cmd->_x, cmd->_y, cmd->_messageNum, g_ngi->usesEngine2005() && (cmd->_excFlags & 1) ? 0 : cmd->_parId);
		break;

	case kCmdShow2:
		if (!scene)
			break;

		ani = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (!ani)
			break;

		if (g_ngi->usesEngine2005() ? cmd->_z != -1 : cmd->_z >= 0)
			ani->_z = cmd->_z;

		ani->show2(cmd->_x, cmd->_y, cmd->_messageNum, cmd->_parId);
		break;

	case kCmdScrollScene: {
		if (!scene->_pictureObjects.size())
			break;

		int offX = g_ngi->_scrollSpeed * (cmd->_x / g_ngi->_scrollSpeed);
		int offY = g_ngi->_scrollSpeed * (cmd->_y / g_ngi->_scrollSpeed);

		if (cmd->_messageNum) {
			scene->_x = offX - g_ngi->_sceneRect.left;
			scene->_y = offY - g_ngi->_sceneRect.top;

			if (cmd->_wait) {
				scene->_messageQueueId = cmd->_parId;
			}
		} else {
			g_ngi->_sceneRect.translate(offX - g_ngi->_sceneRect.left, offY - g_ngi->_sceneRect.top);

			scene->_x = 0;
			scene->_y = 0;

			scene->updateScrolling2();
		}
		break;
	}
	case kCmdSetFlags:
		if (!scene)
			break;

		ani = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);
		if (!ani)
			break;

		ani->_flags = cmd->_messageNum | (ani->_flags & ~cmd->_z);

		break;

	case kCmdSound:
		if (!g_ngi->_game->handleSoundMessage(cmd))
			global_messageHandler_handleSound(cmd);
		break;

	case kCmdUnused11:
		// the 2005 build: the dialog part _messageNum says, _parId is the queue that waits
		if (g_ngi->usesEngine2005() && scene && scene->_dialogs)
			scene->_dialogs->say(cmd->_messageNum, cmd->_parId);
		break;
	case kCmdUnused12:
		break;
	case kCmdPostQueueHead:
		if (!g_ngi->usesEngine2004())
			return 0;

		if (!g_ngi->_game->handlePostQueueHead(cmd))
			global_messageHandler4_postQueueHead(cmd);
		break;
	default:
		return 0;
		break;
	}

	return 1;
}

int MovGraph::messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum != kMsgUpdate)
		return 0;

	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(g_ngi->_gameLoader->_heroId);

	if (!getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId))
		return 0;

	if (getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId)->_objtype != kObjTypeMovGraph || !ani)
		return 0;

	MovGraph *gr = getSc2MovGraphBySceneId(g_ngi->_currentScene->_sceneId);

	MovGraphLink *link = nullptr;
	double mindistance = 1.0e10;
	Common::Point point;

	for (LinkList::iterator i = gr->_links.begin(); i != gr->_links.end(); ++i) {
		point.x = ani->pivotX();
		point.y = ani->pivotY();

		double dst = gr->putToLink(&point, *i, 0);
		if (dst >= 0.0 && dst < mindistance) {
			mindistance = dst;
			link = *i;
		}
	}

	int top;

	if (link) {
		MovGraphNode *node = link->_graphSrc;

		double sq = (ani->pivotY() - node->_y) * (ani->pivotY() - node->_y) + (ani->pivotX() - node->_x) * (ani->pivotX() - node->_x);
		// MovGraph_messageHandler (458E00): the byte 2 of the first int of the node (field_14)
		int off = (static_cast<int>(node->_flags) >> 16) & 0xFF;
		double off2 = ((static_cast<int>(link->_graphDst->_flags) >> 16) & 0xff) - off;

		top = (off + (int)(sqrt(sq) * off2 / link->_length)) & 0xFF;
	} else {
		top = (static_cast<int>(gr->findNearestNode(ani->pivotX(), ani->pivotY())->_flags) >> 16) & 0xff;
	}

	if (ani->currMovement()) {
		ani->currMovement()->_curPhase->_rect.top = 255 - top;
		return 0;
	}

	if (ani->currStatics())
		ani->currStatics()->_rect.top = 255 - top;

	return 0;
}

} // End of namespace NGI
