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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/statusbar.h"
#include "ngi/adv/barmalei2000/stagetools.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kLibraryScene = 429,
	kStatusScene = 965
};

// Project_getSceneById(429) and Scene_getAniById
AniObject *libraryAni(Game &game, int id) {
	Scene *library = game.sceneById(kLibraryScene);

	return library ? library->aniById(id, 0) : nullptr;
}

// MessageQueue_next of a queue of the library scene
void startLibraryQueue(Game &game, int queueId) {
	runQueue(libraryQueue(game, queueId));
}

// the queue of the library scene for the hero runs on it, the held item goes
void playOnHero(Game &game, int queueId, bool deep, int commandZ, int commandIndex) {
	MessageQueue *queue = copyQueueFor(game.sceneById(kLibraryScene), queueId, deep, game._hero->_id & 0xFFFF, 0);

	if (commandIndex >= 0)
		setCommandZ(queue, commandIndex, commandZ);

	queueOn(game._hero, queue);
	game._statusBar->_inventory->dropHeld(true);
}

// the scenes in which the held items 3918 and 3922 do nothing
bool noHeldItemScene(int sceneId) {
	switch (sceneId) {
	case 183:
	case 2886:
	case 2887:
	case 2917:
	case 3242:
	case 3290:
	case 3403:
		return true;

	default:
		return false;
	}
}

// the flower (2258) is sent by the queue 830 or 831 from the hero
void sendFlower(Game &game, int queueId, int dx) {
	AniObject *flower = aniOf(game, 2258);
	AniObject *hero = game._hero;
	const int x = hero->pivotX() + dx;
	const int y = hero->pivotY() - 60;
	MessageQueue *queue = libraryQueue(game, queueId);

	setCommandPos(queue, 0, x, y);

	// crash guard: the original takes the animation without a test
	if (flower)
		Ani::queueMessageQueue(flower, queue);
	else
		delete queue;

	stageVars()._boyBusy = true;
	stageVars()._flowerState = 1;
}

// the animation 2018 goes to the hero (the label that all the pick up movements share)
void placeItem2018(Game &game, int movementId) {
	AniObject *hero = game._hero;
	AniObject *item = aniOrLibrary(game, 2018);
	const int x = hero->pivotX();
	const int y = hero->pivotY();
	const int itemX = movementId == 1988 ? x + 32 : x - 31;

	// crash guard: the original takes the animation without a test
	if (!item)
		return;

	Ani::queueMessageQueue(item, nullptr);
	item->_z = 46;
	Ani::setStaticsAt(item, itemX, y + 52, 4311, 0);
}

} // End of anonymous namespace

StageVars &stageVars() {
	static StageVars vars;

	return vars;
}

AniObject *aniOf(Game &game, int id, int copy) {
	return game._scene ? game._scene->aniById(id, copy) : nullptr;
}

AniObject *aniOrLibrary(Game &game, int id) {
	AniObject *ani = aniOf(game, id);

	if (ani)
		return ani;

	ani = libraryAni(game, id);

	// crash guard: the original takes the animation without a test
	if (ani && game._scene)
		game._scene->enterAni(ani, true);

	return ani;
}

MessageQueue *libraryQueue(Game &game, int queueId, bool deep) {
	return copyQueue(game.sceneById(kLibraryScene), queueId, deep ? 1 : 0);
}

void setCommandPos(MessageQueue *queue, int index, int x, int y) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	// crash guard: the original takes the command without a test
	if (command) {
		command->_x = x;
		command->_y = y;
	}
}

void setCommandZ(MessageQueue *queue, int index, int z) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	// crash guard: the original takes the command without a test
	if (command)
		command->_z = z;
}

void setCommandX(MessageQueue *queue, int index, int x) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	// crash guard: the original takes the command without a test
	if (command)
		command->_x = x;
}

void setCommandY(MessageQueue *queue, int index, int y) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	// crash guard: the original takes the command without a test
	if (command)
		command->_y = y;
}

