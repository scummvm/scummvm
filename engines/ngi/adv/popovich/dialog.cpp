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
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/adv/popovich/sound.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	kFlagBlocking = 1,
	kFlagCycled = 2,
	kFlagOnce = 4,
	kFlagSpecial = 8,
	kHiddenFlag = 0x80,
	kTalkQueueId = 500,
	kWrapWidth = 766,
	kTalkCounter = 10
};

// AniObject_getPos (436D20): the position of the running movement, else the own one
Common::Point getAniPos(AniObject *ani) {
	Movement *movement = ani->currMovement();

	if (movement)
		return Common::Point(movement->pivotX(), movement->pivotY());

	return Common::Point(ani->pivotX(), ani->pivotY());
}

// the double of the original: rand() * n / 32768
int randomBelow(int n) {
	return static_cast<int>(static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * static_cast<double>(n) * 0.00003051850947599719);
}

} // End of anonymous namespace

DialogPart::DialogPart() {
}

// CDialogPart_ctorFromVar (436EF0)
DialogPart::DialogPart(GameVar *var) {
	_flags = GameVar_getAttrInt(var, "dwFlags");
	_aniId = GameVar_getAttrInt(var, "nAniId");
	_id = GameVar_getAttrInt(var, "nId");
	_movementId = GameVar_getAttrInt(var, "nMoveId");

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		DialogItem item;
		const char *text = GameVar_getAttrString(child, "csText");

		if (text && *text)
			item._text = text;

		item._soundId = GameVar_getAttrInt(child, "nSoundId");
		_items.push_back(item);
	}

	_lastIndex = -1;
}

// CDialogPart_getNextItem (4371D0); guard: a part without lines gives nothing
DialogItem *DialogPart::getNextItem() {
	const int count = _items.size();

	if (!count)
		return nullptr;

	if (count == 1) {
		_lastIndex = 0;
	} else if (!(_flags & kFlagCycled) && !(_flags & kFlagOnce)) {
		_lastIndex = getRandomIndex();
	} else if (_lastIndex == -1) {
		_lastIndex = 0;
	} else if (_lastIndex != count - 1) {
		_lastIndex++;
	} else if (_flags & kFlagCycled) {
		_lastIndex = 0;
	}

	if (_lastIndex == -1)
		return nullptr;

	return new DialogItem(_items[_lastIndex]);
}

// CDialogPart_getRandomIndex (4372D0)
int DialogPart::getRandomIndex() {
	int result;

	do {
		result = randomBelow(_items.size());
	} while (result == _lastIndex);

	return result;
}

// CDialogPart_getRandomAniMovement (437310)
Movement *DialogPart::getRandomAniMovement() {
	if (!_movements.size())
		return nullptr;

	return _movements[randomBelow(_movements.size())];
}

// CDialogPart_saveState (437140)
bool DialogPart::saveState(GameVar *var) {
	if (((_flags & kFlagCycled) || (_flags & kFlagOnce)) && _items.size() > 1) {
		GameVar_setAttrInt(var, "nDpId", _id);
		GameVar_setAttrInt(var, "nLastIndex", _lastIndex);
		return true;
	}

	return false;
}

// CDialogPart_loadState (437190)
void DialogPart::loadState(GameVar *var) {
	if (((_flags & kFlagCycled) || (_flags & kFlagOnce)) && _items.size() > 1 && var)
		_lastIndex = GameVar_getAttrInt(var, "nLastIndex");
}

// CDialogController_ctorDefault (437350)
DialogController::DialogController() {
}

// CDialogController_ctorFromVar (437410)
DialogController::DialogController(GameVar *var) {
	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj)
		_parts.push_back(new DialogPart(child));

	const char *name = GameVar_getAttrString(var, "sFontName");

	if (name)
		_fontName = name;

	byte *font = loadFileRaw(Common::Path(_fontName));

	if (font) {
		ngiGetFntInfo(font, &_fontInfo);
		_fontInfo._color = 0;
	} else {
		_fontInfo = FontInfo();
		_fontInfo._color = 0;
	}

	_showText = 0;
}

