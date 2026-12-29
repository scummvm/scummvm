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
#include "common/macresman.h"
#include "common/memstream.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/util.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras-cast/animgifxtra.h"
#include "director/lingo/xtras-cast/assetxtra.h"
#include "director/lingo/xtras-cast/flashxtra.h"
#include "director/lingo/xtras-cast/swaxtra.h"
#include "director/lingo/xtras-cast/vectorshapextra.h"

namespace Director {

namespace AssetXtra {

static const char *const qualities[] = { "autoHigh", "autoLow", "high", "low", "autoMedium", "medium", nullptr };
static const char *const angleUnits[] = { "degrees", "radians", nullptr };
static const char *const playbackModes[] = { "normal", "fixed", "lockStep", nullptr };
static const char *const originModes[] = { "center", "topLeft", "point", nullptr };
static const char *const scaleModes[] = { "showAll", "noBorder", "exactFit", "autoSize", "noScale", nullptr };
static const char *const eventPassModes[] = { "passAlways", "passButton", "passNotButton", "passNever", nullptr };
static const char *const clickModes[] = { "boundingBox", "opaque", "object", nullptr };
static const char *const streamModes[] = { "frame", "idle", "manual", nullptr };
static const char *const rectModes[] = { "fixed", "flash", nullptr };
static const char *const fillModes[] = { "none", "solid", "gradient", "member", nullptr };
static const char *const gradientTypes[] = { "linear", "radial", nullptr };
static const char *const mediaStates[] = { "closed", nullptr };

static const char *const noneSymbol[] = { "none", nullptr };
static const char *const noError[] = { "PNR_OK", nullptr };
static const char *const noURL[] = { "http://audio.macromedia.com/samples/noURL.swa", nullptr };

static const int kMax = 0x7fffffff, kMin = -kMax - 1;

// The blocks with all names are in the file of the type: flashxtra.cpp, vectorshapextra.cpp, animgifxtra.cpp, swaxtra.cpp

static const PropInfo flashProps[] = {
	{ "d6pathName",			kPropString,	kHidden, 0, 0, 0, nullptr },
	{ "d6linked",			kPropBool,		kHidden, 1, 0, 1, nullptr },
	{ "preLoad",			kPropBool,		0, 0, 0, 1, nullptr },
	{ "bufferSize",			kPropInt,		0, 32768, 0, kMax, nullptr },
	{ "directToStage",		kPropBool,		kOfSprite, 0, 0, 1, nullptr },
	{ "centerRegPoint",		kPropBool,		0, 1, 0, 1, nullptr },
	{ "regPoint",			kPropPoint,		0, 0, 0, 0, nullptr },
	{ "defaultRect",		kPropRect,		0, 0, 0, 0, nullptr },
	{ "volume",				kPropInt,		kHidden, 255, 0, 255, nullptr },
	{ "soundChannel",		kPropInt,		kHidden, 0, 0, 8, nullptr },
	{ "sound",				kPropBool,		kOfSprite, 1, 0, 1, nullptr },
	{ "imageEnabled",		kPropBool,		kOfSprite, 1, 0, 1, nullptr },
	{ "pausedAtStart",		kPropBool,		kOfSprite, 0, 0, 1, nullptr },
	{ "loop",				kPropBool,		kOfSprite, 1, 0, 1, nullptr },
	{ "crop",				kPropBool,		kHidden, 0, 0, 1, nullptr },
	{ "center",				kPropBool,		kHidden, 0, 0, 1, nullptr },
	{ "quality",			kPropSymbol,	kOfSprite, 2, 0, 0, qualities },
	{ "playbackMode",		kPropSymbol,	kOfSprite, 0, 0, 0, playbackModes },
	{ "fixedRate",			kPropInt,		kOfSprite, 15, 0, 500, nullptr },
	{ "scale",				kPropFloat,		kOfSprite, 100, 0, kMax, nullptr },
	{ "rotationUnits",		kPropSymbol,	kHidden, 0, 0, 0, angleUnits },
	{ "rotation",			kPropFloat,		kOfSprite, 0, -360, 360, nullptr },
	{ "originMode",			kPropSymbol,	kOfSprite, 0, 0, 0, originModes },
	{ "originH",			kPropFloat,		kOfSprite, 0, kMin, kMax, nullptr },
	{ "originV",			kPropFloat,		kOfSprite, 0, kMin, kMax, nullptr },
	{ "viewScale",			kPropFloat,		kOfSprite, 100, 0, kMax, nullptr },
	{ "viewRotation",		kPropFloat,		kHidden, 0, -360, 360, nullptr },
	{ "viewH",				kPropFloat,		kOfSprite, 0, kMin, kMax, nullptr },
	{ "viewV",				kPropFloat,		kOfSprite, 0, kMin, kMax, nullptr },
	{ "broadcastProps",		kPropBool,		0, 1, 0, 1, nullptr },
	{ "scaleMode",			kPropSymbol,	kOfSprite, 3, 0, 0, scaleModes },
	{ "static",				kPropBool,		kOfSprite, 0, 0, 1, nullptr },
	{ "buttonsEnabled",		kPropBool,		kOfSprite, 1, 0, 1, nullptr },
	{ "actionsEnabled",		kPropBool,		kOfSprite, 1, 0, 1, nullptr },
	{ "eventPassMode",		kPropSymbol,	kOfSprite, 0, 0, 0, eventPassModes },
	{ "clickMode",			kPropSymbol,	kOfSprite, 1, 0, 0, clickModes },
	{ "posterFrame",		kPropInt,		0, 1, 1, kMax, nullptr },
	{ "streamMode",			kPropSymbol,	0, 0, 0, 0, streamModes },
	{ "defaultRectMode",	kPropSymbol,	0, 1, 0, 0, rectModes },
	{ "skew",				kPropFloat,		kHidden, 0, kMin, kMax, nullptr },
	{ "flipH",				kPropBool,		kHidden, 0, 0, 1, nullptr },
	{ "flipV",				kPropBool,		kHidden, 0, 0, 1, nullptr },
	{ "obeyScoreRotation",	kPropBool,		0, 0, 0, 1, nullptr },
	{ "sourceFileName",		kPropAnyString,	kSince9, 0, 0, 0, nullptr },
	{ "paramList",			kPropPropList,	kReadOnly | kSince9 | kOfComponent, 0, 0, 0, nullptr },
	{ "customPath",			kPropString,	kSince9 | kOfComponent, 0, 0, 0, nullptr },
	{ "commonPlayer",		kPropAnySymbol,	kSince9Later, 0, 0, 0, noneSymbol },
	{ "eventList",			kPropPropList,	kReadOnly | kSince9 | kOfComponent, 0, 0, 0, nullptr },
	{ "flashVersion",		kPropInt,		kReadOnly | kNotSaved | kSince9Later, 0, 0, 0, nullptr },
	{ "flashRect",			kPropRect,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "pathName",			kPropString,	kNotSaved, 0, 0, 0, nullptr },
	{ "bgColor",			kPropColor,		kReadOnly | kNotSaved, 0xffffff, 0, 0, nullptr },
	{ "percentStreamed",	kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "bytesStreamed",		kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "streamSize",			kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "state",				kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "frameRate",			kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "frameCount",			kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "linked",				kPropBool,		kNotSaved, 0, 0, 1, nullptr },
	{ nullptr, kPropEnd, 0, 0, 0, 0, nullptr }
};

static const PropInfo vectorShapeProps[] = {
	{ "directToStage",		kPropBool,		kOfSprite, 0, 0, 1, nullptr },
	{ "centerRegPoint",		kPropBool,		0, 1, 0, 1, nullptr },
	{ "regPoint",			kPropPoint,		0, 0, 0, 0, nullptr },
	{ "defaultRect",		kPropRect,		0, 0, 0, 0, nullptr },
	{ "imageEnabled",		kPropBool,		kOfSprite, 1, 0, 1, nullptr },
	{ "crop",				kPropBool,		kHidden, 0, 0, 1, nullptr },
	{ "center",				kPropBool,		kHidden, 0, 0, 1, nullptr },
	{ "antialias",			kPropBool,		kOfSprite, 1, 0, 1, nullptr },
	{ "scale",				kPropFloat,		kOfSprite, 100, 0, kMax, nullptr },
	{ "rotationUnits",		kPropSymbol,	kHidden, 0, 0, 0, angleUnits },
	{ "rotationX",			kPropFloat,		kHidden, 0, -360, 360, nullptr },
	{ "originMode",			kPropSymbol,	kOfSprite, 0, 0, 0, originModes },
	{ "originH",			kPropFloat,		kOfSprite, 0, kMin, kMax, nullptr },
	{ "originV",			kPropFloat,		kOfSprite, 0, kMin, kMax, nullptr },
	{ "viewScale",			kPropFloat,		kOfSprite, 100, 0, kMax, nullptr },
	{ "viewRotation",		kPropFloat,		kHidden, 0, -360, 360, nullptr },
	{ "viewH",				kPropFloat,		kOfSprite, 0, kMin, kMax, nullptr },
	{ "viewV",				kPropFloat,		kOfSprite, 0, kMin, kMax, nullptr },
	{ "broadcastProps",		kPropBool,		0, 1, 0, 1, nullptr },
	{ "scaleMode",			kPropSymbol,	kOfSprite, 3, 0, 0, scaleModes },
	{ "static",				kPropBool,		kOfSprite, 1, 0, 1, nullptr },
	{ "defaultRectMode",	kPropSymbol,	0, 1, 0, 0, rectModes },
	{ "skew",				kPropFloat,		kHidden, 0, kMin, kMax, nullptr },
	{ "flipH",				kPropBool,		kHidden, 0, 0, 1, nullptr },
	{ "flipV",				kPropBool,		kHidden, 0, 0, 1, nullptr },
	{ "closed",				kPropBool,		0, 0, 0, 1, nullptr },
	{ "strokeWidth",		kPropFloat,		0, 1, 0, kMax, nullptr },
	{ "fillMode",			kPropSymbol,	0, 0, 0, 0, fillModes },
	{ "gradientType",		kPropSymbol,	0, 0, 0, 0, gradientTypes },
	{ "fillScale",			kPropFloat,		0, 100, kMin, kMax, nullptr },
	{ "fillDirection",		kPropFloat,		0, 0, kMin, kMax, nullptr },
	{ "fillOffset",			kPropPoint,		0, 0, 0, 0, nullptr },
	{ "fillCycles",			kPropInt,		0, 1, 1, 7, nullptr },
	{ "strokeColor",		kPropColor,		0, 0x000000, 0, 0, nullptr },
	{ "fillColor",			kPropColor,		0, 0xdddddd, 0, 0, nullptr },
	{ "backgroundColor",	kPropColor,		0, 0xffffff, 0, 0, nullptr },
	{ "endColor",			kPropColor,		0, 0xff0000, 0, 0, nullptr },
	{ "vertexList",			kPropList,		0, 0, 0, 0, nullptr },
	{ "regPointVertex",		kPropInt,		0, 0, 0, kMax, nullptr },
	{ "flashRect",			kPropRect,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "commonPlayer",		kPropAnySymbol,	kNotSaved | kSince9, 0, 0, 0, noneSymbol },
	{ "flashVersion",		kPropInt,		kReadOnly | kNotSaved | kSince9, 0, 0, 0, nullptr },
	{ nullptr, kPropEnd, 0, 0, 0, 0, nullptr }
};

static const PropInfo animGifProps[] = {
	{ "linked",				kPropBool,		kHidden, 1, 0, 1, nullptr },
	{ "directToStage",		kPropInt,		0, 0, kMin, kMax, nullptr },
	{ "playbackMode",		kPropSymbol,	0, 0, 0, 0, playbackModes },
	{ "fixedRate",			kPropInt,		kNoClip, 15, 1, 1000, nullptr },
	{ "regPoint",			kPropPoint,		0, 0, 0, 0, nullptr },
	{ "centerRegPoint",		kPropBool,		kHidden, 1, 0, 1, nullptr },
	{ "internalPathName",	kPropString,	kNotSaved, 0, 0, 0, nullptr },
	{ nullptr, kPropEnd, 0, 0, 0, 0, nullptr }
};

static const PropInfo swaProps[] = {
	{ "volume",				kPropInt,		0, 255, 0, 255, nullptr },
	{ "preLoadTime",		kPropInt,		0, 5, kMin, kMax, nullptr },
	{ "soundChannel",		kPropInt,		0, 0, kMin, kMax, nullptr },
	{ "URL",				kPropString,	0, 0, 0, 0, noURL },
	{ "percentPlayed",		kPropFloat,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "percentStreamed",	kPropFloat,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "currentTime",		kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "duration",			kPropFloat,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "state",				kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "bitRate",			kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "mpegLayer",			kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "id3Tags",			kPropVoid,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "sampleRate",			kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "numChannels",		kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "bitsPerSample",		kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "copyrightInfo",		kPropVoid,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "cuePointNames",		kPropList,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "cuePointTimes",		kPropList,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "regPoint",			kPropPoint,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "currentChannel",		kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "status",				kPropString,	kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ nullptr, kPropEnd, 0, 0, 0, 0, nullptr }
};

/*
Cast member #realMedia (since D8.5). There is no player: the properties are stored, playing is a stub.
A sprite has the same properties and methods, they are those of the member.

- audio 1, video 1, pausedAtStart 0, displayRealLogo 1, soundChannel 0 (0 to 8), userName "" and password "", which are read
  as "********", filename, currentTime 0 (ms, setting it seeks)
- Read only: duration (ms, 0 for live streams), width, height, image, linked, regPoint, percentBuffered (0 to 100), lastError:
  "PNR_OK" to D10, "HXR_OK" since D11, or another name of an error of the player,
  mediaStatus #closed (#closed #connecting #opened #buffering #seeking #playing #paused #error),
  state (-1 error, 0 closed, 1 connecting, 2 open, 3 buffering or seeking, 4 playing or paused)
- play(), pause(), stop(), seek(ms) (stubs), isEmpty(), which is always 0
There are no events. Without its player Director opens the page to download it, this is never done here.
The handlers realPlayerInstalled() and so on are in xtras/r/realmediasupport.cpp.
*/

static const PropInfo realMediaProps[] = {
	{ "userName",			kPropString,	0, 0, 0, 0, nullptr },
	{ "password",			kPropString,	0, 0, 0, 0, nullptr },
	{ "displayRealLogo",	kPropBool,		0, 1, 0, 1, nullptr },
	{ "audio",				kPropBool,		0, 1, 0, 1, nullptr },
	{ "video",				kPropBool,		0, 1, 0, 1, nullptr },
	{ "pausedAtStart",		kPropBool,		0, 0, 0, 1, nullptr },
	{ "soundChannel",		kPropInt,		kNoClip, 0, 0, 8, nullptr },
	{ "duration",			kPropInt,		kReadOnly, 0, 0, 0, nullptr },
	{ "currentTime",		kPropInt,		kNotSaved, 0, 0, 0, nullptr },
	{ "lastError",			kPropString,	kReadOnly | kNotSaved, 0, 0, 0, noError },
	{ "mediaStatus",		kPropSymbol,	kReadOnly | kNotSaved, 0, 0, 0, mediaStates },
	{ "linked",				kPropBool,		kReadOnly | kNotSaved, 1, 0, 1, nullptr },
	{ "regPoint",			kPropPoint,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "percentBuffered",	kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "state",				kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ nullptr, kPropEnd, 0, 0, 0, 0, nullptr }
};

static const char *const dvdStates[] = { "systemSoftwareError", nullptr };

/*
Cast member #DVD (since D10). There is no player, it behaves like Director without software for DVDs: what only the player
knows is an error, methods warn and return an error number. A sprite has the same properties and methods, they are those of the
member. Values stand as default (allowed values).

Stored
- audio 1, closedCaptions 0, pausedAtStart 0, volume 100 (0 to 100), folder: the one with VIDEO_TS, an error since D11
- startTimeList, stopTimeList 0: [#title: n, #chapter: n] or [#title: n, #hours: n, #minutes: n, #seconds: n, #frames: n]
- Read only: mediaStatus and state #systemSoftwareError (#stopped #playing #playingStill #paused #scanning #uninitialized
  #volumeInvalid #volumeUnknown #systemSoftwareMissing #systemSoftwareError)
Not implemented, an error
- angle (1 to 9), audioStream (1 to 9), chapter, title, subPicture (0 to 32, 0 is none), currentTime (ms), fullScreen, playRate
  (float, below 0 is backwards), visible
- Read only: angleCount, audioStreamCount, chapterCount, subPictureCount, titleCount, buttonCount, selectedButton, duration (ms),
  width, height, frameRate, aspectRatio and resolution ([#width: n, #height: n]), discID (text), audioChannelCount,
  audioSampleRate, videoFormat (#MPEG1 #MPEG2 #unknown), audioFormat (#AC3 #MPEG1 #MPEG1DRC #MPEG2 #MPEG2DRC #LPCM #DTS #SDDS
  #unknown), audioExtension (#captions #visuallyImpaired #directorComments1 #directorComments2 #none #unknown),
  domain (#firstPlay #videoManagerMenu #videoTitleSetMenu #title #stop #unknown)

Methods, not implemented except for isEmpty(). The result is 0 or the number of an error
- play(), play([title, chapter [, endTitle, endChapter]]), play(startTimeList [, stopTimeList]), pause(), stop(), rewind(),
  frameStep(n), below 0 backwards, chapterCount([title])
- rootMenu(), titleMenu(), returnToTitle()
- activateButton(), activateAtLoc(point), selectAtLoc(point), selectButton(n), selectButtonRelative(#left #right #up #down)
- subPictureType(n): #language #other #unknown
- isEmpty(): 1 if there is no folder

Event, not implemented: on DVDeventNotification me, event, detail, a, b. The last two are numbers. The events are
- #domainChange (detail #firstPlay #videoManagerMenu #videoTitleSetMenu #title #stop),
  #DVDerror (#unexpected #copyProtectFail #invalidDVD1_0Disc #invalidDiscRegion #lowParentalLevel #macrovisionFail
  #incompatibleSystemAndDecoderRegions #incompatibleDiscAndDecoderRegions),
  #DVDwarning (#invalidDVD1_0Disc #formatNotSupported #illegalNavCommand #open #seek #read)
- With the detail #none: #angleChange #audioStreamChange #buttonChange #chapterAutoStop #chapterStart #diskEjected
  #diskInserted #karaokeMode #noFirstPlayChain #parentalLevelChange #playbackStopped #playPeriodAutoStop #rateChange
  #stillOff #stillOn #titleChange #UOPchange
*/

static const PropInfo dvdProps[] = {
	{ "audio",				kPropBool,		0, 1, 0, 1, nullptr },
	{ "closedCaptions",		kPropBool,		0, 0, 0, 1, nullptr },
	{ "pausedAtStart",		kPropBool,		0, 0, 0, 1, nullptr },
	{ "startTimeList",		kPropAny,		0, 0, 0, 0, nullptr },
	{ "stopTimeList",		kPropAny,		0, 0, 0, 0, nullptr },
	{ "volume",				kPropInt,		0, 100, 0, 100, nullptr },
	{ "mediaStatus",		kPropSymbol,	kReadOnly, 0, 0, 0, dvdStates },
	{ "state",				kPropSymbol,	kReadOnly, 0, 0, 0, dvdStates },
	{ "folder",				kPropString,	kNotSaved, 0, 0, 0, nullptr },
	{ "angle",				kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "angleCount",			kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "aspectRatio",		kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "audioChannelCount",	kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "audioExtension",		kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "audioFormat",		kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "audioSampleRate",	kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "audioStream",		kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "audioStreamCount",	kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "buttonCount",		kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "chapter",			kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "chapterCount",		kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "currentTime",		kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "discID",				kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "domain",				kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "duration",			kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "frameRate",			kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "fullScreen",			kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "height",				kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "isEmpty",			kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "playRate",			kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "resolution",			kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "selectedButton",		kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "subPicture",			kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "subPictureCount",	kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "title",				kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "titleCount",			kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "videoFormat",		kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "visible",			kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "width",				kPropInt,		kNotSaved | kNeedsPlayer, 0, 0, 0, nullptr },
	{ "linked",				kPropBool,		kReadOnly | kNotSaved, 1, 0, 1, nullptr },
	{ nullptr, kPropEnd, 0, 0, 0, 0, nullptr }
};

/*
Cast member #windowsMedia (since D10, Windows only). There is no player: the properties are stored, playing is a stub.
A sprite has the same properties and methods, they are those of the member. Values stand as default.

- audio 1, video 1, visible 1, loop 1, directToStage 0, pausedAtStart 0, playRate 1.0, volume 4, any number is stored,
  currentTime 0 (ms, setting it seeks), filename, authorName "", which is read as "********"
- Read only: duration (ms), width, height, aspectRatio (float), movieIsPlaying, posterFrame, linked,
  mediaStatus #playerLoaded (#playerUnloaded #playerLoaded #playing #paused #seeking #stopped #error)
- play([start [, stop]]) in ms, pause(), stop(), rewind() (stubs), isEmpty(): 1 if there is no file
- Of the sprite only: seek(ms) (stub), and spriteRect, with which the Xtra tells its size to itself
There are no events. Errors have the number -2147467259, or are shown by the state #error.
*/

static const char *const windowsMediaStates[] = { "playerLoaded", nullptr };

static const PropInfo windowsMediaProps[] = {
	{ "aspectRatio",		kPropFloat,		kReadOnly, 0, 0, 0, nullptr },
	{ "audio",				kPropBool,		0, 1, 0, 1, nullptr },
	{ "authorName",			kPropString,	0, 0, 0, 0, nullptr },
	{ "currentTime",		kPropInt,		0, 0, kMin, kMax, nullptr },
	{ "directToStage",		kPropBool,		0, 0, 0, 1, nullptr },
	{ "duration",			kPropInt,		kReadOnly, 0, 0, 0, nullptr },
	{ "loop",				kPropBool,		0, 1, 0, 1, nullptr },
	{ "mediaStatus",		kPropSymbol,	kReadOnly, 0, 0, 0, windowsMediaStates },
	{ "movieIsPlaying",		kPropBool,		kReadOnly, 0, 0, 1, nullptr },
	{ "pausedAtStart",		kPropBool,		0, 0, 0, 1, nullptr },
	{ "playRate",			kPropFloat,		0, 1, kMin, kMax, nullptr },
	{ "posterFrame",		kPropInt,		kReadOnly, 0, 0, 0, nullptr },
	{ "video",				kPropBool,		0, 1, 0, 1, nullptr },
	{ "visible",			kPropBool,		0, 1, 0, 1, nullptr },
	{ "volume",				kPropInt,		0, 4, kMin, kMax, nullptr },
	{ "linked",				kPropBool,		kReadOnly | kNotSaved, 1, 0, 1, nullptr },
	{ nullptr, kPropEnd, 0, 0, 0, 0, nullptr }
};

/*
Cast members #mp4, #flv and #f4v (since D11.5), three Xtras with the same properties. There is no decoder for them: the
properties are stored, playing is a stub. A sprite has the same properties and methods. Values stand as default.

- audio 1, video 1, loop 1, pausedAtStart 0, any number is stored, directToStage 0, volume 255, any number, it is not saved,
  playRate 1.0 (0 to 4, others are ignored), currentTime 0.0 (ms, setting it seeks), filename,
  authorName "", which is read as "********"
- Read only: duration (ms), width, height, regPoint, always the center, setting it is ignored, image, linked,
  isPlayable 0, mediaStatus #stopped (#playing #paused #seeking #error), connectionStatus #idle, percentStreamed 0, frameRate 0.0,
  numChannels 0, sampFreq 0, trackInfo [], or a list of [#trackNum: 1, #trackType: #video], mixer 0, soundObjects []
- play([start [, stop]]) in ms, pause(), stop(), rewind(), seek(ms), enableSoundTrack(track, on), only of the member (stubs), isEmpty(): 1 if there is no file
Not implemented: what only the file knows, like trackInfo.
*/

static const char *const videoStates[] = { "stopped", nullptr };
static const char *const connectionStates[] = { "idle", nullptr };

static const PropInfo videoProps[] = {
	{ "audio",				kPropInt,		0, 1, kMin, kMax, nullptr },
	{ "video",				kPropInt,		0, 1, kMin, kMax, nullptr },
	{ "duration",			kPropInt,		kReadOnly, 0, 0, 0, nullptr },
	{ "authorName",			kPropString,	0, 0, 0, 0, nullptr },
	{ "directToStage",		kPropBool,		0, 0, 0, 1, nullptr },
	{ "loop",				kPropInt,		0, 1, kMin, kMax, nullptr },
	{ "playRate",			kPropFloat,		0, 1, 0, 4, nullptr },
	{ "pausedAtStart",		kPropInt,		0, 0, kMin, kMax, nullptr },
	{ "volume",				kPropInt,		kNotSaved, 255, kMin, kMax, nullptr },
	{ "currentTime",		kPropFloat,		kNotSaved, 0, kMin, kMax, nullptr },
	{ "mediaStatus",		kPropSymbol,	kReadOnly | kNotSaved, 0, 0, 0, videoStates },
	{ "connectionStatus",	kPropSymbol,	kReadOnly | kNotSaved, 0, 0, 0, connectionStates },
	{ "isPlayable",			kPropBool,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "percentStreamed",	kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "frameRate",			kPropFloat,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "numChannels",		kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "sampFreq",			kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "trackInfo",			kPropList,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "mixer",				kPropInt,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "soundObjects",		kPropList,		kReadOnly | kNotSaved, 0, 0, 0, nullptr },
	{ "linked",				kPropBool,		kReadOnly | kNotSaved, 1, 0, 1, nullptr },
	{ nullptr, kPropEnd, 0, 0, 0, 0, nullptr }
};

static AssetXtraCastMember *getMember() {
	return static_cast<AssetXtraCastMember *>(g_lingo->_state->me.u.obj);
}

static void m_isEmpty(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(getMember()->getField(kTheFileName).asString().empty() ? 1 : 0));
}

// It is never empty in Director either
static void m_realMediaIsEmpty(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

// The result is the error which Director has got without software for DVDs
static void m_dvdMethod(int nargs) {
	const int kErrorNotImplemented = -2147467263;
	g_lingo->dropStack(nargs);
	warning("STUB: AssetXtra: DVDs cannot be played");
	g_lingo->push(Datum(kErrorNotImplemented));
}

static void m_showProps(int nargs) {
	g_lingo->dropStack(nargs);
	debug("%s", getMember()->formatInfo().c_str());
	g_lingo->pushVoid();
}

// They pass the address of the content as a number
static void m_media(int nargs) {
	g_lingo->dropStack(nargs);
	warning("STUB: AssetXtra: No access to the content with getMedia(), setMedia() and freeMedia()");
	g_lingo->push(Datum(0));
}

static void m_play(int nargs) {
	g_lingo->dropStack(nargs);
	warning("STUB: AssetXtra: Members of Asset Xtras cannot be played");
	g_lingo->pushVoid();
}

static void m_addVertex(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	getMember()->addVertex(args[0].asInt(), args[1], nargs > 3 ? args[2] : Datum(), nargs > 3 ? args[3] : Datum());
	g_lingo->pushVoid();
}

static void m_moveVertex(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	getMember()->moveVertex(args[0].asInt(), "vertex", args[1].asFloat(), args[2].asFloat());
	g_lingo->pushVoid();
}

static void m_moveVertexHandle(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const int handle = args[1].asInt();
	if (handle == 1 || handle == 2)
		getMember()->moveVertex(args[0].asInt(), handle == 1 ? "handle1" : "handle2", args[2].asFloat(), args[3].asFloat());
	else
		g_lingo->lingoError("Value out of range");
	g_lingo->pushVoid();
}

static void m_deleteVertex(int nargs) {
	getMember()->deleteVertex(g_lingo->pop().asInt());
	g_lingo->pushVoid();
}

static void m_newCurve(int nargs) {
	getMember()->addNewCurve(g_lingo->pop().asInt());
	g_lingo->pushVoid();
}

// x.vertex[2] is compiled to getProp(x, #vertex, 2), x.vertex[2] = y to
// setProp(x, #vertex, 2, y), and x.vertex.count to count(x, #vertex)
static void m_vertexProp(int nargs, bool isSet) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const Common::String propName = args[0].asString();
	Datum result;
	if (!propName.equalsIgnoreCase("vertex") && !propName.equalsIgnoreCase("curve"))
		g_lingo->lingoError("Property not found: %s", propName.c_str());
	else if (isSet)
		getMember()->setVertex(propName.equalsIgnoreCase("curve"), args[1].asInt(), args[2]);
	else
		result = getMember()->getVertex(propName.equalsIgnoreCase("curve"), nargs > 1 ? args[1].asInt() : 0);

	g_lingo->push(result);
}

static void m_getVertexProp(int nargs) {
	m_vertexProp(nargs, false);
}

static void m_setVertexProp(int nargs) {
	m_vertexProp(nargs, true);
}

static const MethodInfo flashMethods[] = {
	{ "clearError",		m_flashClearError,		0, 0, false },
	{ "dumpProps",		m_flashShowProps,		0, 0, false },
	{ "freeMedia",		m_media,				1, 1, false },
	{ "getError",		m_flashGetError,		0, 0, false },
	{ "getMedia",		m_media,				0, 0, false },
	{ "setMedia",		m_media,				1, 2, false },
	{ "showProps",		m_flashShowProps,		0, 0, false },
	{ "stream",			m_flashStream,			0, 1, false },
	{ "callFrame",		m_flashCallFrame,		2, 2, true },
	{ "clearLayer",		m_flashClearLayer,		2, 2, true },	// D9
	{ "createVariable",	m_flashCreateVariable,	3, 3, true },	// D9
	{ "dumpProps",		m_flashShowProps,		1, 1, true },
	{ "endTellTarget",	m_flashEndTellTarget,	1, 1, true },
	{ "findLabel",		m_flashFindLabel,		2, 2, true },
	{ "flashToStage",	m_flashFlashToStage,	2, 2, true },
	{ "frameReady",		m_flashFrameReady,		2, 2, true },
	{ "fullPause",		m_flashFullPause,		1, 1, true },
	{ "getFlashProperty",	m_flashGetFlashProperty,	3, 3, true },
	{ "getFrameLabel",	m_flashGetFrameLabel,	2, 2, true },
	{ "getVariable",	m_flashGetVariable,		2, 3, true },
	{ "goToFrame",		m_flashGoToFrame,		2, 2, true },
	{ "hitTest",		m_flashHitTest,			2, 2, true },
	{ "hold",			m_flashHold,			1, 1, true },
	{ "loadLayer",		m_flashLoadLayer,		3, 3, true },	// D9
	{ "newObject",		m_flashNewObject,		2, -1, true },	// D9
	{ "play",			m_flashPlay,			1, 3, true },
	{ "print",			m_flashPrint,			1, 3, true },
	{ "printAsBitmap",	m_flashPrintAsBitmap,	1, 3, true },
	{ "rewind",			m_flashRewind,			1, 1, true },
	{ "setCallback",	m_flashSetCallback,		3, 5, true },	// D9
	{ "setFlashProperty",	m_flashSetFlashProperty,	4, 4, true },
	{ "settingsPanel",	m_flashSettingsPanel,	1, 2, true },	// D9
	{ "setVariable",	m_flashSetVariable,		3, 3, true },
	{ "showProps",		m_flashShowProps,		1, 1, true },
	{ "stageToFlash",	m_flashStageToFlash,	2, 2, true },
	{ "stop",			m_flashStop,			1, 1, true },
	{ "tellTarget",		m_flashTellTarget,		2, 2, true },
	{ nullptr, nullptr, 0, 0, false }
};

static const MethodInfo vectorShapeMethods[] = {
	{ "addVertex",			m_addVertex,		2, 4, false },
	{ "dumpProps",			m_showProps,		0, 0, false },
	{ "freeMedia",			m_media,			1, 1, false },
	{ "getMedia",			m_media,			0, 0, false },
	{ "setMedia",			m_media,			1, 2, false },
	{ "showProps",			m_showProps,		0, 0, false },
	{ "count",				m_getVertexProp,	1, 1, false },
	{ "deleteVertex",		m_deleteVertex,		1, 1, false },
	{ "getProp",			m_getVertexProp,	2, 2, false },
	{ "getPropRef",			m_getVertexProp,	2, 2, false },
	{ "setProp",			m_setVertexProp,	3, 3, false },
	{ "moveVertex",			m_moveVertex,		3, 3, false },
	{ "newCurve",			m_newCurve,			1, 1, false },
	{ "origin",				m_vectorShapeOrigin,	0, 0, false },
	{ "moveVertexHandle",	m_moveVertexHandle,	4, 4, false },
	{ "clearError",			m_vectorShapeIgnore,	0, 0, false },
	{ "getError",			m_vectorShapeFindLabel,	0, 0, false },
	{ "stream",				m_vectorShapeFindLabel,	0, 1, false },
	{ "callFrame",			m_vectorShapeIgnore,	2, 2, true },
	{ "clearLayer",			m_vectorShapeIgnore,	2, 2, true },	// D9
	{ "createVariable",		m_vectorShapeIgnore,	3, 3, true },	// D9
	{ "dumpProps",			m_vectorShapeShowProps,	1, 1, true },
	{ "endTellTarget",		m_vectorShapeIgnore,	1, 1, true },
	{ "findLabel",			m_vectorShapeFindLabel,	2, 2, true },
	{ "flashToStage",		m_vectorShapeFlashToStage,	2, 2, true },
	{ "frameReady",			m_vectorShapeFrameReady,	2, 2, true },
	{ "fullPause",			m_vectorShapeIgnore,	1, 1, true },
	{ "getFlashProperty",	m_vectorShapeFindLabel,	3, 3, true },
	{ "getFrameLabel",		m_vectorShapeGetFrameLabel,	2, 2, true },
	{ "getVariable",		m_vectorShapeIgnore,	2, 3, true },
	{ "goToFrame",			m_vectorShapeIgnore,	2, 2, true },
	{ "hitTest",			m_vectorShapeHitTest,	2, 2, true },
	{ "hold",				m_vectorShapeIgnore,	1, 1, true },
	{ "loadLayer",			m_vectorShapeIgnore,	3, 3, true },	// D9
	{ "newObject",			m_vectorShapeIgnore,	2, -1, true },	// D9
	{ "play",				m_vectorShapeIgnore,	1, 3, true },
	{ "print",				m_vectorShapeIgnore,	1, 3, true },
	{ "printAsBitmap",		m_vectorShapeIgnore,	1, 3, true },
	{ "rewind",				m_vectorShapeIgnore,	1, 1, true },
	{ "setCallback",		m_vectorShapeIgnore,	3, 5, true },	// D9
	{ "setFlashProperty",	m_vectorShapeIgnore,	4, 4, true },
	{ "settingsPanel",		m_vectorShapeIgnore,	1, 2, true },	// D9
	{ "setVariable",		m_vectorShapeIgnore,	3, 3, true },
	{ "showProps",			m_vectorShapeShowProps,	1, 1, true },
	{ "stageToFlash",		m_vectorShapeStageToFlash,	2, 2, true },
	{ "stop",				m_vectorShapeIgnore,	1, 1, true },
	{ "tellTarget",			m_vectorShapeIgnore,	2, 2, true },
	{ nullptr, nullptr, 0, 0, false }
};

static const MethodInfo animGifMethods[] = {
	{ "pause",			m_animGifPause,		1, 1, true },
	{ "resume",			m_animGifResume,	1, 1, true },
	{ "rewind",			m_animGifRewind,	1, 1, true },
	{ nullptr, nullptr, 0, 0, false }
};

static const MethodInfo swaMethods[] = {
	{ "forcePreloadCuepoints",	m_swaForcePreloadCuepoints,	0, 0, false },
	{ "getError",		m_swaGetError,			0, 0, false },
	{ "getErrorString",	m_swaGetErrorString,	0, 0, false },
	{ "idle",			m_swaIdle,				0, 0, false },
	{ "pause",			m_swaPause,				0, 0, false },
	{ "play",			m_swaPlay,				0, 0, false },
	{ "preLoadBuffer",	m_swaPreLoadBuffer,		0, 0, false },
	{ "stop",			m_swaStop,				0, 0, false },
	{ "isPastCuePoint",	m_swaIsPastCuePoint,	2, 2, true },
	{ nullptr, nullptr, 0, 0, false }
};

static const MethodInfo dvdMethods[] = {
	{ "activateAtLoc",	m_dvdMethod,		0, -1, false },
	{ "activateButton",	m_dvdMethod,		0, -1, false },
	{ "chapterCount",	m_dvdMethod,		0, -1, false },
	{ "frameStep",		m_dvdMethod,		0, -1, false },
	{ "isEmpty",		m_isEmpty,			0, 0, false },
	{ "pause",			m_dvdMethod,		0, -1, false },
	{ "play",			m_dvdMethod,		0, -1, false },
	{ "returnToTitle",	m_dvdMethod,		0, -1, false },
	{ "rewind",			m_dvdMethod,		0, -1, false },
	{ "rootMenu",		m_dvdMethod,		0, -1, false },
	{ "selectAtLoc",	m_dvdMethod,		0, -1, false },
	{ "selectButton",	m_dvdMethod,		0, -1, false },
	{ "selectButtonRelative",	m_dvdMethod,		0, -1, false },
	{ "stop",			m_dvdMethod,		0, -1, false },
	{ "subPictureType",	m_dvdMethod,		0, -1, false },
	{ "titleMenu",		m_dvdMethod,		0, -1, false },
	{ nullptr, nullptr, 0, 0, false }
};

static const MethodInfo windowsMediaMethods[] = {
	{ "isEmpty",		m_isEmpty,			0, 0, false },
	{ "pause",			m_play,				0, 0, false },
	{ "play",			m_play,				0, 2, false },
	{ "rewind",			m_play,				0, 0, false },
	{ "seek",			m_play,				2, 2, true },
	{ "stop",			m_play,				0, 0, false },
	{ nullptr, nullptr, 0, 0, false }
};

static const MethodInfo videoMethods[] = {
	{ "enableSoundTrack", m_play,			0, -1, false },
	{ "isEmpty",		m_isEmpty,			0, 0, false },
	{ "pause",			m_play,				0, -1, false },
	{ "play",			m_play,				0, -1, false },
	{ "rewind",			m_play,				0, -1, false },
	{ "seek",			m_play,				0, -1, false },
	{ "stop",			m_play,				0, -1, false },
	{ nullptr, nullptr, 0, 0, false }
};

static const MethodInfo realMediaMethods[] = {
	{ "isEmpty",		m_realMediaIsEmpty,	0, 0, false },
	{ "pause",			m_play,				0, 0, false },
	{ "play",			m_play,				0, 0, false },
	{ "seek",			m_play,				1, 1, false },
	{ "stop",			m_play,				0, 0, false },
	{ nullptr, nullptr, 0, 0, false }
};

static const AssetInfo assets[] = {
	{ "DVD",			dvdProps,			dvdMethods,			352, 240,	"the video", nullptr },
	{ "animGif",		animGifProps,		animGifMethods,		256, 32,	"the picture", createAnimGif },
	{ "flash",			flashProps,			flashMethods,		320, 240,	"the movie", createFlash },
	{ "flashComponent",	flashProps,			flashMethods,		320, 240,	"the component", createFlash },
	{ "f4v",			videoProps,			videoMethods,		320, 240,	"the video", nullptr },
	{ "flv",			videoProps,			videoMethods,		320, 240,	"the video", nullptr },
	{ "mp4",			videoProps,			videoMethods,		320, 240,	"the video", nullptr },
	{ "realMedia",		realMediaProps,		realMediaMethods,	160, 120,	"the video", nullptr },
	{ "swa",			swaProps,			swaMethods,			32, 32,		"the sound", createSWA },
	{ "windowsMedia",	windowsMediaProps,	windowsMediaMethods,	160, 120,	"the video", nullptr },
	{ "vectorShape",	vectorShapeProps,	vectorShapeMethods,	320, 240,	"the shape", createVectorShape },
	{ nullptr, nullptr, nullptr, 0, 0, nullptr, nullptr }
};

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	for (const AssetInfo *asset = assets; asset->symbol; asset++)
		if (xtra->getXtraSymbol().equalsIgnoreCase(asset->symbol))
			return asset->create ? asset->create(cast, castId, *xtra, asset) : new AssetXtraCastMember(cast, castId, *xtra, asset);
	return nullptr;
}

} // End of namespace AssetXtra