void addCommandY(MessageQueue *queue, int index, int dy) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	// crash guard: the original takes the command without a test
	if (command)
		command->_y += dy;
}

void setCommandParam(MessageQueue *queue, int index, int param) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	// crash guard: the original takes the command without a test
	if (command)
		command->_param = param;
}

void setQueueObject(MessageQueue *queue, int id, int copy) {
	// crash guard: the original takes the queue without a test
	if (queue)
		Ani::setQueueObject(queue, id, copy);
}

void setCommandNumber(MessageQueue *queue, int index, int number) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	// crash guard: the original takes the command without a test
	if (command)
		command->_messageNum = number;
}

// the statics and movements of the animation 731 of the scene 702 that the hero takes
void borrowTripMovements(Game &game) {
	AniObject *hero = game._hero;
	AniObject *source = game.sceneById(702)->aniById(731, 0);

	// crash guard: the original takes the animation without a test
	if (!source || !hero)
		return;

	Statics *statics = source->getStatic(814);
	Movement *movement = source->getMovement(813);

	movement->_prevStatic = hero->getStatic(77);
	Ani::addStatics(hero, statics);
	Ani::addMovement(hero, movement);

	statics = source->getStatic(182);
	movement = source->getMovement(1000);
	movement->_nextStatic = hero->getStatic(77);
	Ani::addStatics(hero, statics);
	Ani::addMovement(hero, movement);

	movement = source->getMovement(2057);
	movement->_nextStatic = hero->getStatic(16461);
	statics = source->getStatic(17194);
	Ani::addMovement(hero, movement);
	Ani::addStatics(hero, statics);
}

// ExCommand_ctor and sub_4A331B
void appendCommand(MessageQueue *queue, int parentId, int kind, int number, int x, int y, int z, int wait) {
	// crash guard: the original appends to the queue without a test
	if (queue)
		queue->addCommandToEnd(new Command(parentId, kind, number, x, y, z, wait, 0, 0, 0));
}

void sendGlobal(Game &game, int parentId, int kind, int x, int y, int z) {
	Message *message = new Message(parentId, kind, x, y, z, 1, 0, 0, 0);

	Game::globalHandler(game, message);
	delete message;
}

bool heroFacesRight(Game &game) {
	return facesRight(game._hero);
}

int heldItemId(Game &game) {
	PictureObject *held = game._statusBar->_inventory->held();

	return held ? (held->_id & 0xFFFF) : 0;
}

// Scene_exitDirection (455450)
int exitDirection(Game &game) {
	AniObject *hero = game._hero;
	const int width = backgroundWidth(game._scene);
	const int x = hero->pivotX();
	int result = 0;

	if (x < -50 && !facesRight(hero))
		result = 1;
	else if (x > width + 50 && facesRight(hero))
		result = 2;

	if (result)
		game._parrot.setSpeechList(0, nullptr, nullptr);

	return result;
}

// Cursor_forHeldItem (456ED0)
int heldItemCursor(Game &game) {
	return game._statusBar->_inventory->held() ? kCursorHand : kCursorPointer;
}

// Scene_chooseEdgeCursor (428B80)
int edgeCursor(Game &game, int x, int y) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const ScrollLimits &limits = game._scrollLimits;

	if (y >= view.bottom)
		return game._statusBar->_inventory->cursor();

	if (x >= view.left + 150 || view.left < limits._left) {
		if (x > view.right - 150 && view.right <= limits._right)
			return kCursorRight;
	} else {
		return kCursorLeft;
	}

	return kCursorPointer;
}

