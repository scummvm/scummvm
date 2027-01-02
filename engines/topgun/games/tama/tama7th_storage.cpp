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

#include "common/endian.h"
#include "common/textconsole.h"

#include "topgun/games/tama/tama7th.h"

namespace Topgun {

enum TamaPetRecordOffset {
	kTamaPetRecordStart = 0x75,
	kTamaRecordReserved = 0x75 - kTamaPetRecordStart,
	kTamaRecordAwake = 0x76 - kTamaPetRecordStart,
	kTamaRecordUnused77 = 0x77 - kTamaPetRecordStart,
	kTamaRecordLightOff = 0x78 - kTamaPetRecordStart,
	kTamaRecordInCareCenter = 0x79 - kTamaPetRecordStart,
	kTamaRecordDead = 0x7A - kTamaPetRecordStart,
	kTamaRecordDeathCause = 0x7B - kTamaPetRecordStart,
	kTamaRecordStage = 0x7F - kTamaPetRecordStart,
	kTamaRecordVariant = 0x83 - kTamaPetRecordStart,
	kTamaRecordHungerHearts = 0x87 - kTamaPetRecordStart,
	kTamaRecordHungerAlarm = 0x97 - kTamaPetRecordStart,
	kTamaRecordBabyHungerAlarm = 0xA7 - kTamaPetRecordStart,
	kTamaRecordStarvationAlarm = 0xB7 - kTamaPetRecordStart,
	kTamaRecordHappyHearts = 0xC7 - kTamaPetRecordStart,
	kTamaRecordBabyUnhappyAlarm = 0xD7 - kTamaPetRecordStart,
	kTamaRecordUnhappyAlarm = 0xE7 - kTamaPetRecordStart,
	kTamaRecordPoopAlarm = 0xF7 - kTamaPetRecordStart,
	kTamaRecordPoopCount = 0x107 - kTamaPetRecordStart,
	kTamaRecordIndiscipline = 0x10B - kTamaPetRecordStart,
	kTamaRecordMisbehaveInterval = 0x10F - kTamaPetRecordStart,
	kTamaRecordMisbehaveCountdown = 0x113 - kTamaPetRecordStart,
	kTamaRecordMisbehaveEnabled = 0x117 - kTamaPetRecordStart,
	kTamaRecordUnused11B = 0x11B - kTamaPetRecordStart,
	kTamaRecordMisbehaveAlarm = 0x11F - kTamaPetRecordStart,
	kTamaRecordSicknessCount = 0x12F - kTamaPetRecordStart,
	kTamaRecordDosesGiven = 0x133 - kTamaPetRecordStart,
	kTamaRecordDosesNeeded = 0x137 - kTamaPetRecordStart,
	kTamaRecordSicknessesAllowed = 0x13B - kTamaPetRecordStart,
	kTamaRecordHealth = 0x13F - kTamaPetRecordStart,
	kTamaRecordSicknessAlarm = 0x14F - kTamaPetRecordStart,
	kTamaRecordWeight = 0x15F - kTamaPetRecordStart,
	kTamaRecordWeightBase = 0x163 - kTamaPetRecordStart,
	kTamaRecordGrowthAlarm = 0x167 - kTamaPetRecordStart,
	kTamaRecordAgeingAlarm = 0x177 - kTamaPetRecordStart,
	kTamaRecordCareCenterStay = 0x187 - kTamaPetRecordStart,
	kTamaRecordCareCenterForgiveness = 0x197 - kTamaPetRecordStart,
	kTamaRecordUnused1A7 = 0x1A7 - kTamaPetRecordStart,
	kTamaRecordLightAlarm = 0x1B7 - kTamaPetRecordStart,
	kTamaRecordHasSleepSchedule = 0x1C7 - kTamaPetRecordStart,
	kTamaRecordSleepStartHour = 0x1C8 - kTamaPetRecordStart,
	kTamaRecordSleepStartMinute = 0x1CA - kTamaPetRecordStart,
	kTamaRecordSleepEndHour = 0x1CC - kTamaPetRecordStart,
	kTamaRecordSleepEndMinute = 0x1CE - kTamaPetRecordStart,
	kTamaRecordSleepWindowActive = 0x1D0 - kTamaPetRecordStart,
	kTamaRecordLuckPercent = 0x1D4 - kTamaPetRecordStart,
	kTamaRecordAge = 0x1D8 - kTamaPetRecordStart,
	kTamaRecordLastRealTime = 0x1DC - kTamaPetRecordStart,
	kTamaRecordSimulatedTime = 0x1EC - kTamaPetRecordStart,
	kTamaRecordCreationTime = 0x1FC - kTamaPetRecordStart,
	kTamaRecordSnackCount = 0x20C - kTamaPetRecordStart,
	kTamaRecordActivations = 0x210 - kTamaPetRecordStart,
	kTamaRecordCareEvents = 0x214 - kTamaPetRecordStart,
	kTamaRecordBadCareCount = 0x218 - kTamaPetRecordStart,
	kTamaRecordIgnoredMisbehaveCount = 0x21C - kTamaPetRecordStart,
	kTamaRecordUnused220 = 0x220 - kTamaPetRecordStart
};

void TamaDateTime::load(const byte *data) {
	year = READ_LE_UINT16(data);
	month = READ_LE_UINT16(data + 2);
	dayOfWeek = READ_LE_UINT16(data + 4);
	day = READ_LE_UINT16(data + 6);
	hour = READ_LE_UINT16(data + 8);
	minute = READ_LE_UINT16(data + 10);
	second = READ_LE_UINT16(data + 12);
	milliseconds = READ_LE_UINT16(data + 14);
}

void TamaDateTime::store(byte *data) const {
	WRITE_LE_UINT16(data, year);
	WRITE_LE_UINT16(data + 2, month);
	WRITE_LE_UINT16(data + 4, dayOfWeek);
	WRITE_LE_UINT16(data + 6, day);
	WRITE_LE_UINT16(data + 8, hour);
	WRITE_LE_UINT16(data + 10, minute);
	WRITE_LE_UINT16(data + 12, second);
	WRITE_LE_UINT16(data + 14, milliseconds);
}

void TamaTimer::load(const byte *data) {
	value = (int32)READ_LE_UINT32(data);
	countdown = (int32)READ_LE_UINT32(data + 4);
	reset = (int32)READ_LE_UINT32(data + 8);
	step = (int32)READ_LE_UINT32(data + 12);
}

void TamaTimer::store(byte *data) const {
	WRITE_LE_UINT32(data, value);
	WRITE_LE_UINT32(data + 4, countdown);
	WRITE_LE_UINT32(data + 8, reset);
	WRITE_LE_UINT32(data + 12, step);
}

void TamaPet::loadRecord(const byte *data) {
	reserved = data[kTamaRecordReserved];
	awake = data[kTamaRecordAwake];
	unused77 = data[kTamaRecordUnused77];
	lightOff = data[kTamaRecordLightOff];
	inCareCenter = data[kTamaRecordInCareCenter];
	dead = data[kTamaRecordDead];
	deathCause = (int32)READ_LE_UINT32(data + kTamaRecordDeathCause);
	stage = (int32)READ_LE_UINT32(data + kTamaRecordStage);
	variant = (int32)READ_LE_UINT32(data + kTamaRecordVariant);
	hungerHearts.load(data + kTamaRecordHungerHearts);
	hungerAlarm.load(data + kTamaRecordHungerAlarm);
	babyHungerAlarm.load(data + kTamaRecordBabyHungerAlarm);
	starvationAlarm.load(data + kTamaRecordStarvationAlarm);
	happyHearts.load(data + kTamaRecordHappyHearts);
	babyUnhappyAlarm.load(data + kTamaRecordBabyUnhappyAlarm);
	unhappyAlarm.load(data + kTamaRecordUnhappyAlarm);
	poopAlarm.load(data + kTamaRecordPoopAlarm);
	poopCount = (int32)READ_LE_UINT32(data + kTamaRecordPoopCount);
	indiscipline = (int32)READ_LE_UINT32(data + kTamaRecordIndiscipline);
	misbehaveInterval = (int32)READ_LE_UINT32(data + kTamaRecordMisbehaveInterval);
	misbehaveCountdown = (int32)READ_LE_UINT32(data + kTamaRecordMisbehaveCountdown);
	misbehaveEnabled = (int32)READ_LE_UINT32(data + kTamaRecordMisbehaveEnabled);
	unused11B = (int32)READ_LE_UINT32(data + kTamaRecordUnused11B);
	misbehaveAlarm.load(data + kTamaRecordMisbehaveAlarm);
	sicknessCount = (int32)READ_LE_UINT32(data + kTamaRecordSicknessCount);
	dosesGiven = (int32)READ_LE_UINT32(data + kTamaRecordDosesGiven);
	dosesNeeded = (int32)READ_LE_UINT32(data + kTamaRecordDosesNeeded);
	sicknessesAllowed = (int32)READ_LE_UINT32(data + kTamaRecordSicknessesAllowed);
	health.load(data + kTamaRecordHealth);
	sicknessAlarm.load(data + kTamaRecordSicknessAlarm);
	weight = (int32)READ_LE_UINT32(data + kTamaRecordWeight);
	weightBase = (int32)READ_LE_UINT32(data + kTamaRecordWeightBase);
	growthAlarm.load(data + kTamaRecordGrowthAlarm);
	ageingAlarm.load(data + kTamaRecordAgeingAlarm);
	careCenterStay.load(data + kTamaRecordCareCenterStay);
	careCenterForgiveness.load(data + kTamaRecordCareCenterForgiveness);
	memcpy(unused1A7, data + kTamaRecordUnused1A7, kTama7thPetRecordUnused1A7Size);
	lightAlarm.load(data + kTamaRecordLightAlarm);
	hasSleepSchedule = data[kTamaRecordHasSleepSchedule];
	sleepStartHour = READ_LE_UINT16(data + kTamaRecordSleepStartHour);
	sleepStartMinute = READ_LE_UINT16(data + kTamaRecordSleepStartMinute);
	sleepEndHour = READ_LE_UINT16(data + kTamaRecordSleepEndHour);
	sleepEndMinute = READ_LE_UINT16(data + kTamaRecordSleepEndMinute);
	sleepWindowActive = (int32)READ_LE_UINT32(data + kTamaRecordSleepWindowActive);
	luckPercent = (int32)READ_LE_UINT32(data + kTamaRecordLuckPercent);
	age = (int32)READ_LE_UINT32(data + kTamaRecordAge);
	lastRealTime.load(data + kTamaRecordLastRealTime);
	simulatedTime.load(data + kTamaRecordSimulatedTime);
	creationTime.load(data + kTamaRecordCreationTime);
	snackCount = (int32)READ_LE_UINT32(data + kTamaRecordSnackCount);
	activations = (int32)READ_LE_UINT32(data + kTamaRecordActivations);
	careEvents = (int32)READ_LE_UINT32(data + kTamaRecordCareEvents);
	badCareCount = (int32)READ_LE_UINT32(data + kTamaRecordBadCareCount);
	ignoredMisbehaveCount = (int32)READ_LE_UINT32(data + kTamaRecordIgnoredMisbehaveCount);
	memcpy(unused220, data + kTamaRecordUnused220, kTama7thPetRecordUnused220Size);
}

void TamaPet::storeRecord(byte *data) const {
	data[kTamaRecordReserved] = reserved;
	data[kTamaRecordAwake] = awake;
	data[kTamaRecordUnused77] = unused77;
	data[kTamaRecordLightOff] = lightOff;
	data[kTamaRecordInCareCenter] = inCareCenter;
	data[kTamaRecordDead] = dead;
	WRITE_LE_UINT32(data + kTamaRecordDeathCause, deathCause);
	WRITE_LE_UINT32(data + kTamaRecordStage, stage);
	WRITE_LE_UINT32(data + kTamaRecordVariant, variant);
	hungerHearts.store(data + kTamaRecordHungerHearts);
	hungerAlarm.store(data + kTamaRecordHungerAlarm);
	babyHungerAlarm.store(data + kTamaRecordBabyHungerAlarm);
	starvationAlarm.store(data + kTamaRecordStarvationAlarm);
	happyHearts.store(data + kTamaRecordHappyHearts);
	babyUnhappyAlarm.store(data + kTamaRecordBabyUnhappyAlarm);
	unhappyAlarm.store(data + kTamaRecordUnhappyAlarm);
	poopAlarm.store(data + kTamaRecordPoopAlarm);
	WRITE_LE_UINT32(data + kTamaRecordPoopCount, poopCount);
	WRITE_LE_UINT32(data + kTamaRecordIndiscipline, indiscipline);
	WRITE_LE_UINT32(data + kTamaRecordMisbehaveInterval, misbehaveInterval);
	WRITE_LE_UINT32(data + kTamaRecordMisbehaveCountdown, misbehaveCountdown);
	WRITE_LE_UINT32(data + kTamaRecordMisbehaveEnabled, misbehaveEnabled);
	WRITE_LE_UINT32(data + kTamaRecordUnused11B, unused11B);
	misbehaveAlarm.store(data + kTamaRecordMisbehaveAlarm);
	WRITE_LE_UINT32(data + kTamaRecordSicknessCount, sicknessCount);
	WRITE_LE_UINT32(data + kTamaRecordDosesGiven, dosesGiven);
	WRITE_LE_UINT32(data + kTamaRecordDosesNeeded, dosesNeeded);
	WRITE_LE_UINT32(data + kTamaRecordSicknessesAllowed, sicknessesAllowed);
	health.store(data + kTamaRecordHealth);
	sicknessAlarm.store(data + kTamaRecordSicknessAlarm);
	WRITE_LE_UINT32(data + kTamaRecordWeight, weight);
	WRITE_LE_UINT32(data + kTamaRecordWeightBase, weightBase);
	growthAlarm.store(data + kTamaRecordGrowthAlarm);
	ageingAlarm.store(data + kTamaRecordAgeingAlarm);
	careCenterStay.store(data + kTamaRecordCareCenterStay);
	careCenterForgiveness.store(data + kTamaRecordCareCenterForgiveness);
	memcpy(data + kTamaRecordUnused1A7, unused1A7, kTama7thPetRecordUnused1A7Size);
	lightAlarm.store(data + kTamaRecordLightAlarm);
	data[kTamaRecordHasSleepSchedule] = hasSleepSchedule;
	WRITE_LE_UINT16(data + kTamaRecordSleepStartHour, sleepStartHour);
	WRITE_LE_UINT16(data + kTamaRecordSleepStartMinute, sleepStartMinute);
	WRITE_LE_UINT16(data + kTamaRecordSleepEndHour, sleepEndHour);
	WRITE_LE_UINT16(data + kTamaRecordSleepEndMinute, sleepEndMinute);
	WRITE_LE_UINT32(data + kTamaRecordSleepWindowActive, sleepWindowActive);
	WRITE_LE_UINT32(data + kTamaRecordLuckPercent, luckPercent);
	WRITE_LE_UINT32(data + kTamaRecordAge, age);
	lastRealTime.store(data + kTamaRecordLastRealTime);
	simulatedTime.store(data + kTamaRecordSimulatedTime);
	creationTime.store(data + kTamaRecordCreationTime);
	WRITE_LE_UINT32(data + kTamaRecordSnackCount, snackCount);
	WRITE_LE_UINT32(data + kTamaRecordActivations, activations);
	WRITE_LE_UINT32(data + kTamaRecordCareEvents, careEvents);
	WRITE_LE_UINT32(data + kTamaRecordBadCareCount, badCareCount);
	WRITE_LE_UINT32(data + kTamaRecordIgnoredMisbehaveCount, ignoredMisbehaveCount);
	memcpy(data + kTamaRecordUnused220, unused220, kTama7thPetRecordUnused220Size);
}

Tama7thContext::~Tama7thContext() {
	for (uint32 i = 0; i < pets.size(); i++)
		delete pets[i];
}

int32 Tama7thPlugin::tamagoSave(TamaPet *pet) {
	if (!pet) {
		warning("Tama7thPlugin::tamagoSave(): invalid pet");
		return 0;
	}

	if (pet->closed) {
		warning("Tama7thPlugin::tamagoSave(): the pet '%s' was closed and is not saved", pet->name);
		return 0;
	}

	byte record[kTama7thPetRecordSize];

	pet->reserved = 0;
	pet->storeRecord(record);
	_host->registryWriteBinary(TG_REGISTRY_PLUGIN_ACTIVE_KEY, pet->name, record, kTama7thPetRecordSize);

	return 1;
}

int32 Tama7thPlugin::tamagoSaveAs(TamaPet *pet, int32 name) {
	const char *text = _host->getString(name);
	if (!text || !*text) {
		messageBoxRawArg(kTama7thStringTitle, kTama7thStringNicknameInvalid, nullptr, kTama7thBoxWarningStyle, false);
		return 0;
	}

	if (!pet) {
		warning("Tama7thPlugin::tamagoSaveAs(): invalid pet");
		return 0;
	}

	Common::String newName(text);

	if (scumm_stricmp(pet->name, newName.c_str()) == 0)
		return tamagoSave(pet);

	Common::String valueName;

	for (uint32 index = 0; _host->registryEnumValue(TG_REGISTRY_PLUGIN_ACTIVE_KEY, index, valueName); index++) {
		if (valueName.size() >= kTama7thValueNameSize)
			return 0;

		if (scumm_stricmp(newName.c_str(), valueName.c_str()) == 0) {
			messageBoxRawArg(kTama7thStringTitle, kTama7thStringNicknameInUse, newName.c_str(), kTama7thBoxWarningStyle, false);
			return 0;
		}
	}

	if (newName.size() >= kTama7thNameSize) {
		warning("Tama7thPlugin::tamagoSaveAs(): the name '%s' is longer than %d characters", newName.c_str(), kTama7thNameSize - 1);
		return 0;
	}

	Common::String oldName(pet->name);
	Common::strlcpy(pet->name, newName.c_str(), kTama7thNameSize);

	if (tamagoSave(pet) == 0) {
		messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringNicknameInvalid, 0, kTama7thBoxWarningStyle, false);
		return 0;
	}

