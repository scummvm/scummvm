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

#include "topgun/games/tama/tama7th.h"

namespace Topgun {

static const TamaStageParams kTama7thStageParams[kTama7thStageCount] = {
	{   7,   8,   0,    0,  0,  0, 100, 30, 100, 0, 2,  5,  0,  0,   0, 0,  0 },
	{   6,   8,  17,   60,  0,  0, 100, 40, 100, 1, 2,  5,  0,  0,  60, 0, 10 },
	{  50,  85, 240, 1380,  6,  8, 100, 60,  20, 1, 2, 10, 20,  9, 780, 1, 15 },
	{  70, 105, 200, 2220,  3,  6,  50, 60,   7, 1, 2, 20, 21,  9, 720, 1,  7 },
	{  70, 105, 200, 2220,  9, 12, 100, 60,   7, 1, 2, 20, 21,  9, 720, 1,  7 },
	{  43,  65, 200, 1380,  2,  4,  50, 60,  12, 2, 2, 20, 21,  9, 720, 1, 10 },
	{  43,  65, 200, 1380,  6,  8, 100, 60,  12, 2, 2, 20, 21,  9, 720, 1, 10 },
	{  90, 195, 200, 4680,  0,  0,   0, 60,   2, 1, 1, 30, 21,  9, 720, 1,  1 },
	{  90, 195, 200, 3120,  4,  8,  50, 60,   3, 1, 1, 30, 23, 11, 720, 1,  8 },
	{  60,  30, 200, 2880, 12, 16,  50, 60,   4, 1, 1, 30, 22,  9, 660, 1,  5 },
	{  90, 105, 200,  780,  0,  0,   0, 60,  10, 1, 2, 20, 22,  9, 660, 1,  9 },
	{ 105,  90, 200,  780,  1,  2,  50, 60,  18, 2, 3, 20, 22, 10, 720, 1, 12 },
	{  60,  90, 200, 1560,  6,  8, 100, 60,   9, 2, 2, 20, 22, 10, 720, 1, 10 },
	{  90, 195, 200, 4680,  0,  0,   0, 60,   3, 1, 1, 30, 22,  9, 660, 1,  7 }
};

const TamaStageParams &Tama7thPlugin::getStageParams(uint32 stage) const {
	if (stage >= kTama7thStageCount) {
		warning("Tama7thPlugin::getStageParams(): invalid growth stage %u", stage);
		return kTama7thStageParams[kTamaStageEgg];
	}

	return kTama7thStageParams[stage];
}

void Tama7thPlugin::petArmTimer(TamaPet *pet, TamaTimer &timer) {
	pet->activations++;
	timer.value = 1;
	timer.countdown = timer.reset;
	timer.step++;
}

void Tama7thPlugin::petOnPoopTimer(TamaPet *pet, int32 code) {
	int32 penalty = 0;

	if (petApplyCareCenterForgiveness(pet, code) == kTamaTimerExpired) {
		pet->poopCount++;

		if (pet->poopCount == kTama7thFirstPenaltyPoopCount)
			penalty = kTama7thFirstPoopPenalty;
		else if (pet->poopCount == kTama7thSecondPenaltyPoopCount)
			penalty = kTama7thSecondPoopPenalty;
		else if (pet->poopCount >= kTama7thSicknessPoopCount)
			penalty = kTama7thLastPoopPenalty;

		if (penalty < pet->health.value)
			pet->health.value -= penalty;
		else
			pet->health.value = 0;
	}

	pet->poopAlarm.countdown = pet->poopAlarm.reset;
	pet->poopAlarm.value = 1;
	petNotifyScriptEvent(pet, kTamaEventPoop, pet->poopCount);

	if (pet->poopCount >= kTama7thSicknessPoopCount && !pet->sicknessAlarm.value && !pet->health.value) {
		pet->health.countdown = 1;
		petTickSteppedTimer(pet, pet->health, &Tama7thPlugin::petOnSicknessTimer);
	}

	petNotifyCareCenterComfort(pet);
}

int32 Tama7thPlugin::petApplyCareCenterForgiveness(TamaPet *pet, int32 code) {
	if (pet->inCareCenter && code == kTamaTimerExpired && (int32)_host->random15Bit() % 100 <= pet->careCenterForgiveness.value)
		return kTamaTimerAnswered;

	return code;
}

void Tama7thPlugin::petTickSteppedTimer(TamaPet *pet, TamaTimer &timer, TamaTimerCallback callback) {
	timer.countdown--;
	if (timer.countdown > 0)
		return;

	if (timer.step < timer.value) {
		timer.value -= timer.step;
	} else {
		timer.value = 0;

		if (callback)
			(this->*callback)(pet, kTamaTimerLimit);
	}

	timer.countdown = timer.reset;
}

void Tama7thPlugin::petNotifyCareCenterComfort(TamaPet *pet) {
	if (!pet->inCareCenter)
		return;

	int32 comfortable = 1;
	if (pet->sicknessAlarm.value || pet->poopCount >= kTama7thUncomfortablePoopCount)
		comfortable = 0;

	petNotifyScriptEvent(pet, kTamaEventCareCenterComfort, comfortable);
}

void Tama7thPlugin::petSetCareCenterState(TamaPet *pet, int32 state) {
	if (state == kTamaCareCenterEnter) {
		pet->inCareCenter = 1;
		pet->careCenterStay.value = 1;
		pet->careCenterStay.countdown = pet->careCenterStay.reset;
		pet->careCenterForgiveness.reset = kTama7thForgivenessMinutes;
		pet->careCenterForgiveness.countdown = kTama7thForgivenessMinutes;
		pet->careCenterForgiveness.step = kTama7thForgivenessStep;
		pet->careCenterForgiveness.value = kTama7thForgivenessPercent;
	} else {
		pet->inCareCenter = 0;
	}

	petNotifyStateEvents(pet);
}

void Tama7thPlugin::petDecayHeartPeriods(TamaPet *pet, int32 code) {
	const TamaStageParams &params = getStageParams(pet->stage);

	petArmTimer(pet, pet->ageingAlarm);

	int32 period = pet->hungerHearts.reset + kTama7thHeartDecayPercent * params.hungerMinutes / 100;
	if (period < kTama7thMinHeartMinutes)
		period = kTama7thMinHeartMinutes;

	if (pet->hungerAlarm.reset >= period)
		pet->hungerAlarm.reset = period - 1;

	pet->hungerHearts.reset = period;

	period = pet->happyHearts.reset + kTama7thHeartDecayPercent * params.happyMinutes / 100;
	if (period < kTama7thMinHeartMinutes)
		period = kTama7thMinHeartMinutes;

	if (pet->unhappyAlarm.reset >= period)
		pet->unhappyAlarm.reset = period - 1;

	pet->happyHearts.reset = period;
}

void Tama7thPlugin::petStopTimerAndCountCare(TamaPet *pet, TamaTimer &timer, bool count, bool ignoredMisbehaviour) {
	timer.value = 0;

	if (!count)
		return;

	pet->careEvents++;

	if (ignoredMisbehaviour)
		pet->ignoredMisbehaveCount++;
	else
		pet->badCareCount++;
}

void Tama7thPlugin::petEnterGrowthStage(TamaPet *pet, uint32 stage) {
	pet->autoSaveAlarm.reset = kTama7thAutoSaveMinutes;
	pet->autoSaveAlarm.value = 1;

	const TamaStageParams &params = getStageParams(stage);
	int32 oldStage = pet->stage;

	pet->autoSaveAlarm.countdown = 0;

	if (stage == kTamaStageBaby) {
		pet->babyHungerAlarm.reset = kTama7thBabyHungerRepeatMinutes;
		pet->hungerAlarm.reset = kTama7thBabyCallMinutes;
		pet->unhappyAlarm.reset = kTama7thBabyCallMinutes;
		pet->babyUnhappyAlarm.reset = kTama7thBabyUnhappyRepeatMinutes;
		pet->happyHearts.countdown = kTama7thBabyFirstHappyMinutes;
		pet->lightAlarm.reset = kTama7thBabyCallMinutes;
		pet->hungerHearts.countdown = 0;
		pet->health.countdown = kTama7thBabyFirstHealthMinutes;
		petArmTimer(pet, pet->hungerAlarm);
	} else {
		pet->hungerAlarm.reset = kTama7thCallMinutes;
		pet->unhappyAlarm.reset = kTama7thCallMinutes;
		pet->babyHungerAlarm.value = 0;
		pet->babyUnhappyAlarm.value = 0;
		pet->lightAlarm.reset = kTama7thCallMinutes;
	}

	pet->misbehaveAlarm.reset = kTama7thCallMinutes;
	pet->stage = stage;
	pet->sicknessCount = 0;
	pet->badCareCount = 0;
	pet->ignoredMisbehaveCount = 0;
	pet->sicknessAlarm.reset = kTama7thSicknessMinutes;
	pet->careCenterStay.reset = kTama7thCareCenterMinutes;
	pet->starvationAlarm.reset = kTama7thStarvationMinutes;
	pet->hungerHearts.reset = params.hungerMinutes;
	pet->hungerHearts.step = 1;
	pet->happyHearts.reset = params.happyMinutes;
	pet->happyHearts.step = 1;
	pet->sicknessesAllowed = params.sicknessesAllowed;
	pet->dosesNeeded = params.dosesNeeded;
	pet->health.reset = params.healthMinutes;
	pet->health.step = params.healthStep;
	pet->weight = params.weight;
	pet->weightBase = params.weight;
	pet->growthAlarm.value = 1;
	pet->growthAlarm.countdown = params.stageMinutes;
	pet->poopAlarm.value = params.poopMinutes;
	pet->poopAlarm.countdown = params.poopMinutes;
	pet->poopAlarm.reset = params.poopMinutes;
	pet->misbehaveEnabled = params.misbehaveDivisorMax;
	pet->indiscipline = params.indisciplineStart;
	pet->unused11B = 0;
	pet->misbehaveAlarm.value = 0;

	if (params.misbehaveDivisorMax != 0 && params.misbehaveDivisorMin != 0) {
		int32 divisor = randomInRange(params.misbehaveDivisorMin, params.misbehaveDivisorMax);

		pet->misbehaveInterval = params.stageMinutes / divisor;
		pet->misbehaveCountdown = params.stageMinutes / divisor;
	}

	if (params.sleepMinutes != 0) {
		pet->hasSleepSchedule = 1;

		if (params.bedHour != 0 && params.wakeHour != 0) {
			pet->sleepStartHour = params.bedHour;
			pet->sleepStartMinute = 0;
			pet->sleepEndHour = params.wakeHour;
			pet->sleepWindowActive = 1;
			pet->sleepEndMinute = 0;
		} else {
			int32 delay = randomInRange(kTama7thBabySleepWindowMargin, params.stageMinutes - kTama7thBabySleepWindowMargin);

			TamaDateTime start = pet->simulatedTime;
			advanceDateTimeByMinutesDelta(start, delay);

			TamaDateTime end = start;
			advanceDateTimeByMinutesDelta(end, params.sleepMinutes);

			pet->sleepWindowActive = 1;
			pet->sleepStartHour = start.hour;
			pet->sleepStartMinute = start.minute;
			pet->sleepEndHour = end.hour;
			pet->sleepEndMinute = end.minute;
		}
	} else {
		pet->hasSleepSchedule = 0;
	}

	pet->luckPercent = params.luckPercent;

	if (oldStage == kTamaStageEgg && pet->stage != kTamaStageEgg)
		petNotifyScriptEvent(pet, kTamaEventWokeUp, 0);

	petNotifyScriptEvent(pet, kTamaEventStage, mapGrowthStageToIconIndex(stage));
	petUpdateSleepState(pet);
}

void Tama7thPlugin::petUpdateSleepState(TamaPet *pet) {
	if (!pet->hasSleepSchedule)
		return;

	bool asleep = (pet->awake == 0);
	bool inWindow = petIsInSleepWindow(pet, pet->sleepWindowActive);

	if (!asleep) {
		if (!inWindow)
			return;

		pet->awake = 0;

		if (pet->stage != kTamaStageBaby) {
			pet->sleepEndMinute = 0;
			pet->sleepEndHour = getStageParams(pet->stage).wakeHour;
		}

		if (!pet->inCareCenter)
			petNotifyScriptEvent(pet, kTamaEventFellAsleep, 0);

		if (!pet->lightOff) {
			petArmTimer(pet, pet->lightAlarm);
			petNotifyScriptEvent(pet, kTamaEventAlertStarted, kTamaAlertLight);
		}
	} else {
		if (inWindow)
			return;

		bool lightWasOff = (pet->lightOff != 0);

		if (pet->stage != kTamaStageBaby) {
			pet->sleepStartMinute = 0;
			pet->sleepStartHour = getStageParams(pet->stage).bedHour;
		}

		pet->awake = 1;
		pet->lightOff = 0;
		pet->age++;

		if (!pet->inCareCenter)
			petNotifyScriptEvent(pet, kTamaEventWokeUp, 0);

		if (lightWasOff)
			petNotifyScriptEvent(pet, kTamaEventLight, 1);
	}
}

bool Tama7thPlugin::petIsInSleepWindow(const TamaPet *pet, int32 active) const {
	uint16 startHour = 0;
	uint16 endHour = 0;
	uint16 hour = 0;

	if (active != 0) {
		startHour = pet->sleepStartHour;
		endHour = pet->sleepEndHour;
		hour = pet->simulatedTime.hour;
	}

	return isTimeOfDayInRange(startHour, pet->sleepStartMinute, endHour, pet->sleepEndMinute, hour, pet->simulatedTime.minute);
}

void Tama7thPlugin::petAdvanceGrowthStageOrStartAgeing(TamaPet *pet, int32 code) {
	int32 next = -1;
	int32 bad = pet->badCareCount;
	int32 ignored = pet->ignoredMisbehaveCount;

	pet->growthAlarm.value = 0;

	uint32 stage = pet->stage;

	switch (stage) {
	case 0:
		next = 1;
		break;
	case 1:
		next = 2;
		break;
	case 2:
		if (bad <= 2 && ignored <= 1)
			next = 3;
		else if (bad <= 2 && ignored >= 2)
			next = 4;
		else if (bad <= 3 && ignored <= 1)
			next = 5;
		else
			next = 6;
		break;
	case 3:
		if (bad <= 2 && ignored == 0)
			next = 7;
		else if (bad <= 2 && ignored == 1)
			next = 8;
		else if (bad <= 2 && ignored >= 2)
			next = 9;
		else if (bad >= 3 && ignored <= 1)
			next = 10;
		else if (bad >= 3 && (ignored == 2 || ignored == 3))
			next = 11;
		else
			next = 12;
		break;
	case 4:
		if (bad <= 3 && ignored <= 1)
			next = 8;
		else if (bad <= 3 && ignored >= 2)
			next = 9;
		else if (bad >= 4 && ignored <= 7)
			next = 11;
		else
			next = 12;
		break;
	case 5:
		if (bad <= 2 && ignored <= 1)
			next = 10;
		else if (bad <= 2 && ignored == 2)
			next = 11;
		else
			next = 12;
		break;
	case 6:
		next = 11;
		if (ignored > 5)
			next = 12;
		break;
	case 9:
		if (bad <= 5 && ignored == 0)
			next = 13;
		break;
	default:
		break;
	}

	if (next != -1) {
		petEnterGrowthStage(pet, next);
		return;
	}

	pet->ageingAlarm.reset = kTama7thMinutesPerDay - getStageParams(stage).sleepMinutes;
	petArmTimer(pet, pet->ageingAlarm);
}

int32 Tama7thPlugin::petSetDead(TamaPet *pet, int32 cause) {
	pet->dead = 1;
	pet->deathCause = kTamaDeathStoredNeglect;

	if (cause != kTamaDeathNeglect)
		pet->deathCause = cause;

	pet->awake = 1;
	pet->lightOff = 0;
	pet->inCareCenter = 0;
	pet->poopCount = 0;
	petNotifyScriptEvent(pet, kTamaEventDied, cause);
	petNotifyScriptEvent(pet, kTamaEventRefresh, 0);

	return tamagoSave(pet);
}

void Tama7thPlugin::petOnStarvationTimer(TamaPet *pet, int32 code) {
	if (code == kTamaTimerExpired)
		petSetDead(pet, kTamaDeathNeglect);
	else if (code == kTamaTimerAnswered)
		petStopTimerAndCountCare(pet, pet->starvationAlarm, false, false);
}

bool Tama7thPlugin::petHasPendingAlert(const TamaPet *pet) const {
	return pet->hungerAlarm.value || pet->unhappyAlarm.value || pet->misbehaveAlarm.value || pet->sicknessAlarm.value || pet->lightAlarm.value;
}

void Tama7thPlugin::petOnLightTimer(TamaPet *pet, int32 code) {
	int32 result = petApplyCareCenterForgiveness(pet, code);

	if (result == kTamaTimerExpired) {
		petStopTimerAndCountCare(pet, pet->lightAlarm, true, false);

		if (pet->happyHearts.value > 0)
			pet->happyHearts.value--;

		petNotifyScriptEvent(pet, kTamaEventAlertEnded, kTamaAlertLight);
	} else if (result == kTamaTimerAnswered) {
		petStopTimerAndCountCare(pet, pet->lightAlarm, false, false);
		pet->lightOff = 1;
		petNotifyScriptEvent(pet, kTamaEventAlertEnded, kTamaAlertLight);
		petNotifyScriptEvent(pet, kTamaEventLight, 0);
	}
}

void Tama7thPlugin::petOnUnhappyTimer(TamaPet *pet, int32 code) {
	int32 result = petApplyCareCenterForgiveness(pet, code);

	if (result == kTamaTimerLimit) {
		petArmTimer(pet, pet->unhappyAlarm);
		petNotifyScriptEvent(pet, kTamaEventAlertStarted, kTamaAlertUnhappy);
	} else if (result == kTamaTimerExpired) {
		petStopTimerAndCountCare(pet, pet->unhappyAlarm, true, false);
		petNotifyScriptEvent(pet, kTamaEventAlertEnded, kTamaAlertUnhappy);

		if (pet->stage == kTamaStageBaby)
			petArmTimer(pet, pet->babyUnhappyAlarm);
		else if (pet->ageingAlarm.value && pet->badCareCount > kTama7thMaxBadCareCount)
			petSetDead(pet, kTamaDeathNeglect);
	} else if (result == kTamaTimerAnswered) {
		pet->babyUnhappyAlarm.value = 0;
		petStopTimerAndCountCare(pet, pet->unhappyAlarm, false, false);
		petNotifyScriptEvent(pet, kTamaEventAlertEnded, kTamaAlertUnhappy);

		if (pet->inCareCenter)
			pet->happyHearts.value = kTama7thMaxHearts;
	}
}

void Tama7thPlugin::petRearmUnhappyAlert(TamaPet *pet, int32 code) {
	pet->babyUnhappyAlarm.value = 0;
	petArmTimer(pet, pet->unhappyAlarm);
	petNotifyScriptEvent(pet, kTamaEventAlertStarted, kTamaAlertUnhappy);
}

void Tama7thPlugin::petAutoSave(TamaPet *pet, int32 code) {
	pet->autoSaveAlarm.value = 1;
	pet->autoSaveAlarm.countdown = pet->autoSaveAlarm.reset;

	if (pet->ready != 0)
		tamagoSave(pet);
}

void Tama7thPlugin::petRearmHungerAlert(TamaPet *pet, int32 code) {
	pet->babyHungerAlarm.value = 0;
	petArmTimer(pet, pet->hungerAlarm);
	petNotifyScriptEvent(pet, kTamaEventAlertStarted, kTamaAlertHunger);
}

void Tama7thPlugin::petNotifyScriptEvent(TamaPet *pet, int32 event, int32 parameter) {
	if (pet->ready == 0 || pet->eventScript == 0)
		return;

	if (pet->inCareCenter && (event == kTamaEventAlertStarted || event == kTamaEventAlertEnded))
		return;

	if (pet->closed) {
		warning("Tama7thPlugin::petNotifyScriptEvent(): the pet '%s' was closed, event %d is not sent", pet->name, event);
		return;
	}

	if (event == kTamaEventAlertStarted)
		pet->timeAcceleration = 1;

	const int32 arguments[] = { pet->handle, event, parameter };
	_host->runMessage(pet->eventScript, arguments, ARRAYSIZE(arguments));
}

void Tama7thPlugin::petTickGrowthTimer(TamaPet *pet) {
	petTickAlarm(pet, pet->growthAlarm, &Tama7thPlugin::petAdvanceGrowthStageOrStartAgeing);
}

void Tama7thPlugin::petTickAlarm(TamaPet *pet, TamaTimer &timer, TamaTimerCallback callback) {
	if (!timer.value)
		return;

	timer.countdown--;
	if (timer.countdown > 0)
		return;

	timer.value = 0;
	(this->*callback)(pet, kTamaTimerExpired);
}

void Tama7thPlugin::petTick(TamaPet *pet) {
	if (pet->dead || pet->paused)
		return;

	if (pet->inCareCenter) {
		petTickAlarm(pet, pet->careCenterStay, &Tama7thPlugin::petSetCareCenterState);
		petTickSteppedTimer(pet, pet->careCenterForgiveness, nullptr);
	}

	if (pet->stage == kTamaStageEgg) {
		petTickGrowthTimer(pet);
	} else {
		petTickAlarm(pet, pet->lightAlarm, &Tama7thPlugin::petOnLightTimer);
		petUpdateSleepState(pet);

		if (pet->stage != kTamaStageBaby) {
			if (pet->awake && pet->starvationAlarm.value)
				petTickAlarm(pet, pet->starvationAlarm, &Tama7thPlugin::petOnStarvationTimer);

			if (pet->awake && pet->hungerAlarm.value)
				petTickAlarm(pet, pet->hungerAlarm, &Tama7thPlugin::petOnHungerTimer);
		} else {
			int32 repeating = pet->babyHungerAlarm.value;

			if (pet->awake && repeating)
				petTickAlarm(pet, pet->babyHungerAlarm, &Tama7thPlugin::petRearmHungerAlert);

			if (pet->awake && pet->starvationAlarm.value)
				petTickAlarm(pet, pet->starvationAlarm, &Tama7thPlugin::petOnStarvationTimer);

			if (pet->awake && pet->hungerAlarm.value && !repeating)
				petTickAlarm(pet, pet->hungerAlarm, &Tama7thPlugin::petOnHungerTimer);
		}

		if (pet->awake)
			petTickSteppedTimer(pet, pet->hungerHearts, &Tama7thPlugin::petOnHungerTimer);

		if (pet->stage != kTamaStageBaby) {
			if (pet->awake && pet->unhappyAlarm.value)
				petTickAlarm(pet, pet->unhappyAlarm, &Tama7thPlugin::petOnUnhappyTimer);
		} else {
			int32 repeating = pet->babyUnhappyAlarm.value;

			if (pet->awake && repeating)
				petTickAlarm(pet, pet->babyUnhappyAlarm, &Tama7thPlugin::petRearmUnhappyAlert);

			if (pet->awake && pet->unhappyAlarm.value && !repeating)
				petTickAlarm(pet, pet->unhappyAlarm, &Tama7thPlugin::petOnUnhappyTimer);
		}

		if (pet->awake)
			petTickSteppedTimer(pet, pet->happyHearts, &Tama7thPlugin::petOnUnhappyTimer);

		if (pet->awake && pet->poopAlarm.value)
			petTickAlarm(pet, pet->poopAlarm, &Tama7thPlugin::petOnPoopTimer);

		if (pet->awake)
			petTickMisbehaviourTimers(pet);

		if (pet->awake && pet->sicknessAlarm.value)
			petTickAlarm(pet, pet->sicknessAlarm, &Tama7thPlugin::petOnSicknessTimer);

		if (pet->awake && pet->sicknessesAllowed > pet->sicknessCount)
			petTickSteppedTimer(pet, pet->health, &Tama7thPlugin::petOnSicknessTimer);

		if (pet->awake)
			petTickAlarm(pet, pet->growthAlarm, &Tama7thPlugin::petAdvanceGrowthStageOrStartAgeing);

		if (pet->awake && pet->ageingAlarm.value)
			petTickAlarm(pet, pet->ageingAlarm, &Tama7thPlugin::petDecayHeartPeriods);
	}

	if (pet->ready != 0)
		petTickAlarm(pet, pet->autoSaveAlarm, &Tama7thPlugin::petAutoSave);
}

void Tama7thPlugin::petTickMisbehaviourTimers(TamaPet *pet) {
	if (!pet->misbehaveEnabled)
		return;

	if (pet->misbehaveCountdown) {
		pet->misbehaveCountdown--;
	} else if (!petHasPendingAlert(pet)) {
		pet->misbehaveCountdown = pet->misbehaveInterval;
		petOnMisbehaviourTimer(pet, kTamaTimerLimit);
	}

	if (pet->misbehaveAlarm.value) {
		if (pet->misbehaveAlarm.countdown)
			pet->misbehaveAlarm.countdown--;
		else
			petOnMisbehaviourTimer(pet, kTamaTimerExpired);
	}
}

int32 Tama7thPlugin::randomInRange(int32 first, int32 last) {
	if (last - first == -1)
		return first;

	return (int32)_host->random15Bit() % (last - first + 1) + first;
}

void Tama7thPlugin::petOnSicknessTimer(TamaPet *pet, int32 code) {
	if (pet->inCareCenter && code == kTamaTimerExpired)
		code = kTamaTimerAnswered;

	if (code == kTamaTimerLimit) {
		pet->sicknessCount++;
		pet->dosesGiven = 0;

		if (pet->sicknessCount < kTama7thFatalSicknessCount) {
			petArmTimer(pet, pet->sicknessAlarm);
			petNotifyScriptEvent(pet, kTamaEventAlertStarted, kTamaAlertSickness);
			petNotifyCareCenterComfort(pet);
		} else {
			petSetDead(pet, kTamaDeathNeglect);
		}
	} else if (code == kTamaTimerExpired) {
		petStopTimerAndCountCare(pet, pet->sicknessAlarm, true, false);
		petSetDead(pet, kTamaDeathNeglect);
	} else if (code == kTamaTimerAnswered) {
		petStopTimerAndCountCare(pet, pet->sicknessAlarm, false, false);
		petNotifyScriptEvent(pet, kTamaEventAlertEnded, kTamaAlertSickness);
		petNotifyCareCenterComfort(pet);
	}
}

void Tama7thPlugin::petOnHungerTimer(TamaPet *pet, int32 code) {
	int32 result = petApplyCareCenterForgiveness(pet, code);

	if (result == kTamaTimerLimit) {
		if (!pet->starvationAlarm.value)
			petArmTimer(pet, pet->starvationAlarm);

		petArmTimer(pet, pet->hungerAlarm);
		petNotifyScriptEvent(pet, kTamaEventAlertStarted, kTamaAlertHunger);
	} else if (result == kTamaTimerExpired) {
		petStopTimerAndCountCare(pet, pet->hungerAlarm, true, false);
		petNotifyScriptEvent(pet, kTamaEventAlertEnded, kTamaAlertHunger);

		if (pet->stage == kTamaStageBaby)
			petArmTimer(pet, pet->babyHungerAlarm);
		else if (pet->ageingAlarm.value && pet->badCareCount > kTama7thMaxBadCareCount)
			petSetDead(pet, kTamaDeathNeglect);
	} else if (result == kTamaTimerAnswered) {
		pet->babyHungerAlarm.value = 0;
		petStopTimerAndCountCare(pet, pet->starvationAlarm, false, false);
		petStopTimerAndCountCare(pet, pet->hungerAlarm, false, false);
		petNotifyScriptEvent(pet, kTamaEventAlertEnded, kTamaAlertHunger);

		if (pet->inCareCenter)
			pet->hungerHearts.value = kTama7thMaxHearts;
	}
}

void Tama7thPlugin::petNotifyStateEvents(TamaPet *pet) {
	if (pet->dead) {
		petNotifyScriptEvent(pet, kTamaEventDead, 0);
		petNotifyScriptEvent(pet, kTamaEventStage, mapGrowthStageToIconIndex(pet->stage));
	} else if (pet->stage == kTamaStageEgg) {
		petNotifyScriptEvent(pet, kTamaEventEgg, 0);
	} else if (pet->inCareCenter) {
		petNotifyScriptEvent(pet, kTamaEventCareCenter, 0);
		petNotifyScriptEvent(pet, kTamaEventStage, mapGrowthStageToIconIndex(pet->stage));
		petNotifyCareCenterComfort(pet);
	} else {
		if (pet->awake)
			petNotifyScriptEvent(pet, kTamaEventAwake, pet->lightOff);
		else
			petNotifyScriptEvent(pet, kTamaEventAsleep, pet->lightOff);

		petNotifyScriptEvent(pet, kTamaEventStage, mapGrowthStageToIconIndex(pet->stage));
		petNotifyScriptEvent(pet, kTamaEventLight, pet->lightOff);
		petNotifyScriptEvent(pet, kTamaEventRefresh, 0);
	}
}

void Tama7thPlugin::petOnMisbehaviourTimer(TamaPet *pet, int32 code) {
	int32 result = petApplyCareCenterForgiveness(pet, code);

	if (result == kTamaTimerLimit) {
		petArmTimer(pet, pet->misbehaveAlarm);
		petNotifyScriptEvent(pet, kTamaEventAlertStarted, kTamaAlertMisbehaviour);
	}

	if (result == kTamaTimerExpired) {
		petStopTimerAndCountCare(pet, pet->misbehaveAlarm, true, true);
		petNotifyScriptEvent(pet, kTamaEventAlertEnded, kTamaAlertMisbehaviour);
	} else if (result == kTamaTimerAnswered) {
		petStopTimerAndCountCare(pet, pet->misbehaveAlarm, false, true);
		petNotifyScriptEvent(pet, kTamaEventAlertEnded, kTamaAlertMisbehaviour);
	}
}

int32 Tama7thPlugin::tamagoGoHome(TamaPet *pet, int32 cause) {
	if (!pet) {
		warning("Tama7thPlugin::tamagoGoHome(): invalid pet");
		return 0;
	}

	return petSetDead(pet, cause);
}

int32 Tama7thPlugin::actionClearPoopCount(TamaPet *pet) {
	pet->poopCount = 0;
	petNotifyScriptEvent(pet, kTamaEventRefresh, 0);

	return 1;
}

int32 Tama7thPlugin::actionWakeUp(TamaPet *pet) {
	if (!petCanBeWokenUp(pet))
		return 0;

	TamaDateTime sleepEnd = pet->simulatedTime;
	sleepEnd.hour = pet->sleepEndHour;
	sleepEnd.minute = pet->sleepEndMinute;

	int32 delta = 0;
	if (computeDateTimeDeltaMinutes(sleepEnd, pet->simulatedTime, delta)) {
		uint32 awakeMinutes = kTama7thMinutesPerDay - getStageParams(pet->stage).sleepMinutes;

		TamaDateTime sleepStart = pet->simulatedTime;
		advanceDateTimeByMinutesDelta(sleepStart, awakeMinutes);

		pet->awake = 1;
		pet->sleepStartHour = sleepStart.hour;
		pet->age++;
		pet->sleepStartMinute = sleepStart.minute;
		pet->lightOff = 0;
		pet->sleepEndHour = pet->simulatedTime.hour;
		pet->sleepStartMinute = pet->simulatedTime.minute;
		petNotifyScriptEvent(pet, kTamaEventWokeUp, 0);
		petNotifyScriptEvent(pet, kTamaEventLight, 1);
	}

	return 1;
}

bool Tama7thPlugin::petCanBeWokenUp(const TamaPet *pet) const {
	if (isPetInEggStage(pet) || pet->dead || pet->inCareCenter || pet->awake || pet->stage == kTamaStageBaby)
		return false;

	uint16 hour = pet->simulatedTime.hour;

	return hour >= kTama7thEarliestWakeUpHour && pet->sleepEndHour >= hour;
}

int32 Tama7thPlugin::actionDiscipline(TamaPet *pet) {
	if (!tamagoQuery(pet, kTamaQueryCanDiscipline, 0))
		return 0;

	if (!pet->misbehaveAlarm.value || pet->sicknessAlarm.value)
		return 0;

	if (pet->indiscipline >= kTama7thDisciplineStep)
		pet->indiscipline -= kTama7thDisciplineStep;
	else
		pet->indiscipline = 0;

	petOnMisbehaviourTimer(pet, kTamaTimerAnswered);

	return 1;
}

int32 Tama7thPlugin::actionGiveMedicine(TamaPet *pet) {
	if (!tamagoQuery(pet, kTamaQueryCanGiveMedicine, 0) || !pet->sicknessAlarm.value)
		return 0;

	pet->dosesGiven++;

	if (pet->dosesNeeded <= pet->dosesGiven) {
		pet->health.value = kTama7thFullHealth;
		petOnSicknessTimer(pet, kTamaTimerAnswered);
	}

	return 1;
}

int32 Tama7thPlugin::actionSetLightSwitch(TamaPet *pet, int32 lightOff) {
	pet->lightOff = (byte)lightOff;

	if ((byte)lightOff && pet->lightAlarm.value)
		petOnLightTimer(pet, kTamaTimerAnswered);

	petNotifyScriptEvent(pet, kTamaEventLight, lightOff);

	return 1;
}

int32 Tama7thPlugin::actionFeed(TamaPet *pet) {
	if (!tamagoQuery(pet, kTamaQueryCanFeed, 0))
		return 0;

	if (pet->hungerHearts.value >= kTama7thMaxHearts || pet->misbehaveAlarm.value || pet->sicknessAlarm.value)
		return 0;

	pet->hungerHearts.value++;

	if (pet->stage != kTamaStageBaby && pet->weight < kTama7thMealWeightLimit)
		pet->weight++;

	if (pet->babyHungerAlarm.value)
		pet->babyHungerAlarm.value = 0;

	if (pet->starvationAlarm.value)
		pet->starvationAlarm.value = 0;

	if (pet->hungerAlarm.value)
		petOnHungerTimer(pet, kTamaTimerAnswered);
	else
		petNotifyScriptEvent(pet, kTamaEventRefresh, 0);

	return 1;
}

int32 Tama7thPlugin::actionGiveSnack(TamaPet *pet) {
	if (!tamagoQuery(pet, kTamaQueryCanFeed, 0))
		return 0;

	pet->snackCount++;

	if (pet->stage != kTamaStageBaby && pet->weight < kTama7thSnackWeightLimit)
		pet->weight += kTama7thSnackWeight;

	if (pet->snackCount % kTama7thSnacksPerHealthLoss == 0)
		pet->health.value -= kTama7thSnackHealthLoss;

	if (pet->happyHearts.value < kTama7thMaxHearts)
		pet->happyHearts.value++;

	if (pet->unhappyAlarm.value)
		petOnUnhappyTimer(pet, kTamaTimerAnswered);

	if (pet->babyUnhappyAlarm.value)
		pet->babyUnhappyAlarm.value = 0;

	petNotifyScriptEvent(pet, kTamaEventRefresh, 0);

	return 1;
}

int32 Tama7thPlugin::actionMiniGameResult(TamaPet *pet, bool won) {
	if (won && pet->happyHearts.value < kTama7thMaxHearts)
		pet->happyHearts.value++;

	if (won && pet->unhappyAlarm.value)
		petOnUnhappyTimer(pet, kTamaTimerAnswered);

	if (pet->stage != kTamaStageBaby && pet->weightBase < pet->weight)
		pet->weight--;

	petNotifyScriptEvent(pet, kTamaEventRefresh, 0);

	return 1;
}

bool Tama7thPlugin::petRollLuck(const TamaPet *pet) {
	return (int32)_host->random15Bit() % 100 <= pet->luckPercent;
}

bool Tama7thPlugin::isPetInEggStage(const TamaPet *pet) const {
	return pet->stage == kTamaStageEgg;
}

} // End of namespace Topgun