// Hero_useHeldItem (455600)
void useHeldItem(Game &game, int heldId) {
	AniObject *hero = game._hero;
	const int sceneId = game._scene->_sceneId;
	StageVars &vars = stageVars();

	switch (heldId & 0xFFFF) {
	case 3451: {
		// the gift: the queue 2912, turned over 2913, its third command carries the next line
		const int line = vars._giftLine;
		MessageQueue *queue = copyQueueFor(game.sceneById(kLibraryScene), (hero->_flags & 8) ? 2913 : 2912, true, hero->_id & 0xFFFF, 0);

		setCommandZ(queue, 2, line);

		if (vars._giftLine < 0x1F51)
			vars._giftLine++;

		queueOn(hero, queue);
		game._statusBar->_inventory->dropHeld(true);
		break;
	}

	case 3492: {
		const bool facing = heroFacesRight(game);

		if (sceneId == 183 && facing) {
			playOnHero(game, 3498, false, 0, -1);
		} else {
			const int queueId = 3497 - (facing ? 1 : 0);
			MessageQueue *queue = copyQueueFor(game.sceneById(kLibraryScene), queueId, false, hero->_id & 0xFFFF, 0);

			setCommandZ(queue, 8, randomNumber() % 3 + 8061);
			queueOn(hero, queue);
			game._statusBar->_inventory->dropHeld(true);
		}
		break;
	}

	case 3918:
		if (!noHeldItemScene(sceneId))
			playOnHero(game, 4418 - (heroFacesRight(game) ? 1 : 0), false, 0, -1);
		break;

	case 3922:
		if (!noHeldItemScene(sceneId))
			playOnHero(game, 4420 - (heroFacesRight(game) ? 1 : 0), false, 0, -1);
		break;

	case 4306:
		playOnHero(game, 4316 + (heroFacesRight(game) ? 1 : 0), false, 0, -1);
		break;

	default:
		break;
	}
}

// Inventory_clickItemSlot7 (456120)
void clickItemSlot7(Game &game) {
	Scene *status = game.sceneById(kStatusScene);
	PictureObject *picture = status ? status->pictureById(2914, 0) : nullptr;

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = picture->pivotX();
	const int y = view.bottom - view.top + picture->pivotY();
	Message *click = new Message(0, 1001, x, y, 0, 1, 0, 0, 0);

	game._statusBar->_inventory->handleMessage(click);
	delete click;
	game._statusBar->_inventory->dropHeld(true);
}

// Stage_parrotPickup (456210)
void parrotPickup(Game &game) {
	AniObject *source = aniOf(game, 2018);

	// crash guard: the original takes the animation without a test
	if (!source)
		return;

	const bool turned = (source->_flags & 8) != 0;
	const int queueId = turned ? 4314 : 4315;
	const int dx = turned ? -60 : 60;
	AniObject *helper = aniOrLibrary(game, 4310);
	MessageQueue *queue = libraryQueue(game, queueId, true);

	setCommandPos(queue, 0, source->pivotX() + dx, source->pivotY() + 6);

	// crash guard: the original takes the animation without a test
	if (helper) {
		Ani::queueMessageQueue(helper, nullptr);
		Ani::queueMessageQueue(helper, queue);
	} else {
		delete queue;
	}

	game._statusBar->_inventory->setItemState(5, 0);
	game._statusBar->_inventory->addItem(5, true);
}

// Stage_boyMovementEnd (4563C0)
void boyMovementEnd(Game &game) {
	AniObject *hero = game._hero;

	// crash guard: the original takes the movement of the hero without a test
	if (!hero->currMovement())
		return;

	const int id = movementIdOf(hero);

	switch (id) {
	case 2260:
		sendFlower(game, 830, 60);
		break;

	case 2261:
		sendFlower(game, 831, -60);
		break;

	case 1988:
	case 4318:
	case 4474:
		placeItem2018(game, id);
		break;

	case 0x113B:
		spawnHelperAni(game, 0x113F, 0x1147, 126, -70);
		break;

	case 0x113C:
		spawnHelperAni(game, 0x113F, 0x1148, -126, -70);
		break;

	case 0x113D:
		spawnHelperAni(game, 0x1140, 4421, 126, -71);
		break;

	case 0x113E:
		spawnHelperAni(game, 0x1140, 4422, -126, -71);
		break;

	default:
		break;
	}
}