DialogController::~DialogController() {
	for (uint i = 0; i < _parts.size(); i++)
		delete _parts[i];

	delete _current;
}

// CDialogController_saveState (437650)
void DialogController::saveState(GameVar *var) {
	for (uint i = 0; i < _parts.size(); i++) {
		GameVar *state = GameVar_createInt("DIALOGPART_STATE", 0);

		if (_parts[i]->saveState(state))
			GameVar_addSubVar(var, state);
		else
			delete state;
	}
}

// CDialogController_loadState (4376B0); guard: no node
void DialogController::loadState(GameVar *var) {
	if (!_parts.size() || !var || !var->_subVars)
		return;

	for (uint i = 0; i < _parts.size(); i++) {
		GameVar *state = var->_subVars;

		while (state && _parts[i]->_id != GameVar_getAttrInt(state, "nDpId"))
			state = state->_nextVarObj;

		_parts[i]->loadState(state);
	}
}

// CDialogController_isTalking (437710)
bool DialogController::isTalking(int mode) {
	if (!mode)
		return _queue.size() != 0;

	for (uint i = 0; i < _queue.size(); i++) {
		if (!(_queue[i]._part->_flags & kFlagSpecial))
			return true;
	}

	return false;
}

// CDialogController_isObjectTalking (437760)
bool DialogController::isObjectTalking(int aniId) {
	for (uint i = 0; i < _queue.size(); i++) {
		if (_queue[i]._ani && aniId == static_cast<int16>(_queue[i]._ani->_id))
			return true;
	}

	return false;
}

// CDialogController_isFirstSpeechBlocking (4377A0)
bool DialogController::isFirstSpeechBlocking() {
	if (!isTalking(0))
		return false;

	return !(_queue[0]._part->_flags & kFlagBlocking);
}

// CDialogController_isPartSpecial (4377E0)
bool DialogController::isPartSpecial(const DialogPart *part) {
	if (!isTalking(0))
		return false;

	if (!part)
		part = _queue[0]._part;

	return (part->_flags & kFlagSpecial) != 0;
}

// CDialogController_getPart (437830)
DialogPart *DialogController::getPart(int partId) {
	DialogPart *result = nullptr;

	for (uint i = 0; i < _parts.size(); i++) {
		result = _parts[i];

		if (result->_id == partId)
			break;
	}

	return result;
}

// CDialogController_getPartAniId (437860)
int DialogController::getPartAniId(int partId) {
	DialogPart *part = getPart(partId);

	return part ? static_cast<int16>(part->_aniId) : 0;
}

// CDialogController_wrapText (437890): the lines are cut into the buffer of the text
void DialogController::wrapText() {
	const int length = _current->_text.size();

	if (!length)
		return;

	char *buffer = _current->_text.begin();
	char *lineStart = buffer;
	char *cursor = buffer;
	char *measure = buffer;

	buffer[length] = 0;

	while (true) {
		char *space = strchr(cursor + 1, ' ');

		if (space)
			*space = 0;

		if (ngiGetTextWidth(&_fontInfo, measure) <= kWrapWidth) {
			cursor = space;
		} else {
			_lines.push_back(lineStart);

			if (cursor == lineStart) {
				if (!space)
					break;

				*space = 0;
				lineStart = space + 1;
				cursor = space + 1;
			} else {
				*cursor = 0;
				lineStart = ++cursor;
			}
		}

		if (!space)
			break;

		measure = lineStart;
		*space = ' ';
	}

	if (*lineStart)
		_lines.push_back(lineStart);
}

// CDialogController_say (437AC0)
int DialogController::say(int partId, int queueId) {
	DialogPart *part = getPart(partId);
	bool newItem = false;

	if (!part)
		return 0;

	if (_current) {
		if (!isPartSpecial(nullptr))
			return startItem(part, queueId, false);

		delete _current;
		_lines.clear();
	}

	_current = part->getNextItem();
	newItem = true;

	return startItem(part, queueId, newItem);
}

