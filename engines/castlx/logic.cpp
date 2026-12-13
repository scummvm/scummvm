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

#include "castlx/castlx.h"
#include "common/system.h"

namespace Castlx {

/**
 * @brief Erase a message: copy its area from the clean F page to B and V
 */
void CastlxEngine::eraseMessage(DisplayStringQueue &entry) {
	if (!entry._rectHeight)
		return;

	opCOPYFB(entry._rectY, entry._rectX, entry._rectHeight, entry._rectWidth);
	opCOPYFV(entry._rectY, entry._rectX, entry._rectHeight, entry._rectWidth);
	entry._rectHeight = 0;
}

/**
 * @brief Erase the messages whose display time is over
 */
void CastlxEngine::resetDisplayStringList() {
	debugC(9, kDebugScript, "resetDisplayStringList");
	for (int i = 0; i < 5; ++i) {
		DisplayStringQueue &entry = _displayStringList[i];
		if (!entry._id)
			continue;

		DisplMessage *header = (DisplMessage *)entry._headerPtr;
		if (header && (uint16)_int8Counter3 <= header->_expiry)
			continue;

		if (header)
			header->_shownCount = 0;
		entry._id = 0;
		eraseMessage(entry);
	}
}

struct ObjectDescription {
	byte action;       // Action type, always 3 (examine)
	byte object;       // Inventory index
	byte width;        // Line length in characters
	const char *text;
};

static const char *const kObjectNames[] = {
	"GRAINE", // 0
	"FAUTEUIL", // 1
	"MARMITE", // 2
	"CASSEROLE", // 3
	"RECETTE", // 4
	"ECHELLE", // 5
	"BOUTEILLE", // 6
	"BOUTEILLE", // 7
	"VIBRO ANNELE", // 8
	"GRAND VIBRO", // 9
	"PILES", // 10
	"VIBRO REALISTE", // 11
	"LUBRIFIANT", // 12
	"VIBRO GONFLABLE", // 13
	"CORSET", // 14
	"PROTHESE", // 15
	"ENVELOPPE", // 16
	"TABLEAU", // 17
	"SERVIETTE", // 18
	"SELS DE BAIN", // 19
	"EPONGE", // 20
	"CLE EN FER", // 21
	"TIRE BOUCHON", // 22
	"LIVRE RECETTES", // 23
	"ALLUMETTES", // 24
	"AMPOULE", // 25
	"CLE VERROU", // 26
	"K7 VIDEO", // 27
	"GRAVILLONS", // 28
	"COUVERTS", // 29
	"BOUTEILLE BATEAU", // 30
	"BOUTEILLE BATEAU", // 31
	"DICTIONNAIRES", // 32
	"LIQUEUR DU PLAISIR", // 33
	"CHANDELIER", // 34
	"CENDRIER", // 35
	"CANARD", // 36
	"VASE", // 37
	"LOUPE", // 38
	"FEUILLE", // 39
	"CLE EN BRONZE", // 40
	"PARURE", // 41
	"PISTOLET", // 42
	"CHANDELIER A 5 BOUGIES", // 43
	"DISK BOMB'X", // 44
	"DISK DAL'X", // 45
	"COUPE", // 46
	"ESSENCE TEREBENTHINE", // 47
	"MESSAGE 1", // 48
	"MESSAGE 2", // 49
	"MESSAGE 3", // 50
	"MOUCHOIR", // 51
	"TOURNEVIS", // 52
	"PARFUM", // 53
	"PLAN", // 54
	"CLE COFFRE", // 55
	"TELECOMMANDE", // 56
	"VIBRO EN OR", // 57
	"CHIFFON", // 58
	"TROMBONE", // 59
	"CLE EN OR", // 60
	"TENUE EN DENTELLE", // 61
};

static const ObjectDescription kObjectDescriptions[] = {
	{ 3, 0x00, 30, "Si vos connaissances botaniques ne vous abusent pas, il s'agit de graines de Gingembre, un aphrodisiaque r\xE9put\xE9." }, // GRAINE
	{ 3, 0x17, 30, "Il s'agit d'un recueil culinaire de recettes orientales. Certaines pages sont manquantes. Le d\xE9tail de la recette et la liste des ingr\xE9""dients n'y figurent pas." }, // LIVRE RECETTES
	{ 3, 0x04, 30, "Vous d\xE9""chiffrez p\xE9niblement le texte. Mais voil\xE0 qui est int\xE9ressant : la recette de la soupe au gingembre. D'apr\xE8s l'auteur, ce mets est r\xE9put\xE9 pour ses vertus aphrodisiaques. Las, il manque la page suivante qui donne les ingr\xE9""dients. Peut-\xEAtre est-elle dans le livre?" }, // RECETTE
	{ 3, 0x18, 50, "Elle contient encore quelques allumettes." }, // ALLUMETTES
	{ 3, 0x01, 30, "Il s'agit d'un v\xE9ritable fauteuil Louis XVI." }, // FAUTEUIL
	{ 3, 0x02, 30, "C'est un mod\xE8le en fonte d'une capacit\xE9 de 6 \xE0 7 litres." }, // MARMITE
	{ 3, 0x18, 50, "Elle contient encore quelques allumettes." }, // ALLUMETTES
	{ 3, 0x05, 30, "D'une hauteur sup\xE9rieure \xE0 3m, cet objet risque de s'av\xE9rer utile. N'oubliez pas de faire attention au barreau qui semble pr\xE8t \xE0 casser..." }, // ECHELLE
	{ 3, 0x06, 30, "Cette bouteille contenait une photo de Ma\xEBva. Le clich\xE9 n'a pas r\xE9sist\xE9 au temps." }, // BOUTEILLE
	{ 3, 0x08, 30, "Vous imaginez ais\xE9ment l'utilisation de cet objet." }, // VIBRO ANNELE
	{ 3, 0x0B, 30, "Il s'agit d'un mod\xE8le $r\xE9""aliste \xE0 ventouse." }, // VIBRO REALISTE
	{ 3, 0x09, 30, "C'est un mod\xE8le classique de teinte argent\xE9""e." }, // GRAND VIBRO
	{ 3, 0x0A, 30, "Il s'agit de 2 piles de mod\xE8le R6 et de 1.5 Volt." }, // PILES
	{ 3, 0x0C, 50, "Il s'agit d'un gel gras lubrifiant." }, // LUBRIFIANT
	{ 3, 0x0D, 30, "Ce mod\xE8le comprend un dispositif de gonflage. Dernier cri!" }, // VIBRO GONFLABLE
	{ 3, 0x0F, 30, "Il s'agit du compagnon m\xE9""canique favori de la ch\xE2telaine. Il est fix\xE9 sur un support le mettant en valeur." }, // PROTHESE
	{ 3, 0x0E, 30, "Un ensemble en dentelle. En connaisseur, vous notez imm\xE9""diatement que le soutien-gorge est un 95 B." }, // CORSET
	{ 3, 0x3D, 50, "C'est un ensemble en soie noire." }, // TENUE EN DENTELLE
	{ 3, 0x10, 40, "Il s'agit d'une missive \xE9""crite par Ma\xEBva \xE0 l'attention de sa gouvernante:$$Irina, je ne retrouve plus mon ensemble en dentelle noir; L'avez-vous vu ou mis au nettoyage. Si vous le retrouvez, merci de le ranger dans l'armoire de l'autre chambre." }, // ENVELOPPE
	{ 3, 0x12, 30, "Cette serviette de bain porte l'initiale M." }, // SERVIETTE
	{ 3, 0x13, 30, "D\xE9lassants et relaxants, ils sont parfum\xE9s \xE0 la lavande et doivent teinter l'eau d'un bleu azur." }, // SELS DE BAIN
	{ 3, 0x14, 30, "C'est une v\xE9ritable $\xE9ponge synth\xE9tique !" }, // EPONGE
	{ 3, 0x19, 30, "C'est une ampoule de type halog\xE8ne mais qui semble avoir \xE9t\xE9 modifi\xE9""e artisanalement. Le filament est d'une \xE9paisseur inhabituelle." }, // AMPOULE
	{ 3, 0x1C, 30, "Cette poign\xE9""e de gravillons provient de l'all\xE9""e principale du jardin." }, // GRAVILLONS
	{ 3, 0x16, 30, "Utile si vous tombez sur une bonne bouteille." }, // TIRE BOUCHON
	{ 3, 0x1A, 30, "Cette cl\xE9 plate devrait certainement convenir \xE0 un verrou." }, // CLE VERROU
	{ 3, 0x1D, 50, "Ces couverts sont en argent massif." }, // COUVERTS
	{ 3, 0x20, 30, "Ces deux gros Roberts sont imposants. Si l'un est un classique dictionnaire de la langue fran\xE7""aise, l'autre est consacr\xE9 \xE0 la langue latine." }, // DICTIONNAIRES
	{ 3, 0x21, 30, "Liqueur du plaisir: Vous vous promettez d'y go\xFBter d\xE8s que Ma\xEBva sera retourn\xE9""e parmi nous." }, // LIQUEUR DU PLAISIR
	{ 3, 0x23, 30, "Ce cendrier est en onyx." }, // CENDRIER
	{ 3, 0x24, 30, "Il s'agit d'une poterie en terre cuite peint et d\xE9""cor\xE9 avec finesse." }, // CANARD
	{ 3, 0x29, 30, "La valeur de ce collier doit \xEAtre consid\xE9rable au vu de l'assortiment de diamants et autres pierres pr\xE9""cieuses qui l'ornent." }, // PARURE
	{ 3, 0x27, 30, "C'est une feuille de plante exotique. Sa senteur est d\xE9licieuse." }, // FEUILLE
	{ 3, 0x3B, 30, "C'est un objet anodin mais qui manque toujours quand on en a besoin!" }, // TROMBONE
	{ 3, 0x35, 30, "En provenance direct d'un grand parfumeur de Paris." }, // PARFUM
	{ 3, 0x3C, 40, "Sans doute pour ouvrir un meuble." }, // CLE EN OR
	{ 3, 0x28, 40, "Cette cl\xE9 permet d'ouvrir une des portes donnant sur le hall." }, // CLE EN BRONZE
	{ 3, 0x39, 30, "Son poids devait \xEAtre quelque peu handicapant." }, // VIBRO EN OR
	{ 3, 0x34, 40, "L'outil de base par excellence." }, // TOURNEVIS
	{ 3, 0x33, 30, "Ce mouchoir finement brod\xE9 porte la lettre M." }, // MOUCHOIR
	{ 3, 0x3A, 40, "C'est un chiffon \xE0 poussi\xE8re enduit d'un produit antistatique." }, // CHIFFON
	{ 3, 0x38, 30, "Cette t\xE9l\xE9""commande contr\xF4le le magn\xE9toscope et la t\xE9l\xE9." }, // TELECOMMANDE
	{ 3, 0x2C, 55, "Un autre jeu hilarant pour votre micro: 50 niveaux de jeu, 2 phases distinctes, ultra-convivial car jouable \xE0 4 simultan\xE9ment. Disponible aupr\xE8s de $M\xE9""diagogo, 210 rue du Faubourg St-Martin, 75010 Paris$contre 69F plus 15F de frais d'exp\xE9""dition.$N'oubliez pas de pr\xE9""ciser votre type d'ordinateur." }, // DISK BOMB'X
	{ 3, 0x2D, 55, "Encore un jeu d'action et de r\xE9""flexion coquin pour votre micro: 30 niveaux dont 15 en mode 2 joueurs. Reconstituez un puzzle dont les \xE9l\xE9ments sont \xE9parpill\xE9s dans un labyrinthe en 3D. Le puzzle prendra alors les traits d'une charmante jeune femme. Disponible aupr\xE8s de $M\xE9""diagogo, 210 rue du Faubourg St-Martin, 75010 Paris$contre 69F plus 15F de frais d'exp\xE9""dition.$N'oubliez pas de pr\xE9""ciser votre type d'ordinateur." }, // DISK DAL'X
	{ 3, 0x11, 30, "Il s'agit d'une peinture repr\xE9sentant deux amoureux enlac\xE9s. Quelle id\xE9""e d'avoir cach\xE9 ce tableau sous le lit." }, // TABLEAU
	{ 3, 0x2F, 50, "La bouteille de solvant est peu entam\xE9""e." }, // ESSENCE TEREBENTHINE
	{ 3, 0x1B, 60, "Elle comporte une \xE9tiquette \xE9""crite \xE0 la main: $            SEANCE PRIVEE No 3..." }, // K7 VIDEO
	{ 3, 0x2A, 32, "Il s'agit de vieux pistolets de collection." }, // PISTOLET
	{ 3, 0x26, 35, "Vous l'avez trouv\xE9""e dans la panoplie de Sherlock Holmes $de votre neveu!" }, // LOUPE
	{ 3, 0x2E, 35, "En cristal et finement cisel\xE9""e." }, // COUPE
};

// Index of the ladder in kObjectDescriptions: examining it sets kFlagLookLadder
static const int kLadderDescription = 7;

// Inventory slots on screen (Y, X): 6 on the first row, then 5 per row
static const int16 kInventorySlotPos[25][2] = {
	{  10,  93 }, {  10, 131 }, {  10, 169 }, {  10, 207 }, {  10, 245 }, {  10, 283 },
	{  86, 131 }, {  86, 169 }, {  86, 207 }, {  86, 245 }, {  86, 283 },
	{ 162, 131 }, { 162, 169 }, { 162, 207 }, { 162, 245 }, { 162, 283 },
	{ 238, 131 }, { 238, 169 }, { 238, 207 }, { 238, 245 }, { 238, 283 },
	{ 314, 169 }, { 314, 207 }, { 314, 245 }, { 314, 283 }
};

/**
 * @brief Inventory screen: click an object to open its action menu (use or examine). Right click or space to leave
 */
void CastlxEngine::handleInventory() {
	if (_kitchenDrawerOpen) {
		eraseAllMessages();
		return;
	}

	int savedCounter = _int8Counter3;
	_selectedObjectId = -1;
	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	memcpy(_inventorySavedPalette, _loadedPalette, 768);
	blackOutPalette();
	waitRetrace();
	eraseAllMessages();
	_selectedObjectFlags = 0;
	loadInventorySprites();
	cleanEvents();

	loadFullScreenImage("I90.IMG");
	_filename = "P90.PAL";
	opLOADPALETTE(219);
	drawInventoryObjects();
	switchSurfaceBuffers();
	opCOPYVB(0, 0, 400, 320);
	setPaletteFrom(_loadedPalette);

	while (!shouldQuit()) {
		waitRetrace();
		int object = getInventoryObjectAtMouse();
		if (object) {
			_selectedObjectId = object - 1;
			_hotspotName = kObjectNames[_selectedObjectId];
			_actionMenuMode = 1;
			displayMouseText(nullptr);
			_actionMenuMode = 0;
			break;
		}

		// Right button or space
		if ((_mouseButtonStatus & 2) || _keyPressed[0x39])
			break;
	}

	cleanEvents();
	waitRetrace();
	blackOutPalette();
	opCOPYFB(0, 0, 400, 320);
	opCOPYFV(0, 0, 400, 320);
	memcpy(_loadedPalette, _inventorySavedPalette, 768);
	if (_roomFileNumber == 4) {
		// Cellar: colors 0-218 at the current light level
		_paletteFctStart = 0;
		_paletteFctCounter = 219;
		setScaledPalette(_loadedPalette, _cellarLightLevel & 0x7FFF);
		_paletteFctStart = 219;
		_paletteFctCounter = 37;
		setScaledPalette(_loadedPalette + 219 * 3, 256);
	} else {
		setPaletteFrom(_loadedPalette);
	}

	if (_selectedObjectId != -1)
		examineInventoryObject(_selectedObjectId);

	_mouseButtonStatus = 0;
	_flagEnableHotspots = 0;
	unloadInventorySprites();
	_int8Counter3 = savedCounter;
}

/**
 * @brief Inventory sprites (S90.SPR) in bank 2, instead of the action menu icons
 */
void CastlxEngine::loadInventorySprites() {
	_savedSpriteBank2 = _spritePtr[1];
	_filename = "S90.SPR";
	_spritePtr[1] = loadFile(_filename);
}

/**
 * @brief Back to the action menu icons in bank 2. The original reloads the room sprites and S91.SPR
 */
void CastlxEngine::unloadInventorySprites() {
	delete[] _spritePtr[1];
	_spritePtr[1] = _savedSpriteBank2;
	_savedSpriteBank2 = nullptr;
}

/**
 * @brief Draw the carried objects on F, 25 at most: a frame per slot, then the object
 */
void CastlxEngine::drawInventoryObjects() {
	int slot = 0;
	for (int i = 0; i < ARRAYSIZE(_inventory) && slot < ARRAYSIZE(kInventorySlotPos); ++i) {
		if (!_inventory[i])
			continue;

		_blitOpaqueOnce = 1;
		opAFFSPRITEF(0x53 + slot, 2, 0, 0);
		_blitOpaqueOnce = 1;
		opAFFSPRITEF(0x15 + i, 2, kInventorySlotPos[slot][1], kInventorySlotPos[slot][0]);
		++slot;
	}
}

/**
 * @brief On a left click, find the carried object under the mouse
 * @return Its inventory index + 1, 0 if none
 */
int CastlxEngine::getInventoryObjectAtMouse() {
	if (!(_mouseButtonStatus & 1))
		return 0;

	int slot = 0;
	for (int i = 0; i < ARRAYSIZE(_inventory) && slot < ARRAYSIZE(kInventorySlotPos); ++i) {
		if (!_inventory[i])
			continue;

		int16 y = kInventorySlotPos[slot][0];
		int16 x = kInventorySlotPos[slot][1];
		if (_mousePosY >= y && _mousePosY < y + 72 && _mousePosX >= x && _mousePosX < x + 36) {
			cleanEvents();
			return i + 1;
		}
		++slot;
	}
	return 0;
}

/**
 * @brief Action chosen on an inventory object: a full screen picture for some of them, otherwise its description
 */
void CastlxEngine::examineInventoryObject(int objectId) {
	if (_messageType == 3) {
		int image = -1;
		if (objectId == 0x36)
			image = 0;
		else if (objectId == 0x1E || objectId == 0x1F)
			image = 9;
		else if (objectId >= 0x30 && objectId <= 0x32) {
			// The 3 parts of the message, then the whole message once they are all carried
			image = 1 + objectId - 0x30;
			if (_inventory[0x30] && _inventory[0x31] && _inventory[0x32])
				image = 7;
		}

		if (image >= 0) {
			showObjectImage(image);
			return;
		}
	}

	for (int i = 0; i < ARRAYSIZE(kObjectDescriptions); ++i) {
		const ObjectDescription &desc = kObjectDescriptions[i];
		if (desc.action != _messageType || desc.object != objectId)
			continue;

		if (i == kLadderDescription)
			_flags[kFlagLookLadder] = 1;

		showCenteredMessage(desc.width, desc.text, 0, 200);
		_int8Counter3 = 0;
		_keycode = 0;
		while (!_keycode && !_mouseButtonStatus && _int8Counter3 <= 3000 && !shouldQuit())
			waitRetrace();

		cleanEvents();
		// The original restores the band 130-270
		waitRetrace();
		opCOPYFV(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);
		opCOPYFB(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);
		return;
	}
}

/**
 * @brief Show I8x.IMG full screen until a key or a click (or about 3 minutes)
 */
void CastlxEngine::showObjectImage(int image) {
	waitSlowTicks(40);
	eraseAllMessages();
	memcpy(_inventorySavedPalette, _loadedPalette, 768);
	fadeToBlack();
	switchSurfaceBuffers();
	fillRect(_surfaceF, 0, 0, 400, 320, 0);
	loadFullScreenImage(Common::String::format("I8%d.IMG", image));
	switchSurfaceBuffers();
	fadeFromBlack(_loadedPalette);
	cleanEvents();

	int end = _int8Counter3 + 0x69E8;
	_keycode = 0;
	while (!_keycode && !_mouseButtonStatus && _int8Counter3 <= end && !shouldQuit())
		waitRetrace();

	fadeToBlack();
	waitRetrace();
	opCOPYFB(0, 0, 400, 320);
	opCOPYFV(0, 0, 400, 320);
	memcpy(_loadedPalette, _inventorySavedPalette, 768);
	fadeFromBlack(_loadedPalette);
}

void CastlxEngine::checkOpenInventory() {
	// Right button or space
	if ((_mouseButtonStatus & 2) || _keyPressed[0x39])
		handleInventory();
}

bool CastlxEngine::checkHotspot(int ax, int bx, int cx, int dx) {
	debugC(9, kDebugScript, "checkHotspot");
	// dx = Y, cx = X, ax = Y extent, bx = X extent. Upper bounds are exclusive
	_hotspotY = dx;
	_hotspotX = cx;
	_hotspotWidth = ax;
	_hotspotHeight = bx;
	_hotspotHit = 0;

	if (_mousePosY >= dx && _mousePosY < dx + ax && _mousePosX >= cx && _mousePosX < cx + bx)
		_hotspotHit = 1;

	return _hotspotHit;
}

bool CastlxEngine::setDisplayStringQueue(int16 di, int16 cx, int16 dx, Common::String message, DisplMessage *bp) {
	debugC(9, kDebugScript, "setDisplayStringQueue");
	for (int i = 0; i < 5; ++i) {
		if (!_displayStringList[i]._id) {
			_displayStringList[i]._id = di;
			_displayStringList[i]._posX = dx;
			_displayStringList[i]._posY = cx;
			_displayStringList[i]._message = message;
			_displayStringList[i]._headerPtr = bp;
			_displayStringList[i]._rectHeight = 0;
			_lastQueueSlot = i;
			return true;
		}
	}

	return false;
}

/**
 * @brief Pick a message position near the last checked hotspot, above or below it
 * @param width First byte of the message (its width), si in the original
 */
void CastlxEngine::pickMessagePosition(int16 width, int16 &y, int16 &x) {
	int16 top = _hotspotY;
	int16 bottom = top + _hotspotWidth; // _hotspotWidth holds the Y extent
	if (400 - bottom > top)
		y = bottom + 64;
	else
		y = 64;

	y += getRandom(128) - 64;
	y = CLIP<int16>(y, 0, 340);

	x = (8 + getRandom(320 - 5 * width - 16)) & 0xFFFC;
}

/**
 * @brief Message position: _msgPosY/_msgPosX, or a position near the hotspot when both are 0
 */
void CastlxEngine::getMessagePosition(DisplMessage *message, int16 &y, int16 &x) {
	y = _msgPosY;
	x = _msgPosX;
	if (!y && !x)
		pickMessagePosition(message->_width, y, x);
}

void CastlxEngine::addHotSpotLook(int16 ax, int16 bx, int16 cx, int16 dx, DisplMessage *message) {
	debugC(9, kDebugScript, "STUB - addHotSpotLook");
	if (!_flagEnableHotspots || (_selectedObjectFlags & 0x80))
		return;

	if (!checkHotspot(ax, bx, cx, dx))
		return;

	if (!(_flagEnableHotspots & 0x80)) {
		displayMouseText(message);
		_flagEnableHotspots = 0xFF;
		if (_messageType == -1) {
			_flagEnableHotspots = 0;
			return;
		}
	}

	if (_messageType != 3) // EXAMINER
		return;

	++message->_shownCount;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
		showMessage(message->_width, message->_detail, msgX, msgY);
		message->_expiry = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
	}
}

