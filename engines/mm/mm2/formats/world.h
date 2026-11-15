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
 */

#ifndef MM_MM2_FORMATS_WORLD_H
#define MM_MM2_FORMATS_WORLD_H

#include "common/array.h"

namespace MM {
namespace MM2 {
namespace Formats {

struct TileEventScan {
	byte matchingTileCount;
	bool hasScript;
	byte scriptSelector;
	uint nextOffset;
};

struct EventScriptLocation {
	uint16 start;
	uint16 end;
	uint16 cursor;
	bool hasOpcode;
};

struct MapBoundaryResult {
	bool transition;
	byte mapId;
	byte x;
	byte y;
};

enum MapRefreshResult {
	kMapRefreshed,
	kMapTransitionRequired,
	kMapRefreshUnsupported
};

struct WorldTimeChanges {
	bool redrawSidePanel;
	bool redrawDate;
	bool dayAdvanced;
};

class WorldTimeServices {
public:
	virtual ~WorldTimeServices() {}
	virtual bool redrawLightEffectPanel() = 0;
};

struct OutdoorTerrainSelection {
	bool reuse;
	byte kind;
	bool hasResource;
};

class MovementServices {
public:
	virtual ~MovementServices() {}
	virtual void refreshMapBoundary() = 0;
	virtual int16 getBlockReason() = 0;
	virtual void redrawEffectPanel() = 0;
	virtual void showBlockedMessage(int16 reason) = 0;
	virtual void playMovementSound() = 0;
};

class DirtyRegionServices {
public:
	virtual ~DirtyRegionServices() {}
	virtual void resetViewport() = 0;
	virtual void reloadMapResources() = 0;
	virtual void setTextColor(byte color) = 0;
	virtual void drawStatusSeparator() = 0;
	virtual void drawStatusBar() = 0;
	virtual void drawPartyList() = 0;
	virtual void drawPlayView() = 0;
	virtual void copyPlayView() = 0;
};

enum MapTransitionAction {
	kTransitionPageZero, kTransitionLoadingMessage, kTransitionFreeResources,
	kTransitionLoadResources, kTransitionLoadAttributes, kTransitionLoadOutdoorTerrain,
	kTransitionLoadEvents, kTransitionLoadMapData, kTransitionPageOne,
	kTransitionClearScreen, kTransitionDrawFrame, kTransitionDrawStatus,
	kTransitionDrawParty, kTransitionUpdateLookahead, kTransitionDrawView,
	kTransitionDrawOutdoorPanel, kTransitionDrawIndoorPanel, kTransitionCopyPage
};

class MapTransitionServices {
public:
	virtual ~MapTransitionServices() {}
	virtual bool performMapTransition(MapTransitionAction action, uint16 argument, uint32 &result) = 0;
};

enum PlayCommandAction {
	kPlayRefreshStatus, kPlayQuitConfirmation, kPlayBashDoor, kPlayGameOptions,
	kPlayDismissHireling, kPlayReorderParty, kPlayShowMap, kPlaySetPageZero,
	kPlayDrawIndoorPanel, kPlayDrawOutdoorPanel, kPlaySetPageOne,
	kPlayCharacterDetails, kPlayDrawPartyList, kPlayRest, kPlayScreenReset,
	kPlaySearch, kPlayUnlockDoor, kPlayTurn, kPlayMove, kPlayAdvanceTime
};

class PlayCommandServices {
public:
	virtual ~PlayCommandServices() {}
	virtual bool performPlayCommandAction(PlayCommandAction action, uint16 argument) = 0;
};

class PlayEncounterServices {
public:
	virtual ~PlayEncounterServices() {}
	virtual bool startEncounter() = 0;
	virtual bool showLostMessageAndWait() = 0;
	virtual bool refreshBoundary() = 0;
	virtual bool redrawScreen() = 0;
};

enum PlayLoopAction {
	kLoopResumeAfterDeath, kLoopDrawView, kLoopCopyView,
	kLoopDrawAutomap, kLoopCopyAutomap, kLoopPageZero, kLoopDrawFacing,
	kLoopPageOne, kLoopProcessTileEvent, kLoopSearch, kLoopPollIndoor,
	kLoopPollOutdoor, kLoopDirtyRegions, kLoopRefreshStatus
};

class PlayLoopServices {
public:
	virtual ~PlayLoopServices() {}
	virtual bool performPlayLoopAction(PlayLoopAction action, uint16 argument, uint16 &result) = 0;
};

class PlayAnimationServices {
public:
	virtual ~PlayAnimationServices() {}
	virtual bool drawAnimationFrame(uint16 frame, uint16 x, uint16 y) = 0;
	virtual bool waitAnimationTick(uint16 &key) = 0;
};

class TrainingServices {
public:
	virtual ~TrainingServices() {}
	virtual void clearTrainingRegion(uint16 region) = 0;
	virtual void setTrainingCursor(byte x, byte y) = 0;
	virtual void writeTrainingString(uint16 offset) = 0;
	virtual void writeTrainingCharacter(byte value) = 0;
	virtual void writeTrainingNumber(uint16 value) = 0;
	virtual void writeTrainingGold(uint32 value) = 0;
	virtual void clearTrainingCells(byte left, byte top, byte right, byte bottom) = 0;
	virtual bool advanceTrainingAnimation() = 0;
	virtual bool readTrainingKey(uint16 &key) = 0;
	virtual void setTrainingHighlight(bool enabled) = 0;
	virtual bool trainingStartupPrompt() = 0;
	virtual void drawTrainingJunctions() = 0;
	virtual void drawTrainingEscape() = 0;
	virtual bool gatherTrainingGold(uint16 partyIndex) = 0;
	virtual void drawTrainingSeparator() = 0;
	virtual void finishTrainingRegions() = 0;
};

class RewardServices : public TrainingServices {
public:
	virtual void playRewardSound(uint16 effect) = 0;
};

class TrapServices : public RewardServices {
public:
	virtual bool selectTrapMember(uint16 &member) = 0;
	virtual void redrawTrapStatus() = 0;
	virtual void drawTrapMessage(uint16 offset) = 0;
	virtual bool waitTrapKey(uint16 count) = 0;
	virtual bool waitTrapTicks(uint16 ticks) = 0;
	virtual bool drawTrapFrame(uint16 frame, uint16 x, uint16 y) = 0;
};

class RestServices : public TrapServices {
public:
	virtual void setRestDisplayPage(uint16 page) = 0;
	virtual bool readRestKey(bool indoor, uint16 &key) = 0;
	virtual bool startRestEncounter() = 0;
	virtual bool advanceRestTime(int16 ticks) = 0;
	virtual bool restMapTransition(byte map, byte x, byte y) = 0;
	virtual void redrawRestParty() = 0;
};

class WorldData {
private:
	Common::Array<byte> _attributes;
	Common::Array<byte> _mapFile;

public:
	static bool setupTrainingData(byte *resident, uint residentSize);
	static bool setupPlaySearchText(byte *resident, uint residentSize);
	static bool setupRewardText(byte *resident, uint residentSize);
	static bool setupTrapData(byte *resident, uint residentSize);
	static bool setupRestData(byte *resident, uint residentSize);
	static bool setupMapViewData(byte *resident, uint residentSize);
	static bool setupBrainData(byte *resident, uint residentSize);
	static bool setupCavesData(byte *resident, uint residentSize);
	static bool setupInnText(byte *resident, uint residentSize);
	static bool removeBrainSkill(byte *resident, uint residentSize, uint16 record, byte skill);
	static bool processRest(byte *resident, uint residentSize, RestServices &services);
	static bool removePartyRosterSlot(byte *resident, uint residentSize, uint16 slot);
	static bool givePendingRewards(byte *resident, uint residentSize, RewardServices &services);
	static uint16 getMapRewardIndex(const byte *resident);
	static bool applyTrapDamage(byte *resident, uint residentSize, uint16 member, byte resistance);
	static bool applyPartyTrap(byte *resident, uint residentSize, byte variant, uint16 triggeringMember, TrapServices &services);
	static bool showRandomTrap(byte *resident, uint residentSize, uint16 &variant, TrapServices &services);
	static bool animateTrap(byte *resident, uint residentSize, uint16 triggeringMember, TrapServices &services);
	static bool openPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion, TrapServices &services);
	static bool disarmPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion, TrapServices &services);
	static bool inspectPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion, TrapServices &services);
	static bool calculateTrainingCost(const byte *resident, uint residentSize, uint16 record,
		int16 partyIndex, uint32 &cost);
	static bool getTrainingExperience(const byte *resident, uint residentSize, uint16 record,
		uint32 &experience);
	static bool applyTrainingSpellGain(byte *resident, uint residentSize, uint16 record,
		uint16 &gained);
	static bool trainCharacter(byte *resident, uint residentSize, uint16 record, uint32 cost,
		TrainingServices &services);
	static bool processTrainingHall(byte *resident, uint residentSize, TrainingServices &services);
	bool load();
	static bool loadMonsterRecords(Common::Array<byte> &records);
	static bool loadResidentItemRecords(byte *resident, uint residentSize);
	static bool loadStringBank(byte *resident, uint residentSize, byte bank);
	bool loadMapLayer(byte mapIndex, uint layerOffset, byte *destination) const;
	bool loadMapEvents(byte mapIndex, bool outdoor, Common::Array<byte> &events) const;
	const byte *attributesForMap(byte mapIndex) const;
	static MapBoundaryResult resolveMapBoundary(byte x, byte y, const byte neighbors[4]);
	static MapRefreshResult refreshResidentBoundary(byte *resident, uint residentSize,
		MapBoundaryResult &boundary);
	static int16 getMovementBlockReason(byte currentFlags, byte facingMask, byte facingShift,
		bool outdoor, const byte lookaheadTiles[2], const byte terrainClassTable[32], int16 skill11Count, int16 skill13Count,
		byte mapAttribute, byte waterWalk);
	static bool getResidentBlockReason(const byte *resident, uint residentSize, int16 &reason);
	static bool setupTerrainClasses(byte *resident, uint residentSize);
	static bool setupCharacterClasses(byte *resident, uint residentSize);
	static bool hasActivePartyMember(const byte *resident, uint residentSize, bool &active);
	static bool countPartySecondarySkill(const byte *resident, uint residentSize, byte skill, int16 &count);
	static bool setupAttributeThresholds(byte *resident, uint residentSize);
	static bool setupTerrainImages(byte *resident, uint residentSize);
	static bool setupMonsterTables(byte *resident, uint residentSize);
	static bool getResidentTerrainImage(const byte *resident, uint residentSize, byte code, byte &image);
	static bool applyCharacterDamage(byte *resident, uint residentSize, uint16 record, uint16 damage,
			byte &reductionFlag, byte &magicFlag, byte &resistanceKind);
	static bool processPlayAnimationStep(byte *resident, uint residentSize, uint16 &ax, PlayAnimationServices &services);
	static bool sharePartyGold(byte *resident, uint residentSize, uint16 recipient, bool &eligible);
	static bool deductPartyGold(byte *resident, uint residentSize, uint32 cost, bool &paid);
	static bool sharePartyGems(byte *resident, uint residentSize, uint16 recipient);
	static bool sharePartyFood(byte *resident, uint residentSize, uint16 recipient);
	static bool deductPartyGems(byte *resident, uint residentSize, uint16 cost, bool &paid);
	static bool deductPartyFood(byte *resident, uint residentSize, byte cost, bool &paid);
	static bool resolveBribe(byte *resident, uint residentSize, uint16 amount,
			byte threshold, byte roll, uint16 &choice);
	static bool setupOutdoorTerrain(byte *resident, uint residentSize);
	static bool selectOutdoorTerrain(const byte *resident, uint residentSize, OutdoorTerrainSelection &selection);
	static bool advanceTime(int16 ticks, byte *resident, uint residentSize, byte *roster,
		uint rosterSize, const uint16 *partySlots, uint partySlotCount, int16 partyCount,
		WorldTimeChanges &changes, WorldTimeServices *services = nullptr);
	static bool tickMovementEffects(byte *resident, uint residentSize, bool &redrawSidePanel);
	static bool clearPendingTreasure(byte *resident, uint residentSize);
	static bool applyPartyRetreat(byte *resident, uint residentSize);
	static bool moveParty(bool backward, byte *resident, uint residentSize, MovementServices &services);
	static bool turnParty(uint16 key, byte *resident, uint residentSize, MovementServices &services);
	static byte getPlayMapType(byte mapId);
	static bool transitionPlayMap(byte mapId, byte x, byte y, byte *resident, uint residentSize, MapTransitionServices &services);
	static bool dispatchPlayCommand(uint16 key, byte *resident, uint residentSize, PlayCommandServices &services);
	static bool processRandomEncounter(byte *resident, uint residentSize, PlayEncounterServices &services);
	static bool processPlayLoopIteration(byte *resident, uint residentSize, PlayLoopServices &loop,
			PlayEncounterServices &encounters, PlayCommandServices &commands);
	static bool handleDirtyRegions(byte *resident, uint residentSize, DirtyRegionServices &services);
	static bool transferPersistentState(byte *resident, uint residentSize, byte *stream,
		uint streamSize, bool load);
	static bool updateLookahead(byte x, byte y, byte facing, const byte *current,
		const byte adjacent[4][256], const byte *events, byte lookahead[3][4], byte &eventTile);
	static bool storeResidentLookahead(byte *resident, uint residentSize, byte facing,
		const byte lookahead[3][4], byte eventTile);
	static bool storeResidentMap(byte *resident, uint residentSize, byte mapId, const byte *attributes,
		const byte *visual, const byte *events, const byte adjacent[4][256]);
	static bool calculateVisibleSprites(byte facing, const byte lookahead[3][4], byte selectors[20]);
	static bool scanTileEvents(const byte *events, uint size, byte x, byte y, byte facing, TileEventScan &result);
	static bool locateEventScript(const byte *events, uint size, byte selector, EventScriptLocation &result);
};

class EventBlockServices {
public:
	virtual ~EventBlockServices() {}
	virtual bool loadPlayEventBlock(byte mapId, bool outdoor) = 0;
	virtual bool getPlayEventBlock(const byte *&data, uint &size) = 0;
};

class PlayEventBlocks : public EventBlockServices {
private:
	const WorldData &_world;
	Common::Array<byte> _buffers[2];
	uint _current = 0;
	bool _loaded = false;

public:
	explicit PlayEventBlocks(const WorldData &world) : _world(world) {}
	bool loadPlayEventBlock(byte mapIndex, bool outdoor) override;
	bool getPlayEventBlock(const byte *&data, uint &size) override;
	const Common::Array<byte> &current() const { return _buffers[_current]; }
	bool isLoaded() const { return _loaded; }
};

} // namespace Formats
} // namespace MM2
} // namespace MM

#endif
