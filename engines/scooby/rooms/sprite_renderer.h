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

#ifndef SCOOBY_ROOMS_SPRITE_RENDERER_H
#define SCOOBY_ROOMS_SPRITE_RENDERER_H

#include "common/scummsys.h"

#include "common/array.h"

#include "scooby/assets/rom.h"
#include "scooby/graphics/sprite_instance.h"
#include "scooby/graphics/tile_scene.h"
#include "scooby/runtime/runtime_state.h"

// Owns actor tile publication and construction of the room's logical sprite table.

namespace Scooby {

class RoomSpriteRenderer {
public:
	// Binds staged actor graphics and sprite state to their logical scene destination.
	// rom: verified cartridge containing the scripted sprite's authored coordinates.
	// scene: logical tile and sprite destination replacing actor VRAM and sprite-table transfers.
	// state: six-slot actor graphics, publication flags, and animation delays.
	RoomSpriteRenderer(const ScoobyDooRom &rom, TileScene &scene,
					   RuntimeState &state)
		: _rom(rom), _scene(scene), _state(state) {
	}

	// Publishes one pending actor tile bank, rebuilds room sprites, and advances actor delays.
	void refreshRoomSprites();

private:
	static const int kActorCount = 6;
	static const int kScriptedSpriteCoordinateTableOffset = 0x323BE;
	static const int kScriptedSpriteYCoordinateByteOffset = 0x48;
	static const int kVisibleCoordinateBias = 0x80;

	// Preserves the recovered per-family cumulative-coordinate, tile, and shape table geometry shared by every
	// actor sprite layout family.
	struct ActorSpriteLayout {
		int partCount;
		int unflippedXOffset;
		int flippedXOffset;
		int yOffset;
		int tileOffset;
		int shapeOffset;

		ActorSpriteLayout(int newPartCount, int newUnflippedXOffset, int newFlippedXOffset, int newYOffset, int newTileOffset,
						  int newShapeOffset)
			: partCount(newPartCount), unflippedXOffset(newUnflippedXOffset), flippedXOffset(newFlippedXOffset),
			  yOffset(newYOffset), tileOffset(newTileOffset), shapeOffset(newShapeOffset) {
		}
	};

	// Executable actor-tile destinations at ROM 0x000FC860-0x000FC86B, converted from byte addresses to tiles.
	static const Common::Array<int> kActorTileDestinationIndices;

	static const ActorSpriteLayout kActorSpriteLayout70;

	static const ActorSpriteLayout kActorSpriteLayout40;

	static const ActorSpriteLayout kActorSpriteLayout30;

	// Shared Ghidra g_awSixPartSprite* arrays: X 0xFC89C-0xFC8B3, Y 0xFC8B4-0xFC8BF, tiles 0xFC944-0xFC94F, and
	// shapes 0xFC99C-0xFC9A7.
	static const ActorSpriteLayout kActorSpriteLayoutDefault;

	static const ActorSpriteLayout kActorSpriteLayout20x50;

	static const ActorSpriteLayout kActorSpriteLayout20;

	// Builds and atomically publishes every enabled room sprite in original priority order.
	void buildRoomSpriteTable();

	void appendCursorOrLowerInterfaceSprite(Common::Array<SpriteInstance> &sprites);
	void appendScriptedCoordinateSprite(Common::Array<SpriteInstance> &sprites);
	void appendInteractionStripSprites(Common::Array<SpriteInstance> &sprites);
	void appendDuelOverlaySprites(Common::Array<SpriteInstance> &sprites);
	static void appendFixedTerminalSprites(Common::Array<SpriteInstance> &sprites);
	static void addPackedSprite(Common::Array<SpriteInstance> &sprites, uint16 packedX,
								uint16 packedY, uint16 sizeAttributes,
								uint16 tileAttributes);

	// Appends one actor's published frame decomposition to the room sprite list.
	// sprites: ordered logical table receiving every visible frame part.
	// actor: selected six-slot actor index.
	void appendRoomActorSprites(Common::Array<SpriteInstance> &sprites, int actor);

	const ScoobyDooRom &_rom;
	TileScene &_scene;
	RuntimeState &_state;
};
} // namespace Scooby

#endif // SCOOBY_ROOMS_SPRITE_RENDERER_H
