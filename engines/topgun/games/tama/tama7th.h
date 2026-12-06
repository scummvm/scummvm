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

#ifndef TOPGUN_GAMES_TAMA_TAMA7TH_H
#define TOPGUN_GAMES_TAMA_TAMA7TH_H

#include "common/array.h"
#include "common/formats/winexe_pe.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kTama7thMaxArguments = 6,
	kTama7thStringOk = 0x2000,
	kTama7thStringExit = 0x2002,
	kTama7thStringHatchQuestion = 0x2003,
	kTama7thStringHatchNow = 0x2004,
	kTama7thStringHatchLater = 0x2005,
	kTama7thStringNicknamePrompt = 0x2006,
	kTama7thStringOwnerPrompt = 0x2007,
	kTama7thStringTitle = 0x2010,
	kTama7thStringInsertCd = 0x2011,
	kTama7thStringNicknameMissing = 0x2012,
	kTama7thStringConfirmNickname = 0x2013,
	kTama7thStringHatchLaterHint = 0x2015,
	kTama7thStringOpenFailed = 0x2016,
	kTama7thStringCreateFailed = 0x2017,
	kTama7thStringTryAgain = 0x2018,
	kTama7thStringNicknameInvalid = 0x2019,
	kTama7thStringNicknameInUse = 0x201A,
	kTama7thStringSendHome = 0x202B,
	kTama7thStringRenamed = 0x202C,
	kTama7thStringPrinterError = 0x202F,
	kTama7thStringNoMailService = 0x2030,
	kTama7thStringPostcardPrinted = 0x2032,
	kTama7thStringNicknameUnchanged = 0x2033,
	kTama7thStringCareCenterBeforeLeaving = 0x2035,
	kTama7thStringLeaveCareCenter = 0x2036,
	kTama7thStringInternetError = 0x2037,
	kTama7thStringClickOnEgg = 0x2038,
	kTama7thResourcePrintCaption = 0x3000,
	kTama7thPrintCaptionMissing = 100,
	kTama7thPrintJobNameSize = 60,
	kTama7thPrintFontPoints = 8,
	kTama7thScreenSaverPathSize = 261,
	kTama7thBoxTypeMask = 0x0F,
	kTama7thBoxOk = 0,
	kTama7thBoxYesNoCancel = 3,
	kTama7thBoxYesNo = 4,
	kTama7thBoxRetryCancel = 5,
	kTama7thBoxTryAgainStyle = 0x14,
	kTama7thBoxInsertCdStyle = 0x15,
	kTama7thBoxConfirmStyle = 0x24,
	kTama7thBoxWarningStyle = 0x30,
	kTama7thResultOk = 1,
	kTama7thResultCancel = 2,
	kTama7thResultRetry = 4,
	kTama7thResultYes = 6,
	kTama7thResultNo = 7,
	kTama7thDialogInit = 0x110,
	kTama7thDialogCommand = 0x111,
	kTama7thDialogItemOk = 1,
	kTama7thDialogItemExit = 2,
	kTama7thDialogItemNicknamePrompt = 3,
	kTama7thDialogItemOwnerPrompt = 4,
	kTama7thDialogItemNickname = 16,
	kTama7thDialogItemOwner = 17,
	kTama7thEditLimit = 40,
	kTama7thLanguageShift = 8,
	kTama7thMaxTitleLength = 255,
	kTama7thEditTextSize = 255,
	kTama7thMessageZoomed = 1,
	kTama7thMessageQueryClose = 2,
	kTama7thMessageCareCenter = 3,
	kTama7thMessageEnter = 4,
	kTama7thMaxIdleCallbacks = 2,
	kTama7thMidiChannelCount = 16,
	kTama7thMidiVoiceCount = 24,
	kTama7thMidiLastChannel = 15,
	kTama7thMidiDrumChannel = 9,
	kTama7thMidiRemappedDrumChannel = 15,
	kTama7thMidiDefaultFirstChannel = 0,
	kTama7thMidiDefaultLastChannel = 4,
	kTama7thMidiMaxProgramDistance = 140,
	kTama7thMidiMaxData = 0x7F,
	kTama7thMidiDefaultNote = 60,
	kTama7thMidiNoteOff = 0x80,
	kTama7thMidiNoteOn = 0x90,
	kTama7thMidiControlChange = 0xB0,
	kTama7thMidiProgramChange = 0xC0,
	kTama7thMidiPitchBend = 0xE0,
	kTama7thMidiPitchBendCenter = 0x2000,
	kTama7thMidiPitchBendLowBits = 0x7F,
	kTama7thMidiPitchBendHighBits = 0x3F80,
	kTama7thMidiPitchBendResult = 10,
	kTama7thFullVolume = 0xFFFF,
	kTama7thMaxVolumeLevel = 31,
	kTama7thVolumeIncrements = 32,
	kTama7thVolumeLevelShift = 11,
	kTama7thMonthsPerYear = 12,
	kTama7thHoursPerDay = 24,
	kTama7thMinutesPerHour = 60,
	kTama7thSecondsPerMinute = 60,
	kTama7thMillisecondsPerSecond = 1000,
	kTama7thMillisecondsPerMinute = 60000,
	kTama7thMillisecondsPerHour = 3600000,
	kTama7thMillisecondsPerDay = 86400000,
	kTama7thMinutesPerDay = 1440,
	kTama7thTimeDateFirstYear = 1900,
	kTama7thFirstDateYear = 1601,
	kTama7thNameSize = 64,
	kTama7thValueNameSize = 256,
	kTama7thPetSignature = 0x414D4154,
	kTama7thPetRecordSize = 0x1AF,
	kTama7thPetRecordUnused1A7Size = 16,
	kTama7thPetRecordUnused220Size = 4,
	kTama7thScrapSignature = 0x50524353,
	kTama7thScrapRecordSize = 180,
	kTama7thMaxScrapRecords = 100,
	kTama7thMaxCustomData = 0x100000,
	kTama7thMessagePrefixLength = 7,
	kTama7thMaxMessageLength = 255,
	kTama7thStageCount = 14,
	kTama7thMinTickMilliseconds = 200,
	kTama7thTimeAccelerationStep = 5,
	kTama7thAutoSaveMinutes = 5,
	kTama7thBabyHungerRepeatMinutes = 1,
	kTama7thBabyUnhappyRepeatMinutes = 2,
	kTama7thBabyCallMinutes = 2,
	kTama7thBabyFirstHappyMinutes = 2,
	kTama7thBabyFirstHealthMinutes = 40,
	kTama7thCallMinutes = 15,
	kTama7thSicknessMinutes = 360,
	kTama7thStarvationMinutes = 720,
	kTama7thCareCenterMinutes = 4320,
	kTama7thForgivenessMinutes = 780,
	kTama7thForgivenessStep = 5,
	kTama7thForgivenessPercent = 95,
	kTama7thBabySleepWindowMargin = 5,
	kTama7thEarliestWakeUpHour = 6,
	kTama7thHeartDecayPercent = -20,
	kTama7thMinHeartMinutes = 2,
	kTama7thMaxHearts = 4,
	kTama7thMealWeightLimit = 99,
	kTama7thSnackWeightLimit = 98,
	kTama7thSnackWeight = 2,
	kTama7thSnacksPerHealthLoss = 3,
	kTama7thSnackHealthLoss = 10,
	kTama7thFullHealth = 100,
	kTama7thDisciplineStep = 25,
	kTama7thMaxIndiscipline = 100,
	kTama7thIndisciplinePerMark = 5,
	kTama7thFatalSicknessCount = 3,
	kTama7thMaxBadCareCount = 5,
	kTama7thUncomfortablePoopCount = 3,
	kTama7thSecondPenaltyPoopCount = 7,
	kTama7thFirstPenaltyPoopCount = 6,
	kTama7thSicknessPoopCount = 8,
	kTama7thFirstPoopPenalty = 30,
	kTama7thSecondPoopPenalty = 50,
	kTama7thLastPoopPenalty = 100
};