	_host->registryDeleteValue(TG_REGISTRY_PLUGIN_ACTIVE_KEY, oldName.c_str());

	return 1;
}

int32 Tama7thPlugin::tamagoToScrapBook(TamaPet *pet, int32 text, int32 code) {
	if (!pet) {
		warning("Tama7thPlugin::tamagoToScrapBook(): invalid pet");
		return 0;
	}

	const char *ownerName = _host->getString(text);

	_host->registryDeleteValue(TG_REGISTRY_PLUGIN_ACTIVE_KEY, pet->name);

	int32 count = (int32)tamagoGetNumScrap();

	Common::Array<byte> records;
	records.resize((count + 1) * kTama7thScrapRecordSize);

	if (count != 0) {
		Common::Array<byte> stored;

		if (!_host->registryReadBinary(TG_REGISTRY_PLUGIN_SCRAPBOOK_KEY, "scrap", stored)
				|| stored.size() != (uint32)count * kTama7thScrapRecordSize)
			count = 0;
		else
			memcpy(&records[kTama7thScrapRecordSize], &stored[0], stored.size());

		if (count >= kTama7thMaxScrapRecords)
			count = kTama7thMaxScrapRecords - 1;
	}

	byte *record = &records[0];

	WRITE_LE_UINT32(record + kTamaScrapSignature, kTama7thScrapSignature);
	Common::strlcpy((char *)record + kTamaScrapName, pet->name, kTama7thNameSize);

	if (ownerName) {
		if (strlen(ownerName) >= kTama7thNameSize)
			warning("Tama7thPlugin::tamagoToScrapBook(): the text '%s' is longer than %d characters", ownerName, kTama7thNameSize - 1);

		Common::strlcpy((char *)record + kTamaScrapText, ownerName, kTama7thNameSize);
	}

	WRITE_LE_UINT32(record + kTamaScrapCode, code);
	pet->creationTime.store(record + kTamaScrapCreationTime);
	WRITE_LE_UINT32(record + kTamaScrapStage, pet->stage);
	WRITE_LE_UINT32(record + kTamaScrapVariant, pet->variant);
	WRITE_LE_UINT32(record + kTamaScrapWeight, pet->weight);
	WRITE_LE_UINT32(record + kTamaScrapAge, pet->age);
	WRITE_LE_UINT32(record + kTamaScrapHungerHearts, pet->hungerHearts.value);
	WRITE_LE_UINT32(record + kTamaScrapHappyHearts, pet->happyHearts.value);
	WRITE_LE_UINT32(record + kTamaScrapIndiscipline, pet->indiscipline);

	_host->registryWriteBinary(TG_REGISTRY_PLUGIN_SCRAPBOOK_KEY, "scrap", record, (count + 1) * kTama7thScrapRecordSize);

	return 0;
}