/**
 * @brief Hotspot for the "ACTIONNER" action: shows the message when it is chosen
 */
void CastlxEngine::addHotSpotUse(int16 ax, int16 bx, int16 cx, int16 dx, DisplMessage *message) {
	if (!_flagEnableHotspots || (_selectedObjectFlags & 0x80))
		return;

	if (!checkHotspot(ax, bx, cx, dx))
		return;

	if (!(_flagEnableHotspots & 0x80)) {
		displayMouseText(message);
		_flagEnableHotspots = 0xFF;
		if (_messageType == -1) {
			_flagEnableHotspots = 0;
			return;
		}
	}

	if (_messageType != 1) // ACTIONNER
		return;

	++message->_shownCount;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
		showMessage(message->_width, message->_detail, msgX, msgY);
		message->_expiry = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
	}
}

/**
 * @brief Hotspot for using the selected inventory object
 * @param slot Inventory slot of the object to use, nullptr for any object (0FFFFh in the original)
 */
void CastlxEngine::addHotSpotUseObjectOn(int16 ax, int16 bx, int16 cx, int16 dx, DisplMessage *message, byte *slot) {
	if (!_flagEnableHotspots || !(_selectedObjectFlags & 0x80))
		return;

	if (slot) {
		// The object must be carried, and be the selected one (_anyObjectSlot is not tied to an object)
		if (!*slot)
			return;
		if (slot != &_anyObjectSlot && (slot - _inventory) != (_selectedObjectId & 0xFF))
			return;
	}

	if (!checkHotspot(ax, bx, cx, dx))
		return;

	cleanEvents();
	eraseMouseCursor();
	++message->_shownCount;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
		showMessage(message->_width, message->_detail, msgX, msgY);
		message->_expiry = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
		_selectedObjectFlags = 0;
	}
}

