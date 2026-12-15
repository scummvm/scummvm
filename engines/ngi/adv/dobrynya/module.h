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


#ifndef NGI_DOBRYNYA_MODULE_H
#define NGI_DOBRYNYA_MODULE_H

#include "ngi/adv/popovich/module.h"

namespace NGI {

namespace Dobrynya {

// The Three Bogatyrs: Dobrynia Nikitich and the Serpent Gorynych (Dobrynya): the scene switch and
// the data of its own, the rest is Popovich
class Module : public Popovich::Module {
public:
	explicit Module(NGIEngine *vm) : Popovich::Module(vm) {}

	bool doSetScene(const Entrance &entrance) override;
	void messageQueueCallback1(MessageQueue *queue, int par) override;
	Scene *createScene(int sceneId) override;
	GameLoader *createGameLoader() override;
	InteractionController *createInteractionController() override;
	MctlCompound *createMctlCompound() override;
	bool loadGameData(int scene) override;
	void restartGame() override;
	void restartFromLoop() override;
	void freeGameLoader() override;
	void updateCursorCommon() override;
	void closeModalObject() override;
	void updateScrollSpeed() override;
	int (*messageHandler3())(Command *cmd) override;
	bool handlePostQueueHead(Command *cmd) override;
	void onStartMovement(Command *cmd) override;
	void onHideMissingAni(Command *cmd) override;
	void onShowMissingAni(Command *cmd) override;
	bool isInventoryDrawn() override;
	bool renderAniObject(AniObject *ani) override;
	bool scalesAnimations() override { return false; }
	bool usesSoundLibs() override { return true; }
	bool panNeedsScene() override { return true; }
	InventoryLayout inventoryLayout() override;
};

GameModule *createModule(NGIEngine *vm);

} // End of namespace Dobrynya

} // End of namespace NGI

#endif