using namespace AssetXtra;

static bool isComponent(const AssetInfo *asset) {
	return !strcmp(asset->symbol, "flashComponent");
}

static const PropInfo *findProp(const AssetInfo *asset, const Common::String &propName) {
	if (asset->props == swaProps && propName.equalsIgnoreCase("streamName"))
		return findProp(asset, "URL");

	for (const PropInfo *prop = asset->props; prop->name; prop++) {
		if ((prop->flags & kHidden) || !propName.equalsIgnoreCase(prop->name))
			continue;
		if ((prop->flags & (kSince9 | kSince9Later)) && g_director->getVersion() < 900)
			return nullptr;
		if ((prop->flags & kOfComponent) && !isComponent(asset))
			return nullptr;

		return prop;
	}

	return nullptr;
}

// Their sprites have nothing of their own
static bool isMedia(const AssetInfo *asset) {
	return asset->props == dvdProps || asset->props == realMediaProps || asset->props == windowsMediaProps || asset->props == videoProps;
}

static Datum makeSymbol(const char *name) {
	Datum d = Common::String(name);
	d.type = SYMBOL;
	return d;
}

static Datum makeList(DatumType type) {
	Datum d;
	d.type = type;
	if (type == PARRAY)
		d.u.parr = new PArray;
	else
		d.u.farr = new FArray;
	return d;
}

