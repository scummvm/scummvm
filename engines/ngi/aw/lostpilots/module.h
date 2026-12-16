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

#ifndef NGI_LOSTPILOTS_MODULE_H
#define NGI_LOSTPILOTS_MODULE_H

#include "ngi/gamemodule.h"

namespace NGI {

namespace Lostpilots {

// The arcade framework of Lostpilots; Vladimir builds on it
class Module : public GameModule {
public:
	explicit Module(NGIEngine *vm) : GameModule(vm) {}

	bool doSetScene(const Entrance &entrance) override;
	void messageQueueCallback1(MessageQueue *queue, int par) override;
	Scene *createScene(int sceneId) override;
	bool usesVrtPutDib() override { return true; }
	// AniObject_render (41C8E0), Movement_draw (41AE60): drawn at their size
	bool scalesAnimations() override { return false; }
	bool canSaveGameState() override;
	bool canLoadGameState() override { return false; }
	Common::Error loadGameState(int slot) override;
	Common::Error saveGameState(int slot, const Common::String &description, bool isAutosave) override;
	bool loadGameData(int scene) override;
	void restartGame() override;
	void restartFromLoop() override;
	void freeGameLoader() override;
	void storeSettings() override;
	bool updateEvents() override;
	bool updateDue(uint32 elapsed) override;
	uint32 frameMs() override;
	bool hasOwnTiming() override { return true; }
	uint32 passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates) override;
	void updateCursorCommon() override;
	void closeModalObject() override;
	Graphics::PixelFormat screenFormat(const Graphics::PixelFormat &host) override;
	void screenCreated() override;
	bool updateScreen(uint32 elapsed) override;
	bool hasRepositoryScenes() override { return true; }
	bool cullsSilentSounds() override { return true; }
	bool presentArea(const Common::Rect &area, const Graphics::PixelFormat &host) override;
	Common::String soundDirName(int sceneId) override;
	Common::String waveFileName(const Common::String &path) override;
};

GameModule *createModule(NGIEngine *vm);

} // End of namespace Lostpilots

} // End of namespace NGI

#endif