enum TamaStage {
	kTamaStageEgg = 0,
	kTamaStageBaby = 1
};

enum TamaTimerCode {
	kTamaTimerLimit = 1,
	kTamaTimerAnswered = 2,
	kTamaTimerExpired = 3
};

enum TamaCareCenterState {
	kTamaCareCenterEnter = 1,
	kTamaCareCenterLeave = 2
};

enum TamaDeathCause {
	kTamaDeathSentHome = 1,
	kTamaDeathNeglect = 2,
	kTamaDeathStoredNeglect = 3
};

enum TamaAlert {
	kTamaAlertUnhappy = 1,
	kTamaAlertSickness = 2,
	kTamaAlertHunger = 4,
	kTamaAlertMisbehaviour = 8,
	kTamaAlertLight = 16
};

enum TamaEvent {
	kTamaEventEgg = 300,
	kTamaEventAsleep = 301,
	kTamaEventAwake = 302,
	kTamaEventCareCenter = 303,
	kTamaEventDead = 304,
	kTamaEventNewPet = 305,
	kTamaEventFellAsleep = 306,
	kTamaEventWokeUp = 307,
	kTamaEventDied = 309,
	kTamaEventPoop = 310,
	kTamaEventLight = 311,
	kTamaEventAlertStarted = 312,
	kTamaEventAlertEnded = 313,
	kTamaEventStage = 314,
	kTamaEventRefresh = 315,
	kTamaEventCareCenterComfort = 316
};