static Datum makePoint(double x, double y) {
	Datum d = makeList(POINT);
	d.u.farr->arr.push_back(Datum(x));
	d.u.farr->arr.push_back(Datum(y));
	return d;
}

static Datum makeColor(uint32 rgb) {
	return Datum(new ColorObject(rgb >> 16, rgb >> 8, rgb));
}

static Common::Rect getRect(const Datum &d) {
	int edges[4];
	for (int i = 0; i < 4; i++)
		edges[i] = CLIP(d.u.farr->arr[i].asInt(), -0x8000, 0x7fff);
	return Common::Rect(edges[0], edges[1], MAX(edges[0], edges[2]), MAX(edges[1], edges[3]));
}

// Only the lower right corner counts, it can be too large for a rectangle
static Datum makeSizeRect(const Datum &d) {
	Datum rect(Common::Rect(0, 0));
	for (int i = 2; i < 4; i++)
		rect.u.farr->arr[i] = Datum(MAX(d.u.farr->arr[i].asInt(), 0));
	return rect;
}

static int getChoice(const PropInfo *prop, const Datum &value) {
	for (int i = 0; prop->choices[i]; i++)
		if (value.asString().equalsIgnoreCase(prop->choices[i]))
			return i;
	return -1;
}

static Datum getDefault(const PropInfo *prop) {
	switch (prop->type) {
	case kPropInt:
	case kPropBool:
		return Datum(prop->value);
	case kPropFloat:
		return Datum((double)prop->value);
	case kPropSymbol:
		return makeSymbol(prop->choices[prop->value]);
	case kPropString:
		return Datum(Common::String(prop->choices ? prop->choices[0] : ""));
	case kPropPoint:
		return Datum(Common::Point());
	case kPropRect:
		return Datum(Common::Rect());
	case kPropColor:
		return makeColor(prop->value);
	case kPropList:
		return makeList(ARRAY);
	case kPropPropList:
		return makeList(PARRAY);
	case kPropAny:
		return Datum(0);
	case kPropAnySymbol:
		return makeSymbol(prop->choices[0]);
	case kPropAnyString:
		return Datum(Common::String());
	default:
		return Datum();
	}
}