int32 Tama7thPlugin::tamagoGetNumActive() {
	return getRegKeyValueCount(TG_REGISTRY_PLUGIN_ACTIVE_KEY);
}

uint32 Tama7thPlugin::getRegKeyValueCount(const char *key) {
	return _host->registryGetValueCount(key);
}

uint32 Tama7thPlugin::tamagoGetNumScrap() {
	return _host->registryGetMaxValueSize(TG_REGISTRY_PLUGIN_SCRAPBOOK_KEY) / kTama7thScrapRecordSize;
}

int32 Tama7thPlugin::tamagoEnumScrap(uint32 index) {
	uint32 count = tamagoGetNumScrap();
	if (count <= index)
		return 0;

	Common::Array<byte> records;

	if (!_host->registryReadBinary(TG_REGISTRY_PLUGIN_SCRAPBOOK_KEY, "scrap", records)
			|| records.size() > count * kTama7thScrapRecordSize || (index + 1) * kTama7thScrapRecordSize > records.size())
		return 0;

	const byte *record = &records[index * kTama7thScrapRecordSize];
	if (READ_LE_UINT32(record + kTamaScrapSignature) != kTama7thScrapSignature)
		return 0;

	TamaScrapRecord scrap;
	scrap.handle = ++_context->lastHandle;
	memcpy(scrap.data, record, kTama7thScrapRecordSize);
	_context->scrapRecords.push_back(scrap);

	return scrap.handle;
}

