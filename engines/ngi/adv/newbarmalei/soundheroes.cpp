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
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/sound.h"

namespace NGI {

namespace Newbarmalei {

enum {
	// the group that gets the sounds of the others when its hero acts
	kLeadGroup = 2,
	kFadeInDrop = 1000
};

HeroGroups::HeroGroups(const Heroes &heroes, SoundSystem &sound) : _heroes(heroes), _sound(sound) {
	_flags.resize(heroes.count());
}

// the first object of a group: an empty group reads what the allocation of the original holds, zero
int16 HeroGroups::firstOf(uint group) const {
	// crash guard: the original reads the table of the groups at any index
	if (group >= _heroes.count())
		return 0;

	const Common::Array<uint16> &ids = _heroes.group(group);

	return ids.empty() ? 0 : static_cast<int16>(ids[0]);
}

// heroGroup_contains (47DD20)
bool HeroGroups::contains(int16 aniId, int16 first) const {
	for (uint group = 0; group < _heroes.count(); group++) {
		if (firstOf(group) != first)
			continue;

		return groupHas(group, aniId);
	}

	return false;
}

bool HeroGroups::groupHas(uint group, int16 aniId) const {
	const Common::Array<uint16> &ids = _heroes.group(group);

	for (uint i = 0; i < ids.size(); i++) {
		if (static_cast<int16>(ids[i]) == aniId)
			return true;
	}

	return false;
}

// heroGroup_findFlag (47DDB0)
bool HeroGroups::findFlag(int16 first, int16 second) const {
	for (uint group = 0; group < _heroes.count(); group++) {
		if (groupHas(group, first) && groupHas(group, second))
			return true;
	}

	return false;
}

// heroGroup_findIndex (47E220)
int HeroGroups::findIndex(int16 aniId) const {
	for (uint group = 0; group < _heroes.count(); group++) {
		if (findFlag(aniId, firstOf(group)))
			return group;
	}

	return -1;
}

// heroGroup_getFlag (47E0F0)
bool HeroGroups::getFlag(int16 aniId) const {
	const int index = findIndex(aniId);

	return index >= 0 && _flags[index];
}

// HeroTable_anyEnabled (47E150)
bool HeroGroups::anyEnabled() const {
	for (uint i = 0; i < _flags.size(); i++) {
		if (_flags[i])
			return true;
	}

	return false;
}

// heroGroup_setFlag (47E170)
bool HeroGroups::setFlag(int16 aniId, bool enabled) {
	const int index = findIndex(aniId);

	if (index < 0)
		return false;

	_flags[index] = enabled;

	if (enabled && index != kLeadGroup)
		fadeIn(firstOf(kLeadGroup));

	return true;
}

// HeroTable_clearFlags (47E200)
void HeroGroups::clearFlags() {
	for (uint i = 0; i < _flags.size(); i++)
		_flags[i] = false;
}

// the end of heroGroup_fadeOut and heroGroup_fadeIn: the flag of the group of the object is cleared
void HeroGroups::clearFlagOf(int16 aniId) {
	const int index = findIndex(aniId);

	if (index >= 0)
		_flags[index] = false;
}

// heroGroup_fadeOut (47DE40): the sounds that are listed under the object stop
void HeroGroups::fadeOut(int16 aniId) {
	for (int i = 0; i < 2; i++) {
		const SoundList *list = _sound._heroLists[i];

		if (!list)
			continue;

		for (int j = 0; j < list->count(); j++) {
			const Sound *sound = list->at(j);

			// the group that starts with the object of the sound has the object
			bool found = false;

			for (uint group = 0; group < _heroes.count(); group++) {
				if (firstOf(group) == static_cast<int16>(sound->aniId())) {
					found = groupHas(group, aniId);

					break;
				}
			}

			if (found && sound->buffer())
				sound->buffer()->stop();
		}
	}

	clearFlagOf(aniId);
}

// heroGroup_fadeIn (47DF90): the sounds of the group that starts with the object are quieter
void HeroGroups::fadeIn(int16 aniId) {
	for (int i = 0; i < 2; i++) {
		const SoundList *list = _sound._heroLists[i];

		if (!list)
			continue;

		for (int j = 0; j < list->count(); j++) {
			const Sound *sound = list->at(j);
			bool found = false;

			for (uint group = 0; group < _heroes.count(); group++) {
				if (firstOf(group) == aniId) {
					found = groupHas(group, static_cast<int16>(sound->aniId()));

					break;
				}
			}

			if (found && sound->buffer())
				sound->buffer()->setVolume(sound->buffer()->volume() - kFadeInDrop);
		}
	}

	clearFlagOf(aniId);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
