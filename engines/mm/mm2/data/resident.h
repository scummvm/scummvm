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

#ifndef MM_MM2_DATA_RESIDENT_H
#define MM_MM2_DATA_RESIDENT_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Data {

/**
 * Byte offsets in the 64 KiB resident block shared by exploration, scripts and combat.
 * Multi-byte values are little-endian. These offsets are not addresses in a ScummVM object.
 */
enum ResidentField {
	kFrameColor = 0x33e,                   ///< Play frame color index.
	kAlternateTextColor = 0x341,           ///< Alternate foreground for text.
	kBackgroundColor = 0x342,              ///< Fill color behind text.
	kMenuTextColor = 0x345,                ///< Foreground for menu choices.
	kNormalTextColor = 0x346,              ///< Default text foreground.
	kOutdoorTerrainHandle = 0x37a,         ///< Nonzero while the outdoor terrain resource is available.
	kMonsterResourceOffset = 0x386,        ///< Offset half of the DOS monster resource pointer.
	kMonsterResourceSegment = 0x388,       ///< Segment half of the DOS monster resource pointer.
	kCurrentMapId = 0x392,                 ///< Map selected for play, which may not be loaded yet.
	kPlayX = 0x393,                        ///< Party column on the map.
	kPlayY = 0x394,                        ///< Party row on the map.
	kPlayExitState = 0x395,                ///< Requested exit from the play loop.
	kCastingSpell = 0x396,                 ///< Spell casting in progress.
	kRefreshCharacterSheet = 0x397,        ///< Request to refresh the character display.
	kMapResourcesReleased = 0x398,         ///< Map resources have been released.
	kLoadedMapId = 0x399,                  ///< Map whose data is currently in memory.
	kStatusMessageVisible = 0x39a,         ///< A status message occupies the panel.
	kViewRefreshMode = 0x39b,              ///< Requested viewport update mode.
	kMapType = 0x39c,                      ///< Map category used by play logic.
	kOutdoors = 0x39d,                     ///< Use outdoor terrain instead of interior walls.
	kPlayViewDark = 0x39e,                 ///< Suppress the normal view in darkness.
	kLastViewportSprite = 0x3a0,           ///< Last sprite selected for the viewport.
	kCalendarDays = 0x3a2,                 ///< Day counter for each century (ten words).
	kCalendarYears = 0x3b6,                ///< Year counter for each century (ten words).
	kCalendarIndex = 0x3ca,                ///< Active slot in both calendar arrays.
	kSubdayTicks = 0x3cc,                  ///< Elapsed fraction of a day in units of 1/256.
	kPanelMode = 0x3ce,                    ///< Selected play panel layout.
	kPlayFacing = 0x3cf,                   ///< Direction the party is facing.
	kSoundEnabled = 0x3d0,                 ///< Enable game sounds.
	kWalkBeepEnabled = 0x3d1,              ///< Play the movement beep.
	kDisposition = 0x3d2,                  ///< Party disposition used in encounter generation.
	kCombatDelay = 0x3d3,                  ///< Delay setting for battle messages.
	kReturnMapId = 0x3d4,                  ///< Map saved for the return trip.
	kLightRemaining = 0x3d5,               ///< Remaining party light.
	kProtectionFromMagic = 0x3d6,          ///< Party protection against magic.
	kProtectionFromElements = 0x3d7,       ///< Party protection against elemental damage.
	kLevitation = 0x3d8,                   ///< Party can levitate.
	kWalkOnWater = 0x3d9,                  ///< Party can cross water.
	kGuardDog = 0x3da,                     ///< Guard dog protection while resting.
	kPartyAttackCurse = 0x3db,             ///< Curse affecting party attacks.
	kWaterTransmutation = 0x3dc,           ///< Water transmutation effect.
	kAirTransmutation = 0x3dd,             ///< Air transmutation effect.
	kFireTransmutation = 0x3de,            ///< Fire transmutation effect.
	kEarthTransmutation = 0x3df,           ///< Earth transmutation effect.
	kEagleEye = 0x3e0,                     ///< Eagle Eye effect on the party.
	kWizardEye = 0x3e1,                    ///< Wizard Eye effect on the party.
	kTempleDonations = 0x3e2,              ///< Donations made at temples.
	kBlessCounter = 0x3e3,                 ///< Remaining Bless effect.
	kInvisibilityCounter = 0x3e4,          ///< Remaining Invisibility effect.
	kShieldCounter = 0x3e5,                ///< Remaining Shield effect.
	kPowerShieldCounter = 0x3e6,           ///< Remaining Power Shield effect.
	kHolyBonusCounter = 0x3e7,             ///< Remaining Holy Bonus effect.
	kBeaconMapId = 0x3e8,                  ///< Map marked by the party's beacon.
	kBeaconPosition = 0x3e9,               ///< Packed cell marked on the beacon map.
	kYearBoundaryReset = 0x3ea,            ///< Script state cleared at the change of year.
	kScriptWorldVariables = 0x3ec,         ///< Ten persistent event variables.
	kCalendarPeriodFlags = 0x3f4,          ///< Two event bytes cleared on days 60, 120 and 180.
	kHirelingAvailability = 0x3f6,         ///< Availability by hireling slot.
	kPartyDeathCount = 0x40e,              ///< Number of party deaths.
	kBattlesWon = 0x410,                   ///< Victories credited to the party.
	kBattleRetreatCount = 0x412,           ///< Retreats recorded for the party.
	kShelter = 0x414,                      ///< Shelter protection consumed on resting.
	kEncounterMode = 0x415,                ///< Encounter setting saved with the party.
	kPartyRosterIndices = 0x416,           ///< Eight roster slot words in party order; 0xffff marks an empty slot.
	kPartyCount = 0x426,                   ///< Number of active party members (16 bits).
	kSpellActed = 0x428,                   ///< The spell has taken effect for cost processing.
	kEventCursor = 0x42a,                  ///< Current position in the event stream.
	kEventBlockEnd = 0x42c,                ///< End of the active block of event commands.
	kCheckTileEvent = 0x42e,               ///< Request to test the party's tile for an event.
	kActionResult = 0x42f,                 ///< Result passed back to the event interpreter.
	kDirtyRegions = 0x430,                 ///< Bit mask of play regions awaiting redraw.
	kRosterDiskReady = 0x432,              ///< Roster storage ready flag checked by turn processing.
	kPendingTreasure = 0x434,              ///< Search reward; 0xff uses the prepared loot instead of an item ID.
	kTownSpecialtyFlags = 0x4a4,           ///< Specialty flags indexed by town.
	kEncounterMonsterCount = 0x508,        ///< Number of monsters in the encounter.
	kEncounterSucceeded = 0x509,           ///< Victory flag tested by event branches.
	kPromptFrames = 0x50a,                 ///< Character codes for the animated input cursor.
	kPromptFrameIndex = 0x512,             ///< Current position in the cursor sequence.
	kEncounterBudget = 0xfba,              ///< Encounter generation budget (32 bits).
	kBattleExperience = 0xfbe,             ///< Experience accumulated in battle (32 bits).
	kHighestHalfLevel = 0xfc2,             ///< Highest half-level used to select monsters.
	kEncounterLimitReached = 0xfc3,        ///< Stop adding random monster groups.
	kDispositionTierBonuses = 0xfc4,       ///< Monster tier adjustments indexed by party disposition.
	kLevelsPerAttackBonus = 0x1012,        ///< Class divisors for level-based attack bonuses.
	kLevelsPerExtraSwing = 0x101a,         ///< Class divisors for additional weapon swings.
	kMonsterFleeThresholds = 0x1036,       ///< Flee roll cutoffs by monster tier.
	kMonsterHitChances = 0x103a,           ///< Chance table for monster attacks.
	kMonsterTouchChances = 0x104a,         ///< Chance table for monster touch effects.
	kLootCategoryThresholds = 0x10ea,      ///< Roll cutoffs for loot categories.
	kLootItemCharges = 0x10f2,             ///< Charge table for generated items.
	kLootCategoryRanges = 0x10f6,          ///< Item ID ranges by loot category.
	kRightTerrainX = 0x1596,               ///< Horizontal placement of terrain on the right by distance.
	kTerrainBaselineOffsets = 0x159e,      ///< Vertical terrain offsets relative to the baseline.
	kForwardObjectFrames = 0x15a6,         ///< Object frame numbers straight ahead.
	kForwardObjectX = 0x15aa,              ///< Horizontal positions for objects ahead.
	kForwardObjectY = 0x15b2,              ///< Vertical positions for objects ahead.
	kLeftObjectFrames = 0x15ba,            ///< Object frame numbers on the left.
	kLeftObjectX = 0x15c2,                 ///< Horizontal positions for objects on the left.
	kLeftObjectY = 0x15ca,                 ///< Vertical positions for objects on the left.
	kRightObjectFrames = 0x15d2,           ///< Object frame numbers on the right.
	kRightObjectX = 0x15d6,                ///< Horizontal positions for objects on the right.
	kRightObjectY = 0x15de,                ///< Vertical positions for objects on the right.
	kTerrainImageIds = 0x164c,             ///< Image lookup for terrain rendering.
	kTileEventFacingMasks = 0x16d2,        ///< Allowed facing bits for directional tile events.
	kLoadedTerrainId = 0x16da,             ///< Terrain set currently in memory.
	kOutdoorTerrainKinds = 0x16dc,         ///< Terrain lookup for outdoor tiles.
	kAutomapTileImages = 0x1720,           ///< Automap image IDs for tile types.
	kVisitedColumnMasks = 0x1760,          ///< Bit masks for columns in the exploration bitmap.
	kAutomapFeatureImages = 0x1780,        ///< Automap image IDs for map features.
	kQuestItemBases = 0x3e0c,              ///< Starting item IDs used for quest selection.
	kArenaTownTiers = 0x4102,              ///< Arena difficulty tiers by town.
	kCharacterClassification = 0x482b,     ///< Character classification bits indexed by input code.
	kTextCursorAdvanceEnabled = 0x4964,    ///< Allow text output to advance the cursor.
	kRandomSeed = 0x4a14,                  ///< State of the game random number generator.
	kMonsterFrameOverride = 0x4b92,        ///< Replacement frame sequence for special monster pictures.
	kSpecialMonsterPictures = 0x4bb6,      ///< Picture IDs requiring special animation.
	kAttributeModifierThresholds = 0x4d84, ///< Attribute breakpoints used to derive bonuses.
	kMonsterStatScales = 0x4db8,           ///< Scale factors for decoding monster statistics.
	kMonsterChanceValues = 0x4dc0,         ///< Chance lookup used when decoding monster records.
	kDrawFullPlayFrame = 0x4e04,           ///< Request a complete frame redraw.
	kAnimationPlaybackState = 0x50f8,      ///< Current animation playback mode.
	kAnimationDrawX = 0x50f9,              ///< Horizontal origin for the animation.
	kAnimationDrawY = 0x50fb,              ///< Vertical origin for the animation.
	kAnimationFrameCommand = 0x50ff,       ///< Command controlling the animation frame.
	kTerrainSpriteClasses = 0x52b2,        ///< Terrain sprite classification table.
	kDecodedStringCursor = 0x52f2,         ///< Position in the decoded text buffer.
	kPartyMemberEscaped = 0x547e,          ///< At least one party member escaped the fight.
	kMonsterActed = 0x5480,                ///< Turn completion flags by monster slot.
	kFastestMemberSpeed = 0x548a,          ///< Speed of the fastest party member.
	kMissileAttackAvailable = 0x548b,      ///< Allow a missile attack this turn.
	kPartyActed = 0x548c,                  ///< Turn completion flags by party slot.
	kLootItemTier = 0x5494,                ///< Tier used to generate item rewards.
	kMeleeAttackAvailable = 0x5495,        ///< Allow a melee attack this turn.
	kWeaponHitKind = 0x5496,               ///< Type of weapon hit being resolved.
	kLootMonsterTier = 0x5497,             ///< Monster tier used for loot rolls.
	kMonstersMultiplied = 0x5498,          ///< Monsters have multiplied during this encounter.
	kAttackHits = 0x549a,                  ///< Successful hits in the current attack.
	kWeaponSwingCount = 0x549b,            ///< Swings granted by class and level.
	kAttackSwings = 0x549c,                ///< Swing count for the current attack.
	kMembersInMelee = 0x549d,              ///< Party members within melee reach.
	kEncounterThievery = 0x549e,           ///< Thievery value tested by encounter rolls.
	kWeaponDieSides = 0x549f,              ///< Sides on the attacking weapon's damage die.
	kSpellcastingAvailable = 0x54a0,       ///< Allow the current actor to cast a spell.
	kWeaponDamageBonus = 0x54a1,           ///< Extra damage applied to a weapon hit.
	kLevelAttackBonus = 0x54a2,            ///< Attack bonus derived from class and level.
	kWeaponBonus = 0x54a3,                 ///< Equipped weapon's bonus.
	kRangedAttack = 0x54a4,                ///< Resolve the attack as a missile attack.
	kFastestMonsterSpeed = 0x54a5,         ///< Speed of the fastest monster.
	kMonsterFled = 0x54a6,                 ///< Report flight rather than defeat.
	kCheckMagicResistance = 0x54a8,        ///< Test the target's magic resistance.
	kCombatTouchResult = 0x54aa,           ///< Outcome of the monster's touch attack.
	kCheckDamageReduction = 0x54ac,        ///< Apply damage reduction checks.
	kDamageResistance = 0x54ad,            ///< Resistance used to reduce damage.
	kCombatTouchTargetOffset = 0x54ae,     ///< Resident offset of the character touched.
	kForwardObjectResources = 0x54b0,      ///< Resources for objects straight ahead by distance.
	kLeftObjectResources = 0x54b4,         ///< Resources for objects to the left by distance.
	kRightObjectResources = 0x54b8,        ///< Resources for objects to the right by distance.
	kScriptFieldSelector = 0x54bc,         ///< Field code supplied by the event command.
	kScriptWriteMask = 0x54bd,             ///< Mask applied when writing a script field.
	kSelectedScriptMember = 0x54be,        ///< Party member selected by the event.
	kScriptCompareMask = 0x54bf,           ///< Mask applied before comparing a script field.
	kScriptMemberIndex = 0x54c2,           ///< Member index used for script field access.
	kLibraryEventSelector = 0x54c3,        ///< Entry selector for a library event.
	kScriptInput = 0x54c4,                 ///< Text entered in response to a script prompt.
	kScriptMessage = 0x54d0,               ///< Message buffer for the active event.
	kUngivenRewardItems = 0x55c0,          ///< Reward items still awaiting distribution.
	kPrecombatPartyCount = 0x5974,         ///< Party size saved before combat.
	kPrecombatPartySlots = 0x5976,         ///< Roster order saved before combat.
	kCurrentMapAttributes = 0x5986,        ///< Start of the active map's attribute record.
	kMapTerrainKind = 0x598a,              ///< Terrain set specified by the map.
	kAdjacentMapIds = 0x598b,              ///< Neighbor map IDs for the four edges.
	kEncounterRollRange = 0x598f,          ///< Range of the random encounter roll.
	kMapMonsterLimit = 0x5990,             ///< Map limit on encounter size.
	kMaximumMonsterTier = 0x5991,          ///< Upper monster tier for this map.
	kMinimumMonsterTier = 0x5992,          ///< Lower monster tier for this map.
	kEscapeChance = 0x5993,                ///< Chance of escaping an encounter.
	kMapEntryPosition = 0x5994,            ///< Default entry cell with X in the low nibble and Y in the high nibble.
	kMapCentury = 0x5995,                  ///< Century associated with the map.
	kMonsterReactionThreshold = 0x5997,    ///< Map threshold for monster reactions.
	kDoorBashDifficulty = 0x5998,          ///< Difficulty of forcing a door.
	kDoorTrapThreshold = 0x5999,           ///< Threshold for triggering a door trap.
	kTrapDamageShift = 0x599a,             ///< Shift used to scale trap damage.
	kSurfaceExitPosition = 0x599c,         ///< Destination cell when returning to the surface.
	kSurfaceExitMapId = 0x599e,            ///< Destination map when returning to the surface.
	kMapSpellRestrictions = 0x59a0,        ///< Restrictions on casting spells on this map.
	kFacingWallMask = 0x59c6,              ///< Bits for the wall in the party's direction.
	kFacingWallShift = 0x59c7,             ///< Shift to extract the facing wall from a cell.
	kCurrentCellFlags = 0x59c8,            ///< Tile flags under the party.
	kLookaheadTiles = 0x59ca,              ///< Four tile samples along the line of sight.
	kLeftLookaheadTiles = 0x59ce,          ///< Tiles to the left of the sight line.
	kRightLookaheadTiles = 0x59d2,         ///< Tiles to the right of the sight line.
	kMapWalls = 0x59d6,                    ///< Packed directional walls for the 256 map cells.
	kMapTileFlags = 0x5ad6,                ///< Event and terrain flags for the 256 map cells.
	kNorthMapWalls = 0x5bd6,               ///< Wall data from the northern neighbor.
	kSouthMapWalls = 0x5cd6,               ///< Wall data from the southern neighbor.
	kCurrentSpellCasterOffset = 0x5dd6,    ///< Resident offset of the character casting the spell.
	kEastMapWalls = 0x5dd8,                ///< Wall data from the eastern neighbor.
	kWestMapWalls = 0x5ed8,                ///< Wall data from the western neighbor.
	kForwardTerrainSprites = 0x5fd8,       ///< Terrain sprites ahead by distance.
	kLeftTerrainSprites = 0x5fdc,          ///< Terrain sprites on the left by distance.
	kRightTerrainSprites = 0x5fe0,         ///< Terrain sprites on the right by distance.
	kCastingFromItem = 0x694e,             ///< The spell comes from an item rather than the caster's spell list.
	kPendingItems = 0x6950,                ///< Three item IDs awaiting distribution.
	kPendingItemAttributes = 0x6953,       ///< Modifiers for the pending items.
	kPendingItemCharges = 0x6956,          ///< Remaining charges for the pending items.
	kPendingGems = 0x695a,                 ///< Gems awaiting distribution.
	kPendingGold = 0x695c,                 ///< Gold awaiting distribution.
	kSpellMetadata = 0x7d60,               ///< Spell cost and casting data indexed by spell ID.
	kRoster = 0x7e20,                      ///< Start of the resident character records.
	kEncounterMonsterIds = 0x9680,         ///< Monster IDs in active encounter slots.
	kReserveMonsterId = 0x968a,            ///< Monster ID held in reserve.
	kVisitedMapTiles = 0x968c,             ///< Exploration bitmaps for the individual maps.
	kSelectedSpellPointCost = 0x9e0c,      ///< Spell points required for the selected spell.
	kDecodedMonsterWorkBuffer = 0x9e0e,    ///< Start of the unpacked monster record.
	kMonsterAcceptsFood = 0x9e1e,          ///< Food is an acceptable bribe.
	kMonsterAcceptsGold = 0x9e1f,          ///< Gold is an acceptable bribe.
	kMonsterAcceptsGems = 0x9e20,          ///< Gems are an acceptable bribe.
	kMonsterGoldTier = 0x9e21,             ///< Tier for gold rewards.
	kMonsterDropsGems = 0x9e22,            ///< Monster can yield gems.
	kMonsterLootTier = 0x9e23,             ///< Tier for item rewards.
	kMonsterSpecialAttack = 0x9e24,        ///< Special attack selected from the monster record.
	kMonsterSpecialChance = 0x9e25,        ///< Chance of using the special attack.
	kMonsterSpecialUses = 0x9e26,          ///< Initial allowance of special attacks.
	kMonsterTouchEffect = 0x9e27,          ///< Effect applied on a successful touch.
	kMonsterTouchDisabled = 0x9e28,        ///< Disable the monster's touch effect.
	kMonsterGroupSize = 0x9e29,            ///< Group size used in encounter generation.
	kMonsterFleeTier = 0x9e2a,             ///< Index into the flee threshold table.
	kMonsterPictureId = 0x9e2b,            ///< Picture resource for this monster.
	kMonsterArmorClass = 0x9e2c,           ///< Defense used when checking a hit.
	kMonsterDamageDieSides = 0x9e2d,       ///< Sides per monster damage die.
	kMonsterDamageDice = 0x9e2e,           ///< Number of damage dice to roll.
	kMonsterSpeed = 0x9e2f,                ///< Initiative speed from the monster record.
	kMonsterSexRestriction = 0x9e30,       ///< Immune to attackers whose sex code plus one matches this byte; zero means unrestricted.
	kMonsterMagicResistance = 0x9e31,      ///< Chance to resist magic.
	kMonsterHasRangedAttack = 0x9e32,      ///< Monster can attack at range.
	kMonsterIsUndead = 0x9e33,             ///< Monster is subject to effects targeting undead.
	kMonsterTakesFrontRank = 0x9e35,       ///< Monster takes a front rank position.
	kMonsterElementResistances = 0x9e36,   ///< Resistance values by element.
	kMonsterWeaponImmunity = 0x9e3c,       ///< Immunity to weapon attacks.
	kMonsterMultiplies = 0x9e3f,           ///< Monster can multiply in battle.
	kDecodedMonsterHitPoints = 0x9e40,     ///< Hit points unpacked for this monster.
	kDecodedMonsterExperience = 0x9e42,    ///< Experience awarded for defeating this monster.
	kSelectedSpellGemCost = 0x9e46,        ///< Gems required for the selected spell.
	kResourceScratchPrefix = 0x9e48,       ///< Scratch area holding frame and delay pairs for monster animation.
	kMonsterAnimationTerminator = 0x9f74,  ///< End marker for monster animation data.
	kMonsterFrameCount = 0x9f76,           ///< Number of frames in the monster picture.
	kMonsterAnimationDataSize = 0x9f78,    ///< Size of the animation data in bytes.
	kMonsterAnimationCursor = 0x9f7c,      ///< Offset in the frame sequence; 0xffff before playback.
	kSpecialMonsterAnimation = 0x9f7e,     ///< Use the special monster animation path.
	kDisplayedMonsterPicture = 0x9f84,     ///< Monster picture currently on screen.
	kMonsterConditions = 0x9f86,           ///< Status effects by monster slot.
	kMonsterSpeeds = 0x9f92,               ///< Current speed by monster slot.
	kMonsterSpecialUsesLeft = 0x9f9e,      ///< Remaining special attacks by monster slot.
	kMonsterHitPoints = 0x9faa,            ///< Remaining hit points by monster slot.
	kFrenzyBypassesResistance = 0x9fc0,    ///< Skip resistance checks for Frenzy.
	kFrenzyUsed = 0x9fc1,                  ///< Frenzy has already been used.
	kSpellStatusCode = 0x9fc2,             ///< Condition applied by the spell.
	kSpellStatusMode = 0x9fc3,             ///< Mode used to apply the spell condition.
	kEntrapmentCounter = 0x9fc4,           ///< Remaining Entrapment effect.
	kMonstersInMelee = 0x9fc5,             ///< Monsters within melee reach.
	kSpellDamage = 0x9fc6,                 ///< Damage calculated for the spell.
	kTimeDistortionCounter = 0x9fc8,       ///< Time Distortion state checked when leaving combat.
	kSpellEncasementKind = 0x9fc9,         ///< Type of encasement applied by the spell.
	kSpellIncludesReserves = 0x9fca,       ///< Include reserve monsters in the spell's targets.
	kTurnUndeadUsed = 0x9fcb,              ///< Turn Undead has already been used.
	kMonsterRemovalPending = 0x9fcc,       ///< Monster removal awaits processing.
	kDivineInterventionUsed = 0x9fcd,      ///< Divine Intervention has already been used.
	kTargetMonster = 0x9fce,               ///< Monster slot selected as the target.
	kTargetPartyMember = 0x9fcf,           ///< Party slot selected as the target.
	kActingMonster = 0x9fd0,               ///< Monster slot taking its turn.
	kSuppressMonsterTouch = 0x9fd1,        ///< Prevent a touch effect on this attack.
	kActingPartyMember = 0x9fd2,           ///< Party slot taking its turn.
	kAttackDamage = 0x9fd4,                ///< Damage calculated for the current attack.
	kScriptFieldDword = 0x9fea,            ///< Four-byte script field value.
	kScriptFieldWord = 0x9fee,             ///< Two-byte script field value.
	kScriptFieldByte = 0x9ff0,             ///< Single-byte script field value.
	kScriptFieldWidth = 0x9ff1,            ///< Size of the selected field in bytes.
	kScriptFieldAddress = 0x9ff2,          ///< Resident offset of the selected field.
	kDecodedStringBank = 0xa06e            ///< Storage for the decoded string bank.
};

