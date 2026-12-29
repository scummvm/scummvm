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

#include "common/config-manager.h"
#include "common/fs.h"
#include "common/platform.h"
#include "director/types.h"
#include "graphics/macgui/macbutton.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/cursor.h"
#include "director/channel.h"
#include "director/debugger.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/sound.h"
#include "director/sprite.h"
#include "director/score.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/castmember/shape.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/text.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras-cast/shockwave3dservices.h"
#include "director/lingo/xtras-cast/textxtra.h"
#include "director/debugger/debugtools.h"

namespace Director {

class Sprite;

TheEntity entities[] = {					//	hasId  ver.	isFunction
	{ kTheActive3dRenderer,	"active3dRenderer",	false, 850, false },//							D8.5 p
	{ kTheActiveWindow,		"activeWindow",		false, 500, false },//				D5 property
	{ kTheActiveCastLib,	"activeCastLib",	false, 500, true },	//				D5 f
	{ kTheActorList,		"actorList",		false, 400, false },//			D4 p
	{ kTheAlertHook,		"alertHook",		false, 600, true },	//					D6 p
	{ kTheAllowCustomCaching,	"allowCustomCaching",	false, 700, false },//						D7 p
	{ kTheAllowGraphicMenu,	"allowGraphicMenu",	false, 700, false },//						D7 p
	{ kTheAllowSaveLocal,	"allowSaveLocal",	false, 700, false },//						D7 p
	{ kTheAllowTransportControl,	"allowTransportControl",	false, 700, false },//						D7 p
	{ kTheAllowVolumeControl,	"allowVolumeControl",	false, 700, false },//						D7 p
	{ kTheAllowZooming,		"allowZooming",		false, 700, false },//						D7 p
	{ kTheApplicationName,	"applicationName",	false, 700, true },	//						D7 f
	{ kTheApplicationPath,	"applicationPath",	false, 600, true },	//					D6 f
	{ kTheBeepOn,			"beepOn",			false, 200, false },// D2 p
	{ kTheBgStageColor,		"bgStageColor",		false, 700, false },//						D7 p
	{ kTheButtonStyle,		"buttonStyle",		false, 200, false },// D2 p
	{ kTheCast,				"cast",				true,  200, false },// D2
	{ kTheCastLibs,			"castLibs",			false, 500, false },//				D5 p
	{ kTheCastMembers,		"castmembers",		false, 300, false },//		D3
	{ kTheCenterStage,		"centerStage",		false, 200, false },// D2 p
	{ kTheCheckBoxAccess,	"checkBoxAccess",	false, 200, false },// D2 p
	{ kTheCheckBoxType,		"checkBoxType",		false, 200, false },// D2 p
	{ kTheChunk,			"chunk",			true,  300, false },//		D3
	{ kTheClickLoc,			"clickLoc",			false, 400, true },	// 			D4 function
	{ kTheClickOn,			"clickOn",			false, 200, true },	// D2 f
	{ kTheColorDepth,		"colorDepth",		false, 200, false },// D2 p
	{ kTheColorQD,			"colorQD",			false, 200, true },	// D2 f
	{ kTheCommandDown,		"commandDown",		false, 200, true },	// D2 f
	{ kTheCommandLine,		"commandLine",		false, 700, false },//						D7 p
	{ kTheControlDown,		"controlDown",		false, 200, true },	// D2 f
	{ kTheCpuHogTicks,		"cpuHogTicks",		false, 400, true },	//			D4 p, documented in D6
	{ kTheCurrentSpriteNum,	"currentSpriteNum",	false, 600, true },	//					D6 p
	{ kTheDate,				"date",				false, 300, true },	//		D3 f
	{ kTheDebugPlaybackEnabled,	"debugPlaybackEnabled",	false, 850, false },//								D8.5 p
	{ kTheDeskTopRectList,	"deskTopRectList",	false, 500, true },	//				D5 p
	{ kTheDigitalVideoTimeScale,"digitalVideoTimeScale",false, 500, false },//		D5 p
	{ kTheDisplayTemplate,	"displayTemplate",	false, 1000, true },	//							D10 p
	{ kTheDisableImagingTransformation,	"disableImagingTransformation",	false, 800, false },//							D8 p
	{ kTheDoubleClick,		"doubleClick",		false, 200, true },	// D2 f
	{ kTheEditShortCutsEnabled,	"editShortCutsEnabled",	false, 800, false },//							D8 p
	{ kTheEmulateMultiButtonMouse,"emulateMultiButtonMouse",false, 500, false },//	D5 p
	{ kTheEnableInkmodeLimitations,"enableInkmodeLimitations",false, 800, false },//		D8 p
	{ kTheEnvironment,		"environment",		false, 700, true },	//						D7 f
	{ kTheEnvironment,		"environmentPropList",false,1000, true },//								D10 f
	{ kTheExitLock,			"exitLock",			false, 200, false },// D2 p
	{ kTheField,			"field",			true,  300, false },//		D3
	{ kTheFixStageSize,		"fixStageSize",		false, 200, false },// D2 p
	{ kTheFloatPrecision,	"floatPrecision",	false, 300, false },//		D3 p
	{ kTheFrame,			"frame",			false, 200, true },	// D2 f
	{ kTheFrameLabel,		"frameLabel",		false, 400, false },//			D4 p
	{ kTheFramePalette,		"framePalette",		false, 400, false },//			D4 p
	{ kTheFrameScript,		"frameScript",		false, 400, false },//			D4 p
	{ kTheFrameSound1,		"frameSound1",		false, 500, false },//				D5 p
	{ kTheFrameSound2,		"frameSound2",		false, 500, false },//				D5 p
	{ kTheFrameTempo,		"frameTempo",		false, 400, false },//			D4 p
	{ kTheFrameTransition,	"frameTransition",	false, 500, false },//				D5 p
	{ kTheFreeBlock,		"freeBlock",		false, 200, true },	// D2 f
	{ kTheFreeBytes,		"freeBytes",		false, 200, true },	// D2 f
	{ kTheFrontWindow,		"frontWindow",		false, 500, false },//				D5 p
	{ kTheFullColorPermit,	"fullColorPermit",	false, 200, false },// D2 p
	{ kTheGlobals,			"globals",			false, 700, true },	//						D7 p
	{ kTheIdleHandlerPeriod,"idleHandlerPeriod",false, 500, false },//				D5 p
	{ kTheIdleLoadMode,		"idleLoadMode",		false, 500, false },//				D5 p
	{ kTheIdleLoadPeriod,	"idleLoadPeriod",	false, 500, false },//				D5 p
	{ kTheIdleLoadTag,		"idleLoadTag",		false, 500, false },//				D5 p
	{ kTheIdleReadChunkSize,"idleReadChunkSize",false, 500, false },//				D5 p
	{ kTheImageDirect,		"imageDirect",		false, 200, false },// D2 p
	{ kTheInlineImeEnabled,	"inlineImeEnabled",	false, 800, false },//							D8 p
	{ kTheItemDelimiter,	"itemDelimiter",	false, 400, false },//			D4 p
	{ kTheKey,				"key",				false, 200, true },	// D2 f
	{ kTheKeyboardFocusSprite,"keyboardFocusSprite",false,700, false },//						D7 p
	{ kTheKeyCode,			"keyCode",			false, 200, true },	// D2 f
	{ kTheKeyDownScript,	"keyDownScript",	false, 200, false },// D2 p
	{ kTheKeyPressed,		"keyPressed",		false, 500, false },//				D5 p
	{ kTheKeyUpScript,		"keyUpScript",		false, 400, false },//			D4 p
	{ kTheLabelList,		"labelList",		false, 300, true },	//		D3 f
	{ kTheMarkerList,		"markerList",		false, 800, false },//					D8 p
	{ kTheLastClick,		"lastClick",		false, 200, true },	// D2 f
	{ kTheLastEvent,		"lastEvent",		false, 200, true },	// D2 f
	{ kTheLastChannel,		"lastChannel",		false, 700, false },//					D7 p
	{ kTheLastFrame,		"lastFrame",		false, 400, false },//			D4 p
	{ kTheLastKey,			"lastKey",			false, 200, true },	// D2 f
	{ kTheLastRoll,			"lastRoll",			false, 200, true },	// D2 f
	{ kTheMachineType,		"machineType",		false, 200, true },	// D2 f
	{ kTheMaxInteger,		"maxInteger",		false, 300, true },	//		D3.1 f
	{ kTheMemorySize,		"memorySize",		false, 200, true },	// D2 f
	{ kTheMenu,				"menu",				true,  300, false },//		D3 p
	{ kTheMenuItem,			"menuitem",			true,  300, false },//		D3 p
	{ kTheMenuItems,		"menuitems",		false, 300, true },	//		D3 f
	{ kTheMilliSeconds,		"milliSeconds",		false, 700, false },//					D7 p
	{ kTheMouseCast,		"mouseCast",		false, 300, true },	//		D3 f
	{ kTheMouseChar,		"mouseChar",		false, 300, true },	//		D3 f
	{ kTheMouseDown,		"mouseDown",		false, 200, true },	// D2 f
	{ kTheMouseDownScript,  "mouseDownScript",	false, 200, false },// D2 p
	{ kTheMouseH,			"mouseH",			false, 200, true },	// D2 f
	{ kTheMouseItem,		"mouseItem",		false, 300, true },	//		D3 f
	{ kTheMouseLine,		"mouseLine",		false, 300, true },	//		D3 f
	{ kTheMouseLoc,			"mouseLoc",			false, 700, true },	//						D7 f
	{ kTheMouseMember,		"mouseMember",		false, 600, true },	//					D6 f
	{ kTheMouseUp,			"mouseUp",			false, 200, true },	// D2 f
	{ kTheMouseUpScript,  	"mouseUpScript",	false, 200, false },// D2 p
	{ kTheMouseV,			"mouseV",			false, 200, true },	// D2 f
	{ kTheMouseWord,		"mouseWord",		false, 300, true },	//		D3 f
	{ kTheMovie,			"movie",			false, 200, true },	// D2 f
	{ kTheMovieAboutInfo,	"movieAboutInfo",	false, 700, true },	//						D7 f
	{ kTheMovieCopyrightInfo,"movieCopyrightInfo",false, 700, true },//					D7 f
	{ kTheMovieFileFreeSize,"movieFileFreeSize",false, 400, true },	//			D4 f
	{ kTheMovieFileSize,	"movieFileSize",	false, 400, true },	//			D4 f
	{ kTheMovieImageCompression,"movieImageCompression",false, 800, false },//				D8 p
	{ kTheMovieImageQuality,"movieImageQuality",false, 800, false },//						D8 p
	{ kTheMovieFileVersion,	"movieFileVersion",	false, 800, false },//							D8 p
	{ kTheMovieName,		"movieName",		false, 400, true },	//			D4 f
	{ kTheMoviePath,		"moviePath",		false, 400, true },	//			D4 f
	{ kTheMovieXtraList,	"movieXtraList",	false, 700, false },//						D7 p
	{ kTheMultiSound,		"multiSound",		false, 300, true },	//		D3.1 f
	{ kTheNetPresent,		"netPresent",		false, 600, false },//					D6 p
	{ kTheNetThrottleTicks,	"netThrottleTicks",	false, 600, true }, //					D6 f, documented in D7
	{ kTheOptionDown,		"optionDown",		false, 200, true },	// D2 f
	{ kTheOrganizationName,	"organizationName",	false, 500, false },//				D5 p, documented in D7

	{ kThePaletteMapping,		"paletteMapping",		false, 500, false },	//				D5 p
	{ kTheParamCount,		"paramCount",		false, 400, true },	//			D4 f
	{ kThePathName,			"pathName",			false, 200, true },	// D2 f
	{ kThePauseState,		"pauseState",		false, 200, true },	// D2 f
	{ kThePerFrameHook,		"perFrameHook",		false, 200, false },// D2 p
	{ kThePi,				"pi",				false, 400, true },	//			D4 f
	{ kThePlatform,			"platform",			false, 500, false },//				D5 p
	{ kThePreferred3dRenderer, "preferred3dRenderer", false, 850, false }, //						D8.5 p
	{ kThePreloadEventAbort,"preloadEventAbort",false, 400, false },//			D4 p
	{ kThePreLoadRAM,		"preLoadRAM",		false, 400, false },//			D4 p
	{ kTheProductName,		"productName",		false, 500, false },//				D5 p, undocumented
	{ kTheProductVersion,	"productVersion",	false, 500, false },//				D5 p, documented in D8
	{ kTheQuickTimePresent,	"quickTimePresent",	false, 300, true },	//		D3.1 f
	{ kTheRandomSeed,		"randomSeed",		false, 400, false },//			D4 p
	{ kTheResult,			"result",			false, 200, true },	// D2 f
	{ kTheRightMouseDown,	"rightMouseDown",	false, 500, true },	//				D5 f
	{ kTheRightMouseUp,		"rightMouseUp",		false, 500, true },	//				D5 f
	{ kTheRollOver,			"rollOver",			false, 500, true },	//				D5 f, undocumented
	{ kTheRomanLingo,		"romanLingo",		false, 300, false },//		D3.1 p
	{ kTheRunMode, 			"runMode",			false, 500, false },//				D5 f, documented in D6
	{ kTheSafePlayer,		"safePlayer",		false, 600, false },//					D6 p, documented in D7
	{ kTheScore,			"score",			false, 500, false },//				D5 p
	{ kTheScoreSelection,		"scoreSelection",			false, 500, false },//				D5 p
	{ kTheScummvmVersion,	"scummvmVersion",	false, 200, true }, // 					ScummVM only
	{ kTheSearchCurrentFolder,"searchCurrentFolder",false,400, true },//		D4 f
	{ kTheSearchPath,		"searchPath",		false, 400, true },	//			D4 f
	{ kTheSearchPaths,		"searchPaths",		false, 400, false },//			D4 p, documented in D5
	{ kTheSelection,		"selection",		false, 200, true },	// D2 f
	{ kTheSelEnd,			"selEnd",			false, 200, false },// D2 p
	{ kTheSelStart,			"selStart",			false, 200, false },// D2 p
	{ kTheSerialNumber,		"serialNumber",		false, 500, false },//				D5 p, documnted in D7
	{ kTheShiftDown,		"shiftDown",		false, 200, true },	// D2 f
	{ kTheSoundEnabled,		"soundEnabled",		false, 200, false },// D2 p
	{ kTheSoundDevice,		"soundDevice",		false, 700, false },//					D7 p
	{ kTheSoundDeviceList,	"soundDeviceList",	false, 700, false },//					D7 p
	{ kTheSoundEntity,		"sound",			true,  300, false },// 		D3 p
	{ kTheSoundKeepDevice,	"soundKeepDevice",	false, 600, false },//					D6 p, documented in D7
	{ kTheSoundMixMedia,	"soundMixMedia",	false, 700, false },//						D7 p
	{ kTheSoundLevel,		"soundLevel",		false, 200, false },// D2 p
	{ kTheSprite,			"sprite",			true,  200, false },// 			D4 p
	{ kTheStage,			"stage",			false, 400, false },//			D4 p
	{ kTheStageBottom,		"stageBottom",		false, 200, true },	// D2 f
	{ kTheStageColor,		"stageColor",		false, 300, false },//		D3 p
	{ kTheStageLeft,		"stageLeft",		false, 200, true },	// D2 f
	{ kTheStageRight,		"stageRight",		false, 200, true },	// D2 f
	{ kTheStageTop,			"stageTop",			false, 200, true },	// D2 f
	{ kTheStillDown,		"stillDown",		false, 200, true },	// D2 f
	{ kTheSwitchColorDepth,	"switchColorDepth",	false, 200, false },// D2 p
	{ kTheSystemDate,		"systemDate",		false, 700, true },	//						D7 f
	{ kTheTicks,			"ticks",			false, 200, true },	// D2 f
	{ kTheTime,				"time",				false, 300, true },	// 		D3 f
	{ kTheTimeoutKeyDown,	"timeoutKeyDown",	false, 200, false },// D2 p
	{ kTheTimeoutLapsed,	"timeoutLapsed",	false, 200, false },// D2 p
	{ kTheTimeoutLength,	"timeoutLength",	false, 200, false },// D2 p
	{ kTheTimeoutMouse,		"timeoutMouse",		false, 200, false },// D2 p
	{ kTheTimeoutPlay,		"timeoutPlay",		false, 200, false },// D2 p
	{ kTheTimeoutList,		"timeoutList",		false, 800, false },//						D8 p
	{ kTheTimeoutScript,	"timeoutScript",	false, 200, false },// D2 p
	{ kTheScriptExecutionStyle,"scriptExecutionStyle",false,1000, false },//								D10 p
	{ kTheTimer,			"timer",			false, 200, false },// D2 p
	{ kTheTrace,			"trace",			false, 400, false },//			D4 p
	{ kTheTraceLoad,		"traceLoad",		false, 400, false },//			D4 p
	{ kTheTraceLogFile,		"traceLogFile",		false, 400, false },//			D4 p
	{ kTheUpdateMovieEnabled,"updateMovieEnabled",false,400, false },//			D4 p
	{ kTheUpdateLock,			"updateLock",			false, 500, false },//				D5 p
	{ kTheUseFastQuads,		"useFastQuads",			false, 700, false },//						D7 p
	{ kTheUserName,			"userName",			false, 500, false },//				D5 p, documented in D7
	{ kTheVideoForWindowsPresent,"videoForWindowsPresent",false, 400, true },//	D4 f
	{ kTheWindow,			"window",			true,  400, false },//			D4
	{ kTheWindowList,		"windowList",		false, 400, false },//			D4 p
	{ kTheXtraList,			"xtraList",			false, 700, false },//						D7 p
	{ kTheXtras,			"xtras",			false, 500, false },//				D5 p
	{ kTheNOEntity, nullptr, false, 0, false }
};

const TheEntityField fields[] = {
	{ kTheSprite,	"backColor",	kTheBackColor,	200 },// D2 p
	{ kTheSprite,	"bgColor",		kTheBgColor,	700 },//						D7 p
	{ kTheSprite,	"blend",		kTheBlend,		400 },//				D4 p
	{ kTheSprite,	"blendLevel",	kTheBlendLevel,	700 },//						D7 p
	{ kTheSprite,	"bottom",		kTheBottom,		200 },// D2 p
	{ kTheSprite,	"castNum",		kTheCastNum,	200 },// D2 p
	{ kTheSprite,	"castLibNum",	kTheCastLibNum,	500 },//					D5 p
	{ kTheSprite,	"color",		kTheColor,		700 },//						D7 p
	{ kTheSprite,	"constraint",	kTheConstraint, 200 },// D2 p
	{ kTheSprite,	"currentTime",	kTheCurrentTime,600 },//						D6 p
	{ kTheSprite,	"cursor",		kTheCursor,		200 },// D2 p
	{ kTheSprite,	"editableText", kTheEditableText,400 },//				D4 p
	{ kTheSprite,	"editable",		kTheEditableText,500 },//					D5 p
	{ kTheSprite,	"endFrame",		kTheEndFrame,	700 },//						D7 p, read-only
	{ kTheSprite,	"filterList",	kTheFilterList,	1100 },//							D11 p, read-only
	{ kTheSprite,	"flipH",		kTheFlipH,		700 },// 							D7 p
	{ kTheSprite,	"flipV",		kTheFlipV,		700 },// 							D7 p
	{ kTheSprite,	"quad",			kTheQuad,		700 },// 							D7 p
	{ kTheSprite,	"rotation",		kTheRotation,	700 },// 							D7 p
	{ kTheSprite,	"skew",			kTheSkew,		700 },// 							D7 p
	{ kTheSprite,	"foreColor",	kTheForeColor,	200 },// D2 p
	{ kTheSprite,	"height",		kTheHeight,		200 },// D2 p
	{ kTheSprite,	"immediate",	kTheImmediate,	200 },// D2 p
	{ kTheSprite,	"ink",			kTheInk,		200 },// D2 p
	{ kTheSprite,	"left",			kTheLeft,		200 },// D2 p
	{ kTheSprite,	"lineSize",		kTheLineSize,	200 },// D2 p
	{ kTheSprite,	"loc",			kTheLoc,		400 },//				D4 p ???
	{ kTheSprite,	"locH",			kTheLocH,		200 },// D2 p
	{ kTheSprite,	"locV",			kTheLocV,		200 },// D2 p
	{ kTheSprite,	"locZ",			kTheLocZ,		700 },//							D7 p
	{ kTheSprite,	"member",		kTheMember,		500 },//					D5 p
	{ kTheSprite,	"memberNum",	kTheMemberNum,	500 },//					D5 p
	{ kTheSprite,	"moveableSprite",kTheMoveableSprite,400 },//			D4 p
	{ kTheSprite,	"mostRecentCuePoint",kTheMostRecentCuePoint,600 },//			D6 p
	{ kTheSprite,	"name",			kTheName,		1000 },//						D10 p
	{ kTheSprite,	"pattern",		kThePattern,	200 },// D2 p
	{ kTheSprite,	"puppet",		kThePuppet,		200 },// D2 p
	{ kTheSprite,	"rect",			kTheRect,		400 },//				D4 p ???
	{ kTheSprite,	"right",		kTheRight,		200 },// D2 p
	{ kTheSprite,	"scoreColor",	kTheScoreColor,	400 },//				D4 p
	{ kTheSprite,	"scriptInstanceList",kTheScriptInstanceList,600 },//			D6 p
	{ kTheSprite,	"scriptList",	kTheScriptList,	700 },//						D7 p
	{ kTheSprite,	"scriptNum",	kTheScriptNum,	400 },//				D4 p
	{ kTheSprite,	"spriteNum",	kTheSpriteNum,	600 },//						D6 p, read-only
	{ kTheSprite,	"startFrame",	kTheStartFrame,	700 },//						D7 p, read-only
	{ kTheSprite,	"stretch",		kTheStretch,	200 },// D2 p
	{ kTheSprite,	"top",			kTheTop,		200 },// D2 p
	{ kTheSprite,	"trails",		kTheTrails,		300 },//		D3.1 p
	{ kTheSprite,	"tweened",		kTheTweened,	600 },//						D6 p
	{ kTheSprite,	"type",			kTheType,		200 },// D2 p
	{ kTheSprite,	"visibility",	kTheVisibility,	300 },//		D3.1 p
	{ kTheSprite,	"visible",		kTheVisible,	400 },//				D4 p
	{ kTheSprite,	"width",		kTheWidth,		200 },// D2 p

	// Cast library fields
	{ kTheCastLib,	"fileName",		kTheFileName,	500 },//					D5 p
	{ kTheCastLib,	"name",			kTheName,		500 },//					D5 p
	{ kTheCastLib,	"number",		kTheNumber,		500 },//					D5 p
	{ kTheCastLib,	"preLoadMode",	kThePreLoadMode,500 },//					D5 p
	{ kTheCastLib,	"selection",	kTheSelectionField,500 },//					D5 p

	// Common cast fields
	{ kTheCast,		"antiAlias",	kTheAntiAlias,	500 },//					D5 p (?), documented in D7
	{ kTheCast,		"autoHilite",	kTheAutoHilite,	700 },//						D7 p
	{ kTheCast,		"backColor",	kTheBackColor,	400 },//				D4 p
	{ kTheCast,		"castLibNum",	kTheCastLibNum,	500 },// 					D5 p
	{ kTheCast,		"castType",		kTheCastType,	400 },//				D4 p
	{ kTheCast,		"cuePointNames",kTheCuePointNames,600 },//						D6 p
	{ kTheCast,		"cuePointTimes",kTheCuePointTimes,600 },//						D6 p
	{ kTheCast,		"filename",		kTheFileName,	400 },//				D4 p
	{ kTheCast,		"bgColor",		kTheBgColor,	700 },//						D7 p
	{ kTheCast,		"color",		kTheColor,		700 },//						D7 p
	{ kTheCast,		"comments",		kTheComments,	800 },//							D8 p
	{ kTheCast,		"creationDate",	kTheCreationDate, 800 },//							D8 p, read-only
	{ kTheCast,		"foreColor",	kTheForeColor,	400 },//				D4 p
	{ kTheCast,		"height",		kTheHeight,		400 },//				D4 p
	{ kTheCast,		"loaded",		kTheLoaded,		400 },//				D4 p
	{ kTheCast,		"media",		kTheMedia,		500 },//					D5 p
	{ kTheCast,		"mediaReady",	kTheMediaReady,	600 },//						D6 p
	{ kTheCast,		"memberNum",	kTheMemberNum,	500 },//					D5 p
	{ kTheCast,		"modified",		kTheModified,	400 },//				D4 p
	{ kTheCast,		"modifiedBy",	kTheModifiedBy,	800 },//							D8 p, read-only
	{ kTheCast,		"modifiedDate",	kTheModifiedDate, 800 },//							D8 p, read-only
	{ kTheCast,		"name",			kTheName,		300 },//		D3 p
	{ kTheCast,		"number",		kTheNumber,		300 },//		D3 p
	{ kTheCast,		"rect",			kTheRect,		400 },//				D4 p
	{ kTheCast,		"purgePriority",kThePurgePriority,400 },//				D4 p // 0 Never purge, 1 Purge Last, 2 Purge next, 2 Purge normal
	{ kTheCast,		"scriptText",	kTheScriptText,	400 },//				D4 p
	{ kTheCast,		"size",			kTheSize,		300 },//		D3.1 p
	{ kTheCast,		"thumbnail",	kTheThumbnail,	700 },//						D7 p
	{ kTheCast,		"type",			kTheType,		500 },//					D5 p
	{ kTheCast,		"width",		kTheWidth,		400 },//				D4 p

	// Digital video fields
	{ kTheCast,		"center",		kTheCenter,		400 },//				D4 p
	{ kTheCast,		"controller",	kTheController,	300 },//		D3.1 p
	{ kTheCast,		"crop",			kTheCrop,		400 },//				D4 p
	{ kTheCast,		"digitalVideoType",kTheDigitalVideoType,500 },//			D5 p
	{ kTheCast,		"directToStage",kTheDirectToStage,300 },//		D3.1 p
	{ kTheCast,		"duration",		kTheDuration,	300 },//		D3.1 p
	{ kTheCast,		"frameRate",	kTheFrameRate,	400 },//				D4 p
	{ kTheCast,		"loop",			kTheLoop,		300 },//		D3.1 p
	{ kTheSprite,	"movieRate",	kTheMovieRate,	300 },//		D3.1 P
	{ kTheSprite,	"movieTime",	kTheMovieTime,	300 },//		D3.1 P
	{ kTheCast,		"pausedAtStart",kThePausedAtStart,400 },//				D4 p
	{ kTheCast,		"preLoad",		kThePreLoad,	300 },//		D3.1 p
	{ kTheCast,		"scale",		kTheScale,		700 },//							D7 p
	{ kTheCast,		"sound",		kTheSound,		300 },//		D3.1 p // 0-1 off-on
	{ kTheSprite,	"startTime",	kTheStartTime,	300 },//		D3.1 p
	{ kTheSprite,	"stopTime",		kTheStopTime,	300 },//		D3.1 p
	{ kTheCast,		"timeScale",	kTheTimeScale,	500 },//					D5 p
	{ kTheSprite,	"trackNextKeyTime",	kTheTrackNextKeyTime, 500 },//			D5 p
	{ kTheSprite,	"trackNextSampleTime",	kTheTrackNextSampleTime, 500 },//	D5 p
	{ kTheSprite,	"trackPreviousKeyTime",	kTheTrackPreviousKeyTime, 500 },//	D5 p
	{ kTheSprite,	"trackPreviousSampleTime",	kTheTrackPreviousKeyTime, 500 },//D5 p
	{ kTheSprite,	"trackText",	kTheTrackText, 500 },//						D5 p
	{ kTheCast,		"video",		kTheVideo,		400 },//				D4 p
	{ kTheSprite,	"volume",		kTheVolume,		300 },//		D3.1 p
	// track, scontains track type, seems to be unused
	// tracks, number of track, seems to be unused

	// Movie fields
	{ kTheCast,		"scriptsEnabled",	kTheScriptsEnabled,	500 },//			D5 p

	// Bitmap fields
	{ kTheCast,		"depth",		kTheDepth,		400 },//				D4 p
	{ kTheCast,		"regPoint",		kTheRegPoint,	400 },//				D4 p
	{ kTheCast,		"palette",		kThePalette,	400 },//				D4 p
	{ kTheCast,		"paletteRef",	kThePaletteRef,	500 },//				D4 p
	{ kTheCast,		"picture",		kThePicture,	300 },//		D3 p

	// TextCastMember fields
	{ kTheCast,		"alignment",	kTheTextAlign,	500 },//					D5 p
	{ kTheCast,		"autoTab",		kTheAutoTab,	500 },//					D5 p
	{ kTheCast,		"border",		kTheBorder,		500 },//					D5 p
	{ kTheCast,		"boxDropShadow",kTheBoxDropShadow,	500 },//				D5 p
	{ kTheCast,		"boxType",		kTheBoxType,	500 },//					D5 p
	{ kTheCast,		"dropShadow",	kTheDropShadow,	500 },//					D5 p
	{ kTheCast,		"editable",		kTheEditable,	500 },//					D5 p
	{ kTheCast,		"font",			kTheTextFont,	500 },//					D5 p
	{ kTheCast,		"fontSize",		kTheTextSize,	500 },//					D5 p
	{ kTheCast,		"fontStyle",	kTheTextStyle,	500 },//					D5 p
	{ kTheCast,		"lineCount",	kTheLineCount,	500 },//					D5 p
	{ kTheCast,		"lineHeight",	kTheTextHeight,	500 },//					D5 p
	{ kTheCast,		"hilite",		kTheHilite,		200 },// D2 p
	{ kTheCast,		"margin",		kTheMargin,		500 },//					D5 p
	{ kTheCast,		"pageHeight",	kThePageHeight,	500 },//					D5 p
	{ kTheCast,		"text",			kTheText,		200 },// D2 p
	{ kTheCast,		"textAlign",	kTheTextAlign,	300 },//		D3 p
	{ kTheCast,		"textFont",		kTheTextFont,	300 },//		D3 p
	{ kTheCast,		"textHeight",	kTheTextHeight,	300 },//		D3 p
	{ kTheCast,		"textSize",		kTheTextSize,	300 },//		D3 p
	{ kTheCast,		"textStyle",	kTheTextStyle,	300 },//		D3 p
	{ kTheCast,		"scrollTop",	kTheScrollTop,  500 },//					D5 p
	{ kTheCast,		"wordWrap",		kTheWordWrap,	500 },//					D5 p

	// ButtonCastMember fields
	{ kTheCast,		"buttonType",	kTheButtonType,	500 },//					D5 p

	// ScriptCastMember fields
	{ kTheCast,		"scriptType",	kTheScriptType,	500 },//					D5 p

	// ShapeCastMember fields
	{ kTheCast,		"filled",		kTheFilled,		500 },//					D5 p
	{ kTheCast,		"lineSize",		kTheLineSize,	500 },//					D5 p
	{ kTheCast,		"pattern",		kThePattern,	500 },//					D5 p
	{ kTheCast,		"lineDirection",kTheLineDirection,700 },//							D7 p
	{ kTheCast,		"shapeType",	kTheShapeType,	500 },//					D5 p

	// SoundCastMember fields
	{ kTheCast,		"channelCount",	kTheChannelCount,500 },//					D5 p
	{ kTheCast,		"sampleRate",	kTheSampleRate,	500 },//					D5 p
	{ kTheCast,		"sampleSize",	kTheSampleSize,	500 },//					D5 p

	// TransitionCastMember fields
	{ kTheCast,		"changeArea",	kTheChangeArea,	500 },//					D5 p
	{ kTheCast,		"chunkSize",	kTheChunkSize,	500 },//					D5 p
	{ kTheCast,		"transitionType",kTheTransitionType,500 },//				D5 p

	// XtrasCastMember fields
	{ kTheCast,		"interface",	kTheInterface,	500 },//					D5 p
	{ kTheCast,		"mediaBusy",	kTheMediaBusy,	600 },//						D6 p

	// Behavior (me) fields

	// Field fields
	{ kTheField,	"alignment",	kTheTextAlign,	500 },//					D5 p
	{ kTheField,	"font",			kTheTextFont,	500 },//					D5 p
	{ kTheField,	"fontSize",		kTheTextSize,	500 },//					D5 p
	{ kTheField,	"fontStyle",	kTheTextStyle,	500 },//					D5 p
	{ kTheField,	"foreColor",	kTheForeColor,	400 },//				D4 p
	{ kTheField,	"hilite",		kTheHilite,		200 },// D2 p
	{ kTheField,	"lineHeight",	kTheTextHeight,	500 },//					D5 p
	{ kTheField,	"name",			kTheName,		300 },//		D3 p
	{ kTheField,	"text",			kTheText,		200 },// D2 p
	{ kTheField,	"textAlign",	kTheTextAlign,	300 },//		D3 p
	{ kTheField,	"textFont",		kTheTextFont,	300 },//		D3 p
	{ kTheField,	"textHeight",	kTheTextHeight,	300 },//		D3 p
	{ kTheField,	"textSize",		kTheTextSize,	300 },//		D3 p
	{ kTheField,	"textStyle",	kTheTextStyle,	300 },//		D3 p

	// Chunk fields
	{ kTheChunk,	"font",			kTheTextFont,	500 },//					D5 p
	{ kTheChunk,	"fontSize",		kTheTextSize,	500 },//					D5 p
	{ kTheChunk,	"fontStyle",	kTheTextStyle,	500 },//					D5 p
	{ kTheChunk,	"color",		kTheColor,		1000 },//									D10 p
	{ kTheChunk,	"foreColor",	kTheForeColor,	400 },//				D4 p
	{ kTheChunk,	"lineHeight",	kTheTextHeight,	500 },//					D5 p
	{ kTheChunk,	"textFont",		kTheTextFont,	300 },//		D3 p
	{ kTheChunk,	"textHeight",	kTheTextHeight,	300 },//		D3 p
	{ kTheChunk,	"textSize",		kTheTextSize,	300 },//		D3 p
	{ kTheChunk,	"textStyle",	kTheTextStyle,	300 },//		D3 p

	{ kTheWindow,	"bgColor",		kTheBgColor,	700 },//							D7 p
	{ kTheWindow,	"color",		kTheColor,		1000 },//									D10 p
	{ kTheWindow,	"drawRect",		kTheDrawRect,	400 },//				D4 p
	{ kTheWindow,	"fileName",		kTheFileName,	400 },//				D4 p
	{ kTheWindow,	"modal",		kTheModal,		400 },//				D4 p
	{ kTheWindow,	"name",			kTheName,		400 },//				D4 p
	{ kTheWindow,	"picture",		kThePicture,	700 },//							D7 p
	{ kTheWindow,	"rect",			kTheRect,		400 },//				D4 p
	{ kTheWindow,	"title",		kTheTitle,		400 },//				D4 p
	{ kTheWindow,	"titleVisible",	kTheTitleVisible,400 },//				D4 p
	{ kTheWindow,	"sizeState",	kTheSizeState,	1000 },//								D10 p
	{ kTheWindow,	"sourceRect",	kTheSourceRect,	400 },//				D4 p
	{ kTheWindow,	"visible",		kTheVisible,	400 },//				D4 p
	{ kTheWindow,	"windowBehind",	kTheWindowBehind,800 },//							D8 p
	{ kTheWindow,	"windowInFront",kTheWindowInFront,800 },//							D8 p
	{ kTheWindow,	"windowType",	kTheWindowType,	400 },//				D4 p

	{ kTheMenuItem,	"checkmark",	kTheCheckMark,	300 },//		D3 p
	{ kTheMenuItem, "enabled",		kTheEnabled,	300 },//		D3 p
	{ kTheMenuItem, "name",			kTheName,		300 },//		D3 p
	{ kTheMenuItem, "script",		kTheScript,		300 },//		D3 p
	{ kTheMenuItems,"number",		kTheNumber,		300 },//		D3 p 			// number of menuitems of menu <xx>

	{ kTheMenu,		"name",			kTheName,		300 },//		D3 p

	{ kTheCastMembers,	"number",	kTheNumber,		300 },// 		D3 p

	{ kTheCastLibs,		"number",	kTheNumber,		500 },//					D5 p

	{ kTheDate,		"short",		kTheShort,		300 },//		D3 f
	{ kTheDate,		"long",			kTheLong,		300 },//		D3 f
	{ kTheDate,		"abbreviated",	kTheAbbr,		300 },//		D3 f
	{ kTheDate,		"abbrev",		kTheAbbr,		300 },//		D3 f
	{ kTheDate,		"abbr",			kTheAbbr,		300 },//		D3 f
	{ kTheTime,		"short",		kTheShort,		300 },//		D3 f
	{ kTheTime,		"long",			kTheLong,		300 },//		D3 f
	{ kTheTime,		"abbreviated",	kTheAbbr,		300 },//		D3 f
	{ kTheTime,		"abbrev",		kTheAbbr,		300 },//		D3 f
	{ kTheTime,		"abbr",			kTheAbbr,		300 },//		D3 f

	{ kTheSoundEntity,"mostRecentCuePoint",kTheMostRecentCuePoint,600 },//		D6 p
	{ kTheSoundEntity,"volume",		kTheVolume,		300 },//		D3 p

	{ kTheNOEntity, nullptr, kTheNOField, 0 }
};

// Later versions do not know these properties any more
static const struct {
	const char *name;
	int removed;	// The first version without it
} removedEntities[] = {
	{ "fullColorPermit",	700 },
	{ "imageDirect",		700 }
};

void Lingo::initTheEntities() {
	// The actions of older movies are run with the commands of Director 2
	const uint16 version = MAX<uint16>(_vm->getVersion(), 200);
	_objectEntityId = kTheObject;

	const TheEntity *e = entities;
	_entityNames.resize(kTheMaxTheEntityType);

	while (e->entity != kTheNOEntity) {
		if (e->version <= version) {
			_theEntities[e->name] = e;

			_entityNames[e->entity] = e->name;
		}

		e++;
	}

	for (auto &it : removedEntities) {
		if (version >= it.removed)
			_theEntities.erase(it.name);
	}

	const TheEntityField *f = fields;
	_fieldNames.resize(kTheMaxTheFieldType);

	while (f->entity != kTheNOEntity) {
		if (f->version <= version) {
			_theEntityFields[Common::String::format("%d%s", f->entity, f->name)] = f;

			_fieldNames[f->field] = f->name;
		}

		// Store all fields for kTheObject
		_theEntityFields[Common::String::format("%d%s", _objectEntityId, f->name)] = f;

		f++;
	}
}

void Lingo::cleanUpTheEntities() {
	_entityNames.clear();
	_fieldNames.clear();
}

const char *Lingo::entity2str(int id) {
	static char buf[20];

	if (id && id < kTheMaxTheEntityType && !_entityNames[id].empty())
		return _entityNames[id].c_str();

	snprintf(buf, 19, "#%d", id);

	return (const char *)buf;
}
const char *Lingo::field2str(int id) {
	static char buf[20];

	if (id && id < kTheMaxTheFieldType && !_fieldNames[id].empty())
		return _fieldNames[id].c_str();

	snprintf(buf, 19, "#%d", id);

	return (const char *)buf;
}

#define getTheEntitySTUB(entity) \
	warning("Lingo::getTheEntity(): Unprocessed getting entity %s", entity2str(entity));

// The names of the sound outputs, the first one is the default
static Common::StringArray getSoundDevices() {
	Common::StringArray devices;
	if (g_director->getPlatform() == Common::kPlatformWindows) {
		devices.push_back("DirectSound");
		devices.push_back("MacroMix");
		devices.push_back("QT3Mix");
	} else {
		devices.push_back("MacSoundManager");
	}

	return devices;
}

static Common::String encodeMenuName(const Common::String &name) {
	return name.decode(Common::kUtf8).encode(g_director->_wm->getMenu()->getMenuEncoding());
}

static Common::String decodeMenuName(const Common::String &name) {
	return name.decode(g_director->_wm->getMenu()->getMenuEncoding()).encode(Common::kUtf8);
}

// The last release of each version. Director MX (9) says 8.5.1.
static const char *getProductVersion(uint16 version) {
	return version >= 1200 ? "12.0" : version >= 1150 ? "11.5.9" : version >= 1100 ? "11.0.3" : version >= 1000 ? "10.1" :
		version >= 850 ? "8.5.1" : version >= 800 ? "8.0" : version >= 700 ? "7.0.2" : version >= 650 ? "6.5" : version >= 600 ? "6.0" : "5.0.1";
}

Datum Lingo::getTheEntity(int entity, Datum &id, int field) {
	debugC(3, kDebugLingoThe, "Lingo::getTheEntity(%s, %s, %s)", entity2str(entity), id.asString(true).c_str(), field2str(field));
	debugC(3, kDebugLingoExec, "Lingo::getTheEntity(%s, %s, %s)", entity2str(entity), id.asString(true).c_str(), field2str(field));

	Datum d;
	Movie *movie = _vm->getCurrentMovie();

	if (!movie) {
		warning("Lingo::getTheEntity(): Movie is missing");
		d.type = VOID;

		return d;
	}

	g_debugger->entityReadHook(entity, field);

	LingoArchive *mainArchive = movie->getMainLingoArch();
	Score *score = movie->getScore();

	switch (entity) {
	case kTheActiveWindow:
		// The window of the running script, not the one in front
		d = Datum(g_director->getCurrentWindow());
		break;

	case kTheActive3dRenderer:
		d = RendererServicesObject::get()->getProp("renderer");
		break;

	case kTheActiveCastLib:
		d = _activeCastLib;
		break;

	case kTheActorList:
		d = g_lingo->_actorList;
		break;

	case kTheAllowCustomCaching:
	case kTheAllowGraphicMenu:
	case kTheAllowSaveLocal:
	case kTheAllowTransportControl:
	case kTheAllowVolumeControl:
	case kTheAllowZooming:
	case kTheDisableImagingTransformation:
	case kTheEditShortCutsEnabled:
	case kTheInlineImeEnabled:
		// These have no effect here
		d = _settings.getValOrDefault(entity, entity != kTheAllowTransportControl && entity != kTheDisableImagingTransformation &&
			(entity != kTheInlineImeEnabled || g_director->getVersion() >= 1100));
		break;

	case kTheBgStageColor:
		d = g_director->getStage()->getField(kTheBgColor);
		break;

	case kTheCommandLine:
		d = Common::String();
		break;

	case kTheDebugPlaybackEnabled:
		d = 0;	// Only the authoring program has it
		break;

	case kTheMovieFileVersion:
		d = Common::String::format("%d", humanVersion(movie->getCast()->_version));
		break;

	case kTheMovieXtraList:
		d.type = ARRAY;
		d.u.farr = new FArray();

		for (auto &it : movie->_xtraNames) {
			Datum name(movie->_executionStyle10 ? "fileName" : "name"), entry;
			name.type = SYMBOL;
			entry.type = PARRAY;
			entry.u.parr = new PArray;
			entry.u.parr->arr.push_back(PCell(name, Datum(it)));
			d.u.farr->arr.push_back(entry);
		}
		break;

	case kTheAlertHook:
		d = g_lingo->_alertHook;
		break;

	case kTheApplicationName:
	case kTheApplicationPath: {
		// A program can be in a folder of the game
		const Common::String name = g_director->getEXEName();
		const size_t separator = name.findLastOf(Common::String("/\\:"));
		const size_t length = separator == Common::String::npos ? 0 : separator + 1;
		if (entity == kTheApplicationName)
			d = name.substr(length);
		else
			d = _vm->getRootPrefix() + convertPath(name.substr(0, length));
		break;
	}

	case kTheBeepOn:
		d = (int)movie->_isBeepOn;
		break;
	case kTheButtonStyle:
		d = (int)(g_director->_wm->_mode & Graphics::kWMModeButtonDialogStyle);
		break;
	case kTheCast:
		d = getTheCast(id, field);
		break;
	case kTheCastLibs: // D5
		d = getCastLibsNum();
		break;
	case kTheCastMembers:
		{
			uint16 castLibID = 0;

			// Compiled scripts leave the cast library on the stack
			if (g_director->getVersion() >= 500 && id.type == VOID) {
				// Zero is the default one here
				const Datum castLib = g_lingo->pop();
				if (castLib.type == CASTLIBREF) {
					castLibID = castLib.u.i;
				} else if (castLib.type != INT || castLib.u.i) {
					g_lingo->push(castLib);
					LB::b_castLib(1);
					castLibID = (uint16)g_lingo->pop().u.i;
				}
			}

			d = getMembersNum(castLibID);
		}
		break;
	case kTheCenterStage:
		d = g_director->_centerStage;
		break;
	case kTheCheckBoxAccess:
		d = movie->_checkBoxAccess;
		break;
	case kTheCheckBoxType:
		d = movie->_checkBoxType;
		break;
	case kTheChunk:
		d = getTheChunk(id, field);
		break;
	case kTheClickLoc:
		d.u.farr = new FArray;

		d.u.farr->arr.push_back(movie->_lastClickPos.x);
		d.u.farr->arr.push_back(movie->_lastClickPos.y);
		d.type = POINT;
		break;
	case kTheClickOn:
		// Even in D4, `the clickOn` uses the old "active" sprite instead of mouse sprite.
		d = (int)movie->_lastClickedSpriteId;
		break;
	case kTheColorDepth:
		// bpp. 1, 2, 4, 8, 32
		d = _vm->_colorDepth;
		break;
	case kTheColorQD:
		d = 1;
		break;
	case kTheCommandDown:
		if (g_director->getPlatform() == Common::kPlatformWindows)
			d = (_vm->_keyFlags & Common::KBD_CTRL) ? 1 : 0;
		else
			d = (_vm->_keyFlags & Common::KBD_META) ? 1 : 0;
		break;
	case kTheControlDown:
		d = (_vm->_keyFlags & Common::KBD_CTRL) ? 1 : 0;
		break;
	case kTheCpuHogTicks:
		// Mac-onlym specifies how often Director yeilds to other applications.
		// Default is 20 ticks (1/3 second)
		d = 20;
		break;
	case kTheCurrentSpriteNum:
		d = (int)movie->_currentSpriteNum;
		break;
	case kTheDate:
		d = getTheDate(field);
		break;
	case kTheDeskTopRectList:
		d = getTheDeskTopRectList();
		break;

	case kTheDisplayTemplate:
		d = WindowOptions::getTemplate(g_director->getCurrentWindow());
		break;

	case kTheDigitalVideoTimeScale:
		d = score->_currentDigitalVideoTimeScale;
		break;
	case kTheDoubleClick:
		// Always measured against the last two clicks.
		// 25 ticks seems to be the threshold for a double click.
		d = (movie->_lastClickTime - movie->_lastClickTime2) <= 25 ? 1 : 0;
		break;
	case kTheEmulateMultiButtonMouse:
		d = g_director->_emulateMultiButtonMouse ? 1 : 0;
		break;

	case kTheEnableInkmodeLimitations:
		d = movie->hasInkLimitations() ? 1 : 0;
		break;

	case kTheEnvironment:
		d = getTheEnvironment();
		break;

	case kTheExitLock:
		d = g_lingo->_exitLock;
		break;
	case kTheField:
		d = getTheField(id, field);
		break;
	case kTheFixStageSize:
		d = (int)g_director->_fixStageSize;
		break;
	case kTheFloatPrecision:
		d = _floatPrecision;
		break;
	case kTheFrame:
		d = (int)score->getCurrentFrameNum();
		break;
	case kTheFrameLabel:
		d = score->getFrameLabel(score->getCurrentFrameNum());
		if (d.u.s->empty() && _vm->getVersion() >= 500 && !score->hasLabel(score->getCurrentFrameNum()))
			d = 0;
		break;
	case kTheFramePalette:
		d = score->getCurrentPalette().toMultiplex();
		break;
	case kTheFrameScript:
		d = score->_currentFrame->_mainChannels.actionId.toMultiplex();
		break;
	case kTheFrameSound1:
		d = score->_currentFrame->_mainChannels.sound1.toMultiplex();
		break;
	case kTheFrameSound2:
		d = score->_currentFrame->_mainChannels.sound2.toMultiplex();
		break;
	case kTheFrameTempo:
		d = score->_currentFrameRate;
		break;
	case kTheFrameTransition:
		d = score->_currentFrame->_mainChannels.trans.toMultiplex();
		break;
	case kTheFreeBlock:
	case kTheFreeBytes:
		d = 32 * 1024 * 1024;	// Let's have 32 Mbytes
		break;

	case kTheFrontWindow:
		d = Datum(g_director->getFrontWindow());
		break;

	case kTheGlobals:
		d = Datum(new GlobalsObject());
		break;

	case kTheFullColorPermit:
		d = _fullColorPermit ? 1 : 0;
		break;

	case kTheIdleHandlerPeriod:
		d = g_director->getCurrentWindow()->getIdleHandlerPeriod();
		break;

	case kTheIdleLoadMode:
		d = _idleLoadMode;
		break;

	case kTheIdleLoadPeriod:
		d = _idleLoadPeriod;
		break;

	case kTheIdleLoadTag:
		d = _idleLoadTag;
		break;

	case kTheIdleReadChunkSize:
		d = _idleReadChunkSize;
		break;

	case kTheImageDirect:
		d = 0;					// Setting it changes nothing
		break;
	case kTheItemDelimiter:
		{
			Common::U32String ch(g_lingo->_itemDelimiter);
			d.type = STRING;
			d.u.s = new Common::String(ch, Common::kUtf8);
		}
		break;
	case kTheKey:
		if (_vm->_key > 0 && _vm->_key < 0x80) {
			d = Common::String::format("%c", (char)_vm->_key);
		} else {
			d = Common::String();
		}
		break;

	case kTheKeyboardFocusSprite:
		d = TextXtra::getKeyboardFocus();
		break;

	case kTheKeyCode:
		d = _vm->_keyCode;
		break;
	case kTheKeyDownScript:
		d.type = STRING;
		if (mainArchive->primaryEventHandlers.contains(kEventKeyDown))
			d.u.s = new Common::String(mainArchive->primaryEventHandlers[kEventKeyDown]);
		else
			d.u.s = new Common::String();
		break;
	case kTheKeyPressed:
		{
			// Empty when no key is held down
			Common::U32String buf;
			if (_vm->_heldKey != Common::KEYCODE_INVALID && _vm->_pressedKey)
				buf.insertChar(_vm->_pressedKey, 0);

			// This is the only way to get a new "the key" while a handler runs.
			// Before D7 it gets empty, too, if no key is held down
			if (!buf.empty()) {
				_vm->_key = _vm->_pressedKey;
				_vm->_keyCode = _vm->_pressedKeyCode;
			} else if (_vm->getVersion() < 700) {
				_vm->_key = 0;
			}

			d = buf.encode();
		}
		break;
	case kTheKeyUpScript:
		d.type = STRING;
		if (mainArchive->primaryEventHandlers.contains(kEventKeyUp))
			d.u.s = new Common::String(mainArchive->primaryEventHandlers[kEventKeyUp]);
		else
			d.u.s = new Common::String();
		break;

	case kTheMarkerList:
		d = score->getMarkerList();
		break;

	case kTheLabelList:
		d.type = STRING;
		d.u.s = score->getLabelList();
		break;
	case kTheLastClick:
		d = (int)(_vm->getMacTicks() - movie->_lastClickReset);
		break;
	case kTheLastEvent:
		d = (int)(_vm->getMacTicks() - movie->_lastEventTime);
		break;

	case kTheLastChannel:
		d = score->_numChannelsDisplayed;
		break;

	case kTheLastFrame:
		d = (int)score->getFramesNum() - 1;
		break;
	case kTheLastKey:
		d = (int)(_vm->getMacTicks() - movie->_lastKeyTime);
		break;
	case kTheLastRoll:
		d = (int)(_vm->getMacTicks() - movie->_lastRollTime);
		break;
	case kTheMachineType:
		// These are actually coming from Gestalt machineType
		//
		// 1 - Macintosh 512Ke			D2
		// 2 - Macintosh Plus			D2
		// 3 - Macintosh SE				D2
		// 4 - Macintosh II				D2
		// 5 - Macintosh IIx			D2
		// 6 - Macintosh IIcx			D2
		// 7 - Macintosh SE/30			D2
		// 8 - Macintosh Portable		D2
		// 9 - Macintosh IIci			D2
		// 11 - Macintosh IIfx			D3
		// 15 - Macintosh Classic		D3
		// 16 - Macintosh IIsi			D3
		// 17 - Macintosh LC			D3
		// 18 - Macintosh Quadra 900	D3
		// 19 - PowerBook 170			D3
		// 20 - Macintosh Quadra 700	D3
		// 21 - Classic II				D3
		// 22 - PowerBook 100			D3
		// 23 - PowerBook 140			D3
		// 24 - Macintosh Quadra 950	D4
		// 25 - PowerBook Duo 210		D4
		// 27 - Macintosh LCIII			D4
		// 28 - Macintosh Centris 650	D4
		// 30 - PowerBook Duo 230		D4
		// 31 - PowerBook 180			D4
		// 32 - PowerBook 160			D4
		// 33 - Macintosh Quadra 800	D4
		// 35 - Macintosh LC II			D4
		// 42 - Macintosh IIvi			D4
		// 45 - Power Macintosh 7100/70	D5
		// 46 - Macintosh IIvx			D4
		// 47 - Macintosh Color Classic	D4
		// 48 - PowerBook 165c			D4
		// 50 - Macintosh Centris 610	D4
		// 52 - PowerBook 145			D4
		// 53 - PowerComputing 8100/100	D5
		// 70 - PowerBook 540C			D6 // "Director 6 Demystified" p.818
		// 73 - Power Macintosh 6100/60	D5
		// 76 - Macintosh Quadra 840av	D4
		// 256 - IBM PC-type machine	D3
		d = _vm->_machineType;
		break;
	case kTheMaxInteger:
		d = 2147483647; // (2^31)-1 [max 32bit signed integer]
		break;
	case kTheMemorySize:
		d = 32 * 1024 * 1024;	// Let's have 32 Mbytes
		break;
	case kTheMenu:
		if (!g_director->_wm->getMenu()) {
			warning("Lingo::getTheEntity(): Menu does not exist!");
			break;
		}

		d.type = STRING;
		Graphics::MacMenuItem *menuRef;
		menuRef = nullptr;

		if (id.u.menu->menuIdNum == -1) {
			menuRef = g_director->_wm->getMenu()->getMenuItem(encodeMenuName(*id.u.menu->menuIdStr));
		} else {
			menuRef = g_director->_wm->getMenu()->getMenuItem(id.u.menu->menuIdNum - 1);
		}
		d.u.s = new Common::String();
		*d.u.s = decodeMenuName(g_director->_wm->getMenu()->getName(menuRef));
		break;
	case kTheMenuItem:
		if (!g_director->_wm->getMenu()) {
			warning("Lingo::getTheEntity(): Menu does not exist!");
			break;
		}
		Graphics::MacMenuItem *menu, *menuItem;
		menu = nullptr, menuItem = nullptr;

		if (id.u.menu->menuIdNum == -1) {
			menu = g_director->_wm->getMenu()->getMenuItem(encodeMenuName(*id.u.menu->menuIdStr));
		} else {
			menu = g_director->_wm->getMenu()->getMenuItem(id.u.menu->menuIdNum - 1);
		}
		if (id.u.menu->menuItemIdNum == -1) {
			menuItem = g_director->_wm->getMenu()->getSubMenuItem(menu, encodeMenuName(*id.u.menu->menuItemIdStr));
		} else {
			menuItem = g_director->_wm->getMenu()->getSubMenuItem(menu, id.u.menu->menuItemIdNum - 1);
		}

		switch (field) {
		case kTheCheckMark:
			d = g_director->_wm->getMenuItemCheckMark(menuItem);
			break;
		case kTheEnabled:
			d = g_director->_wm->getMenuItemEnabled(menuItem);
			break;
		case kTheName:
			d.type = STRING;
			d.u.s = new Common::String;
			*(d.u.s) = decodeMenuName(g_director->_wm->getMenuItemName(menuItem));
			break;
		case kTheScript:
			d = g_director->_wm->getMenuItemAction(menuItem);
			break;
		default:
			warning("Lingo::getTheEntity(): Unprocessed setting field \"%s\" of entity %s", field2str(field), entity2str(entity));
			break;
		}
		break;
	case kTheMenuItems:
		d = getMenuItemsNum(id);
		break;
	case kTheMenus:
		d = getMenuNum();
		break;

	case kTheMilliSeconds:
		d = (int)g_system->getMillis();
		break;

	case kTheMouseCast:
		{
			// TODO: How is this handled with multiple casts in D5?
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos);
			if (spriteId) {
				d = score->getSpriteById(spriteId)->_castId.toMultiplex();
			} else {
				d = -1;
			}
		}
		break;
	case kTheMouseChar:
		{
			// maybe a better handling is iterate channels and check the text sprite that enclose the cursor
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos);
			Channel *ch = score->getChannelById(spriteId);
			d = ch->getMouseChar(pos.x, pos.y);
		}
		break;
	case kTheMouseDown:
		if (Director::DT::isMouseInputIgnored()) {
			d = 0;
		} else {
			d = g_system->getEventManager()->getButtonState() & (1 << Common::MOUSE_BUTTON_LEFT | 1 << Common::MOUSE_BUTTON_RIGHT) ? 1 : 0;
		}
		break;
	case kTheMouseDownScript:
		d.type = STRING;
		if (mainArchive->primaryEventHandlers.contains(kEventMouseDown))
			d.u.s = new Common::String(mainArchive->primaryEventHandlers[kEventMouseDown]);
		else
			d.u.s = new Common::String();
		break;
	case kTheMouseH:
		d = g_director->getCurrentWindow()->getMousePos().x;
		break;
	case kTheMouseItem:
		{
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos);
			Channel *ch = score->getChannelById(spriteId);
			d = ch->getMouseItem(pos.x, pos.y);
		}
		break;
	case kTheMouseLine:
		{
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos);
			Channel *ch = score->getChannelById(spriteId);
			d = ch->getMouseLine(pos.x, pos.y);
		}
		break;

	case kTheMouseLoc:
		d = Datum(g_director->getCurrentWindow()->getMousePos());
		break;

	case kTheMouseMember:
		{
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos);
			if (spriteId) {
				d = score->getSpriteById(spriteId)->_castId;
			} else {
				d = getVoid();
			}
		}
		break;
	case kTheMouseUp:
		if (Director::DT::isMouseInputIgnored()) {
			d = 1;
		} else {
			d = g_system->getEventManager()->getButtonState() & (1 << Common::MOUSE_BUTTON_LEFT | 1 << Common::MOUSE_BUTTON_RIGHT) ? 0 : 1;
		}
		break;
	case kTheMouseUpScript:
		d.type = STRING;
		if (mainArchive->primaryEventHandlers.contains(kEventMouseUp))
			d.u.s = new Common::String(mainArchive->primaryEventHandlers[kEventMouseUp]);
		else
			d.u.s = new Common::String();
		break;
	case kTheMouseV:
		d = g_director->getCurrentWindow()->getMousePos().y;
		break;
	case kTheMouseWord:
		{
			// same issue as MouseChar, check MouseChar above
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos);
			Channel *ch = score->getChannelById(spriteId);
			d = ch->getMouseWord(pos.x, pos.y);
		}
		break;
	case kTheMovie:
	case kTheMovieName:
		d.type = STRING;
		d.u.s = new Common::String(movie->getMacName());
		break;

	case kTheMovieAboutInfo:
		// 0 without the text in the file
		d = movie->_hasAboutInfo ? Datum(movie->_aboutInfo) : Datum(0);
		break;

	case kTheMovieCopyrightInfo:
		d = movie->_hasCopyrightInfo ? Datum(movie->_copyrightInfo) : Datum(0);
		break;

	case kTheMovieImageCompression:
		d = Common::String(movie->_imageCompression == kImageCompressionJpeg ? "jpeg" : "standard");
		d.type = SYMBOL;
		break;

	case kTheMovieImageQuality:
		d = movie->_imageQuality;
		break;

	case kTheMovieFileFreeSize:
		d = 0;	// Let's pretend the movie is compactified
		break;
	case kTheMovieFileSize:
		d = (int)movie->getArchive()->getFileSize();
		break;
	case kTheMoviePath:
	case kThePathName:
		d.type = STRING;
		d.u.s = new Common::String(_vm->getCurrentAbsolutePath());
		break;
	case kTheMultiSound:
		// We always support multiple sound channels!
		d = 1;
		break;
	case kTheNetThrottleTicks:
		// This is default in Mac Director.
		// Specifies the frequency of servicing to a network
		d = 15;
		break;
	case kTheOptionDown:
		d = (_vm->_keyFlags & Common::KBD_ALT) ? 1 : 0;
		break;
	case kTheOrganizationName:
		d = Common::String("ScummVM Team");
		break;
	case kTheParamCount:
		d = g_lingo->_state->callstack[g_lingo->_state->callstack.size() - 1]->paramCount;
		break;
	case kThePauseState:
		d = (int) g_director->getCurrentWindow()->_playbackPaused;
		break;
	case kThePerFrameHook:
		d = _perFrameHook;
		break;
	case kThePlatform:  // D5
		// ScummVM doesn't track different OS versions;
		// for now let's assume every game from D5 onwards was
		// x86-32 or PowerPC.
		if (g_director->getPlatform() == Common::kPlatformWindows) {
			if (g_director->getVersion() >= 500) {
				d = Datum("Windows,32");
			} else {
				d = Datum("Windows,16");
			}
		} else {
			// Macintosh or pippin
			if (g_director->getVersion() >= 500) {
				d = Datum("Macintosh,PowerPC");
			} else {
				d = Datum("Macintosh,68k");
			}
		}
		break;

	case kThePreferred3dRenderer:
		d = RendererServicesObject::get()->getPreferredRenderer();
		break;

	case kThePreloadEventAbort:
		d = (int)movie->_preLoadEventAbort;
		break;
	case kThePreLoadRAM:
		d = 0;		// We always have unlimited RAM
		break;
	case kThePi:
		d = M_PI;
		break;
	case kTheProductName:
		d = Common::String("Director");
		break;
	case kTheProductVersion:
		d = Common::String(getProductVersion(g_director->getVersion()));
		break;
	case kTheQuickTimePresent:
		// QuickTime is always present for ScummVM
		d = 1;
		break;
	case kTheRandomSeed:
		d = (int)g_director->_rnd.getSeed();
		break;
	case kTheResult:
		d = g_lingo->_theResult;
		break;
	case kTheRightMouseDown:
		if (Director::DT::isMouseInputIgnored()) {
			d = 0;
		} else {
			d = g_system->getEventManager()->getButtonState() & (1 << Common::MOUSE_BUTTON_RIGHT) ? 1 : 0;
		}
		break;
	case kTheRightMouseUp:
		if (Director::DT::isMouseInputIgnored()) {
			d = 1;
		} else {
			d = g_system->getEventManager()->getButtonState() & (1 << Common::MOUSE_BUTTON_RIGHT) ? 0 : 1;
		}
		break;
	case kTheRollOver:
		d = score->getSpriteIDFromPos(g_director->getCurrentWindow()->getMousePos());
		break;
	case kTheRomanLingo:
		d = g_lingo->_romanLingo;
		warning("BUILDBOT: the romanLingo is get, value is %d", g_lingo->_romanLingo);
		break;
	case kTheRunMode:
		if (ConfMan.hasKey("director_runMode"))
			d = Datum(ConfMan.get("director_runMode"));
		else {
			d = Datum("Projector");
		}
		break;
	case kTheScummvmVersion:
		d = _vm->getVersion();
		break;
	case kTheSearchCurrentFolder:
		d = _searchCurrentFolder;
		break;
	case kTheSearchPath:
	case kTheSearchPaths:
		d = g_lingo->_searchPath;
		break;
	case kTheSelection:
		d = g_director->getVersion() < 700 ? Datum(0) : Datum(Common::String());

		if (movie->_currentEditableTextChannel) {
			Channel *channel = score->_channels[movie->_currentEditableTextChannel];

			if (channel->_widget) {
				Common::String selection = Common::convertFromU32String(((Graphics::MacText *)channel->_widget)->getSelection());
				selection.replace('\n', '\r');
				d = selection;
			}
		}
		break;
	case kTheSelEnd:
	case kTheSelStart:
		d = 0;

		if (movie->_currentEditableTextChannel) {
			Channel *channel = score->_channels[movie->_currentEditableTextChannel];

			if (channel->_widget) {
				d = (int)((Graphics::MacText *)channel->_widget)->getSelectionIndex(entity == kTheSelStart);
			}
		}
		break;
	case kTheSerialNumber:
		d = Common::String("DRW600-01234-56789-01234");
		break;
	case kTheShiftDown:
		d = (_vm->_keyFlags & Common::KBD_SHIFT) ? 1 : 0;
		break;
	case kTheSoundEnabled:
		d = _vm->getCurrentWindow()->getSoundManager()->getSoundEnabled();
		break;
	case kTheSoundEntity:
		{
			switch (field) {
			case kTheMostRecentCuePoint:
				d = _vm->getCurrentWindow()->getSoundManager()->getMostRecentCuePoint(id.asInt());
				break;
			case kTheVolume:
				d = _vm->getCurrentWindow()->getSoundManager()->getChannelVolume(id.asInt());
				break;
			default:
				warning("Lingo::getTheEntity(): Unprocessed getting field \"%s\" of entity %s", field2str(field), entity2str(entity));
				break;
			}
		}
		break;
	case kTheSoundDevice:
		d = _soundDevice.empty() ? getSoundDevices()[0] : _soundDevice;
		break;

	case kTheSoundDeviceList:
		d.type = ARRAY;
		d.u.farr = new FArray;
		for (auto &it : getSoundDevices())
			d.u.farr->arr.push_back(Datum(it));
		break;

	case kTheNetPresent:
		// The network functions do not load anything, so movies had better not use them
		d = 0;
		break;

	case kThePaletteMapping:
		d = movie->_remapPalettesWhenNeeded;
		break;

	case kTheSafePlayer:
		d = _safePlayer;
		break;

	case kTheScoreSelection:
		// Only in the score window
		d.type = ARRAY;
		d.u.farr = new FArray;
		break;

	case kTheSoundKeepDevice:
		// System property; for Windows only, prevents the sound driver from unloading
		// and reloading each time a sound needs to play. The default value is TRUE.
		d = _soundKeepDevice;
		break;

	case kTheSoundMixMedia:
		d = _soundMixMedia;
		break;
	case kTheSoundLevel:
		// getting sound level of channel 1, maybe need to be amended in higher version
		d = _vm->getCurrentWindow()->getSoundManager()->getChannelVolume(1) / 32;
		break;
	case kTheSprite:
		d = getTheSprite(id, field);
		break;
	case kTheStage:
		d = _vm->getStage();
		break;
	case kTheStageBottom:
		d = _vm->getStage()->_window->getInnerDimensions().bottom;
		break;
	case kTheStageColor:
		d = g_director->getColorIndex(g_director->getCurrentWindow()->getStageColor());
		break;
	case kTheStageLeft:
		d = _vm->getStage()->_window->getInnerDimensions().left;
		break;
	case kTheStageRight:
		d = _vm->getStage()->_window->getInnerDimensions().right;
		break;
	case kTheStageTop:
		d = _vm->getStage()->_window->getInnerDimensions().top;
		break;
	case kTheStillDown:
		if (Director::DT::isMouseInputIgnored()) {
			d = 0;
		} else {
			d = _vm->_wm->_mouseDown;
		}
		break;
	case kTheSwitchColorDepth:
		d = _switchColorDepth;
		break;

	case kTheSystemDate:
		d = LingoValues::getDate(LingoValues::getSystemTime());
		break;

	case kTheTicks:
		d = (int)_vm->getMacTicks();
		break;
	case kTheTime:
		d = getTheTime(field);
		break;
	case kTheTimeoutKeyDown:
		d= movie->_timeOutKeyDown;
		break;
	case kTheTimeoutLapsed:
		d = (int)(_vm->getMacTicks() - movie->_lastTimeOut);
		break;
	case kTheTimeoutLength:
		d = (int)movie->_timeOutLength;
		break;
	case kTheTimeoutMouse:
		d = movie->_timeOutMouse;
		break;
	case kTheTimeoutPlay:
		d = movie->_timeOutPlay;
		break;

	case kTheTimeoutList:
		d = g_director->getCurrentWindow()->_timeoutList;
		break;

	case kTheTimeoutScript:
		d.type = STRING;
		if (mainArchive->primaryEventHandlers.contains(kEventTimeout))
			d.u.s = new Common::String(mainArchive->primaryEventHandlers[kEventTimeout]);
		else
			d.u.s = new Common::String();
		break;
	case kTheTimer:
		d = (int)(_vm->getMacTicks() - movie->_lastTimerReset);
		break;
	case kTheTrace:
		d = (int) g_lingo->_trace;
		break;
	case kTheTraceLoad:
		d = g_lingo->_traceLoad;
		break;
	case kTheTraceLogFile:
		d.type = STRING;
		d.u.s = new Common::String(g_director->_traceLogFileName);
		break;

	case kTheScriptExecutionStyle:
		d = movie->_executionStyle10 ? 10 : 9;
		break;

	case kTheUpdateMovieEnabled:
		d = (int)movie->_updateMovieEnabled;
		break;

	case kTheUseFastQuads:
		d = (int)movie->_useFastQuads;
		break;

	case kTheUpdateLock:
		d = (int)movie->_updateLock;
		break;

	case kTheUserName:
		d = Common::String("ScummVM");
		break;
	case kTheVideoForWindowsPresent:
		d = g_director->getPlatform() == Common::kPlatformWindows ? 1 : 0;
		break;
	case kTheWindow:
		g_lingo->push(id);
		LB::b_window(1);
		{
			const Datum window = g_lingo->pop();
			if (window.type == OBJECT && !window.u.obj->hasField(field))
				g_lingo->lingoError("Property not found: %s", field2str(field));
			else if (window.type == OBJECT)
				d = window.u.obj->getField(field);
			else
				g_lingo->lingoError("Window not found: %s", id.asString(true).c_str());
		}
		break;
	case kTheWindowList:
		d = g_lingo->_windowList;

		if (movie->_executionStyle10) {
			Window *stage = g_director->getStage();
			bool found = false;
			for (auto &it : d.u.farr->arr)
				found |= it.type == OBJECT && it.u.obj == stage;
			if (!found)
				d.u.farr->arr.push_back(Datum(stage));
		} else {
			// The style has changed
			Common::Array<Datum> &windows = d.u.farr->arr;
			for (uint i = 0; i < windows.size(); i++) {
				if (windows[i].type == OBJECT && windows[i].u.obj == g_director->getStage())
					windows.remove_at(i--);
			}
		}
		break;

	case kTheXtraList: // D7
		d = getXtraList();
		break;

	case kTheXtras: // D5
		d = getXtrasNum();
		break;
	default:
		warning("Lingo::getTheEntity(): Unprocessed getting field \"%s\" of entity %s", field2str(field), entity2str(entity));
		break;
	}

	return d;
}

