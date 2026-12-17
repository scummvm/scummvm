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

#ifndef TESORO_CORE_OBJECT_H
#define TESORO_CORE_OBJECT_H

#include "common/array.h"

#include "tesoro/core/animset.h"
#include "tesoro/core/camera.h"
#include "tesoro/core/objectlist.h"

namespace Tesoro {

class Display;
class Level;
class Room;

struct ObjectRect {
	int32 x1 = 0, y1 = 0, x2 = 0, y2 = 0;
};

/**
 * What an update, click, hover or verb handler tells its caller. Anything but kUpdateNone makes the pointer
 * stop looking at the other touched objects; the object list and Jim's walk stop only on the last two.
 */
enum UpdateResult {
	kUpdateNone = 0,		// not handled or nothing done; the search or the walk goes on
	kUpdateDone = 1,		// the step ran or the click was handled
	kUpdateEndPass = 2,		// the pass over the object list ends, the frame is still drawn
	kUpdateEndFrame = 3		// the pass ends and the second pass is skipped
};

/** The kind number of an object in the level file; it picks the class the factories build. */
enum ObjectKind {
	kKindPlain = 0,
	kKindCameraFrame = 1,
	kKindGroup = 2,
	kKindSprite = 3,
	kKindUnused4 = 4,
	kKindCharacter = 5,
	kKindExitDoor = 6,
	kKindWalkFloor = 7,
	kKindPath = 8,
	kKindInteractive = 9,
	kKindCursor = 10,
	kKindActionStrip = 11,
	kKindProp12 = 12,
	kKindInventoryItem = 13,
	kKindClickCatcher = 15,
	kKindWanderingSprite = 16,
	kKindProp17 = 17,
	kKindMapPlace = 19,
	kKindProp20 = 20,
	kKindBoardColumn = 21,
	kKindMenuButton = 22,
	kKindSlotLabel = 23,
	kKindNote = 24,
	kKindMenuItem = 25
};

/** Structure describing an object as it appears in the level file. */
struct ObjectRecord {
	int32 x = 0, y = 0;
	int16 sortOffset = 0;
	char name[13] = {};
	Common::Array<byte> banks;	// which of the level's animation banks the object uses
	uint32 kind = 0;			// which class the level factory builds
	Common::Array<byte> extra;	// data the kind reads when it is built

	/** Byte i of the kind's data. The bank indices follow the data in the file, so short data reads on into them. */
	byte dataByte(uint i) const {
		if (i < extra.size())
			return extra[i];
		i -= extra.size();
		return i < banks.size() ? banks[i] : 0;
	}

	/** The little-endian 16-bit value at byte i of the kind's data. */
	uint16 dataUint16LE(uint i) const { return (uint16)(dataByte(i) | (dataByte(i + 1) << 8)); }
};

/** Every thing in the level is an object, including a Level. */
class Object {
public:
	enum Flags {
		kProcessed = 0x1,
		kActive = 0x2,
		kVisible = 0x4,
		kCollidable = 0x8,
		kHasAnimation = 0x10,
		kInRoomList = 0x100,
		kPassDone = 0x200,
		kHitter = 0x400
	};

	virtual ~Object() {}

	/** Plain object: active and visible, drawn at sort order 5. */
	void initPlain();

	/**
	 * Object with animations, built from its level record.
	 * roomSortOffset: draw order offset added to the object's own.
	 * levelPlayers: the level's animation players; the record picks which ones the object copies.
	 * stateSize: bytes of saved state the object keeps (0 for none).
	 */
	void initAnimated(const ObjectRecord &record, int16 roomSortOffset, const Common::Array<AnimPlayer> &levelPlayers, uint16 stateSize);

	/**
	 * Makes an animated object touchable by the pointer: collidable, in the room list and a hitter, and visible only if its
	 * first picture has an image. Returns its animation player, or null if it has no animations.
	 */
	AnimPlayer *initClickable();

	virtual void setActive(bool active) { _flags = (_flags & ~kActive) | (active ? kActive : 0); }
	void setVisible(bool visible) { _flags = (_flags & ~kVisible) | (visible ? kVisible : 0); }

	virtual void updateAnimation(int32 now);

	/** true if this object is the one that hits other when the two overlap. */
	virtual bool isHitter(const Object *other) const { return false; }

