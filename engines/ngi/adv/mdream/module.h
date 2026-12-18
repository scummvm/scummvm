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

#ifndef NGI_MDREAM_MODULE_H
#define NGI_MDREAM_MODULE_H

#include "common/ptr.h"

#include "ngi/gamemodule.h"

namespace NGI {

namespace Mdream {

class LooseIndex;
class Runtime;

// Magic Dream (Volshebny son), 1997: the first NGI game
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
	GameLoader *createGameLoader() override;
	NGI::Scene *createScene(int sceneId) override;
	CursorController *createInputController() override { return nullptr; }
	InteractionController *createInteractionController() override { return nullptr; }
	bool updateDue(uint32 elapsed) override;
	uint32 frameMs() override;
	bool hasOwnTiming() override { return true; }
	void executeQueueCommand(MessageQueue *queue, Command *cmd) override;
	Common::Archive *createLibrary(const Common::Path &name) override;
	Common::String memberName(const Common::String &name) override;
	Common::SeekableReadStream *openLooseFile(const Common::Path &name) override;

private:
	Common::ScopedPtr<Runtime> _runtime;
	Common::SharedPtr<LooseIndex> _looseIndex;

	const Common::SharedPtr<LooseIndex> &looseIndex();
};

GameModule *createModule(NGIEngine *vm);

} // End of namespace Mdream

} // End of namespace NGI

#endif