// The file has a list of numbers in the order of the properties, all big endian.
// Lists and colors say their type first.
enum {
	kFlashMark = MKTAG('F', 'L', 'S', 'H'),
	kSWAMark = MKTAG('M', 'A', 'C', 'R'),
	kFloatPointVersion = 20,	// The only one with fractions in points
	kFlashPropsVersion = 22,
	kFlashComponentVersion = 24,
	kFlashCommonPlayerVersion = 26,
	kVideoVersion = 11,
	kVideoDataSize = 2128,
	kRealMediaVersion = 4,
	kRealMediaOldestReader = 2,
	kRealMediaStringSize = 255
};

enum ValueType {
	kValueVoid = 0,
	kValueInt = 1,
	kValueSymbol = 2,
	kValueString = 3,
	kValueFloat = 6,
	kValueList = 7,
	kValuePoint = 8,
	kValueRect = 9,
	kValuePropList = 10,
	kValueMember = 11,
	kValueColor = 18
};

AssetXtraCastMember::AssetXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset)
		: XtraCastMember(cast, castId, source), _asset(asset) {
	for (const PropInfo *prop = asset->props; prop->name; prop++)
		_props[prop->name] = getDefault(prop);
	_initialRect = Common::Rect(asset->width, asset->height);
	if (_props.contains("defaultRect"))
		_props["defaultRect"] = Datum(_initialRect);

	if (_asset->props == windowsMediaProps)
		_props["aspectRatio"] = Datum((double)asset->height / asset->width);
	if (isComponent(asset)) {
		_props["originMode"] = makeSymbol("point");
		_props["scaleMode"] = makeSymbol("noScale");
		_props["eventPassMode"] = makeSymbol("passNever");
	}

	if (_xtraData.empty()) {
		_isXtraDataOld = true;
		if (_props.contains("obeyScoreRotation"))
			_props["obeyScoreRotation"] = Datum(1);
		if (g_director->getVersion() >= 900)
			_propsVersion = kFlashCommonPlayerVersion;
	}
	else
		readProps();
}

