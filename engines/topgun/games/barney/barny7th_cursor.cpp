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

#include "topgun/games/barney/barny7th.h"
#include "topgun/topgun_v1_0.h"

namespace Topgun {

int32 Barny7thPlugin::scriptPopCursor() {
	BarnyCursorEntry *next = nextCursorEntry(_context->cursorEntry);
	if (!next)
		return 0;

	Barny7thContext *context = _context;
	BarnyCursorEntry *previous = context->cursorEntry;

	cursorApply(next);

	if (isContextLost(context, "scriptPopCursor"))
		return 1;

	deleteCursorEntry(previous);
	return 1;
}

void Barny7thPlugin::cursorApply(BarnyCursorEntry *entry) {
	if (_context->cursorEntry->sprite != 0) {
		uint16 sprite = windowResolveSprite(_context->cursorEntry->sprite);
		if (sprite != 0) {
			_host->spriteEmptyQueue(sprite);
			_host->spriteHide(sprite, true);
		}
	}

	_host->setCursorMode(kBarnyCursorShapeSprite);
	_context->cursorEntry = entry;
	cursorFollowMouse(entry);

	uint32 look = (entry->hotFlag != 0) ? 1 : 0;

	if (!entry->isQueue[look]) {
		_host->setCursorMode((byte)entry->cursors[look]);
		return;
	}

	if (entry->sprite == 0)
		return;

	uint16 sprite = windowResolveSprite(entry->sprite);
	if (sprite == 0)
		return;

	const ResourceRecord *queue = _host->getResource(entry->cursors[look]);
	if (queue)
		_host->spriteSetQueue(sprite, queue->data, queue->size);
}

void Barny7thPlugin::cursorFollowMouse(const BarnyCursorEntry *entry) {
	if (_context->cursorVisible == 0 || entry->sprite == 0)
		return;

	const uint32 *variables = _host->variableTable();

	_host->resourceSetPosition(entry->sprite, (int32)variables[kBarny7thVariableMouseX], (int32)variables[kBarny7thVariableMouseY]);
}

int32 Barny7thPlugin::scriptPushCursor(int32 sprite, int32 normal, int32 hot) {
	cursorPushEntry(sprite, normal, hot, true);
	return 1;
}

void Barny7thPlugin::cursorPushEntry(int32 sprite, int32 normal, int32 hot, bool keep) {
	BarnyCursorEntry *previous = _context->cursorEntry;

	_context->cursorStack.push_front(BarnyCursorEntry());

	BarnyCursorEntry *entry = &_context->cursorStack.front();
	entry->sprite = sprite;

	int32 value = normal;

	for (uint32 i = 0; i < 2; i++) {
		switch (value) {
		case -5:
			entry->cursors[i] = kBarnyCursorShapeSprite;
			break;
		case -4:
			entry->cursors[i] = kBarnyCursorShapeArrow;
			break;
		case -3:
			entry->cursors[i] = 2;
			break;
		case -2:
			entry->cursors[i] = 3;
			break;
		case -1:
			entry->cursors[i] = kBarnyCursorShapeHidden;
			break;
		default:
			if (!_host->loadResource(value) || !_host->getResource(value)) {
				deleteCursorEntry(entry);
				return;
			}

			entry->cursors[i] = value;
			entry->isQueue[i] = true;
			break;
		}

		value = (hot != 0) ? hot : normal;
	}

	if (sprite != 0) {
		if (!_host->loadResource(entry->sprite)) {
			deleteCursorEntry(entry);
			return;
		}

		_host->resourceSetLevel(entry->sprite, kBarny7thFrontLevel);

		uint16 handle = windowResolveSprite(entry->sprite);
		if (handle == 0)
			return;

		_host->spriteSetPickMode(handle, 0, 2);
	}

	Barny7thContext *context = _context;

	cursorApply(entry);

	if (isContextLost(context, "cursorPushEntry"))
		return;

	if (!keep)
		deleteCursorEntry(previous);
}

int32 Barny7thPlugin::scriptSetCursor(int32 sprite, int32 normal, int32 hot) {
	_context->cursorVisible = 1;
	cursorPushEntry(sprite, normal, hot, false);
	return 1;
}

int32 Barny7thPlugin::scriptSetCursorHot(int32 hot) {
	if (hot == 0 && _context->cursorEntry->hotFlag == 0)
		return 0;

	_context->cursorEntry->hotFlag = (hot != 0) ? 1 : 0;
	_context->cursorVisible = 1;
	cursorApply(_context->cursorEntry);

	return 1;
}

int32 Barny7thPlugin::scriptShowCursor(int32 show) {
	if (_context->cursorVisible == show)
		return 1;

	_context->cursorVisible = show;

	if (show != 0) {
		cursorApply(_context->cursorEntry);
	} else if (_context->cursorEntry->sprite != 0) {
		uint16 sprite = windowResolveSprite(_context->cursorEntry->sprite);
		if (sprite != 0) {
			_host->spriteEmptyQueue(sprite);
			_host->spriteHide(sprite, true);
		}

		_context->cursorEntry->hotFlag = 0;
		_host->setCursorMode(kBarnyCursorShapeHidden);
	} else {
		_host->setCursorMode(kBarnyCursorShapeHidden);
	}

	_host->updateBrowse();
	return 1;
}

void Barny7thPlugin::cursorOnMouseMessage(uint32 message) {
	if (message == kBarnyMessageMouseMove)
		cursorFollowMouse(_context->cursorEntry);
}

BarnyCursorEntry *Barny7thPlugin::nextCursorEntry(const BarnyCursorEntry *entry) {
	for (Common::List<BarnyCursorEntry>::iterator current = _context->cursorStack.begin(); current != _context->cursorStack.end(); ++current) {
		if (&(*current) != entry)
			continue;

		++current;
		if (current == _context->cursorStack.end())
			return nullptr;

		return &(*current);
	}

	warning("Barny7thPlugin::nextCursorEntry(): the cursor is not in the stack");
	return nullptr;
}

void Barny7thPlugin::deleteCursorEntry(const BarnyCursorEntry *entry) {
	for (Common::List<BarnyCursorEntry>::iterator current = _context->cursorStack.begin(); current != _context->cursorStack.end(); ++current) {
		if (&(*current) == entry) {
			_context->cursorStack.erase(current);
			return;
		}
	}

	warning("Barny7thPlugin::deleteCursorEntry(): the cursor is not in the stack");
}

} // End of namespace Topgun
