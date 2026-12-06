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
#include "common/util.h"

#include "topgun/games/barney/barny7th.h"

namespace Topgun {

int32 Barny7thPlugin::randomCreate(uint32 count) {
	if (count > kBarny7thMaxListEntries) {
		warning("Barny7thPlugin::randomCreate(): a list of %u entries is not valid", count);
		return 0;
	}

	_context->randomLists.push_back(BarnyRandomList());

	BarnyRandomList &list = _context->randomLists.back();
	list.handle = ++_lastHandle;
	list.values.resize(count);

	for (uint32 i = 0; i < count; i++)
		list.values[i] = i;

	randomShuffle(list);

	return list.handle;
}

void Barny7thPlugin::randomShuffle(BarnyRandomList &list) {
	for (uint32 i = list.values.size(); i != 0; i--) {
		uint32 other = _host->random15Bit() % i;
		SWAP(list.values[i - 1], list.values[other]);
	}

	list.position = 0;
}

int32 Barny7thPlugin::randomCreateRange(uint32 low, uint32 high) {
	if (high < low)
		return 0;

	uint32 count = high - low + 1;
	if (count > kBarny7thMaxListEntries) {
		warning("Barny7thPlugin::randomCreateRange(): a list of %u entries is not valid", count);
		return 0;
	}

	_context->randomLists.push_back(BarnyRandomList());

	BarnyRandomList &list = _context->randomLists.back();
	list.handle = ++_lastHandle;
	list.values.resize(count);

	for (uint32 i = 0; i < count; i++)
		list.values[i] = low + i;

	randomShuffle(list);

	return list.handle;
}

int32 Barny7thPlugin::randomDelete(int32 handle) {
	for (Common::List<BarnyRandomList>::iterator list = _context->randomLists.begin(); list != _context->randomLists.end(); ++list) {
		if (list->handle == handle) {
			_context->randomLists.erase(list);
			return 1;
		}
	}

	warning("Barny7thPlugin::randomDelete(): the random list %d does not exist", handle);
	return 0;
}

int32 Barny7thPlugin::randomGetIndex(int32 handle) {
	BarnyRandomList *list = findRandomList(handle);
	if (!list)
		return 0;

	if (list->values.empty()) {
		warning("Barny7thPlugin::randomGetIndex(): the random list %d is empty", handle);
		return 0;
	}

	uint32 value = list->values[list->position];
	list->position++;

	if (list->position == list->values.size())
		randomShuffle(*list);

	return value;
}

int32 Barny7thPlugin::randomPutIndex(int32 handle, uint32 value) {
	BarnyRandomList *list = findRandomList(handle);
	if (!list)
		return 0;

	uint32 count = list->values.size();
	uint32 index = 0;

	while (index < count && list->values[index] != value)
		index++;

	if (index == count)
		return 0;

	if (list->position > index) {
		list->position--;
		list->values[index] = list->values[list->position];
		list->values[list->position] = list->values[count - 1];
		list->values[count - 1] = value;
	}

	return 1;
}

int32 Barny7thPlugin::randomReset(int32 handle) {
	BarnyRandomList *list = findRandomList(handle);
	if (!list)
		return 0;

	randomShuffle(*list);
	return 1;
}

BarnyRandomList *Barny7thPlugin::findRandomList(int32 handle) {
	for (Common::List<BarnyRandomList>::iterator list = _context->randomLists.begin(); list != _context->randomLists.end(); ++list) {
		if (list->handle == handle)
			return &(*list);
	}

	warning("Barny7thPlugin::findRandomList(): the random list %d does not exist", handle);
	return nullptr;
}

} // End of namespace Topgun