// Stage_parrotItemQueue (456950)
void parrotItemQueue(Game &game, bool second) {
	AniObject *ani = aniOf(game, 2018);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (!(ani->_flags & 1) && staticsIdOf(ani) == 77)
		startLibraryQueue(game, (second ? 1 : 0) + 4312);
}

// Stage_spawnHelperAni (4567F0)
void spawnHelperAni(Game &game, int aniId, int queueId, int dx, int dy) {
	const int x = dx + game._hero->pivotX();
	const int y = dy + game._hero->pivotY();
	MessageQueue *queue = libraryQueue(game, queueId);

	setCommandPos(queue, 0, x, y);

	if (!aniOf(game, aniId)) {
		AniObject *ani = libraryAni(game, aniId);

		// crash guard: the original takes the animation without a test
		if (ani && game._scene) {
			game._scene->enterAni(ani, true);
			ani->_shadowsOn = 0;
		}
	}

	runQueue(queue);
}

// Parrot_randomIdleMessage (42F580)
void playAmbientMessage(Game &game) {
	StageVars &vars = stageVars();

	// crash guard: a chance of 0 divides by zero in the original
	if (!vars._ambientIds || !vars._ambientCount || vars._ambientChance <= 0)
		return;

	if (randomNumber() % vars._ambientChance)
		return;

	const int kind = vars._ambientIds[randomNumber() % vars._ambientCount];

	sendGlobal(game, 0, kind);
}

void setAmbientMessages(const uint16 *ids, int count) {
	stageVars()._ambientIds = ids;
	stageVars()._ambientCount = count;
}

// Stage_loadScenes (43A4B0)
void resetAmbientMessages() {
	stageVars()._ambientChance = 90;
	stageVars()._ambientCount = 0;
}

// Scene_initStaticANIObjects (46A1F0), AniObject_loadMovementsPixelData (475580)
void initStaticAnis(Scene *scene) {
	for (uint i = 0; i < scene->_aniObjects.size(); i++) {
		AniObject *ani = scene->_aniObjects[i];

		for (uint j = 0; j < ani->_movements.size(); j++) {
			// Movement_load (472670): the pixels of the movement at the end of the chain
			Movement *movement = ani->_movements[j];

			while (movement->_currMovement)
				movement = movement->_currMovement;

			for (uint k = 0; k < movement->_phases.size(); k++)
				movement->_phases[k]->getPixelData();

			// crash guard: the original takes the statics without a test
			if (movement->_prevStatic)
				movement->_prevStatic->getPixelData();
		}
	}
}

// Fa_addAnisToScene (47C460)
void addFaAnis(Game &game, const Fa *fa) {
	if (!game._scene || !fa)
		return;

	for (uint i = 0; i < fa->_entries.size(); i++) {
		Scene *scene = game.sceneById(fa->_entries[i]._sceneId);

		if (!scene)
			continue;

		const int aniId = fa->_entries[i]._aniId;
		AniObject *ani = scene->aniById(aniId, 0);

		if (ani && !game._scene->aniById(aniId, 0)) {
			Ani::reset(ani);
			game._scene->enterAni(ani, true);
		}
	}
}

// Fa_removeAnisFromScene (47C4D0)
void removeFaAnis(Game &game, const Fa *fa) {
	if (!game._scene || !fa)
		return;

	g_ngi->_globalMessageQueueList->_deleteParent = true;

	for (uint i = 0; i < fa->_entries.size(); i++) {
		AniObject *ani = game._scene->aniById(fa->_entries[i]._aniId, 0);

		if (ani) {
			Ani::reset(ani);
			game._scene->removeAni(ani);
		}
	}

	g_ngi->_globalMessageQueueList->_deleteParent = false;
}

const Fa *sceneFa(Game &game) {
	if (!game._scene || game._scene->_faObjects.empty())
		return nullptr;

	return game._scene->_faObjects[0];
}

