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

#ifndef ULTIMA5_H
#define ULTIMA5_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/system.h"
#include "common/error.h"
#include "common/ptr.h"
#include "common/serializer.h"
#include "engines/engine.h"
#include "ultima/detection.h"
#include "ultima/shared/engine/events.h"
#include "ultima/ultima5/data/location_map.h"
#include "ultima/ultima5/data/look_names.h"
#include "ultima/ultima5/data/savegame.h"
#include "ultima/ultima5/gfx/charset.h"
#include "ultima/ultima5/data/world_map.h"
#include "ultima/ultima5/gfx/tileset.h"
#include "ultima/ultima5/logic/game_random.h"
#include "ultima/ultima5/audio/music.h"
#include "ultima/ultima5/audio/sound.h"
#include "ultima/ultima5/logic/visibility_logic.h"

namespace Ultima {
namespace Ultima5 {

class Ultima5Engine : public Engine, public Shared::Events {
private:
	const Ultima::UltimaGameDescription *_gameDescription;

protected:
	// Engine APIs
	Common::Error run() override;

	bool shouldQuit() const override {
		return Engine::shouldQuit();
	}

	/**
	 * Goes back to the title screen
	 */
	void returnToMainMenu() override;

	/**
	 * Applies a change to the graphics mode from the game options dialog
	 */
	void applyGameSettings() override;

public:
	Common::ScopedPtr<Gfx::CharSet> _charset;
	Common::ScopedPtr<Gfx::CharSet> _runes;
	Data::LocationMap _location;
	Data::LookNames _lookNames;
	Data::Savegame _savegame;
	GameRandom _gameRandom;
	VisibilityLogic _visibility;
	Data::WorldMap _world;
	Gfx::Tileset _tileset;

	// Which of the renderers is in use
	Data::RenderMode _renderMode = Data::RENDER_EGA;

public:
	// What the colors of the view are changed by, and for how long
	struct FlashStep {
		byte _color;
		int _ms;
	};

private:
	Common::ScopedPtr<Music> _music;
	Common::ScopedPtr<Sound> _sound;
	bool _shakeRequested = false;
	Common::Array<FlashStep> _flashSteps;
	uint32 _flashStart = 0;

public:
	/**
	 * Gives the music player, which is made when the music is first wanted
	 */
	Music &music();

	/**
	 * Gives the player of the sounds the game makes, which is made when one is first wanted
	 */
	Sound &sound();

	/**
	 * Asks for the view of the map to be shaken
	 */
	void shake() {
		_shakeRequested = true;
	}

	/**
	 * Has the view of the map shown in inverted colors for a time, as with the magic of a spell
	 * @param color		What the colors are changed by, which is white to turn them over
	 */
	void flash(byte color, int ms) {
		FlashStep step = { color, ms };
		flashSteps(&step, 1);
	}

	/**
	 * Has the colors of the view of the map changed by one thing after another
	 */
	void flashSteps(const FlashStep *steps, int count) {
		_flashSteps.assign(steps, steps + count);
		_flashStart = g_system->getMillis();
	}

	/**
	 * Gives what the colors of the view of the map are being changed by, or nothing
	 */
	byte flashColor() const {
		uint32 elapsed = g_system->getMillis() - _flashStart;

		for (uint i = 0; i < _flashSteps.size(); ++i) {
			if (elapsed < (uint32)_flashSteps[i]._ms)
				return _flashSteps[i]._color;

			elapsed -= _flashSteps[i]._ms;
		}

		return 0;
	}

	/**
	 * Tells if a shake was asked for, which is forgotten once it is
	 */
	bool takeShake() {
		const bool requested = _shakeRequested;
		_shakeRequested = false;
		return requested;
	}

	/**
	 * Has a tune be the one that plays, or none, unless the music is turned off
	 */
	void cueMusic(int track);

	/**
	 * Plays Reunion, and Rule Britannia after it
	 */
	void cueReunion();

public:
	Ultima5Engine(OSystem *syst, const Ultima::UltimaGameDescription *gameDesc);
	~Ultima5Engine() override;

	uint32 getFeatures() const;

	/**
	 * Returns the game Id
	 */
	Common::String getGameId() const;

	bool hasFeature(EngineFeature f) const override {
		return
			(f == kSupportsLoadingDuringRuntime) ||
			(f == kSupportsSavingDuringRuntime) ||
			(f == kSupportsReturnToLauncher);
	};

	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;

	/**
	 * Returns true if there are any savegames present
	 */
	bool hasSaves() const;

	/**
	 * Uses a serializer to allow implementing savegame
	 * loading and saving using a single method
	 */
	Common::Error syncGame(Common::Serializer &s);

	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override {
		Common::Serializer s(nullptr, stream);
		return syncGame(s);
	}
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override {
		Common::Serializer s(stream, nullptr);
		return syncGame(s);
	}

	/**
	 * Makes sure the map of the level the party is on is loaded
	 * @returns		False if it can not be loaded
	 */
	bool loadWorld();

	/**
	 * Makes sure the map the party is on is loaded, whether it's Britannia, the
	 * underworld or a level of a town or other location
	 * @returns		False if it can not be loaded
	 */
	bool loadMap();

	/**
	 * Returns a tile of the map the party is on
	 */
	byte getMapTile(int x, int y) const;

	/**
	 * Returns a font object that GfxSurface instances can use
	 */
	Graphics::Font *createFont() const override;
};

extern Ultima5Engine *g_engine;
#define _G(X) (Ultima5::g_engine->_##X)

} // namespace Ultima5
} // namespace Ultima

#endif