void CastlxEngine::displayExit(int ax, int bx, int cx, int dx, byte scancode, DisplMessage *message) {
	debugC(9, kDebugScript, "STUB - displayExit");

	if (scancode && _keyPressed[scancode]) {
		eraseAllMessages();
		cleanEvents();
		++message->_shownCount;
		int16 msgY, msgX;
		getMessagePosition(message, msgY, msgX);

		if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
			showMessage(message->_width, message->_detail, msgX, msgY);
			message->_expiry = _messageDuration + _int8Counter3;
		}
		return;
	}

	if (!_flagEnableHotspots || (_selectedObjectFlags & 0x80))
		return;

	if (!checkHotspot(ax, bx, cx, dx))
		return;

	if (!(_flagEnableHotspots & 0x80)) {
		displayMouseText(message);
		_flagEnableHotspots = 0xFF;
		if (_messageType == -1) {
			_flagEnableHotspots = 0;
			return;
		}
	}

	if (_messageType != 2) // ALLER VERS
		return;

	++message->_shownCount;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
		showMessage(message->_width, message->_detail, msgX, msgY);
		message->_expiry = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
	}
}

int CastlxEngine::countInventoryObjects() const {
	int count = 0;
	for (int i = 0; i < 62; ++i) {
		if (_inventory[i])
			++count;
	}
	return count;
}