#define setTheEntitySTUB(entity) \
	warning("Lingo::setTheEntity(): Unprocessed setting entity %s", entity2str(entity));

#define setTheEntityReadOnly(entity) \
	warning("Lingo::setTheEntity: Attempt to set read-only entity %s", entity2str(entity));

void Lingo::setTheEntity(int entity, Datum &id, int field, Datum &d) {
	debugC(3, kDebugLingoThe, "Lingo::setTheEntity(%s, %s, %s, %s)", entity2str(entity), id.asString(true).c_str(), field2str(field), d.asString(true).c_str());
	debugC(3, kDebugLingoExec, "Lingo::setTheEntity(%s, %s, %s, %s)", entity2str(entity), id.asString(true).c_str(), field2str(field), d.asString(true).c_str());

	Movie *movie = _vm->getCurrentMovie();
	Score *score = movie->getScore();

	switch (entity) {
	case kTheActive3dRenderer:
		setTheEntityReadOnly(kTheActive3dRenderer);
		break;

	case kTheActiveCastLib:
		_activeCastLib = d;
		break;

	case kTheActorList:
		g_lingo->_actorList = d;
		break;

	case kTheAllowCustomCaching:
	case kTheAllowGraphicMenu:
	case kTheAllowSaveLocal:
	case kTheAllowTransportControl:
	case kTheAllowVolumeControl:
	case kTheAllowZooming:
	case kTheDisableImagingTransformation:
	case kTheEditShortCutsEnabled:
	case kTheInlineImeEnabled:
	case kTheDebugPlaybackEnabled:
		if (d.isNumeric() || d.isVoid())
			_settings[entity] = d.asInt() != 0;
		else
			lingoError("Wrong type");
		break;

	case kTheBgStageColor:
		g_director->getStage()->setField(kTheBgColor, d);
		break;

	case kTheAlertHook:
		if (d.type == OBJECT || (d.type == INT && !d.u.i) || d.type == VOID)
			g_lingo->_alertHook = d.type == OBJECT ? d : Datum(0);
		else
			g_lingo->lingoError("Object expected");
		break;
	case kTheBeepOn:
		movie->_isBeepOn = (bool)d.u.i;
		break;
	case kTheButtonStyle:
		if (d.asInt())
			g_director->_wm->_mode = g_director->_wmMode | Graphics::kWMModeButtonDialogStyle;
		else
			g_director->_wm->_mode = g_director->_wmMode;
		break;
	case kTheCast:
		setTheCast(id, field, d);
		break;
	case kTheCenterStage:
		g_director->_centerStage = d.asInt();
		break;
	case kTheCheckBoxAccess:
		movie->_checkBoxAccess = d.asInt();
		break;
	case kTheCheckBoxType:
		movie->_checkBoxType = d.asInt();
		break;
	case kTheChunk:
		setTheChunk(id, field, d);
		break;
	case kTheColorDepth:
		_vm->_colorDepth = d.asInt();

		// bpp. 1, 2, 4, 8, 32
		warning("STUB: Lingo::setTheEntity(): Set color depth to %d", _vm->_colorDepth);
		break;
	case kTheCpuHogTicks:
		// We do not need to do anything special to yield to other applications
		// so, ignore this setting
		break;
	case kTheDigitalVideoTimeScale:
		score->_currentDigitalVideoTimeScale = d.asInt();
		break;
	case kTheExitLock:
		g_lingo->_exitLock = bool(d.asInt());
		break;
	case kTheEmulateMultiButtonMouse:
		g_director->_emulateMultiButtonMouse = (bool)d.asInt();
		break;

	case kTheEnableInkmodeLimitations:
		movie->setInkLimitations(d.asInt() != 0);
		break;

	case kTheFixStageSize:
		g_director->_fixStageSize = (bool)d.u.i;
		if (d.u.i) {
			g_director->_fixStageRect = movie->_movieRect;
		}
		break;
	case kTheField:
		setTheField(id, field, d);
		break;
	case kTheFloatPrecision:
		_floatPrecision = d.asInt();
		break;
	case kTheFrameLabel:
		// Also without a score recording session
		if (g_director->getVersion() < 500)
			lingoError("Cannot set this property");
		else if (d.type == INT && d.u.i == 0)
			score->removeLabel(score->getCurrentFrameNum());
		else if (d.type == STRING)
			score->setLabel(score->getCurrentFrameNum(), *d.u.s);
		else
			lingoError("String expected");
		break;
	case kTheFramePalette:
		if (score->isRecording()) {
			PaletteInfo palette;
			palette.paletteId = d.asMemberID();

			if (palette.paletteId.member) {
				palette.speed = 30;
				palette.frameCount = palette.cycleCount = movie->_version < kFileVer700 ? 1 : 0;
				palette.normal = true;
				palette.firstColor = palette.lastColor = g_director->transformColor(0x80);
			}

			score->_currentFrame->_mainChannels.palette = palette;
		} else
			setTheEntityReadOnly(kTheFramePalette);
		break;
	case kTheFrameScript:
		if (score->isRecording())
			score->setFrameScript(d.asMemberID());
		else
			setTheEntityReadOnly(kTheFrameScript);
		break;
	case kTheFrameSound1:
	case kTheFrameSound2:
		if (score->isRecording()) {
			const CastMemberID sound = d.asMemberID();
			if (entity == kTheFrameSound1)
				score->_currentFrame->_mainChannels.sound1 = sound;
			else
				score->_currentFrame->_mainChannels.sound2 = sound;

			// The channel becomes a puppet, so it plays now and ignores the score later
			movie->getWindow()->getSoundManager()->setPuppetSound(sound, entity == kTheFrameSound1 ? 1 : 2);
		} else {
			setTheEntityReadOnly(entity);
		}
		break;
	case kTheFrameTempo:
		if (score->isRecording() && movie->_version >= kFileVer600) {
			score->_currentFrame->_mainChannels.tempo = kTempoRate;
			score->_currentFrame->_mainChannels.tempoCuePoint = CLIP(d.asInt(), 1, 999);
		} else if (score->isRecording())
			score->_currentFrame->_mainChannels.tempo = CLIP(d.asInt(), 0, 255);
		else
			setTheEntityReadOnly(kTheFrameTempo);
		break;
	case kTheFrameTransition:
		if (score->isRecording())
			score->_currentFrame->_mainChannels.trans = d.asMemberID();
		else
			setTheEntityReadOnly(kTheFrameTransition);
		break;
	case kTheFullColorPermit:
		_fullColorPermit = d.asInt() != 0;		// We always draw in full color
		break;

	case kTheIdleHandlerPeriod:
		g_director->getCurrentWindow()->setIdleHandlerPeriod(d.asInt());
		break;

	case kTheIdleLoadMode:
		_idleLoadMode = d.asInt();
		break;

	case kTheIdleLoadPeriod:
		_idleLoadPeriod = d.asInt();
		break;

	case kTheIdleLoadTag:
		_idleLoadTag = d.asInt();
		break;

	case kTheIdleReadChunkSize:
		_idleReadChunkSize = d.asInt();
		break;

	case kTheImageDirect:
		break;

	case kTheKeyboardFocusSprite:
		TextXtra::setKeyboardFocus(d.asInt(), true);
		break;

	case kTheItemDelimiter:
		if (d.asString().size() == 0)
			g_lingo->_itemDelimiter = 0;
		else
			g_lingo->_itemDelimiter = d.asString().decode(Common::kUtf8)[0];
		break;
	case kTheKeyDownScript:
		movie->setPrimaryEventHandler(kEventKeyDown, d.asString());
		break;
	case kTheKeyUpScript:
		movie->setPrimaryEventHandler(kEventKeyUp, d.asString());
		break;
	case kTheMenu:
		setTheEntitySTUB(kTheMenu);
		break;
	case kTheMenuItem:
		Graphics::MacMenuItem *menu, *menuItem;
		menu = nullptr, menuItem = nullptr;

		if (!g_director->_wm->getMenu()) {
			warning("Lingo::setTheEntity(): Menu does not exist!");
			break;
		}

		if (id.u.menu->menuIdNum == -1) {
			menu = g_director->_wm->getMenu()->getMenuItem(encodeMenuName(*id.u.menu->menuIdStr));
		} else {
			menu = g_director->_wm->getMenu()->getMenuItem(id.u.menu->menuIdNum - 1);
		}

		if (id.u.menu->menuItemIdNum == -1) {
			menuItem = g_director->_wm->getMenu()->getSubMenuItem(menu, encodeMenuName(*id.u.menu->menuItemIdStr));
		} else {
			menuItem = g_director->_wm->getMenu()->getSubMenuItem(menu, id.u.menu->menuItemIdNum - 1);
		}

		if (!menuItem) {
			warning("Wrong menuItem!");
			break;
		}
		switch (field) {
		case kTheCheckMark:
			g_director->_wm->setMenuItemCheckMark(menuItem, d.asInt());
			break;
		case kTheEnabled:
			g_director->_wm->setMenuItemEnabled(menuItem, d.asInt());
			break;
		case kTheName:
			g_director->_wm->setMenuItemName(menuItem, encodeMenuName(d.asString()));
			break;
		case kTheScript:
		{
			LingoArchive *mainArchive = movie->getMainLingoArch();
			int commandId = 100;
			while (mainArchive->getScriptContext(kEventScript, commandId))
				commandId++;
			mainArchive->replaceCode(d.asString(), kEventScript, commandId);

			g_director->_wm->setMenuItemAction(menuItem, commandId);
		}
		break;
		default:
			warning("Lingo::setTheEntity(): Unprocessed setting field \"%s\" of entity %s", field2str(field), entity2str(entity));
			break;
		}
		break;
	case kTheMouseDownScript:
		movie->setPrimaryEventHandler(kEventMouseDown, d.asString());
		break;
	case kTheMouseUpScript:
		movie->setPrimaryEventHandler(kEventMouseUp, d.asString());
		break;
	case kTheNetThrottleTicks:
		// No op, we always smooth on network operations
		break;
	case kThePerFrameHook:
		_perFrameHook = d;
		break;
	case kThePlatform:
		setTheEntityReadOnly(kThePlatform);
		break;

	case kThePreferred3dRenderer:
		RendererServicesObject::get()->setPreferredRenderer(d);
		break;

	case kThePreloadEventAbort:
		movie->_preLoadEventAbort = bool(d.asInt());
		break;
	case kThePreLoadRAM:
		// We always have the unlimited RAM, ignore
		break;
	case kTheRandomSeed:
		g_director->_rnd.setSeed(d.asInt());
		break;
	case kTheRomanLingo:
		g_lingo->_romanLingo = bool(d.asInt());

		// Catching when we set to Japanese
		if (!g_lingo->_romanLingo) {
			warning("BUILDBOT: the romanLingo is set to %d", g_lingo->_romanLingo);
			setTheEntitySTUB(kTheRomanLingo);
		}
		break;
	case kTheScummvmVersion:
		// Allow director version change: used for testing version differences via the lingo tests.
		_vm->setVersion(d.asInt());
		break;
	case kTheSearchCurrentFolder:
		// shortcut: only stored, the current folder is always searched
		_searchCurrentFolder = d.asInt() != 0;
		break;
	case kTheSearchPath:
	case kTheSearchPaths:
		g_lingo->_searchPath = d;
		break;
	case kTheSelEnd:
		movie->_selEnd = d.asInt();
		if (movie->_currentEditableTextChannel != 0) {
			Channel *channel = score->getChannelById(movie->_currentEditableTextChannel);

			if (channel->_widget) {
				Graphics::MacText *text = (Graphics::MacText *)channel->_widget;
				const int start = text->getSelectionIndex(true);
				if (movie->_selEnd >= 0)
					movie->_selEnd = MAX(movie->_selEnd, start);

				text->setSelection(start, true);
				text->setSelection(movie->_selEnd, false);
				text->setSelRange(movie->_selStart, movie->_selEnd);
			}
		}
		break;
	case kTheSelStart:
		movie->_selStart = d.asInt();
		if (movie->_currentEditableTextChannel != 0) {
			Channel *channel = score->getChannelById(movie->_currentEditableTextChannel);

			if (channel->_widget) {
				Graphics::MacText *text = (Graphics::MacText *)channel->_widget;
				int end = text->getSelectionIndex(false);

				// Behind the end it takes the end along, before Director 7 it stops there on the Macintosh
				if (movie->_selStart > end) {
					if (g_director->getVersion() >= 700 || g_director->getPlatform() == Common::kPlatformWindows)
						end = movie->_selEnd = movie->_selStart;
					else
						movie->_selStart = end;
				}

				text->setSelection(movie->_selStart, true);
				text->setSelection(end, false);
				text->setSelRange(movie->_selStart, movie->_selEnd);
			}
		}
		break;
	case kTheSoundEnabled:
		_vm->getCurrentWindow()->getSoundManager()->setSoundEnabled((bool)d.asInt());
		break;

	case kTheUpdateLock:
		if (d.asInt() != 0)
			movie->_updateLock = true;
		else
			LB::b_updateStage(0);
		break;

	case kTheSoundEntity:
		{
			switch (field) {
			case kTheVolume:
				{
					_vm->getCurrentWindow()->getSoundManager()->setChannelVolume(id.asInt(), MAX(0, MIN(d.asInt(), 255)));
				}
				break;
			default:
				warning("Lingo::setTheEntity(): Unprocessed getting field \"%s\" of entity %s", field2str(field), entity2str(entity));
				break;
			}
		}
		break;
	case kTheSoundDevice:
		// Only the name changes, ScummVM has one output. Unknown names are ignored.
		if (d.type != STRING) {
			lingoError("String expected");
			break;
		}

		for (auto &it : getSoundDevices())
			if (it.equalsIgnoreCase(*d.u.s))
				_soundDevice = it;
		break;

	case kTheMovieImageCompression:
	case kTheMovieImageQuality: {
		const bool isQuality = entity == kTheMovieImageQuality;
		const int value = d.type == INT || d.type == FLOAT ? d.asInt() : -1;
		if (isQuality ? value < 0 || value > 100
				: d.type != SYMBOL || (!d.u.s->equalsIgnoreCase("standard") && !d.u.s->equalsIgnoreCase("jpeg"))) {
			lingoError("Wrong type");
			break;
		}

		if (isQuality)
			movie->_imageQuality = value;
		else
			movie->_imageCompression = d.u.s->equalsIgnoreCase("jpeg") ? kImageCompressionJpeg : kImageCompressionStandard;

		Cast *cast = movie->getCast();
		if (cast->_version >= kFileVer800) {
			cast->_field17 = movie->_imageCompression;
			cast->_field26 = movie->_imageQuality;
			cast->_hasChangedSettings = true;
		}
		break;
	}

	case kTheDisplayTemplate:
	case kTheMarkerList:
	case kTheMovieAboutInfo:
	case kTheMovieCopyrightInfo:
	case kTheSoundDeviceList:
		lingoError("Cannot set this property");
		break;

	case kThePaletteMapping:
		if (movie->_remapPalettesWhenNeeded != (d.asInt() != 0)) {
			movie->_remapPalettesWhenNeeded = !movie->_remapPalettesWhenNeeded;

			for (auto &cast : *movie->getCasts())
				if (cast._value->_loadedCast)
					for (auto &member : *cast._value->_loadedCast)
						if (member._value->_type == kCastBitmap)
							member._value->setModified(true);
		}
		break;

	case kTheSafePlayer:
		// Nothing is forbidden here. It cannot be switched off again
		_safePlayer |= d.asInt() != 0;
		break;

	case kTheScoreSelection:
		break;

	case kTheSoundKeepDevice:
		// We do not need to unload the sound driver
		_soundKeepDevice = d.asInt() != 0;
		break;

	case kTheSoundMixMedia:
		// Flash and other media are always mixed with the sounds
		_soundMixMedia = d.asInt() != 0;
		break;
	case kTheSoundLevel:
		// setting all of the channel for now
		_vm->getCurrentWindow()->getSoundManager()->setChannelVolume(-1, MAX(0, MIN(d.asInt() * 32, 255)));
		break;
	case kTheSprite:
		setTheSprite(id, field, d);
		break;
	case kTheStage:
		setTheEntitySTUB(kTheStage);
		break;
	case kTheStageColor:
		g_director->getCurrentWindow()->setStageColor(g_director->transformColor(d.asInt()));

		// Redraw the stage
		score->updateSprites(kRenderForceUpdate);
		g_director->getCurrentWindow()->render();
		break;
	case kTheSwitchColorDepth:
		// The color depth of the screen does not change here
		_switchColorDepth = d.asInt() != 0;
		break;
	case kTheTimeoutKeyDown:
		movie->_timeOutKeyDown = d.asInt();
		break;
	case kTheTimeoutLapsed:
		// The D3.1 interactivity interactivity manual p312 says timeoutLapsed can't be set,
		// but it is lying. D2 and D3 Mac will let you set it, and games like ybr1 use it.
		// See D4 dictionary p296.
		if ((d.type == INT || d.type == FLOAT)) {
			movie->_lastTimeOut = (int)g_director->getMacTicks() - d.asInt();
		}
		if (d.type != INT) {
			warning("Lingo::setTheEntity() : Wrong DatumType %d for setting of Lingo Property timeOutLapsed", d.type);
		}
		break;
	case kTheTimeoutLength:
		movie->_timeOutLength = d.asInt();
		break;
	case kTheTimeoutMouse:
		movie->_timeOutMouse = d.asInt();
		break;
	case kTheTimeoutPlay:
		movie->_timeOutPlay = d.asInt();
		break;

	case kTheTimeoutList:
		// Timers which are not in the new list stop
		if (d.type != ARRAY) {
			d = Datum();
			d.type = ARRAY;
			d.u.farr = new FArray;
		}

		g_director->getCurrentWindow()->_timeoutList = d;
		break;

	case kTheTimeoutScript:
		movie->setPrimaryEventHandler(kEventTimeout, d.asString());
		break;
	case kTheTimer:
		// so value of the timer would be d.asInt()
		movie->_lastTimerReset = _vm->getMacTicks() - d.asInt();
		break;
	case kTheTrace:
		g_lingo->_trace = (bool) d.asInt();
		break;
	case kTheTraceLoad:
		g_lingo->_traceLoad = d.asInt();
		break;
	case kTheTraceLogFile:
	{
		if (d.asString().size()) {
			Common::Path logPath = ConfMan.getPath("path").appendComponent(d.asString());
			Common::FSNode out(logPath);
			if (!out.exists())
				out.createWriteStream(false);

			if (out.isWritable()) {
				g_director->_traceLogFile = logPath;
				g_director->_traceLogFileName = d.asString();
			} else {
				warning("traceLogFile '%s' is not writeable", logPath.toString(Common::Path::kNativeSeparator).c_str());
			}
		} else {
			g_director->_traceLogFile.clear();
			g_director->_traceLogFileName.clear();
		}
	}
		break;

	case kTheUseFastQuads:
		movie->_useFastQuads = d.asInt() != 0;
		break;

	case kTheScriptExecutionStyle:
		if (d.type == INT || d.type == FLOAT)
			movie->_executionStyle10 = d.asInt() >= 10;
		else
			g_lingo->lingoError("Integer expected");
		break;

	case kTheUpdateMovieEnabled:
		movie->_updateMovieEnabled = bool(d.asInt());
		break;
	case kTheWindow:
		g_lingo->push(id);
		LB::b_window(1);
		{
			Datum window = g_lingo->pop();
			if (window.type == OBJECT && !window.u.obj->hasField(field))
				g_lingo->lingoError("Property not found: %s", field2str(field));
			else if (window.type == OBJECT)
				window.u.obj->setField(field, d);
			else
				g_lingo->lingoError("Window not found: %s", id.asString(true).c_str());
		}
		break;
	case kTheWindowList:
		if (d.type == ARRAY) {
			g_lingo->_windowList = d;
		} else {
			warning("Lingo::setTheEntity(): kTheWindowList must be a list");
		}
		break;
	default:
		warning("Lingo::setTheEntity(): Unprocessed setting field \"%s\" of entity %s", field2str(field), entity2str(entity));
	}
	g_debugger->entityWriteHook(entity, field);
}