enum TamaAction {
	kTamaActionMeal = 200,
	kTamaActionSnack = 201,
	kTamaActionDiscipline = 202,
	kTamaActionMedicine = 203,
	kTamaActionClean = 206,
	kTamaActionGameWon = 207,
	kTamaActionGameLost = 208,
	kTamaActionFasterTime = 209,
	kTamaActionSlowerTime = 210,
	kTamaActionNormalTime = 211,
	kTamaActionSetCustomData = 212,
	kTamaActionSetTimeText = 213,
	kTamaActionSetTimeLeftScript = 214,
	kTamaActionLightSwitch = 215,
	kTamaActionPause = 216,
	kTamaActionSetEventScript = 217,
	kTamaActionSendHome = 218,
	kTamaActionCareCenter = 219,
	kTamaActionWakeUp = 220,
	kTamaActionNextStage = 230
};

enum TamaQuery {
	kTamaQueryHungerHearts = 101,
	kTamaQueryHappyHearts = 102,
	kTamaQueryDiscipline = 103,
	kTamaQueryWeight = 104,
	kTamaQueryCanPlay = 107,
	kTamaQueryCanDiscipline = 108,
	kTamaQueryCanClean = 109,
	kTamaQueryCanFeed = 110,
	kTamaQueryCanUseLight = 111,
	kTamaQueryCanGiveMedicine = 112,
	kTamaQueryDead = 113,
	kTamaQueryAlive = 114,
	kTamaQueryCanSwitchLight = 115,
	kTamaQueryCanUseCareCenter = 116,
	kTamaQueryCanWakeUp = 117,
	kTamaQueryDeathCause = 118,
	kTamaQueryGamesAllowed = 119,
	kTamaQueryIcon = 120,
	kTamaQueryLightOn = 121,
	kTamaQueryTimeText = 122,
	kTamaQueryHasCustomData = 123,
	kTamaQueryCustomData = 124,
	kTamaQueryAlerts = 125,
	kTamaQueryAge = 126,
	kTamaQueryPoopCount = 127,
	kTamaQueryIgnoredMisbehaveCount = 128,
	kTamaQueryBadCareCount = 129,
	kTamaQueryVariant = 130,
	kTamaQueryLuck = 131,
	kTamaQueryName = 132,
	kTamaQueryState = 133,
	kTamaQueryCreationDate = 134,
	kTamaQueryScrapCode = 135,
	kTamaQueryScrapText = 136,
	kTamaQueryComfortable = 137
};

enum TamaState {
	kTamaStateEgg = 2,
	kTamaStateAwake = 3,
	kTamaStateAsleep = 4,
	kTamaStateCareCenter = 5,
	kTamaStateDead = 6
};

enum TamaScrapOffset {
	kTamaScrapSignature = 0x00,
	kTamaScrapName = 0x04,
	kTamaScrapText = 0x44,
	kTamaScrapCode = 0x84,
	kTamaScrapCreationTime = 0x88,
	kTamaScrapStage = 0x98,
	kTamaScrapVariant = 0x9C,
	kTamaScrapWeight = 0xA0,
	kTamaScrapAge = 0xA4,
	kTamaScrapHungerHearts = 0xA8,
	kTamaScrapHappyHearts = 0xAC,
	kTamaScrapIndiscipline = 0xB0
};

class Tama7thNicknameDialog;
class Tama7thPlugin;
struct TamaPet;

typedef void (Tama7thPlugin::*TamaIdleCallback)();
typedef void (Tama7thPlugin::*TamaTimerCallback)(TamaPet *pet, int32 code);