/**
 * @brief Hotspot for the "PRENDRE" action
 * @param inventory Inventory slot of the object, or nullptr when nothing goes in the inventory
 */
void CastlxEngine::addHotSpotTake(int ax, int bx, int cx, int dx, DisplMessage *message, byte *inventory) {
	if (!_flagEnableHotspots || (_selectedObjectFlags & 0x80))
		return;

	// Already taken, or thrown in the trash bin
	if (inventory && (*inventory || _trashbin[inventory - _inventory]))
		return;

	if (!checkHotspot(ax, bx, cx, dx))
		return;

	if (!(_flagEnableHotspots & 0x80)) {
		displayMouseText(message);
		_flagEnableHotspots = 0xFF;
		if (_messageType == -1) {
			_flagEnableHotspots = 0;
			return;
		}
	}

	if (_messageType != 0) // PRENDRE
		return;

	if (inventory) {
		if (countInventoryObjects() >= 15) {
			eraseAllMessages();
			displayInfoMessage(&_txtTooManyObjects, 60, 190);
			_flagEnableHotspots = 0;
			return;
		}
		*inventory = 1;
	}

	++message->_shownCount;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
		showMessage(message->_width, message->_detail, msgX, msgY);
		message->_expiry = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
	}
}

/**
 * @brief An action chosen in the menu that no hotspot handled shows a default message
 */