int Lingo::getMenuNum() {
	if (!g_director->_wm->getMenu()) {
		warning("Lingo::getMenuNum(): Menu does not exist!");
		return 0;
	}

	return g_director->_wm->getMenu()->numberOfMenus();
}

int Lingo::getCastLibsNum() {
	return _vm->getCurrentMovie()->getCasts()->size();
}

int Lingo::getMembersNum(uint16 castLibID) {
	Movie *movie = _vm->getCurrentMovie();
	Cast *cast = castLibID ? movie->getCast(CastMemberID(0, castLibID)) : movie->getCast();
	if (cast) {
		return MAX(cast->getCastMaxID(), (movie->_sharedCast ? movie->_sharedCast->getCastMaxID() : 0));
	}
	return 0;
}

// The files of the xtras and their versions, for which the one of Director stands
Datum Lingo::getXtraList() {
	const int version = g_director->getVersion();
	const Common::String versionString = Common::String::format("%d.%d", version / 100, version / 10 % 10);
	Datum list;
	list.type = ARRAY;
	list.u.farr = new FArray;

	for (auto &it : _openXtras) {
		Datum entry;
		entry.type = PARRAY;
		entry.u.parr = new PArray;
		entry.u.parr->arr.push_back(PCell(Common::String("name"), g_director->getPlatform() == Common::kPlatformWindows ? it + ".x32" : it));
		entry.u.parr->arr[0].p.type = SYMBOL;
		entry.u.parr->arr.push_back(PCell(Common::String("version"), versionString));
		entry.u.parr->arr[1].p.type = SYMBOL;
		list.u.farr->arr.push_back(entry);
	}

	return list;
}