// Scene2917_setupScene (406E40)
void setupScene2917(Game &game) {
	Scene *scene = game._scene;
	Inventory *inventory = game._statusBar->_inventory.get();
	StageVars &vars = stageVars();
	int queueId = 0;

	if (!vars._axeState)
		queueId = 3892;
	else if (vars._axeState == 1)
		queueId = 3893;

	// crash guard: the original takes the id of another state from an undefined variable
	if (queueId)
		startQueue(scene, queueId);

	if (!vars._knifeState)
		queueId = 3888;
	else if (vars._knifeState == 1)
		queueId = 3891;

	if (queueId)
		startQueue(scene, queueId);

	// the items 20 and 21 (axe, knife) leave their pictures, item 19 shows the picture 4259
	if (inventory->itemState(20)) {
		PictureObject *picture = scene->pictureById(3908, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);
	}

	if (inventory->itemState(21)) {
		PictureObject *picture = scene->pictureById(3909, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);
	}

	PictureObject *flag = scene->pictureById(4259, 0);

	// crash guard: the original takes the picture without a test
	if (flag) {
		if (inventory->itemState(19))
			flag->setPos(-1000, -1000);
		else
			flag->setPos(571, 378);
	}

	PictureObject *picture = scene->pictureById(2961, 1);

	if (inventory->itemState(10)) {
		if (picture)
			picture->setPos(-1000, -1000);

		return;
	}

	if (!picture) {
		PictureObject *source = game.sceneById(kLibraryScene)->pictureById(2961, 0);

		// crash guard: the original copies the picture without a test
		if (!source)
			return;

		picture = new PictureObject(source);
		scene->addPicture(picture);
	}

	picture->setPos(430, 270);
	picture->_z = 300;
}

// StatusBar_placeSceneItem (401C60)
void placeSceneItem(Game &game, int item, int z, int x, int y, int copy) {
	Inventory *inventory = game._statusBar->_inventory.get();
	const int pictureId = inventory->itemPictureId(item, -1);
	PictureObject *picture = game._scene->pictureById(pictureId, copy);

	if (inventory->itemState(item)) {
		if (picture)
			picture->setPos(-1000, -1000);

		return;
	}

	if (!picture) {
		PictureObject *source = game.sceneById(kStatusScene)->pictureById(pictureId, 0);

		// crash guard: the original copies the picture without a test
		if (!source)
			return;

		picture = new PictureObject(source);
		game._scene->addPicture(picture);
	}

	picture->_z = z;
	picture->setPos(x, y);
}

// Music_startHouse (402D20)
void startHouseMusic(Game &game) {
	if (!game._sound.enabled())
		return;

	int id = 1894;

	if (game._statusBar->_inventory->itemState(7) == 2)
		id = 4764;
	else if (stageVars()._houseVariant)
		id = 1497;

	int sceneId = 183;

	if (id == 1497)
		sceneId = 135;
	else if (id == 1894)
		sceneId = 568;

	game._sound._music = sceneSound(game, game.sceneById(sceneId), id);
}

namespace {

// the notification of the music: the event (hEvent), the object of the buffer (movieOrSoundObj),
// the play cursor at the last look
struct NotifyEvent {
	bool _exists = false;
	bool _object = false;
	bool _signaled = false;
	uint32 _lastPosition = 0;
};

NotifyEvent s_notify;

// the positions of the notification (dword_4E16EC, dword_4E16E8, dword_4E16F0)
const uint32 kBeatFirst = 26460;
const uint32 kBeatStep = 33075;
const int kBeatCount = 127;

// a notification position lies between the two play cursors (a smaller one: the music looped)
bool passedBeat(uint32 from, uint32 to) {
	for (int i = 0; i < kBeatCount; i++) {
		const uint32 position = kBeatFirst + i * kBeatStep;

		if (from <= to ? (position > from && position <= to) : (position > from || position <= to))
			return true;
	}

	return false;
}

// the event is set when the play cursor has passed a position since the last look
void updateNotify(Game &game) {
	Sound *music = game._sound._music;

	// only a buffer with the object raises the event
	if (!s_notify._object || !music || !music->buffer())
		return;

	const uint32 position = music->buffer()->playPosition();

	if (passedBeat(s_notify._lastPosition, position))
		s_notify._signaled = true;

	s_notify._lastPosition = position;
}

}