int32 Tama7thPlugin::tamagoEnumActive(uint32 index, int32 destination) {
	Common::String name;

	if (!_host->registryEnumValue(TG_REGISTRY_PLUGIN_ACTIVE_KEY, index, name) || name.size() >= kTama7thValueNameSize)
		return 0;

	_host->setString(destination, name.c_str());

	return 1;
}

bool Tama7thPlugin::addPetToList(TamaPet *pet) {
	pet->handle = ++_context->lastHandle;
	_context->pets.push_back(pet);

	return true;
}

bool Tama7thPlugin::isRegistryValueNameUsable(const char *name) {
	if (strlen(name) >= kTama7thNameSize)
		return false;

	const byte data[] = { 4, 0, 0, 0 };

	_host->registryWriteBinary(TG_REGISTRY_PLUGIN_SCRAPBOOK_KEY, name, data, sizeof(data));
	_host->registryDeleteValue(TG_REGISTRY_PLUGIN_SCRAPBOOK_KEY, name);

	return true;
}

int32 Tama7thPlugin::tamagoCloseScrap(int32 scrap) {
	for (uint32 i = 0; i < _context->scrapRecords.size(); i++) {
		if (_context->scrapRecords[i].handle == scrap) {
			_context->scrapRecords.remove_at(i);
			return 0;
		}
	}

	warning("Tama7thPlugin::tamagoCloseScrap(): invalid scrap record %d", scrap);

	return 0;
}

