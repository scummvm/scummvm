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

#include "lasthalf/gamestate.h"

#include "common/util.h"
#include "common/serializer.h"

namespace Lasthalf {

// ----- field definitions -----

int32 GameState::currentRoom = 0;
int32 GameState::cursorX = 0;
int32 GameState::cursorY = 0;
int32 GameState::turnCounter = 0;
int32 GameState::scoreCount = 0;
int32 GameState::commandMode = 0;
int32 GameState::doorFront = 0;
int32 GameState::doorEntranceHall = 0;
int32 GameState::door40FrontL = 0;	
int32 GameState::door40BackL = 0;	
int32 GameState::door40BackR = 0;	
int32 GameState::door40FrontR = 0;	
int32 GameState::door14Right = 0;	
int32 GameState::door14Back = 0;	
int32 GameState::doorGarden = 0;	
int32 GameState::doorGuestHouse = 0;	
int32 GameState::doorAttic = 0;	
int32 GameState::coffinLid = 0;	
int32 GameState::bedroomSelect = 0;	
int32 GameState::bathroomSelect = 0;	
int32 GameState::studySelect = 0;	
int32 GameState::girlState = 0;	
int32 GameState::magicWordsSpoken = 0;	
int32 GameState::girlSaved = 0;	
int32 GameState::dog = 0;	
int32 GameState::caretaker = 0;	
int32 GameState::caretakerBeheaded = 0;	
int32 GameState::caretakerSpeakCounter = 0;	
int32 GameState::twins = 0;	
int32 GameState::axe = 0;	
int32 GameState::box = 0;	
int32 GameState::key = 0;	
int32 GameState::matches = 0;	
int32 GameState::candle = 0;	
int32 GameState::towel = 0;	
int32 GameState::dropper = 0;	
int32 GameState::wateringCan = 0;	
int32 GameState::book = 0;	
int32 GameState::bone = 0;	
int32 GameState::shovel = 0;	
int32 GameState::blossom = 0;	
int32 GameState::inventoryChanged = 0;	
int32 GameState::room39PlatterCover = 0;	
int32 GameState::room35KeyVisible = 0;	
int32 GameState::room46DrawerA = 0;	
int32 GameState::room46DrawerB = 0;	
int32 GameState::room35WaterValve = 0;	
int32 GameState::room44Valve = 0;	
int32 GameState::room63Valve = 0;	
int32 GameState::room35Cabinets = 0;	
int32 GameState::room52Drawer1 = 0;	
int32 GameState::room52Drawer2 = 0;	
int32 GameState::room52Drawer3 = 0;	
int32 GameState::room71Panel = 0;	
int32 GameState::room49Candle = 0;	
int32 GameState::room52PlantWatered = 0;	
int32 GameState::room52Plant = 0;	
int32 GameState::room52Painting = 0;	
int32 GameState::room49Ttube = 0;	
int32 GameState::room34Fire = 0;	
int32 GameState::room55Grave = 0;	
int32 GameState::room46Mirror = 0;	
int32 GameState::room49Trap = 0;	
int32 GameState::selectedItem = 0;	
int32 GameState::animCounter = 0;	
int32 GameState::slideCounter = 0;	
int32 GameState::plantGrowCounter = 0;	
int32 GameState::dogFedCounter = 0;	
int32 GameState::delayCounter = 0;	
int32 GameState::hitLoopCounter = 0;	
int32 GameState::girlClosetFlag = 0;	
int32 GameState::fileCabinetExamine = 0;	
int32 GameState::examineInvFlag = 0;	

// ----- variable pointer table (reset + savegame walk order) -----
static int32 *const kGameVarPtrs[] = {
	&GameState::currentRoom,	
	&GameState::cursorX,	
	&GameState::cursorY,	
	&GameState::turnCounter,	
	&GameState::scoreCount,	
	&GameState::commandMode,	
	&GameState::doorFront,	
	&GameState::doorEntranceHall,	
	&GameState::door40FrontL,	
	&GameState::door40BackL,	
	&GameState::door40BackR,	
	&GameState::door40FrontR,	
	&GameState::door14Right,	
	&GameState::door14Back,	
	&GameState::doorGarden,	
	&GameState::doorGuestHouse,	
	&GameState::doorAttic,	
	&GameState::coffinLid,	
	&GameState::bedroomSelect,	
	&GameState::bathroomSelect,	
	&GameState::studySelect,	
	&GameState::girlState,	
	&GameState::magicWordsSpoken,	
	&GameState::girlSaved,	
	&GameState::dog,	
	&GameState::caretaker,	
	&GameState::caretakerBeheaded,	
	&GameState::caretakerSpeakCounter,	
	&GameState::twins,	
	&GameState::axe,	
	&GameState::box,	
	&GameState::key,	
	&GameState::matches,	
	&GameState::candle,	
	&GameState::towel,	
	&GameState::dropper,	
	&GameState::wateringCan,	
	&GameState::book,	
	&GameState::bone,	
	&GameState::shovel,	
	&GameState::blossom,	
	&GameState::inventoryChanged,	
	&GameState::room39PlatterCover,	
	&GameState::room35KeyVisible,	
	&GameState::room46DrawerA,	
	&GameState::room46DrawerB,	
	&GameState::room35WaterValve,	
	&GameState::room44Valve,	
	&GameState::room63Valve,	
	&GameState::room35Cabinets,	
	&GameState::room52Drawer1,	
	&GameState::room52Drawer2,	
	&GameState::room52Drawer3,	
	&GameState::room71Panel,	
	&GameState::room49Candle,	
	&GameState::room52PlantWatered,	
	&GameState::room52Plant,	
	&GameState::room52Painting,	
	&GameState::room49Ttube,	
	&GameState::room34Fire,	
	&GameState::room55Grave,	
	&GameState::room46Mirror,	
	&GameState::room49Trap,	
	&GameState::selectedItem,	
	&GameState::animCounter,	
	&GameState::slideCounter,	
	&GameState::plantGrowCounter,	
	&GameState::dogFedCounter,	
	&GameState::delayCounter,	
	&GameState::hitLoopCounter,	
	&GameState::girlClosetFlag,	
	&GameState::fileCabinetExamine,	
	&GameState::examineInvFlag,	
};

static const int kNumGameVars = 73;

void GameState::reset() {
	for (int i = 0; i < kNumGameVars; i++)
		*kGameVarPtrs[i] = 0;
}

// Savegame serialization
void GameState::saveLoad(Common::Serializer &ser) {
	for (int i = 0; i < kNumGameVars; i++)
		ser.syncAsSint32LE(*kGameVarPtrs[i]);
}

// ----- inventory slot table -----

// AXE (id 1) — GameState::axe
static const GameState::InventorySlotState kAxeStates[] = {
	{ 2, "AXE.PIX", 343, 50 },
};

// KEY (id 3) — GameState::key
static const GameState::InventorySlotState kKeyStates[] = {
	{ 2, "KEY.PIX", 320, 70 },
};

// BOX (id 2) — GameState::box
static const GameState::InventorySlotState kBoxStates[] = {
	{ 2, "BOX.PIX", 330, 30 },
};

// MBOX (id 4) — GameState::matches
static const GameState::InventorySlotState kMatchesStates[] = {
	{ 2, "MBOX.PIX", 385, 30 },
	{ 4, "MBOXOPEN.PIX", 385, 31 },
};

// CAN (id 10) — GameState::wateringCan
static const GameState::InventorySlotState kWateringCanStates[] = {
	{ 2, "CAN.PIX", 359, 85 },
	{ 4, "FILLCAN.PIX", 359, 85 },
};

// CANDLE (id 5) — GameState::candle
static const GameState::InventorySlotState kCandleStates[] = {
	{ 2, "CANDLE.PIX", 340, 80 },
	{ 4, "LITCAN.PIX", 340, 80 },
};

// TOWEL (id 6) — GameState::towel
static const GameState::InventorySlotState kTowelStates[] = {
	{ 2, "TOWEL2.PIX", 394, 71 },
};

// DROPPER (id 7) — GameState::dropper
static const GameState::InventorySlotState kDropperStates[] = {
	{ 2, "DROP.PIX", 420, 100 },
	{ 4, "DROPRED.PIX", 420, 100 },
	{ 6, "DROPGRN.PIX", 420, 100 },
};

// POD (id 13) — GameState::blossom
static const GameState::InventorySlotState kBlossomStates[] = {
	{ 2, "POD.PIX", 310, 30 },
};

// SHOVEL (id 12) — GameState::shovel
static const GameState::InventorySlotState kShovelStates[] = {
	{ 2, "SHOVEL.PIX", 411, 30 },
};

// BOOK (id 15) — GameState::book
static const GameState::InventorySlotState kBookStates[] = {
	{ 2, "BKCLOSE.PIX", 305, 96 },
	{ 4, "BKOPEN.PIX", 305, 96 },
};

// BONE (id 14) — GameState::bone
static const GameState::InventorySlotState kBoneStates[] = {
	{ 2, "BONE.PIX", 435, 25 },
};

// FIXME: Kinda ugly
const GameState::InventorySlot GameState::kInventorySlots[] = {
	{ &GameState::axe, ARRAYSIZE(kAxeStates), kAxeStates },  // AXE
	{ &GameState::key, ARRAYSIZE(kKeyStates), kKeyStates },  // KEY
	{ &GameState::box, ARRAYSIZE(kBoxStates), kBoxStates },  // BOX
	{ &GameState::matches, ARRAYSIZE(kMatchesStates), kMatchesStates },  // MBOX
	{ &GameState::wateringCan, ARRAYSIZE(kWateringCanStates), kWateringCanStates },  // CAN
	{ &GameState::candle, ARRAYSIZE(kCandleStates), kCandleStates },  // CANDLE
	{ &GameState::towel, ARRAYSIZE(kTowelStates), kTowelStates },  // TOWEL
	{ &GameState::dropper, ARRAYSIZE(kDropperStates), kDropperStates },  // DROPPER
	{ &GameState::blossom, ARRAYSIZE(kBlossomStates), kBlossomStates },  // POD
	{ &GameState::shovel, ARRAYSIZE(kShovelStates), kShovelStates },  // SHOVEL
	{ &GameState::book, ARRAYSIZE(kBookStates), kBookStates },  // BOOK
	{ &GameState::bone, ARRAYSIZE(kBoneStates), kBoneStates },  // BONE
};
const int GameState::kNumInventorySlots = ARRAYSIZE(GameState::kInventorySlots);

} // End of namespace Lasthalf