int Lingo::getXtrasNum() {
	if (_openXtraObjects.size() < _openXtras.size()) {
		warning("Lingo::getXtrasNum(): Mismatch between openXtras (%d) and openXtraObjects (%d)!", _openXtras.size(), _openXtraObjects.size());
	}

	return _openXtras.size();
}

int Lingo::getMenuItemsNum(Datum &d) {
	if (d.type != MENUREF) {
		warning("Datum of wrong type: Expected MENUREF, got '%d'", d.type);
		return 0;
	}

	Graphics::MacMenuItem *menu = nullptr;

	if (!g_director->_wm->getMenu()) {
		warning("Lingo::getMenuItemsNum(): Menu does not exist!");
		return 0;
	}

	if (d.u.menu->menuIdNum == -1) {
		menu = g_director->_wm->getMenu()->getMenuItem(encodeMenuName(*d.u.menu->menuIdStr));
	} else {
		menu = g_director->_wm->getMenu()->getMenuItem(d.u.menu->menuIdNum - 1);
	}
	return g_director->_wm->getMenu()->numberOfMenuItems(menu);
}

// Its sprites have some properties of their own
static bool isQuickTimeXtra(const Sprite *sprite) {
	return sprite->_cast && sprite->_cast->_type == kCastDigitalVideo && ((DigitalVideoCastMember *)sprite->_cast)->_isXtra;
}