struct TamaStageParams {
	int32 hungerMinutes;
	int32 happyMinutes;
	int32 poopMinutes;
	int32 stageMinutes;
	int32 misbehaveDivisorMin;
	int32 misbehaveDivisorMax;
	int32 indisciplineStart;
	int32 healthMinutes;
	int32 healthStep;
	int32 sicknessesAllowed;
	int32 dosesNeeded;
	int32 weight;
	uint16 bedHour;
	uint16 wakeHour;
	uint16 sleepMinutes;
	int32 unused36;
	int32 luckPercent;
};

struct TamaMidiVoice {
	bool active = false;
	uint32 channel = 0;
	uint32 program = 0;
	uint32 note = 0;
	uint32 startTime = 0;
	uint32 duration = 0;
};

struct TamaDateTime {
	uint16 year = 0;
	uint16 month = 0;
	uint16 dayOfWeek = 0;
	uint16 day = 0;
	uint16 hour = 0;
	uint16 minute = 0;
	uint16 second = 0;
	uint16 milliseconds = 0;

	void load(const byte *data);
	void store(byte *data) const;
};

struct TamaTimer {
	int32 value = 0;
	int32 countdown = 0;
	int32 reset = 0;
	int32 step = 0;

	void load(const byte *data);
	void store(byte *data) const;
};

struct TamaPet {
	int32 handle = 0;
	bool closed = false;

	uint32 signature = 0;
	char name[kTama7thNameSize] = {};
	int32 eventScript = 0;
	byte paused = 0;
	int32 ready = 0;
	int32 timeAcceleration = 0;
	TamaTimer autoSaveAlarm;

	byte reserved = 0;
	byte awake = 0;
	byte unused77 = 0;
	byte lightOff = 0;
	byte inCareCenter = 0;
	byte dead = 0;
	int32 deathCause = 0;
	int32 stage = 0;
	int32 variant = 0;
	TamaTimer hungerHearts;
	TamaTimer hungerAlarm;
	TamaTimer babyHungerAlarm;
	TamaTimer starvationAlarm;
	TamaTimer happyHearts;
	TamaTimer babyUnhappyAlarm;
	TamaTimer unhappyAlarm;
	TamaTimer poopAlarm;
	int32 poopCount = 0;
	int32 indiscipline = 0;
	int32 misbehaveInterval = 0;
	int32 misbehaveCountdown = 0;
	int32 misbehaveEnabled = 0;
	int32 unused11B = 0;
	TamaTimer misbehaveAlarm;
	int32 sicknessCount = 0;
	int32 dosesGiven = 0;
	int32 dosesNeeded = 0;
	int32 sicknessesAllowed = 0;
	TamaTimer health;
	TamaTimer sicknessAlarm;
	int32 weight = 0;
	int32 weightBase = 0;
	TamaTimer growthAlarm;
	TamaTimer ageingAlarm;
	TamaTimer careCenterStay;
	TamaTimer careCenterForgiveness;
	byte unused1A7[kTama7thPetRecordUnused1A7Size] = {};
	TamaTimer lightAlarm;
	byte hasSleepSchedule = 0;
	uint16 sleepStartHour = 0;
	uint16 sleepStartMinute = 0;
	uint16 sleepEndHour = 0;
	uint16 sleepEndMinute = 0;
	int32 sleepWindowActive = 0;
	int32 luckPercent = 0;
	int32 age = 0;
	TamaDateTime lastRealTime;
	TamaDateTime simulatedTime;
	TamaDateTime creationTime;
	int32 snackCount = 0;
	int32 activations = 0;
	int32 careEvents = 0;
	int32 badCareCount = 0;
	int32 ignoredMisbehaveCount = 0;
	byte unused220[kTama7thPetRecordUnused220Size] = {};

	int32 timeTextResource = 0;
	int32 timeLeftScript = 0;
	int32 lastTimeLeft = 0;
	Common::Array<int32> customData;

	void loadRecord(const byte *data);
	void storeRecord(byte *data) const;
};

struct TamaScrapRecord {
	int32 handle = 0;
	byte data[kTama7thScrapRecordSize] = {};
};

struct Tama7thContext {
	~Tama7thContext();

	bool initialized = false;
	bool selfLoaded = false;

	Common::Array<TamaPet *> pets;
	Common::Array<TamaScrapRecord> scrapRecords;
	int32 lastHandle = 0;
	uint32 lastIdleTickTime = 0;