AssetXtraCastMember::AssetXtraCastMember(Cast *cast, uint16 castId, AssetXtraCastMember &source)
		: XtraCastMember(cast, castId, source), _asset(source._asset), _propsVersion(source._propsVersion), _isXtraDataOld(source._isXtraDataOld) {
	for (auto &it : source._props)
		_props[it._key] = it._value.clone();
	_initialRect = source._initialRect;
}

static const uint32 kSymbolIndexFlag = 0x80000000;

// Reads and writes values of any type
class ValueStream {
public:
	ValueStream(Common::SeekableReadStream *in, Common::WriteStream *out) : _in(in), _out(out) {}

	Datum read(int version, int depth = 0) {
		const int type = _in->readSint32BE();
		switch (type) {
		case kValueInt:
			return Datum((int)_in->readSint32BE());

		case kValueFloat:
			return Datum((double)_in->readFloatBE());

		case kValueSymbol: {
			const uint32 length = _in->readUint32BE();
			if (!(length & kSymbolIndexFlag))
				_symbols.push_back(readString(length));
			const uint index = length & kSymbolIndexFlag ? length & ~kSymbolIndexFlag : _symbols.size() - 1;
			return index < _symbols.size() ? makeSymbol(_symbols[index].c_str()) : Datum();
		}

		case kValueString:
			return Datum(readString(_in->readUint32BE()));

		case kValuePoint: {
			// The vertical position is the first one, but not with fractions
			const double first = version == kFloatPointVersion ? _in->readFloatBE() : _in->readSint32BE();
			const double second = version == kFloatPointVersion ? _in->readFloatBE() : _in->readSint32BE();
			return version == kFloatPointVersion ? makePoint(first, second) : makePoint(second, first);
		}

		case kValueRect:
			return readRect();

		case kValueMember: {
			const int castLib = _in->readSint32BE();
			return Datum(CastMemberID(_in->readSint32BE(), castLib));
		}

		case kValueColor: {
			const byte r = _in->readSint32BE(), g = _in->readSint32BE(), b = _in->readSint32BE();
			return Datum(new ColorObject(r, g, b));
		}

		case kValueList:
		case kValuePropList: {
			Datum list = makeList(type == kValueList ? ARRAY : PARRAY);
			const int count = _in->readSint32BE();
			for (int i = 0; i < count && depth < 8 && !_in->eos() && !_in->err(); i++) {
				const Datum value = read(version, depth + 1);
				if (type == kValueList)
					list.u.farr->arr.push_back(value);
				else
					list.u.parr->arr.push_back(PCell(value, read(version, depth + 1)));
			}

			return list;
		}

		default:
			return Datum();
		}
	}

	Common::String readString(uint32 length) {
		return _in->readString(0, MIN<uint32>(length, _in->size() - _in->pos()));
	}

	Datum readRect() {
		const int top = _in->readSint32BE(), left = _in->readSint32BE(), bottom = _in->readSint32BE(), right = _in->readSint32BE();
		Datum rect(Common::Rect(0, 0));
		const int edges[] = { left, top, right, bottom };
		for (int i = 0; top <= bottom && left <= right && i < 4; i++)
			rect.u.farr->arr[i] = Datum(edges[i]);
		return rect;
	}

	void write(const Datum &value) {
		if (value.type == INT) {
			_out->writeUint32BE(kValueInt);
			_out->writeSint32BE(value.u.i);
		} else if (value.type == FLOAT) {
			_out->writeUint32BE(kValueFloat);
			_out->writeFloatBE(value.u.f);
		} else if (value.type == SYMBOL) {
			_out->writeUint32BE(kValueSymbol);

			for (uint i = 0; i < _symbols.size(); i++) {
				if (_symbols[i].equalsIgnoreCase(*value.u.s)) {
					_out->writeUint32BE(i | kSymbolIndexFlag);
					return;
				}
			}

			_symbols.push_back(*value.u.s);
			writeString(*value.u.s);
		} else if (value.type == STRING) {
			_out->writeUint32BE(kValueString);
			writeString(*value.u.s);
		} else if (value.type == POINT) {
			_out->writeUint32BE(kValuePoint);
			writePoint(value);
		} else if (value.type == CASTREF) {
			_out->writeUint32BE(kValueMember);
			_out->writeSint32BE(value.u.cast->castLib);
			_out->writeSint32BE(value.u.cast->member);
		} else if (const ColorObject *color = LingoValues::toColor(value)) {
			byte r, g, b;
			color->getRGB(r, g, b);
			_out->writeUint32BE(kValueColor);
			_out->writeUint32BE(r);
			_out->writeUint32BE(g);
			_out->writeUint32BE(b);
		} else if (value.type == ARRAY) {
			_out->writeUint32BE(kValueList);
			_out->writeUint32BE(value.u.farr->arr.size());
			for (const auto &it : value.u.farr->arr)
				write(it);
		} else if (value.type == PARRAY) {
			_out->writeUint32BE(kValuePropList);
			_out->writeUint32BE(value.u.parr->arr.size());
			for (const auto &it : value.u.parr->arr) {
				write(it.p);
				write(it.v);
			}
		} else {
			_out->writeUint32BE(kValueVoid);
		}
	}

	void writeString(const Common::String &text) {
		_out->writeUint32BE(text.size());
		_out->writeString(text);
	}

	void writePoint(const Datum &point) {
		_out->writeSint32BE(point.u.farr->arr[1].asInt());
		_out->writeSint32BE(point.u.farr->arr[0].asInt());
	}

private:
	Common::SeekableReadStream *_in;
	Common::WriteStream *_out;
	Common::StringArray _symbols;
};

bool AssetXtraCastMember::isSaved(const PropInfo *prop) const {
	if (prop->flags & kNotSaved)
		return false;
	if ((prop->flags & kOfComponent) && !isComponent(_asset))
		return false;
	return _propsVersion >= (prop->flags & kSince9Later ? kFlashCommonPlayerVersion : prop->flags & kSince9 ? kFlashComponentVersion : 0);
}

bool AssetXtraCastMember::hasImage() const {
	return g_director->getVersion() >= 800 && (_asset->props == flashProps || _asset->props == vectorShapeProps || _asset->props == realMediaProps || _asset->props == videoProps);
}

bool AssetXtraCastMember::hasKnownData() const {
	return _asset->props != dvdProps && _asset->props != windowsMediaProps;
}

bool AssetXtraCastMember::canWriteCastData() {
	return (hasKnownData() || !_isXtraDataOld) && XtraCastMember::canWriteCastData();
}

void AssetXtraCastMember::readProps() {
	if (!hasKnownData()) {
		warning("STUB: AssetXtraCastMember: The properties of the %s cast member %d are not read", _asset->symbol, _castId);
		return;
	}
	Common::MemoryReadStream stream(_xtraData.data(), _xtraData.size());
	ValueStream values(&stream, nullptr);

	if (_asset->props == swaProps) {
		if (stream.readUint32BE() != kSWAMark)
			return;

		const uint32 length = stream.readUint32BE();
		_props["volume"] = Datum((int)stream.readSint32BE());
		_props["preLoadTime"] = Datum((int)stream.readSint32BE());
		_props["soundChannel"] = Datum((int)stream.readSint32BE());
		_props["URL"] = Datum(values.readString(length));
	} else if (_asset->props == realMediaProps) {
		const uint version = stream.readUint32LE();

		stream.skip(8);
		if (version < kRealMediaOldestReader || stream.eos())
			return;

		const int width = stream.readSint32LE(), height = stream.readSint32LE();
		_initialRect = Common::Rect(CLIP(width, 0, 0x7fff), CLIP(height, 0, 0x7fff));

		for (const PropInfo *prop = _asset->props; prop->name && !(prop->flags & kNotSaved); prop++) {
			if (prop->type == kPropString) {
				char text[kRealMediaStringSize + 1] = {};
				stream.read(text, kRealMediaStringSize);
				_props[prop->name] = Datum(Common::String(text));
				continue;
			}

			stream.seek((stream.pos() + 3) & ~3);
			const int value = stream.readSint32LE();
			if (stream.eos())
				break;

			_props[prop->name] = Datum(value);
		}
	} else if (_asset->props == videoProps) {
		const uint version = stream.readUint32BE();
		if (version != kVideoVersion) {
			warning("AssetXtraCastMember: Unknown version %d of the %s cast member %d", version, _asset->symbol, _castId);
			return;
		}

		_props["audio"] = Datum((int)stream.readSint32BE());
		_props["video"] = Datum((int)stream.readSint32BE());
		_props["duration"] = Datum((int)stream.readSint32BE());
		_props["authorName"] = Datum(values.readString(stream.readUint32BE()));
		values.readString(stream.readUint32BE());	// The file

		const int height = stream.readSint32BE(), width = stream.readSint32BE();
		_initialRect = Common::Rect(CLIP(width, 0, 0x7fff), CLIP(height, 0, 0x7fff));
		_props["directToStage"] = Datum((int)stream.readSint32BE());
		_props["loop"] = Datum((int)stream.readSint32BE());

		const int rate = stream.readSint32BE();
		_props["playRate"] = Datum(rate + stream.readSint32BE() / 10000.0);
		_props["pausedAtStart"] = Datum((int)stream.readSint32BE());
	} else {
		const bool isAnimGif = _asset->props == animGifProps;
		if (!isAnimGif && stream.readUint32BE() != kFlashMark) {
			warning("AssetXtraCastMember: Unknown data of the %s cast member %d", _asset->symbol, _castId);
			return;
		}

		stream.skip(isAnimGif ? 8 : 4);
		const int version = stream.readSint32BE();
		if (isAnimGif)
			stream.skip(4);
		if (!isAnimGif)
			_propsVersion = version;

		for (const PropInfo *prop = _asset->props; prop->name; prop++) {
			if (!isSaved(prop))
				continue;

			Datum value;
			switch (prop->type) {
			case kPropFloat:
				value = Datum((double)stream.readFloatBE());
				break;

			case kPropPoint: {
				const int first = stream.readSint32BE(), second = stream.readSint32BE();
				value = Datum(isAnimGif ? Common::Point(first, second) : Common::Point(second, first));
				break;
			}

			case kPropRect:
				value = values.readRect();
				break;

			case kPropString:
				value = Datum(values.readString(stream.readUint32BE()));
				break;

			case kPropSymbol: {
				const uint choice = stream.readUint32BE();
				uint count = 0;
				while (prop->choices[count])
					count++;
				value = makeSymbol(prop->choices[choice < count ? choice : prop->value]);
				break;
			}

			case kPropColor:
			case kPropList:
			case kPropPropList:
			case kPropAnySymbol:
			case kPropAnyString:
				value = values.read(version);
				if (value.type != getDefault(prop).type)
					value = getDefault(prop);
				break;

			default:
				value = Datum((int)stream.readSint32BE());
				break;
			}

			// Older versions have less properties
			if (stream.eos())
				break;

			_props[prop->name] = value;
		}

		if (isAnimGif) {
			const int width = stream.readSint32BE(), height = stream.readSint32BE();
			if (!stream.eos())
				_initialRect = Common::Rect(CLIP(width, 0, 0x7fff), CLIP(height, 0, 0x7fff));
		} else {
			_initialRect = getRect(_props["defaultRect"]);
			_initialRect.moveTo(0, 0);
		}
	}

	debugC(3, kDebugLoading, "AssetXtraCastMember: %s", formatInfo().c_str());
}