// Music_recreateNotifyEvent (42C7A0)
void recreateNotifyEvent(Game &game) {
	Sound *music = game._sound._music;

	if (s_notify._exists || !music || !music->buffer())
		return;

	music->buffer()->stop();
	s_notify._exists = true;
	s_notify._object = true;
	s_notify._signaled = false;
	s_notify._lastPosition = 0;
	music->play(1);
}

// ParIntro_tick (42C880)
void parIntroTick(Game &game, int aniId) {
	AniObject *ani = aniOf(game, aniId);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (!(ani->_flags & 4) || (ani->_flags & 1)) {
		s_notify._signaled = false;
		s_notify._lastPosition = game._sound._music && game._sound._music->buffer() ? game._sound._music->buffer()->playPosition() : 0;

		return;
	}

	if (!s_notify._exists)
		return;

	updateNotify(game);

	if (!s_notify._signaled)
		return;

	// the event is reset by the wait that took it
	s_notify._signaled = false;

	const int statics = staticsIdOf(ani);

	if (statics == 317)
		Ani::startAnim(ani, 291, 0);
	else if (statics == 324)
		Ani::startAnim(ani, 319, 0);
	else
		error("Illegal ParIntro statics");
}

// ParIntro_clearEvent (42C960)
void clearNotifyEvent() {
	s_notify._exists = false;
}

// Stage_unloadScene (43C570): the object of the music buffer is released, the event stays
void releaseNotifyObject() {
	s_notify._object = false;
}

bool hasNotifyObject() {
	return s_notify._object;
}

bool hasNotifyEvent() {
	return s_notify._exists;
}

// Music_idLeftStages (402970)
int leftStagesMusicId(Game &game) {
	switch (game._progressFlags & 7) {
	case 0:
		return stageVars()._firstWalkDone ? 4767 : 4766;

	case 1:
	case 2:
	case 4:
		return 4769;

	case 3:
	case 5:
	case 6:
		return 4770;

	case 7:
		return 4761;

	default:
		return 4766;
	}
}

// Music_idRightStages (4029F0)
int rightStagesMusicId(Game &game) {
	switch (game._progressFlags & 0x38) {
	case 0:
		return stageVars()._rightMusicFlag ? 4776 : 4761;

	case 8:
		return 4777;

	case 0x18:
		return 4769;

	case 0x38:
		if (!(game._progressFlags & 4) || stageVars()._helperHint)
			return 4767;

		return 4761;

	default:
		return 4761;
	}
}

// Stage_startHelperTimer (455140)
void startHelperTimer(Game &game) {
	if (!(game._progressFlags & 4))
		return;

	StageVars &vars = stageVars();

	aniOrLibrary(game, 1163);
	vars._helperTimer = game.addTimedCommand(new Message(1163, 2102, 0, 0, 0, 1, 0, 0, 0), 360, 1008, false, 0);
	vars._helperTimer->startAt(-1);

	for (int i = 0; i < 330; i++)
		game.tickTimed(vars._helperTimer);
}

// Stage_randomBird (4552C0)
void randomBird(Game &game) {
	if (randomNumber() % 3)
		return;

	int queueId;
	int x;

	if (randomNumber() % 2) {
		queueId = 4267;
		x = g_ngi->_sceneRect.left - 30;
	} else {
		queueId = 4266;
		x = g_ngi->_sceneRect.right + 30;
	}

	MessageQueue *queue = libraryQueue(game, queueId, false);

	setCommandX(queue, 0, x);
	runQueue(queue);
}

