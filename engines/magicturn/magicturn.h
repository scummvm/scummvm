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

#ifndef MAGICTURN_MAGICTURN_H
#define MAGICTURN_MAGICTURN_H

#include "common/error.h"
#include "common/ptr.h"
#include "common/queue.h"
#include "common/random.h"

#include "engines/engine.h"

#include "magicturn/input.h"

struct ADGameDescription;

namespace Common {
class Serializer;
}

namespace Graphics {
struct Surface;
}

namespace MagicTurn {

class Game;
class MaterialManager;
class Overlay;
class Renderer;
class Scene;

/**
 * The engine of Magic Turn
 *
 * The virtual methods are the parts that are different in the first game of the series, The Sixth Dimension.
 */
class MagicTurnEngine : public Engine {
	friend class Console;

public:
	MagicTurnEngine(OSystem *syst, const ADGameDescription *gameDesc);
	~MagicTurnEngine() override;

	Common::String getGameId() const;

	bool hasFeature(EngineFeature f) const override;
	void syncSoundSettings() override;
	void applyGameSettings() override;

	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override { return true; }
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;

	void drawThumbnail(Graphics::Surface &thumbnail);

protected:
	// Engine APIs
	Common::Error run() override;
	void pauseEngineIntern(bool pause) override;

	virtual void createGame();
	virtual void mainLoop();
	virtual void updateGame();
	virtual void drawFrame();
	virtual bool isGameFinished() const;
	virtual Common::Error syncGame(Common::Serializer &s);

	/** Get how many steps the game has to run now. They always have the same length, whatever the frame rate is. */
	uint countSteps(uint stepMillis);

	/** Get the input for the next step */
	Input takeInput();

	Common::RandomSource _rnd;
	Common::ScopedPtr<Renderer> _gfx;

private:
	void processEvents();
	void processAction(uint action, bool pressed);

	const ADGameDescription *_gameDescription;

	Common::ScopedPtr<MaterialManager> _materialManager;
	Common::ScopedPtr<Game> _game;
	Common::ScopedPtr<Scene> _scene;
	Common::ScopedPtr<Overlay> _overlay;

	Input _input;
	Common::Queue<byte> _pressedKeys; // Each game step only handles one of them
	uint32 _lastUpdateTime;
	uint32 _pendingTime; // In milliseconds, not simulated yet
	bool _ignoreElapsedTime; // At the next update, for example because a menu was open
};

} // End of namespace MagicTurn

#endif // MAGICTURN_MAGICTURN_H
