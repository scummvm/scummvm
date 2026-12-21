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
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

// depthEntry_compare (408090): the entry with the smaller y goes behind
int compareEntries(DepthEntry *a, DepthEntry *b) {
	if (a->_type & 4)
		a->updateY();

	const int ay = a->_y;

	if (b->_type & 4)
		b->updateY();

	return ay <= b->_y ? 1 : -1;
}

void swapEntries(DepthEntry **base, int a, int b) {
	DepthEntry *tmp = base[a];

	base[a] = base[b];
	base[b] = tmp;
}

// the selection sort of the C runtime for up to 8 elements
void shortSort(DepthEntry **base, int lo, int hi) {
	while (hi > lo) {
		int max = lo;

		for (int p = lo + 1; p <= hi; p++) {
			if (compareEntries(base[p], base[max]) > 0)
				max = p;
		}

		swapEntries(base, max, hi);
		hi--;
	}
}

// qsort of msvcrt.dll: the middle element goes to the front as the pivot
void crtQsort(DepthEntry **base, int num) {
	int loStack[30];
	int hiStack[30];
	int stackPtr = 0;
	int lo = 0;
	int hi = num - 1;

	if (num < 2)
		return;

	for (;;) {
		const int size = hi - lo + 1;

		if (size <= 8) {
			shortSort(base, lo, hi);
		} else {
			const int mid = lo + size / 2;

			swapEntries(base, mid, lo);

			int loguy = lo;
			int higuy = hi + 1;

			for (;;) {
				do {
					loguy++;
				} while (loguy <= hi && compareEntries(base[loguy], base[lo]) <= 0);

				do {
					higuy--;
				} while (higuy > lo && compareEntries(base[higuy], base[lo]) >= 0);

				if (higuy < loguy)
					break;

				swapEntries(base, loguy, higuy);
			}

			swapEntries(base, lo, higuy);

			if (higuy - 1 - lo >= hi - loguy) {
				if (lo + 1 < higuy) {
					loStack[stackPtr] = lo;
					hiStack[stackPtr] = higuy - 1;
					stackPtr++;
				}

				if (loguy < hi) {
					lo = loguy;
					continue;
				}
			} else {
				if (loguy < hi) {
					loStack[stackPtr] = loguy;
					hiStack[stackPtr] = hi;
					stackPtr++;
				}

				if (lo + 1 < higuy) {
					hi = higuy - 1;
					continue;
				}
			}
		}

		stackPtr--;

		if (stackPtr < 0)
			return;

		lo = loStack[stackPtr];
		hi = hiStack[stackPtr];
	}
}

}

// depthEntry_ctor (407D50)
DepthEntry::DepthEntry(VisibleObject *object, bool dynamic, int y) : _object(object) {
	if (object->_objtype == kObjTypePictureObject)
		_type = 1;
	else if (object->_objtype == kObjTypeStaticANIObject)
		_type = 2;

	if (dynamic) {
		_y = 0;
		_type |= 4;
	} else if (y == -1) {
		updateY();
	} else {
		_y = y;
	}
}

// depthEntry_ctor (407D80), depthEntry_compare (4080A0)
void DepthEntry::updateY() {
	_y = static_cast<int>(_object->_y);

	if (_type & 1)
		_y += static_cast<PictureObject *>(_object)->getFullSize().y;
	else
		_y += static_cast<int>(static_cast<AniObject *>(_object)->getFullSize().y) / 2;
}

// depthList_dtor (407E70)
DepthList::~DepthList() {
	for (uint i = 0; i < _entries.size(); i++)
		delete _entries[i];
}

// depthList_add (407ED0)
DepthEntry *DepthList::add(VisibleObject *object, bool dynamic, int y) {
	// guard: the original adds a missing object and reads it at the first sort
	if (!object)
		return nullptr;

	DepthEntry *entry = new DepthEntry(object, dynamic, y);

	_entries.push_back(entry);

	return entry;
}

// depthList_handleMessage (4081B0)
bool DepthList::handleMessage(Command *cmd) {
	return sceneObject_handleMessage2(this, &_enabled, cmd);
}

// depthList_sortAndAssignZ (408160): the z of the objects goes 0, 5, 10 ...
void DepthList::update(int ms) {
	if (!_enabled)
		return;

	if (!_entries.empty())
		crtQsort(&_entries[0], _entries.size());

	int z = 0;

	for (uint i = 0; i < _entries.size(); i++) {
		_entries[i]->_object->_z = z;
		z += 5;
	}
}

} // End of namespace Dobrynya

} // End of namespace NGI