void CastlxEngine::showDefaultActionMessage() {
	if (_flagEnableHotspots & 0x80) {
		switch (_messageType) {
		case 0:
			showMessageNearHotspot(&_txtCannotTake);
			break;
		case 1:
			showMessageNearHotspot(&_txtNoEffect);
			break;
		case 2:
			showMessageNearHotspot(&_txtCannotGo);
			break;
		case 3:
			showMessageNearHotspot(&_txtNothingToSee);
			break;
		default:
			break;
		}
	}
	_mouseButtonStatus = 0;
}

void CastlxEngine::setBackgroundHotspot() {
	debugC(9, kDebugScript, "setBackgroundHotspot");
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(400, 320, 0, 0, &_txtNothingHappens, nullptr);
}

static const char *const kActionNotAvailable = "Action non disponible";

static const char *const kActionNames[3][7] = {
	{ "PRENDRE", "ACTIONNER", "ALLER VERS", "EXAMINER", "INVENTAIRE", "OPTIONS", "" },
	{ kActionNotAvailable, kActionNotAvailable, "UTILISER", "EXAMINER", kActionNotAvailable, kActionNotAvailable, "" },
	{ "PRENDRE", kActionNotAvailable, kActionNotAvailable, "EXAMINER", kActionNotAvailable, kActionNotAvailable, "" }
};

// Icons in sprite bank 2 (S91.SPR)
static const int16 kActionIconIds[3][6] = {
	{ 0, 3, 18, 9, 12, 15 },
	{ 0, 3, 6, 9, 12, 15 },
	{ 0, 3, 6, 9, 12, 15 }
};

/**
 * @brief Action box under the mouse
 * @param hovered Set to the box index (0-5), 6 if none
 * @return Box number + 1 if clicked with the left button and allowed in this mode, else 0
 */
int CastlxEngine::getNewMessageType(int &hovered) {
	int16 y = _actionMenuY + 41;
	int16 x = _actionMenuX + 9;
	for (_hoveredActionBox = 1; _hoveredActionBox < 7; ++_hoveredActionBox, x += 40) {
		if (_mousePosY >= y && _mousePosY < y + 72 && _mousePosX >= x && _mousePosX < x + 40)
			break;
	}

	_selectedObjectFlags = 0;
	if (_hoveredActionBox == 7) {
		hovered = 6;
		return 0;
	}

	hovered = _hoveredActionBox - 1;
	int clicked = (_mouseButtonStatus & 1) ? _hoveredActionBox : 0;

	if (_actionMenuMode == 1 && (clicked == 1 || clicked == 2 || clicked == 5 || clicked == 6))
		clicked = 0;
	else if (_actionMenuMode == 2 && (clicked == 2 || clicked == 3 || clicked == 5 || clicked == 6))
		clicked = 0;

	if (_actionMenuMode && clicked == 3)
		_selectedObjectFlags = 0x82;

	return clicked;
}

/**
 * @brief Action name (and hotspot name) above the icons
 */
void CastlxEngine::displayActionString() {
	if (_messageType >= 0 && _messageType != _lastActionShown) {
		_blitOpaqueOnce = 1;
		drawPanelV(_actionMenuY + 10, 4, 16, 312);

		Common::String action = kActionNames[_actionMenuMode][_messageType];
		Common::String text = action;
		if (action == "UTILISER") {
			if (_messageType < 4)
				text += " " + _hotspotName;
			if (_actionMenuMode == 1 && _messageType == 2)
				text += " SUR";
		} else if (_messageType < 4) {
			bool notAvailable = (_actionMenuMode == 1 && _messageType <= 1) || (_actionMenuMode == 2 && (_messageType == 1 || _messageType == 2));
			if (!notAvailable)
				text += " " + _hotspotName;
		}

		drawCenteredTextV(text, _actionMenuY + 15);
	}

	if (_messageType == 6)
		_messageType = -1;
}

/**
 * @brief Action menu, opened when a hotspot is clicked
 * @note Moving the menu with the up/down arrows is not implemented yet
 */
void CastlxEngine::displayMouseText(DisplMessage *message) {
	debugC(5, kDebugScript, "displayMouseText %s", message ? message->_menuName.c_str() : "");
	int savedFlag = _flagEnableHotspots;
	if (message)
		_hotspotName = message->_menuName;

	_lastActionShown = -1;
	int savedCounter = _int8Counter3;
	waitRetrace();
	eraseAllMessages();

	int16 savedX, savedY;
	bool moved;
	do {
		moved = false;
		do {
			waitRetrace();
		} while (_mouseButtonStatus && !shouldQuit());

		savedX = _mousePosX;
		savedY = _mousePosY;

		waitRetrace();
		_blitOpaqueOnce = 1;
		drawPanelV(_actionMenuY + 34, _actionMenuX, 86, 260);
		waitRetrace();
		displayActionString();

		for (int i = 0; i < 6; ++i) {
			_blitOpaqueOnce = 1;
			setSpriteCtrlAndBlitOnSurfaceV(kActionIconIds[_actionMenuMode][i], 2, _actionMenuX + 14 + 40 * i, _actionMenuY + 45);
		}

		if (_messageType >= 0)
			drawFrameV(_actionMenuY + 41, _actionMenuX + 40 * _messageType + 10, 72, 39);

		opCOPYVB(0, 0, 400, 320);

		setMouseMinMax(_actionMenuX + 34, _actionMenuY + 42, 506, 68);
		int16 mouseX = (_messageType < 0) ? 320 : (_messageType * 40 + 60) * 2;
		setMousePosition(mouseX + _actionMenuX - 30, (_actionMenuY + 77) >> 1);
		cleanEvents();

		for (;;) {
			waitRetrace();
			if (shouldQuit())
				return;

			int hovered;
			int clicked = getNewMessageType(hovered);
			if (hovered != _messageType) {
				_messageType = hovered;
				displayActionString();
			}

			if (clicked) {
				_messageType = clicked - 1;
				break;
			}

			if (_keyPressed[0x48] || _keyPressed[0x50]) {
				// Up/Down: the menu can be moved, except while an object is selected
				if (_actionMenuMode != 0)
					continue;
				moveActionMenu();
				_messageType = -1;
				_mousePosX = savedX;
				_mousePosY = savedY;
				setMousePosition(savedX * 2, savedY >> 1);
				moved = true;
				break;
			}

			if ((_mouseButtonStatus & 2) || _keyPressed[0x39]) {
				_messageType = -1;
				break;
			}
		}
	} while (moved && !shouldQuit());

	setMouseMinMax(0, 0, 629, 399);
	if (_actionMenuMode == 0 && (_kitchenDrawerOpen || _messageType != 4)) {
		// Erase the menu: the clean page becomes visible, then is copied back on the other one
		switchSurfaceBuffers();
		waitRetrace();
		opCOPYVF(_actionMenuY + 10, 4, 16, 312);
		waitRetrace();
		opCOPYVF(_actionMenuY + 34, _actionMenuX, 86, 260);
		opCOPYVB(_actionMenuY + 10, 4, 16, 312);
		waitRetrace();
		opCOPYVB(_actionMenuY + 34, _actionMenuX, 86, 260);
		switchSurfaceBuffers();
	}

	cleanEvents();
	_mousePosY = savedY;
	_mousePosX = savedX;
	setMousePosition(savedX * 2, savedY >> 1);
	_int8Counter3 = savedCounter;

	if (_messageType == 4) {
		_messageType = -1;
		if (!_kitchenDrawerOpen) {
			blackOutPalette();
			waitRetrace();
			opCOPYFB(_actionMenuY + 10, 4, 16, 312);
			opCOPYFV(_actionMenuY + 10, 4, 16, 312);
			waitRetrace();
			opCOPYFB(_actionMenuY + 34, _actionMenuX, 86, 260);
			opCOPYFV(_actionMenuY + 34, _actionMenuX, 86, 260);
			handleInventory();
			_messageType = -1;
		}
	}

	_flagEnableHotspots = savedFlag;

	if (_messageType == 5) {
		int counter = _int8Counter3;
		handleOptionsMenu();
		if (_roomChanged)
			return; // A game was loaded or restarted
		_int8Counter3 = counter;
		_messageType = -1;
	}
}

