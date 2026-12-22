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

#include "common/util.h"
#include "mm/mm2/data/resident.h"

namespace MM {
namespace MM2 {
namespace Data {

namespace {

struct ResidentBlock {
	template<uint N>
	constexpr ResidentBlock(uint16 field, const byte (&data)[N])
		: offset(field), bytes(data), size(N) {}

	uint16 offset;
	const byte *bytes;
	uint size;
};

struct ResidentSetup {
	template<uint N>
	constexpr ResidentSetup(const char *tableName, const ResidentBlock (&table)[N])
		: name(tableName), blocks(table), count(N) {}

	const char *name;
	const ResidentBlock *blocks;
	uint count;
};

static const byte kAnimationPlaybackStateData[] = {0, 64, 0, 32, 0, 255, 255, 253};

static constexpr ResidentBlock kAnimationBlocks[] = {
	{kAnimationPlaybackState, kAnimationPlaybackStateData}
};

static const byte kAttributeModifierThresholdsData[] = {
	4, 6, 9, 13, 15, 17, 19, 22, 26, 30, 45, 60, 75, 90, 105, 120,
	135, 150, 175, 200, 225, 250, 255
};

static constexpr ResidentBlock kAttributeThresholdsBlocks[] = {
	{kAttributeModifierThresholds, kAttributeModifierThresholdsData}
};

static const byte kArenaTownTiersData[] = {
	0, 2, 0, 0, 1, 0, 200, 0, 0, 0, 220, 5, 0, 0, 244, 1,
	0, 0, 208, 7, 0, 0, 136, 19, 0, 0, 184, 11, 0, 0, 88, 27,
	0, 0, 152, 58, 0, 0, 16, 39, 0, 0, 32, 78, 0, 0, 80, 195,
	0, 0, 48, 117, 0, 0, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6,
	6, 6, 1, 2, 4, 8, 16, 32, 32, 64, 1, 2, 4, 8
};

static constexpr ResidentBlock kArenaBlocks[] = {
	{kArenaTownTiers, kArenaTownTiersData}
};

static const byte kQuestItemBasesData[] = {
	1, 66, 92, 115, 127, 155, 25, 79, 98, 118, 135, 157, 54, 85, 105, 125,
	150, 159, 56, 24, 13, 6, 3, 8, 2, 1, 66, 29, 6, 7, 7, 15,
	2, 1, 37, 12, 7, 10, 2, 5, 1, 1, 48, 64, 48, 0, 31, 79,
	143, 0, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 7, 0, 0,
	160, 15, 0, 0, 136, 19, 0, 0, 88, 27, 0, 0, 16, 39, 0, 0,
	152, 58, 0, 0, 168, 97, 0, 0, 80, 195, 0, 0, 160, 134, 1, 0,
	144, 208, 3, 0, 0, 0, 0, 0
};

static constexpr ResidentBlock kCavesBlocks[] = {
	{kQuestItemBases, kQuestItemBasesData}
};

static const byte kCharacterClassificationData[] = {
	32, 32, 32, 32, 32, 32, 32, 32, 32, 40, 40, 40, 40, 40, 32, 32,
	32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32,
	72, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
	132, 132, 132, 132, 132, 132, 132, 132, 132, 132, 16, 16, 16, 16, 16, 16,
	16, 129, 129, 129, 129, 129, 129, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 16, 16, 16, 16, 16,
	16, 130, 130, 130, 130, 130, 130, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 16, 16, 16, 16, 32,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static constexpr ResidentBlock kCharacterClassesBlocks[] = {
	{kCharacterClassification, kCharacterClassificationData}
};

static const byte kFrameColorData[] = {4, 10, 2, 9, 1, 11, 8, 14, 15};

static constexpr ResidentBlock kColorsEgaBlocks[] = {
	{kFrameColor, kFrameColorData}
};

static const byte kDispositionTierBonusesData[] = {0, 1, 2, 5};
static const byte kLevelsPerAttackBonusData[] = {1, 1, 1, 3, 4, 2, 2, 1, 4, 4, 5, 7, 10, 5, 5, 4};
static const byte kMonsterFleeThresholdsData[] = {
	3, 9, 24, 255, 40, 45, 50, 55, 60, 65, 70, 75, 80, 90, 100, 120,
	150, 250, 100, 200, 20, 30, 40, 50, 60, 70, 80, 90, 95, 96, 97, 98,
	99, 110, 100, 100
};
static const byte kLootCategoryThresholdsData[] = {
	25, 40, 50, 55, 70, 75, 100, 0, 5, 60, 200, 0, 0, 24, 53, 65,
	65, 13, 19, 26, 91, 6, 13, 19, 114, 3, 10, 12, 126, 8, 23, 28,
	154, 2, 4, 5, 159, 22, 34, 48
};
static const byte kMonsterStatScalesData[] = {
	1, 0, 10, 0, 100, 0, 232, 3, 0, 10, 20, 35, 50, 75, 90, 100,
	'E', 'n', 'c', 'o', 'u', 'n', 't', 'e'
};

static constexpr ResidentBlock kCombatTablesBlocks[] = {
	{kDispositionTierBonuses, kDispositionTierBonusesData},
	{kLevelsPerAttackBonus, kLevelsPerAttackBonusData},
	{kMonsterFleeThresholds, kMonsterFleeThresholdsData},
	{kLootCategoryThresholds, kLootCategoryThresholdsData},
	{kMonsterStatScales, kMonsterStatScalesData}
};

static const byte kTileEventFacingMasksData[] = {16, 0, 32, 0, 64, 0, 128, 0};

static constexpr ResidentBlock kEventFacingMasksBlocks[] = {
	{kTileEventFacingMasks, kTileEventFacingMasksData}
};

static const byte kCurrentMapIdData[] = {255, 255, 255};
static const byte kLoadedMapIdData[] = {255};
static const byte kViewRefreshModeData[] = {1, 7, 2};
static const byte kLastViewportSpriteData[] = {255, 255};
static const byte kPlayFacingData[] = {78};
static const byte kEventCursorData[] = {255, 255, 255, 255, 1};
static const byte kTownSpecialtyFlagsData[] = {1, 0};
static const byte kTextCursorAdvanceEnabledData[] = {1, 0};
static const byte kRandomSeedData[] = {57, 23};
static const byte kDrawFullPlayFrameData[] = {1, 0};

static constexpr ResidentBlock kInitialStateBlocks[] = {
	{kCurrentMapId, kCurrentMapIdData},
	{kLoadedMapId, kLoadedMapIdData},
	{kViewRefreshMode, kViewRefreshModeData},
	{kLastViewportSprite, kLastViewportSpriteData},
	{kPlayFacing, kPlayFacingData},
	{kEventCursor, kEventCursorData},
	{kTownSpecialtyFlags, kTownSpecialtyFlagsData},
	{kTextCursorAdvanceEnabled, kTextCursorAdvanceEnabledData},
	{kRandomSeed, kRandomSeedData},
	{kDrawFullPlayFrame, kDrawFullPlayFrameData}
};

static const byte kAutomapTileImagesData[] = {
	0, 5, 6, 5, 3, 11, 13, 11, 4, 12, 14, 12, 3, 11, 13, 11,
	1, 15, 17, 15, 7, 19, 22, 19, 9, 21, 25, 21, 7, 19, 22, 19,
	2, 16, 18, 16, 8, 20, 24, 20, 10, 23, 26, 23, 8, 20, 24, 20,
	1, 15, 17, 15, 7, 19, 22, 19, 9, 21, 25, 21, 7, 19, 22, 19,
	0, 128, 0, 64, 0, 32, 0, 16, 0, 8, 0, 4, 0, 2, 0, 1,
	128, 0, 64, 0, 32, 0, 16, 0, 8, 0, 4, 0, 2, 0, 1, 0,
	27, 28, 27
};

static constexpr ResidentBlock kMapViewBlocks[] = {
	{kAutomapTileImages, kAutomapTileImagesData}
};

static const byte kMonsterFrameOverrideData[] = {
	1, 1, 2, 1, 3, 1, 255, 1, 5, 2, 5, 1, 5, 0, 5, 255,
	3, 5, 4, 5, 5, 5, 0, 5, 5, 5, 0, 5, 255, 1, 5, 2,
	5, 0, 5, 255, 6, 8, 7, 12, 29, 32, 33, 34, 35, 37, 38, 39,
	40, 41, 42, 43, 44, 56, 58, 60, 62, 63, 66, 67
};

static constexpr ResidentBlock kMonsterTablesBlocks[] = {
	{kMonsterFrameOverride, kMonsterFrameOverrideData}
};

static const byte kRightTerrainXData[] = {
	184, 0, 160, 0, 136, 0, 112, 0, 20, 0, 35, 0, 50, 0, 60, 0,
	0, 0, 1, 2, 40, 0, 40, 0, 64, 0, 88, 0, 21, 0, 21, 0,
	42, 0, 50, 0, 4, 0, 5, 0, 2, 0, 3, 0, 8, 0, 16, 0,
	32, 0, 88, 0, 36, 0, 46, 0, 50, 0, 58, 0, 6, 7, 2, 3,
	176, 0, 152, 0, 136, 0, 120, 0, 36, 0, 46, 0, 50, 0, 58, 0
};

static constexpr ResidentBlock kOutdoorDrawBlocks[] = {
	{kRightTerrainX, kRightTerrainXData}
};

static const byte kLoadedTerrainIdData[] = {255};
static const byte kOutdoorTerrainKindsData[] = {12, 9, 11, 10};

static constexpr ResidentBlock kOutdoorTerrainBlocks[] = {
	{kLoadedTerrainId, kLoadedTerrainIdData},
	{kOutdoorTerrainKinds, kOutdoorTerrainKindsData}
};

static const byte kPromptFramesData[] = {28, 29, 5, 31, 28, 29, 5, 31};

static constexpr ResidentBlock kPromptCursorBlocks[] = {
	{kPromptFrames, kPromptFramesData}
};

static const byte kTerrainSpriteClassesData[] = {
	0, 1, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0
};

static constexpr ResidentBlock kTerrainClassesBlocks[] = {
	{kTerrainSpriteClasses, kTerrainSpriteClassesData}
};

static const byte kTerrainImageIdsData[] = {
	70, 62, 63, 66, 67, 68, 65, 2, 19, 26, 51, 54, 53, 12, 60, 27,
	39, 4, 45, 37, 57, 47, 73, 33, 42, 43, 17, 14, 69, 34, 9, 26,
	24, 52, 53, 21, 25, 28, 44, 49, 11, 31, 55, 36, 1, 61, 18, 47,
	72, 16, 10, 23, 6, 51, 15, 8, 5, 49, 40, 11, 30, 39, 4, 46,
	20, 36, 1, 57, 13, 58, 18, 47, 74, 42, 2, 17, 14, 69, 19, 34,
	9, 26, 24, 52, 54, 8, 21, 25, 3, 29, 44, 50, 27, 39, 61, 48,
	71, 59, 33, 19, 35, 10, 24, 6, 75, 51, 15, 7, 60, 56, 29, 5,
	22, 50, 30, 41, 46, 37, 58, 32
};

static constexpr ResidentBlock kTerrainImagesBlocks[] = {
	{kTerrainImageIds, kTerrainImageIdsData}
};

static constexpr ResidentSetup kResidentSetups[] = {
	{"animation", kAnimationBlocks},
	{"attribute_thresholds", kAttributeThresholdsBlocks},
	{"arena", kArenaBlocks},
	{"caves", kCavesBlocks},
	{"character_classes", kCharacterClassesBlocks},
	{"colors_ega", kColorsEgaBlocks},
	{"combat_tables", kCombatTablesBlocks},
	{"event_facing_masks", kEventFacingMasksBlocks},
	{"initial_state", kInitialStateBlocks},
	{"map_view", kMapViewBlocks},
	{"monster_tables", kMonsterTablesBlocks},
	{"outdoor_draw", kOutdoorDrawBlocks},
	{"outdoor_terrain", kOutdoorTerrainBlocks},
	{"prompt_cursor", kPromptCursorBlocks},
	{"terrain_classes", kTerrainClassesBlocks},
	{"terrain_images", kTerrainImagesBlocks}
};

} // namespace

bool setupResidentData(const char *name, byte *resident, uint size) {
	for (const ResidentSetup &setup : kResidentSetups) {
		if (strcmp(setup.name, name))
			continue;

		bool complete = true;
		for (uint i = 0; i < setup.count; ++i) {
			const ResidentBlock &block = setup.blocks[i];
			const uint available = block.offset < size ? size - block.offset : 0;
			if (available < block.size)
				complete = false;
			if (available)
				memcpy(resident + block.offset, block.bytes, MIN(available, block.size));
		}
		return complete;
	}
	return false;
}

} // namespace Data
} // namespace MM2
} // namespace MM
