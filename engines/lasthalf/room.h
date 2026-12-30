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

#ifndef LASTHALF_ROOM_H
#define LASTHALF_ROOM_H

#include "common/scummsys.h"
#include "common/array.h"
#include "common/hashmap.h"
#include "common/rect.h"
#include "common/str.h"

#include "lasthalf/command.h"

namespace Lasthalf {

class GameState;
class Sound;

// Forward declaration for drawing functiond (so room.h does not depend on graphics.h)
class RoomGraphics {
public:
	virtual ~RoomGraphics() {}
	// Draw one exit marker box. The rect is both the visual box and the
	// go() click area (Room::go checks the same array element with
	// contains()), so the drawn outline matches the clickable pixels.
	virtual void drawExitMarker(const Common::Rect &r) = 0;
	// Draw one sprite file at absolute screen coordinates
	virtual void drawSprite(const char *file, int x, int y) = 0;
	// Draw one frame of a two-frame flicker animation
	void drawAnimation(const char *fileB, const char *fileA, int x, int y);
	void drawAnimation(const char *fileB, const char *fileA, int xB, int yB, int xA, int yA);
	// Draw a horizontally sliding sprite (room 60's matchbox)
	void drawSlide(const char *file, int y);

	// Engine game state, set by the implementing graphics manager at
	// construction; the animation helpers above read the frame counters.
	void setGameState(GameState *gs) { _gs = gs; }

protected:
	GameState *_gs = nullptr;
};


/**
 * Room — abstract base class for one room of the game.
 *
 * Each room of the original game has exactly one subclass (defined in
 * rooms.cpp) and one instance, registered there in a hash map keyed by
 * room ID. Static room information (id, name, description, pix file) is
 * filled at construction; each room has exactly one description text.
 * Room-specific command execution lives in the
 * examine()/go()/take()/open()/close()/hit()/speak()/operate() overrides;
 * game state is read and written through the static GameState class.
 */
class Room {
public:
	virtual ~Room() {}

	// ----- static room information -----
	int getID() const { return _id; }
	const char *getName() const { return _name; }
	const char *getDescription() const { return _description; }
	const char *getPixFile() const { return _pix; }
	int getGameID() const { return _gameID; }

	// ----- command execution -----
	// Executed for the current room after global evaluation finished.
	// Override these to implement room-specific behaviour.
	virtual bool examine(int x, int y, ExamineResult &r);
	virtual bool go(int x, int y, CommandResult &r);
	virtual bool take(int x, int y, CommandResult &r);
	virtual bool open(int x, int y, CommandResult &r);
	virtual bool close(int x, int y, CommandResult &r);
	virtual bool hit(int x, int y, CommandResult &r);
	virtual bool speak(int x, int y, const Common::String &sentence, CommandResult &r);
	virtual bool operate(int x, int y, CommandResult &r);

	// ----- death -----
	// returns true if any action in the room (or the room itself)
	// results in death. Defaults to false, override if required.
	virtual bool death();

	// The text shown with the "play again" question when death() returns
	// true. Default: nullptr, meaning the room description IS the death text).
	// Rooms whose death text is a separate message (49, 72) override this.
	virtual const char *deathText() const;

	// Draws this room's exit marker boxes via the given graphics interface.
	// Implemented once here: it iterates the room's glyph array (see
	// exitGlyphs()), so the drawn boxes are exactly the rects go() checks
	// with contains().
	void drawExitGlyphs(RoomGraphics &g) const;

	// Draws this room's state-dependent sprites (items lying around, open
	// doors, changed scenery) via the given graphics interface. The base
	// implementation draws nothing; rooms with sprites override it.
	virtual void drawSprites(RoomGraphics &g) const;

	// Engine context, set once by the engine when it builds its room
	// registry. All game-state and sound access goes through these.
	void setContext(GameState *gs, Sound *sound) { _gs = gs; _sound = sound; }

protected:
	Room(int gameID, int id, const char *name, const char *pix,
	     const char *description,
	     const Common::Array<Common::Rect> &exitGlyphs = Common::Array<Common::Rect>(),
	     const Common::Array<Common::Rect> &doorRects = Common::Array<Common::Rect>());

	// Engine context (see setContext)
	GameState *_gs = nullptr;
	Sound *_sound = nullptr;

	// This room's exit marker boxes
	const Common::Array<Common::Rect> _exitGlyphs;

	// Non-virtual accessor for the glyph array above.
	const Common::Array<Common::Rect> &exitGlyphs() const { return _exitGlyphs; }

	// This room's door hotspots; some doors have separate rects for open/closed state
	const Common::Array<Common::Rect> _doorRects;

private:
	const int _id;			   // room id
	const char *_name;         // room name (displayed above room graphics), nullptr if unnamed
	const char *_pix;          // room image file
	const char *_description;  // the room's one description, nullptr if none
	const int _gameID;         // 1 = Last Half of Darkness, 2 = for Future implementation of Part II
};

// Builds the room registry: one heap-allocated instance per room class,
// each given the engine context. The engine owns the returned map and
// the room instances
Common::HashMap<int, Room *> buildRoomRegistry(GameState *gs, Sound *sound);

} // End of namespace Lasthalf

#endif // LASTHALF_ROOM_H