Datum Lingo::getTheSprite(Datum &id1, int field) {
	Datum d;
	int id = 0;
	Score *score = _vm->getCurrentMovie()->getScore();

	if (!score) {
		warning("Lingo::getTheSprite(): The sprite %d field \"%s\" setting over non-active score", id, field2str(field));
		return d;
	}

	if ((id1.type == SPRITEREF) || (id1.type == INT)) {
		id = id1.u.i;
	} else if (id1.type == STRING && g_director->getVersion() >= 1000) {
		id = MAX(score->getSpriteByName(id1.asString()), 1);
	} else {
		warning("Lingo::getTheSprite(): Unknown the sprite id type: %s", id1.type2str());
		return d;
	}

	Channel *channel = score->getChannelById(id);
	if (!channel)
		return d;

	Sprite *sprite = channel->_sprite;
	if (!sprite)
		return d;


	switch (field) {
	case kTheBackColor:
		d = sprite->getColorIndex(true);
		break;

	case kTheBgColor: // D7
		// 3D members have their own one
		if (sprite->_cast && sprite->_cast->hasSpriteProp("bgColor"))
			d = sprite->_cast->getSpriteProp(id, "bgColor");
		else
			d = sprite->getColor(true);
		break;

	case kTheColor: // D7
		d = sprite->getColor(false);
		break;

	case kTheBlend:
		// Since D7 it is rounded, so each value is told as it was set
		if (g_director->getVersion() >= 700)
			d = 100 - (sprite->_blendAmount * 100 + 127) / 255;
		else
			d = (255 - sprite->_blendAmount + 2) * 100 / 255;	// Most values are told as the next of 56 levels
		break;

	case kTheBlendLevel: // D7
		d = 255 - sprite->_blendAmount;
		break;

	case kTheBottom:
		d = channel->getDrawnBbox().bottom;
		break;
	case kTheMember:
		d = sprite->_castId.member < 0 ? CastMemberID(sprite->_castId.member, -1) : sprite->getMemberOrPattern();
		break;
	case kTheCastNum:
	case kThePattern:	// The same field
		if (g_director->getVersion() >= 500) {
			// For the castNum, D5 will multiplex the castLib ID into the result.
			// the memberNum will just give you the member ID.
			d = sprite->getMemberOrPattern().toMultiplex();
		} else {
			d = sprite->getMemberOrPattern().member;
		}
		break;
	case kTheCastLibNum:
		d = sprite->getMemberOrPattern().castLib;
		break;
	case kTheMemberNum:
		d = sprite->getMemberOrPattern().member;
		break;
	case kTheConstraint:
		d = (int)channel->_constraint;
		break;
	case kTheCursor:
		d = channel->_cursor._cursorResId;
		break;
	case kTheEditableText:
		d = sprite->_editable;
		break;

	case kTheFilterList: // D11
		d = channel->getFilterList();
		break;

	case kTheFlipH: // D7
		d = (sprite->_thickness & kTFlipH) ? 1 : 0;
		break;
	case kTheFlipV: // D7
		d = (sprite->_thickness & kTFlipV) ? 1 : 0;
		break;

	case kTheQuad: // D7
		{
			// The one set by a script counts at once, otherwise it is the last drawn one
			double quad[8];
			if (sprite->_hasQuad || channel->_drawnEmpty)
				sprite->getQuad(quad);
			else
				memcpy(quad, channel->_drawnQuad, sizeof(quad));

			d.type = ARRAY;
			d.u.farr = new FArray;

			for (int i = 0; i < 8; i += 2) {
				Datum point;
				point.type = POINT;
				point.u.farr = new FArray;
				point.u.farr->arr.push_back(quad[i]);
				point.u.farr->arr.push_back(quad[i + 1]);
				d.u.farr->arr.push_back(point);
			}
		}
		break;

	case kTheStartFrame: // D7
	case kTheEndFrame: // D7
		{
			// Sprite 0 is the script channel
			const Sprite *original = id ? score->getOriginalSpriteById(id) : nullptr;
			const SpriteInfo &span = original ? original->_spriteInfo : score->_currentFrame->_mainChannels.scriptSpriteInfo;
			d = MAX<int>(field == kTheStartFrame ? span.startFrame : span.endFrame, 0);	// 0 without a span
		}
		break;

	case kTheRotation: // D7
		d = isQuickTimeXtra(sprite) ? sprite->_cast->getSpriteProp(id, "rotation") : Datum(sprite->_angleRot / 100.0);
		break;

	case kTheSkew: // D7
		d = sprite->_angleSkew / 100.0;
		break;

	case kTheForeColor:
		d = sprite->getColorIndex(false);
		break;
	case kTheHeight:
		d = channel->getHeight();

		// Until D7 the size that was set, even without the stretch
		if (g_director->getVersion() < 800 && sprite->_hasSetDims)
			d = sprite->_setDims.height();

		// Later the size in the score counts only with the stretch, else it is the last known one of the member
		if (g_director->getVersion() >= 800 && !sprite->_stretch)
			d = channel->_drawnSize.y;

		// Fields and buttons whose size was not set: the text without its frame
		if (g_director->getVersion() >= 800 && !sprite->_stretch && sprite->_hasTextDims && sprite->_cast)
			d = sprite->_cast->getInitialRect().height();

		// Fields with a fixed height never return the set one
		if (g_director->getVersion() >= 700 && sprite->_hasTextDims && sprite->_cast && sprite->_cast->_type == kCastText && ((TextCastMember *)sprite->_cast)->_textType != kTextTypeAdjustToFit)
			d = channel->getBbox().height();
		break;
	case kTheImmediate:
		d = sprite->_immediate;
		break;
	case kTheInk:
		d = sprite->_ink;
		break;
	case kTheLeft:
		d = channel->_drawnBbox.left;
		break;
	case kTheLineSize:
		// VideoWorks counts from 1, like the score
		d = (sprite->_thickness & kTThickness) - (g_director->getVersion() < 100 ? 0 : 1);
		break;
	case kTheLoc:
		{
			Common::Point position = channel->getPosition();
			d.type = POINT;
			d.u.farr = new FArray;
			d.u.farr->arr.push_back(position.x);
			d.u.farr->arr.push_back(position.y);
		}
		break;
	case kTheLocH:
		d = channel->getPosition().x;
		break;
	case kTheLocV:
		d = channel->getPosition().y;
		break;

	case kTheLocZ:
		d = channel->_priority;
		break;

	case kTheMostRecentCuePoint:
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo)
			d = ((DigitalVideoCastMember *)sprite->_cast)->getMostRecentCuePoint();
		else if (sprite->_cast && sprite->_cast->hasSpriteProp("mostRecentCuePoint"))
			d = sprite->_cast->getSpriteProp(id, "mostRecentCuePoint");
		else
			d = 0;
		break;
	case kTheMoveableSprite:
		d = sprite->_moveable;
		break;
	case kTheMovieRate:
		// make sure the movieRate is up to date
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo)
			((DigitalVideoCastMember *)sprite->_cast)->isModified();
		// real director will try and snap this to an integer if possible
		if (!isQuickTimeXtra(sprite) && ABS(channel->_movieRate - round(channel->_movieRate)) < 0.000001) {
			d = Datum((int)round(channel->_movieRate));
		} else {
			d = Datum(channel->_movieRate);
		}
		if (debugChannelSet(-1, kDebugEndVideo))
			d = Datum(0);
		break;
	case kTheMovieTime:
		d = channel->_movieTime;
		break;
	case kThePuppet:
		d = sprite->_puppet;
		break;
	case kTheRect:
		// let compiler to optimize this
		{
			const Common::Rect bbox = channel->getDrawnBbox();

			d.type = RECT;
			d.u.farr = new FArray;
			d.u.farr->arr.push_back(bbox.left);
			d.u.farr->arr.push_back(bbox.top);
			d.u.farr->arr.push_back(bbox.right);
			d.u.farr->arr.push_back(bbox.bottom);
		}
		break;
	case kTheRight:
		d = channel->getDrawnBbox().right;
		break;
	case kTheScoreColor:
		//Check the last 3 bits of the _colorcode byte as value lies in 0 to 5
		d = (int)(sprite->_colorcode & 0x7);
		break;
	case kTheScriptInstanceList:
		if (channel->_scriptInstanceList.isVoid() && !sprite->_behaviors.empty())
			score->createScriptInstances(score->getCurrentFrameNum());

		if (channel->_scriptInstanceList.isVoid()) {
			Datum list;
			list.type = ARRAY;
			list.u.farr = new FArray;
			channel->setScriptInstances(list);
		}

		d = channel->_scriptInstanceList;
		break;

	case kTheScriptList:
		// The behaviors of the score with their settings
		d.type = ARRAY;
		d.u.farr = new FArray;

		for (auto &it : sprite->_behaviors) {
			Datum behavior;
			behavior.type = ARRAY;
			behavior.u.farr = new FArray;
			behavior.u.farr->arr.push_back(it.memberID);
			behavior.u.farr->arr.push_back(it.initializerIndex ? Datum(it.initializerParams) : Datum(0));
			d.u.farr->arr.push_back(behavior);
		}
		break;

	case kTheScriptNum:
		if (g_director->getVersion() >= 600) {
			if (sprite->_behaviors.size() > 0)
				d = sprite->_behaviors[0].memberID.toMultiplex();	// Return the first script in the list
			else
				d = 0;
		} else {
			d = sprite->_scriptId.member;
		}
		break;
	case kTheSpriteNum:
		d = id;
		break;
	case kTheStartTime:
		d = channel->_startTime;
		break;
	case kTheStopTime:
		d = channel->_stopTime;
		break;
	case kTheStretch:
		d = (sprite->_stretch ? 1 : 0);
		break;
	case kTheTop:
		d = channel->_drawnBbox.top;
		break;
	case kTheTrails:
		d = (sprite->_trails ? 1 : 0);
		break;
	case kTheType:
		d = sprite->_spriteType;

		// The more special types only exist in the score
		if (g_director->getVersion() >= 500 && sprite->_isTypeOfCast)
			d = sprite->_lingoType;
		break;
	case kTheTweened:	// D6
		d = (sprite->_thickness & kTTweened) ? 1 : 0;
		break;
	case kTheVisibility:
	case kTheVisible:
		d = (channel->_visible ? 1 : 0);
		break;
	case kTheVolume:
		if (isQuickTimeXtra(sprite))
			d = sprite->_cast->getSpriteProp(id, "volumeLevel");
		else if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo)
			d = ((DigitalVideoCastMember *)sprite->_cast)->getVolume();
		else
			d = sprite->_volume;
		break;
	case kTheWidth:
		d = channel->getWidth();

		// Until D7 the size that was set, even without the stretch
		if (g_director->getVersion() < 800 && sprite->_hasSetDims)
			d = sprite->_setDims.width();

		// Later the size in the score counts only with the stretch, else it is the last known one of the member
		if (g_director->getVersion() >= 800 && !sprite->_stretch)
			d = channel->_drawnSize.x;

		// Fields and buttons whose size was not set: the text without its frame
		if (g_director->getVersion() >= 800 && !sprite->_stretch && sprite->_hasTextDims && sprite->_cast)
			d = sprite->_cast->getInitialRect().width();
		break;
	default:
		if (sprite->_cast && sprite->_cast->hasSpriteProp(field2str(field))) {
			d = sprite->_cast->getSpriteProp(id, field2str(field));
			break;
		}

		warning("Lingo::getTheSprite(): Unprocessed getting field \"%s\" of sprite", field2str(field));
		d.type = VOID;
	}

	return d;
}