constexpr uint kStringBankSize = 0x960; ///< Capacity in bytes of the decoded string bank.

/**
 * Encounter setup codes stored in resident memory, including surprise and scripted encounters.
 */
enum EncounterMode : byte {
	kPartySurprises = 2,   ///< The party has the advantage.
	kMonstersSurprise = 3, ///< The monsters have the advantage.
	kFixedEncounter = 0x80 ///< The encounter was specified rather than rolled.
};

/**
 * Commands in the animation frame field. The same bytes have different meanings in event scripts.
 */
enum AnimationCommand {
	kLoopAnimation = 0xfd, ///< Repeat the sequence until input or another command intervenes.
	kStopAnimation = 0xff  ///< Finish the current sequence instead of drawing another frame.
};

/**
 * Which panel occupies the side of the exploration screen.
 */
enum PlayPanelMode {
	kOptionsPanel,    ///< Display the exploration commands.
	kProtectionPanel, ///< Show the active party protections.
	kCombatPanel      ///< Use the combat layout.
};

/**
 * Independent bits selecting play regions that need to be repainted.
 */
enum PlayRedrawFlags {
	kRedrawStatus = 1, ///< Refresh the status display.
	kRedrawParty = 2,  ///< Redraw the party list.
	kRedrawMap = 4     ///< Repaint the map view.
};

/**
 * Copy the named setup blocks to their resident offsets. Return false for an unknown setup or
 * a short buffer; blocks that fit may already have been copied.
 */
bool setupResidentData(const char *name, byte *resident, uint size);

} // namespace Data
} // namespace MM2
} // namespace MM

#endif