TamaPet *Tama7thPlugin::findPet(int32 handle) const {
	for (uint32 i = 0; i < _context->pets.size(); i++) {
		if (_context->pets[i]->handle == handle && !_context->pets[i]->closed)
			return _context->pets[i];
	}

	if (handle != 0)
		warning("Tama7thPlugin::findPet(): the pet %d does not exist", handle);

	return nullptr;
}

TamaScrapRecord *Tama7thPlugin::findScrapRecord(int32 handle) const {
	for (uint32 i = 0; i < _context->scrapRecords.size(); i++) {
		if (_context->scrapRecords[i].handle == handle)
			return &_context->scrapRecords[i];
	}

	if (handle != 0)
		warning("Tama7thPlugin::findScrapRecord(): the scrapbook record %d does not exist", handle);

	return nullptr;
}

int32 Tama7thPlugin::tamagoIsScreenSaver() {
	char path[kTama7thScreenSaverPathSize] = {};
	_host->registryReadString(TG_REGISTRY_PLUGIN_DESKTOP_KEY, "SCRNSAVE.EXE", path);

	Common::String name(path);

	size_t separator = name.findLastOf("\\/:");
	if (separator != Common::String::npos)
		name = name.substr(separator + 1);

	size_t extension = name.findLastOf('.');
	if (extension != Common::String::npos)
		name = name.substr(0, extension);

	if (scumm_stricmp(name.c_str(), "Tamagotchi") == 0 || scumm_stricmp(name.c_str(), "Tamago~1") == 0)
		return 1;

	return 0;
}

int32 Tama7thPlugin::tamagoMakeScreenSaver(int32 enable) {
	if (enable != 0)
		_host->registryWriteString(TG_REGISTRY_PLUGIN_DESKTOP_KEY, "SCRNSAVE.EXE", "Tamagotchi.scr");
	else
		_host->registryDeleteValue(TG_REGISTRY_PLUGIN_DESKTOP_KEY, "SCRNSAVE.EXE");

	return 1;
}

} // End of namespace Topgun