// Before D7 the line of a new shape sprite is that of the cast member
static void setRecordedLineSize(const Score *score, Sprite *sprite) {
	if (score->isRecording() && g_director->getVersion() < 700 && sprite->_cast && sprite->_cast->_type == kCastShape)
		sprite->_thickness = (sprite->_thickness & ~kTThickness) | (((ShapeCastMember *)sprite->_cast)->_lineThickness & kTThickness);
}

// The type of the score only stays when there is no such member
static void setSpriteTypeOfMember(Sprite *sprite) {
	if (g_director->getVersion() >= 500 && sprite->_cast)
		sprite->_lingoType = kCastMemberSprite;
}

void Lingo::setTheSprite(Datum &id1, int field, Datum &d) {
	Movie *movie = _vm->getCurrentMovie();
	Score *score = movie->getScore();
	int id = 0;

	if (!score) {
		warning("Lingo::setTheSprite(): The sprite %d field \"%s\" setting over non-active score", id, field2str(field));
		return;
	}

	if ((id1.type == SPRITEREF) || (id1.type == INT)) {
		id = id1.u.i;
	} else if (id1.type == STRING && g_director->getVersion() >= 1000) {
		id = MAX(score->getSpriteByName(id1.asString()), 1);
	} else {
		warning("Lingo::setTheSprite(): Unknown the sprite id type: %s", id1.type2str());
		return;
	}

	Channel *channel = score->getChannelById(id);
	if (!channel)
		return;

	Sprite *sprite = channel->_sprite;
	if (!sprite)
		return;

	if (!sprite->_enabled)
		sprite->_enabled = true;

	switch (field) {
	case kTheScriptList:
	case kTheSpriteNum:
	case kTheStartFrame: // D7
	case kTheEndFrame: // D7
		lingoError("Cannot set this property");
		break;

	case kTheBackColor:
		{
			const uint32 oldColor = sprite->_backColor;
			if (g_director->getVersion() >= 700)
				sprite->setColor(true, ColorObject(d.asInt()));
			else
				sprite->_backColor = g_director->transformColor(d.asInt());

			if (oldColor != sprite->_backColor) {
				channel->setDirty();

				// Based on Director in a Nutshell, page 15
				sprite->setAutoPuppet(kAPBackColor, true);
			}
		}
		break;

	case kTheBgColor: // D7
	case kTheColor: // D7
		{
			const bool isBack = field == kTheBgColor;

			// 3D members have their own one
			if (isBack && sprite->_cast && sprite->_cast->hasSpriteProp("bgColor")) {
				sprite->_cast->setSpriteProp(id, "bgColor", d);
				break;
			}

			if (const ColorObject *color = LingoValues::toColor(d)) {
				sprite->setColor(isBack, *color);
				channel->setDirty();
				sprite->setAutoPuppet(isBack ? kAPBackColor : kAPForeColor, true);
			} else {
				g_lingo->lingoError("Color expected");
			}
		}
		break;

	case kTheBlend:
	case kTheBlendLevel: // D7
		{
			// The blend goes from 0 to 100, its level from 0 to 255, _blendAmount the other way round.
			// Other values wrap around: 150 is almost the same as 50. It is rounded since D7
			if (field == kTheBlendLevel && d.type != INT && d.type != FLOAT) {
				lingoError("Integer expected");
				break;
			}

			int blend = 255 - d.asInt();
			if (field == kTheBlend)
				blend = ((100 - d.asInt()) * 255 + (g_director->getVersion() >= 700 ? 50 : 0)) / 100;
			blend &= 0xff;
			if (blend != sprite->_blendAmount) {
				sprite->_blendAmount = blend;
				channel->setDirty();
			}

			// 100% switches the blend off
			if (blend == 0)
				sprite->_thickness &= ~kTHasBlend;
			else
				sprite->_thickness |= kTHasBlend;

			// Based on Director in a Nutshell, page 15
			sprite->setAutoPuppet(kAPBlend, true);
			sprite->setAutoPuppet(kAPThickness, true);
		}
		break;
	case kTheMember:
		{
			CastMemberID targetMember = d.asMemberID();

			if (targetMember != sprite->getMemberOrPattern() || channel->isCleared() || sprite->_spriteType == kInactiveSprite) {
				channel->setCast(targetMember);
				// Ensure the new sprite, whether larger or smaller, appears correctly on the screen
				setRecordedLineSize(score, sprite);
			}

			setSpriteTypeOfMember(sprite);
		}
		break;

	case kThePattern:
		// Since D7 a shape stays one
		if (g_director->getVersion() >= 700 && sprite->isQDShape()) {
			sprite->_pattern = MAX(d.asMemberID().member, 0);
			sprite->setAutoPuppet(kAPPattern, true);
			channel->setDirty();
			break;
		}

		// Else it is the same field
		// fall through
	case kTheCastNum:
	case kTheCastLibNum:
	case kTheMemberNum:
		{
			CastMemberID castId = d.asMemberID();
			if (field == kTheMemberNum) {
				// If the number is multiplexed with a castLib 2 or higher, the castLib will be used.
				// Otherwise the existing castLib will be preserved, if the sprite has a member.
				// Negative numbers of missing members keep it as well.
				const int oldLib = sprite->_castId.castLib;
				if (castId.member < 0)
					castId.castLib = oldLib > 0 ? oldLib : 1;
				else if (castId.castLib == 1 && sprite->_castId.member && oldLib > 0)
					castId.castLib = oldLib;
			} else if (field == kTheCastLibNum) {
				castId = CastMemberID(sprite->getMemberOrPattern().member, d.asInt());
				// An unknown one empties the sprite
				if (g_director->getVersion() >= 700 && castId.castLib > 0 && !movie->getCasts()->contains(castId.castLib))
					castId = CastMemberID(0, 0);
			}
			CastMember *castMember = movie->getCastMember(castId);

			if (castMember && castMember->_type == kCastDigitalVideo) {
				if (((DigitalVideoCastMember *)castMember)->loadVideoFromCast()) {
					((DigitalVideoCastMember *)castMember)->setChannel(channel);
					((DigitalVideoCastMember *)castMember)->startVideo();
					// b_updateStage needs to have _videoPlayback set to render video
					// in the regular case Score::updateSprites sets it.
					// However Score::updateSprites is not in the current code path.
					movie->_videoPlayback = true;
				}
			}

			// Since Digital Video dimensions get clarified after loading,
			// we enforce them here
			if (castId != sprite->getMemberOrPattern() || channel->isCleared() || sprite->_spriteType == kInactiveSprite || (castMember && castMember->_type == kCastDigitalVideo)) {
				channel->setCast(castId);
				setRecordedLineSize(score, sprite);
			}

			setSpriteTypeOfMember(sprite);
		}
		break;
	case kTheConstraint:
		{
			int channelId = -1;
			if (d.type == CASTREF) {
				// Reference: CastMember ID
				// Find the first channel that uses this cast.
				CastMemberID memberID = *d.u.cast;
				for (uint i = 0; i < score->_channels.size(); i++) {
					if (score->_channels[i]->_sprite->_castId == memberID) {
						channelId = i;
						break;
					}
				}
			} else {
				channelId = d.asInt();
			}
			if (channelId != -1 && channelId != (int)channel->_constraint) {
				channel->_constraint = channelId;
				channel->setDirty();
			}
		}
		break;
	case kTheCursor:
		if (d.type == INT) {
			channel->_cursor.readFromResource(d);
		} else {
			channel->_cursor.readFromCast(d);
		}
		score->_cursorDirty = true;
		break;
	case kTheEditableText:
		sprite->_editable = d.asInt();
		sprite->setAutoPuppet(kAPEditable, true);
		break;

	case kTheFilterList:
		lingoError("Cannot set this property");
		break;

	case kTheFlipH: // D7
		sprite->_thickness = (sprite->_thickness & ~kTFlipH) | ((d.asInt() ? kTFlipH : 0));
		channel->replaceWidget();
		channel->setNeedsDraw();

		sprite->setAutoPuppet(kAPThickness, true);
		break;
	case kTheFlipV: // D7
		sprite->_thickness = (sprite->_thickness & ~kTFlipV) | ((d.asInt() ? kTFlipV : 0));
		channel->replaceWidget();
		channel->setNeedsDraw();

		sprite->setAutoPuppet(kAPThickness, true);
		break;

	case kTheQuad: // D7
		{
			double quad[8];
			if (!sprite->_cast || (sprite->_cast->_type != kCastBitmap && !sprite->_cast->canBeTurned()) || !d.asQuad(quad))
				break;

			sprite->setQuad(quad);
			channel->replaceWidget();
			channel->setNeedsDraw();

			sprite->setAutoPuppet(kAPLoc, true);
			sprite->setAutoPuppet(kAPWidth, true);
			sprite->setAutoPuppet(kAPHeight, true);
			sprite->setAutoPuppet(kAPRotation, true);
			sprite->setAutoPuppet(kAPSkew, true);
		}
		break;

	case kTheRotation: // D7
		if (isQuickTimeXtra(sprite)) {
			sprite->_cast->setSpriteProp(id, "rotation", d);
			break;
		}

		sprite->_angleRot = (int)(d.asFloat() * 100);
		channel->replaceWidget();
		channel->setNeedsDraw();
		sprite->setAutoPuppet(kAPRotation, true);
		break;

	case kTheSkew: // D7
		sprite->_angleSkew = (int)(d.asFloat() * 100);
		channel->replaceWidget();
		channel->setNeedsDraw();
		sprite->setAutoPuppet(kAPSkew, true);
		break;
	case kTheForeColor:
		{
			const uint32 oldColor = sprite->_foreColor;

			if (g_director->getVersion() >= 700)
				sprite->setColor(false, ColorObject(d.asInt()));
			else
				sprite->_foreColor = g_director->transformColor(d.asInt());
			if (oldColor != sprite->_foreColor) {
				channel->setDirty();
			}

			// Based on Director in a Nutshell, page 15
			sprite->setAutoPuppet(kAPForeColor, true);
		}
		break;
	case kTheHeight:
		// Even the same height switches the stretching on
		if (!sprite->_stretch || d.asInt() != channel->getHeight()) {
			channel->setHeight(d.asInt());
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPHeight, true);

		break;
	case kTheImmediate:
		sprite->_immediate = (bool)d.asInt();
		break;
	case kTheInk:
		if (d.asInt() != sprite->_ink) {
			sprite->_ink = static_cast<InkType>(d.asInt());
			channel->setDirty();
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPInk, true);

		break;
	case kTheLineSize:
		sprite->_thickness = (sprite->_thickness & ~kTThickness) | ((d.asInt() + (g_director->getVersion() < 100 ? 0 : 1)) & kTThickness);
		channel->setDirty();

		sprite->setAutoPuppet(kAPThickness, true);
		break;
	case kTheLoc:
		{
			const Common::Point pos = channel->constrainPosition(d.asPoint());
			if (channel->getPosition() != pos)
				channel->setNeedsDraw();
			channel->setPosition(pos.x, pos.y);
		}
		break;
	case kTheLocH:
		{
			Common::Point pos = channel->constrainPosition(Common::Point(d.asInt(), channel->getPosition().y));
			if (g_director->getVersion() >= 700)	// Before, a constraint limits the other direction too
				pos.y = channel->getPosition().y;
			if (pos != channel->getPosition()) {
				channel->setPosition(pos.x, pos.y);
				channel->setNeedsDraw();
			}
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPLocH, true);

		break;
	case kTheLocV:
		{
			Common::Point pos = channel->constrainPosition(Common::Point(channel->getPosition().x, d.asInt()));
			if (g_director->getVersion() >= 700)
				pos.x = channel->getPosition().x;
			if (pos != channel->getPosition()) {
				channel->setPosition(pos.x, pos.y);
				channel->setNeedsDraw();
			}
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPLocV, true);

		break;

	case kTheLocZ:
		if (d.type != INT && d.type != FLOAT) {
			g_lingo->lingoError("Integer expected");
			return;
		}

		channel->setLocZ(d.asInt());
		break;
	case kTheMoveableSprite:
		sprite->_moveable = (bool)d.asInt();

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPMoveable, true);
		sprite->updateOwnPosition();

		break;
	case kTheMovieRate:
		channel->_movieRate = d.asFloat();
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo) {
			((DigitalVideoCastMember *)sprite->_cast)->setChannel(channel);
			((DigitalVideoCastMember *)sprite->_cast)->setMovieRate(channel->_movieRate);
		} else
			warning("Setting movieTime for non-digital video");
		break;
	case kTheMovieTime:
		channel->_movieTime = d.asInt();

		if (isQuickTimeXtra(sprite))
			channel->_movieTime = CLIP<int>(channel->_movieTime, 0, ((DigitalVideoCastMember *)sprite->_cast)->getMovieTotalTime());
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo) {
			((DigitalVideoCastMember *)sprite->_cast)->setChannel(channel);
			((DigitalVideoCastMember *)sprite->_cast)->setMovieTime(channel->_movieTime);
		} else
			warning("Setting movieTime for non-digital video");
		break;
	case kThePuppet:
		sprite->_puppet = (bool)d.asInt();
		if (!d.asInt()) {
			// TODO: Properly reset sprite properties after puppet disabled.
			sprite->_moveable = false;
			channel->clearQuad();
			channel->setLocZ(id);
		}
		break;

	case kTheLeft:
	case kTheTop:
	case kTheRight:
	case kTheBottom:
		{
			// The other edges are the ones drawn last, even if they have been set since then
			Common::Rect bbox = channel->getDrawnBbox();
			(field == kTheLeft ? bbox.left : field == kTheTop ? bbox.top : field == kTheRight ? bbox.right : bbox.bottom) = d.asInt();
			channel->setBbox(bbox.left, bbox.top, bbox.right, bbox.bottom);
			channel->setDirty();
			sprite->setAutoPuppet(kAPRect, true);
		}
		break;

	case kTheRect:
		if (d.type == RECT || (d.type == ARRAY && d.u.farr->arr.size() >= 4)) {
			channel->setBbox(
				d.u.farr->arr[0].asInt(), d.u.farr->arr[1].asInt(),
				d.u.farr->arr[2].asInt(), d.u.farr->arr[3].asInt()
			);
			channel->setDirty();
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPRect, true);

		break;
	case kTheScriptInstanceList:
		if (d.type == ARRAY) {
			channel->setScriptInstances(d);
			score->updateBehaviorSpriteNums(d);
		} else {
			g_lingo->lingoError("List expected");
		}
		break;

	case kTheScriptNum:
		if (score->isRecording())
			sprite->_scriptId = d.asInt() ? d.asMemberID() : CastMemberID();
		else
			warning("Setting the scriptNum of a sprite works only during recording");
		break;

	case kTheStartTime:
		channel->_startTime = d.asInt();
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo) {
			((DigitalVideoCastMember *)sprite->_cast)->setChannel(channel);
			((DigitalVideoCastMember *)sprite->_cast)->seekMovie(channel->_startTime);
		} else
			warning("Setting startTime for non-digital video");
		break;
	case kTheStopTime:
		channel->_stopTime = d.asInt();
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo) {
			((DigitalVideoCastMember *)sprite->_cast)->setChannel(channel);
			((DigitalVideoCastMember *)sprite->_cast)->setStopTime(channel->_stopTime);
		} else
			warning("Setting stopTime for non-digital video");
		break;
	case kTheStretch:
		channel->setStretch(d.asInt() != 0);
		sprite->setAutoPuppet(kAPStretch, true);
		break;
	case kTheTrails:
		if (sprite->_trails != (d.asInt() != 0)) {
			sprite->_trails = !sprite->_trails;
			channel->setDirty();
		}

		sprite->setAutoPuppet(kAPTrails, true);
		break;
	case kTheType:
		{
			const bool isOfCast = g_director->getVersion() >= 500 && (sprite->_isTypeOfCast ? sprite->_lingoType : sprite->_spriteType) == kCastMemberSprite;

			// Director 5 and 6 can only empty a sprite with a member
			if (isOfCast ? d.asInt() == kCastMemberSprite || (d.asInt() && g_director->getVersion() < 700) : d.asInt() == sprite->_spriteType)
				break;

			const CastMemberID oldId = sprite->_castId;
			sprite->setType(static_cast<SpriteType>(d.asInt()));
			if (sprite->_castId != oldId)
				sprite->setCast(sprite->_castId, false);

			sprite->_isTypeOfCast = false;
			channel->setDirty();
		}
		break;
	case kTheTweened: // D6
		sprite->_thickness = (sprite->_thickness & ~kTTweened) | ((d.asInt() ? kTTweened : 0));
		channel->setDirty();

		sprite->setAutoPuppet(kAPThickness, true);
		break;
	case kTheVisibility:
	case kTheVisible:
		if ((bool)d.asInt() != channel->_visible) {
			channel->_visible = (bool)d.asInt();
			channel->setNeedsDraw();
		}
		break;
	case kTheVolume:
		if (isQuickTimeXtra(sprite)) {
			sprite->_cast->setSpriteProp(id, "volumeLevel", d);
			break;
		}

		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo)
			((DigitalVideoCastMember *)sprite->_cast)->setVolume(d.asInt());
		else
			sprite->_volume = d.asInt();
		break;
	case kTheWidth:
		// Even the same width switches the stretching on
		if (!sprite->_stretch || d.asInt() != channel->getWidth()) {
			channel->setWidth(d.asInt());
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPWidth, true);

		break;
	default:
		warning("Lingo::setTheSprite(): Unprocessed setting field \"%s\" of sprite", field2str(field));
	}

	// Changed looks show up with the next updateStage, not only in the next frame
	if (channel->_widgetDirty)
		channel->setNeedsDraw();

	if (score->_updatesSprites) {
		if (channel->_isWaiting)
			score->createChannelInstances(id, score->getCurrentFrameNum());
		else
			channel->updateDrawnBbox();
	}
}

