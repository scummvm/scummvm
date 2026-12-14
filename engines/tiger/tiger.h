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


#ifndef TIGER_TIGER_H
#define TIGER_TIGER_H

#include "common/platform.h"
#include "common/random.h"

#include "engines/engine.h"

#include "tiger/detection.h"
#include "tiger/resource.h"

struct ADGameDescription;

namespace Tiger {

class GfxManager;
class ScenePlayer;

class TigerEngine : public Engine {
public:
	TigerEngine(OSystem *syst, const ADGameDescription *gameDesc);
	~TigerEngine() override;

	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;

	const char *getGameId() const;
	Common::Platform getPlatform() const;

	Common::RandomSource _rnd;

	GfxManager *_gfx;
	ScenePlayer *_scene;

	/** Same as show_screen with the usual request: palette 1, cel 1, gadget list 1 */
	void showScreen(const ScreenResource &screen);
	void setCursor(const Cursor &cursor);

	/** Processes pending events. Returns false when the engine should quit. */
	bool pollEvents();
	/** Escape or a double click skips the current scene (g_rtfAbort) */
	bool isSkipRequested() const { return _skipRequested; }
	void clearSkipRequest() { _skipRequested = false; }

	/** game_init: UI/LOGO.DAT with CD track 2, two pictures for 9 seconds each */
	void playLogo();
	/** game_playScene */
	void playScene(const Common::Path &filename);
	/** Waits ms milliseconds, processing events. Returns false on quit or skip. */
	bool waitMillis(uint32 ms);

private:
	const ADGameDescription *_gameDescription;

	ScreenResource _screen;
	bool _skipRequested;
	uint32 _lastClickTime;
	const GadgetList *_activeGadgets;
	Cursor *_cursor;
};

} // End of namespace Tiger

#endif // TIGER_TIGER_H
