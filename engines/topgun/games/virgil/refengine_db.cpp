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

#include "common/file.h"
#include "common/path.h"
#include "common/textconsole.h"

#include "topgun/games/virgil/refengine.h"

namespace Topgun {

void ReError::clear() {
	severity = 0;
	warning = 0;
	apiError = 0;
	internalError = 0;
	where = 0;
}

void ReError::setInternal(uint16 kind, uint16 code, uint16 origin) {
	if (kind == 8) {
		if (internalError != 0)
			return;

		severity = 8;
		internalError = code;
		where = origin;
	} else if (kind == 4) {
		if (severity == 0) {
			severity = 4;
			warning = code;
			where = origin;
		} else if (warning == 0) {
			warning = code;
		}
	}
}

void ReError::setApi(uint16 kind, uint16 code, uint16 origin) {
	if (kind == 8) {
		if (apiError != 0)
			return;

		severity = 8;
		apiError = code;

		if (where == 0)
			where = origin;
	} else if (kind == 4) {
		if (severity != 8) {
			severity = 4;
			warning = code;
			where = origin;
		} else if (warning == 0) {
			warning = code;
		}
	}
}

uint16 ReferenceEngine::reApp(ReApplication *application, uint16 option, uint16 operation) {
	if (application == nullptr)
		return kReStatusFailed;

	application->error.clear();

	if (option != kReOptionDefault)
		application->error.setApi(4, 0xFE32, kReOriginApplication);

	switch (operation) {
	case kReOperationOpen:
		application->id = reOpenApplication();

		memset(application->version, 0, sizeof(application->version));
		Common::strlcpy(application->version, "2.2", sizeof(application->version));

		memset(application->attributes, 0, sizeof(application->attributes));
		initReAttributes(application);
		return kReStatusOk;

	case kReOperationClose:
		if (closeDatabasesOfApplication(application) == kReStatusFailed) {
			application->error.setApi(8, 0xFF00, kReOriginDatabase);
			return kReStatusFailed;
		}

		if (reCloseApplication(application->id) == kReStatusFailed) {
			application->error.setApi(8, 0xFDD8, kReOriginApplication);
			return kReStatusFailed;
		}

		return kReStatusOk;

	default:
		application->error.setApi(8, 0xFE30, kReOriginApplication);
		return kReStatusFailed;
	}
}

void ReferenceEngine::initReAttributes(ReApplication *application) {
	application->attributes[0] |= 0xFF;
	application->attributes[1] |= 0x9F;
}

uint16 ReferenceEngine::reOpenApplication() {
	return openApplication();
}

uint16 ReferenceEngine::openApplication() {
	uint16 id = 1;

	if (!_applications.empty())
		id = _applications.back() + 1;

	_applications.push_back(id);

	return id;
}

uint16 ReferenceEngine::reCloseApplication(uint16 id) {
	if (closeApplication(id) == kReStatusFailed)
		return kReStatusFailed;

	return kReStatusOk;
}

uint16 ReferenceEngine::closeApplication(uint16 id) {
	for (uint32 i = 0; i < _applications.size(); i++) {
		if (_applications[i] == id) {
			_applications.remove_at(i);
			return kReStatusOk;
		}
	}

	return kReStatusFailed;
}

uint16 ReferenceEngine::closeDatabasesOfApplication(ReApplication *application) {
	uint16 status = 0;

	Common::Array<uint16> identifiers;
	for (uint32 i = 0; i < _openElements.size(); i++) {
		if (_openElements[i]->applicationId == application->id)
			identifiers.push_back(_openElements[i]->id);
	}

	for (uint32 i = 0; i < identifiers.size(); i++)
		status |= closeDatabaseInternal(&application->error, identifiers[i]);

	return status;
}

uint16 ReferenceEngine::reDb(ReDatabase *database, uint16 option, uint16 operation) {
	if (database == nullptr)
		return kReStatusFailed;

	database->error.clear();

	if (option != kReOptionDefault)
		database->error.setApi(4, 0xFE32, kReOriginDatabase);

	switch (operation) {
	case kReOperationOpen: {
		uint16 id = openDatabase(database);
		if (id == 0xFFFF) {
			database->error.setApi(8, 0xFF02, kReOriginDatabase);
			return kReStatusFailed;
		}

		ReDbContext *context = nullptr;
		ReDbFile *header = nullptr;

		if (wakeDatabase(&database->error, context, header, kReOpenModeDatabase, id) == kReStatusFailed) {
			database->error.setApi(8, 0xFF06, kReOriginDatabase);
			return kReStatusFailed;
		}

		database->id = (int16)id;
		database->databaseType = header->databaseType;
		database->formatRevision = header->formatRevision;
		database->signature = header->field97;
		database->lastEntry = header->lastEntry;
		database->maxIndexWord = header->maxIndexWord;
		database->maxEntryLength = header->maxEntryLength;
		database->maxWord2 = header->maxWord2;
		database->maxHits = header->pageSize1;
		database->field0BE = header->field0BE;
		database->field9b = header->field9b;
		fillDatabaseFlags(header, database);
		database->capabilities = header->capabilities;

		uint16 mask = (uint16)(header->capabilities | 0x80);
		if ((database->attributes & mask) != 0 && ((~header->capabilities & database->attributes) & 0xFF7F) == 0) {
			context->work.attributes = database->attributes;
		} else {
			database->error.setApi(4, 0xFE60, kReOriginDatabase);
			context->work.attributes = 0x80;
		}

		context->cookie = database->cookie;

		uint16 status = sleepDatabase(&database->error, kReOpenStateAsleep, id);
		if (status == kReStatusFailed) {
			database->error.setApi(8, 0xFF04, kReOriginDatabase);
			return kReStatusFailed;
		}

		return kReStatusOk;
	}

	case kReOperationClose:
		if (closeDatabase(database) == kReStatusFailed) {
			database->error.setApi(8, 0xFF00, kReOriginDatabase);
			return kReStatusFailed;
		}

		return kReStatusOk;

	default:
		database->error.setApi(8, 0xFE30, kReOriginDatabase);
		return kReStatusFailed;
	}
}

void ReferenceEngine::fillDatabaseFlags(const ReDbFile *header, ReDatabase *database) {
	memset(database->flags, 0, sizeof(database->flags));

	if ((header->typeFlags & 1) != 0)
		database->flags[0] = 1;
	else if ((header->typeFlags & 2) != 0)
		database->flags[0] |= 2;

	if ((header->indexFlags & 0x0D) == 0x0D)
		database->flags[0] |= 4;

	if (header->booleanSearch != 0)
		database->flags[0] |= 8;

	if (header->tokenTable5A.loaded() && header->tokenTable50.loaded())
		database->flags[0] |= 0x10;

	if (header->tocTable.loaded())
		database->flags[0] |= 0x20;

	if (header->databaseType == 8)
		database->flags[0] |= 0x12;
}

uint16 ReferenceEngine::openDatabase(ReDatabase *database) {
	uint16 applicationId = database->applicationId;
	ReError *error = &database->error;
	ReFileElement *fileElement = getDbElement(database->fileName, applicationId);
	ReDbFile *header = nullptr;
	bool created = false;

	if (fileElement == nullptr) {
		created = true;

		if (verifyDbFiles(database->fileName) == kReStatusFailed)
			return failOpenDatabase(error, 0x0A, created, nullptr, nullptr);

		fileElement = createDbElement();
		fileElement->referenceCount = 1;
		fileElement->applicationId = applicationId;
		fileElement->fileName = database->fileName;

		header = new ReDbFile();
		fileElement->header = header;
		header->fileName = database->fileName;

		if (loadDatabaseFile(database->fileName, header, error) == kReStatusFailed)
			return failOpenDatabase(error, 0x3C, created, fileElement, nullptr);
	} else {
		fileElement->referenceCount++;
		header = fileElement->header;
	}

	ReOpenElement *openElement = createVdbElement();
	uint16 id = openElement->id;
	openElement->applicationId = applicationId;
	openElement->fileElement = fileElement;
	openElement->mode = kReOpenModeIdle;
	openElement->state = kReOpenStateFresh;
	openElement->context = new ReDbContext();

	if (initOpenDatabase(header, openElement->context, database) == kReStatusFailed)
		return failOpenDatabase(error, 0x82, created, fileElement, openElement);

	return id;
}

uint16 ReferenceEngine::verifyDbFiles(const Common::String &fileName) {
	Common::File file;

	if (!file.open(Common::Path(fileName)))
		return kReStatusFailed;

	file.close();

	return kReStatusOk;
}

uint16 ReferenceEngine::failOpenDatabase(ReError *error, uint16 stage, bool created, ReFileElement *fileElement, ReOpenElement *openElement) {
	if (stage > 0x5A && stage != 0x64)
		deleteVdbElement(openElement->id);

	if (created) {
		if (stage > 0x14 && stage != 0x1E)
			deleteDbElement(fileElement->id);
	}

	uint16 code = 0xFF10;
	uint16 distance = (uint16)(stage - 0x1E);

	if (distance <= 0x8C && distance % 10 == 0) {
		switch (distance / 10) {
		case 1:
		case 8:
			code = 0xFF9C;
			break;

		case 0:
		case 2:
		case 4:
		case 5:
		case 7:
		case 9:
		case 11:
		case 12:
		case 13:
		case 14:
			code = 0xFF9B;
			break;

		default:
			break;
		}
	}

	error->setInternal(8, code, kReOriginLock);

	return 0xFFFF;
}

ReFileElement *ReferenceEngine::getDbElement(const Common::String &fileName, uint16 applicationId) {
	for (uint32 i = 0; i < _fileElements.size(); i++) {
		if (_fileElements[i]->applicationId == applicationId && _fileElements[i]->fileName == fileName)
			return _fileElements[i];
	}

	return nullptr;
}

ReFileElement *ReferenceEngine::createDbElement() {
	ReFileElement *element = new ReFileElement();

	element->id = 1;
	if (!_fileElements.empty())
		element->id = _fileElements.back()->id + 1;

	_fileElements.push_back(element);

	return element;
}

uint16 ReferenceEngine::deleteDbElement(uint16 id) {
	for (uint32 i = 0; i < _fileElements.size(); i++) {
		if (_fileElements[i]->id == id) {
			delete _fileElements[i];
			_fileElements.remove_at(i);
			return kReStatusOk;
		}
	}

	return kReStatusFailed;
}

ReOpenElement *ReferenceEngine::getVdbElement(uint16 id) {
	for (uint32 i = 0; i < _openElements.size(); i++) {
		if (_openElements[i]->id == id)
			return _openElements[i];
	}

	return nullptr;
}

ReOpenElement *ReferenceEngine::createVdbElement() {
	ReOpenElement *element = new ReOpenElement();

	element->id = 1;
	if (!_openElements.empty())
		element->id = _openElements.back()->id + 1;

	_openElements.push_back(element);

	return element;
}

uint16 ReferenceEngine::deleteVdbElement(uint16 id) {
	for (uint32 i = 0; i < _openElements.size(); i++) {
		if (_openElements[i]->id == id) {
			delete _openElements[i];
			_openElements.remove_at(i);
			return kReStatusOk;
		}
	}

	return kReStatusFailed;
}

uint16 ReferenceEngine::wakeDatabase(ReError *error, ReDbContext *&context, ReDbFile *&header, uint16 mode, uint16 id) {
	ReOpenElement *element = getVdbElement(id);

	if (element == nullptr) {
		error->setInternal(8, 0xFF0E, kReOriginLock);
		return kReStatusFailed;
	}

	if (element->state == kReOpenStateSleepMode) {
		if (element->mode != kReOpenModeAny && mode != kReOpenModeAny && element->mode != mode) {
			error->setInternal(8, 0xFF0C, kReOriginLock);
			return kReStatusFailed;
		}

		element->state = kReOpenStateAwake;
		element->mode = mode;
	} else if (element->state == kReOpenStateAwake) {
		error->setInternal(8, 0xFF08, kReOriginLock);
		return kReStatusFailed;
	} else {
		element->mode = mode;
		element->state = kReOpenStateAwake;
	}

	element->context->error = error;
	header = element->fileElement->header;
	context = element->context;

	return kReStatusOk;
}

uint16 ReferenceEngine::sleepDatabase(ReError *error, uint16 flag, uint16 id) {
	uint16 status = 0;
	ReOpenElement *element = getVdbElement(id);

	if (element == nullptr) {
		error->setInternal(8, 0xFF0E, kReOriginLock);
		return kReStatusFailed;
	}

	if (element->state != kReOpenStateAwake) {
		error->setInternal(8, 0xFF0A, kReOriginLock);
		return kReStatusFailed;
	}

	element->state = flag;
	if (flag == 0)
		element->mode = kReOpenModeIdle;

	if (unlockOpenDatabase(error) == kReStatusFailed) {
		error->setInternal(8, 0xFF10, kReOriginLock);
		status = kReStatusFailed;
	}

	return status;
}

uint16 ReferenceEngine::unlockOpenDatabase(const ReError *error) {
	return error->severity;
}

uint16 ReferenceEngine::closeDatabase(ReDatabase *database) {
	return closeDatabaseInternal(&database->error, (uint16)database->id);
}

uint16 ReferenceEngine::closeDatabaseInternal(ReError *error, uint16 id) {
	ReOpenElement *element = getVdbElement(id);

	if (element == nullptr) {
		error->setInternal(8, 0xFF0E, kReOriginLock);
		return kReStatusFailed;
	}

	ReFileElement *fileElement = element->fileElement;

	if (deleteVdbElement(id) == kReStatusFailed) {
		error->setInternal(8, 0xFF10, kReOriginLock);
		return kReStatusFailed;
	}

	fileElement->referenceCount--;

	if (fileElement->referenceCount <= 0) {
		if (deleteDbElement(fileElement->id) == kReStatusFailed) {
			error->setInternal(8, 0xFF10, kReOriginLock);
			return kReStatusFailed;
		}
	}

	return kReStatusOk;
}

} // End of namespace Topgun
