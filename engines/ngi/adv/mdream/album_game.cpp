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


#include "ngi/ngi.h"
#include "ngi/adv/mdream/album.h"
#include "ngi/adv/mdream/mdream.h"

namespace NGI {

namespace Mdream {

enum {
	kWinPictureMovement = 237,
	kResultQueue = 263,
	kPreResultQueue = 628,
	kFilmHideQueue = 909,
	kShadowMovement = 874,
	kDropLeft = 43,
	kStumpRise = 64
};

// dword_4470B0: the first frame of the pieces of a game that has no hint pictures
static const int kFirstFrames[9] = { 63, 0, 0, 72, 39, 32, 0, 0, 0 };

// dword_4470D8: the number of the pieces of a game that has no hint pictures
static const int kPieceCounts[9] = { 15, 14, 16, 16, 16, 16, 16, 16, 10 };

// dword_44E4F8: the numbers of the places of the pieces on the table
static RandomBag *g_pieceBag = nullptr;

// ---- the movements ----

// the phases belong to the movement that the new one is made from
class SharedMovement : public Movement {
public:
	~SharedMovement() override {
		_phases.clear();
	}
};

Dib phaseDib(Phase *phase) {
	const Bitmap *bitmap = phase->getPixelData();

	if (!bitmap)
		return Dib();

	return decodeBitmap(*bitmap);
}

// the loop of the original over Movement_gotoNextFrame
int countMovementFrames(Movement *movement) {
	int count = 2;

	while (movement->setNext(nullptr, nullptr))
		count++;

	return count;
}

// Movement_ctorFromPhases (411640)
void collectPhases(Movement *source, const int *indices, int count, Common::Array<Phase *> &phases) {
	int total = source->_phases.size();

	if (count == -1 || count >= total + 1)
		total = count == -1 ? total : total + 1;
	else
		total = count;

	for (int i = 0; i < total; i++) {
		if (indices[i] == -1) {
			phases.push_back(source->_prevStatic);
		} else {
			source->setCurFrame(indices[i]);
			phases.push_back(source->getPhase(indices[i]));
		}
	}
}

// GameObjMap_getFreeId (4100B0): an id that no object of the scenes has
static int freeObjectId() {
	Common::Array<int> used;
	SceneTagList *tags = g_ngi->_gameLoader->_gameProject->_sceneTagList.get();

	for (SceneTagList::iterator tag = tags->begin(); tag != tags->end(); ++tag) {
		if (!tag->_scene)
			continue;

		for (uint i = 0; i < tag->_scene->_aniObjects.size(); i++) {
			AniObject *ani = tag->_scene->_aniObjects[i];

			used.push_back(ani->_id);

			for (uint j = 0; j < ani->_movements.size(); j++)
				used.push_back(ani->_movements[j]->_id);

			for (uint j = 0; j < ani->_staticsList.size(); j++)
				used.push_back(ani->_staticsList[j]->_id);
		}
	}

	for (int id = 1;; id++) {
		bool found = false;

		for (uint i = 0; i < used.size() && !found; i++)
			found = used[i] == id;

		if (!found)
			return id;
	}
}

Movement *makeMovementFromPhases(Movement *source, const int *indices, int count) {
	Common::Array<Phase *> items;

	collectPhases(source, indices, count, items);

	if (items.size() < 2)
		return nullptr;

	Movement *movement = new SharedMovement();

	movement->_scene = source->_scene;
	movement->_aniId = source->_aniId;
	movement->_prevStepX = source->_prevStepX;
	movement->_prevStepY = source->_prevStepY;
	movement->_nextStepX = source->_nextStepX;
	movement->_nextStepY = source->_nextStepY;
	movement->_framePosOffsets.resize(items.size());

	for (uint i = 0; i < items.size(); i++) {
		if (indices[i] != -1 && indices[i] < static_cast<int>(source->_framePosOffsets.size()))
			movement->_framePosOffsets[i] = source->_framePosOffsets[indices[i]];
	}

	movement->_prevStatic = dynamic_cast<Statics *>(items.front());
	movement->_nextStatic = dynamic_cast<Statics *>(items.back());

	if (!movement->_nextStatic)
		movement->_nextStatic = source->_nextStatic;

	movement->_id = freeObjectId();

	// the first of the phases is the statics before the movement
	for (uint i = 1; i < items.size(); i++) {
		movement->_phases.push_back(items[i]);
		movement->_framePosOffsets[i - 1] = movement->_framePosOffsets[i];
	}

	movement->_framePosOffsets.pop_back();
	movement->_curFrame = 0;
	movement->_curPhase = movement->_phases.front();

	return movement;
}

// AniObject_addMovement (412DD0)
void addAniMovement(AniObject *ani, Movement *movement) {
	ani->_movements.push_back(movement);
}

// AniObject_removeMovement (412E90)
void removeAniMovement(AniObject *ani, Movement *movement) {
	for (uint i = 0; i < ani->_movements.size(); i++) {
		if (ani->_movements[i] == movement) {
			ani->_movements.remove_at(i);
			return;
		}
	}
}

static AniObject *sceneAni(int id) {
	return sceneAniObject(g_ngi->_currentScene, id);
}

static int crtRand(Dispatcher *dispatcher) {
	return dispatcher->env()->crtRand();
}

// ---- AlbumGame ----

AlbumGame::AlbumGame(Dispatcher *dispatcher) : AlbumScreen(dispatcher), _grabbed(nullptr), _grabDx(0),
		_grabDy(0), _grabMouseX(0), _grabMouseY(0) {
}

void AlbumGame::freePieces() {
	for (uint i = 0; i < _pieces.size(); i++) {
		AlbumPiece *piece = _pieces[i];

		for (uint j = 0; j < _film->_slots.size(); j++) {
			if (_film->_slots[j] == piece)
				_film->_slots[j] = nullptr;
		}

		delete piece;
	}

	_pieces.clear();
}

// AlbumGame_dtorBody (404620)
AlbumGame::~AlbumGame() {
	freePieces();

	if (g_pieceBag) {
		delete g_pieceBag;
		g_pieceBag = nullptr;
	}
}

// AlbumGame_addPiece (404720)
void AlbumGame::addPiece(int index, Phase *small, Phase *hint) {
	const Dib smallDib = phaseDib(small);
	Dib hintDib;

	if (hint)
		hintDib = phaseDib(hint);

	AlbumPiece *piece = new AlbumPiece(makeHintDib(paletteWhite(), smallDib, hint ? &hintDib : nullptr), index);

	_pieces[index] = piece;

	int place = index;

	if (g_pieceBag)
		place = g_pieceBag->next();

	const int offset = 100 * place;
	const int x = 220 + offset % 400 + crtRand(_dispatcher) % 20;
	const int y = 80 + 100 * (offset / 400) + crtRand(_dispatcher) % 20;

	piece->_x = x;
	piece->_y = y;
	piece->_z = 256;
}

// sub_404860
void AlbumGame::render() {
	AlbumScreen::render();

	Scene *scene = static_cast<Scene *>(g_ngi->_currentScene);

	if (_closing) {
		AniObject *buttonsAni = sceneAni(418);

		if (buttonsAni)
			scene->drawShadow(buttonsAni);

		return;
	}

	AniObject *task = sceneAni(_taskId);

	if (_kind != 2 && _kind != 4 && _kind != 1 && task && !(task->_flags & 4)) {
		const Common::Point pos = albumGamePos(albumTaskIndex(_taskId));

		task->show2(pos.x, pos.y, kShadowMovement, -1);
		scene->drawShadow(task);
		task->hide();
	}

	for (uint i = 0; i < _pieces.size(); i++) {
		AlbumPiece *piece = _pieces[i];

		if (static_cast<int>(piece->_x) < kScreenWidth || static_cast<int>(piece->_y) < kScreenHeight)
			albumDrawPicture(piece);

		albumDrawPicture(_film->_elem);

		if (task)
			scene->drawShadow(task);
	}
}

void AlbumGame::sortPieces() {
	int passes = _pieces.size();
	bool swapped;

	do {
		if (passes <= 1)
			break;

		swapped = false;

		for (int i = 1; i < passes; i++) {
			if (_pieces[i - 1]->_z < _pieces[i]->_z) {
				swapped = true;
				SWAP(_pieces[i - 1], _pieces[i]);
			}
		}

		passes--;
	} while (swapped);

	int z = 256;

	for (uint i = 0; i < _pieces.size(); i++)
		_pieces[i]->_z = z--;
}

bool AlbumGame::pieceAt(const Common::Point &pos) const {
	for (uint i = 0; i < _pieces.size(); i++) {
		if (_pieces[i]->isPointInside(pos.x, pos.y))
			return true;
	}

	return false;
}

// sub_402B40
void AlbumGame::placeBesideFilm(AlbumPiece *piece) {
	const Dims size = piece->_picture->getDimensions();
	const int y = static_cast<int>(piece->_y);

	piece->_x = 79 + 41 + size.x;
	piece->_y = y;

	bool moved;

	do {
		moved = false;

		for (uint i = 0; i < _pieces.size(); i++) {
			if (_pieces[i] != piece && _pieces[i]->_x == piece->_x && _pieces[i]->_y == piece->_y) {
				piece->_x += 10;
				moved = true;
				break;
			}
		}
	} while (moved);
}

// sub_402E70, sub_404950, sub_406A20: the solved game counts, the check runs when its timer fires
void AlbumGame::checkAfterDrop() {
	if (!_inputEnabled || !showResult())
		return;

	markSolved();

	if (_kind != 2 && _dispatcher->timers().msg3555)
		_dispatcher->env()->timerRearm(_dispatcher->timers().msg3555);
}

// sub_4073F0 (dword_468A98) at the start of the checks of the games
void AlbumGame::disarmCheck() {
	if (_dispatcher->timers().msg3555)
		_dispatcher->env()->timerDisarm(_dispatcher->timers().msg3555);
}

void AlbumGame::markSolved() {
	if (!(_dispatcher->_albumSolvedMask & _kind)) {
		_dispatcher->_albumSolvedCount++;
		_dispatcher->_albumSolvedMask |= _kind;
	}
}

// AlbumGame_mouseDown (404990)
bool AlbumGame::mouseDown(const Common::Point &pos) {
	_grabbed = nullptr;

	if (!_closing) {
		for (int i = _pieces.size() - 1; i >= 0; i--) {
			AlbumPiece *piece = _pieces[i];

			if (!piece->isPointInside(pos.x, pos.y))
				continue;

			if (static_cast<int>(piece->_x) >= kScreenWidth && static_cast<int>(piece->_y) >= kScreenHeight)
				continue;

			_grabbed = piece;

			if (piece->_soundMessage)
				dispatchKind(piece->_soundMessage);

			for (uint j = 0; j < _film->_slots.size(); j++) {
				if (_film->_slots[j] && _film->_slots[j]->isPointInside(pos.x, pos.y))
					_film->_slots[j] = nullptr;
			}

			_grabDx = pos.x - static_cast<int>(_grabbed->_x);
			_grabDy = pos.y - static_cast<int>(_grabbed->_y);
			_grabbed->_z = 0;
			_grabMouseX = pos.x;
			_grabMouseY = pos.y;
			sortPieces();
			break;
		}

		Phase *phase = _film->hitTest(pos.x, pos.y);

		if (phase && phase->_messageNum)
			dispatchKind(static_cast<uint16>(phase->_messageNum));
	}

	if (!_grabbed && _inputEnabled) {
		for (int i = 0; i < _buttonCount; i++) {
			if (_buttons[i]->isPointInside(pos.x, pos.y))
				_pressed = _buttons[i];
		}
	}

	return true;
}

// AlbumGame_mouseUp (404C70)
bool AlbumGame::mouseUp(const Common::Point &pos) {
	if (!_grabbed)
		return AlbumScreen::mouseUp(pos);

	if (czechRules()) {
		// AlbumGame_mouseUp (402E70): a click without a move only drops, else the drop stays on the table
		if (pos.x == _grabMouseX && pos.y == _grabMouseY) {
			_film->dropThumb(pos.x, pos.y, _grabbed, this);
		} else {
			int dropX = pos.x;
			int dropY = pos.y;

			if (dropX - _grabDx <= kDropLeft)
				dropX = kDropLeft + _grabDx + 1;

			if (dropY - _grabDy <= -10)
				dropY = _grabDy - 9;

			if (dropY - _grabDy >= 450)
				dropY = _grabDy + 449;

			if (dropX - _grabDx >= 600)
				dropX = _grabDx + 559;

			_grabbed->_x = dropX - _grabDx;
			_grabbed->_y = dropY - _grabDy;
			_film->dropThumb(dropX, dropY, _grabbed, this);

			int top = 256;

			for (uint i = 0; i < _pieces.size(); i++) {
				if (_pieces[i] != _grabbed && dibsOverlap(_grabbed->_dib, _pieces[i]->_dib) && static_cast<int>(_pieces[i]->_z) < top)
					top = static_cast<int>(_pieces[i]->_z);
			}

			_grabbed->_z = top - 1;
			sortPieces();
		}

		_grabbed = nullptr;
		checkAfterDrop();

		return true;
	}

	const int x = pos.x - _grabDx;

	if (kDropLeft < x) {
		_grabbed->_x = x;
		_grabbed->_y = pos.y - _grabDy;
	}

	_film->dropThumb(pos.x, pos.y, _grabbed);

	int minZ = 256;

	for (uint i = 0; i < _pieces.size(); i++) {
		if (_pieces[i] != _grabbed && dibsOverlap(_grabbed->_dib, _pieces[i]->_dib) && static_cast<int>(_pieces[i]->_z) < minZ)
			minZ = static_cast<int>(_pieces[i]->_z);
	}

	_grabbed->_z = minZ - 1;
	sortPieces();
	_grabbed = nullptr;

	if (_inputEnabled) {
		if (showResult() || _kind == kStumpRise)
			markSolved();

		if (_kind != 2)
			isSolved();
	}

	return true;
}

// AlbumGame_mouseMove (404E60)
bool AlbumGame::mouseMove(const Common::Point &pos) {
	if (_grabbed) {
		if (kDropLeft < pos.x - _grabDx) {
			_grabbed->_x = pos.x - _grabDx;
			_grabbed->_y = pos.y - _grabDy;
		} else {
			mouseUp(Common::Point(static_cast<int>(_grabbed->_x) + 10, static_cast<int>(_grabbed->_y) + 10));
		}
	}

	scrollFilm(pos, _grabbed != nullptr);

	return true;
}

// AlbumGame_autoCheck (4050A0)
void AlbumGame::autoCheck() {
	if (_taskId == 322)
		isSolved();
}

// ---- AlbumOrderGame ----

// AlbumOrderGame_ctor (4050B0)
AlbumOrderGame::AlbumOrderGame(Dispatcher *dispatcher, int index, int picture) : AlbumGame(dispatcher),
		_largeAniId(0), _pictureId(picture), _largeMovement(nullptr) {
	_taskId = albumTaskId(index);
	_kind = 8;

	copyQueue(sceneQueue(g_ngi->_currentScene, kFilmHideQueue), 0)->next();

	AlbumGame::render();
	setup();

	_inputEnabled = true;
}

void AlbumOrderGame::dropLargeMovement() {
	if (!_largeMovement)
		return;

	AniObject *ani = sceneAni(_largeAniId);

	if (ani) {
		removeAniMovement(ani, _largeMovement);

		if (ani->currMovement() != _largeMovement)
			delete _largeMovement;
	}

	_largeMovement = nullptr;

	MessageQueue *queue = sceneQueue(g_ngi->_currentScene, kResultQueue);

	if (queue) {
		queueCommand(queue, 0)->_messageNum = kWinPictureMovement;
		queueCommand(queue, 1)->_messageNum = 0;
		queueCommand(queue, 2)->_messageNum = kWinPictureMovement;
	}
}

// sub_4051D0
AlbumOrderGame::~AlbumOrderGame() {
	dropLargeMovement();
}

// AlbumOrderGame_mouseUp (4052F0)
bool AlbumOrderGame::mouseUp(const Common::Point &pos) {
	AlbumPiece *piece = _grabbed;

	if (!piece)
		return AlbumGame::mouseUp(pos);

	AlbumGame::mouseUp(pos);

	const int x = static_cast<int>(piece->_x);
	const int y = static_cast<int>(piece->_y);
	AlbumPiece *found = nullptr;

	for (uint i = 0; i < _film->_slots.size(); i++) {
		if (_film->_slots[i] && _film->_slots[i]->isPointInside(x + 10, y + 10))
			found = _film->_slots[i];
	}

	if (found != piece || _kind == kStumpRise)
		return true;

	AlbumPiece *place = nullptr;

	if (piece->_index >= 0 && piece->_index < static_cast<int>(_film->_slots.size()))
		place = _film->_slots[piece->_index];

	if (piece != place) {
		if (czechRules()) {
			placeBesideFilm(piece);
		} else {
			piece->_x = x + 150;
			piece->_y = y;
		}

		for (uint i = 0; i < _film->_slots.size(); i++) {
			if (_film->_slots[i] == piece)
				_film->_slots[i] = nullptr;
		}

		dispatchKind(crtRand(_dispatcher) % 2 + 935);
		return true;
	}

	dispatchKind(crtRand(_dispatcher) % 3 + 932);

	return true;
}

// AlbumOrderGame_setup (405720)
void AlbumOrderGame::setup() {
	dropLargeMovement();

	_largeAniId = _taskId;
	freePieces();

	AniObject *taskAni = sceneAni(_taskId);
	AniObject *pictureAni = sceneAni(_pictureId);
	Movement *small = taskAni->getMovement(234);
	Movement *hintFilm = pictureAni ? pictureAni->getMovement(243) : nullptr;
	Movement *hintFrame = nullptr;
	int index = 0;
	int hintLimit = -1;
	int count = 0;

	if (small) {
		if (pictureAni) {
			small->gotoFirstFrame();
			count = countMovementFrames(small);
		} else {
			index = albumTaskIndex(_taskId);
			count = kPieceCounts[CLIP(index, 0, 8)];
		}

		if (hintFilm) {
			const int frames = countMovementFrames(hintFilm);

			if (count > frames)
				count = frames;

			hintLimit = frames;
		}

		hintFrame = pictureAni ? pictureAni->getMovement(240) : nullptr;

		if (hintFrame) {
			const int frames = countMovementFrames(hintFrame);

			if (count > frames)
				count = frames;

			if (hintLimit == -1 || frames < hintLimit)
				hintLimit = frames;
		}
	}

	if (!count)
		return;

	if (count > 16)
		count = 16;

	if (hintLimit == -1)
		hintLimit = count;

	if (pictureAni) {
		delete g_pieceBag;
		g_pieceBag = new RandomBag(count);
	}

	_pieces.resize(count);

	Common::Array<int> order(count, -1);
	Movement *sound = pictureAni ? pictureAni->getMovement(910) : nullptr;
	Phase *hint = nullptr;
	Phase *soundPhase = nullptr;

	order[0] = crtRand(_dispatcher) % hintLimit - 1;

	if (hintFrame) {
		if (order[0] == -1) {
			hint = hintFrame->_prevStatic;
		} else {
			hintFrame->setCurFrame(order[0]);
			hint = hintFrame->getPhase(order[0]);
		}
	}

	if (sound) {
		if (order[0] == -1) {
			soundPhase = sound->_prevStatic;
		} else {
			sound->setCurFrame(order[0]);
			soundPhase = sound->getPhase(order[0]);
		}
	}

	if (pictureAni) {
		addPiece(0, small->_prevStatic, hint);
		small->gotoFirstFrame();
	} else {
		const int first = kFirstFrames[CLIP(index, 0, 8)];
		Phase *phase;

		if (first) {
			small->setCurFrame(first - 1);
			phase = small->getPhase(first - 1);
			small->setNext(nullptr, nullptr);
		} else {
			phase = small->_prevStatic;
			small->gotoFirstFrame();
		}

		addPiece(0, phase, hint);
	}

	if (soundPhase)
		_pieces[0]->_soundMessage = soundPhase->_messageNum;

	int placed = 1;

	while (placed < count) {
		const int candidate = crtRand(_dispatcher) % hintLimit - 1;
		bool unique = true;

		for (int i = 0; i < placed; i++) {
			if (order[i] == candidate)
				unique = false;
		}

		if (!unique)
			continue;

		order[placed] = candidate;

		if (hintFrame) {
			if (candidate == -1) {
				hint = hintFrame->_prevStatic;
			} else {
				hintFrame->setCurFrame(candidate);
				hint = hintFrame->getPhase(candidate);
			}
		}

		addPiece(placed, small->getPhase(small->_curFrame), hint);

		if (sound) {
			if (candidate == -1) {
				soundPhase = sound->_prevStatic;
			} else {
				sound->setCurFrame(candidate);
				soundPhase = sound->getPhase(candidate);
			}
		}

		if (soundPhase)
			_pieces[placed]->_soundMessage = soundPhase->_messageNum;

		small->setNext(nullptr, nullptr);
		placed++;
	}

	_film->_slots.clear();
	_film->_slots.resize(count);
	_film->_thumbs.clear();

	if (pictureAni) {
		Movement *film = pictureAni->getMovement(243);

		if (film)
			collectPhases(film, order.data(), count, _film->_thumbs);
	}
}

// AlbumOrderGame_checkSolved (405D10)
bool AlbumOrderGame::isSolved() {
	if (czechRules())
		disarmCheck();

	const int count = _pieces.size();
	bool solved = true;

	for (int i = 0; i < count; i++) {
		if (i >= static_cast<int>(_film->_slots.size()) || !_film->_slots[i]) {
			solved = false;
			break;
		}
	}

	if (!solved) {
		_inputEnabled = true;
		return false;
	}

	Common::Array<int> order(count);

	for (int i = 0; i < count; i++)
		order[i] = i;

	for (int i = 0; i < count; i++) {
		const int number = _film->_slots[i]->_index;

		if (i != number) {
			solved = false;
			order[i] = number;
		}
	}

	const int task = albumTaskIndex(_taskId);

	if (_kind == kStumpRise) {
		for (int i = 0; i < count; i++)
			order[i] += kFirstFrames[CLIP(task, 0, 8)];
	}

	dropLargeMovement();

	MessageQueue *queue = copyQueue(sceneQueue(g_ngi->_currentScene, kResultQueue), 0);

	aniSetQueue(sceneAni(_taskId), nullptr);

	if (!solved || _kind == kStumpRise) {
		Movement *large = sceneAni(_taskId)->getMovement(kWinPictureMovement);

		_largeMovement = large ? makeMovementFromPhases(large, order.data(), count) : nullptr;

		if (_largeMovement) {
			const int id = _largeMovement->_id;

			_largeAniId = _taskId;
			addAniMovement(sceneAni(_taskId), _largeMovement);
			queueCommand(queue, 0)->_messageNum = id;
			queueCommand(queue, 1)->_messageNum = 1;
			queueCommand(queue, 2)->_messageNum = id;
		}
	}

	const Common::Point pos = albumGamePos(task);
	Command *first = queueCommand(queue, 0);

	first->_x = pos.x;
	first->_y = pos.y;
	first->_parentId = _taskId;
	queueCommand(queue, 2)->_parentId = _taskId;

	if (_taskId == 322 && !_track18Started) {
		_dispatcher->env()->cdPlayTrack(18);
		_track18Started = true;
	}

	queue->addCommandToEnd(newCommand(0, 17, 3100, 0, 0, 0, 0, 0, 0, 0));

	// the build of 1999 leaves the counter of the object as it is
	if (!czechRules()) {
		if (_taskId != 950 || _kind == kStumpRise)
			sceneAni(_taskId)->_initialCounter = 0;
		else
			sceneAni(_taskId)->_initialCounter = 12;
	}

	queue->next();

	return solved;
}

// AlbumOrderGame_showResult (4060E0)
bool AlbumOrderGame::showResult() {
	bool filled = true;

	for (uint i = 0; i < _pieces.size(); i++) {
		if (i >= _film->_slots.size() || !_film->_slots[i]) {
			filled = false;
			break;
		}
	}

	if (filled) {
		MessageQueue *queue = copyQueue(sceneQueue(g_ngi->_currentScene, kPreResultQueue), 0);

		queueSetParentIdAll(queue, _taskId);

		const Common::Point pos = albumGamePos(albumTaskIndex(_taskId));
		Command *first = queueCommand(queue, 0);

		first->_x = pos.x;
		first->_y = pos.y;
		queue->next();
	} else {
		_inputEnabled = true;
	}

	return filled;
}

AlbumOverlay *createAlbumOrderGame(Dispatcher *dispatcher, int index, int picture) {
	return new AlbumOrderGame(dispatcher, index, picture);
}

} // End of namespace Mdream

} // End of namespace NGI