	/** Called on the hitter after an overlap with other was found. */
	virtual int onTouched(Object *other, int extra) { return kUpdateNone; }

	/**
	 * When clicking a hotspot:
	 * 1. setVerbAndClick() is called with the verb.
	 * 2. wait until arrived() has completed (.e.g jim has walked to the hotspot).
	 * 3. verb() is called to determine the object's response.
	 */
	virtual int setVerbAndClick(int verb) { return kUpdateNone; }
	virtual int verb(int verb) { return kUpdateNone; }

	/* walk target and facing direction of the hotspot */
	virtual int32 approachX() const { return 0; }
	virtual int32 approachY() const { return 0; }
	virtual int facing() const { return 0; }

	virtual int exitArrival() { return kUpdateNone; }

	virtual int doubleClick(int verb) { return kUpdateNone; }
	virtual bool acceptsPointer() { return false; }
	virtual int showHoverText() { return kUpdateNone; }
	virtual int clearHoverText() { return kUpdateNone; }

	/** Per-frame step of the first pass over the object list. Returns kUpdateEndPass or kUpdateEndFrame to end the pass early. */
	virtual int update() { return kUpdateNone; }

	/** Per-frame step of the second pass. Same results as update(). */
	virtual int update2() { return kUpdateNone; }

	/** Saves or loads what a saved game keeps of the object, apart from its flags. */
	virtual void syncState(Common::Serializer &s);

	/** Ticks the animation and works out the hit rectangle and the area the object moved through. */
	virtual void updateBounds(int32 now);

	/** Called after updateBounds(), draws the object as seen by the camera. */
	virtual void draw(const Camera &camera, Display &display) {}

	uint32 flags() const { return _flags; }
	void setFlags(uint32 flags) { _flags = flags; }
	int32 x() const { return _x; }
	int32 y() const { return _y; }
	int32 previousX() const { return _previousX; }
	int32 previousY() const { return _previousY; }
	int16 sortValue() const { return _sortValue; }
	void setSortValue(int16 sort) { _sortValue = sort; }
	uint64 nameKey() const { return _nameKey; }
	/** Class number from the level file (the factory's switch value, low byte). */
	byte kindId() const { return _kind; }
	void setKindId(byte kind) { _kind = kind; }
	/** Bytes the kind keeps in its saved state; empty when the object has none. */
	Common::Array<byte> &stateBlob() { return _stateBlob; }

	const ObjectRect &hitRect() const { return _hitRect; }
	const ObjectRect &movedArea() const { return _movedArea; }

	/** The animation player the object is shown by, or null if it has none. */
	virtual AnimPlayer *currentPlayer() { return _anim.bankCount() ? &_anim.current() : nullptr; }

	AnimSet &animation() { return _anim; }
	const AnimSet &animation() const { return _anim; }

	/** Binds the object to a level and runs onAttach(). */
	void attachToLevel(Level *level);

	Level *level() const { return _level; }
	Room *room() const { return _room; }
	void setRoom(Room *room) { _room = room; }

	void setPosition(int32 x, int32 y) { _x = x; _y = y; }
	void shiftX(int32 dx) { _x += dx; }
	void shiftY(int32 dy) { _y += dy; }

	/**
	 * Moves the object to (x, y): the position it is heading to always changes, the current one only with setCurrent.
	 * A collidable object is entered in its level's list of moved objects.
	 */
	void moveTo(int32 x, int32 y, bool setCurrent);

protected:
	/**
	 * With skipPastRight an image whose left edge would be further right than the screen
	 * is not sent at all.
	 */
	void drawAnimation(const Camera &camera, Display &display, bool skipPastRight);

	/** Called once the object is attached to a level */
	virtual void onAttach() {}

	Level *_level = nullptr;
	Room *_room = nullptr;
	uint32 _flags = 0;
	int32 _x = 0, _y = 0;
	int32 _previousX = 0, _previousY = 0;
	int16 _sortValue = 0;
	uint64 _nameKey = 0;
	byte _kind = 0;
	uint16 _stateSize = 0;
	bool _hasStateBlob = false;
	Common::Array<byte> _stateBlob;
	ObjectRect _hitRect;
	ObjectRect _movedArea;
	AnimSet _anim;
};

} // End of namespace Tesoro

#endif
