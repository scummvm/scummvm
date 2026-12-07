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

#ifndef WW_DARKHALF_DH_STATICDATA_H
#define WW_DARKHALF_DH_STATICDATA_H

#include "common/scummsys.h"

namespace WW {
namespace DarkHalf {

const int kRoomObjectsCount = 289;
const int kInventoryItemsCount = 40;
const int kVerbsCount = 14;			// 12 verbs, plus the "inv" and "menu" buttons
const int kRoomCount = 33;			// Rooms 30 to 32 are close-up screens
const int kWalkRoomCount = 29;		// Rooms with a walk grid (0 to 28)
const int kStaticRoomObjectsPerRoom = 5;

// Room objects (hotspot text ids), by index in kRoomObjects. The number is the room where the object is,
// or where it appears when it isn't in any room at the start (room -2 in kRoomObjects).
enum RoomObjectId {
	kObjR00Bookcase = 0,
	kObjR00Ropes = 1,
	kObjR00Liz = 2,
	kObjR00Pistol = 3,
	kObjR00Telephone = 4,
	kObjR00Plant = 5,
	kObjR00Bowl = 6,
	kObjR00BranchInBowl = 7,
	kObjR00SmokeAlarm = 8,
	kObjR00Pictures = 9,
	kObjR00Fireplace = 10,
	kObjR00Table = 11,
	kObjR00Window = 12,
	kObjR00Bedroom = 13,
	kObjR00FrontDoor = 14,
	kObjR00Key = 15,
	kObjR00Cabinet = 16,
	kObjR00Book = 17,
	kObjR00HoleInWall = 18,
	kObjR00BookcaseOpen = 19,
	kObjR00Study = 20,
	kObjR01WhiskeyBottle = 21,
	kObjR01Pistol = 22,
	kObjR01LivingRoom = 23,
	kObjR01Jacket = 24,
	kObjR01Note = 25,
	kObjR01Mirror = 26,
	kObjR01Picture = 27,
	kObjR01Liz = 28,
	kObjR01Bed = 29,
	kObjR01Closet = 30,
	kObjR01Window = 31,
	kObjR01Plants = 32,
	kObjR01Nightstand = 33,
	kObjR01Lamp = 34,
	kObjR01Drawer = 35,
	kObjR01Shirt = 36,
	kObjR03Door = 37,
	kObjR03Razor = 38,
	kObjR03LectureNotes = 39,
	kObjR03Notes = 40,
	kObjR03Manuscript = 41,
	kObjR03Chair = 42,
	kObjR03Table = 43,
	kObjR03Books = 44,
	kObjR03Files = 45,
	kObjR03Paper = 46,
	kObjR03PencilJar = 47,
	kObjR03Desk = 48,
	kObjR03Bookcase = 49,
	kObjR03LivingRoom = 50,
	kObjR06GravestoneEroded = 51,
	kObjR06GravestoneJohn = 52,
	kObjR06GravestoneFluffy = 53,
	kObjR06GravestoneBannerman = 54,
	kObjR06GravestoneBauman = 55,
	kObjR06GravestoneClark = 56,
	kObjR06OpenGrave = 57,
	kObjR06GravestoneStark = 58,
	kObjR06Road = 59,
	kObjR06Shed = 60,
	kObjR07ShedDoor = 61,
	kObjR07Cemetery = 62,
	kObjR07Digger = 63,
	kObjR07Gravestone = 64,
	kObjR07Shed = 65,
	kObjR07Tree = 66,
	kObjR30Rope = 67,
	kObjR30Flashlight = 68,
	kObjR30ExtensionCord = 69,
	kObjR30WeedEater = 70,
	kObjR30Shovel = 71,
	kObjR30Bucket = 72,
	kObjR30ToolBox = 73,
	kObjR30GasCan = 74,
	kObjR30Thermos = 75,
	kObjR30WeedKiller = 76,
	kObjR30Jar = 77,
	kObjR30Outlet = 78,
	kObjR10RestaurantDoor = 79,
	kObjR10TavernDoor = 80,
	kObjR10University = 81,
	kObjR10Phone = 82,
	kObjR10TelephoneBooth = 83,
	kObjR10BarberShopDoor = 84,
	kObjR10Fred = 85,
	kObjR10HardwareStoreDoor = 86,
	kObjR11HardwareStoreDoor = 87,
	kObjR11PhotoShopDoor = 88,
	kObjR11Phone = 89,
	kObjR11TelephoneBooth = 90,
	kObjR11BarberShopDoor = 91,
	kObjR11Fred = 92,
	kObjR11AutoDealership = 93,
	kObjR17RestaurantDoor = 94,
	kObjR17TavernDoor = 95,
	kObjR17University = 96,
	kObjR17TelephoneBooth = 97,
	kObjR17BarberShopDoor = 98,
	kObjR17Fred = 99,
	kObjR18PhotoShopDoor = 100,
	kObjR18TelephoneBooth = 101,
	kObjR18BarberShopDoor = 102,
	kObjR18Fred = 103,
	kObjR18TruckCab = 104,
	kObjR18TruckBed = 105,
	kObjR18AutoDealership = 106,
	kObjR13FrontDoor = 107,
	kObjR13Photos = 108,
	kObjR13SalesmanManager = 109,
	kObjR13SalesmanKid = 110,
	kObjR13Film = 111,
	kObjR13Sign = 112,
	kObjR13Picture = 113,
	kObjR13Enlargements = 114,
	kObjR13BackRoom = 115,
	kObjR13FilmBins = 116,
	kObjR12Pistol = 117,
	kObjR12Mailbox = 118,
	kObjR12FrontDoor = 119,
	kObjR12TreeBranches = 120,
	kObjR12PoliceVan = 121,
	kObjR12Windows = 122,
	kObjR12Porch = 123,
	kObjR12House = 124,
	kObjR12Driveway = 125,
	kObjR12TelephonePole = 126,
	kObjR12Tree = 127,
	kObjR19Pistol = 128,
	kObjR19Mailbox = 129,
	kObjR19FrontDoor = 130,
	kObjR19TreeBranches = 131,
	kObjR19PoliceVan = 132,
	kObjR19Windows = 133,
	kObjR19Porch = 134,
	kObjR19House = 135,
	kObjR19Driveway = 136,
	kObjR19TelephonePole = 137,
	kObjR19Tree = 138,
	kObjR09Body = 139,
	kObjR09Cemetery = 140,
	kObjR09Town = 141,
	kObjR09Sign = 142,
	kObjR02Stein = 143,
	kObjR02Bartender = 144,
	kObjR02Exit = 145,
	kObjR02TrashCan = 146,
	kObjR02Tables = 147,
	kObjR02Barstools = 148,
	kObjR02Glasses = 149,
	kObjR31Bag = 150,
	kObjR31RearViewMirror = 151,
	kObjR31GloveBox = 152,
	kObjR31SteeringWheel = 153,
	kObjR31LooseWires = 154,
	kObjR31AirFreshener = 155,
	kObjR31Pencil = 156,
	kObjR31CigaretteButts = 157,
	kObjR31WhiskeyBottle = 158,
	kObjR16Glass = 159,
	kObjR16Quarters = 160,
	kObjR16Lighter = 161,
	kObjR16SeatCushion = 162,
	kObjR16Booth = 163,
	kObjR16Exit = 164,
	kObjR20Barber = 165,
	kObjR20Razor = 166,
	kObjR20Door = 167,
	kObjR20Broom = 168,
	kObjR20Chair = 169,
	kObjR20Drawers = 170,
	kObjR20HairDryer = 171,
	kObjR20HairProducts = 172,
	kObjR20Customer = 173,
	kObjR21Door = 174,
	kObjR21Crowbar = 175,
	kObjR21Note = 176,
	kObjR21HardwareGuy = 177,
	kObjR21PaintSupplies = 178,
	kObjR21GardenSupplies = 179,
	kObjR21CashRegister = 180,
	kObjR21Saws = 181,
	kObjR21Crowbars = 182,
	kObjR21CementDisplay = 183,
	kObjR21IceBuckets = 184,
	kObjR21TubesOfCaulk = 185,
	kObjR21RollsOfPaper = 186,
	kObjR21Paint = 187,
	kObjR14Directory = 188,
	kObjR14Paper = 189,
	kObjR14OldLady = 190,
	kObjR14TrashCan = 191,
	kObjR14Sign = 192,
	kObjR14Trash = 193,
	kObjR14WindowMiddle = 194,
	kObjR14WindowLeft = 195,
	kObjR14WindowRight = 196,
	kObjR14FrontDoor = 197,
	kObjR14Car = 198,
	kObjR22Canister = 199,
	kObjR22Door = 200,
	kObjR22Stairs = 201,
	kObjR22SealedDoor = 202,
	kObjR22UnsealedDoor = 203,
	kObjR23Body = 204,
	kObjR23Pillow = 205,
	kObjR23Door = 206,
	kObjR23Dog = 207,
	kObjR23DogUnconscious = 208,
	kObjR23Strongbox = 209,
	kObjR23Feathers = 210,
	kObjR23Money = 211,
	kObjR23Closet = 212,
	kObjR23Writing = 213,
	kObjR24Door = 214,
	kObjR24Plaque = 215,
	kObjR24TreeLeft = 216,
	kObjR24TreeRight = 217,
	kObjR24Flowerbed = 218,
	kObjR24Window = 219,
	kObjR25Door = 220,
	kObjR25Paper = 221,
	kObjR25Elevator = 222,
	kObjR25SealedDoor = 223,
	kObjR25Sign = 224,
	kObjR25Button = 225,
	kObjR25TrashCan = 226,
	kObjR25Plant = 227,
	kObjR25Couch = 228,
	kObjR25Chandelier = 229,
	kObjR04Body = 230,
	kObjR04Phone = 231,
	kObjR04FireplacePoker = 232,
	kObjR04Tissue = 233,
	kObjR04George = 234,
	kObjR04Picture = 235,
	kObjR04BirdWhistle = 236,
	kObjR04Vase = 237,
	kObjR04Posters = 238,
	kObjR04Fishtank = 239,
	kObjR04Door = 240,
	kObjR08Plaque = 241,
	kObjR08Window = 242,
	kObjR08Tree = 243,
	kObjR08Door = 244,
	kObjR08Plaques = 245,
	kObjR08Bench = 246,
	kObjR08Town = 247,
	kObjR05Window = 248,
	kObjR05Chairs = 249,
	kObjR05Plant = 250,
	kObjR05Door = 251,
	kObjR05Desk = 252,
	kObjR05Books = 253,
	kObjR05Projector = 254,
	kObjR26CopLeft = 255,
	kObjR26Notes = 256,
	kObjR26CopRight = 257,
	kObjR26Telephone = 258,
	kObjR26Rick = 259,
	kObjR26Book = 260,
	kObjR26FileCabinet = 261,
	kObjR26Door = 262,
	kObjR15Plaque = 263,
	kObjR15Entrance = 264,
	kObjR15Statue = 265,
	kObjR15Driveway = 266,
	kObjR15Tree = 267,
	kObjR15Building = 268,
	kObjR15Flowers = 269,
	kObjR27Phone = 270,
	kObjR27Drawer = 271,
	kObjR27Cart = 272,
	kObjR27Window = 273,
	kObjR27Cabinet = 274,
	kObjR27Bed = 275,
	kObjR27Desk = 276,
	kObjR27Door = 277,
	kObjR27Entrance = 278,
	kObjR32FirstAidKit = 279,
	kObjR32Scalpel = 280,
	kObjR32PaperCups = 281,
	kObjR32Box = 282,
	kObjR32RubberMallet = 283,
	kObjR32Gown = 284,
	kObjR32Towelettes = 285,
	kObjR28Taxi = 286,
	kObjR28Door = 287,
	kObjR28City = 288
};

// Inventory items, by index in kInventoryItems. Their hotspot text id is -(item + 2).
enum InventoryItemId {
	kItemCrowbar = 0,
	kItemQuarters = 1,
	kItemCamera = 2,
	kItemCigaretteButts = 3,
	kItemMoney = 4,
	kItemCleanShirt = 5,
	kItemTearGas = 6,
	kItemTreeBranch = 7,
	kItemDisguise = 8,
	kItemBottleWithWick = 9,
	kItemFilm = 10,
	kItemStein = 11,
	kItemGlass = 12,
	kItemFirstAidKit = 13,
	kItemKey = 14,
	kItemRope = 15,
	kItemNotes = 16,
	kItemBook = 17,
	kItemBloodyWhiskeyBottle = 18,
	kItemWadOfTissue = 19,
	kItemTissueWithEyeball = 20,
	kItemNoteFromLiz = 21,
	kItemBirdWhistle = 22,
	kItemSteinOfWater = 23,
	kItemGlassOfWater = 24,
	kItemFlashlight = 25,
	kItemBlankPieceOfPaper = 26,
	kItemPaperWithMessage = 27,
	kItemVeryDullRazor = 28,
	kItemMolotovCocktail = 29,
	kItemPillow = 30,
	kItemPencil = 31,
	kItemPictureOfKiller = 32,
	kItemFireplacePoker = 33,
	kItemNoteFromGeorge = 34,
	kItemNewFilm = 35,
	kItemScalpel = 36,
	kItemGauze = 37,
	kItemCigaretteLighter = 38,
	kItemPistol = 39
};

// An object (hotspot) of a room. In the original, the structure is 0x26 bytes long.
struct RoomObject {
	int16 roomNumber;	// -2: not present in any room
	const char *name;
	int16 x1, y1, x2, y2;
	int16 direction;
	int16 walkX, walkY;
	uint16 verbFlags;	// Verbs accepted by the object, see kVerbObjectFlags (0x1000: can be the second object of "use X with Y")
};

// Sprite drawn over the background, possibly in front of Thad
struct StaticRoomObject {
	const char *name;	// "<name>.pcx" in the room library
	int16 width, height;
	int16 x, y;
};

// A verb of the interface
struct Verb {
	const char *spriteName;	// "w<spriteName>.pcx" in kua00.gxl
	const char *name;
	int16 x1, x2;
};

struct InventoryItemData {
	const char *name;		// The icon is "icon<index>.pcx", with a 2-digit index
	int16 locationId;
};

extern const RoomObject kRoomObjects[kRoomObjectsCount];
extern const StaticRoomObject kStaticRoomObjects[kWalkRoomCount][kStaticRoomObjectsPerRoom];
extern const Verb kVerbs[kVerbsCount];
extern const uint16 kVerbObjectFlags[12];
extern const InventoryItemData kInventoryItems[kInventoryItemsCount];
extern const char *const kRoomNames[kRoomCount];

// Walk grids: one bit per 10x10 pixel cell, for y from 30 to 129 (10 rows) and x from 0 to 319 (2 words of 16 bits per row).
// The leftmost cell of a word is its bit 15. In the original:
//   grid[room][y / 10 - 3][x / 160] & (0x8000 >> ((x / 10) % 16))
// Note: walkIsPixelWalkable accepts y = 130, which reads the first row of the next room in the original.
extern const uint16 kWalkGrid[kWalkRoomCount][10][2];
// Same layout. When Thad stands on a set cell, the static room objects are drawn over him (used by displayCharacterSpriteAction).
extern const uint16 kStaticObjectGrid[kWalkRoomCount][10][2];

// Pathfinding (walkCalcPath): the steps tried from a cell, in order of preference, for each general direction of the destination.
// Steps: 0 down, 1 left, 2 up-left, 3 up, 4 up-right, 5 right, 6 down-left, 7 down-right (10 pixels each)
extern const int16 kWalkStepsByDirection[8][5];
// Opposite of each step. 8 is used for the first step, which has no previous step
extern const int16 kOppositeWalkSteps[9];

} // End of namespace DarkHalf
} // End of namespace WW

#endif // WW_DARKHALF_DH_STATICDATA_H