bool AssetXtraCastMember::readMedia(Common::Array<byte> &data) {
	Common::ScopedPtr<Common::SeekableReadStream> stream;
	const Common::String path = _cast->getLinkedPath(_castId);

	for (auto &it : _children) {
		if (it.tag == MKTAG('X', 'M', 'E', 'D') && _cast->getArchive()->hasResource(it.tag, it.index)) {
			stream.reset(_cast->getArchive()->getResource(it.tag, it.index));
			break;
		}
	}

	// Linked Flash movies have only a mark here
	if (stream && stream->size() == 8) {
		stream->skip(4);
		if (stream->readUint32BE() == MKTAG('F', 'L', 'L', 'K'))
			stream.reset();
		else
			stream->seek(0);
	}

	if ((!stream || !stream->size() || _needsReload) && !path.empty()) {
		stream.reset(Common::MacResManager::openFileOrDataFork(findPath(path)));
		if (!stream)
			warning("AssetXtraCastMember::readMedia(): File '%s' of the %s cast member %d not found", path.c_str(), _asset->symbol, _castId);
	}

	if (!stream)
		return false;

	data.resize(stream->size());

	return stream->read(data.data(), data.size()) == data.size() && !data.empty();
}

void AssetXtraCastMember::updateXtraData() {
	if (!_isXtraDataOld || !hasKnownData())
		return;
	_isXtraDataOld = false;

	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	ValueStream values(nullptr, &stream);
	if (_asset->props == swaProps) {
		const Common::String url = _props["URL"].asString();

		stream.writeUint32BE(kSWAMark);
		stream.writeUint32BE(url.size());
		stream.writeSint32BE(_props["volume"].asInt());
		stream.writeSint32BE(_props["preLoadTime"].asInt());
		stream.writeSint32BE(_props["soundChannel"].asInt());
		stream.writeString(url);
	} else if (_asset->props == realMediaProps) {
		stream.writeUint32LE(kRealMediaVersion);
		stream.writeUint32LE(kRealMediaOldestReader);
		stream.writeUint32LE(0);	// The size of the rest, follows
		stream.writeSint32LE(_initialRect.width());
		stream.writeSint32LE(_initialRect.height());

		for (const PropInfo *prop = _asset->props; prop->name && !(prop->flags & kNotSaved); prop++) {
			if (prop->type == kPropString) {
				char text[kRealMediaStringSize] = {};
				Common::strlcpy(text, _props[prop->name].asString().c_str(), sizeof(text));
				stream.write(text, sizeof(text));
				continue;
			}

			while (stream.size() & 3)
				stream.writeByte(0);
			stream.writeSint32LE(_props[prop->name].asInt());
		}

		WRITE_LE_UINT32(stream.getData() + 8, stream.size() - 12);
	} else if (_asset->props == videoProps) {
		const int rate = (int)round(_props["playRate"].asFloat() * 10000);

		stream.writeUint32BE(kVideoVersion);
		stream.writeSint32BE(_props["audio"].asInt());
		stream.writeSint32BE(_props["video"].asInt());
		stream.writeSint32BE(_props["duration"].asInt());
		values.writeString(_props["authorName"].asString());
		values.writeString(_cast->getLinkedPath(_castId));

		stream.writeSint32BE(_initialRect.height());
		stream.writeSint32BE(_initialRect.width());
		stream.writeSint32BE(_props["directToStage"].asInt());
		stream.writeSint32BE(_props["loop"].asInt());
		stream.writeSint32BE(rate / 10000);
		stream.writeSint32BE(rate % 10000);
		stream.writeSint32BE(_props["pausedAtStart"].asInt());

		while (stream.size() < kVideoDataSize)
			stream.writeByte(0);
	} else {
		const bool isAnimGif = _asset->props == animGifProps;
		if (isAnimGif) {
			stream.writeUint32BE(0);	// The size of all, follows
			stream.writeUint32BE(1);
			stream.writeUint32BE(0);
			stream.writeUint32BE(1);
		} else {
			// Points are saved without fractions
			if (_propsVersion < kFlashPropsVersion)
				_propsVersion = kFlashPropsVersion;
			stream.writeUint32BE(kFlashMark);
			stream.writeUint32BE(0);	// The size of all, follows
			stream.writeUint32BE(_propsVersion);
		}

		for (const PropInfo *prop = _asset->props; prop->name; prop++) {
			if (!isSaved(prop))
				continue;

			const Datum &value = _props[prop->name];
			switch (prop->type) {
			case kPropFloat:
				stream.writeFloatBE(value.asFloat());
				break;

			case kPropPoint: {
				const Common::Point point = value.asPoint();
				stream.writeSint32BE(isAnimGif ? point.x : point.y);
				stream.writeSint32BE(isAnimGif ? point.y : point.x);
				break;
			}

			case kPropRect: {
				static const int order[] = { 1, 0, 3, 2 };	// Top, left, bottom, right
				for (int i = 0; i < 4; i++)
					stream.writeSint32BE(value.u.farr->arr[order[i]].asInt());
				break;
			}

			case kPropString:
				values.writeString(value.asString());
				break;

			case kPropSymbol:
				stream.writeSint32BE(getChoice(prop, value));
				break;

			case kPropColor:
			case kPropList:
			case kPropPropList:
			case kPropAnySymbol:
			case kPropAnyString:
				values.write(value);
				break;

			default:
				stream.writeSint32BE(value.asInt());
				break;
			}
		}

		if (isAnimGif) {
			stream.writeSint32BE(_initialRect.width());
			stream.writeSint32BE(_initialRect.height());
			WRITE_BE_UINT32(stream.getData(), stream.size());
		} else {
			WRITE_BE_UINT32(stream.getData() + 4, stream.size());
		}
	}

	_xtraData = Common::Array<byte>(stream.getData(), stream.size());
}

bool AssetXtraCastMember::checkValue(const Common::String &propName, const Datum &value, Datum &result) const {
	const PropInfo *prop = findProp(_asset, propName);
	const char *error = nullptr;

	if (prop->flags & kReadOnly) {
		g_lingo->lingoError("Property not found: %s", propName.c_str());
		return false;
	}

	switch (prop->type) {
	case kPropInt:
	case kPropBool:
		if (value.type != INT && !(_asset->props == videoProps && value.isNumeric()))
			error = "Integer expected";
		else if ((prop->flags & kNoClip) && (value.asInt() < prop->minimum || value.asInt() > prop->maximum))
			error = "Value out of range";
		else
			result = Datum(CLIP(value.asInt(), prop->minimum, prop->maximum));
		break;

	case kPropFloat:
		if (!value.isNumeric())
			error = "Floating point number expected";
		else
			result = Datum(value.asFloat() >= prop->minimum ? MIN<double>(value.asFloat(), prop->maximum) : (double)prop->minimum);	// Also what is no number
		break;

	case kPropSymbol:
		if (value.type != SYMBOL)
			error = "Symbol expected";
		else if (getChoice(prop, value) < 0 || (prop->choices == qualities && getChoice(prop, value) > 3 && g_director->getVersion() < 900))
			error = "Value out of range";
		else
			result = makeSymbol(prop->choices[getChoice(prop, value)]);
		break;

	case kPropString:
		if (value.type != STRING)
			error = "String expected";
		else
			result = value;
		break;

	case kPropPoint:
		if (value.type != POINT)
			error = "Point expected";
		else
			result = Datum(value.asPoint());
		break;

	case kPropRect:
		if (value.type != RECT)
			error = "Rect expected";
		else
			result = makeSizeRect(value);
		break;

	case kPropAny:
		result = value.clone();
		break;

	default:
		if (value.type != getDefault(prop).type || (prop->type == kPropColor && !LingoValues::toColor(value)))
			error = "Wrong type";
		else
			result = value.clone();
		break;
	}

	if (error)
		g_lingo->lingoError("%s: %s", error, propName.c_str());

	return !error;
}

bool AssetXtraCastMember::hasProp(const Common::String &propName) {
	if (findProp(_asset, propName) || (hasImage() && propName.equalsIgnoreCase("image")))
		return true;
	if (_props.contains("originH") && (propName.equalsIgnoreCase("originPoint") || propName.equalsIgnoreCase("viewPoint")))
		return true;
	return XtraCastMember::hasProp(propName);
}

Datum AssetXtraCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("regPoint"))
		return Datum(getRegistrationOffset());
	if (_asset->props == flashProps && propName.equalsIgnoreCase("linked"))
		return Datum(_props["linked"].asInt() || XtraCastMember::getProp("linked").asInt());
	if (propName.equalsIgnoreCase("originPoint") && _props.contains("originH"))
		return Datum(Common::Point(_props["originH"].asInt(), _props["originV"].asInt()));
	if (propName.equalsIgnoreCase("viewPoint") && _props.contains("viewH"))
		return Datum(Common::Point(_props["viewH"].asInt(), _props["viewV"].asInt()));

	if (hasImage() && propName.equalsIgnoreCase("image")) {
		if ((uint)_initialRect.width() * _initialRect.height() > kMaxPixels) {
			warning("AssetXtraCastMember::getProp(): The image of the cast member %d is too large", _castId);
			return Datum();
		}

		Graphics::Surface *image = getImage();
		if (!image) {
			warning("STUB: AssetXtraCastMember::getProp(): No image of the %s cast member %d, returning an empty one", _asset->symbol, _castId);
			image = new Graphics::Surface();
			image->create(_initialRect.width(), _initialRect.height(), Graphics::PixelFormat::createFormatRGBA32());
			image->fillRect(Common::Rect(image->w, image->h), 0xffffffff);
		}

		ImageObject *result = new ImageObject(*image);
		image->free();
		delete image;

		// Pictures without holes do not use their alpha channel
		bool isOpaque = true, isEmpty = true;
		for (int y = 0; y < result->getSurface().h && (isOpaque || isEmpty); y++) {
			for (int x = 0; x < result->getSurface().w && (isOpaque || isEmpty); x++) {
				const uint32 alpha = result->getColorAt(x, y) >> 24;
				isOpaque &= alpha == 255;
				isEmpty &= alpha == 0;
			}
		}

		if (isOpaque || isEmpty)
			result->setUseAlpha(false);
		if (isEmpty)	// Black
			result->setAlpha(255);
		return Datum(result);
	}

	if (const PropInfo *prop = findProp(_asset, propName)) {
		if ((prop->flags & kNeedsPlayer) || (_asset->props == dvdProps && propName.equalsIgnoreCase("folder") && (_props[prop->name].asString().empty() || g_director->getVersion() >= 1100))) {
			g_lingo->lingoError("No software for DVDs: %s", propName.c_str());
			return Datum();
		}

		const bool isSecret = propName.equalsIgnoreCase("password") || propName.equalsIgnoreCase("userName") || propName.equalsIgnoreCase("authorName");
		if (isSecret && !_props[prop->name].asString().empty())
			return Datum(Common::String("********"));
		if (propName.equalsIgnoreCase("lastError") && g_director->getVersion() >= 1100)
			return Datum(Common::String("HXR_OK"));	// Another player
		if (propName.equalsIgnoreCase("flashVersion"))
			return Datum(g_director->getVersion() >= 1200 ? 9 : 0);

		return _props[prop->name];
	}

	return XtraCastMember::getProp(propName);
}

void AssetXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (_props.contains("originH") && (propName.equalsIgnoreCase("originPoint") || propName.equalsIgnoreCase("viewPoint"))) {
		if (value.type != POINT) {
			g_lingo->lingoError("Point expected: %s", propName.c_str());
			return;
		}

		const bool isOrigin = propName.equalsIgnoreCase("originPoint");
		_props[isOrigin ? "originV" : "viewV"] = Datum((double)value.asPoint().y);	// Both count for the change
		setProp(isOrigin ? "originH" : "viewH", Datum(value.asPoint().x));
		setProp(isOrigin ? "originV" : "viewV", Datum(value.asPoint().y));
		return;
	}

	if (propName.equalsIgnoreCase("linked") && (_asset->props == flashProps || _asset->props == animGifProps)) {
		// shortcut: the content which came from a file is not saved with the movie, needed when somebody saves such movies
		CastMemberInfo *info = getInfo();
		if (!value.asInt() && info) {
			load();
			info->fileName.clear();
			info->directory.clear();
			_needsReload = false;
		}

		if (_asset->props == flashProps) {
			_props["linked"] = Datum(value.asInt() ? 1 : 0);
			if (!value.asInt())
				_props["preLoad"] = Datum(1);
		}

		setModified(true);
		return;
	}

	if (_asset->props == videoProps) {
		if (propName.equalsIgnoreCase("regPoint"))
			return;

		if (propName.equalsIgnoreCase("width") || propName.equalsIgnoreCase("height") || propName.equalsIgnoreCase("image")) {
			g_lingo->lingoError("Cannot set property: %s", propName.c_str());
			return;
		}
	}

	if (!findProp(_asset, propName)) {
		XtraCastMember::setProp(propName, value, force);
		return;
	}

	const PropInfo *prop = findProp(_asset, propName);
	if (_asset->props == dvdProps) {	// As Director without software for DVDs, which knows only the folder
		if (propName.equalsIgnoreCase("folder"))
			_props[prop->name] = Datum(value.asString());
		g_lingo->lingoError("No software for DVDs: %s", propName.c_str());
		return;
	}

	Datum result;
	if (!checkValue(propName, value, result)) {
		// Flash and vector shapes forget the old value
		if ((_asset->props == flashProps || _asset->props == vectorShapeProps) && (prop->type == kPropSymbol || propName.equalsIgnoreCase("fillOffset"))) {
			_props[prop->name] = prop->type == kPropSymbol ? makeSymbol(prop->choices[0]) : Datum(Common::Point());
			changed(propName);
		}

		return;
	}

	if ((_asset->props == realMediaProps || _asset->props == videoProps) && propName.equalsIgnoreCase("currentTime"))
		return;	// Nothing is playing
	if (_asset->props == videoProps && propName.equalsIgnoreCase("playRate") && value.asFloat() != result.asFloat())
		return;	// Out of range

	_props[prop->name] = result;
	changed(propName);
}

// Some properties set others
void AssetXtraCastMember::changed(const Common::String &propName) {
	const Common::Rect oldRect = _initialRect;

	if (propName.equalsIgnoreCase("regPoint")) {
		_props["centerRegPoint"] = Datum(0);
		if (_props.contains("regPointVertex"))
			_props["regPointVertex"] = Datum(0);
	} else if (_asset->props == flashProps && propName.equalsIgnoreCase("preLoad") && !getProp("linked").asInt()) {
		_props["preLoad"] = Datum(1);
	} else if (propName.equalsIgnoreCase("centerRegPoint") && _props["centerRegPoint"].asInt()) {
		_props["regPoint"] = Datum(getRegistrationOffset());
	} else if (propName.equalsIgnoreCase("defaultRect")) {
		_props["defaultRectMode"] = makeSymbol("fixed");
		_initialRect = getRect(_props["defaultRect"]);
		_initialRect.moveTo(0, 0);
	} else if (propName.equalsIgnoreCase("originH") || propName.equalsIgnoreCase("originV")) {
		_props["originMode"] = makeSymbol("point");
	} else if (propName.equalsIgnoreCase("vertexList") || propName.equalsIgnoreCase("strokeWidth")) {
		if (_props["defaultRectMode"].asString().equalsIgnoreCase("flash"))
			fitToContent();
	} else if (propName.equalsIgnoreCase("defaultRectMode")) {
		if (_props["defaultRectMode"].asString().equalsIgnoreCase("fixed")) {
			_initialRect = getRect(_props["defaultRect"]);
			_initialRect.moveTo(0, 0);
		} else {
			fitToContent();
		}
	}

	_isXtraDataOld = true;
	setModified(true);
	resizeSprites(oldRect);
}

// Sprites which are not stretched follow
void AssetXtraCastMember::resizeSprites(const Common::Rect &oldRect) {
	if (_initialRect == oldRect || !g_director->getCurrentMovie())
		return;

	for (auto &channel : g_director->getCurrentMovie()->getScore()->_channels) {
		if (channel->_sprite->_cast != this || channel->_sprite->_width != oldRect.width() || channel->_sprite->_height != oldRect.height())
			continue;

		channel->_sprite->_width = _initialRect.width();
		channel->_sprite->_height = _initialRect.height();
		channel->setDirty();
	}
}

static const char *const spritePoints[][3] = { { "originPoint", "originH", "originV" }, { "viewPoint", "viewH", "viewV" } };

bool AssetXtraCastMember::hasSpriteProp(const Common::String &propName) {
	for (uint i = 0; i < ARRAYSIZE(spritePoints); i++)
		if (_props.contains("originH") && propName.equalsIgnoreCase(spritePoints[i][0]))
			return true;
	const PropInfo *prop = findProp(_asset, propName);
	return prop && ((prop->flags & kOfSprite) || isMedia(_asset));
}

AssetSpriteState *AssetXtraCastMember::getState(Channel *channel) {
	if (!channel->_xtraState)
		channel->_xtraState.reset(createState());
	return static_cast<AssetSpriteState *>(channel->_xtraState.get());
}

Datum AssetXtraCastMember::getChannelProp(Channel *channel, const Common::String &propName) {
	return channel && channel->_xtraState && getState(channel)->props.contains(propName) ? getState(channel)->props[propName] : getProp(propName);
}

bool AssetXtraCastMember::canDraw(const Common::Rect &bbox, Channel *channel) {
	return !bbox.isEmpty() && getChannelProp(channel, "imageEnabled").asInt() && (uint)bbox.width() * bbox.height() <= kMaxPixels;
}

ShapeView AssetXtraCastMember::getView(Channel *channel, int width, int height) {
	ShapeView view;
	view.width = width;
	view.height = height;
	view.fitWidth = width;
	view.fitHeight = height;
	view.isTransparent = true;
	view.points = 4;
	view.scaleMode = "showAll";
	view.originMode = "center";
	view.originH = view.originV = view.viewH = view.viewV = 0;
	view.viewScale = view.scale = 1;
	view.rotation = view.skew = 0;
	view.color[0] = view.color[1] = view.color[2] = 0;
	view.alpha = 256;
	if (!channel)	// The image of the member does not use its settings
		return view;

	if (_props.contains("quality")) {
		// The automatic ones look at the speed
		const Common::String quality = getChannelProp(channel, "quality").asString();
		view.points = quality.equalsIgnoreCase("low") ? 1 : quality.equalsIgnoreCase("medium") ? 2 : 4;
	} else if (!getChannelProp(channel, "antialias").asInt()) {
		view.points = 1;
	}

	view.scaleMode = getChannelProp(channel, "scaleMode").asString();
	view.originMode = getChannelProp(channel, "originMode").asString();
	view.originH = getChannelProp(channel, "originH").asFloat();
	view.originV = getChannelProp(channel, "originV").asFloat();
	view.viewH = getChannelProp(channel, "viewH").asFloat();
	view.viewV = getChannelProp(channel, "viewV").asFloat();
	view.viewScale = getChannelProp(channel, "viewScale").asFloat() / 100;
	view.scale = getChannelProp(channel, "scale").asFloat() / 100;

	const bool isAutoSize = view.scaleMode.equalsIgnoreCase("autoSize");
	if (isAutoSize)
		view.originMode = "center";

	const Sprite *sprite = channel->_sprite;
	view.isTransparent = sprite->_ink == kInkTypeBackgndTrans || sprite->_ink == kInkTypeTransparent || sprite->_ink == kInkTypeBlend;
	int rotation, skew;
	sprite->getAngles(rotation, skew);
	const bool isOwnRotation = _props.contains("obeyScoreRotation") && !_props["obeyScoreRotation"].asInt();
	view.rotation = isOwnRotation ? getChannelProp(channel, "rotation").asFloat() : rotation / 100.0;
	view.skew = skew / 100.0;

	if (isAutoSize) {
		double quad[8];
		sprite->getQuad(quad);
		view.fitWidth = hypot(quad[2] - quad[0], quad[3] - quad[1]);
		view.fitHeight = hypot(quad[4] - quad[2], quad[5] - quad[3]);
	}

	const int blend = (sprite->_thickness & kTHasBlend) || sprite->_ink == kInkTypeBlend ? sprite->_blendAmount : 0;
	if (blend)
		view.alpha = 255 - blend;

	const Graphics::MacWindowManager *wm = g_director->_wm;
	const uint32 color = channel->_sprite->getForeColor();
	if (wm->_pixelformat.isCLUT8())
		memcpy(view.color, g_director->getPalette() + color * 3, 3);
	else
		wm->_pixelformat.colorToRGB(color, view.color[0], view.color[1], view.color[2]);

	return view;
}

Datum AssetXtraCastMember::getSpriteProp(int spriteId, const Common::String &propName) {
	for (uint i = 0; i < ARRAYSIZE(spritePoints); i++)
		if (propName.equalsIgnoreCase(spritePoints[i][0]))
			return Datum(Common::Point(getSpriteProp(spriteId, spritePoints[i][1]).asInt(), getSpriteProp(spriteId, spritePoints[i][2]).asInt()));
	if (isMedia(_asset))
		return getProp(propName);
	return getChannelProp(g_director->getCurrentMovie()->getScore()->getChannelById(spriteId), propName);
}