Datum Lingo::getTheCast(Datum &id1, int field) {
	Datum d;

	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::getTheCast(): No movie loaded");
		return d;
	}

	CastMemberID id = id1.asMemberID();

	CastMember *member = movie->getCastMember(id);
	if (!member || member->_erase) {
		if (field == kTheLoaded) {
			d = 0;
		} else if (g_director->getVersion() >= 500 && field == kTheType) {
			d = Datum("empty");
			d.type = SYMBOL;
		} else if (field == kTheNumber) {
			d = -1;
		} else if (id.member <= getMembersNum(id.castLib)) {
			// If a cast member with the ID doesn't exist,
			// but the ID isn't greater than the biggest cast member ID,
			// Lingo will not crash, and instead return a VOID.
			return d;
		} else {
			g_lingo->lingoError("Lingo::getTheCast(): CastMember %s not found", id1.asString().c_str());
		}
		return d;
	}

	if (field == kTheMedia) {
		// every time "the media" is invoked, a new copy is made.
		d = Datum(member->copyMedia());
		return d;
	}

	if (!member->hasField(field)) {
		warning("Lingo::getTheCast(): %s has no property '%s'", id.asString().c_str(), field2str(field));
		return d;
	}

	d = member->getField(field);

	return d;
}

static bool setMemberFile(const CastMemberID &id, const Datum &file) {
	Movie *movie = g_director->getCurrentMovie();
	Cast *cast = movie->getCast(id);
	if (!cast)
		return false;

	// 0 is for a member without a link, and an empty name is ignored
	if (g_director->getVersion() >= 500 && (file.type == INT || (file.type == STRING && file.u.s->empty()))) {
		if (file.type == INT)
			cast->unlinkMember(id.member);
		return true;
	}

	if (!cast->setMemberFile(id.member, file.asString()))
		return false;

	movie->getScore()->refreshPointersForCastMemberID(id);

	return true;
}

void Lingo::setTheCast(Datum &id1, int field, Datum &d) {
	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::setTheCast(): No movie loaded");
		return;
	}

	CastMemberID id = id1.asMemberID();
	CastMember *member = movie->getCastMember(id);

	if (!member) {
		if (id.member >= 1 && id.member <= movie->getMaxCastID()) {
			debugC(1, kDebugLingoExec,
				  "Lingo::setTheCast(): %s not found, ignoring (empty slot within cast bounds)",
				  id.asString().c_str());
			return;
		}
		g_lingo->lingoError("Lingo::setTheCast(): %s not found", id.asString().c_str());
		return;
	}

	if (field == kTheMedia) {
		if (d.type != MEDIA) {
			warning("Lingo::setTheCast(): setting the media with a non-MEDIA object, ignoring");
			return;
		}
		CastMember *replacement = (CastMember *)d.u.obj;
		Cast *cast = movie->getCast(id);
		cast->setCastMemberMedia(replacement, id.member);

		Score *score = movie->getScore();
		score->refreshPointersForCastMemberID(id);
		return;
	}

	if (!member->hasField(field)) {
		warning("Lingo::setTheCast(): %s has no property '%s'", id.asString().c_str(), field2str(field));
		return;
	}

	if (field != kTheFileName || !setMemberFile(id, d)) {
		member->setField(field, d);
		member->setEdited();
	}

	if (field == kTheFileName || field == kThePicture)
		movie->getWindow()->drawChangedMembers();
	else
		redrawField(member);
}

Datum Lingo::getTheCastLib(Datum &id1, int field) {
	Datum d;
	if (id1.type != CASTLIBREF) {
		warning("Lingo::getTheCastLib(): Expected CASTLIBREF, not %s", id1.type2str());
		return d;
	}

	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::getTheCast(): No movie loaded");
		return d;
	}
	Cast *cast = movie->getCast(CastMemberID(0, id1.u.i));
	if (!cast) {
		g_lingo->lingoError("Lingo::getTheCastLib(): Cast lib %s not found", id1.asString().c_str());
		return d;
	}

	switch (field) {
	case kTheFileName:
		// The cast archive may not be attached yet, e.g. when Lingo runs
		// before the movie finished loading.
		if (!cast->_fileName.empty())
			d = cast->_fileName;
		else if (cast->getArchive())
			d = _vm->getRootPrefix() + cast->getArchive()->getPathName().toString(g_director->_dirSeparator);
		else
			d = Common::String();
		break;
	case kTheName:
		d = cast->getCastName();
		break;
	case kTheNumber:
		d = cast->_castLibID;
		break;
	case kThePreLoadMode:
		d = cast->_preLoadMode;
		break;
	case kTheSelectionField:
		// The one in the cast window of the authoring program, always empty in a player
		d.type = ARRAY;
		d.u.farr = new FArray();
		break;
	default:
		break;
	}

	return d;
}

void Lingo::setTheCastLib(Datum &id1, int field, Datum &d) {
	if (id1.type != CASTLIBREF) {
		warning("Lingo::setTheCastLib(): Expected CASTLIBREF, not %s", id1.type2str());
		return;
	}
	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::setTheCastLib(): No movie loaded");
		return;
	}
	Cast *cast = movie->getCast(CastMemberID(0, id1.u.i));
	if (!cast) {
		g_lingo->lingoError("Lingo::setTheCastLib(): Cast lib %s not found", id1.asString().c_str());
		return;
	}

	switch (field) {
	case kTheFileName:
		{
			// Ignored for internal casts, and for files which do not exist
			if (!cast->_isExternal)
				break;

			const Common::String name = d.asString();
			Common::Path castPath = findMoviePath(name);

			// Scripts compare it with the path they have set
			if (movie->loadCastLibFrom(id1.u.i, castPath) && isAbsolutePath(name) && hasExtension(name))
				movie->getCast(CastMemberID(0, id1.u.i))->_fileName = name;
		}
		break;
	case kTheName:
		movie->setCastLibName(d.asString(), id1.u.i);
		break;
	case kTheNumber:
		warning("Lingo::setTheCastLib(): number is read-only");
		break;
	case kThePreLoadMode:
		if (d.asInt() >= 0 && d.asInt() <= 2)
			cast->_preLoadMode = d.asInt();
		else
			g_lingo->lingoError("Lingo::setTheCastLib(): preLoadMode %d out of range", d.asInt());
		break;
	case kTheSelectionField:
		break;	// No effect in a player

	default:
		warning("STUB: Lingo::setTheCastLib(): unknown property %d", field);
		break;
	}
}


Datum Lingo::getTheField(Datum &id1, int field) {
	Datum d;

	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::getTheField(): No movie loaded");
		return d;
	}

	CastMemberID id = id1.asMemberID(kCastText);

	CastMember *member = movie->getCastMember(id);
	if (!member) {
		if (field == kTheLoaded) {
			d = 0;
		} else {
			g_lingo->lingoError("Lingo::getTheField(): %s not found", id.asString().c_str());
		}
		return d;
	}

	if (!member->isField()) {
		g_lingo->lingoError("Lingo::getTheField(): %s is not a field", id.asString().c_str());
		return d;
	}

	if (!member->hasField(field)) {
		warning("Lingo::getTheField(): %s has no property '%s'", id.asString().c_str(), field2str(field));
		return d;
	}

	d = member->getField(field);

	return d;
}

void Lingo::setTheField(Datum &id1, int field, Datum &d) {
	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::setTheField(): No movie loaded");
		return;
	}

	CastMemberID id = id1.asMemberID();

	CastMember *member = movie->getCastMember(id);
	if (!member) {
		g_lingo->lingoError("Lingo::setTheField(): %s not found", id.asString().c_str());
		return;
	}

	if (!member->isField()) {
		g_lingo->lingoError("Lingo::setTheField(): %s is not a field", id.asString().c_str());
		return;
	}

	if (!member->hasField(field)) {
		warning("Lingo::setTheField(): %s has no property '%s'", id.asString().c_str(), field2str(field));
		return;
	}

	member->setField(field, d);
	member->setEdited();
	redrawField(member);
}

Datum Lingo::getTheChunk(Datum &chunk, int field) {
	Datum d;

	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::getTheChunk(): No movie loaded");
		return d;
	}

	if (chunk.type != CHUNKREF) {
		warning("BUILDBOT: Lingo::getTheChunk(): bad chunk ref type: %s", chunk.type2str());
		return d;
	}

	int start, end;
	start = chunk.u.cref->start;
	end = chunk.u.cref->end;
	Datum src = chunk.u.cref->source;
	while (src.type == CHUNKREF) {
		start += src.u.cref->start;
		end += src.u.cref->start;
		src = src.u.cref->source;
	}
	if (!src.isCastRef()) {
		warning("BUILDBOT: Lingo::getTheChunk(): bad chunk ref field type: %s", src.type2str());
		return d;
	}

	CastMemberID memberID = *src.u.cast;
	CastMember *member = movie->getCastMember(memberID);
	if (!member) {
		g_lingo->lingoError("Lingo::getTheChunk(): %s not found", memberID.asString().c_str());
		return d;
	}

	if (!member->isField()) {
		g_lingo->lingoError("Lingo::getTheChunk(): %s is not a field", memberID.asString().c_str());
		return d;
	}

	if (!((TextCastMember *)member)->hasChunkField(field)) {
		warning("Lingo::getTheChunk(): %s has no chunk property '%s'", memberID.asString().c_str(), field2str(field));
		return d;
	}

	d = ((TextCastMember *)member)->getChunkField(field, start, end);

	return d;
}

void Lingo::setTheChunk(Datum &chunk, int field, Datum &d) {
	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::setTheChunk(): No movie loaded");
		return;
	}

	if (chunk.type != CHUNKREF) {
		warning("BUILDBOT: Lingo::setTheChunk(): bad chunk ref type: %s", chunk.type2str());
		return;
	}

	int start, end;
	start = chunk.u.cref->start;
	end = chunk.u.cref->end;
	Datum src = chunk.u.cref->source;
	while (src.type == CHUNKREF) {
		start += src.u.cref->start;
		end += src.u.cref->start;
		src = src.u.cref->source;
	}
	if (!src.isCastRef()) {
		warning("BUILDBOT: Lingo::setTheChunk(): bad chunk ref field type: %s", src.type2str());
		return;
	}

	CastMemberID memberID = *src.u.cast;
	CastMember *member = movie->getCastMember(memberID);
	if (!member) {
		g_lingo->lingoError("Lingo::setTheChunk(): %s not found", memberID.asString().c_str());
		return;
	}

	if (!member->isField()) {
		g_lingo->lingoError("Lingo::setTheChunk(): %s is not a field", memberID.asString().c_str());
		return;
	}

	if (!((TextCastMember *)member)->hasChunkField(field)) {
		warning("Lingo::setTheChunk(): %s has no chunk property '%s'", memberID.asString().c_str(), field2str(field));
		return;
	}

	((TextCastMember *)member)->setChunkField(field, start, end, d);
	redrawField(member);
}

static const Datum &getChunkMember(const Datum &chunk) {
	const Datum *source = &chunk;
	while (source->type == CHUNKREF)
		source = &source->u.cref->source;
	return *source;
}

// Parts of a text, as in "member.word[2].fontSize"
Datum Lingo::getChunkProp(Datum &chunk, const Common::String &propName) {
	int start = chunk.u.cref->start, end = chunk.u.cref->end;
	for (Datum src = chunk.u.cref->source; src.type == CHUNKREF; src = src.u.cref->source) {
		start += src.u.cref->start;
		end += src.u.cref->start;
	}

	if (propName.equalsIgnoreCase("text"))
		return Common::String(evalChunkRef(chunk), Common::kUtf8);
	if (propName.equalsIgnoreCase("length"))
		return _vm->getVersion() >= 1000 && !isTextXtraRef(chunk) ? (int)evalChunkRef(chunk).size() : 0;	// really, before only parts of strings had a length

	if (propName.equalsIgnoreCase("range")) {
		// A missing part is an empty one behind the text
		if (chunk.u.cref->start < 0 && isTextXtraRef(chunk))
			start = end;

		Datum range;
		range.type = ARRAY;
		range.u.farr = new FArray;
		range.u.farr->arr.push_back(start + 1);
		range.u.farr->arr.push_back(end);
		return range;
	}

	if (isTextXtraRef(chunk)) {
		if (propName.equalsIgnoreCase("ref"))
			return chunk;

		// Beyond the end it is the last character
		int first = -1, last;
		const TextXtraCastMember *member = getTextXtraRange(chunk, first, last);
		if (!member)
			member = getTextXtraRange(getChunkMember(chunk), last, first);
		return member->getStyleProp(first, MAX(first, last), propName);
	}

	const Common::String key = Common::String::format("%d%s", kTheChunk, propName.c_str());
	if (!_theEntityFields.contains(key))
		lingoError("Property not found");
	else
		return getTheChunk(chunk, _theEntityFields[key]->field);
	return Datum();
}

void Lingo::setChunkProp(Datum &chunk, const Common::String &propName, Datum &val) {
	int start, end;
	if (isTextXtraRef(chunk)) {
		if (TextXtraCastMember *member = getTextXtraRange(chunk, start, end))
			member->setStyleProp(start, end, propName, val);
		return;
	}

	const Common::String key = Common::String::format("%d%s", kTheChunk, propName.c_str());
	if (!_theEntityFields.contains(key))
		lingoError("Property not found");
	else
		setTheChunk(chunk, _theEntityFields[key]->field, val);
}

static bool isMemberChunk(const Datum &obj) {
	return obj.type == CHUNKREF && getChunkMember(obj).isCastRef();
}

static int findListProp(const Datum &list, const Common::String &propName) {
	Datum prop(propName);
	prop.type = SYMBOL;
	return LC::compareArrays(LC::eqDataStrict, list, prop, true).u.i;
}

// Whether the value has the property itself
static bool hasOwnProp(const Datum &obj, const Common::String &propName) {
	Movie *movie = g_director->getCurrentMovie();
	TheEntityFieldHash &entityFields = g_lingo->_theEntityFields;

	switch (obj.type) {
	case OBJECT:
		return obj.u.obj->hasProp(propName);
	case PARRAY:
		return propName.equalsIgnoreCase("count") || findListProp(obj, propName) > 0;
	case POINT:
		return propName.equalsIgnoreCase("locH") || propName.equalsIgnoreCase("locV");
	case RECT:
		return propName.equalsIgnoreCase("left") || propName.equalsIgnoreCase("top") || propName.equalsIgnoreCase("right") ||
			propName.equalsIgnoreCase("bottom") || propName.equalsIgnoreCase("width") || propName.equalsIgnoreCase("height");
	case CASTREF: {
		CastMember *member = movie ? movie->getCastMember(*obj.u.cast) : nullptr;
		return propName.equalsIgnoreCase("media") || entityFields.contains(Common::String::format("%d%s", kTheCast, propName.c_str())) ||
			!member || member->hasProp(propName);
	}
	case CASTLIBREF:
		return entityFields.contains(Common::String::format("%d%s", kTheCastLib, propName.c_str()));
	case SPRITEREF: {
		Sprite *sprite = movie ? movie->getScore()->getSpriteById(obj.u.i) : nullptr;
		return entityFields.contains(Common::String::format("%d%s", kTheSprite, propName.c_str())) ||
			(sprite && sprite->_cast && sprite->_cast->hasSpriteProp(propName));
	}
	default:
		return false;
	}
}

// The properties of its behaviors are also properties of a sprite, the first one which has it counts
static AbstractObject *getBehaviorWithProp(const Datum &sprite, const Common::String &propName) {
	const Channel *channel = g_director->getVersion() >= 600 ? LB::getBehaviorChannel(sprite) : nullptr;
	if (!channel)
		return nullptr;

	for (auto &it : channel->getScriptInstances())
		if (it.type == OBJECT && it.u.obj->hasProp(propName))
			return it.u.obj;
	return nullptr;
}

static void unknownSpriteProp(const Sprite *sprite, const Datum &obj, const Common::String &propName) {
	// Sprites of Xtras have properties which are not implemented yet
	if (g_director->getVersion() < 700 || (sprite && sprite->_cast && sprite->_cast->_type == kCastXtra))
		warning("STUB: Property '%s' of %s", propName.c_str(), obj.asString(true).c_str());
	else
		g_lingo->lingoError("Property '%s' of %s not found", propName.c_str(), obj.asString(true).c_str());
}