	uint32 midiDrumChannel = 0;
	uint32 midiFirstChannel = 0;
	uint32 midiLastChannel = 0;
	uint32 midiChannelTable[kTama7thMidiChannelCount] = {};
	bool midiActive = false;
	TamaMidiVoice midiVoices[kTama7thMidiVoiceCount];

	TamaIdleCallback idleCallbacks[kTama7thMaxIdleCallbacks] = {};
	uint32 idleCallbackCount = 0;

	bool windowAttached = false;
	int32 activeScriptId = 0;
	bool sizeMismatch = false;
	uint32 canvasWidth = 0;
	uint32 canvasHeight = 0;
	uint32 maxViewportWidth = 0;
	uint32 maxViewportHeight = 0;
	bool lastZoomed = false;
	uint32 dialogLanguage = 0;
	int32 nameVariable = 0;
	int32 descriptionVariable = 0;
	bool printBusy = false;
};

class Tama7thPlugin : public Plugin32 {
	friend class Tama7thNicknameDialog;

public:
	Tama7thPlugin(PluginServices32 *host, const Common::String &fileName);
	~Tama7thPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;
	void tick() override;
	void sceneEvent(uint16 mode, const char *name) override;
	int32 hostWindowCallback(uint32 message, uint32 wParam, uint32 lParam) override;
	bool editCtrlSubclassProc(uint32 window, uint32 message, uint32 wParam) override;

private:
	PluginServices32 *_host;
	Common::String _fileName;
	Common::PEResources _resources;
	Tama7thContext *_context = nullptr;

	// Lifecycle
	bool createContext();
	bool initializeContext();
	void freeContext();
	void shutdownContext();
	void makePersistent();
	void addOrReleaseSelfReference(bool add);

	// Idle callbacks
	bool registerIdleCallback(TamaIdleCallback callback);
	void unregisterIdleCallback(TamaIdleCallback callback);

	// Messages
	int32 messageFormat(int32 text, int32 resource, int32 line);

	// Dialogs
	int32 messageBoxScriptStringArg(uint32 caption, uint32 text, int32 argument, uint32 style, bool format);
	int32 messageBoxRawArg(uint32 caption, uint32 text, const char *argument, uint32 style, bool format);
	int32 showMessageBox(const Common::String &caption, const Common::String &text, uint32 style);
	int32 hatchNowOrLaterDialogProc();
	void setDlgItemTextFromStringTable(Tama7thNicknameDialog &dialog, uint32 item, uint32 stringId);
	void setWindowTextFromStringTable(Tama7thNicknameDialog &dialog, uint32 stringId);
	void nicknameDialogProc(Tama7thNicknameDialog &dialog, uint32 message, uint32 command);
	int32 dialogPrompt(int32 kind, int32 argument, int32 style);
	int32 trimLeadingBlanksRequireNonEmpty(int32 text, int32 style);
	int32 dialogSetLanguage(int32 language);
	int32 dialogSignalAttention() const;
	int32 dialogHatchSequence(int32 nameVariable, int32 descriptionVariable, int32 checkCd);
	bool findCdRomWithTama7thData();
	bool showNameDescriptionDialog(int32 nameVariable, int32 descriptionVariable);

	// Date and time
	void getLocalTime(TamaDateTime &time) const;
	int32 getDateFormat(const TamaDateTime &time, int32 destination);
	bool isTimeOfDayInRange(uint16 startHour, uint16 startMinute, uint16 endHour, uint16 endMinute, uint16 hour, uint16 minute) const;
	bool advanceDateTimeByMsDelta(TamaDateTime &time, int64 delta) const;
	int32 getDaysInMonth(const TamaDateTime &time, uint16 month) const;
	bool isLeapYear(uint16 year) const;
	bool advanceDateTimeByMinutesDelta(TamaDateTime &time, uint32 delta) const;
	int32 compareDateTime(const TamaDateTime &first, const TamaDateTime &second, bool withMilliseconds) const;
	void splitMsDeltaToDHMS(int64 delta, int32 &days, int32 &hours, int32 &minutes, int32 &seconds, int32 &milliseconds) const;
	void splitMinutesToDHM(uint32 total, uint32 &days, uint32 &hours, uint32 &minutes) const;
	bool computeDateTimeDeltaMs(const TamaDateTime &first, const TamaDateTime &second, int64 &delta) const;
	int32 getMonthMinutes(uint16 year, uint16 month) const;
	bool computeDateTimeDeltaMinutes(const TamaDateTime &first, const TamaDateTime &second, int32 &delta) const;