/**
 * @brief Up/Down arrows in the action menu: the menu is erased and a frame shows where it will go.
 * The arrows move the frame one line at a time (the mouse is ignored) until both are released.
 */
void CastlxEngine::moveActionMenu() {
	do {
		waitRetrace();
		opREADMOUSE(nullptr);
	} while (_mouseButtonStatus && !shouldQuit());

	setMouseMinMax(0, 90, 629, 249);
	waitRetrace();
	opCOPYFB(_actionMenuY + 10, 4, 16, 312);
	opCOPYFV(_actionMenuY + 10, 4, 16, 312);
	waitRetrace();
	opCOPYFB(_actionMenuY + 34, _actionMenuX, 86, 260);
	opCOPYFV(_actionMenuY + 34, _actionMenuX, 86, 260);
	setMousePosition(160, (_actionMenuY + 34 + 43) >> 1);

	do {
		// The mouse is ignored: only the arrows move the frame
		int16 x = _mousePosX;
		int16 y = _mousePosY;
		waitRetrace();
		opREADMOUSE(nullptr);
		_mousePosX = x;
		_mousePosY = y;

		if (_keyPressed[0x48]) {
			--_mousePosY;
			if (_mousePosY < 90)
				_mousePosY = 90;
		}
		if (_keyPressed[0x50]) {
			++_mousePosY;
			if (_mousePosY > 324)
				_mousePosY = 324;
		}

		eraseMenuMoveGuides();
		_actionMenuY = _mousePosY - 34 - 43;
		drawHorLine(_surfaceV, _actionMenuY + 34, _actionMenuX + 1, 258, 0xFF);
		drawHorLine(_surfaceV, _actionMenuY + 119, _actionMenuX + 1, 258, 0xFF);
		drawVertLine(_surfaceV, _actionMenuY + 35, _actionMenuX, 84, 0xFF);
		drawVertLine(_surfaceV, _actionMenuY + 35, _actionMenuX + 259, 84, 0xFF);
	} while ((_keyPressed[0x48] || _keyPressed[0x50]) && !shouldQuit());

	cleanEvents();
	eraseMenuMoveGuides();
}

/**
 * @brief Remove the frame of moveActionMenu, from the copy of the screen in B
 */
void CastlxEngine::eraseMenuMoveGuides() {
	opCOPYBV(_actionMenuY + 34, 30, 1, 260);
	opCOPYBV(_actionMenuY + 119, 30, 1, 260);
	opCOPYBV(_actionMenuY + 34, 30, 86, 4);
	opCOPYBV(_actionMenuY + 34, 286, 86, 4);
}

/**
 * @brief Options menu: 1 loads a game, 2 saves the game, 3 starts a new game.
 * The original uses a single save file, CASTLX.BKP: the ScummVM save and load dialogs replace it
 */
/**
 * @brief Improvement: the Options menu lines can be clicked, for platforms without a keyboard
 * @return 1 to 3 for the line under the mouse, 0 when the click is elsewhere
 */
int CastlxEngine::getOptionsMenuClick() {
	const DisplMessage *lines[3] = { &_txtOptionLoad, &_txtOptionSave, &_txtOptionNewGame };
	for (int i = 0; i < 5; ++i) {
		const DisplayStringQueue &entry = _displayStringList[i];
		if (!entry._id)
			continue;

		for (int choice = 0; choice < 3; ++choice) {
			if (entry._headerPtr != lines[choice])
				continue;

			if (_mousePosX >= entry._rectX && _mousePosX < entry._rectX + entry._rectWidth
			 && _mousePosY >= entry._rectY && _mousePosY < entry._rectY + entry._rectHeight)
				return choice + 1;
		}
	}
	return 0;
}

void CastlxEngine::handleOptionsMenu() {
	// Kept for the thumbnail of a savegame made from this menu, which shows the room without the menu
	_menuScreenCopy.copyFrom(*_surfaceV);
	memcpy(_menuPaletteCopy, _currentPalette, 768);

	for (;;) {
		stopMusic();
		_blendingCol1[0] = 200;
		_blendingCol1[1] = 0;
		_blendingCol1[2] = 0;
		createTransparencyMapping();

		// The title is drawn with its frame, straight on the visible page
		Graphics::Surface *savedF = _surfaceF;
		_surfaceF = _surfaceV;
		++_displayMessageRect;
		displayInfoMessage(&_txtOptions, 54, 110);
		_displayMessageRect = 0;
		_blendingCol1[0] = 0;
		_blendingCol1[1] = 0;
		_blendingCol1[2] = 200;
		createTransparencyMapping();
		displayInfoMessage(&_txtOptionLoad, 50, 150);
		displayInfoMessage(&_txtOptionSave, 50, 188);
		displayInfoMessage(&_txtOptionNewGame, 96, 226);
		_surfaceF = savedF;

		cleanEvents();
		int endTime = _int8Counter3 + 1500;
		_keycode = 0;
		int choice = 0;
		while (!shouldQuit()) {
			waitRetrace();
			if (_keyPressed[0x02] || _keyPressed[0x4F])
				choice = 1;
			else if (_keyPressed[0x03] || _keyPressed[0x50])
				choice = 2;
			else if (_keyPressed[0x04] || _keyPressed[0x51])
				choice = 3;
			else if (_mouseButtonStatus & 1)
				choice = getOptionsMenuClick();
			if (choice || _keycode || _mouseButtonStatus || _int8Counter3 > endTime)
				break;
		}

		eraseAllMessages();

		if (choice == 1) {
			// The original resets the game state before reading CASTLX.BKP and shows the menu again when the
			// file is missing, keeping the reset state. Here a cancelled dialog changes nothing
			if (!loadGameDialog() || _pendingRoom == -1)
				continue;

			++_displayMessageRect;
			displayInfoMessage(&_txtGameLoaded, 64, 180);
			_displayMessageRect = 0;
			_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
			createTransparencyMapping();
			waitForClick();
			cleanEvents();
			int room = _pendingRoom;
			_pendingRoom = -1;
			_menuScreenCopy.free();
			goRoom(room);
			return;
		}

		if (choice == 2 && saveGameDialog()) {
			++_displayMessageRect;
			displayInfoMessage(&_txtGameSaved, 64, 180);
			_displayMessageRect = 0;
			cleanEvents();
			waitForInput();
			eraseAllMessages();
		}

		_menuScreenCopy.free();
		if (choice == 3) {
			cleanEvents();
			restartGame();
			return;
		}

		_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
		createTransparencyMapping();
		cleanEvents();
		return;
	}
}