void Lingo::getObjectProp(Datum &obj, Common::String &propName, bool asRef) {
	Datum d;
	if (isMemberChunk(obj)) {
		push(getChunkProp(obj, propName));
		return;
	} else if (obj.type == CHUNKREF) {
		obj = Common::String(evalChunkRef(obj), Common::kUtf8);
	}

	// The count of an instance is the one of its last ancestor, unlike that of count(),
	// and the count of a sprite the one of its first behavior
	if (propName.equalsIgnoreCase("count") && !hasOwnProp(obj, propName)) {
		if (obj.type == SPRITEREF) {
			const Channel *channel = _vm->getCurrentMovie()->getScore()->getChannelById(obj.u.i);
			const Common::Array<Datum> behaviors = channel ? channel->getScriptInstances() : Common::Array<Datum>();
			if (!behaviors.empty())
				obj = behaviors[0];
		}

		obj = LB::getLastAncestor(obj);
	}

	// A function can be written like a property of its only argument
	if (_builtinFuncs.contains(propName) && _builtinFuncs[propName].nargs == 1 && !hasOwnProp(obj, propName)) {
		push(obj);
		LC::call(_builtinFuncs[propName], 1, true);
		return;
	}

	if (obj.type == OBJECT) {
		if (obj.u.obj->hasProp(propName)) {
			d = asRef ? obj.u.obj->getPropRef(propName) : obj.u.obj->getProp(propName);
		} else {
			g_lingo->lingoError("Lingo::getObjectProp: Object <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}

		g_lingo->push(d);
		g_debugger->propReadHook(propName);
		return;
	} else if (obj.type == PARRAY) {
		int index = findListProp(obj, propName);
		if (index > 0) {
			d = obj.u.parr->arr[index - 1].v;
		} else if (propName.equalsIgnoreCase("count")) {
			d = (int)obj.u.parr->arr.size();
		}

		g_lingo->push(d);
		g_debugger->propReadHook(propName);
		return;
	} else if (obj.type == POINT) {
		if (propName.equalsIgnoreCase("locH")) {
			d = obj.u.farr->arr[0];
		} else if (propName.equalsIgnoreCase("locV")) {
			d = obj.u.farr->arr[1];
		} else {
			g_lingo->lingoError("Lingo::getObjectProp: Point <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}

		g_lingo->push(d);
		g_debugger->propReadHook(propName);
		return;
	} else if (obj.type == RECT) {
		if (propName.equalsIgnoreCase("left")) {
			d = obj.u.farr->arr[0];
		} else if (propName.equalsIgnoreCase("top")) {
			d = obj.u.farr->arr[1];
		} else if (propName.equalsIgnoreCase("right")) {
			d = obj.u.farr->arr[2];
		} else if (propName.equalsIgnoreCase("bottom")) {
			d = obj.u.farr->arr[3];
		} else if (propName.equalsIgnoreCase("width")) {
			d = obj.u.farr->arr[2].asInt() - obj.u.farr->arr[0].asInt();
		} else if (propName.equalsIgnoreCase("height")) {
			d = obj.u.farr->arr[3].asInt() - obj.u.farr->arr[1].asInt();
		} else {
			g_lingo->lingoError("Lingo::getObjectProp: Rect <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}

		g_lingo->push(d);
		g_debugger->propReadHook(propName);
		return;
	} else if (obj.type == CASTREF) {
		Movie *movie = _vm->getCurrentMovie();
		if (!movie) {
			g_lingo->lingoError("Lingo::getObjectProp(): No movie loaded");
			g_lingo->push(d);
			return;
		}

		CastMemberID id = *obj.u.cast;
		CastMember *member = movie->getCastMember(id);
		if ((!member || member->_erase) && g_director->getVersion() >= 800) {
			// A gap in the cast is an empty member. Behind the last one only the name, type and numbers are known, everything else is VOID
			const bool isGap = id.member > 0 && id.member <= getMembersNum(id.castLib);
			if (propName.equalsIgnoreCase("name")) {
				d = Datum("");
			} else if (propName.equalsIgnoreCase("type") || propName.equalsIgnoreCase("castType")) {
				d = Datum("empty");
				d.type = SYMBOL;
			} else if (propName.equalsIgnoreCase("number")) {
				d = Datum(id.toMultiplex());
			} else if (propName.equalsIgnoreCase("memberNum")) {
				d = Datum(id.member);
			} else if (propName.equalsIgnoreCase("castLibNum")) {
				if (isGap || g_director->getVersion() >= 1000)
					d = Datum(id.castLib);
			} else if (!isGap) {
				// VOID
			} else if (propName.equalsIgnoreCase("fileName") || propName.equalsIgnoreCase("scriptText")) {
				d = Datum("");
			} else if (propName.equalsIgnoreCase("loaded")) {
				d = Datum(1);
			} else if (propName.equalsIgnoreCase("purgePriority")) {
				d = Datum(3);
			} else if (propName.equalsIgnoreCase("color") && g_director->getVersion() >= 1000) {
				d = Datum(new ColorObject((byte)255));
			} else if (propName.equalsIgnoreCase("thumbnail") && g_director->getVersion() >= 1000) {
				d.type = PICTUREREF;
				d.u.picture = new PictureReference;
			} else if (propName.equalsIgnoreCase("modified") || propName.equalsIgnoreCase("width") || propName.equalsIgnoreCase("height") ||
					propName.equalsIgnoreCase("size") || propName.equalsIgnoreCase("mediaReady") || propName.equalsIgnoreCase("hilite") ||
					propName.equalsIgnoreCase("thumbnail")) {
				d = Datum(0);
			} else if (propName.equalsIgnoreCase("rect")) {
				d = Datum(Common::Rect(0, 0, 0, 0));
			} else if (propName.equalsIgnoreCase("regPoint")) {
				d = Datum(Common::Point(0, 0));
			} else if (!propName.equalsIgnoreCase("creationDate") && !propName.equalsIgnoreCase("modifiedDate")) {
				g_lingo->lingoError("Lingo::getObjectProp(): %s has no property '%s'", id.asString().c_str(), propName.c_str());
			}

			g_lingo->push(d);
			return;
		}

		if (!member || member->_erase) {
			// No matching cast member. Many of the fields are accessible
			// to indicate the cast member is empty, however the
			// rest will throw a Lingo error.
			Common::String key = Common::String::format("%d%s", kTheCast, propName.c_str());
			bool emptyAllowed = false;
			if (_theEntityFields.contains(key)) {
				emptyAllowed = true;
				switch (_theEntityFields[key]->field) {
				case kTheCastType:
				case kTheType:
					d = Datum("empty");
					d.type = SYMBOL;
					break;
				case kTheFileName:
				case kTheScriptText:
					d = Datum("");
					break;
				case kTheHeight:
				case kTheLoaded:
				case kTheModified:
				case kThePurgePriority:
				case kTheWidth:
				case kTheCenter:
				case kTheFrameRate:
				case kThePausedAtStart:
				case kThePreLoad:
				case kTheDepth:
				case kThePalette:
					d = Datum(0);
					break;
				case kTheCrop:
				case kTheVideo:
					d = Datum(1);
					break;
				case kTheRect:
					d = Datum(Common::Rect(0, 0, 0, 0));
					break;
				case kTheRegPoint:
					d = Datum(Common::Point(0, 0));
					break;
				case kTheNumber:
					if (g_director->getVersion() >= 500) {
						d = Datum(id.toMultiplex());
					} else {
						d = Datum(id.member);
					}
					break;
				default:
					emptyAllowed = false;
					break;
				}
			}

			if (id.member <= getMembersNum(id.castLib)) {
				// Cast member ID is within range (i.e. less than max)
				// In real Director, accessing -any- of the properties will
				// be allowed, but return garbage.
				warning("Lingo::getObjectProp(): %s not found, but within cast ID range", id.asString().c_str());
			} else if (!emptyAllowed) {
				// Cast member ID is out of range, throw a Lingo error
				g_lingo->lingoError("Lingo::getObjectProp(): %s not found and out of cast ID range", id.asString().c_str());
			}

			g_lingo->push(d);
			return;
		}

		if (propName.equals("media")) {
			// every time "the media" is invoked, a new copy is made.
			d = Datum(member->copyMedia());
			g_lingo->push(d);
			return;
		}

		if (member->hasProp(propName)) {
			d = member->getProp(propName);
		} else if (_vm->getVersion() >= 1000 && propName.equalsIgnoreCase("preload")) {
			d = Datum(0);	// Really a function, does nothing here
		} else if (_vm->getVersion() >= 1000 && propName.equalsIgnoreCase("unload")) {
			// The same without a result
		} else {
			g_lingo->lingoError("Lingo::getObjectProp(): %s has no property '%s'", id.asString().c_str(), propName.c_str());
		}

		g_lingo->push(d);
		return;
	} else if (obj.type == CASTLIBREF) {
		Common::String key = Common::String::format("%d%s", kTheCastLib, propName.c_str());
		if (_theEntityFields.contains(key)) {
			d = getTheCastLib(obj, _theEntityFields[key]->field);
		} else if (_vm->getVersion() >= 1000 && propName.equalsIgnoreCase("member")) {
			d = CastMemberID(-1, obj.u.i);	// Only useful with an index or count
		}

		g_lingo->push(d);
		return;
	} else if (obj.type == SPRITEREF) {
		Common::String key = Common::String::format("%d%s", kTheSprite, propName.c_str());
		if (_theEntityFields.contains(key)) {
			d = getTheSprite(obj, _theEntityFields[key]->field);
		} else {
			Score *score = _vm->getCurrentMovie() ? _vm->getCurrentMovie()->getScore() : nullptr;
			Sprite *sprite = score ? score->getSpriteById(obj.u.i) : nullptr;
			if (sprite && sprite->_cast && sprite->_cast->hasSpriteProp(propName))
				d = sprite->_cast->getSpriteProp(obj.u.i, propName);
			else if (AbstractObject *behavior = getBehaviorWithProp(obj, propName))
				d = behavior->getProp(propName);
			else
				unknownSpriteProp(sprite, obj, propName);
		}

		g_lingo->push(d);
		return;
	}

	g_lingo->lingoError("Lingo::getObjectProp: Invalid object: %s", obj.asString(true).c_str());
	g_lingo->push(d);
}

void Lingo::setObjectProp(Datum &obj, Common::String &propName, Datum &val) {
	if (isMemberChunk(obj)) {
		setChunkProp(obj, propName, val);
		return;
	}

	if (obj.type == OBJECT) {
		if (obj.u.obj->hasProp(propName)) {
			obj.u.obj->setProp(propName, val);
			g_debugger->propWriteHook(propName);
		} else {
			g_lingo->lingoError("Lingo::setObjectProp: Object <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}
	} else if (obj.type == PARRAY) {
		int index = findListProp(obj, propName);
		Datum prop(propName);
		prop.type = SYMBOL;

		if (index > 0) {
			obj.u.parr->arr[index - 1] = PCell(prop, val);
		} else if (g_director->getVersion() >= 700) {
			g_lingo->lingoError("Property not found");
		} else {
			obj.u.parr->arr.push_back(PCell(prop, val));
		}
		g_debugger->propWriteHook(propName);
	} else if (obj.type == POINT) {
		if (propName.equalsIgnoreCase("locH")) {
			obj.u.farr->arr[0] = val.asInt();
		} else if (propName.equalsIgnoreCase("locV")) {
			obj.u.farr->arr[1] = val.asInt();
		} else {
			g_lingo->lingoError("Lingo::setObjectProp: Point <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}
		g_debugger->propWriteHook(propName);
		return;
	} else if (obj.type == RECT) {
		if (propName.equalsIgnoreCase("left")) {
			obj.u.farr->arr[0] = val.asInt();
		} else if (propName.equalsIgnoreCase("top")) {
			obj.u.farr->arr[1] = val.asInt();
		} else if (propName.equalsIgnoreCase("right")) {
			obj.u.farr->arr[2] = val.asInt();
		} else if (propName.equalsIgnoreCase("bottom")) {
			obj.u.farr->arr[3] = val.asInt();
		} else if (propName.equalsIgnoreCase("width")) {
			obj.u.farr->arr[2] = obj.u.farr->arr[0].asInt() + val.asInt();
		} else if (propName.equalsIgnoreCase("height")) {
			obj.u.farr->arr[3] = obj.u.farr->arr[1].asInt() + val.asInt();
		} else {
			g_lingo->lingoError("Lingo::setObjectProp: Rect <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}
		g_debugger->propWriteHook(propName);
		return;
	} else if (obj.type == CASTREF) {
		Movie *movie = _vm->getCurrentMovie();
		if (!movie) {
			g_lingo->lingoError("Lingo::setObjectProp(): No movie loaded");
			return;
		}

		CastMemberID id = *obj.u.cast;
		CastMember *member = movie->getCastMember(id);
		if (!member) {
			Common::String key = Common::String::format("%d%s", kTheCast, propName.c_str());
			bool emptyAllowed = false;
			if (_theEntityFields.contains(key)) {
				switch (_theEntityFields[key]->field) {
				case kTheFileName:
				case kTheScriptText:
				case kTheLoaded:
				case kThePurgePriority:
				case kTheCenter:
				case kTheFrameRate:
				case kThePausedAtStart:
				case kThePreLoad:
				case kThePalette:
				case kTheCrop:
				case kTheRegPoint:
					emptyAllowed = true;
					break;
				default:
					break;
				}
			}

			if (emptyAllowed) {
				return;
			}
			g_lingo->lingoError("Lingo::setObjectProp(): %s not found", id.asString().c_str());
			return;
		}

		if (propName.equals("media")) {
			if (val.type != MEDIA) {
				warning("Lingo::setObjectProp(): setting the media with a non-MEDIA object, ignoring");
				return;
			}
			CastMember *replacement = (CastMember *)val.u.obj;
			Cast *cast = movie->getCast(id);
			cast->setCastMemberMedia(replacement, id.member);

			Score *score = movie->getScore();
			score->refreshPointersForCastMemberID(id);

			if (g_director->getVersion() < 700)
				movie->getWindow()->drawChangedMembers();
			return;
		}

		if (propName.equalsIgnoreCase("fileName") && setMemberFile(id, val)) {
			movie->getWindow()->drawChangedMembers();
			return;
		}

		if (member->hasProp(propName)) {
			member->setProp(propName, val);
			member->setEdited();
			if (propName.equalsIgnoreCase("fileName") || propName.equalsIgnoreCase("picture"))
				movie->getWindow()->drawChangedMembers();
			else
				g_lingo->redrawField(member);
		} else {
			g_lingo->lingoError("Lingo::setObjectProp(): %s has no property '%s'", id.asString().c_str(), propName.c_str());
		}
	} else if (obj.type == CASTLIBREF) {
		Common::String key = Common::String::format("%d%s", kTheCastLib, propName.c_str());
		if (_theEntityFields.contains(key)) {
			setTheCastLib(obj, _theEntityFields[key]->field, val);
		}
	} else if (obj.type == SPRITEREF) {
		Common::String key = Common::String::format("%d%s", kTheSprite, propName.c_str());
		if (_theEntityFields.contains(key)) {
			setTheSprite(obj, _theEntityFields[key]->field, val);
		} else {
			Score *score = _vm->getCurrentMovie() ? _vm->getCurrentMovie()->getScore() : nullptr;
			Sprite *sprite = score ? score->getSpriteById(obj.u.i) : nullptr;
			if (sprite && sprite->_cast && sprite->_cast->hasSpriteProp(propName))
				sprite->_cast->setSpriteProp(obj.u.i, propName, val);
			else if (AbstractObject *behavior = getBehaviorWithProp(obj, propName))
				behavior->setProp(propName, val);
			else
				unknownSpriteProp(sprite, obj, propName);
		}
	} else {
		g_lingo->lingoError("Lingo::setObjectProp: Invalid object: %s", obj.asString(true).c_str());
	}
}

static const char *mfull[] = {
	"January", "February", "March", "April", "May", "June",
	"July", "August", "September", "October", "November", "December"
};

static const char *wday[] = {
	"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};

static const char *wdayJapanese[] = { "日", "月", "火", "水", "木", "金", "土" };

// The form of the date and the time is the one of the system
static Common::String getJapaneseDate(const TimeDate &t, int field) {
	const int year = t.tm_year + 1900, month = t.tm_mon + 1;
	if (g_director->getPlatform() == Common::kPlatformWindows)
		return Common::String::format(field == kTheAbbr || field == kTheLong ? "%d年%d月%d日" : "%d/%02d/%02d", year, month, t.tm_mday);

	const char *w = wdayJapanese[t.tm_wday];
	if (field == kTheAbbr)
		return Common::String::format("%d年 %d月 %d日 (%s)", year, month, t.tm_mday, w);
	if (field == kTheLong)
		return Common::String::format("%d年 %d月 %d日 %s曜日", year, month, t.tm_mday, w);
	return Common::String::format("%02d.%d.%d", t.tm_year % 100, month, t.tm_mday);
}

static Common::String getJapaneseTime(const TimeDate &t, int field) {
	const bool isWindows = g_director->getPlatform() == Common::kPlatformWindows;
	const char *half = isWindows ? "" : t.tm_hour < 12 ? "AM" : "PM";
	const int hour = isWindows ? t.tm_hour : t.tm_hour % 12;
	if (field == kTheLong)
		return Common::String::format("%d:%02d:%02d %s", hour, t.tm_min, t.tm_sec, half);
	return Common::String::format("%d:%02d %s", hour, t.tm_min, half);
}

Datum Lingo::getTheDate(int field) {
	TimeDate t;
	g_system->getTimeAndDate(t);

	if (g_director->_forceDate.tm_year != -1) {
		// Override date portion
		t.tm_year = g_director->_forceDate.tm_year;
		t.tm_mon = g_director->_forceDate.tm_mon;
		t.tm_wday = g_director->_forceDate.tm_wday;
		t.tm_mday = g_director->_forceDate.tm_mday;
	}

	Common::String s;

	Datum d;
	d.type = STRING;

	if (g_director->getLanguage() == Common::JA_JPN) {
		d.u.s = new Common::String(getJapaneseDate(t, field));
		return d;
	}

	const char *m = mfull[t.tm_mon];
	const char *w = wday[t.tm_wday];

	switch (field) {
	case kTheAbbr:	// "Sat, Sep 7, 1991"
		s = Common::String::format("%c%c%c, %c%c%c %d, %d", w[0], w[1], w[2], m[0], m[1], m[2], t.tm_mday, t.tm_year + 1900);
		break;

	case kTheLong:	// "Saturday, September 7, 1991"
		s = Common::String::format("%s, %s %d, %d", w, m, t.tm_mday, t.tm_year + 1900);
		break;

	default:		// "9/7/91"
		s = Common::String::format("%d/%d/%02d", t.tm_mon + 1, t.tm_mday, t.tm_year % 100);
		break;
	}

	d.u.s = new Common::String(s);

	return d;
}

Datum Lingo::getTheEnvironment() {
	const int version = g_director->getVersion();
	const bool isWindows = g_director->getPlatform() == Common::kPlatformWindows;
	Datum none, list;
	list.type = PARRAY;
	list.u.parr = new PArray;

	auto add = [&list](const char *name, const Datum &value) {
		Datum prop = Common::String(name);
		prop.type = SYMBOL;
		list.u.parr->arr.push_back(PCell(prop, value));
	};

	Datum offline = Common::String("offline");
	offline.type = SYMBOL;
	add("shockMachine", 0);
	add("shockMachineVersion", Common::String());
	add("platform", getTheEntity(kThePlatform, none, kTheNOField));
	add("runMode", getTheEntity(kTheRunMode, none, kTheNOField));
	add("colorDepth", getTheEntity(kTheColorDepth, none, kTheNOField));
	add("internetConnected", offline);
	add("uiLanguage", Common::String("English"));
	if (version >= 800)
		add("osLanguage", Common::String("English"));

	add("productBuildVersion", Common::String(version >= 1200 ? "111" : version >= 1150 ? "629" : version >= 1100 ? "466" : version >= 1000 ? "11" : version >= 850 ? "102" : version >= 800 ? "178" : "85"));
	if (version >= 850) {
		add("productVersion", getTheEntity(kTheProductVersion, none, kTheNOField));
		add("osVersion", Common::String(isWindows ? "Windows 98,4,10,2222,1," : "Macintosh OS,9,2,2"));
	}

	if (version >= 1000 && isWindows)
		add("directXVersion", Common::String("9.0"));

	return list;
}

Datum Lingo::getTheTime(int field) {
	TimeDate t;
	g_system->getTimeAndDate(t);

	const int hour = t.tm_hour % 12 ? t.tm_hour % 12 : 12;
	Common::String s;

	Datum d;
	d.type = STRING;

	if (g_director->getLanguage() == Common::JA_JPN) {
		d.u.s = new Common::String(getJapaneseTime(t, field));
		return d;
	}

	switch (field) {
	case kTheLong:
		s = Common::String::format("%d:%02d:%02d %s", hour, t.tm_min, t.tm_sec, t.tm_hour < 12 ? "AM" : "PM");
		break;

	default:
		s = Common::String::format("%d:%02d %s", hour, t.tm_min, t.tm_hour < 12 ? "AM" : "PM");
		break;
	}

	d.u.s = new Common::String(s);

	return d;
}

Datum Lingo::getTheDeskTopRectList() {
	// Returns dimensions of each monitor
	Datum monitorSize;
	monitorSize.type = RECT;
	monitorSize.u.farr = new FArray;
	monitorSize.u.farr->arr.push_back(0);
	monitorSize.u.farr->arr.push_back(0);
	monitorSize.u.farr->arr.push_back(g_director->getMacWindowManager()->getWidth());
	monitorSize.u.farr->arr.push_back(g_director->getMacWindowManager()->getHeight());

	Datum d;
	d.type = ARRAY;
	d.u.farr = new FArray;
	d.u.farr->arr.push_back(monitorSize);

	return d;
}

} // End of namespace Director
