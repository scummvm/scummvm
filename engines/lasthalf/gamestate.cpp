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

	
static int32 GameState::*const kGameVarPtrs[] = {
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
		this->*kGameVarPtrs[i] = 0;
}

// Savegame serialization
void GameState::saveLoad(Common::Serializer &ser) {
	for (int i = 0; i < kNumGameVars; i++)
		ser.syncAsSint32LE(this->*kGameVarPtrs[i]);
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