	// Pet storage
	int32 tamagoSave(TamaPet *pet);
	int32 tamagoSaveAs(TamaPet *pet, int32 name);
	int32 tamagoToScrapBook(TamaPet *pet, int32 text, int32 code);
	int32 tamagoGetNumActive();
	uint32 getRegKeyValueCount(const char *key);
	uint32 tamagoGetNumScrap();
	int32 tamagoEnumScrap(uint32 index);
	int32 tamagoEnumActive(uint32 index, int32 destination);
	bool addPetToList(TamaPet *pet);
	bool isRegistryValueNameUsable(const char *name);
	int32 tamagoCloseScrap(int32 scrap);
	TamaPet *findPet(int32 handle) const;
	TamaScrapRecord *findScrapRecord(int32 handle) const;
	int32 tamagoIsScreenSaver();
	int32 tamagoMakeScreenSaver(int32 enable);

	// Printing, help, internet and e-mail
	int32 printDib(int32 bitmap, int32 orientation);
	int32 drawResourceBitmapToDc(Graphics::ManagedSurface &page, int32 bitmap);
	int32 stretchBlitBitmapPreserveAspect(Graphics::ManagedSurface &page, const byte *bitmap);
	int32 showGenericErrorMessage();
	int32 helpShow();
	int32 internetOpenUrl(int32 url);
	int32 eMailIsAvailable(int32 showMessage);

	// Pet simulation
	const TamaStageParams &getStageParams(uint32 stage) const;
	void petArmTimer(TamaPet *pet, TamaTimer &timer);
	void petOnPoopTimer(TamaPet *pet, int32 code);
	int32 petApplyCareCenterForgiveness(TamaPet *pet, int32 code);
	void petTickSteppedTimer(TamaPet *pet, TamaTimer &timer, TamaTimerCallback callback);
	void petNotifyCareCenterComfort(TamaPet *pet);
	void petSetCareCenterState(TamaPet *pet, int32 state);
	void petDecayHeartPeriods(TamaPet *pet, int32 code);
	void petStopTimerAndCountCare(TamaPet *pet, TamaTimer &timer, bool count, bool ignoredMisbehaviour);
	void petEnterGrowthStage(TamaPet *pet, uint32 stage);
	void petUpdateSleepState(TamaPet *pet);
	bool petIsInSleepWindow(const TamaPet *pet, int32 active) const;
	void petAdvanceGrowthStageOrStartAgeing(TamaPet *pet, int32 code);
	int32 petSetDead(TamaPet *pet, int32 cause);
	void petOnStarvationTimer(TamaPet *pet, int32 code);
	bool petHasPendingAlert(const TamaPet *pet) const;
	void petOnLightTimer(TamaPet *pet, int32 code);
	void petOnUnhappyTimer(TamaPet *pet, int32 code);
	void petRearmUnhappyAlert(TamaPet *pet, int32 code);
	void petAutoSave(TamaPet *pet, int32 code);
	void petRearmHungerAlert(TamaPet *pet, int32 code);
	void petNotifyScriptEvent(TamaPet *pet, int32 event, int32 parameter);
	void petTickGrowthTimer(TamaPet *pet);
	void petTickAlarm(TamaPet *pet, TamaTimer &timer, TamaTimerCallback callback);
	void petTick(TamaPet *pet);
	void petTickMisbehaviourTimers(TamaPet *pet);
	int32 randomInRange(int32 first, int32 last);
	void petOnSicknessTimer(TamaPet *pet, int32 code);
	void petOnHungerTimer(TamaPet *pet, int32 code);
	void petNotifyStateEvents(TamaPet *pet);
	void petOnMisbehaviourTimer(TamaPet *pet, int32 code);
	int32 tamagoGoHome(TamaPet *pet, int32 cause);
	int32 actionClearPoopCount(TamaPet *pet);
	int32 actionWakeUp(TamaPet *pet);
	bool petCanBeWokenUp(const TamaPet *pet) const;
	int32 actionDiscipline(TamaPet *pet);
	int32 actionGiveMedicine(TamaPet *pet);
	int32 actionSetLightSwitch(TamaPet *pet, int32 lightOff);
	int32 actionFeed(TamaPet *pet);
	int32 actionGiveSnack(TamaPet *pet);
	int32 actionMiniGameResult(TamaPet *pet, bool won);
	bool petRollLuck(const TamaPet *pet);
	bool isPetInEggStage(const TamaPet *pet) const;

