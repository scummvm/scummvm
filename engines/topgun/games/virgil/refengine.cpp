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

#include "topgun/games/virgil/refengine.h"

namespace Topgun {

ReferenceEngine::~ReferenceEngine() {
	for (uint32 i = 0; i < _objects.size(); i++)
		delete _objects[i];

	for (uint32 i = 0; i < _openElements.size(); i++)
		delete _openElements[i];

	for (uint32 i = 0; i < _fileElements.size(); i++)
		delete _fileElements[i];
}

uint16 ReferenceEngine::reMemory(ReObject *&object, const ReObject *parent, uint16 type, uint16 operation, uint16 count) {
	if (operation == kReOperationClose) {
		for (uint32 i = 0; i < _objects.size(); i++) {
			if (_objects[i] == object) {
				delete _objects[i];
				_objects.remove_at(i);
				return kReStatusOk;
			}
		}

		warning("ReferenceEngine::reMemory(): the object of type %d does not exist", type);
		return kReStatusFailed;
	}

	if (operation != kReOperationOpen)
		return kReStatusFailed;

	ReObject *created = nullptr;

	switch (type) {
	case kReTypeApplication:
		created = new ReApplication();
		break;

	case kReTypeDatabase:
		if (parent == nullptr || (int16)static_cast<const ReApplication *>(parent)->id <= 0)
			return kReStatusFailed;

		created = new ReDatabase();
		static_cast<ReDatabase *>(created)->applicationId = static_cast<const ReApplication *>(parent)->id;
		break;

	case kReTypeIndexList: {
		if (parent == nullptr || (int16)static_cast<const ReDatabase *>(parent)->id <= 0)
			return kReStatusFailed;

		const ReDatabase *indexDatabase = static_cast<const ReDatabase *>(parent);
		ReIndexList *indexList = new ReIndexList();

		if (count == 0)
			count = kReDefaultIndexTerms;

		indexList->signature = indexDatabase->signature;
		indexList->capacity = count;
		indexList->bufferSize = (uint16)(count * (uint16)(indexDatabase->maxIndexWord + 1));
		indexList->terms.resize(indexList->bufferSize);
		created = indexList;
		break;
	}

	case kReTypeEntryList: {
		if (parent == nullptr || (int16)static_cast<const ReDatabase *>(parent)->id <= 0)
			return kReStatusFailed;

		const ReDatabase *entryDatabase = static_cast<const ReDatabase *>(parent);
		ReEntryList *entryList = new ReEntryList();

		if (count == 0)
			count = entryDatabase->maxHits;

		entryList->signature = entryDatabase->signature;
		entryList->capacity = count;
		entryList->entries.resize(count);
		created = entryList;
		break;
	}

	case kReTypeTokenSet: {
		if (parent == nullptr || (int16)static_cast<const ReDatabase *>(parent)->id <= 0)
			return kReStatusFailed;

		ReTokenSet *tokenSet = new ReTokenSet();

		if (count == 0)
			count = kReTokenDefaultCapacity;

		tokenSet->capacity = count;
		tokenSet->textBuffer.resize((uint32)count * 8);
		tokenSet->tokens.resize(count);
		created = tokenSet;
		break;
	}

	default:
		return kReStatusFailed;
	}

	_objects.push_back(created);
	object = created;

	return kReStatusOk;
}

} // End of namespace Topgun
