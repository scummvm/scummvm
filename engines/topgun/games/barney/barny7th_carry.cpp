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
#include "topgun/libraries/sprite/sprite_v1_2_4.h"
#include "topgun/topgun_v1_0.h"

namespace Topgun {

int32 Barny7thPlugin::scriptCarry(int32 sprite, int32 queue, int32 hotQueue, uint32 flags, int32 data, int32 script) {
	if (sprite == 0 || script == 0)
		return 0;

	Barny7thContext *context = _context;

	if (context->carry.active) {
		scriptCancelCarry();

		if (isContextLost(context, "scriptCarry"))
			return 0;
	}

	BarnyCarry &carry = context->carry;
	carry.data = data;
	carry.flags = flags;

	if (!_host->loadResource(queue) || !_host->getResource(queue))
		return 0;

	carry.queue = queue;

	if (hotQueue != 0) {
		if (!_host->loadResource(hotQueue) || !_host->getResource(hotQueue))
			return 0;

		carry.hotQueue = hotQueue;
	} else {
		carry.hotQueue = carry.queue;
	}

	carry.script = script;
	carry.target = 0;

	if (flags & kBarnyFlagCopySprite) {
		carry.sprite = _host->copyResource(sprite);
		if (carry.sprite == 0)
			return 0;

		carry.flags |= kBarnyFlagDeleteSprite;
	} else {
		carry.sprite = sprite;
	}

	if (!_host->loadResource(carry.sprite))
		return 0;

	_host->resourceSetLevel(carry.sprite, kBarny7thFrontLevel);
	carry.active = true;
	carry.currentQueue = 0;

	uint16 handle = windowResolveSprite(carry.sprite);
	if (handle == 0)
		return 0;

	SpriteInfo_v1_2_4 info;
	_host->spriteGetInfo(handle, info);

	carry.offsetX = (info.boundingBox.left + info.boundingBox.right) / 2 - info.x;
	carry.offsetY = (info.boundingBox.top + info.boundingBox.bottom) / 2 - info.y;

	scriptShowCursor(0);

	if (isContextLost(context, "scriptCarry"))
		return 1;

	carryUpdateSprite();
	cursorRepost();

	return 1;
}

void Barny7thPlugin::carryUpdateSprite() {
	Barny7thContext *context = _context;
	BarnyCarry &carry = context->carry;
	int32 queue = (carry.target != 0) ? carry.hotQueue : carry.queue;

	if (carry.currentQueue != queue) {
		uint16 handle = windowResolveSprite(carry.sprite);
		if (handle != 0) {
			const ResourceRecord *record = _host->getResource(queue);
			if (record)
				_host->spriteSetQueue(handle, record->data, record->size);

			if (isContextLost(context, "carryUpdateSprite"))
				return;
		}

		carry.currentQueue = queue;
	}

	const uint32 *variables = _host->variableTable();

	_host->resourceSetPosition(carry.sprite, (int32)variables[kBarny7thVariableMouseX] - carry.offsetX,
			(int32)variables[kBarny7thVariableMouseY] - carry.offsetY);
}

int32 Barny7thPlugin::scriptCancelCarry() {
	Barny7thContext *context = _context;
	BarnyCarry &carry = context->carry;

	if (!carry.active)
		return 0;

	carry.active = false;
	carry.currentQueue = 0;
	carryNotifyScript(kBarnyNotifyCarryCancel, carry.target);

	if (isContextLost(context, "scriptCancelCarry"))
		return 1;

	if (carry.flags & kBarnyFlagDeleteSprite)
		_host->deleteResource(carry.sprite);
	else if (!(carry.flags & kBarnyFlagKeepSprite))
		_host->unloadResource(carry.sprite);

	scriptShowCursor(1);

	if (isContextLost(context, "scriptCancelCarry"))
		return 1;

	cursorRepost();
	return 1;
}

int32 Barny7thPlugin::carryNotifyScript(int32 code, int32 target) {
	const BarnyCarry &carry = _context->carry;
	int32 arguments[4] = { code, carry.data, carry.sprite, target };

	return _host->runMessage(carry.script, arguments, 4);
}

int32 Barny7thPlugin::scriptInCarryMode() const {
	return _context->carry.active ? 1 : 0;
}

int32 Barny7thPlugin::carryWndProc(uint32 message, int32 argument) {
	Barny7thContext *context = _context;
	BarnyCarry &carry = context->carry;

	if (message != kBarnyMessageMouseUp) {
		if (message == kBarnyMessageMouseMove) {
			carryUpdateSprite();

			if (isContextLost(context, "carryWndProc"))
				return 1;

			int32 target = carryNotifyScript(kBarnyNotifyCarryMove, 0);

			if (isContextLost(context, "carryWndProc"))
				return 1;

			carry.target = target;
			return 1;
		}

		if (message != kBarnyMessageKeyDown)
			return 1;

		if (argument != kBarnyKeySpace && argument != kBarnyKeyReturn)
			return 1;
	}

	uint16 handle = windowResolveSprite(carry.sprite);
	if (handle == 0)
		return 1;

	const ResourceRecord *record = _host->getResource(carry.queue);
	if (record)
		_host->spriteSetQueue(handle, record->data, record->size);

	if (isContextLost(context, "carryWndProc"))
		return 0;

	carry.active = false;
	carry.currentQueue = 0;
	scriptShowCursor(1);

	if (isContextLost(context, "carryWndProc"))
		return 0;

	carryNotifyScript(kBarnyNotifyCarryDrop, carry.target);

	if (isContextLost(context, "carryWndProc"))
		return 0;

	cursorRepost();
	return 0;
}

} // End of namespace Topgun