	// Script interface and pet manager
	int32 tamagoNew(int32 name, uint32 customCount, int32 script, uint32 variants);
	int32 tamagoNewC(const char *name, uint32 customCount, int32 script, uint32 variants);
	int32 tamagoOpen(int32 name, uint32 customCount, int32 script);
	int32 tamagoOpenC(const char *name, uint32 customCount, int32 script);
	int32 tamagoClose(TamaPet *pet);
	int32 tamagoQueryScrap(const TamaScrapRecord *scrap, int32 query, int32 argument);
	Common::String getScrapString(const TamaScrapRecord *scrap, uint32 offset) const;
	int32 tamagoQuery(TamaPet *pet, int32 query, int32 argument);
	bool isValidPetSignature(const TamaPet *pet) const;
	int32 tamagoAction(TamaPet *pet, int32 action, int32 argument1, int32 argument2);
	void petManagerIdleTick();
	void petRunTimeLeftScript(TamaPet *pet, uint32 minutesLeft, int32 script);
	int32 mapGrowthStageToIconIndex(uint32 stage) const;
	bool initPetManager();
	void shutdownPetManager();

	// MIDI player
	bool midiInit();
	void midiShutdown();
	void buildMidiChannelAssignmentTable();
	int32 midiPlayController(int32 channel, int32 controller, int32 value);
	int32 midiPlayNote(int32 channel, int32 program, int32 note, int32 velocity, uint32 duration);
	void allocateMidiChannelForProgram(uint32 channel, uint32 program);
	bool midiChannelHasNoProgramConflict(uint32 channel, uint32 program) const;
	void playMidiNoteOn(uint32 channel, uint32 program, uint32 note, uint32 velocity, uint32 duration);
	uint32 allocateMidiVoiceSlot();
	void stopMidiVoiceAtSlot(uint32 slot);
	void refreshMidiActiveFlag();
	int32 midiPlayPitchBend(int32 channel, int32 bend);
	int32 midiPlaySetChannels(uint32 first, uint32 last);
	int32 midiStopNote(int32 channel, int32 note);
	int findMidiVoiceSlotByChannelAndNote(uint32 channel, uint32 note) const;
	int32 midiStopAll();
	void midiVoiceExpiryIdleTick();

	// Volume
	int32 volumeSetWaveVolume(int32 level);
	int32 volumeGetWaveVolume();
	int32 volumeGetWaveIncrements() const;
	int32 volumeSetMidiVolume(int32 level);
	int32 volumeGetMidiVolume();
	int32 volumeGetMidiIncrements() const;

	// Window
	bool attachToParentWindow();
	void detachFromParentWindow();
	int32 windowShow(uint32 normalWidth, uint32 normalHeight, uint32 maxWidth, uint32 maxHeight, int32 script);
	int32 windowShowFullScreen(int32 script);
	void windowEnterFullScreen(int32 script);
	void computeAspectConstrainedWindowSize(uint32 &width, uint32 &height) const;
	void saveOrRestoreWindowPlacement(uint32 width, uint32 height);
	void windowSetupNormalViewport();
	void windowSetupStretchedViewport();
	int32 windowClose();
	int32 windowFlashTitleBar() const;
	int32 windowGenerateMouseMove();
	int32 windowRestore() const;
	int32 windowSetName(int32 name);
	int32 confirmCloseWithScript();

	// Edit controls
	bool registerEditCtrlHooks();
	void unregisterEditCtrlHooks();
	int32 editCtrlCreate(int32 x, int32 y, int32 width, int32 height, int32 limit, int32 text);
	int32 editCtrlDestroy(uint32 window);
	int32 editCtrlHasFocus(uint32 window) const;
	int32 editCtrlKillFocus();
	int32 editCtrlSetFocus(uint32 window);
	int32 editCtrlSetText(uint32 window, int32 text);
	int32 editCtrlGetText(uint32 window, int32 text);
	int32 editCtrlShow(uint32 window, int32 show);
	int32 editCtrlUpdateWindow(uint32 window);
	bool destroyEditCtrlWindow(uint32 window);
	bool repositionEditCtrlChildProc(uint32 window);
	void repositionEditCtrlChildren();
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_TAMA_TAMA7TH_H