// CDialogController_startItem (437B50)
int DialogController::startItem(DialogPart *part, int queueId, bool newItem) {
	int result = 0;
	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(part->_aniId, -1);
	DialogQueueEntry entry;
	PSound *sound = nullptr;

	entry._queueId = queueId;

	if (newItem) {
		sound = sound_findById(_current->_soundId);
	} else {
		DialogItem *next = part->getNextItem();

		if (next)
			sound = sound_findById(next->_soundId);

		delete next;
	}

	if (sound)
		entry._sound = sound;

	entry._counter = kTalkCounter;
	entry._part = part;

	if (ani) {
		ani->_flags &= ~kHiddenFlag;

		Movement *random = part->getRandomAniMovement();
		int movementId;

		if (random)
			movementId = random->_id;
		else
			movementId = part->_movementId;

		const int currentStatics = ani->currStatics() ? ani->currStatics()->_id : 0;
		int startStatics;

		if (random) {
			startStatics = random->_prevStatic ? random->_prevStatic->_id : 0;
		} else {
			Movement *movement = ani->getMovement(movementId);

			if (movement) {
				startStatics = movement->_prevStatic ? movement->_prevStatic->_id : 0;
			} else {
				startStatics = 0;
				movementId = 0;
			}
		}

		if (currentStatics && startStatics) {
			if (currentStatics != startStatics) {
				const Common::Point pos = getAniPos(ani);

				ani->setStatic(startStatics);
				ani->setPos(pos.x, pos.y);
			}

			if (random)
				result = ani->startMovement(random->_id, kTalkQueueId, -1);
			else
				result = ani->startAnimEx(part->_movementId, kTalkQueueId, -1, -1);

			entry._ani = ani;

			if (sound) {
				Command *cmd = new Command(0, kCmdSound, sound->_id, 0, 0, 0, 1, 0, 0, 0);

				cmd->_z = 5;
				cmd->_sceneClickX = ani->_id;
				cmd->_sceneClickY = ani->_copyId;
				cmd->_excFlags |= 2;
				cmd->_param = 0;
				cmd->postMessage();
			}

			if (newItem) {
				_currentAniId = ani->_id;
				wrapText();
			}
		}
	} else {
		entry._ani = nullptr;

		if (sound) {
			Command *cmd = new Command(0, kCmdSound, sound->_id, 0, 0, 0, 1, 0, 0, 0);

			cmd->_sceneClickX = 0;
			cmd->_z = 5;
			cmd->_excFlags |= 2;
			cmd->_param = 0;
			cmd->postMessage();
		}

		if (newItem) {
			_currentAniId = 0;
			wrapText();
		}
	}

	if (isPartSpecial(part))
		_queue.push_back(entry);
	else
		_queue.insert_at(0, entry);

	return result;
}

// CDialogController_stopTalk (438110)
int DialogController::stopTalk(int aniId) {
	int result = 0;

	if (!isFirstSpeechBlocking())
		return 0;

	if (!aniId) {
		if (!isPartSpecial(nullptr))
			return removeEntry(0);

		return 0;
	}

	for (int i = 0; i < static_cast<int>(_queue.size()); i++) {
		const DialogQueueEntry entry = _queue[i];

		if (!entry._ani || aniId == static_cast<int16>(entry._ani->_id))
			result = removeEntry(i);
	}

	return result;
}

// CDialogController_removeEntry (4381E0)
int DialogController::removeEntry(int index) {
	DialogQueueEntry entry = _queue[index];

	resetEntry(&entry);

	if (entry._part->_lastIndex >= 0 && entry._part->_lastIndex < static_cast<int>(entry._part->_items.size())) {
		PSound *sound = sound_findById(entry._part->_items[entry._part->_lastIndex]._soundId);

		if (sound)
			sound->stop();
	}

	int aniId = 0;

	if (entry._ani) {
		aniId = static_cast<int16>(entry._ani->_id);
		entry._ani->_flags &= ~kHiddenFlag;
	}

	_queue.remove_at(index);

	if (_current && aniId == _currentAniId) {
		delete _current;
		_current = nullptr;
		_currentAniId = 0;
		_lines.clear();
	}

	MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(entry._queueId);

	if (queue)
		queue->update();

	return 1;
}

