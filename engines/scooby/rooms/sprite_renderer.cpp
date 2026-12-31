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

#include "scooby/rooms/sprite_renderer.h"

#include "common/scummsys.h"

#include "common/array.h"

#include "scooby/common/span_utils.h"

namespace Scooby {

const Common::Array<int> RoomSpriteRenderer::kActorTileDestinationIndices =
	{0x780, 0x7BC, 0x4D8, 0x518, 0x49C, 0x460};

const RoomSpriteRenderer::ActorSpriteLayout RoomSpriteRenderer::kActorSpriteLayout70(
	8, 0xFC86C, 0xFC87C, 0xFC88C,
	0xFC968, 0xFC9C0);

const RoomSpriteRenderer::ActorSpriteLayout RoomSpriteRenderer::kActorSpriteLayout40(
	4, 0xFC92C, 0xFC934, 0xFC93C,
	0xFC984, 0xFC9DC);

const RoomSpriteRenderer::ActorSpriteLayout RoomSpriteRenderer::kActorSpriteLayout30(
	6, 0xFC8C0, 0xFC8CC, 0xFC8D8,
	0xFC950, 0xFC9A8);

const RoomSpriteRenderer::ActorSpriteLayout RoomSpriteRenderer::kActorSpriteLayoutDefault(6, 0xFC89C, 0xFC8A8,
																						  0xFC8B4, 0xFC944, 0xFC99C);

const RoomSpriteRenderer::ActorSpriteLayout RoomSpriteRenderer::kActorSpriteLayout20x50(
	6, 0xFC8E4, 0xFC8F0, 0xFC8FC,
	0xFC95C, 0xFC9B4);

const RoomSpriteRenderer::ActorSpriteLayout RoomSpriteRenderer::kActorSpriteLayout20(
	6, 0xFC908, 0xFC914, 0xFC920,
	0xFC978, 0xFC9D0);

void RoomSpriteRenderer::refreshRoomSprites() {
	uint8 pendingFlags = _state.actorTileUploadPendingFlags;
	uint8 readyFlags = _state.actorGraphicsReadyFlags;
	for (int actor = 0; actor < kActorCount; actor++) {
		uint8 actorMask = static_cast<uint8>(1 << actor);

		if (flagIsClear(_state.activeActorFlags, actorMask)) {
			continue;
		}

		// Transition-mode clear, selected-actor equality, stale-D0 zero, and both VDP range outcomes are all
		// retained in the contract above. They select only the replaced hardware timing gate; native D0 is an
		// incidental prior-call clobber and is not promoted into managed state.

		if (flagIsClear(pendingFlags, actorMask)) {
			continue;
		}

		size_t transferByteCount = static_cast<size_t>(
			_state.actorTileTransferWordCounts[static_cast<size_t>(actor)] * sizeof(uint16));
		Common::Array<uint8> &actorTileData = _state.actorTileData[static_cast<size_t>(actor)];
		_scene.loadTilesAt(makeSpan(actorTileData).subspan(0, transferByteCount),
						   kActorTileDestinationIndices[static_cast<size_t>(actor)]);
		clearFlag(pendingFlags, actorMask);
		clearFlag(_state.actorFramePublicationLatchFlags, actorMask);
		setFlag(readyFlags, actorMask);
		break;
	}

	_state.actorTileUploadPendingFlags = pendingFlags;
	_state.actorGraphicsReadyFlags = readyFlags;

	buildRoomSpriteTable();

	for (int actor = 0; actor < kActorCount; actor++) {
		if (_state.actorAnimationDelays[static_cast<size_t>(actor)] > 0) {
			_state.actorAnimationDelays[static_cast<size_t>(actor)]--;
		}
	}
}

void RoomSpriteRenderer::buildRoomSpriteTable() {
	uint8 previousActorSpritePresenceFlags = _state.actorSpritePresenceFlags;
	_state.actorSpritePresenceFlags = 0;
	Common::Array<SpriteInstance> sprites;

	appendCursorOrLowerInterfaceSprite(sprites);

	appendScriptedCoordinateSprite(sprites);

	appendInteractionStripSprites(sprites);

	appendDuelOverlaySprites(sprites);

	appendFixedTerminalSprites(sprites);

	uint8 actorSpriteBuildCandidateFlags =
		static_cast<uint8>(_state.activeActorFlags & ~_state.actorVisibilityBlockFlags);
	while (actorSpriteBuildCandidateFlags != 0) {
		int selectedActor = kActorCount - 1;
		int16 greatestY = static_cast<int16>(-0x7FFF);
		for (int actor = kActorCount - 1; actor >= 0; actor--) {
			uint8 actorMask = static_cast<uint8>(1 << actor);
			if (flagIsClear(actorSpriteBuildCandidateFlags, actorMask)) {
				continue;
			}

			if (flagIsSet(_state.transitionFlags, kTransitionHighestActorFirstMask)) {
				selectedActor = actor;
				break;
			}

			int16 actorY =
				static_cast<int16>(_state.actorYFixedCoordinates[static_cast<size_t>(actor)] >> 16);
			if (greatestY >= actorY) {
				continue;
			}

			selectedActor = actor;
			greatestY = actorY;
		}

		uint8 selectedActorMask = static_cast<uint8>(1 << selectedActor);
		clearFlag(actorSpriteBuildCandidateFlags, selectedActorMask);
		if (flagIsClear(previousActorSpritePresenceFlags, selectedActorMask)) {
			if (flagIsClear(_state.actorGraphicsReadyFlags, selectedActorMask)) {
				continue;
			}
		}

		setFlag(_state.actorSpritePresenceFlags, selectedActorMask);
		appendRoomActorSprites(sprites, selectedActor);
	}

	_scene.replaceSprites(makeSpan(sprites));
}

void RoomSpriteRenderer::appendCursorOrLowerInterfaceSprite(Common::Array<SpriteInstance> &sprites) {
	if (flagIsClear(_state.displayFlags, kDisplayInteractionCursorMask)) {
		return;
	}

	if (_state.cursorY < 0x00A8) {
		_state.cursorHorizontalStep = 2;
		_state.cursorVerticalStep = 2;
		// Managed-only mouse support: the host cursor already shows this crosshair at the pointer.
		if (_state.mouseCursorActive) {
			return;
		}

		addPackedSprite(sprites, static_cast<uint16>(_state.cursorX + kVisibleCoordinateBias),
						static_cast<uint16>(_state.cursorY + kVisibleCoordinateBias), 0x0500,
						_state.cursorSpriteTileAttributes);
		return;
	}

	if (_state.roomInterfaceTransitionCountdown >= 0) {
		return;
	}

	int16 packedY = 0x0128;
	if (_state.cursorY >= 0x00C0) {
		packedY = 0x0140;
	} else if (flagIsClear(_state.displayFlags, kDisplayInventoryShownMask)) {
		packedY += 8;
	}

	int16 remainingX = _state.cursorX;
	int16 snappedX = 0;
	while (true) {
		remainingX -= 0x28;
		if (remainingX < 0) {
			break;
		}

		snappedX += 0x28;
	}

	uint16 sizeAttributes;
	uint16 tileAttributes;
	if (flagIsClear(_state.displayFlags, kDisplayInventoryShownMask)) {
		snappedX += 8;
		if (snappedX > 0x00A8) {
			snappedX = 0x00A8;
		}

		sizeAttributes = 0x0D00;
		tileAttributes = _state.shortInterfaceSpriteTileIndex;
	} else {
		if (snappedX > 0x00C8) {
			snappedX = 0x00C8;
		}

		if (snappedX == 0) {
			snappedX = 0x28;
		}

		sizeAttributes = 0x0E00;
		tileAttributes = _state.tallInterfaceSpriteTileIndex;
	}

	if (_state.cursorHorizontalStep != 2) {
		_state.cursorX = static_cast<int16>(snappedX + 0x14);
	}

	addPackedSprite(sprites, static_cast<uint16>(snappedX + 0x88), static_cast<uint16>(packedY),
					sizeAttributes, tileAttributes);
}

void RoomSpriteRenderer::appendScriptedCoordinateSprite(Common::Array<SpriteInstance> &sprites) {
	if (flagIsClear(_state.roomBehaviorFlags, kRoomBehaviorObjectSpriteVisibleMask)) {
		return;
	}

	int32 coordinateOffset = _state.scriptedCoordinateSprite._coordinateOffset;
	uint16 packedX = static_cast<uint16>(
		_rom.readUInt16(kScriptedSpriteCoordinateTableOffset + coordinateOffset) + 0x90);
	uint16 packedY = static_cast<uint16>(
		_rom.readUInt16(kScriptedSpriteCoordinateTableOffset + kScriptedSpriteYCoordinateByteOffset +
						coordinateOffset) +
		0x90);
	coordinateOffset += static_cast<int32>(sizeof(uint16));
	_state.scriptedCoordinateSprite._coordinateOffset = coordinateOffset;
	if (flagIsSet(_state.roomBehaviorFlags, kRoomBehaviorObjectSpriteStopAtEndMask) && coordinateOffset == kScriptedSpriteYCoordinateByteOffset) {
		_state.scriptedCoordinateSprite._coordinateOffset -= static_cast<int32>(sizeof(uint16));
	}

	_state.scriptedCoordinateSprite._frameDelay--;
	if (_state.scriptedCoordinateSprite._frameDelay < 0) {
		_state.scriptedCoordinateSprite._frameDelay = 7;
		_state.roomBehaviorFlags ^= kRoomBehaviorObjectSpriteSecondFrameMask;
	}

	int frameTileOffset = flagIsClear(_state.roomBehaviorFlags, kRoomBehaviorObjectSpriteSecondFrameMask) ? 0 : 4;
	addPackedSprite(sprites, packedX, packedY, 0x0500,
					static_cast<uint16>(_state.scriptedCoordinateSprite._tileAttributes +
										frameTileOffset));
}

void RoomSpriteRenderer::appendInteractionStripSprites(Common::Array<SpriteInstance> &sprites) {
	if (flagIsClear(_state.interactionFlags, kInteractionMenuActiveMask)) {
		return;
	}

	if (_state.interactionStripColumn < 0) {
		return;
	}

	uint16 packedX = static_cast<uint16>((_state.interactionStripColumn << 3) + 0x80);
	uint16 packedY = static_cast<uint16>((_state.interactionStripRow << 3) + 0x128);
	uint16 sizeAttributes = static_cast<uint16>(0x0C00 | _state.interactionStripHeightAttributes);
	for (int sprite = 0; sprite < 8; sprite++) {
		addPackedSprite(sprites, packedX, packedY, sizeAttributes, _state.tallInterfaceSpriteTileIndex);
		packedX += 0x20;
	}
}

void RoomSpriteRenderer::appendDuelOverlaySprites(Common::Array<SpriteInstance> &sprites) {
	if (flagIsClear(_state.duelStateFlags, kDuelActiveMask)) {
		return;
	}

	addPackedSprite(sprites, 0x00B0, 0x0130, 0x0C00, 0x0518);
	addPackedSprite(sprites, 0x00D0, 0x0130, 0x0C00, 0x051C);
	addPackedSprite(sprites, 0x0110, 0x0130, 0x0C00, 0x0520);
	addPackedSprite(sprites, 0x0130, 0x0130, 0x0C00, 0x0524);
}

void RoomSpriteRenderer::appendFixedTerminalSprites(Common::Array<SpriteInstance> &sprites) {
	addPackedSprite(sprites, 1, 0x0128, 0x0300, 0);
	addPackedSprite(sprites, 0, 0x0128, 0x0300, 0);
	addPackedSprite(sprites, 1, 0x0148, 0x0300, 0);
	addPackedSprite(sprites, 0, 0x0148, 0x0300, 0);
}

void RoomSpriteRenderer::addPackedSprite(Common::Array<SpriteInstance> &sprites, uint16 packedX,
										 uint16 packedY, uint16 sizeAttributes,
										 uint16 tileAttributes) {
	sprites.push_back(SpriteInstance(
		static_cast<int32>((packedX & 0x01FF) - kVisibleCoordinateBias),
		static_cast<int32>((packedY & 0x03FF) - kVisibleCoordinateBias),
		static_cast<int32>((sizeAttributes >> 10 & 3) + 1),
		static_cast<int32>((sizeAttributes >> 8 & 3) + 1),
		static_cast<int32>(tileAttributes & 0x07FF), static_cast<uint8>(tileAttributes >> 13 & 3),
		(tileAttributes & 0x0800) != 0, (tileAttributes & 0x1000) != 0, (tileAttributes & 0x8000) != 0));
}

void RoomSpriteRenderer::appendRoomActorSprites(Common::Array<SpriteInstance> &sprites, int actor) {
	uint8 actorMask = static_cast<uint8>(1 << actor);
	int baseTileIndex = kActorTileDestinationIndices[static_cast<size_t>(actor)];

	if (flagIsClear(_state.actorFramePublicationLatchFlags, actorMask)) {
		if (flagIsClear(_state.actorCompactConversionPendingFlags, actorMask)) {
			if (flagIsClear(_state.actorTileUploadPendingFlags, actorMask)) {
				setFlag(_state.actorFramePublicationLatchFlags, actorMask);
				_state.actorCurrentFrameDataOffsets[static_cast<size_t>(actor)] =
					_state.actorPendingFrameDataOffsets[static_cast<size_t>(actor)];
				_state.actorPreviousHorizontalScales[static_cast<size_t>(actor)] =
					_state.actorHorizontalScaleFactors[static_cast<size_t>(actor)];
				_state.actorPreviousVerticalScales[static_cast<size_t>(actor)] =
					_state.actorVerticalScaleFactors[static_cast<size_t>(actor)];
				_state.actorPublishedFrameAnchorX[static_cast<size_t>(actor)] =
					_state.actorFrameAnchorX[static_cast<size_t>(actor)];
				_state.actorPublishedFrameAnchorY[static_cast<size_t>(actor)] =
					_state.actorFrameAnchorY[static_cast<size_t>(actor)];
			}
		}
	}

	if (!_state.actorCurrentFrameDataOffsets[static_cast<size_t>(actor)].hasValue()) {
		return;
	}
	int32 frameDataOffset = _state.actorCurrentFrameDataOffsets[static_cast<size_t>(actor)].value();

	int16 relativeX = static_cast<int16>(
		static_cast<int16>(_state.actorXFixedCoordinates[static_cast<size_t>(actor)] >> 16) -
		_state.cameraX);
	int16 relativeY = static_cast<int16>(
		static_cast<int16>(_state.actorYFixedCoordinates[static_cast<size_t>(actor)] >> 16) -
		_state.cameraY);
	if (relativeX < -0x50) {
		return;
	}

	if (relativeY < -0x50) {
		return;
	}

	if (relativeX > 0x150) {
		return;
	}

	if (relativeY > 0xE8) {
		return;
	}

	int16 packedX = static_cast<int16>(relativeX + 0x80);
	int16 packedY = static_cast<int16>(relativeY + 0x90);
	if (flagIsSet(_state.actorCompactFrameFlags, actorMask)) {
		packedX -= _state.actorPublishedFrameAnchorX[static_cast<size_t>(actor)];
		packedY -= _state.actorPublishedFrameAnchorY[static_cast<size_t>(actor)];
	} else {
		packedX -= _rom.readInt16(frameDataOffset);
		packedY -= _rom.readInt16(frameDataOffset + static_cast<int>(sizeof(int16)));
	}

	uint8 frameWidth = _rom.readByte(frameDataOffset + 4);
	uint8 frameHeight = _rom.readByte(frameDataOffset + 5);
	const ActorSpriteLayout *layout;
	switch (frameWidth) {
	case 0x70:
		layout = &kActorSpriteLayout70;
		break;
	case 0x40:
		layout = &kActorSpriteLayout40;
		break;
	case 0x30:
		layout = &kActorSpriteLayout30;
		break;
	case 0x20:
		if (frameHeight == 0x50) {
			layout = &kActorSpriteLayout20x50;
		} else {
			packedY -= 0x4C;
			layout = &kActorSpriteLayout20;
		}

		break;
	default:
		layout = &kActorSpriteLayoutDefault;
		break;
	}

	uint16 frameAttributes = _rom.readUInt16(frameDataOffset + 10);
	int xOffsetTableOffset;
	if ((frameAttributes & 0x0800) == 0) {
		xOffsetTableOffset = layout->unflippedXOffset;
	} else {
		xOffsetTableOffset = layout->flippedXOffset;
	}

	for (int part = 0; part < layout->partCount; part++) {
		int tableByteOffset = part * static_cast<int>(sizeof(uint16));
		packedX += _rom.readInt16(xOffsetTableOffset + tableByteOffset);
		packedY += _rom.readInt16(layout->yOffset + tableByteOffset);
		uint16 tileAttributes =
			static_cast<uint16>(baseTileIndex + _rom.readUInt16(layout->tileOffset + tableByteOffset));
		tileAttributes |= frameAttributes;
		if (flagIsSet(_state.actorHighPriorityFlags, actorMask)) {
			tileAttributes |= 0x8000;
		}

		addPackedSprite(sprites, static_cast<uint16>(packedX), static_cast<uint16>(packedY),
						_rom.readUInt16(layout->shapeOffset + tableByteOffset), tileAttributes);
	}
}
} // namespace Scooby
