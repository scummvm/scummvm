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

#ifndef NGI_NEWROBINSON_MODULE_H
#define NGI_NEWROBINSON_MODULE_H

#include "common/ptr.h"

#include "ngi/gamemodule.h"
#include "ngi/ngi.h"

namespace NGI {

namespace Newrobinson {

class Game;

// New Robinson (Novy Robinzon), 1999: script driven, no .gam file
class Module : public GameModule {
public:
	explicit Module(NGIEngine *vm);
	~Module() override;

	uint32 readProjectVersion(MfcArchive &file) override { return 0; }
	bool doSetScene(const Entrance &entrance) override;
	bool canSaveGameState() override { return false; }
	bool canLoadGameState() override { return false; }
	Common::Error loadGameState(int slot) override;
	Common::Error saveGameState(int slot, const Common::String &description, bool isAutosave) override;
	bool loadGameData(int scene) override;
	void restartGame() override;
	void restartFromLoop() override;
	void freeGameLoader() override;
	bool updateEvents() override;
	void updateCursorCommon() override;
	void closeModalObject() override;
	void messageQueueCallback1(MessageQueue *queue, int par) override;
	bool updateScreen(uint32 elapsed) override;
	Common::Point screenSize() override { return Common::Point(640, 480); }
	Graphics::PixelFormat screenFormat(const Graphics::PixelFormat &host) override;
	bool presentArea(const Common::Rect &area, const Graphics::PixelFormat &host) override;
	CursorController *createInputController() override { return nullptr; }
	InteractionController *createInteractionController() override { return nullptr; }
	bool updateDue(uint32 elapsed) override;
	uint32 frameMs() override;
	uint32 passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates) override;
	bool hasOwnTiming() override { return true; }
	int archiveFolderDepth() override { return 3; }
	bool isArchiveName(const Common::String &lowerName) override;
	bool hasScriptMembers() override { return true; }

	Game *game() { return _state.get(); }

private:
	Common::ScopedPtr<Game> _state;
	Palette _palette;
	bool _shown = false;
};

GameModule *createModule(NGIEngine *vm);

/** The game that runs, null when the module is not the one of New Robinson */
Game *activeGame();

} // End of namespace Newrobinson

} // End of namespace NGI

#endif
