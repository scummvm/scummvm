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
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/tama/tama7th.h"

namespace Topgun {

int32 Tama7thPlugin::tamagoNew(int32 name, uint32 customCount, int32 script, uint32 variants) {
	const char *text = _host->getString(name);
	if (!text)
		return 0;

	return tamagoNewC(text, customCount, script, variants);
}

int32 Tama7thPlugin::tamagoNewC(const char *name, uint32 customCount, int32 script, uint32 variants) {
	if (customCount == 0)
		customCount = 1;

	if (customCount > kTama7thMaxCustomData) {
		warning("Tama7thPlugin::tamagoNewC(): %u custom values are too many", customCount);
		return 0;
	}

	if (strlen(name) >= kTama7thNameSize) {
		warning("Tama7thPlugin::tamagoNewC(): the name '%s' is longer than %d characters", name, kTama7thNameSize - 1);
		return 0;
	}

	if (variants == 0) {
		warning("Tama7thPlugin::tamagoNewC(): the number of variants is 0");
		return 0;
	}

	TamaPet *pet = new TamaPet();
	pet->customData.resize(customCount);

	if (!addPetToList(pet)) {
		delete pet;
		return 0;
	}

	Common::strlcpy(pet->name, name, kTama7thNameSize);
	pet->reserved = 0;
	pet->signature = kTama7thPetSignature;
	pet->variant = _host->random15Bit() % variants;
	getLocalTime(pet->lastRealTime);
	pet->creationTime = pet->lastRealTime;
	pet->simulatedTime = pet->lastRealTime;
	pet->eventScript = script;
	pet->timeAcceleration = 1;
	pet->awake = 1;
	pet->ready = 0;
	petEnterGrowthStage(pet, kTamaStageEgg);
	pet->ready = 1;
	petNotifyScriptEvent(pet, kTamaEventNewPet, 0);
	petAdvanceGrowthStageOrStartAgeing(pet, 0);

	return pet->handle;
}

int32 Tama7thPlugin::tamagoOpen(int32 name, uint32 customCount, int32 script) {
	const char *text = _host->getString(name);
	if (!text || !*text)
		return 0;

	return tamagoOpenC(text, customCount, script);
}

int32 Tama7thPlugin::tamagoOpenC(const char *name, uint32 customCount, int32 script) {
	if (customCount == 0)
		customCount = 1;

	if (customCount > kTama7thMaxCustomData) {
		warning("Tama7thPlugin::tamagoOpenC(): %u custom values are too many", customCount);
		return 0;
	}

	Common::Array<byte> record;

	if (!_host->registryReadBinary(TG_REGISTRY_PLUGIN_ACTIVE_KEY, name, record)) {
		_host->registryDeleteValue(TG_REGISTRY_PLUGIN_ACTIVE_KEY, name);
		return 0;
	}

	if (record.size() != kTama7thPetRecordSize || record[0] != 0) {
		warning("Tama7thPlugin::tamagoOpenC(): the saved data of the pet '%s' is not valid and is removed", name);
		_host->registryDeleteValue(TG_REGISTRY_PLUGIN_ACTIVE_KEY, name);
		return 0;
	}

	if (strlen(name) >= kTama7thNameSize) {
		warning("Tama7thPlugin::tamagoOpenC(): the name '%s' is longer than %d characters", name, kTama7thNameSize - 1);
		return 0;
	}

	TamaPet *pet = new TamaPet();
	pet->customData.resize(customCount);
	pet->loadRecord(&record[0]);

	if (!addPetToList(pet)) {
		delete pet;
		return 0;
	}

	pet->signature = kTama7thPetSignature;
	Common::strlcpy(pet->name, name, kTama7thNameSize);
	_context->lastIdleTickTime = 0;
	pet->eventScript = script;
	pet->timeAcceleration = 1;
	pet->autoSaveAlarm.value = 1;
	pet->autoSaveAlarm.countdown = kTama7thAutoSaveMinutes;
	pet->autoSaveAlarm.reset = kTama7thAutoSaveMinutes;
	petManagerIdleTick();
	pet->ready = 1;
	petNotifyStateEvents(pet);

	return pet->handle;
}

int32 Tama7thPlugin::tamagoClose(TamaPet *pet) {
	if (!pet) {
		warning("Tama7thPlugin::tamagoClose(): invalid pet");
		return 0;
	}

	if (!pet->dead)
		tamagoSave(pet);

	pet->closed = true;

	return 0;
}

int32 Tama7thPlugin::tamagoQueryScrap(const TamaScrapRecord *scrap, int32 query, int32 argument) {
	if (!scrap || READ_LE_UINT32(scrap->data + kTamaScrapSignature) != kTama7thScrapSignature)
		return 0;

	switch (query) {
	case kTamaQueryHungerHearts:
		return (int32)READ_LE_UINT32(scrap->data + kTamaScrapHungerHearts);
	case kTamaQueryHappyHearts:
		return (int32)READ_LE_UINT32(scrap->data + kTamaScrapHappyHearts);
	case kTamaQueryDiscipline:
		return (int32)((uint32)kTama7thMaxIndiscipline - READ_LE_UINT32(scrap->data + kTamaScrapIndiscipline)) / kTama7thIndisciplinePerMark;
	case kTamaQueryWeight:
		return (int32)READ_LE_UINT32(scrap->data + kTamaScrapWeight);
	case kTamaQueryIcon:
		return mapGrowthStageToIconIndex(READ_LE_UINT32(scrap->data + kTamaScrapStage));
	case kTamaQueryAge:
		return (int32)READ_LE_UINT32(scrap->data + kTamaScrapAge);
	case kTamaQueryVariant:
		return (int32)READ_LE_UINT32(scrap->data + kTamaScrapVariant);
	case kTamaQueryName:
		_host->setString(argument, getScrapString(scrap, kTamaScrapName).c_str());
		return 1;
	case kTamaQueryCreationDate: {
		TamaDateTime creationTime;
		creationTime.load(scrap->data + kTamaScrapCreationTime);

		return getDateFormat(creationTime, argument);
	}
	case kTamaQueryScrapCode:
		return (int32)READ_LE_UINT32(scrap->data + kTamaScrapCode);
	case kTamaQueryScrapText:
		_host->setString(argument, getScrapString(scrap, kTamaScrapText).c_str());
		return 1;
	default:
		return 0;
	}
}

Common::String Tama7thPlugin::getScrapString(const TamaScrapRecord *scrap, uint32 offset) const {
	uint32 length = 0;
	while (offset + length < kTama7thScrapRecordSize && scrap->data[offset + length] != 0)
		length++;

	if (offset + length >= kTama7thScrapRecordSize)
		warning("Tama7thPlugin::getScrapString(): the text has no end inside the scrapbook record");

	return Common::String((const char *)scrap->data + offset, length);
}

int32 Tama7thPlugin::tamagoQuery(TamaPet *pet, int32 query, int32 argument) {
	if (!isValidPetSignature(pet))
		return 0;

	switch (query) {
	case kTamaQueryHungerHearts:
		return pet->hungerHearts.value;
	case kTamaQueryHappyHearts:
		return pet->happyHearts.value;
	case kTamaQueryDiscipline:
		return (int32)((uint32)kTama7thMaxIndiscipline - (uint32)pet->indiscipline) / kTama7thIndisciplinePerMark;
	case kTamaQueryWeight:
		return pet->weight;
	case kTamaQueryCanPlay:
	case kTamaQueryCanDiscipline:
	case kTamaQueryCanClean:
	case kTamaQueryCanFeed:
	case kTamaQueryCanGiveMedicine:
		return !pet->inCareCenter && !pet->dead && pet->awake && !isPetInEggStage(pet);
	case kTamaQueryCanUseLight:
		return !pet->inCareCenter && !pet->dead && !isPetInEggStage(pet);
	case kTamaQueryDead:
		return pet->dead;
	case kTamaQueryAlive:
		return !isPetInEggStage(pet) && !pet->dead;
	case kTamaQueryCanSwitchLight:
	case kTamaQueryCanUseCareCenter:
		return !pet->dead && !isPetInEggStage(pet);
	case kTamaQueryCanWakeUp:
		return petCanBeWokenUp(pet);
	case kTamaQueryDeathCause:
		return pet->deathCause;
	case kTamaQueryGamesAllowed:
		return !pet->dead && pet->awake && !pet->misbehaveAlarm.value && !pet->sicknessAlarm.value && !isPetInEggStage(pet);
	case kTamaQueryIcon:
		return mapGrowthStageToIconIndex(pet->stage);
	case kTamaQueryLightOn:
		return pet->lightOff == 0;
	case kTamaQueryTimeText:
		warning("Tama7thPlugin::tamagoQuery(): the text of the pet clock is not implemented");
		return 0;
	case kTamaQueryHasCustomData:
		return (uint32)argument < pet->customData.size();
	case kTamaQueryCustomData:
		if ((uint32)argument < pet->customData.size())
			return pet->customData[argument];

		return 0;
	case kTamaQueryAlerts: {
		int32 alerts = 0;

		if (pet->dead || pet->inCareCenter)
			return alerts;

		if (pet->awake && pet->unhappyAlarm.value)
			alerts |= kTamaAlertUnhappy;

		if (pet->awake && pet->hungerAlarm.value)
			alerts |= kTamaAlertHunger;

		if (pet->awake && pet->sicknessAlarm.value)
			alerts |= kTamaAlertSickness;

		if (pet->awake && pet->misbehaveAlarm.value)
			alerts |= kTamaAlertMisbehaviour;

		return alerts;
	}
	case kTamaQueryAge:
		return pet->age;
	case kTamaQueryPoopCount:
		return pet->poopCount;
	case kTamaQueryIgnoredMisbehaveCount:
		return pet->ignoredMisbehaveCount;
	case kTamaQueryBadCareCount:
		return pet->badCareCount;
	case kTamaQueryVariant:
		return pet->variant;
	case kTamaQueryLuck:
		return petRollLuck(pet);
	case kTamaQueryName:
		_host->setString(argument, pet->name);
		return 0;
	case kTamaQueryState:
		if (pet->dead)
			return kTamaStateDead;

		if (pet->stage == kTamaStageEgg)
			return kTamaStateEgg;

		if (pet->inCareCenter)
			return kTamaStateCareCenter;

		if (pet->awake)
			return kTamaStateAwake;

		return kTamaStateAsleep;
	case kTamaQueryCreationDate:
		return getDateFormat(pet->creationTime, argument);
	case kTamaQueryComfortable:
		return !pet->sicknessAlarm.value && pet->poopCount < kTama7thUncomfortablePoopCount;
	default:
		return 0;
	}
}

bool Tama7thPlugin::isValidPetSignature(const TamaPet *pet) const {
	return pet && pet->signature == kTama7thPetSignature;
}

int32 Tama7thPlugin::tamagoAction(TamaPet *pet, int32 action, int32 argument1, int32 argument2) {
	int32 result = 0;

	if (!isValidPetSignature(pet))
		return 0;

	switch (action) {
	case kTamaActionMeal:
		result = actionFeed(pet);
		break;
	case kTamaActionSnack:
		result = actionGiveSnack(pet);
		break;
	case kTamaActionDiscipline:
		result = actionDiscipline(pet);
		break;
	case kTamaActionMedicine:
		result = actionGiveMedicine(pet);
		break;
	case kTamaActionClean:
		result = actionClearPoopCount(pet);
		break;
	case kTamaActionGameWon:
		result = actionMiniGameResult(pet, true);
		break;
	case kTamaActionGameLost:
		result = actionMiniGameResult(pet, false);
		break;
	case kTamaActionFasterTime:
		pet->timeAcceleration += kTama7thTimeAccelerationStep;
		break;
	case kTamaActionSlowerTime:
		if (pet->timeAcceleration <= kTama7thTimeAccelerationStep)
			pet->timeAcceleration = 1;
		else
			pet->timeAcceleration -= kTama7thTimeAccelerationStep;
		break;
	case kTamaActionNormalTime:
		pet->timeAcceleration = 1;
		break;
	case kTamaActionSetCustomData:
		if ((uint32)argument1 >= pet->customData.size())
			return 0;

		pet->customData[argument1] = argument2;
		break;
	case kTamaActionSetTimeText:
		pet->timeTextResource = argument1;
		break;
	case kTamaActionSetTimeLeftScript:
		pet->lastTimeLeft = 0;
		pet->timeLeftScript = argument1;
		break;
	case kTamaActionLightSwitch:
		result = actionSetLightSwitch(pet, pet->lightOff == 0);
		break;
	case kTamaActionPause:
		pet->paused = (byte)argument1;
		break;
	case kTamaActionSetEventScript:
		pet->eventScript = argument1;
		break;
	case kTamaActionSendHome:
		petSetDead(pet, kTamaDeathSentHome);
		break;
	case kTamaActionCareCenter:
		if (tamagoQuery(pet, kTamaQueryCanUseCareCenter, 0)) {
			if (pet->inCareCenter)
				petSetCareCenterState(pet, kTamaCareCenterLeave);
			else
				petSetCareCenterState(pet, kTamaCareCenterEnter);
		}
		break;
	case kTamaActionWakeUp:
		result = actionWakeUp(pet);
		break;
	case kTamaActionNextStage: {
		uint32 stage = pet->stage;

		if (stage == 3)
			stage = 5;
		else if (stage == 5)
			stage = 7;
		else if (stage == 13)
			stage = 1;
		else
			stage++;

		petEnterGrowthStage(pet, stage);
		break;
	}
	default:
		break;
	}

	tamagoSave(pet);

	return result;
}

void Tama7thPlugin::petManagerIdleTick() {
	int32 minutesLeft = 0;

	if (_context->pets.empty())
		return;

	uint32 now = g_system->getMillis();
	if (_context->lastIdleTickTime > now)
		_context->lastIdleTickTime = now;

	for (uint32 i = 0; i < _context->pets.size(); i++) {
		TamaPet *pet = _context->pets[i];
		if (pet->closed)
			continue;

		TamaDateTime systemTime;
		getLocalTime(systemTime);

		int64 delta = 0;
		if (!computeDateTimeDeltaMs(systemTime, pet->lastRealTime, delta)) {
			pet->lastRealTime = systemTime;
			pet->simulatedTime = systemTime;
			continue;
		}

		TamaDateTime time = pet->simulatedTime;
		delta *= pet->timeAcceleration;

		if (delta <= kTama7thMinTickMilliseconds)
			continue;

		advanceDateTimeByMsDelta(time, delta);

		uint32 minutes = 0;

		if (pet->stage == kTamaStageEgg) {
			minutes = (uint32)(delta / kTama7thMillisecondsPerMinute);
			minutesLeft = pet->growthAlarm.countdown;
		} else {
			int32 minuteDelta = 0;
			computeDateTimeDeltaMinutes(time, pet->simulatedTime, minuteDelta);
			minutes = minuteDelta;

			if (pet->inCareCenter)
				minutesLeft = pet->careCenterStay.countdown;
		}

		if (minutes != 0) {
			if (minutes > 1) {
				pet->ready = 0;

				while (minutes > 1) {
					petTick(pet);
					if (pet->dead)
						break;

					advanceDateTimeByMinutesDelta(pet->simulatedTime, 1);
					minutes--;
				}

				pet->ready = 1;
				petNotifyStateEvents(pet);
			}

			pet->simulatedTime = time;
			pet->lastRealTime = systemTime;
			petTick(pet);
		}

		if (pet->timeTextResource != 0)
			warning("Tama7thPlugin::petManagerIdleTick(): the text of the pet clock is not implemented");

		if (pet->timeLeftScript != 0 && pet->lastTimeLeft != minutesLeft) {
			pet->lastTimeLeft = minutesLeft;
			petRunTimeLeftScript(pet, minutesLeft, pet->timeLeftScript);
		}
	}

	_context->lastIdleTickTime = now;
}

void Tama7thPlugin::petRunTimeLeftScript(TamaPet *pet, uint32 minutesLeft, int32 script) {
	uint32 days = 0;
	uint32 hours = 0;
	uint32 minutes = 0;
	splitMinutesToDHM(minutesLeft, days, hours, minutes);

	if (pet->closed) {
		warning("Tama7thPlugin::petRunTimeLeftScript(): the pet '%s' was closed, the script %d is not run", pet->name, script);
		return;
	}

	const int32 arguments[] = { pet->handle, (int32)days, (int32)hours, (int32)minutes };
	_host->runMessage(script, arguments, ARRAYSIZE(arguments));
}

int32 Tama7thPlugin::mapGrowthStageToIconIndex(uint32 stage) const {
	if (stage <= 3)
		return stage;

	if (stage == 4)
		return 3;

	if (stage == 5)
		return 4;

	return stage - 2;
}

bool Tama7thPlugin::initPetManager() {
	_context->lastIdleTickTime = 0;
	_context->pets.clear();
	registerIdleCallback(&Tama7thPlugin::petManagerIdleTick);

	return true;
}

void Tama7thPlugin::shutdownPetManager() {
	for (uint32 i = 0; i < _context->pets.size(); i++) {
		TamaPet *pet = _context->pets[i];

		if (!pet->closed && !pet->dead)
			tamagoSave(pet);

		delete pet;
	}

	_context->pets.clear();
	unregisterIdleCallback(&Tama7thPlugin::petManagerIdleTick);
}

} // End of namespace Topgun