// Scene3331_enter (427580)
void enterWays(Game &game, int number) {
	if (game._scene->_sceneId != 3331) {
		game.dropMenu();
		game._scene = game.sceneById(3331);
		game._scene->reset();
		runQueue(copyQueue(game._scene, 4268, 0));
	}

	AniObject *parrot = game._scene->aniById(560, 0);
	bool parrotQueue = false;

	if (parrot && (parrot->_flags & 4)) {
		game._parrot.release();
		queueOn(parrot, copyQueue(game._scene, (parrot->_flags & 8) ? 4840 : 4841, 0));
		parrotQueue = true;
	}

	MessageQueue *queue = copyQueue(game._scene, 4428, 1);
	Command *command = new Command(0, 17, 130, 0, 0, number, 1, 0, 0, 0);

	command->_wait = 0;

	// crash guard: the original adds the command to the queue without a test
	if (queue)
		queue->addCommandToEnd(command);
	else
		delete command;

	if (parrotQueue && queue && queue->getCommandByIndex(0))
		queue->getCommandByIndex(0)->_messageNum += 30;

	aniOrLibrary(game, 593);
	runQueue(queue);
}

// Music_startLeftStages (402AD0)
void startLeftStagesMusic(Game &game) {
	if (!game._sound.enabled())
		return;

	const int id = leftStagesMusicId(game);
	int sceneId = 3331;

	if (id == 4761)
		sceneId = 4747;
	else if (id == 4766)
		sceneId = 3229;

	game._sound._music = sceneSound(game, game.sceneById(sceneId), id);
}

// Music_startRightStages (402BB0)
void startRightStagesMusic(Game &game) {
	if (!game._sound.enabled())
		return;

	const int id = rightStagesMusicId(game);

	game._sound._music = sceneSound(game, game.sceneById(id == 4761 ? 4747 : 3330), id);
}

// Stage_placeAni2258 (456D40)
void placeFlower(Game &game) {
	AniObject *helper = aniOf(game, 1164);

	// crash guard: the original takes the animation without a test
	if (!helper || aniOf(game, 2258))
		return;

	AniObject *flower = libraryAni(game, 2258);

	// crash guard: the original takes the animation without a test
	if (!flower)
		return;

	game._scene->enterAni(flower, true);
	Ani::setStaticsAt(flower, helper->pivotX() + 14, helper->pivotY() + 84, 23, 0);
	flower->_z = 70;
}

// Stage_boyAtAni2258 (456BE0)
void boyAtFlower(Game &game) {
	AniObject *flower = aniOf(game, 2258);

	// crash guard: the original takes the animation without a test
	if (!flower)
		return;

	MessageQueue *queue = libraryQueue(game, game._hero->pivotX() >= flower->pivotX() ? 4476 : 4388);

	// crash guard: the original takes the queue without a test
	if (queue)
		Ani::setQueueObject(queue, game._hero->_id & 0xFFFF, 0);

	Ani::queueMessageQueue(game._hero, queue);
}

// Stage_walkToAni2258 (456A30)
void walkToFlower(Game &game, int commandY) {
	AniObject *flower = aniOf(game, 2258);

	// crash guard: the original takes the animation without a test
	if (!flower)
		return;

	const int x = flower->pivotX();
	const int y = flower->pivotY();
	MessageQueue *queue = buildWalkQueueLimited(game, true, commandY, game._hero->pivotX() >= x ? x + 51 : x - 23, y - 84, 50);

	if (queue) {
		Command *command = new Command(2258, 17, 2004, 0, 0, 0, 1, 0, 0, 0);

		command->_wait = 0;
		queue->addCommandToEnd(command);
		runOnObject(game._hero, queue);
	} else {
		game.post(new Message(2258, 2004, 0, 0, 0, 1, 0, 0, 0));
	}
}

// Parrot_chooseSpeechSet (42F500)
void chooseSpeechSet(Game &game) {
	game._parrot.chooseSpeechSet((game._progressFlags & 8) != 0, stageVars()._parrotMiddleSet);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