// CDialogController_update (4382E0)
void DialogController::update() {
	if (!isTalking(0))
		return;

	for (int i = 0; i < static_cast<int>(_queue.size()); i++) {
		DialogQueueEntry entry = _queue[i];

		if (!entry._sound)
			continue;

		if (entry._sound->getStatus()) {
			if (entry._ani && !entry._ani->currMovement()) {
				Movement *random = entry._part->getRandomAniMovement();

				if (random)
					entry._ani->startMovement(random->_id, kTalkQueueId, -1);
			}

			continue;
		}

		if (entry._counter == kTalkCounter) {
			if (!isPartSpecial(entry._part)) {
				MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(entry._queueId);

				if (queue) {
					uint index = 0;

					if (queue->getCount() > 0) {
						while (queue->getCommandByIndex(index)->_cmd != 11) {
							if (++index >= queue->getCount())
								break;
						}

						if (index < queue->getCount()) {
							resetEntry(&entry);
							entry._counter--;
							_queue[i] = entry;
							continue;
						}
					}
				}
			}
		} else if (entry._counter) {
			entry._counter--;
			_queue[i] = entry;
			continue;
		}

		removeEntry(i);
	}
}

// CDialogController_render (438440)
void DialogController::render() {
	if (!_showText || !_fontInfo._file || !_current || !_lines.size())
		return;

	dialog_drawTextBox(&_fontInfo, _lines.data(), _lines.size(), 10, 550, 790, 0xFFFFFF, 7, 3);
}

// CDialogController_resetEntry (438490); guard: the movement of the part may be missing
int DialogController::resetEntry(DialogQueueEntry *entry) {
	if (entry && entry->_ani) {
		AniObject *ani = entry->_ani;
		Movement *movement = ani->getMovement(entry->_part->_movementId);

		if (movement && movement->_prevStatic)
			ani->setStatic(movement->_prevStatic->_id);

		ani->_animExFlag = 0;
		ani->stopMovement();
		ani->_flags |= kHiddenFlag;
	}

	return 0;
}

// dialog_drawTextBox (440230): a translucent white box (alpha 127), then the lines
void dialog_drawTextBox(const FontInfo *fontInfo, char **lines, int count, int x1, int bottom, int x2, int color, int textDx, int pad) {
	Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;
	const int height = fontInfo->_height;
	int y = bottom - height * (count - 1);
	const Common::Rect box(x1, y, x2, count * height + y + 2 * pad);
	const Common::Rect area = box.findIntersectingRect(Common::Rect(0, 0, surface.w, surface.h));

	for (int py = area.top; py < area.bottom; py++) {
		for (int px = area.left; px < area.right; px++) {
			byte r, g, b;

			surface.format.colorToRGB(surface.getPixel(px, py), r, g, b);

			// (255 - alpha) of the picture and alpha of the colour with the alpha 127
			r = (r * 128 + ((color >> 16) & 0xFF) * 127) / 255;
			g = (g * 128 + ((color >> 8) & 0xFF) * 127) / 255;
			b = (b * 128 + (color & 0xFF) * 127) / 255;
			surface.setPixel(px, py, surface.format.RGBToColor(r, g, b));
		}
	}

	for (int i = 0; i < count; i++) {
		vrtPutText(fontInfo, lines[i], textDx + x1, y + pad);
		y += height;
	}
}

// the Scene deletes its dialogs
void Scene_freeDialogController(Scene *scene) {
	delete scene->_popovichDialogs;
	scene->_popovichDialogs = nullptr;
}

} // End of namespace Popovich

} // End of namespace NGI