void AssetXtraCastMember::setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) {
	for (uint i = 0; i < ARRAYSIZE(spritePoints); i++) {
		if (!propName.equalsIgnoreCase(spritePoints[i][0]))
			continue;

		if (value.type != POINT) {
			g_lingo->lingoError("Point expected: %s", propName.c_str());
			return;
		}

		setSpriteProp(spriteId, spritePoints[i][1], Datum(value.asPoint().x));
		setSpriteProp(spriteId, spritePoints[i][2], Datum(value.asPoint().y));
		return;
	}

	if (isMedia(_asset)) {
		setProp(propName, value);
		return;
	}

	if (!findProp(_asset, propName)) {
		g_lingo->lingoError("Property not found: %s", propName.c_str());
		return;
	}

	Datum result;
	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(spriteId);
	if (!channel)
		return;

	const PropInfo *prop = findProp(_asset, propName);
	const bool isShapeQuality = _asset->props == vectorShapeProps && prop->choices == qualities;	// Can only be read
	if (isShapeQuality)
		g_lingo->lingoError("Property not found: %s", propName.c_str());

	if (isShapeQuality || !checkValue(propName, value, result)) {
		// The old value is forgotten
		if (prop->type != kPropSymbol)
			return;

		result = makeSymbol(prop->choices[0]);
	}

	getState(channel)->props[propName] = result;
	if (propName.equalsIgnoreCase("originH") || propName.equalsIgnoreCase("originV"))
		getState(channel)->props["originMode"] = makeSymbol("point");
	setModified(true);
}

bool AssetXtraCastMember::hasField(int field) {
	return findProp(_asset, g_lingo->field2str(field)) || XtraCastMember::hasField(field);
}

Datum AssetXtraCastMember::getField(int field) {
	const char *propName = g_lingo->field2str(field);
	if ((_asset->props == realMediaProps || _asset->props == videoProps) && field == kTheLoaded)
		return Datum(0);

	if (_asset->props == realMediaProps && field == kTheFileName) {
		// The address for the player: files which do not exist have none
		const Common::String fileName = XtraCastMember::getField(field).asString();
		if (fileName.contains("://") || fileName.empty())
			return Datum(fileName);

		return Datum(findPath(fileName).empty() ? Common::String() : "file://" + fileName);
	}

	return findProp(_asset, propName) ? getProp(propName) : XtraCastMember::getField(field);
}

void AssetXtraCastMember::setField(int field, const Datum &value) {
	const char *propName = g_lingo->field2str(field);
	if (findProp(_asset, propName))
		setProp(propName, value);
	else
		XtraCastMember::setField(field, value);
}

Symbol AssetXtraCastMember::findMethod(const Common::String &methodName, bool isOfSprite) {
	Symbol sym;
	for (const MethodInfo *method = _asset->methods; method->name; method++) {
		if ((method->isOfSprite != isOfSprite && !(isOfSprite && isMedia(_asset))) || !methodName.equalsIgnoreCase(method->name))
			continue;

		sym.name = new Common::String(method->name);
		sym.type = HBLTIN;
		const int count = isOfSprite && !method->isOfSprite ? 1 : 0;	// For the sprite
		sym.nargs = method->minArgs + count;
		sym.maxArgs = method->maxArgs < 0 ? -1 : method->maxArgs + count;
		sym.u.bltin = method->func;

		if (!method->isOfSprite)
			sym.target = this;
		break;
	}

	return sym;
}

Symbol AssetXtraCastMember::getMethod(const Common::String &methodName) {
	Symbol sym = findMethod(methodName, false);
	return sym.type != VOIDSYM ? sym : XtraCastMember::getMethod(methodName);
}

Symbol AssetXtraCastMember::getSpriteMethod(const Common::String &methodName) {
	return findMethod(methodName, true);
}

Common::Point AssetXtraCastMember::getRegistrationOffset() {
	if (!_props.contains("centerRegPoint") || _props["centerRegPoint"].asInt())
		return Common::Point(_initialRect.width() / 2, _initialRect.height() / 2);
	return _props["regPoint"].asPoint();
}

Common::Point AssetXtraCastMember::getRegistrationOffset(int16 currentWidth, int16 currentHeight) {
	return scaleRegistrationOffset(currentWidth, currentHeight);
}

Graphics::MacWidget *AssetXtraCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (!_isMissingReported)
		warning("STUB: AssetXtraCastMember: Cannot show %s of the %s cast member %d", _asset->missing, _asset->symbol, _castId);
	_isMissingReported = true;
	return nullptr;
}

Common::String AssetXtraCastMember::formatInfo() {
	Common::String result = Common::String::format("%s Xtra:", _asset->symbol);
	for (const PropInfo *prop = _asset->props; prop->name; prop++)
		result += Common::String::format(" %s: %s,", prop->name, _props[prop->name].asString(true).c_str());
	return result;
}

// The value of a vertex, or null
Datum *AssetXtra::findVertexPart(Datum &vertex, const char *part) {
	if (vertex.type != PARRAY)
		return nullptr;
	for (auto &it : vertex.u.parr->arr)
		if (it.p.type == SYMBOL && it.p.u.s->equalsIgnoreCase(part))
			return &it.v;
	return nullptr;
}

// [#newCurve: closed] or [#newCurve]
bool AssetXtra::isNewCurve(Datum &vertex) {
	if (vertex.type == ARRAY && !vertex.u.farr->arr.empty())
		return vertex.u.farr->arr[0].type == SYMBOL && vertex.u.farr->arr[0].u.s->equalsIgnoreCase("newCurve");
	return findVertexPart(vertex, "newCurve") != nullptr;
}

bool AssetXtra::isPair(const Datum &value) {
	return (value.type == POINT || value.type == ARRAY) && value.u.farr->arr.size() == 2;
}

// The location of a vertex, a list of the vertexes of a curve, or their number for index 0
Datum AssetXtraCastMember::getVertex(bool isCurve, int index) {
	Datum curve = makeList(ARRAY);
	int count = 0, curves = 1;
	for (auto &it : _props["vertexList"].u.farr->arr) {
		if (isNewCurve(it)) {
			curves++;
			continue;
		}

		if (isCurve && curves == index)
			curve.u.farr->arr.push_back(it.clone());

		if (!isCurve && ++count == index) {
			const Datum *location = findVertexPart(it, "vertex");
			if (location && isPair(*location))
				return makePoint(location->u.farr->arr[0].asFloat(), location->u.farr->arr[1].asFloat());
		}
	}

	if (index == 0)
		return Datum(isCurve ? curves : count);
	if (isCurve && index > 0 && index <= curves)
		return curve;

	g_lingo->lingoError("Value out of range");

	return Datum();
}

void AssetXtraCastMember::setVertex(bool isCurve, int index, const Datum &value) {
	if (isCurve) {
		setCurve(index, value);
		return;
	}

	int count = 0;
	for (auto &it : _props["vertexList"].u.farr->arr) {
		if (isNewCurve(it) || ++count != index)
			continue;

		Datum *location = findVertexPart(it, "vertex");
		if (!location || !isPair(value))
			break;

		*location = makePoint(value.u.farr->arr[0].asFloat(), value.u.farr->arr[1].asFloat());
		changed("vertexList");
		return;
	}

	g_lingo->lingoError("Value out of range");
}

void AssetXtraCastMember::setCurve(int index, const Datum &value) {
	DatumArray &vertexes = _props["vertexList"].u.farr->arr;
	uint start = 0;
	int curve = 1;
	for (; curve < index && start < vertexes.size(); start++)
		curve += isNewCurve(vertexes[start]);
	if (curve != index || index < 1 || value.type != ARRAY) {
		g_lingo->lingoError("Value out of range");
		return;
	}

	uint end = start, count = 0;
	while (end < vertexes.size() && !isNewCurve(vertexes[end]))
		end++;

	for (uint i = start; i < end; i++) {
		if (count < value.u.farr->arr.size())
			vertexes[i] = value.u.farr->arr[count++].clone();
		else if (i < vertexes.size())
			vertexes.remove_at(i);	// The original leaves each second one, too
	}

	for (; count < value.u.farr->arr.size(); count++)
		vertexes.insert_at(end++, value.u.farr->arr[count].clone());
	changed("vertexList");
}

void AssetXtraCastMember::addVertex(int index, const Datum &location, const Datum &handle1, const Datum &handle2) {
	DatumArray &vertexes = _props["vertexList"].u.farr->arr;
	if (index < 1 || !isPair(location) || (handle1.type != VOID && (!isPair(handle1) || !isPair(handle2)))) {
		g_lingo->lingoError("addVertex: Wrong value");
		return;
	}

	Datum vertex = makeList(PARRAY);
	vertex.u.parr->arr.push_back(PCell(makeSymbol("vertex"), makePoint(location.u.farr->arr[0].asFloat(), location.u.farr->arr[1].asFloat())));
	if (handle1.type != VOID) {
		vertex.u.parr->arr.push_back(PCell(makeSymbol("handle1"), makePoint(handle1.u.farr->arr[0].asFloat(), handle1.u.farr->arr[1].asFloat())));
		vertex.u.parr->arr.push_back(PCell(makeSymbol("handle2"), makePoint(handle2.u.farr->arr[0].asFloat(), handle2.u.farr->arr[1].asFloat())));
	}

	while ((int)vertexes.size() < MIN(index - 1, 0xffff))
		vertexes.push_back(Datum(0));
	vertexes.insert_at(MIN<int>(index - 1, vertexes.size()), vertex);
	changed("vertexList");
}

void AssetXtraCastMember::moveVertex(int index, const char *part, double x, double y) {
	DatumArray &vertexes = _props["vertexList"].u.farr->arr;
	if (index < 1 || index > (int)vertexes.size()) {
		g_lingo->lingoError("moveVertex: Value out of range");
		return;
	}

	Datum *value = findVertexPart(vertexes[index - 1], part);
	if (!value || !isPair(*value))
		return;

	*value = makePoint(value->u.farr->arr[0].asFloat() + x, value->u.farr->arr[1].asFloat() + y);
	changed("vertexList");
}

void AssetXtraCastMember::deleteVertex(int index) {
	DatumArray &vertexes = _props["vertexList"].u.farr->arr;
	if (index < 1 || index > (int)vertexes.size()) {
		g_lingo->lingoError("deleteVertex: Value out of range");
		return;
	}

	vertexes.remove_at(index - 1);

	// No curve without vertexes
	if (index <= (int)vertexes.size() && isNewCurve(vertexes[index - 1]) && (index == 1 || isNewCurve(vertexes[index - 2])))
		vertexes.remove_at(index - 1);
	else if (index > (int)vertexes.size() && index > 1 && isNewCurve(vertexes[index - 2]))
		vertexes.remove_at(index - 2);

	changed("vertexList");
}

void AssetXtraCastMember::addNewCurve(int index) {
	DatumArray &vertexes = _props["vertexList"].u.farr->arr;
	if (index < 1 || vertexes.empty() || index > (int)vertexes.size() + 1) {
		g_lingo->lingoError("newCurve: Value out of range");
		return;
	}

	if (index == 1 || (index <= (int)vertexes.size() && isNewCurve(vertexes[index - 1])))
		return;

	Datum curve = makeList(ARRAY);
	curve.u.farr->arr.push_back(makeSymbol("newCurve"));
	vertexes.insert_at(index - 1, curve);
	changed("vertexList");
}

} // End of namespace Director