void CastlxEngine::displayInfoMessage(DisplMessage *info, uint16 cx, uint16 dx) {
	if (info->_shownCount)
		return;

	++(info->_shownCount);
	if (setDisplayStringQueue(info->_shownCount, cx, dx, info->_detail, info)) {
		showMessage(info->_width, info->_detail, cx, dx);
		info->_expiry = _messageDuration + _int8Counter3;
	}
}

/**
 * @brief Remove an info message from the screen before its time is over
 */
void CastlxEngine::hideInfoMessage(DisplMessage *info) {
	if (!info->_shownCount)
		return;

	info->_shownCount = 0;
	// Original bug fixed: the original only scans the first 4 of the 5 slots
	for (int i = 0; i < 5; ++i) {
		DisplayStringQueue &entry = _displayStringList[i];
		if (entry._id && entry._headerPtr == info) {
			entry._id = 0;
			eraseMessage(entry);
			return;
		}
	}
}

/**
 * @brief Show a message near the last checked hotspot, unless it is already shown
 */
void CastlxEngine::showMessageNearHotspot(DisplMessage *message) {
	if (message->_shownCount)
		return;

	++message->_shownCount;
	int16 msgY, msgX;
	pickMessagePosition(message->_width, msgY, msgX);
	if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
		showMessage(message->_width, message->_detail, msgX, msgY);
		message->_expiry = _int8Counter3 + _messageDuration;
	}
}

bool CastlxEngine::isMessageDisplayed() const {
	for (int i = 0; i < 5; ++i) {
		if (_displayStringList[i]._id)
			return true;
	}
	return false;
}

/**
 * @brief Wait for a mouse button or a key
 */
void CastlxEngine::waitForInput() {
	while (!shouldQuit()) {
		waitRetrace();
		if (_mouseButtonStatus || isAnyKeyPressed())
			return;
	}
}

/**
 * @brief cleanEvents, waits for a click or a key, then erases all the messages
 */
void CastlxEngine::waitForClick() {
	cleanEvents();
	waitForInput();
	// The original has no return here and falls through into eraseAllMessages
	eraseAllMessages();
}

/**
 * @brief Erase all the displayed messages, then clear the queue and the dirty rectangle
 */
void CastlxEngine::eraseAllMessages() {
	waitRetrace();
	for (int i = 0; i < 5; ++i) {
		DisplayStringQueue &entry = _displayStringList[i];
		if (!entry._id)
			continue;

		DisplMessage *header = (DisplMessage *)entry._headerPtr;
		if (header)
			header->_shownCount = 0;
		entry._id = 0;
		eraseMessage(entry);
	}

	clearDirtyRect();
}

/**
 * @brief Go to room number, after closing current room
 * @param id - Room number
*/
/**
 * @brief Load another room script. The original jumps back to the interpreter loop, dropping the native call stack
 */
void CastlxEngine::goRoom(int id) {
	stopMusic();
	loadGst(id);
	cleanEvents();
	_int8Counter3 = 0;
	_roomChanged = true;
}

void CastlxEngine::loadBackgroundAndSprites() {
	opOTEPALETTE(0, 256);
	_filename = Common::String::format("I%02d.IMG", _roomFileNumber);
	opLOADIMG();
	opCOPYFV(0, 0, 400, 320);
	opRAZSPR(1);
	_filename = Common::String::format("S%02d.SPR", _roomFileNumber);
	opLOADSPR(1);
	opRAZSPR(2);
	_filename = "S91.SPR"; // inventory sprites?
	opLOADSPR(2);
	_filename = "P90.PAL";
	opLOADPALETTE(219);
	for (int i = 0; i < 3; ++i)
		_loadedPalette[i] = 0;

	opCOPYFV(0, 0, 400, 320);
}

/**
 * @brief Common end of the room initializations: fade in, transparency mapping, copy the screen to B and F
 * @param fadeIn - false in the cellar, which sets its own light level
 */
void CastlxEngine::initRoomCommon(bool fadeIn) {
	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	if (fadeIn)
		fadeFromBlack(_loadedPalette);

	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
	opTRANSPARENCE(nullptr);
	opCOPYVB(0, 0, 400, 320);
	opCOPYVF(0, 0, 400, 320);
	_int8Counter3 = 0;
}


/**
 * @brief The palette fades to red and grey, then the game restarts
 */
void CastlxEngine::gameOver() {
	playSoundEffect(15);
	fadeToRedPalette();
	waitForClick();
	restartGame();
}

/**
 * @brief Clear the game state, melt the screen and go back to the first room
 */
void CastlxEngine::restartGame() {
	resetGameState();
	screenMelt();
	if (!_meltDrip)
		waitSlowTicks(30);
	goRoom(0);
}

/**
 * @brief The picture slides away column by column, each one at a random speed, until the screen is black.
 * Two effects alternate: a plain wipe, and a dripping one that leaves pixels behind
 */
void CastlxEngine::screenMelt() {
	int16 heights[320];
	for (int i = 0; i < 320; ++i)
		heights[i] = 400;
	opCOPYVF(0, 0, 400, 320);

	int finished;
	do {
		_int8Counter3 = 0;
		finished = 0;
		// Same order as the original: plane by plane, then byte by byte in each plane
		for (int i = 0; i < 320; ++i) {
			int x = (i % 80) * 4 + i / 80;
			int speed = getRandom(1) + 1;
			int row = 400 - heights[i];
			heights[i] -= speed;
			if (heights[i] < 0) {
				heights[i] = 0;
				++finished;
				continue;
			}

			int count = speed + 1;
			if (_meltDrip) {
				memset(_surfaceV->getBasePtr(x * 2, 0), 0, 2);
				row = 400 - heights[i];
				count -= (getRandom(15) & 1) + 1;
			}
			for (; count > 0 && row < 400; --count, ++row)
				memset(_surfaceV->getBasePtr(x * 2, row), 0, 2);
		}

		while (_int8Counter3 <= 1 && !shouldQuit())
			waitRetrace();
	} while (finished != 320 && !shouldQuit());

	_meltDrip = !_meltDrip;
}

/**
 * @brief Clear the game flags, the inventory, the trash bin and the script variables
 */
void CastlxEngine::resetGameState() {
	memset(_flags, 0, sizeof(_flags));
	memset(_inventory, 0, sizeof(_inventory));
	memset(_trashbin, 0, sizeof(_trashbin));
	++_inventory[0x26];
	for (int i = 0; i < 16; ++i)
		_defineArray[i]._value = 0;
}

/**
 * @brief Wait for a number of ticks (145.65 Hz), or until a key or a mouse button is pressed
 */
void CastlxEngine::waitTicksOrInput(int ticks) {
	cleanEvents();
	_keycode = 0;
	int end = _int8Counter3 + ticks;
	while (!shouldQuit()) {
		waitRetrace();
		opREADMOUSE(nullptr);
		if (_keycode || _mouseButtonStatus || _int8Counter3 > end)
			break;
	}
}

/**
 * @brief Wait until the displayed messages expire, or a key or a mouse button is pressed
 */
void CastlxEngine::waitMessageOrInput() {
	while (!shouldQuit()) {
		waitRetrace();
		resetDisplayStringList();
		if (!isMessageDisplayed())
			break;
		opREADMOUSE(nullptr);
		if (_keycode || _mouseButtonStatus)
			break;
	}
	cleanEvents();
}

static const int kTrashBinSlots = 40;

/**
 * @brief Trash bin screen, over the darkened room: click an object to take it back or examine it. Right click or space to leave
 */
void CastlxEngine::handleTrashBin() {
	if (!countTrashBinObjects()) {
		eraseAllMessages();
		displayInfoMessage(&_r03InfoTrashBinEmpty, 110, 195);
		return;
	}

	_paletteFctStart = 0;
	_paletteFctCounter = 219;
	setScaledPalette(_loadedPalette, 0x80);
	waitRetrace();
	eraseAllMessages();
	_selectedObjectFlags = 0;
	loadInventorySprites();
	drawTrashBinObjects();
	switchSurfaceBuffers();
	opCOPYVB(0, 0, 400, 320);
	cleanEvents();

	int object = -1;
	while (!shouldQuit()) {
		waitRetrace();
		int clicked = getTrashBinObjectAtMouse();
		if (clicked) {
			object = clicked - 1;
			_hotspotName = kObjectNames[object];
			_actionMenuMode = 2;
			displayMouseText(nullptr);
			_actionMenuMode = 0;
			break;
		}

		// Right button or space
		if (_mouseButtonStatus & 2)
			break;
		if (_keyPressed[0x39]) {
			_mouseButtonStatus = 2;
			break;
		}
	}

	int buttons = _mouseButtonStatus;
	cleanEvents();
	blackOutPalette();
	opCOPYFB(0, 0, 400, 320);
	opCOPYFV(0, 0, 400, 320);
	unloadInventorySprites();
	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	setPaletteFrom(_loadedPalette);

	if (!(buttons & 2) && object != -1) {
		if (_messageType == 0) { // PRENDRE
			cleanEvents();
			waitRetrace();
			opCOPYFB(130, 0, 140, 320);
			opCOPYFV(130, 0, 140, 320);
			if (countInventoryObjects() < 15) {
				_trashbin[object] = 0;
				_inventory[object] = 1;
			} else {
				displayInfoMessage(&_txtTooManyObjects, 60, 190);
			}
		} else {
			examineInventoryObject(object);
		}
	}

	_mouseButtonStatus = 0;
	_flagEnableHotspots = 0;
}

/**
 * @brief Draw the objects of the trash bin on F, in 5 rows of 8
 */
void CastlxEngine::drawTrashBinObjects() {
	int slot = 0;
	for (int i = 0; i < ARRAYSIZE(_trashbin) && slot < kTrashBinSlots; ++i) {
		if (!_trashbin[i])
			continue;

		_blitOpaqueOnce = 1;
		opAFFSPRITEF(0x15 + i, 2, 4 + 40 * (slot % 8), 8 + 80 * (slot / 8));
		++slot;
	}
}

/**
 * @brief Trash bin object under a left click
 * @return Object index + 1, or 0
 */
int CastlxEngine::getTrashBinObjectAtMouse() {
	if (!(_mouseButtonStatus & 1))
		return 0;

	int slot = 0;
	for (int i = 0; i < ARRAYSIZE(_trashbin); ++i) {
		if (!_trashbin[i])
			continue;

		int16 y = 8 + 80 * (slot / 8) + 8;
		int16 x = 4 + 40 * (slot % 8) + 4;
		if (_mousePosY >= y && _mousePosY < y + 64 && _mousePosX >= x && _mousePosX < x + 32) {
			cleanEvents();
			return i + 1;
		}
		++slot;
	}
	return 0;
}

int CastlxEngine::countTrashBinObjects() const {
	int count = 0;
	for (int i = 0; i < ARRAYSIZE(_trashbin); ++i) {
		if (_trashbin[i])
			++count;
	}
	return count;
}


void CastlxEngine::initHardcodedLogic() {
	_hardcodedLogic[0] = &CastlxEngine::hlInit;
	_hardcodedLogic[1] = &CastlxEngine::hlGate;
	_hardcodedLogic[2] = &CastlxEngine::hlHall;
	_hardcodedLogic[3] = &CastlxEngine::hlKitchen;
	_hardcodedLogic[4] = &CastlxEngine::hlCellar;
	_hardcodedLogic[5] = &CastlxEngine::hlDiningRoom;
	_hardcodedLogic[6] = &CastlxEngine::hlLivingRoom;
	_hardcodedLogic[7] = &CastlxEngine::hlDungeon;
	_hardcodedLogic[8] = &CastlxEngine::hlLibrary;
	_hardcodedLogic[9] = &CastlxEngine::hlMaevaRoom;
	_hardcodedLogic[10] = &CastlxEngine::hlBathroom;
	_hardcodedLogic[11] = &CastlxEngine::hlBedroom1;
	_hardcodedLogic[12] = &CastlxEngine::hlBedroom2;
	_hardcodedLogic[13] = &CastlxEngine::hlAttic;
}

void CastlxEngine::checkExit() {
	debugC(9, kDebugScan, "checkExit");
	pollInput();

	// Ctrl-C quits. The original also reboots on Ctrl-Alt-Del, not reproduced.
	if (_keyPressed[0x1D] && _keyPressed[0x2E])
		quitGame();
}

/**
 * @brief P pauses the game until another key is pressed. The timer is restored afterwards
 */
void CastlxEngine::handlePauseKey() {
	if (!_keyPressed[0x19])
		return;

	int savedCounter = _int8Counter3;
	cleanEvents();
	while (!shouldQuit()) {
		waitRetrace();
		if (isAnyKeyPressed() && !_keyPressed[0x19])
			break;
	}
	_int8Counter3 = savedCounter;
}

void CastlxEngine::setDisplayStringQueueIdTo0() {
	for (int i = 0; i < 5; ++i)
		_displayStringList[i]._id = 0;
}

} // End of namespace Castlx
