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
#include "common/savefile.h"
#include "common/system.h"
#include "common/translation.h"

#include "director/types.h"
#include "gui/message.h"

#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/accelerator.h"
#include "director/alert.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/debugger.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/quad.h"
#include "director/score.h"
#include "director/sound.h"
#include "director/sprite.h"
#include "director/stxt.h"
#include "director/util.h"
#include "director/window.h"
#include "director/deskacc/deskacc.h"
#include "director/castmember/castmember.h"
#include "director/castmember/bitmap.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/palette.h"
#include "director/castmember/text.h"
#include "director/castmember/transition.h"
#include "director/lingo/lingo-audiofilter.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-bytearray.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-codegen.h"
#include "director/lingo/lingo-filter.h"
#include "director/lingo/lingo-matrix.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/lingo-sound.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-timeout.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras-cast/fontxtra.h"
#ifdef USE_DIRECTOR_3D
#include "director/lingo/xtras-cast/physicsxtra.h"
#include "director/lingo/xtras-cast/shockwave3dservices.h"
#endif
#include "director/lingo/xtras-cast/textxtra.h"

#include "image/pict.h"

namespace Director {

static const BuiltinProto builtins[] = {
	// Math
	{ "abs",			LB::b_abs,			1, 1, 200, FBLTIN },	// D2 function
	{ "atan",			LB::b_atan,			1, 1, 400, FBLTIN },	//			D4 f
	{ "bitAnd",			LB::b_bitAnd,		2, 2, 700, FBLTIN },	//					D7 f
	{ "bitNot",			LB::b_bitNot,		1, 1, 700, FBLTIN },	//					D7 f
	{ "bitOr",			LB::b_bitOr,		2, 2, 700, FBLTIN },	//					D7 f
	{ "bitXor",			LB::b_bitXor,		2, 2, 700, FBLTIN },	//					D7 f
	{ "cos",			LB::b_cos,			1, 1, 400, FBLTIN },	//			D4 f
	{ "exp",			LB::b_exp,			1, 1, 400, FBLTIN },	//			D4 f
	{ "float",			LB::b_float,		1, 1, 400, FBLTIN },	//			D4 f
	{ "integer",		LB::b_integer,		1, 1, 300, FBLTIN },	//		D3 f
	{ "log",			LB::b_log,			1, 1, 400, FBLTIN },	//			D4 f
	{ "pi",				LB::b_pi,			0, 0, 400, FBLTIN },	//			D4 f
	{ "power",			LB::b_power,		2, 2, 400, FBLTIN },	//			D4 f
	{ "random",			LB::b_random,		1, 9, 200, FBLTIN },	// D2 f, a range since D7
	{ "sin",			LB::b_sin,			1, 1, 400, FBLTIN },	//			D4 f
	{ "sqrt",			LB::b_sqrt,			1, 1, 200, FBLTIN },	// D2 f
	{ "tan",			LB::b_tan,			1, 1, 400, FBLTIN },	//			D4 f
	{ "void",			LB::b_void,			0, 0, 600, FBLTIN },	// 					D6 f
	// Audio filters
	{ "audioFilter",	LingoAudioFilter::b_audioFilter, -1, 0, 1150, FBLTIN },	//					D11.5 f
	// Colors and 3D math
	{ "color",			LingoValues::b_color,			1, 4, 700, FBLTIN },	//					D7 f
#ifdef USE_DIRECTOR_3D
	{ "ConstraintDesc",	PhysicsXtra::b_constraintDesc,	-1, 0, 1100, FBLTIN },	//					D11 f
#endif
	{ "date",			LingoValues::b_date,			-1, 0, 700, FBLTIN },	//					D7 f
	{ "getPixel",		LingoValues::b_getPixel,		3, 4, 800, FBLTIN },	//					D8 f
#ifdef USE_DIRECTOR_3D
	{ "bumpMapToNormalMap",	LingoValues::b_bumpMapToNormalMap, -1, 0, 1150, FBLTIN }, //						D11.5 f
	{ "getRendererServices", LingoValues::b_getRendererServices, 0, 0, 850, FBLTIN }, //				D8.5 f
#endif
	{ "image",			LingoValues::b_image,			3, 5, 800, FBLTIN },	//					D8 f
	{ "ByteArray",		LingoByteArray::b_byteArray,	-1, 0, 1150, FBLTIN },	//						D11.5 f
	{ "paletteIndex",	LingoValues::b_paletteIndex,	1, 1, 700, FBLTIN },	//					D7 f
	{ "rgb",			LingoValues::b_rgb,				1, 3, 700, FBLTIN },	//					D7 f
	{ "randomVector",	LingoValues::b_randomVector,	0, 4, 850, FBLTIN },	//					D8.5 f
	{ "transform",		LingoValues::b_transform,		0, 0, 850, HBLTIN },	//					D8.5 f
	{ "vector",			LingoValues::b_vector,			0, 3, 850, FBLTIN },	//					D8.5 f
	// Bitmap filters and matrices
	{ "getInstalledCharSets", LingoByteArray::b_getInstalledCharSets, 0, 0, 1150, FBLTIN }, //				D11.5 f
	{ "getSystemCharSet", LingoByteArray::b_getSystemCharSet, 0, 0, 1150, FBLTIN },	//						D11.5 f
	{ "isCharSetInstalled", LingoByteArray::b_isCharSetInstalled, 1, 1, 1150, FBLTIN },	//					D11.5 f
	{ "filter",			LingoFilter::b_filter,			-1, 0, 1100, FBLTIN },	//						D11 f
	{ "matrixAddition",	LingoMatrix::b_matrixAddition,	2, 2, 1100, FBLTIN },	//						D11 f
	{ "matrixMultiply",	LingoMatrix::b_matrixMultiply,	2, 2, 1100, FBLTIN },	//						D11 f
	{ "matrixMultiplyScalar", LingoMatrix::b_matrixMultiplyScalar, 2, 2, 1100, FBLTIN }, //					D11 f
	{ "matrixTranspose", LingoMatrix::b_matrixTranspose, 1, 1, 1100, FBLTIN },	//						D11 f
	{ "newColorRatio",	LingoFilter::b_newColorRatio,	-1, 0, 1100, FBLTIN },	//						D11 f
	{ "newMatrix",		LingoMatrix::b_newMatrix,		-1, 0, 1100, FBLTIN },	//						D11 f
	// String
	{ "chars",			LB::b_chars,		3, 3, 200, FBLTIN },	// D2 f
	{ "charToNum",		LB::b_charToNum,	1, 1, 200, FBLTIN },	// D2 f
	{ "length",			LB::b_length,		1, 1, 200, FBLTIN },	// D2 f
	{ "numToChar",		LB::b_numToChar,	1, 1, 200, FBLTIN },	// D2 f
	{ "offset",			LB::b_offset,		2, 3, 200, FBLTIN },	// D2 f
	{ "string",			LB::b_string,		1, 1, 200, FBLTIN },	// D2 f
	{ "value",		 	LB::b_value,		1, 1, 200, FBLTIN },	// D2 f
	// Lists
	{ "add",			LB::b_add,			2, 2, 400, HBLTIN_LIST },	//			D4 handler
	{ "addAt",			LB::b_addAt,		3, 3, 400, HBLTIN_LIST },	//			D4 h
	{ "addProp",		LB::b_addProp,		3, 3, 400, HBLTIN_LIST },	//			D4 h
	{ "append",			LB::b_append,		2, 2, 400, HBLTIN_LIST },	//			D4 h
	{ "count",			LB::b_count,		1, 1, 400, FBLTIN_LIST },	//			D4 f
	{ "deleteAll",		LB::b_deleteAll,	1, 1, 400, HBLTIN_LIST },	//			D4 h, undocumented
	{ "deleteAt",		LB::b_deleteAt,		2, 2, 400, HBLTIN_LIST },	//			D4 h
	{ "deleteOne",		LB::b_deleteOne,	2, 2, 400, HBLTIN_LIST },	//			D4 h, documented in D5
	{ "deleteProp",		LB::b_deleteProp,	2, 2, 400, HBLTIN_LIST },	//			D4 h
	{ "duplicate",		LB::b_duplicateList,1, 2, 500, FBLTIN_LIST },	//				D5 f
	{ "findPos",		LB::b_findPos,		2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "findPosNear",	LB::b_findPosNear,	2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "getaProp",		LB::b_getaProp,		2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "getAt",			LB::b_getAt,		2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "getLast",		LB::b_getLast,		1, 1, 400, FBLTIN_LIST },	//			D4 f
	{ "getOne",			LB::b_getOne,		2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "getPos",			LB::b_getPos,		2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "getProp",		LB::b_getProp,		2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "getPropAt",		LB::b_getPropAt,	2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "list",			LB::b_list,			-1,0, 400, FBLTIN_LIST },	//			D4 f
	{ "propList",		LB::b_propList,		-1,0, 400, FBLTIN },	//			D4 f
	{ "listP",			LB::b_listP,		1, 1, 400, FBLTIN_LIST },	//			D4 f
	{ "max",			LB::b_max,			-1,0, 400, FBLTIN_LIST },	//			D4 f
	{ "min",			LB::b_min,			-1,0, 400, FBLTIN_LIST },	//			D4 f
	{ "setaProp",		LB::b_setaProp,		3, 3, 400, HBLTIN_LIST },	//			D4 h
	{ "setAt",			LB::b_setAt,		3, 3, 400, HBLTIN_LIST },	//			D4 h
	{ "setProp",		LB::b_setProp,		3, 3, 400, HBLTIN_LIST },	//			D4 h
	{ "sort",			LB::b_sort,			1, 1, 400, HBLTIN_LIST },	//			D4 h
	// Files
	{ "closeDA",	 	LB::b_closeDA, 		0, 0, 200, CBLTIN },	// D2 c
	{ "closeResFile",	LB::b_closeResFile,	0, 1, 200, CBLTIN },	// D2 c
	{ "closeXlib",		LB::b_closeXlib,	0, 1, 200, CBLTIN },	// D2 c
	{ "getNthFileNameInFolder",LB::b_getNthFileNameInFolder,2,2,400,FBLTIN }, //D4 f
	{ "open",			LB::b_open,			1, 2, 200, CBLTIN },	// D2 c
	{ "openDA",	 		LB::b_openDA, 		1, 1, 200, CBLTIN },	// D2 c
	{ "openResFile",	LB::b_openResFile,	1, 1, 200, CBLTIN },	// D2 c
	{ "openXlib",		LB::b_openXlib,		1, 1, 200, CBLTIN },	// D2 c
	{ "save",			LB::b_save,			1, 2, 500, CBLTIN },	//				D5 c
	{ "saveMovie",		LB::b_saveMovie,	0, 1, 400, CBLTIN },	//			D4 c
	{ "setCallBack",	LB::b_setCallBack,	2, 2, 200, CBLTIN },	// D2 c
	{ "showResFile",	LB::b_showResFile,	0, 1, 200, CBLTIN },	// D2 c
	{ "showXlib",		LB::b_showXlib,		0, 1, 200, CBLTIN },	// D2 c
	{ "xFactoryList",	LB::b_xFactoryList,	1, 1, 300, FBLTIN },	//		D3 f
	{ "xtra",			LB::b_xtra,			1, 1, 500, FBLTIN },	//				D5 f
	// Control
	{ "abort",			LB::b_abort,		0, 0, 400, CBLTIN },	//			D4 c
	{ "cancelIdleLoad",	LB::b_cancelIdleLoad,0,1, 500, CBLTIN },	//				D5 c
	{ "call",			LB::b_call,			-1,0, 600, HBLTIN },	// 					D6 c (also usable as function)
	{ "callAncestor",	LB::b_callAncestor,	-1,0, 600, HBLTIN },	// 					D6 c (also usable as function)
	{ "continue",		LB::b_continue,		0, 0, 200, CBLTIN },	// D2 c
	{ "dontPassEvent",	LB::b_dontPassEvent,0, 0, 200, CBLTIN },	// D2 c
	{ "delay",	 		LB::b_delay,		1, 1, 200, CBLTIN },	// D2 c
	{ "do",		 		LB::b_do,			1, 1, 200, CBLTIN },	// D2 c
	{ "finishIdleLoad",	LB::b_finishIdleLoad,0,1, 500, CBLTIN },	//				D5 c
	{ "go",		 		LB::b_go,			1, 2, 200, CBLTIN },	// D2 c
	{ "goLoop",			LB::b_goLoop,		0, 0, 1000, CBLTIN },	//						D10 c
	{ "goNext",			LB::b_goNext,		0, 0, 1000, CBLTIN },	//						D10 c
	{ "goPrevious",		LB::b_goPrevious,	0, 0, 1000, CBLTIN },	//						D10 c
	{ "halt",	 		LB::b_halt,			0, 0, 400, CBLTIN },	//			D4 c
	{ "idleLoadDone",	LB::b_idleLoadDone,	1, 1, 500, FBLTIN },	//				D5 f
	{ "nothing",		LB::b_nothing,		0, 0, 200, CBLTIN },	// D2 c
	{ "pass",			LB::b_pass,			0, 0, 400, CBLTIN },	//			D4 c
	{ "pause",			LB::b_pause,		0, 0, 200, CBLTIN },	// D2 c
	{ "play",			LB::b_play,			0, 2, 200, CBLTIN },	// D2 c
	{ "playAccel",		LB::b_playAccel,	-1,0, 200, CBLTIN },	// D2
		// play done												// D2
	{ "preLoad",		LB::b_preLoad,		-1,0, 300, CBLTIN },	//		D3.1 c
	{ "preLoadCast",	LB::b_preLoadCast,	-1,0, 300, CBLTIN },	//		D3.1 c
	{ "preLoadMember",	LB::b_preLoadCast,	-1,0, 500, CBLTIN },	//				D5 c
	{ "loadPolicyFile",	LB::b_loadPolicyFile,	1, 1, 1150, HBLTIN },	//						D11.5 c
	{ "preLoadMovie",	LB::b_preLoadMovie,	1, 3, 500, HBLTIN },	//				D5 c
	{ "quit",			LB::b_quit,			0, 0, 200, CBLTIN },	// D2 c
	{ "restart",		LB::b_restart,		0, 0, 200, CBLTIN },	// D2 c
	{ "return",			LB::b_return,		0, 1, 200, CBLTIN },	// D2 f
	{ "send",			LB::b_call,			-1,0, 400, HBLTIN },	//			D4 c, undocumented (also usable as function)
	{ "sendAncestor",	LB::b_callAncestor,	-1,0, 400, HBLTIN },	//			D4 c, undocumented (also usable as function)
	{ "shutDown",		LB::b_shutDown,		0, 0, 200, CBLTIN },	// D2 c
	{ "startTimer",		LB::b_startTimer,	0, 0, 200, CBLTIN },	// D2 c
	{ "stopEvent",		LB::b_stopEvent,	0, 0, 600, CBLTIN },	//						D6 c
		// when keyDown												// D2
		// when mouseDown											// D2
		// when mouseUp												// D2
		// when timeOut												// D2
	// Types
	{ "factory",		LB::b_factory,		1, 1, 300, FBLTIN },	//		D3
	{ "floatP",			LB::b_floatP,		1, 1, 300, FBLTIN },	//		D3
	{ "ilk",	 		LB::b_ilk,			1, 2, 400, HBLTIN },	//			D4 f
	{ "integerp",		LB::b_integerp,		1, 1, 200, FBLTIN },	// D2 f
	{ "objectp",		LB::b_objectp,		1, 1, 200, FBLTIN },	// D2 f
	{ "pictureP",		LB::b_pictureP,		1, 1, 400, FBLTIN },	//			D4 f
	{ "stringp",		LB::b_stringp,		1, 1, 200, FBLTIN },	// D2 f
	{ "symbolp",		LB::b_symbolp,		1, 1, 200, FBLTIN },	// D2 f
	{ "symbol",		LB::b_symbol,		1, 1, 600, FBLTIN },	//							D6 f
	{ "vectorP",		LB::b_vectorP,		1, 1, 850, FBLTIN },	//					D8.5 f, undocumented
	{ "voidP",			LB::b_voidP,		1, 1, 400, FBLTIN },	//			D4 f
	// Misc
	{ "alert",	 		LB::b_alert,		1, 1, 200, CBLTIN },	// D2 c
	{ "appMinimize",	LB::b_appMinimize,	-1,0, 850, CBLTIN },	//					D8.5 c
	{ "clearGlobals",	LB::b_clearGlobals,	0, 0, 300, CBLTIN },	//		D3.1 c
	{ "cursor",	 		LB::b_cursor,		1, 1, 200, CBLTIN },	// D2 c
	{ "framesToHMS",	LB::b_framesToHMS,	4, 4, 300, FBLTIN },	//		D3 f
	{ "HMStoFrames",	LB::b_HMStoFrames,	4, 4, 300, FBLTIN },	//		D3 f
	{ "param",	 		LB::b_param,		1, 1, 400, FBLTIN },	//			D4 f
	{ "printFrom",	 	LB::b_printFrom,	-1,0, 200, CBLTIN },	// D2 c
	{ "put",			LB::b_put,			-1,0, 200, CBLTIN },	// D2
		// set														// D2
	{ "setPref",		LB::b_setPref,		2, 2, 600, CBLTIN },	// 					D6 c
	{ "showGlobals",	LB::b_showGlobals,	0, 0, 200, CBLTIN },	// D2 c
	{ "showLocals",		LB::b_showLocals,	0, 0, 200, CBLTIN },	// D2 c
	// Score
	{ "constrainH",		LB::b_constrainH,	2, 2, 200, FBLTIN },	// D2 f
	{ "constrainV",		LB::b_constrainV,	2, 2, 200, FBLTIN },	// D2 f
	{ "copyToClipBoard",LB::b_copyToClipBoard,1,1,400, HBLTIN }, 	//			D4 c
	{ "duplicate",		LB::b_duplicate,	1, 2, 400, HBLTIN },	//			D4 c (also usable as function)
	{ "editableSprite",	LB::b_editableText,	0, 0, 200, CBLTIN },	// D2, undocumented
	{ "editableText",	LB::b_editableText,	0, 0, 200, CBLTIN },	// D2
	{ "erase",			LB::b_erase,		1, 1, 400, HBLTIN },	//			D4 c
	{ "findEmpty",		LB::b_findEmpty,	1, 2, 400, HBLTIN },	//			D4 f
		// go															// D2
	{ "importByteArrayInto",LB::b_importByteArrayInto,-1,0,1150,HBLTIN },	//									D11.5 c (also usable as function)
	{ "importFileInto",	LB::b_importFileInto,2,3, 400, HBLTIN },	//			D4 c (also usable as function)
	{ "installMenu",	LB::b_installMenu,	1, 1, 200, CBLTIN },	// D2 c
	{ "label",			LB::b_label,		1, 1, 200, FBLTIN },	// D2 f
	{ "marker",			LB::b_marker,		1, 1, 200, FBLTIN },	// D2 f
	{ "move",			LB::b_move,			1, 2, 400, HBLTIN },	//			D4 c
	{ "new",			LB::b_new,			1, 20, 500, FBLTIN },	//				D5 f
	{ "moveableSprite",	LB::b_moveableSprite,0, 0, 200, CBLTIN },	// D2, FIXME: the field in D4+
	{ "pasteClipBoardInto",LB::b_pasteClipBoardInto,1,1,400,HBLTIN },//			D4 c
	{ "puppetPalette",	LB::b_puppetPalette, -1,0, 200, CBLTIN },	// D2 c
	{ "puppetSound",	LB::b_puppetSound,	-1,0, 200, CBLTIN },	// D2 c
	{ "puppetSprite",	LB::b_puppetSprite,	-1,0, 200, CBLTIN },	// D2 c
	{ "puppetTempo",	LB::b_puppetTempo,	1, 1, 200, CBLTIN },	// D2 c
	{ "puppetTransition",LB::b_puppetTransition,-1,0,200, CBLTIN },	// D2 c
	{ "ramNeeded",		LB::b_ramNeeded,	2, 2, 300, FBLTIN },	//		D3.1 f
	{ "rollOver",		LB::b_rollOver,		0, 1, 200, FBLTIN },	// D2 f
	{ "recordFont",		FontXtra::b_recordFont,-1,0,700, HBLTIN },	//							D7 c (also usable as function)
	{ "sendAllSprites",	LB::b_sendAllSprites,-1,0,600, HBLTIN },	// 					D6 c (also usable as function)
	{ "sendSprite",		LB::b_sendSprite,	-1,0, 600, HBLTIN },	// 					D6 c (also usable as function)
	{ "spriteBox",		LB::b_spriteBox,	5, 5, 200, CBLTIN },	// D2 c
	{ "unLoad",			LB::b_unLoad,		0, 2, 300, CBLTIN },	//		D3.1 c
	{ "unLoadCast",		LB::b_unLoadCast,	0, 2, 300, CBLTIN },	//		D3.1 c
	{ "unLoadMember",	LB::b_unLoadCast,	0, 2, 500, CBLTIN },	//				D5 c
	{ "unLoadMovie",	LB::b_unLoadMovie,	1, 1, 500, HBLTIN },	//				D5 c
	{ "updateStage",	LB::b_updateStage,	0, 0, 200, CBLTIN },	// D2 c
	{ "vwColors",		LB::b_vwColors,		4, 4, 200, CBLTIN },	// VideoWorks II, see videoworks.cpp
	{ "vwDialogStyle",	LB::b_vwDialogStyle,2, 2, 200, CBLTIN },
	{ "vwDisplayCast",	LB::b_vwDisplayCast,1, 1, 200, CBLTIN },
	{ "vwDissolve",		LB::b_vwDissolve,	4, 4, 200, CBLTIN },
	{ "vwFade",			LB::b_vwFade,		7, 7, 200, CBLTIN },
	{ "vwFastDraw",		LB::b_vwFastDraw,	1, 1, 200, CBLTIN },
	{ "vwHideWindow",	LB::b_vwHideWindow,	0, 0, 200, CBLTIN },
	{ "vwLoadVars",		LB::b_vwLoadVars,	0, 0, 200, CBLTIN },
	{ "vwOpenDA",		LB::b_vwOpenDA,		1, 1, 200, CBLTIN },
	{ "vwPalette",		LB::b_vwPalette,	1, 1, 200, CBLTIN },
	{ "vwReturn",		LB::b_vwReturn,		1, 1, 200, CBLTIN },
	{ "vwSaveVars",		LB::b_vwSaveVars,	0, 0, 200, CBLTIN },
	{ "vwTransition",	LB::b_vwTransition,	3, 3, 200, CBLTIN },
	{ "vwVolume",		LB::b_vwVolume,		1, 1, 200, CBLTIN },
	{ "vwWindowStyle",	LB::b_vwWindowStyle,-1,0, 200, CBLTIN },
	{ "vwWindowTitle",	LB::b_vwWindowTitle,1, 1, 200, CBLTIN },
	{ "zoomBox",		LB::b_zoomBox,		-1,0, 200, CBLTIN },	// D2 c
	{"immediateSprite", LB::b_immediateSprite,-1,0,200,CBLTIN },	// D2 c
	// Score recording
	{ "clearFrame",		LB::b_clearFrame,	0, 0, 500, CBLTIN },	//				D5 c
	{ "deleteFrame",	LB::b_deleteFrame,	0, 0, 500, CBLTIN },	//				D5 c
	{ "duplicateFrame",	LB::b_duplicateFrame,0,0, 500, CBLTIN },	//				D5 c
	{ "insertFrame",	LB::b_insertFrame,	0, 0, 500, CBLTIN },	//				D5 c
	{ "updateFrame",	LB::b_updateFrame,	0, 0, 500, CBLTIN },	//				D5 c
	// Point
	{ "point",			LB::b_point,		2, 2, 400, FBLTIN },	//			D4 f
	// Rect
	{ "inflate",        LB::b_inflate,      2, 3, 400, FBLTIN },    //			D4 f
	{ "inside",			LB::b_inside,		2, 2, 400, HBLTIN },	//			D4 f
	{ "intersect",		LB::b_intersect,	2, 2, 400, HBLTIN },	//			D4 f
	{ "map",			LB::b_map,			3, 3, 400, HBLTIN },	//			D4 f
	{ "rect",			LB::b_rect,			2, 4, 400, FBLTIN },	//			D4 f
	{ "union",			LB::b_union,		2, 2, 400, HBLTIN },	//			D4 f
	// Sound
	{ "beep",	 		LB::b_beep,			0, 1, 200, CBLTIN },	// D2
	{ "isPastCuePoint",LB::b_isPastCuePoint,-1,0, 600, FBLTIN },	// 					D6 f
	{ "mci",	 		LB::b_mci,			1, 1, 300, CBLTIN },	//		D3.1 c
	{ "mciwait",		LB::b_mciwait,		1, 1, 300, CBLTIN },	//		D3.1 c
	{ "sound",			LB::b_sound,		2, 3, 300, CBLTIN },	//		D3 c
	{ "sound",			LingoSound::b_sound,	1, 1, 600, FBLTIN },	//					D6 f
	{ "soundBusy",		LB::b_soundBusy,	1, 1, 300, FBLTIN },	//		D3 f
	// Constants
	{ "backspace",		LB::b_backspace,	0, 0, 200, KBLTIN },	// D2 konstant
	{ "empty",			LB::b_empty,		0, 0, 200, KBLTIN },	// D2 k
	{ "enter",			LB::b_enter,		0, 0, 200, KBLTIN },	// D2 k
	{ "false",			LB::b_false,		0, 0, 200, KBLTIN },	// D2 k
	{ "quote",			LB::b_quote,		0, 0, 200, KBLTIN },	// D2 k
	{ "return",			LB::b_returnconst,	0, 0, 200, KBLTIN },	// D2 k
	{ "space",			LB::b_space,		0, 0, 600, FBLTIN },	//						D6 f
	{ "pi",				LB::b_pi,			0, 0, 650, KBLTIN },	//						D6.5 k
	{ "space",			LB::b_space,		0, 0, 600, KBLTIN },	//						D6 k
	{ "tab",			LB::b_tab,			0, 0, 200, KBLTIN },	// D2 k
	{ "true",			LB::b_true,			0, 0, 200, KBLTIN },	// D2 k
	{ "version",		LB::b_version,		0, 0, 300, KBLTIN },	//		D3 k
	// References
	{ "cast",			LB::b_member,			1, 2, 200, FBLTIN },	// D2 f, before D4 only as target of put
	{ "castLib",		LB::b_castLib,		1, 1, 500, FBLTIN },	//				D5 f
	{ "member",			LB::b_member,		1, 2, 500, FBLTIN },	//				D5 f
	{ "script",			LB::b_script,		1, 2, 400, FBLTIN },	//			D4 f
	{ "timeout",		LingoTimeout::b_timeout, -1, 0, 800, FBLTIN },	//						D8 f
	{ "sprite",			LB::b_sprite,		1, 1, 500, FBLTIN },	//				D5 f
	{ "channel",		LB::b_channel,		1, 1, 1000, FBLTIN },	//						D10 f
	{ "window",			LB::b_window,		-1, 0, 400, FBLTIN },	//			D4 f
	{ "windowPresent",	LB::b_windowPresent,1, 1, 500, FBLTIN },	//				D5 f
	// Field operations
	{ "charPosToLoc",	LB::b_charPosToLoc, 2, 2, 500, FBLTIN },	//				D5 f
	{ "lineHeight",		LB::b_lineHeight,   2, 2, 500, FBLTIN },	//				D5 f
	{ "linePosToLocV",	LB::b_linePosToLocV,2, 2, 500, FBLTIN },	//				D5 f
	{ "locToCharPos",	LB::b_locToCharPos, 2, 2, 500, FBLTIN },	//				D5 f
	{ "locVToLinePos",	LB::b_locVToLinePos,2, 2, 500, FBLTIN },	//				D5 f
	{ "keyPressed",		LB::b_keyPressed,	1, 1, 700, FBLTIN },	//						D7 f
	{ "pointInHyperlink", LB::b_pointInHyperlink, 2, 2, 700, FBLTIN },	//					D7 f
	{ "mapMemberToStage", LB::b_mapMemberToStage, 2, 2, 700, FBLTIN },	//					D7 f
	{ "mapStageToMember", LB::b_mapStageToMember, 2, 2, 700, FBLTIN },	//					D7 f
	{ "pointToChar",	LB::b_pointToChar,	2, 2, 700, FBLTIN },	//						D7 f
	{ "pointToItem",	LB::b_pointToItem,	2, 2, 700, FBLTIN },	//						D7 f
	{ "pointToLine",	LB::b_pointToLine,	2, 2, 700, FBLTIN },	//						D7 f
	{ "pointToParagraph", LB::b_pointToLine, 2, 2, 700, FBLTIN },	//						D7 f
	{ "pointToWord",	LB::b_pointToWord,	2, 2, 700, FBLTIN },	//						D7 f
	{ "scrollByLine",	LB::b_scrollByLine, 2, 2, 500, CBLTIN },	//				D5 c
	{ "scrollByPage",	LB::b_scrollByPage, 2, 2, 500, CBLTIN },	//				D5 c
	{ "delete",			LB::b_delete,		1, 1, 700, HBLTIN },	//						D7 h
	{ "setContents",	LB::b_setContents,	2, 2, 700, HBLTIN },	//						D7 h
	{ "setContentsAfter", LB::b_setContentsAfter, 2, 2, 700, HBLTIN },	//					D7 h
	{ "setContentsBefore", LB::b_setContentsBefore, 2, 2, 700, HBLTIN },	//				D7 h
	// Chunk operations
	{ "numberOfChars",	LB::b_numberofchars,1, 1, 300, FBLTIN },	//			D3 f
	{ "numberOfItems",	LB::b_numberofitems,1, 1, 300, FBLTIN },	//			D3 f
	{ "numberOfLines",	LB::b_numberoflines,1, 1, 300, FBLTIN },	//			D3 f
	{ "numberOfWords",	LB::b_numberofwords,1, 1, 300, FBLTIN },	//			D3 f
	// Digital video operations
	{ "trackCount",		LB::b_trackCount,	1, 1, 500, FBLTIN },	//				D5 f
	{ "trackStartTime",	LB::b_trackStartTime,2,2, 500, FBLTIN },	//				D5 f
	{ "trackStopTime",	LB::b_trackStopTime,2, 2, 500, FBLTIN },	//				D5 f
	{ "trackType",		LB::b_trackType,	2, 2, 500, FBLTIN },	//				D5 f
	{ "trackEnabled",	LB::b_trackEnabled,	2, 2, 500, FBLTIN },	//				D5 f
	{ "trackNextKeyTime",	LB::b_trackNextKeyTime,2,2, 500, FBLTIN },	//		D5 f
	{ "trackNextSampleTime",	LB::b_trackNextSampleTime,2,2, 500, FBLTIN },	//		D5 f
	{ "trackPreviousKeyTime",LB::b_trackPreviousKeyTime,2,2, 500, FBLTIN },	//		D5 f
	{ "trackPreviousSampleTime",LB::b_trackPreviousSampleTime,2,2, 500, FBLTIN },	//		D5 f
	{ "trackText",	LB::b_trackText,2,2, 500, FBLTIN },	//		D5 f
	{ "setTrackEnabled",LB::b_setTrackEnabled,	3, 3, 500, CBLTIN },	//				D5 f

	// Save session
	{ "beginRecording", LB::b_beginRecording,0, 1, 500, CBLTIN },	//				D5 c
	{ "endRecording",	LB::b_endRecording,	 0, 0, 500, CBLTIN },	//				D5 c

	// Shockwave
	{ "flushInputEvents", LB::b_flushInputEvents, 0, 0, 800, HBLTIN },	//						D8 f
	{ "mergeDisplayTemplate", LB::b_mergeDisplayTemplate, -1, 0, 1000, CBLTIN },	//			D10 c
	{ "externalParamCount", LB::b_externalParamCount, 0, 0, 600, FBLTIN }, //			D6 f
	{ "externalParamName",  LB::b_externalParamName, 1, 1, 600, FBLTIN },  // 			D6 f
	{ "externalParamValue", LB::b_externalParamValue, 1, 1, 600, FBLTIN },  // 			D6 f
	{ "frameReady", LB::b_frameReady, 0, 2, 600, FBLTIN }, 			//					D6 f
	{ "getPref", LB::b_getPref, 1, 1, 600, FBLTIN }, 				//					D6 f

	// ScummVM Asserts: Used for testing ScummVM's Lingo implementation
	{ "scummvmAssert",	LB::b_scummvmassert,1, 2, 200, HBLTIN },
	{ "scummvmAssertEqual",	LB::b_scummvmassertequal,2,3,200,HBLTIN },
	{ "scummvmNoFatalError", LB::b_scummvmNoFatalError,1,1,200,HBLTIN },

	// XCMD/XFCN (HyperCard), normally exposed
	{ "GetVolumes", LB::b_getVolumes, 0, 0, 400, FBLTIN },

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

/* These are related to Director Services API, used by Xtras
   to talk to Director. Unused in ScummVM. Leaving here for reference.

   Media Info:
   composite			//	D5
   editableMedia		//			D7
   image				//	D5
   palette				//	D5
   sound				//	D5
   score				//	D5
   scriptStyles			//		D6
   text					//	D5
   textSyles			//	D5

   Media Format:
   macColorTable		//	D5
   macGWorld			//	D5
   macPICT				//	D5
   macSnd				//	D5
   macTEStyles			//	D5
   moaHandle			//	D5
   moaPixels			//	D5
   moaSound				//	D5
   moaTEStyles			//	D5
   winDIB				//	D5
   winPALETTE			//	D5
   winPICT				//	D5
   winWAVE				//	D5

   Frame properties:
   palette				//	D5
   paletteFrames		//	D5
   paletteOverTime		//	D5
   paletteRef			//	D5
   paletteSpeed			//	D5
   paletteTransitionType//	D5
   script				//	D5
   tempo				//	D5
   transition			//	D5
   waitClick			//	D5
   waitDigitalVideo		//	D5
   waitSeconds			//	D5
   waitSound			//	D5

   Palette properties:
   fadeToBlack			//	D5
   fadeToWhite			//	D5
   normal				//	D5

   Sound properties:
   member				//	D5
   scoreColor			//	D5

   Sprite properties:
   member				//	D5
   scoreColor			//	D5
   script				//	D5
   scriptNum			//	D5
   size					//	D5
   loc					//	D5
   foreColor			//	D5
   color				//	D5
   backColor			//	D5
   bgColor				//			D7
   ink					//	D5
   trails				//	D5
   moveableSprite		//	D5
   editableText			//	D5
   blend				//	D5
   stretch				//	D5
   tweened				//		D6

   General properties:
   authorMode			//	D5
   folderName			//	D5
   maxMember			//	D5
   minMember			//	D5
   memberCount			//	D5
   modified				//	D5
   name					//	D5
   pathName				//	D5
   preloadMode			//				D8
   selectiomn			//	D5
   version				//	D5

   Movie properties:
   active3dRenderer		//				D8.5
   activeCast			//	D5
   activeCastLib		//	D5
   bgStageColor			//			D7
   castCount			//	D5
   createName			//	D5
   defaultColorDepth	//	D5
   defaultPalette		//	D5
   defaultStageRect		//	D5
   editShortcutsEnabled	//				D8
   enableFlashLingo		//				D8.5
   frame				//	D5
   instance				//	D5
   lastChannel			//			D7
   modified				//	D5
   modifyName			//	D5
   movieFileVersion		//				D8
   name					//	D5
   okToQueryKeyboard	//				D8.5
   pathName				//	D5
   playing				//	D5
   preferred3dRenderer	//				D8.5
   remapPalettes		//	D5
   scriptExecutionStyle	//					D10
   safePlayer			//		D6
   scoreSelection		//	D5
   stageColor			//	D5
   tempo				//	D5
   tempoScaleFactor		//			D7
   urlAdmin				//			D7
   version				//	D5

   Time Frame Prop:
   label				//	D5
   palette				//	D5
   script				//	D5
   tempo				//	D5
   transition			//	D5

   Host Info:
   appFileSpec			//	D5

   Types:
	bitmap
	button
	digitalVideo
	field
	filmLoop
	movie
	ole
	palette
	richText
	shape
	script
	sound
	transition
*/

static Common::String getVersionString() {
	int major = g_director->getVersion() / 100;
	int minor = (g_director->getVersion() / 10) % 10;
	int patch = g_director->getVersion() % 10;
	if (patch)
		return Common::String::format("%d.%d.%d", major, minor, patch);
	return Common::String::format("%d.%d", major, minor);
}

// Built-ins which later versions don't know any more
static const struct {
	const char *name;
	int removed;	// The first version without it
} removedBuiltins[] = {
	{ "closeDA",		700 },
	{ "mciwait",		400 },	// mci is still there
	{ "openDA",			700 },
	{ "playAccel",		400 },
	{ "setCallBack",	700 },
	{ "showResFile",	700 }	// openResFile and closeResFile are still known, see b_openResFile()
};

void Lingo::initBuiltIns() {
	// Every movie has this global, scripts only declare it
	exposeXObject("version", getVersionString());

	initBuiltIns(builtins);

	for (auto &it : removedBuiltins) {
		if (_vm->getVersion() >= it.removed) {
			_builtinCmds.erase(it.name);
			_builtinFuncs.erase(it.name);
		}
	}
}

void Lingo::initBuiltIns(const BuiltinProto protos[]) {
	for (const BuiltinProto *blt = protos; blt->name; blt++) {
		// The actions of older movies are run with the commands of Director 2
		if (blt->version > MAX<uint16>(_vm->getVersion(), 200))
			continue;

		Symbol sym;

		sym.name = new Common::String(blt->name);
		sym.type = blt->type;
		sym.nargs = blt->minArgs;
		sym.maxArgs = blt->maxArgs;

		sym.u.bltin = blt->func;

		switch (blt->type) {
		case CBLTIN:
			_builtinCmds[blt->name] = sym;
			break;
		case FBLTIN_LIST:
			_builtinListHandlers[blt->name] = sym; // fall-through
		case FBLTIN:
			_builtinFuncs[blt->name] = sym;
			break;
		case HBLTIN_LIST:
			_builtinListHandlers[blt->name] = sym; // fall-through
		case HBLTIN:
			_builtinCmds[blt->name] = sym;
			_builtinFuncs[blt->name] = sym;
			break;
		case KBLTIN:
			_builtinConsts[blt->name] = sym;
		default:
			break;
		}
	}
}

void Lingo::cleanupBuiltIns() {
	_builtinCmds.clear();
	_builtinFuncs.clear();
	_builtinConsts.clear();
}

void Lingo::cleanupBuiltIns(const BuiltinProto protos[]) {
	for (const BuiltinProto *blt = protos; blt->name; blt++) {
		switch (blt->type) {
		case CBLTIN:
			_builtinCmds.erase(blt->name);
			break;
		case FBLTIN:
			_builtinFuncs.erase(blt->name);
			break;
		case HBLTIN:
			_builtinCmds.erase(blt->name);
			_builtinFuncs.erase(blt->name);
			break;
		case KBLTIN:
			_builtinConsts.erase(blt->name);
		default:
			break;
		}
	}
}

void Lingo::printArgs(const char *funcname, int nargs, const char *prefix) {
	Common::String s;
	if (prefix)
		s += Common::String(prefix);

	s += Common::String(funcname);
	s += '(';

	for (int i = 0; i < nargs; i++) {
		Datum d = _state->stack[_state->stack.size() - nargs + i];

		s += d.asString(true);

		if (i != nargs - 1)
			s += ", ";
	}

	s += ")";

	debug(3, "%s", s.c_str());
}

void Lingo::convertVOIDtoString(int arg, int nargs) {
	if (_state->stack[_state->stack.size() - nargs + arg].type == VOID) {
		if (_state->stack[_state->stack.size() - nargs + arg].u.s != nullptr)
			g_lingo->_state->stack[_state->stack.size() - nargs + arg].type = STRING;
		else
			warning("Incorrect convertVOIDtoString for arg %d of %d", arg, nargs);
	}
}

void Lingo::dropStack(int nargs) {
	for (int i = 0; i < nargs; i++)
		pop();
}

void Lingo::drop(uint num) {
	if (num > _state->stack.size() - 1) {
		warning("Incorrect number of elements to drop from stack: %d > %d", num, _state->stack.size() - 1);
		return;
	}
	_state->stack.remove_at(_state->stack.size() - 1 - num);
}


///////////////////
// Math
///////////////////
void LB::b_abs(int nargs) {
	Datum d = g_lingo->pop();
	Datum res(0);

	if (d.type == INT)
		res = Datum(ABS(d.u.i));
	else if (d.type == FLOAT)
		res = Datum(ABS(d.u.f));

	g_lingo->push(res);
}

// Texts are not converted to numbers here
static double popNumber() {
	Datum d = g_lingo->pop();
	if (d.type != INT && d.type != FLOAT)
		g_lingo->lingoError("Number expected, not %s", d.type2str());
	return d.asFloat();
}

// Fractions are cut. False if an argument is not a number
static bool popBits(int nargs, uint32 *bits) {
	bool ok = true;
	for (int i = nargs - 1; i >= 0; i--) {
		Datum d = g_lingo->pop();
		if (d.type == FLOAT)
			bits[i] = Datum::floatToInt(d.u.f);
		else if (d.type == INT)
			bits[i] = d.u.i;
		else
			ok = false;
	}

	if (!ok) {
		g_lingo->lingoError("Integer expected");
		g_lingo->push(Datum());
	}

	return ok;
}

void LB::b_bitAnd(int nargs) {
	uint32 bits[2];
	if (popBits(2, bits))
		g_lingo->push(Datum((int)(bits[0] & bits[1])));
}

void LB::b_bitNot(int nargs) {
	uint32 bits[1];
	if (popBits(1, bits))
		g_lingo->push(Datum((int)~bits[0]));
}

void LB::b_bitOr(int nargs) {
	uint32 bits[2];
	if (popBits(2, bits))
		g_lingo->push(Datum((int)(bits[0] | bits[1])));
}

void LB::b_bitXor(int nargs) {
	uint32 bits[2];
	if (popBits(2, bits))
		g_lingo->push(Datum((int)(bits[0] ^ bits[1])));
}

void LB::b_atan(int nargs) {
	Datum res(atan(popNumber()));
	g_lingo->push(res);
}

void LB::b_cos(int nargs) {
	Datum res(cos(popNumber()));
	g_lingo->push(res);
}

void LB::b_exp(int nargs) {
	Datum res(exp(popNumber()));
	g_lingo->push(res);
}

void LB::b_float(int nargs) {
	Datum d = g_lingo->pop();
	Datum res;

	if (d.type == STRING) {
		Common::String src = d.asString();
		char *endPtr = nullptr;
		double result = strtod(src.c_str(), &endPtr);
		if (*endPtr == 0 && !src.empty()) {
			res = result;
		} else {
			// for some reason, float(str) will return str if it doesn't work
			res = d;
		}
	} else if (d.type == INT || d.type == FLOAT) {
		res = d.asFloat();
	} else {
		warning("b_float: Attempted to process invalid type %s, returning same value", d.type2str());
		res = d;
	}

	g_lingo->push(res);
}

// Also letters with accents and those of other scripts
bool LB::isSymbolChar(Common::u32char_type_t c) {
	if (c < 0x80)
		return Common::isAlnum(c) || c == '_' || (c == '.' && g_director->getVersion() < 700);
	if (c == 0x131 || c == 0x17d || c == 0x17e)	// The dotless i of the Mac, and Z with a caron, which are newer than the lists
		return g_director->getVersion() >= 1100;

	// These control characters count as letters as well
	if (c >= 0x82 && c <= 0x9f)
		return g_director->getVersion() >= 1100 && c != 0x8d && c != 0x8f && c != 0x90 && c != 0x9d;

	// Pi, Omega, fi, fl and the apple of the Mac
	if ((c == 0x3c0 || c == 0x3a9 || c == 0x2126 || c == 0xfb01 || c == 0xfb02 || c == 0xf8ff) &&
			g_director->getPlatform() == Common::kPlatformMacintosh && g_director->getVersion() < 1100)
		return false;
	// shortcut: all characters of other scripts count as letters, the accents without a letter and 0x2000 to 0x3040 are symbols
	return c >= 0xc0 && c != 0xd7 && c != 0xf7 && c != 0x192 && (c < 0x2b0 || c > 0x36f) && (c < 0x2000 || c > 0x3040);
}

// The next word as in a script: behind white space, a sign is a word on its own
static Common::U32String scanWord(const Common::U32String &text, uint &pos) {
	while (pos < text.size() && text[pos] <= ' ' && text[pos] != '\r')
		pos++;
	const uint start = pos;
	const uint32 first = start < text.size() ? text[start] : '\r';
	const uint32 second = start + 1 < text.size() ? text[start + 1] : 0;
	if (first == '\r' || (first == '-' && second == '-'))
		return Common::U32String();

	pos++;

	if (LB::isSymbolChar(first) || (first == '.' && Common::isDigit(second))) {
		for (; pos < text.size(); pos++) {
			const uint32 c = text[pos], last = text[pos - 1];
			const bool isDecimalPoint = c == '.' && !(pos + 1 < text.size() && text[pos + 1] == '.');
			const bool isExponent = (c == '-' || c == '+') && (last == 'e' || (last == 'E' && g_director->getVersion() < 1100));
			if (!LB::isSymbolChar(c) && !(Common::isDigit(first) && (isDecimalPoint || isExponent)))
				break;
		}
	} else if (first == '.' && second == '.') {
		pos++;
	}

	return text.substr(start, pos - start);
}

// Texts of digits, which can be too large
static int digitsToInt(const Common::U32String &digits, bool isNegative) {
	uint32 result = 0;
	for (uint i = 0; i < digits.size(); i++) {
		const uint32 digit = digits[i] - '0';
		if (g_director->getVersion() >= 1100 && result > (0x7fffffff - digit) / 10) {
			result = 0x7fffffff;
			break;
		}

		result = result * 10 + digit;
	}

	return (int)(isNegative ? 0 - result : result);
}

void LB::b_integer(int nargs) {
	Datum d = g_lingo->pop();
	Datum res;

	const ChannelObject *channel = d.type == OBJECT ? dynamic_cast<ChannelObject *>(d.u.obj) : nullptr;
	DateObject *date = d.type == OBJECT ? dynamic_cast<DateObject *>(d.u.obj) : nullptr;
	if (channel && g_director->getVersion() >= 700) {
		res = channel->_channelId;
	} else if (d.type == FLOAT) {
		if (g_director->getVersion() < 400) {
			if (g_director->getPlatform() == Common::kPlatformWindows)
				res = Datum::floatToInt(d.u.f + 0.5);	// Yes, +0.5 even for negative numbers
			else
				res = Datum::floatToInt(nearbyint(d.u.f));	// Halves go to the even number
		} else {
			res = Datum::floatToInt(round(d.u.f));
		}
	} else if (d.type == STRING) {
		const int version = g_director->getVersion();
		Common::U32String src(d.asString(), Common::kUtf8);
		if (!g_lingo->_romanLingo && version < 1100) {
			for (uint i = 0; i < src.size(); i++)
				src.setChar(foldFullWidth(src[i]), i);
		}

		if (version >= 850) {
			uint pos = 0;
			Common::U32String word = scanWord(src, pos);
			const bool isNegative = word == Common::U32String("-");
			if (isNegative)
				word = scanWord(src, pos);

			bool isNumber = !src.empty();
			for (uint i = 0; i < word.size(); i++)
				isNumber = isNumber && Common::isDigit(word[i]);
			if (isNumber)
				res = digitsToInt(word, isNegative);
		} else {
			const Common::String text = src.encode(Common::kUtf8);
			char *endPtr = nullptr;
			int result = (int)strtol(text.c_str(), &endPtr, 10);

			// The number can end before every character which is not a letter, a digit, an underscore or a full stop.
			// D4 does not know the letters with accents, and D4 for Windows does not take a hyphen
			const Common::U32String rest(endPtr, Common::kUtf8);
			const Common::u32char_type_t next = rest.empty() ? 0 : rest[0];
			const bool isLetter = next < 0x80 || version >= 500 ? LB::isSymbolChar(next) : false;
			const bool isHyphen = next == '-' && version < 500 && g_director->getPlatform() == Common::kPlatformWindows;
			if (endPtr != text.c_str() && !isLetter && !isHyphen && next != '.')
				res = result;
		}
	} else if (d.type == INT || d.isText()) {
		res = d.asInt();
	} else if (g_director->getVersion() < 700) {
		// Everything else has no number
	} else if (d.type == CASTREF) {
		res = d.u.cast->castLib * 0x10000 + d.u.cast->member;
	} else if (date) {
		res = date->getProp("year").asInt() * 10000 + date->getProp("month").asInt() * 100 + date->getProp("day").asInt();
	} else if (d.type != VOID && d.type != SYMBOL) {
		// Most other values give any number in the original
		res = d.asInt();
	}

	g_lingo->push(res);
}

void LB::b_log(int nargs) {
	Datum res(log(popNumber()));
	g_lingo->push(res);
}

void LB::b_pi(int nargs) {
	Datum res((double)M_PI);
	g_lingo->push(res);
}

void LB::b_power(int nargs) {
	double exponent = popNumber();
	double base = popNumber();
	double res = pow(base, exponent);
	const int version = g_director->getVersion();
	if (version < 600 && base == 0.0 && exponent == 0.0)
		res = NAN;
	if (version >= 500 && version < 600 && !(fabs(res) <= std::numeric_limits<double>::max()))
		res = 0.0;
	g_lingo->push(Datum(res));
}

void LB::b_random(int nargs) {
	for (; nargs > 2; nargs--)
		g_lingo->pop();
	int32 last = nargs == 2 ? g_lingo->pop().asInt() : 0;
	int32 first = g_lingo->pop().asInt();

	// Only a rising range is one. Without a positive number the result can be anything, also negative (but not in Director 4 to 6)
	if (nargs == 2 && first < last)
		g_lingo->push((int)(g_director->_rnd.getRandom((int32)((uint32)last - first + 1)) + (uint32)first));
	else if (first <= 0 && g_director->getVersion() < 400)
		g_lingo->push((int)g_director->_rnd.getRandom(0));
	else
		g_lingo->push((int)((uint32)g_director->_rnd.getRandom(first) + 1));
}

void LB::b_sin(int nargs) {
	Datum res(sin(popNumber()));
	g_lingo->push(res);
}

void LB::b_sqrt(int nargs) {
	Datum d = g_lingo->pop();
	Datum res;
	if (d.type == INT) {
		// integer input returns the sqrt rounded to the nearest int
		if (d.u.i >= 0)
			res = Datum((int)round(sqrt(d.u.i)));
		else if (g_director->getVersion() < 700)
			res = Datum(g_director->getVersion() < 400 ? (int)0x80000000 : g_director->getVersion() < 500 ? 0x7fffffff : 0);
		else
			res = Datum(sqrt(-1.0));
	} else if (d.type == FLOAT) {
		// float input returns float output
		const bool isZero = d.u.f < 0 && g_director->getVersion() >= 500 && g_director->getVersion() < 700;
		res = Datum(isZero ? 0.0 : sqrt(d.u.f));
	} else if (d.type == STRING) {
		// string input attempts to coerce to float, else crash
		Common::String src = d.asString();
		char *endPtr = nullptr;
		double result = strtod(src.c_str(), &endPtr);
		if (*endPtr == 0) {
			res = Datum(sqrt(result));
		} else {
			g_lingo->lingoError("b_sqrt: Invalid string");
		}
	} else if (d.type == VOID) {
		// void input returns float 0.0
		res = Datum(0.0);
	} else {
		g_lingo->lingoError("b_sqrt: Invalid type");
	}
	g_lingo->push(res);
}

void LB::b_tan(int nargs) {
	Datum res(tan(popNumber()));
	g_lingo->push(res);
}

void LB::b_void(int nargs) {
	g_lingo->pushVoid();
}

///////////////////
// String
///////////////////
void LB::b_chars(int nargs) {
	Datum d3 = g_lingo->pop();
	Datum d2 = g_lingo->pop();
	Datum s = g_lingo->pop();
	TYPECHECK(s, STRING);

	if (g_director->getVersion() < 400 && (d2.type == FLOAT || d3.type == FLOAT)) {
		warning("LB::b_chars: Called with a float in Director 2 and 3 mode. chars' can't handle floats");
		g_lingo->push(Datum(0));
		return;
	}

	if (g_director->getVersion() >= 400 && (d2.type == VOID || d3.type == VOID)) {
		g_lingo->lingoError("b_chars: Integer expected");
		g_lingo->push(Datum(""));
		return;
	}

	// D7 rounds everywhere else, but not here
	const bool cut = g_director->getVersion() >= 700 && g_director->getVersion() < 800;
	int to = cut ? (int)d3.asFloat() : d3.asInt();
	int from = cut ? (int)d2.asFloat() : d2.asInt();

	Common::U32String src = s.asString().decode(Common::kUtf8);

	int len = src.size();
	int f = MAX(0, MIN(len, from - 1));
	int t = MAX(0, MIN(len, to));

	Common::String res;
	if (f > t) {
		res = Common::String("");
	} else {
		res = src.substr(f, t - f).encode(Common::kUtf8);
	}

	g_lingo->push(res);
}

void LB::b_charToNum(int nargs) {
	Datum d = g_lingo->pop();
	TYPECHECK(d, STRING);

	Common::U32String str = d.asString().decode(Common::kUtf8);
	if (str.size() == 0) {
		g_lingo->push(0);
		return;
	}

	g_lingo->push(charToNum(str[0]));
}

void LB::b_length(int nargs) {
	Datum d = g_lingo->pop();
	if (d.type != STRING) {
		g_lingo->push(0);
		return;
	}

	Common::U32String src = d.asString().decode(Common::kUtf8);
	int res = src.size();

	// Counts the bytes, though all chunks consist of characters
	if (g_director->getVersion() < 500 && g_director->getLanguage() == Common::JA_JPN) {
		for (auto ch : src)
			res += charToNum(ch) > 0xFF && (charToNum(ch) & 0xFF);
	}

	g_lingo->push(res);
}

void LB::b_numToChar(int nargs) {
	Datum d = g_lingo->pop();
	if (g_director->getVersion() < 400) {
		TYPECHECK(d, INT);
	} else if (d.type != INT) {
		warning("BUILDBOT: b_numToChar: Unimplemented behaviour for arg of type %s", (d).type2str());
		return;
	}

	int num = d.asInt();
	g_lingo->push(numToChar(num));
}

void LB::b_offset(int nargs) {
	if (nargs == 3) {
		b_offsetRect(nargs);
		return;
	}

	const Datum d2 = g_lingo->pop();
	const Datum d1 = g_lingo->pop();
	const Common::String source = d2.asString();
	const Common::String target = d1.asString();

	// VideoWorks does not find an empty string
	if (!d1.isText() || !d2.isText() || (target.empty() && g_director->getVersion() < 200)) {
		g_lingo->push(Datum(0));
		return;
	}

	const size_t pos = target.empty() ? 0 : findString(source, target, false);
	if (pos == Common::U32String::npos) {
		g_lingo->push(Datum(0));
		return;
	}

	if (g_director->getVersion() >= 1100 || g_director->getLanguage() == Common::JA_JPN) {
		g_lingo->push(Datum((int)pos + 1));
		return;
	}

	// Counts the bytes
	Common::String before = source.decode(Common::kUtf8).substr(0, pos).encode(g_director->getPlatformEncoding());
	g_lingo->push(Datum((int)before.size() + 1));
}

void LB::b_string(int nargs) {
	Datum d = g_lingo->pop();
	// Objects have no text before D4
	Datum res(d.type == OBJECT && g_director->getVersion() < 400 ? Common::String() : d.asString());
	g_lingo->push(res);
}

void LB::b_value(int nargs) {
	Datum d = g_lingo->pop();
	if (d.type != STRING) {
		g_lingo->push(d);
		return;
	}

	Common::String expr = d.asString();
	expr.trim();
	if (expr.empty()) {
		g_lingo->push(Datum(0));
		return;
	}

	Common::String code = "return " + expr;
	// Compile the code to an anonymous function and call it
	ScriptContext *sc = g_lingo->_compiler->compileAnonymous(code, kLPPTrimGarbage | kLPPNeedOperands);
	if (!sc) {
		warning("b_value(): Failed to parse expression \"%s\", returning void", expr.c_str());

		if (debugChannelSet(-1, kDebugLingoStrict)) {
			error("Uncaught Lingo error");
		}

		// Only the first value is taken, but an operator needs both sides, and no malformed number follows
		if (g_lingo->_compiler->_missingOperand) {
			if (g_director->getVersion() < 400)
				g_lingo->lingoError("value(): Unrecognized expression: %s", expr.c_str());
			g_lingo->pushVoid();
			return;
		}

		uint length = expr[0] == '-' ? 1 : 0;
		while (length < expr.size() && (Common::isDigit(expr[length]) || expr[length] == '.'))
			length++;

		if (length && length + 1 < expr.size() && Common::isDigit(expr[length - 1]) && Common::isSpace(expr[length]) && Common::isAlnum(expr[length + 1])) {
			Datum number(expr.substr(0, length));
			g_lingo->push(expr.contains('.') && expr.findFirstOf('.') < length ? Datum(number.asFloat()) : Datum(number.asInt()));
			return;
		}

		g_lingo->pushVoid();
		return;
	}
	Symbol sym = sc->_eventHandlers[kEventGeneric];
	LC::call(sym, 0, true);
	if (g_director->getVersion() >= 600)
		g_lingo->_state->callstack.back()->ignoreErrors = true;
}

///////////////////
// Lists
///////////////////
// Values which can't be compared are ordered by their types
static int getSortRank(const Datum &d) {
	const bool isOld = g_director->getVersion() < 850;
	switch (d.type) {
	case STRING:
		return isOld ? 1 : 10;
	case VOID:
		return 2;
	case INT:
		return 4;
	case SYMBOL:
		return 8;
	case FLOAT:
		return 9;
	default: // lists and objects
		return isOld ? 6 : 3;
	}
}

// The order in sorted lists. Numbers are compared with strings and symbols as
// strings. Before D7, Director hangs with some lists of mixed types.
static int compareSortOrder(const Datum &d1, const Datum &d2) {
	const auto isPlain = [](const Datum &d) {
		return d.isNumeric() || d.type == STRING || d.type == SYMBOL;
	};

	if (isPlain(d1) && isPlain(d2)) {
		if (d1.type == SYMBOL && d2.type == SYMBOL)
			return LC::compareOrder(d1, d2);
		if (!d1.isNumeric() || !d2.isNumeric())
			return compareStringOrder(d1.asString(), d2.asString());

		const double f1 = d1.asFloat(), f2 = d2.asFloat();
		return f1 < f2 ? -1 : f1 > f2 ? 1 : 0;
	}

	const int rank1 = getSortRank(d1), rank2 = getSortRank(d2);
	if (rank1 != rank2)
		return rank1 < rank2 ? -1 : 1;
	if (d1.type == SPRITEREF && d2.type == SPRITEREF)
		return d1.u.i < d2.u.i ? -1 : d1.u.i > d2.u.i ? 1 : 0;

	return d1.type == VOID ? 0 : LC::compareOrder(d1, d2);
}

// The channel of a sprite, with its behaviors created
Channel *LB::getBehaviorChannel(const Datum &sprite) {
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	if (!score || sprite.u.i < 1 || sprite.u.i >= (int)score->_channels.size())
		return nullptr;

	Channel *channel = score->_channels[sprite.u.i];
	if (channel->_scriptInstanceList.isVoid() && channel->_sprite && !channel->_sprite->_behaviors.empty())
		score->createScriptInstances(score->getCurrentFrameNum());
	return channel;
}

// A sprite passes the list functions on to all of its behaviors, the last result which is not VOID counts
static bool callForBehaviors(void (*func)(int), int nargs) {
	const Datum sprite = g_lingo->peek(nargs - 1);
	if (sprite.type != SPRITEREF || g_director->getVersion() < 700)
		return false;

	const Channel *channel = LB::getBehaviorChannel(sprite);
	if (!channel || channel->getScriptInstances().empty())
		return false;

	const Common::Array<Datum> behaviors = channel->getScriptInstances();
	Common::Array<Datum> args;
	for (int i = 1; i < nargs; i++)
		args.push_back(g_lingo->pop());
	g_lingo->pop();

	const uint stackSize = g_lingo->_state->stack.size();
	bool hasResult = false;
	Datum result;
	for (auto &behavior : behaviors) {
		g_lingo->push(behavior);
		for (int i = args.size() - 1; i >= 0; i--)
			g_lingo->push(args[i]);
		func(nargs);

		if (g_lingo->_state->stack.size() > stackSize) {
			hasResult = true;
			const Datum res = g_lingo->pop();
			if (!res.isVoid())
				result = res;
		}

		if (g_lingo->_abort)
			break;
	}

	if (hasResult)
		g_lingo->push(result);

	return true;
}

static const Datum &sortKey(const Datum &d) { return d; }
static const Datum &sortKey(const PCell &cell) { return cell.p; }

// Where a value belongs in a sorted list: before the ones which are equal. The order of
// mixed types isn't always consistent, so the steps have to be the same as in Director.
template <class T>
static uint findSortedPos(const Common::Array<T> &arr, const Datum &value) {
	int low = 0, high = (int)arr.size() - 1;
	while (low <= high) {
		int middle = low + (high - low) / 2;
		const int order = compareSortOrder(value, sortKey(arr[middle]));
		if (order == 0) {
			while (middle > 0 && compareSortOrder(value, sortKey(arr[middle - 1])) == 0)
				middle--;
			return middle;
		}

		if (order > 0)
			low = middle + 1;
		else
			high = middle - 1;
	}

	return low;
}

template <class T>
static void bubbleSort(Common::Array<T> &arr, int first, int last) {
	for (int end = last; end > first; end--) {
		for (int i = first; i < end; i++) {
			if (compareSortOrder(sortKey(arr[i]), sortKey(arr[i + 1])) > 0)
				SWAP(arr[i], arr[i + 1]);
		}
	}
}

// Property lists, and all lists before D8.5
template <class T>
static void sortListOld(Common::Array<T> &arr, int first, int last) {
	const int size = last - first + 1;
	if (size < 10) {
		bubbleSort(arr, first, last);
		return;
	}

	const Datum pivot = sortKey(arr[first + size / 2]);
	int low = first, high = last;
	while (low <= high) {
		while (high >= first && compareSortOrder(sortKey(arr[high]), pivot) >= 0)
			high--;
		while (low <= last && compareSortOrder(sortKey(arr[low]), pivot) < 0)
			low++;
		if (low < high)
			SWAP(arr[low++], arr[high--]);
	}

	if (low == first) {
		// Nothing is less than the pivot, so it comes first
		while (low < last && compareSortOrder(sortKey(arr[low]), pivot) != 0)
			low++;
		SWAP(arr[first], arr[low]);
		sortListOld(arr, first + 1, last);
		return;
	}

	sortListOld(arr, first, low - 1);
	sortListOld(arr, high + 1, last);
}

// Not Common::sort(), so that equal values end up in the same order as in Director
static void sortList(Common::Array<Datum> &arr, int first, int last) {
	if (last - first <= 6) {
		bubbleSort(arr, first, last);
		return;
	}

	const int middle = (first + last) / 2;
	const Datum pivot = arr[middle];
	arr[middle] = arr[last];
	arr[last] = pivot;

	int low = first, high = last;
	while (low < high) {
		while (low < high && compareSortOrder(arr[low], pivot) <= 0)
			low++;
		while (low < high && compareSortOrder(pivot, arr[high]) <= 0)
			high--;
		if (low < high)
			SWAP(arr[low], arr[high]);
	}

	arr[last] = arr[high];
	arr[high] = pivot;
	sortList(arr, first, low - 1);
	sortList(arr, high + 1, last);
}

// The list can be the one with the behaviors of a sprite
static void updateBehaviorSpriteNums(const Datum &list, const Datum &value) {
	Movie *movie = g_director->getCurrentMovie();
	if (value.type == OBJECT && value.u.obj->getObjType() == kScriptObj && movie && movie->getScore())
		movie->getScore()->updateBehaviorSpriteNums(list);
}

void LB::b_add(int nargs) {
	Datum value = g_lingo->pop();
	Datum list = g_lingo->pop();

	TYPECHECK(list, ARRAY);
	if (!LingoFilter::prepareEntry(list, value) || !LingoAudioFilter::checkEntry(list, value))
		return;

	// If the list is sorted, keep the sort
	if (list.u.farr->_sorted) {
		list.u.farr->arr.insert_at(findSortedPos(list.u.farr->arr, value), value);
	} else {
		list.u.farr->arr.push_back(value);
		list.u.farr->_sorted = false;		// Drop the sorted flag
	}

	updateBehaviorSpriteNums(list, value);
}

void LB::b_addAt(int nargs) {
	Datum value = g_lingo->pop();
	Datum indexD = g_lingo->pop();
	Datum list = g_lingo->pop();

	TYPECHECK2(indexD, INT, FLOAT);
	int index = indexD.asInt();
	TYPECHECK(list, ARRAY);
	if (!LingoFilter::prepareEntry(list, value) || !LingoAudioFilter::checkEntry(list, value))
		return;

	int size = list.u.farr->arr.size();
	if (index < 1) {
		g_lingo->lingoError("%s: index out of bounds (%d of %d)", __FUNCTION__, index, size);
		return;
	}
	if (index > size) {
		for (int i = 0; i < index - size - 1; i++)
			list.u.farr->arr.push_back(Datum(0));
	}
	list.u.farr->arr.insert_at(index - 1, value);
	updateBehaviorSpriteNums(list, value);
}

static void addPropEntry(Datum &list, const Datum &prop, const Datum &value) {
	PCell cell = PCell(prop, value);

	if (list.u.parr->_sorted) {
		list.u.parr->arr.insert_at(findSortedPos(list.u.parr->arr, prop), cell);
	} else {
		list.u.parr->arr.push_back(cell);
	}
}

void LB::b_addProp(int nargs) {
	Datum value = g_lingo->pop();
	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();

	TYPECHECK(list, PARRAY);
	addPropEntry(list, prop, value);
}

void LB::b_append(int nargs) {
	Datum value = g_lingo->pop();
	Datum list = g_lingo->pop();

	TYPECHECK(list, ARRAY);
	if (!LingoFilter::prepareEntry(list, value) || !LingoAudioFilter::checkEntry(list, value))
		return;

	list.u.farr->arr.push_back(value);
	list.u.farr->_sorted = false;		// Drop the sorted flag
	updateBehaviorSpriteNums(list, value);
}

void LB::b_count(int nargs) {
	if (callForBehaviors(b_count, nargs))
		return;

	Datum list = g_lingo->pop();
	Datum result;
	result.type = INT;

	switch (list.type) {
	case ARRAY:
	case RECT:
	case POINT:
		result.u.i = list.u.farr->arr.size();
		break;
	case PARRAY:
		result.u.i = list.u.parr->arr.size();
		break;
	case OBJECT:
		result.u.i = list.u.obj->getPropCount();
		break;
	default:
		TYPECHECK3(list, ARRAY, PARRAY, OBJECT);
	}

	g_lingo->push(result);
}

void LB::b_deleteAll(int nargs) {
	Datum list = g_lingo->pop();
	TYPECHECK2(list, ARRAY, PARRAY);

	if (list.type == ARRAY)
		list.u.farr->arr.clear();
	else
		list.u.parr->arr.clear();
}

void LB::b_deleteAt(int nargs) {
	Datum indexD = g_lingo->pop();
	Datum list = g_lingo->pop();
	TYPECHECK2(indexD, INT, FLOAT);
	TYPECHECK2(list, ARRAY, PARRAY);
	int index = indexD.asInt();

	switch (list.type) {
	case ARRAY:
		ARRBOUNDSCHECK(index, list);
		list.u.farr->arr.remove_at(index - 1);
		break;
	case PARRAY:
		if (index < 1 || index > (int)list.u.parr->arr.size()) {
			g_lingo->lingoError("%s: index out of bounds (%d of %d)", __FUNCTION__, index, list.u.parr->arr.size());
			return;
		}
		list.u.parr->arr.remove_at(index - 1);
		break;
	default:
		break;
	}
}

void LB::b_deleteOne(int nargs) {
	Datum val = g_lingo->pop();
	Datum list = g_lingo->pop();
	TYPECHECK2(list, ARRAY, PARRAY);

	int index = 0;
	switch (list.type) {
	case ARRAY: {
		g_lingo->push(list);
		g_lingo->push(val);
		b_getPos(nargs);
		index = g_lingo->pop().asInt();

		if (index > 0) {
			list.u.farr->arr.remove_at(index - 1);
		}
		break;
	}
	case PARRAY: {
		index = LC::compareArrays(LC::eqDataStrict, list, val, true, true).u.i;
		if (index > 0) {
			list.u.parr->arr.remove_at(index - 1);
		}
		break;
	}
	default:
		break;
	}

	g_lingo->push(Datum(index > 0 ? 1 : 0));
}


void LB::b_deleteProp(int nargs) {
	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();
	TYPECHECK2(list, ARRAY, PARRAY);

	switch (list.type) {
	case ARRAY:
		g_lingo->push(list);
		g_lingo->push(prop);
		b_deleteAt(nargs);
		break;
	case PARRAY: {
		int index = LC::compareArrays(LC::eqDataStrict, list, prop, true).u.i;
		if (index > 0) {
			list.u.parr->arr.remove_at(index - 1);
		}

		g_lingo->push(Datum(index > 0 ? 1 : 0));
		break;
	}
	default:
		break;
	}
}


void LB::b_duplicateList(int nargs) {
	if (g_lingo->peek(nargs - 1).type == CASTREF) {
		b_duplicate(nargs);
		return;
	}

	g_lingo->dropStack(nargs - 1);
	Datum list = g_lingo->pop();
	if (list.type != ARRAY && list.type != PARRAY && list.type != POINT && list.type != RECT) {
		g_lingo->lingoError("duplicate: List expected, not %s", list.type2str());
		g_lingo->pushVoid();
		return;
	}

	g_lingo->push(list.clone());
}


void LB::b_findPos(int nargs) {
	// Since D7 it is getPos for linear lists. Before it takes an index and tells whether that exists
	if (g_director->getVersion() >= 700 && g_lingo->peek(1).isArray()) {
		b_getPos(nargs);
		return;
	}

	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();
	Datum d(g_lingo->getVoid());
	TYPECHECK2(list, ARRAY, PARRAY);

	if (list.type == ARRAY) {
		if (list.u.farr->_sorted) {
			int index = LC::compareArrays(LC::eqDataStrict, list, prop, true).u.i;
			if (index > 0)
				d = index;
			else
				d = 0;
		} else {
			if (prop.asInt() > 0 && prop.asInt() <= (int)list.u.farr->arr.size())
				d = prop.asInt();
			else
				d = 0;
		}
	} else {
		int index = LC::compareArrays(LC::eqDataStrict, list, prop, true).u.i;
		if (index > 0) {
			d = index;
		}
	}

	g_lingo->push(d);
}

void LB::b_findPosNear(int nargs) {
	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();
	Datum res;
	TYPECHECK2(list, PARRAY, ARRAY);

	// Sorted lists give the position where the value would be inserted.
	// Others need an exact match.
	if (list.type == PARRAY) {
		res = Datum((int)list.u.parr->arr.size() + 1); // Set it to the end of array by default
		int index = list.u.parr->_sorted ? findSortedPos(list.u.parr->arr, prop) + 1 : LC::compareArrays(LC::eqDataStrict, list, prop, true).u.i;
		if (index > 0) {
			res = index;
		}
	} else if (list.type == ARRAY) {
		if (!list.u.farr->_sorted) {
			if (g_director->getVersion() < 700)
				res = prop;	// Not a position, even if there is one
			else
				res = MAX(LC::compareArrays(LC::eqDataStrict, list, prop, true).u.i, 0);
		} else {
			uint index = findSortedPos(list.u.farr->arr, prop);
			// Director 4 gives the entry before that
			bool isBefore = g_director->getVersion() < 500 && (index == list.u.farr->arr.size() || LC::eqData(list.u.farr->arr[index], prop).u.i == 0);
			res = Datum((int)(isBefore ? index : index + 1));
		}
	}

	g_lingo->push(res);
}

static ScriptContext *getScript(const Datum &obj) {
	return obj.type == OBJECT && obj.u.obj->getObjType() == kScriptObj ? static_cast<ScriptContext *>(obj.u.obj) : nullptr;
}

// getAt, getProp, setAt and setProp reach the last ancestor of an instance,
// getaProp, setaProp, getPropAt and count only the instance itself
Datum LB::getLastAncestor(Datum obj) {
	for (int i = 0; i < 100; i++) {	// They could be a ring
		const ScriptContext *script = getScript(obj);
		if (!script)
			break;

		const Datum ancestor = script->getOwnProp("ancestor");
		if (!getScript(ancestor) && ancestor.type != ARRAY && ancestor.type != PARRAY)
			break;

		obj = ancestor;
	}

	return obj;
}

static AbstractObject *getGlobals(const Datum &obj) {
	return obj.type == OBJECT ? dynamic_cast<GlobalsObject *>(obj.u.obj) : nullptr;
}

// The name of the property for a symbol or a number, empty with an error
static Common::String getPropName(AbstractObject *object, const Datum &prop) {
	if (prop.isNumeric()) {
		const int index = prop.asInt();
		if (index > 0 && index <= (int)object->getPropCount())
			return object->getPropAt(index);

		g_lingo->lingoError("Index out of range");
	} else if (prop.type == SYMBOL || (prop.type == STRING && g_director->getVersion() >= 1000)) {
		return prop.asString();
	} else {
		g_lingo->lingoError("Symbol expected");
	}
	return Common::String();
}

void LB::b_getaProp(int nargs) {
	if (callForBehaviors(b_getaProp, nargs))
		return;

	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();

	switch (list.type) {
	case ARRAY:
		g_lingo->push(list);
		g_lingo->push(prop);
		b_getAt(nargs);
		break;
	case PARRAY: {
		Datum d;
		int index = LC::compareArrays(LC::eqDataStrict, list, prop, true).u.i;
		if (index > 0) {
			d = list.u.parr->arr[index - 1].v;
		}
		g_lingo->push(d);
		break;
	}
	case OBJECT:
		{
			Datum d;

			if (ScriptContext *script = getScript(list)) {
				g_lingo->push(script->getOwnProp(getPropName(script, prop)));
				return;
			}

			if (AbstractObject *globals = getGlobals(list)) {
				g_lingo->push(globals->getProp(getPropName(globals, prop)));
				return;
			}

			if (prop.type != SYMBOL) {
				g_lingo->lingoError("b_getaProp(): symbol expected");
				return;
			}
			if (list.u.obj->hasProp(*prop.u.s))
				d = list.u.obj->getProp(*prop.u.s);
			g_lingo->push(d);
		}
		break;
	default:
		TYPECHECK3(list, ARRAY, PARRAY, OBJECT);
		break;
	}
}

// Since D7 a property list also takes a property, list[#a] is compiled to it
static bool isPropIndex(const Datum &list, const Datum &index) {
	return g_director->getVersion() >= 700 && (list.type == PARRAY || (list.type == OBJECT && index.type == SYMBOL)) && !index.isNumeric();
}

void LB::b_getAt(int nargs) {
	if (callForBehaviors(b_getAt, nargs))
		return;

	Datum indexD = g_lingo->pop();
	if (getScript(g_lingo->peek(0))) {
		g_lingo->push(indexD);
		b_getProp(nargs);
		return;
	}

	if (getGlobals(g_lingo->peek(0)) || isPropIndex(g_lingo->peek(0), indexD)) {
		g_lingo->push(indexD);
		b_getaProp(nargs);
		return;
	}

	TYPECHECK2(indexD, INT, FLOAT);
	Datum list = g_lingo->pop();
	int index = indexD.asInt();

	switch (list.type) {
	case ARRAY:
	case POINT:
	case RECT:
		ARRBOUNDSCHECK(index, list);
		g_lingo->push(list.u.farr->arr[index - 1]);
		break;
	case PARRAY:
		ARRBOUNDSCHECK(index, list);
		g_lingo->push(list.u.parr->arr[index - 1].v);
		break;
	default:
		TYPECHECK4(list, ARRAY, PARRAY, POINT, RECT);
	}
}

void LB::b_getLast(int nargs) {
	Datum list = g_lingo->pop();
	switch (list.type) {
	case ARRAY:
		if (list.u.farr->arr.empty()) {
			g_lingo->pushVoid();
		} else {
			g_lingo->push(list.u.farr->arr.back());
		}
		break;
	case PARRAY:
		if (list.u.farr->arr.empty()) {
			g_lingo->pushVoid();
		} else {
			g_lingo->push(list.u.parr->arr.back().v);
		}
		break;
	default:
		TYPECHECK(list, ARRAY);
	}
}

void LB::b_getOne(int nargs) {
	Datum val = g_lingo->pop();
	Datum list = g_lingo->pop();

	switch (list.type) {
	case ARRAY:
		g_lingo->push(list);
		g_lingo->push(val);
		b_getPos(nargs);
		break;
	case PARRAY: {
		Datum d(0);
		int index = LC::compareArrays(LC::eqDataStrict, list, val, true, true).u.i;
		if (index > 0) {
			d = list.u.parr->arr[index - 1].p;
		}
		g_lingo->push(d);
		break;
	}
	default:
		TYPECHECK2(list, ARRAY, PARRAY);
	}
}

void LB::b_getPos(int nargs) {
	Datum val = g_lingo->pop();
	Datum list = g_lingo->pop();
	TYPECHECK2(list, ARRAY, PARRAY);

	switch (list.type) {
	case ARRAY: {
		Datum d(0);
		int index = LC::compareArrays(LC::eqDataStrict, list, val, true).u.i;
		if (index > 0) {
			d.u.i = index;
		}
		g_lingo->push(d);
		break;
	}
	case PARRAY: {
		Datum d(0);
		int index = LC::compareArrays(LC::eqDataStrict, list, val, true, true).u.i;
		if (index > 0) {
			d.u.i = index;
		}
		g_lingo->push(d);
		break;
	}
	default:
		break;
	}
}

void LB::b_getProp(int nargs) {
	if (callForBehaviors(b_getProp, nargs))
		return;

	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();

	if (getScript(list)) {
		g_lingo->push(getLastAncestor(list));
		g_lingo->push(prop);
		b_getaProp(nargs);
		return;
	}

	switch (list.type) {
	case ARRAY:
		if (g_director->getVersion() < 500) {
			// D4 allows getProp to be called on ARRAYs
			g_lingo->push(list);
			g_lingo->push(prop);
			b_getAt(nargs);
		} else {
			g_lingo->lingoError("BUILDBOT: b_getProp: Attempted to call on an ARRAY");
		}
		break;
	case PARRAY: {
		int index = LC::compareArrays(LC::eqDataStrict, list, prop, true).u.i;
		if (index > 0) {
			g_lingo->push(list.u.parr->arr[index - 1].v);
		} else {
			g_lingo->lingoError("BUILDBOT: b_getProp: Property %s not found", prop.asString().c_str());
		}
		break;
	}
	case OBJECT:
		{
			if (prop.type != SYMBOL) {
				g_lingo->lingoError("BUILDBOT: b_getProp(): symbol expected, got %s", prop.type2str());
				return;
			}
			Datum d;
			if (list.u.obj->hasProp(*prop.u.s))
				d = list.u.obj->getProp(*prop.u.s);
			g_lingo->push(d);
		}
		break;
	default:
		g_lingo->lingoError("BUILDBOT: b_getProp: list arg should be of type ARRAY, PARRAY, or OBJECT, not %s", list.type2str());
		break;
	}
}

void LB::b_getPropAt(int nargs) {
	if (callForBehaviors(b_getPropAt, nargs))
		return;

	Datum indexD = g_lingo->pop();
	Datum list = g_lingo->pop();
	TYPECHECK2(indexD, INT, FLOAT);
	int index = indexD.asInt();
	switch (list.type) {
	case PARRAY:
		{
			if ((index <= 0) || (index > (int)list.u.parr->arr.size())) {
				g_lingo->lingoError("b_getPropAt(): index out of range");
				return;
			}
			g_lingo->push(list.u.parr->arr[index - 1].p);
		}
		break;
	case OBJECT:
		{
			if ((index <= 0) || (index > (int)list.u.obj->getPropCount())) {
				g_lingo->lingoError("b_getPropAt(): index out of range");
				return;
			}
			Common::String key = list.u.obj->getPropAt(index);
			Datum result(key);
			result.type = SYMBOL;
			g_lingo->push(result);
		}
		break;
	default:
		TYPECHECK2(list, PARRAY, OBJECT);
		break;
	}

}

void LB::b_propList(int nargs) {
	if (nargs % 2) {
		g_lingo->dropStack(nargs);
		g_lingo->lingoError("Property or value missing");
		g_lingo->pushVoid();
		return;
	}

	Datum result;
	result.type = PARRAY;
	result.u.parr = new PArray;
	for (int i = nargs; i > 0; i -= 2)
		result.u.parr->arr.push_back(PCell(g_lingo->peek(i - 1), g_lingo->peek(i - 2)));
	g_lingo->dropStack(nargs);
	g_lingo->push(result);
}

void LB::b_list(int nargs) {
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray;

	for (int i = 0; i < nargs; i++)
		result.u.farr->arr.insert_at(0, g_lingo->pop());

	g_lingo->push(result);
}

void LB::b_listP(int nargs) {
	Datum list = g_lingo->pop();
	Datum d(0);
	if (list.type == ARRAY || list.type == PARRAY || list.type == POINT || list.type == RECT) {
		d.u.i = 1;
	}
	g_lingo->push(d);
}

// max() is with a sign of 1, min() with -1. They use the order of sorted lists (D6+).
static void pushExtreme(int nargs, int sign) {
	Common::Array<Datum> args;
	for (int i = 0; i < nargs; i++)
		args.insert_at(0, g_lingo->pop());

	// D8 and later ignore everything after a list. An empty one is only a value there
	const bool isOld = g_director->getVersion() < 800;
	if (args[0].type == ARRAY && (isOld ? nargs == 1 : !args[0].u.farr->arr.empty())) {
		const Common::Array<Datum> values = args[0].u.farr->arr;
		args = values;
	}

	if (args.empty()) {
		g_lingo->push(Datum(0));
		return;
	}

	Datum result = args[0];
	for (auto &it : args) {
		if (compareSortOrder(it, result) * sign > 0)
			result = it;
	}

	g_lingo->push(result);
}

void LB::b_max(int nargs) {
	if (nargs > 0 && g_director->getVersion() >= 600) {
		pushExtreme(nargs, 1);
		return;
	}

	Datum max;
	max.type = INT;
	max.u.i = 0;

	bool hasVoidQuirk = g_director->getVersion() < 500;

	Common::Array<Datum> testArr;

	if (nargs == 1) {
		Datum d = g_lingo->pop();
		if (d.type == ARRAY) {
			for (auto &it : d.u.farr->arr) {
				testArr.push_back(it);
			}
		} else {
			max = d;
		}
	} else if (nargs > 0) {
		for (int i = 0; i < nargs; i++) {
			Datum d = g_lingo->peek(nargs - i - 1);
			if (d.type == ARRAY) {
				warning("b_max: undefined behavior: array mixed with other args");
			}
			testArr.push_back(d);
		}
		g_lingo->dropStack(nargs);
	}

	if (!testArr.empty()) {
		// D4: if there is a VOID for the first arg of max, return VOID
		if (hasVoidQuirk && testArr[0].type == VOID) {
			g_lingo->pushVoid();
			return;
		}
		// The trick seems to be to compare each item in sequence.
		// D4: If we encounter a VOID, treat it as the smallest value possible.
		// D5+: If we encounter a string, and the current maximum is a VOID, it gets ignored.
		// D5+: If we encounter a VOID, and the current maximum is a STRING, set it to VOID.

		max = testArr[0];
		for (int i = 1; i < (int)testArr.size(); i++) {
			if (!hasVoidQuirk) {
				if ((max.type == VOID) && (testArr[i].type == STRING)) {
					continue;
				} else if ((testArr[i].type == VOID) && (max.type == STRING)) {
					max = Datum();
					continue;
				}
			}
			if (testArr[i] > max) {
				max = testArr[i];
			}
		}
	}

	g_lingo->push(max);
}

void LB::b_min(int nargs) {
	if (nargs > 0 && g_director->getVersion() >= 600) {
		pushExtreme(nargs, -1);
		return;
	}

	Datum min;
	min.type = INT;
	min.u.i = 0;

	bool hasVoidQuirk = g_director->getVersion() < 500;

	Common::Array<Datum> testArr;

	if (nargs == 1) {
		Datum d = g_lingo->pop();
		if (d.type == ARRAY) {
			for (auto &it : d.u.farr->arr) {
				testArr.push_back(it);
			}
		} else {
			min = d;
		}
	} else if (nargs > 0) {
		for (int i = 0; i < nargs; i++) {
			Datum d = g_lingo->peek(nargs - i - 1);
			if (d.type == ARRAY) {
				warning("b_min: undefined behavior: array mixed with other args");
			}
			testArr.push_back(d);
		}
		g_lingo->dropStack(nargs);
	}
	if (!testArr.empty()) {
		// D4: if there is a VOID for the last arg of min, return VOID
		if (hasVoidQuirk && testArr[testArr.size()-1].type == VOID) {
			g_lingo->pushVoid();
			return;
		}
		// The trick seems to be to compare each item in sequence.
		// If we encounter a VOID, and the current minimum is a number or a symbol, it gets converted to VOID.
		// If we encounter a VOID, and the current minimum is a string, we ignore it.
		// If the current minimum is VOID, and we encounter a string, the current minimum is set to the string.

		min = testArr[0];
		for (int i = 1; i < (int)testArr.size(); i++) {
			if (testArr[i].type == VOID) {
				if (min.type != STRING) {
					min = Datum();
				}
				continue;
			// D4: if the current minimum is VOID, set the next value as the new minimum
			// D5+: if the current minimum is VOID, and the next value is a string (coercable or not), set it as the new minimum
			} else if ((min.type == VOID) && (hasVoidQuirk || (testArr[i].type == STRING))) {
				min = testArr[i];
				continue;
			}
			if (testArr[i] < min) {
				min = testArr[i];
			}
		}
	}
	g_lingo->push(min);
}

void LB::b_setaProp(int nargs) {
	if (callForBehaviors(b_setaProp, nargs))
		return;

	Datum value = g_lingo->pop();
	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();

	switch (list.type) {
	case ARRAY:
		g_lingo->push(list);
		g_lingo->push(prop);
		g_lingo->push(value);
		b_setAt(nargs);
		break;
	case PARRAY: {
		int index = LC::compareArrays(LC::eqDataStrict, list, prop, true).u.i;
		if (index > 0) {
			list.u.parr->arr[index - 1] = PCell(prop, value);	// #a can replace "a"
		} else {
			addPropEntry(list, prop, value);
		}
		break;
	}
	case OBJECT:
		{
			if (ScriptContext *script = getScript(list)) {
				const Common::String name = getPropName(script, prop);
				if (!name.empty())
					script->addProp(name, value);
				return;
			}

			if (AbstractObject *globals = getGlobals(list)) {
				const Common::String name = getPropName(globals, prop);
				if (!name.empty())
					globals->setProp(name, value);
				return;
			}

			if (prop.type != SYMBOL) {
				g_lingo->lingoError("b_setaProp(): symbol expected");
				return;
			}
			list.u.obj->setProp(*prop.u.s, value);
		}
		break;
	default:
		TYPECHECK2(list, ARRAY, PARRAY);
	}
}

void LB::b_setAt(int nargs) {
	if (callForBehaviors(b_setAt, nargs))
		return;

	Datum value = g_lingo->pop();
	Datum indexD = g_lingo->pop();
	Datum list = g_lingo->pop();

	if (getScript(list)) {
		g_lingo->push(list);
		g_lingo->push(indexD);
		g_lingo->push(value);
		b_setProp(nargs);
		return;
	}

	if (getGlobals(list) || isPropIndex(list, indexD)) {
		g_lingo->push(list);
		g_lingo->push(indexD);
		g_lingo->push(value);
		b_setaProp(nargs);
		return;
	}

	TYPECHECK2(indexD, INT, FLOAT);
	TYPECHECK4(list, ARRAY, PARRAY, POINT, RECT);
	if (!LingoFilter::prepareEntry(list, value) || !LingoAudioFilter::checkEntry(list, value))
		return;

	int index = indexD.asInt();

	switch (list.type) {
	case ARRAY:
		if (index < 1) {
			g_lingo->lingoError("%s: index out of bounds (%d of %d)", __FUNCTION__, index, list.u.farr->arr.size());
			return;
		}
		if ((uint)index <= list.u.farr->arr.size()) {
			list.u.farr->arr[index - 1] = value;
		} else {
			int inserts = index - list.u.farr->arr.size();
			while (--inserts)
				list.u.farr->arr.push_back(Datum(0));
			list.u.farr->arr.push_back(value);
		}

		updateBehaviorSpriteNums(list, value);
		break;
	case PARRAY:
		ARRBOUNDSCHECK(index, list);
		list.u.parr->arr[index - 1].v = value;
		break;
	case POINT:
	case RECT:
		ARRBOUNDSCHECK(index, list);
		list.u.farr->arr[index-1] = value;
		break;
	default:
		break;
	}

	if (list.type != PARRAY && g_director->getVersion() >= 800)
		g_lingo->push(Datum(1));
}

void LB::b_setProp(int nargs) {
	if (callForBehaviors(b_setProp, nargs))
		return;

	Datum value = g_lingo->pop();
	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();

	if (getScript(list)) {
		g_lingo->push(getLastAncestor(list));
		g_lingo->push(prop);
		g_lingo->push(value);
		b_setaProp(nargs);
		return;
	}

	switch (list.type) {
	case PARRAY:
		{
			int index = LC::compareArrays(LC::eqDataStrict, list, prop, true).u.i;
			if (index > 0) {
				list.u.parr->arr[index - 1] = PCell(prop, value);
			} else {
				g_lingo->lingoError("b_setProp: Property not found");
			}
		}
		break;
	case OBJECT:
		{
			if (prop.type != SYMBOL) {
				g_lingo->lingoError("BUILDBOT: b_setProp(): symbol expected, got %s", prop.type2str());
				return;
			}
			// unlike the PARRAY case, OBJECT seems to create
			// new properties without throwing an error
			list.u.obj->setProp(*prop.u.s, value);
		}
		break;
	default:
		TYPECHECK2(list, PARRAY, OBJECT);
		break;
	}
}

void LB::b_sort(int nargs) {
	// in D4 manual, p266. linear list is sorted by values
	// property list is sorted alphabetically by properties
	// once the list is sorted, it maintains its sort order even when we add new variables using add command
	// see b_append to get more details.
	Datum list = g_lingo->pop();

	if (list.type == ARRAY) {
		if (list.u.farr->_sorted)
			return;

		if (g_director->getVersion() >= 850)
			sortList(list.u.farr->arr, 0, (int)list.u.farr->arr.size() - 1);
		else
			sortListOld(list.u.farr->arr, 0, (int)list.u.farr->arr.size() - 1);

		list.u.farr->_sorted = true;

	} else if (list.type == PARRAY) {
		if (list.u.parr->_sorted)
			return;
		sortListOld(list.u.parr->arr, 0, (int)list.u.parr->arr.size() - 1);
		list.u.parr->_sorted = true;

	} else {
		warning("LB::b_sort can not handle argument of type %s", list.type2str());
	}
}


///////////////////
// Files
///////////////////
// Resource files are for the Mac, up to Director 6. The commands are still known afterwards:
// an error in Director 7, without any effect since 8
static bool isRemovedResCommand(int nargs) {
	if (g_director->getVersion() < 700 && g_director->getPlatform() != Common::kPlatformWindows)
		return false;
	g_lingo->dropStack(nargs);
	if (g_director->getVersion() >= 700 && g_director->getVersion() < 800)
		g_lingo->lingoError("Use of unsupported Lingo command");
	return true;
}

void LB::b_closeDA(int nargs) {
	// Ours end by themselves
}

void LB::b_closeResFile(int nargs) {
	// closeResFile closes only resource files that were opened with openResFile.
	if (isRemovedResCommand(nargs))
		return;

	if (nargs == 0) { // Close all open resource files
		for (auto &it : g_director->_openResFiles)
			g_director->_allOpenResFiles.remove(it._key);

		g_director->_openResFiles.clear();
		return;
	}

	Datum d = g_lingo->pop();
	Common::Path resFileName(g_director->getCurrentWindow()->getCurrentPath() + d.asString(), g_director->_dirSeparator);

	if (g_director->_openResFiles.contains(resFileName)) {
		g_director->_openResFiles.erase(resFileName);

		g_director->_allOpenResFiles.remove(resFileName);
	}
}

void LB::b_closeXlib(int nargs) {
	if (nargs ==0) { // Close all Xlibs
		g_lingo->closeOpenXLibs();
		return;
	}

	Datum d = g_lingo->pop();
	Common::String xlibName = getFileName(d.asString());
	g_lingo->closeXLib(xlibName);
}

void LB::b_getNthFileNameInFolder(int nargs) {
	int fileNum = g_lingo->pop().asInt() - 1;
	Common::String pathRaw = g_lingo->pop().asString();
	if (pathRaw.empty()) {
		// If we receive a blank string as a path, it shouldn't match anything.
		g_lingo->push(Datum(""));
		return;
	}

	// getNthFileNameInFolder requires an absolute path as an input.
	// relative paths will not match anything.
	const Common::StringArray fileNameList = listFolder(pathRaw, Common::FSNode::kListAll);
	Datum r("");
	if ((uint)fileNum < fileNameList.size())
		r = Datum(fileNameList[fileNum]);

	g_lingo->push(r);
}

void LB::b_open(int nargs) {

	Datum ex = g_lingo->pop();
	Datum d;

	if (nargs == 2)
		d = g_lingo->pop();

	if (g_director->lingoOpenWrapper(g_director->getTargetName().c_str(), g_director->getPlatform(), ex.asString(), d.asString()))
		return;

	warning("LB::b_open(): Unsupported command open encountered -> The movie tried to open %s %s", ex.asString().c_str(), d.type != VOID ? d.asString().c_str() : "");

	if (!debugChannelSet(-1, kDebugFewFramesOnly) &&
		!(g_director->getGameGID() == GID_TEST || g_director->getGameGID() == GID_TESTALL)) {
		Common::U32String message = Common::String::format("Unsupported command open encountered -> The movie tried to execute open %s %s!", ex.asString().c_str(), d.type != VOID ? d.asString().c_str() : "");
		GUI::MessageDialog dialog(message);
		dialog.runModal();
	}
}

void LB::b_openDA(int nargs) {
	openDeskAccessory(g_lingo->pop().asString());
}

void LB::b_openResFile(int nargs) {
	if (isRemovedResCommand(nargs))
		return;
	Datum d = g_lingo->pop();
	Common::Path resPath(g_director->getCurrentWindow()->getCurrentPath() + d.asString(), g_director->_dirSeparator);

	if (!g_director->_allSeenResFiles.contains(resPath)) {
		Common::SharedPtr<Archive> arch(new MacArchive());
		if (arch->openFile(findPath(resPath))) {
			g_director->_openResFiles.setVal(resPath, arch);
			g_director->_allSeenResFiles.setVal(resPath, arch);
			g_director->addArchiveToOpenList(resPath);
		}
	}
}

void LB::b_openXlib(int nargs) {
	Common::String xlibName;

	Datum d = g_lingo->pop();

	Common::Path xlibPath = findXLibPath(d.asString(), true, false);
	if (g_director->getPlatform() == Common::kPlatformMacintosh) {
		// try opening the file as a Macintosh resource fork
		MacArchive *resFile = new MacArchive();
		if (resFile->openFile(xlibPath)) {
			static const uint32 kinds[] = { MKTAG('X', 'C', 'O', 'D'), MKTAG('X', 'C', 'M', 'D'), MKTAG('X', 'F', 'C', 'N') };
			const Common::String fileName = getFileName(d.asString());

			for (uint kind = 0; kind < ARRAYSIZE(kinds); kind++) {
				const Common::Array<uint32> ids = resFile->getResourceIDList(kinds[kind]);
				for (uint i = 0; i < ids.size(); i++) {
					xlibName = resFile->getResourceDetail(kinds[kind], ids[i]).name.c_str();

					// Some libraries are known by the name of their file
					if (!g_lingo->_xlibOpeners.contains(xlibName) && g_lingo->_xlibOpeners.contains(fileName))
						xlibName = fileName;
					g_lingo->openXLib(xlibName, kXObj, xlibPath);
				}
			}
			delete resFile;
			return;
		}
		delete resFile;
	}

	xlibName = getFileName(d.asString());

	// TODO: Figure out a nicer way of differentiating Xtras from XLibs on Mac
	if (xlibName.hasSuffixIgnoreCase(".x16") || xlibName.hasSuffixIgnoreCase(".x32")) {
		g_lingo->openXLib(xlibName, kXtraObj, xlibPath);
	} else {
		g_lingo->openXLib(xlibName, kXObj, xlibPath);
	}
}

void LB::b_save(int nargs) {
	Common::String filename;
	if (nargs > 1)
		filename = g_lingo->pop().asString();
	const Datum castLib = g_lingo->pop();

	Movie *movie = g_director->getCurrentMovie();
	Cast *cast = movie->getCasts()->getValOrDefault(castLib.type == CASTLIBREF ? castLib.u.i : castLib.asInt(), nullptr);
	if (!cast || !cast->_isExternal || !cast->getArchive()) {
		g_lingo->lingoError("save: %s is not an external cast library", castLib.asString(true).c_str());
		return;
	}

	cast->getArchive()->writeToFile(filename, movie, cast);
}

void LB::b_saveMovie(int nargs) {
	Common::String filename;
	if (nargs) {
		filename = g_lingo->pop().asString();
	}

	g_lingo->_theResult = Datum(g_director->getCurrentMovie()->save(filename) ? 0 : -1);
}

void LB::b_setCallBack(int nargs) {
	const Datum factory = g_lingo->pop();
	const Datum xcmd = g_lingo->pop();
	g_lingo->_xcmdCallBacks[xcmd.type == SYMBOL ? *xcmd.u.s : xcmd.asString()] = factory;
}

void LB::b_showResFile(int nargs) {
	if (nargs)
		g_lingo->pop();
	Common::String out;
	for (auto &it : g_director->_allOpenResFiles)
		out += it.toString(g_director->_dirSeparator) + "\n";
	g_debugger->debugLogFile(out, false);
}

void LB::b_showXlib(int nargs) {
	if (nargs)
		g_lingo->pop();
	Common::String out;
	for (auto &it : g_lingo->_openXLibs)
		out += it._key + "\n";
	g_debugger->debugLogFile(out, false);
}

void LB::b_xFactoryList(int nargs) {
	g_lingo->pop();
	Datum d("");

	for (auto &it : g_lingo->_openXLibs)
		*d.u.s += it._key + "\r";
	g_lingo->push(d);
}

void LB::b_xtra(int nargs) {
	Datum d = g_lingo->pop();
	if (d.type == INT) {
		int i = d.asInt() - 1; // Lingo index for XTRAs start at 1
		if (i >= 0 && (uint)i < g_lingo->_openXtraObjects.size()) {
			Datum var = g_lingo->_openXtraObjects[i];
			g_lingo->push(var);
			return;
		}
	} else {
		Common::String name = d.asString();

		// A movie can use every installed xtra, not only the ones it lists
		const Common::String libName = g_lingo->normalizeXLibName(name);
		if (g_lingo->_openXLibs.getValOrDefault(libName, kNoneObj) != kXtraObj && (g_lingo->_xlibTypes.getValOrDefault(libName, 0) & kXtraObj)) {
			g_lingo->_openXLibs.erase(libName);	// An XObject can have the same name
			g_lingo->openXLib(libName, kXtraObj, Common::Path());
		}

		for (uint i = 0; i < g_lingo->_openXtras.size(); i++) {
			if (name.equalsIgnoreCase(g_lingo->_openXtras[i])) {
				Datum var = g_lingo->_openXtraObjects[i];
				g_lingo->push(var);
				return;
			}
		}
	}
	g_lingo->lingoError("Xtra not found: %s", d.asString().c_str());
}

///////////////////
// Control
///////////////////
void LB::b_abort(int nargs) {
	g_lingo->_abort = true;
}

// Helper: call a handler, whose arguments are on the stack, and return its result.
static Datum callAndWait(const Symbol &sym, int nargs) {
	uint stackSize = g_lingo->_state->stack.size() - nargs;
	int frame = g_lingo->_state->callstack.size();
	LC::call(sym, nargs, true);
	g_lingo->execute(frame);
	// There is no result after an error
	return g_lingo->_state->stack.size() > stackSize ? g_lingo->pop() : Datum();
}

// Remembers where a builtin starts to call handlers. If one of them changes the frame, this script
// is frozen together with the handler. It goes on without the builtin, which then cannot take
// the return value of the handler from the stack, nor restore the currentSpriteNum.
class MessageCall {
public:
	MessageCall(bool allowRetVal) : _state(g_lingo->_state), _frame(_state->callstack.size()), _allowRetVal(allowRetVal),
		_spriteNum(g_director->getCurrentMovie() ? g_director->getCurrentMovie()->_currentSpriteNum : 0) {}
	~MessageCall() {
		if (_state != g_lingo->_state && _frame < _state->callstack.size()) {
			_state->callstack[_frame]->allowRetVal = _allowRetVal;
			_state->callstack[_frame]->retSpriteNum = _spriteNum;
		}
	}

private:
	LingoState *_state;
	uint _frame;
	bool _allowRetVal;
	uint _spriteNum;
};

// Helper: call a handler with "me" as its first argument, and extra args.
static Datum callMessageHandler(const Symbol &sym, const Datum &me, const Common::Array<Datum> &extraArgs) {
	g_lingo->push(me);
	for (int j = (int)extraArgs.size() - 1; j >= 0; j--)
		g_lingo->push(extraArgs[j]);
	return callAndWait(sym, 1 + (int)extraArgs.size());
}

// Helper: call a named handler on a single behavior instance with extra args.
// extraArgs is stored in reverse order (as popped from stack).
static Datum callBehaviorHandler(Datum &instance, const Common::String &msgName, const Common::Array<Datum> &extraArgs) {
	Symbol sym = instance.u.obj->getMethod(msgName);
	if (sym.type == VOIDSYM)
		return Datum();

	return callMessageHandler(sym, instance, extraArgs);
}

// Helper: call a handler for a message to sprites. Returns false if it passed the message on.
static Datum getNull() {
	Datum d;
	d.type = NULLVALUE;
	return d;
}

// The result of a message without a handler
static Datum getNoAnswer() {
	return g_director->getVersion() < 700 ? getNull() : Datum();
}

// The last answer counts. In movies before Director 7 a handler which returns nothing answers, too,
// unless it is one of a behavior (6.0 itself has no such exception, 6.0.2 and 6.5 do)
static void setAnswer(Datum &result, const Datum &answer, bool isBehavior) {
	if (!answer.isVoid() || (g_director->getVersion() < 700 && !isBehavior))
		result = answer;
}

static bool sendMessage(const Symbol &sym, const Datum &me, const Common::Array<Datum> &extraArgs, Datum &result, bool *stopped = nullptr) {
	// The event which is being processed has its own flags
	const bool passEvent = g_lingo->_passEvent;
	const bool passCalled = g_lingo->_passCalled;
	g_lingo->_passEvent = true;
	g_lingo->_passCalled = false;

	setAnswer(result, callMessageHandler(sym, me, extraArgs), me.type == OBJECT);
	const bool consumed = !g_lingo->_passCalled;
	if (stopped)
		*stopped = !g_lingo->_passEvent;

	g_lingo->_passEvent = passEvent;
	g_lingo->_passCalled = passCalled;
	return consumed;
}

// Helper: send a message to all behaviors of a sprite. Returns true if any of them handled it without "pass".
// The result of a handler which calls stopEvent counts for sendSprite, but not for a method of the sprite.
static bool sendToBehaviors(Movie *movie, Channel *channel, uint spriteNum, const Common::String &msgName, const Common::Array<Datum> &extraArgs, Datum &result, bool isMethod = false) {
	bool consumed = false;
	bool stopped = false;
	const uint savedSpriteNum = movie->_currentSpriteNum;
	const uint count = channel->getScriptInstances().size();

	// Before Director 7 the result of a method is that of the last behavior, even if it has none
	const bool isOnlyLast = isMethod && g_director->getVersion() < 700;

	// The handlers can change the list
	for (uint i = 0; i < count && i < channel->getScriptInstances().size() && !stopped; i++) {
		Datum instance = channel->getScriptInstances()[i];
		if (instance.type != OBJECT)
			continue;

		Symbol sym = instance.u.obj->getMethod(msgName);
		if (isOnlyLast)
			result = sym.type == VOIDSYM ? getNull() : Datum();
		if (sym.type == VOIDSYM)
			continue;

		movie->_currentSpriteNum = spriteNum;
		const Datum previous = result;
		consumed |= sendMessage(sym, instance, extraArgs, result, &stopped);
		if (stopped && isMethod)
			result = previous;
		movie->_currentSpriteNum = savedSpriteNum;
	}

	return consumed;
}

// Calls a handler of the behaviors as a method of their sprite. They come before
// movie scripts and builtins.
bool LB::callBehaviors(const Common::String &name, int nargs, bool allowRetVal) {
	const Datum sprite = g_lingo->peek(nargs - 1);
	Channel *channel = getBehaviorChannel(sprite);
	if (!channel || channel->getScriptInstances().empty())
		return false;

	// Off the stack before the call: it is another one after a handler which changes the frame
	Common::Array<Datum> extraArgs;
	for (int i = 0; i < nargs - 1; i++)
		extraArgs.push_back(g_lingo->pop());
	g_lingo->pop();

	const LingoState *state = g_lingo->_state;
	MessageCall messageCall(allowRetVal);
	Datum result;
	if (!sendToBehaviors(g_director->getCurrentMovie(), channel, sprite.u.i, name, extraArgs, result, true) && state == g_lingo->_state) {
		g_lingo->push(sprite);
		for (int i = nargs - 2; i >= 0; i--)
			g_lingo->push(extraArgs[i]);
		return false;
	}

	if (allowRetVal)
		g_lingo->push(result);
	return true;
}

// Helper: send a message to the script of the sprite's cast member.
static bool sendToCastScript(Movie *movie, const CastMemberID &memberId, const Common::String &msgName, const Common::Array<Datum> &extraArgs, Datum &result, const Datum &me = getNull()) {
	if (memberId.isNull())
		return false;
	ScriptContext *script = movie->getScriptContext(kCastScript, memberId);
	if (!script || !script->_functionHandlers.contains(msgName))
		return false;
	return sendMessage(script->_functionHandlers[msgName], me, extraArgs, result);
}

// sprite.setScriptList([[member, settings], ...]) changes the behaviors in the score
static Datum setSpriteScriptList(const Datum &sprite, const Datum &list) {
	Score *score = g_director->getCurrentMovie()->getScore();
	if (sprite.u.i < 1 || sprite.u.i >= (int)score->_channels.size()) {
		g_lingo->lingoError("Sprite %d does not exist", sprite.u.i);
		return Datum();
	}

	if (score->isRecording()) {
		g_lingo->lingoError("Operation disabled");
		return Datum(0);
	}

	Common::Array<BehaviorElement> behaviors;
	const uint count = list.type == ARRAY ? list.u.farr->arr.size() : 0;
	for (uint i = 0; i < count; i++) {
		const Datum &entry = list.u.farr->arr[i];
		if (entry.type != ARRAY || entry.u.farr->arr.size() != 2 || !entry.u.farr->arr[0].isCastRef()) {
			g_lingo->lingoError("Incorrect behavior initializer");
			return Datum(0);
		}

		BehaviorElement behavior;
		behavior.memberID = entry.u.farr->arr[0].asMemberID();
		if (entry.u.farr->arr[1].type == STRING) {
			behavior.initializerIndex = BehaviorElement::kNewInitializer;
			behavior.initializerParams = entry.u.farr->arr[1].asString();
		}

		behaviors.push_back(behavior);
	}

	score->setSpriteBehaviors(sprite.u.i, behaviors);

	return Datum(1);
}

// The functions which sprites have themselves
bool LB::callSpriteFunction(const Common::String &name, int nargs, bool allowRetVal) {
	if (nargs != 2)
		return false;

	if (name.equalsIgnoreCase("intersects")) {
		LC::c_intersects();
	} else if (name.equalsIgnoreCase("within")) {
		LC::c_within();
	} else if (name.equalsIgnoreCase("setScriptList")) {
		const Datum list = g_lingo->pop();
		const Datum sprite = g_lingo->pop();
		g_lingo->push(setSpriteScriptList(sprite, list));
	} else {
		return false;
	}

	if (!allowRetVal)
		g_lingo->pop();
	return true;
}

// Helper: send a message, which no sprite has handled, to the frame script, and then
// to the movie scripts. Behaviors of other sprites do not get it.
static void sendToFrameAndMovie(Movie *movie, const Common::String &msgName, const Common::Array<Datum> &extraArgs, Datum &result, const Datum &me = getNull()) {
	Datum frameScript = movie->getScore()->_scriptChannelScriptInstance;
	if (frameScript.type == OBJECT && frameScript.u.obj->getMethod(msgName).type != VOIDSYM) {
		setAnswer(result, callBehaviorHandler(frameScript, msgName, extraArgs), true);
		return;
	}

	Symbol sym = movie->getMovieScriptHandler(msgName);
	if (sym.type != VOIDSYM)
		setAnswer(result, callMessageHandler(sym, me, extraArgs), false);
}

void LB::sendXtraMessage(int spriteId, const CastMemberID &memberId, const Common::String &name, const Common::Array<Datum> &args) {
	Movie *movie = g_director->getCurrentMovie();
	Channel *channel = spriteId > 0 ? movie->getScore()->getChannelById(spriteId) : nullptr;
	Common::Array<Datum> extraArgs;
	for (int i = (int)args.size() - 1; i >= 0; i--)
		extraArgs.push_back(args[i]);
	Datum me(spriteId);
	me.type = SPRITEREF;

	MessageCall messageCall(false);
	Datum result;
	if (!(channel && sendToBehaviors(movie, channel, spriteId, name, extraArgs, result)) && !sendToCastScript(movie, memberId, name, extraArgs, result, me))
		sendToFrameAndMovie(movie, name, extraArgs, result, me);
}

// The handler of an object, or for callAncestor the one of its ancestors
static Symbol getMessageHandler(AbstractObject *object, const Common::String &msgName, bool ancestor) {
	if (!ancestor)
		return object->getMethod(msgName);

	// A handler which was called by callAncestor goes on with the ancestor of its own script since Director 7
	const Datum &running = g_lingo->_state->me;
	if (g_director->getVersion() >= 700 && running.type == OBJECT && running.u.obj->getObjType() == kScriptObj &&
			static_cast<ScriptContext *>(running.u.obj)->_functionHandlers.contains(msgName))
		object = running.u.obj;
	return object->getObjType() == kScriptObj ? static_cast<ScriptContext *>(object)->getAncestorMethod(msgName) : Symbol();
}

static bool isObject(const Datum &d) {
	return d.type == OBJECT || d.type == SPRITEREF || d.type == CASTREF || d.type == CASTLIBREF || d.isArray() || d.type == PARRAY;
}

static void callObjects(int nargs, bool ancestor) {
	bool allowRetVal = g_lingo->pop().asInt() != 0;
	if (nargs < 2) {
		g_lingo->lingoError(nargs ? "Two parameters expected" : "One parameter expected");
		g_lingo->dropStack(nargs);
		if (allowRetVal)
			g_lingo->pushVoid();
		return;
	}

	int numExtraArgs = nargs - 2;
	Common::Array<Datum> extraArgs;
	for (int i = 0; i < numExtraArgs; i++)
		extraArgs.push_back(g_lingo->pop());

	Datum script = g_lingo->pop();
	Datum message = g_lingo->pop();
	Common::String msgName = message.asString();

	// Methods of other objects than scripts
	const bool hasMethods = g_director->getVersion() >= 700;
	const char *error = nullptr;
	bool isSingle = false;
	if (message.type != SYMBOL && (message.type != STRING || g_director->getVersion() < 1000))
		error = "Symbol expected";
	else if (script.type != OBJECT && script.type != ARRAY && script.type != PARRAY && !(hasMethods && isObject(script)))
		error = "Object expected";

	// The handlers can change the list
	Common::Array<Datum> targets;
	if (script.isArray()) {
		targets = script.u.farr->arr;
	} else if (script.type == PARRAY && g_director->getVersion() >= 800) {
		for (auto &it : script.u.parr->arr)
			targets.push_back(it.v);
	} else if (script.type == OBJECT && getMessageHandler(script.u.obj, msgName, ancestor).type != VOIDSYM) {
		targets.push_back(script);
	} else if (!error && hasMethods && !ancestor) {
		targets.push_back(script);
		isSingle = true;
	} else if (!error) {
		error = "Handler not defined";
	}

	if (error) {
		g_lingo->lingoError("%s", error);
		if (allowRetVal)
			g_lingo->pushVoid();
		return;
	}

	MessageCall messageCall(allowRetVal);
	Datum result = getNull();
	for (auto &target : targets) {
		if (target.type != OBJECT || getMessageHandler(target.u.obj, msgName, ancestor).type == VOIDSYM) {
			if (!hasMethods || ancestor || !isObject(target))
				continue;

			g_lingo->push(target);
			for (int i = numExtraArgs - 1; i >= 0; i--)
				g_lingo->push(extraArgs[i]);

			if (LC::callOwnMethod(msgName, numExtraArgs + 1, true)) {
				result = g_lingo->pop();
			} else {
				g_lingo->dropStack(numExtraArgs + 1);
				if (isSingle)
					g_lingo->lingoError("Handler not defined");
			}

			continue;
		}

		// A script makes an instance, which is the object
		if (!ancestor && (msgName.equalsIgnoreCase("new") || msgName.equalsIgnoreCase("birth")) &&
				target.u.obj->getObjType() == kScriptObj && target.u.obj->getInheritanceLevel() == 1)
			target = Datum(target.u.obj->clone());

		const Symbol sym = getMessageHandler(target.u.obj, msgName, ancestor);
		result = callMessageHandler(sym, target, extraArgs);
	}

	if (allowRetVal)
		g_lingo->push(result);
	else if (!result.isVoid() && (result.type != NULLVALUE || g_director->getVersion() < 700))
		g_lingo->_theResult = result;
}

void LB::b_call(int nargs) {
	callObjects(nargs, false);
}

void LB::b_callAncestor(int nargs) {
	callObjects(nargs, true);
}

void LB::b_cancelIdleLoad(int nargs) {
	// Nothing is loaded later
	g_lingo->dropStack(nargs);
	g_lingo->_theResult = Datum(0);
}

void LB::b_continue(int nargs) {
	g_director->getCurrentWindow()->_playbackPaused = false;
}

void LB::b_dontPassEvent(int nargs) {
	g_lingo->_passEvent = false;
}

void LB::b_nothing(int nargs) {
	// Noop
}

void LB::b_delay(int nargs) {
	Datum d = g_lingo->pop();
	g_director->getCurrentMovie()->getScore()->setDelay(d.asInt());
}

void LB::b_do(int nargs) {
	Common::String code = g_lingo->pop().asString();

	if (code.empty())
		return;

	uint32 flags = 0;
	flags |= g_director->getVersion() < 400 ? kLPPTrimGarbage : 0;

	ScriptContext *sc = g_lingo->_compiler->compileAnonymous(code, flags);
	if (!sc) {
		if (g_lingo->_alertHook.type == OBJECT) {
			g_lingo->lingoError("Syntax error: %s", code.c_str());
			return;
		}

		warning("b_do(): compilation failed, ignoring");

		if (debugChannelSet(-1, kDebugLingoStrict)) {
			error("Uncaught Lingo error");
		}

		return;
	} else if (!sc->_eventHandlers.contains(kEventGeneric)) {
		warning("b_do(): compiled code did not return handler, ignoring");
		return;
	}
	Symbol sym = sc->_eventHandlers[kEventGeneric];

	// Check if we have anything to execute
	if (sym.type == VOIDSYM)
		return;

	LC::call(sym, 0, false);
}

void LB::b_finishIdleLoad(int nargs) {
	// Nothing is loaded later
	g_lingo->dropStack(nargs);
	g_lingo->_theResult = Datum(0);
}

void LB::b_go(int nargs) {
	// Builtin function for go as used by the Director bytecode engine.
	//
	// Accepted arguments:
	// "loop"
	// "next"
	// "previous"
	// (STRING|INT) frame
	// STRING movie, (STRING|INT) frame

	if (nargs >= 1 && nargs <= 2) {
		Datum firstArg = g_lingo->pop();
		nargs -= 1;
		bool callSpecial = false;

		if (firstArg.type == SYMBOL) {
			if (*firstArg.u.s == "loop") {
				g_lingo->func_gotoloop();
				callSpecial = true;
			} else if (*firstArg.u.s == "next") {
				g_lingo->func_gotonext();
				callSpecial = true;
			} else if (*firstArg.u.s == "previous") {
				g_lingo->func_gotoprevious();
				callSpecial = true;
			}
		}

		if (!callSpecial) {
			Datum movie;
			Datum frame;

			if (nargs > 0 && firstArg.type == STRING) {
				movie = firstArg;
				TYPECHECK(movie, STRING);

				frame = g_lingo->pop();
				nargs -= 1;
			// Even if there's more than one argument, if the first
			// arg is an int, Director discards the remainder and
			// treats it as the frame.
			} else if (nargs > 0 && firstArg.type == INT) {
				frame = g_lingo->pop();
				nargs -= 1;
			} else {
				frame = firstArg;
			}

			if (frame.type != STRING && frame.type != INT) {
				warning("b_go: frame arg should be of type STRING or INT, not %s", frame.type2str());
			}

			// "go" replaces the return point of an earlier "play done"
			g_lingo->_state->playReturn = MovieReference();
			g_lingo->func_goto(frame, movie, true);
		}

		if (nargs > 0) {
			warning("b_go: ignoring %d extra args", nargs);
			g_lingo->dropStack(nargs);
		}

	} else {
		warning("b_go: expected 1 or 2 args, not %d", nargs);
		g_lingo->dropStack(nargs);
	}
}

void LB::b_goLoop(int nargs) {
	g_lingo->func_gotoloop();
}

void LB::b_goNext(int nargs) {
	g_lingo->func_gotonext();
}

void LB::b_goPrevious(int nargs) {
	g_lingo->func_gotoprevious();
}

void LB::b_halt(int nargs) {
	warning("Movie halted");

	// In another window it only stops the movie of this window
	if (g_director->getCurrentWindow() != g_director->getStage()) {
		g_director->getCurrentMovie()->getScore()->_playState = kPlayStopped;
		g_lingo->pushVoid();
		return;
	}

	b_quit(nargs);
}

void LB::b_idleLoadDone(int nargs) {
	g_lingo->dropStack(nargs);
	Datum res(1);
	g_lingo->push(res);
}

void LB::b_pass(int nargs) {
	g_lingo->_passEvent = true;
	g_lingo->_passCalled = true;

	// Director's `pass` stops the current handler
	g_lingo->_abort = true;
}

void LB::b_pause(int nargs) {
	g_director->getCurrentWindow()->_playbackPaused = true;
}

void LB::b_play(int nargs) {
	// Builtin function for play as used by the Director bytecode engine.
	//
	// Accepted arguments:
	// 0  									# "play done"
	// (STRING|INT) frame
	// STRING movie, (STRING|INT) frame

	Datum movie;
	Datum frame;

	switch (nargs) {
	case 2:
		movie = g_lingo->pop();
		// fall through
	case 1:
		frame = g_lingo->pop();
		if (!(frame.type == INT && frame.u.i == 0 && nargs == 1))
			break;
		// fall through
	case 0:
		frame.type = SYMBOL;
		frame.u.s = new Common::String("done");
		break;
	default:
		warning("b_play: expected 0, 1 or 2 args, not %d", nargs);
		g_lingo->dropStack(nargs);

		return;
	}

	g_lingo->func_play(frame, movie);
}

void LB::b_playAccel(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	if (args.empty())
		return;

	AcceleratorOptions options;
	for (int i = 1; i < nargs; i++) {
		const Common::String option = args[i].asString();
		const int count = option.equalsIgnoreCase("repeat") || option.equalsIgnoreCase("tempo") ? 1 : option.equalsIgnoreCase("playRect") ? 4 : 0;
		if (i + count >= nargs) {
			warning("b_playAccel: '%s' needs %d numbers", option.c_str(), count);
			return;
		}

		if (option.equalsIgnoreCase("repeat")) {
			options.repeats = args[i + 1].asInt();
		} else if (option.equalsIgnoreCase("tempo")) {
			options.tempo = args[i + 1].asInt();
		} else if (option.equalsIgnoreCase("playRect")) {
			const int left = args[i + 1].asInt(), top = args[i + 2].asInt();
			options.hasRect = true;
			options.rect = Common::Rect(left, top, MAX(left, args[i + 3].asInt()), MAX(top, args[i + 4].asInt()));
		} else if (option.equalsIgnoreCase("click")) {
			options.stopsOnClick = true;
			options.dropsEvents = false;
		} else if (option.equalsIgnoreCase("clickStop")) {
			options.stopsOnClick = options.dropsEvents = true;
		} else if (option.equalsIgnoreCase("loop")) {
			options.isEndless = true;
		} else if (option.equalsIgnoreCase("noSound")) {
			options.hasSound = false;
		} else if (option.equalsIgnoreCase("noUpdate")) {
			options.updatesStage = false;
		} else if (option.equalsIgnoreCase("sync")) {
			if (options.tempo <= 0)
				options.tempo = 60;
		} else if (!option.equalsIgnoreCase("byFrame") && !option.equalsIgnoreCase("whatFits") && !option.equalsIgnoreCase("noFlush")) {
			// These three are about memory
			warning("b_playAccel: Unknown option '%s'", option.c_str());
			return;
		}

		i += count;
	}

	const Common::Path path = findPath(args[0].asString());
	if (path.empty() || !Accelerator::isAccelerator(path)) {
		warning("b_playAccel: No accelerator movie '%s'", args[0].asString().c_str());
		return;
	}
	g_director->getCurrentWindow()->playAccelerator(path, options);
}

void LB::b_preLoad(int nargs) {
	// We always pretend we preloaded all frames
	// Returning the number of the last frame successfully "loaded"
	if (nargs == 0) {
		g_lingo->_theResult = Datum((int)g_director->getCurrentMovie()->getScore()->getFramesNum() - 1);
		return;
	}

	g_lingo->_theResult = g_lingo->pop();

	if (nargs > 1)
		g_lingo->dropStack(nargs - 1);
}

// The place of the media in the file. Members without media, like scripts and shapes, come before all others
static uint32 getMediaOffset(CastMember *member) {
	const bool isD6 = g_director->getVersion() >= 600;
	uint32 tag;
	switch (member->_type) {
	case kCastBitmap:
		tag = MKTAG('B', 'I', 'T', 'D');
		break;

	case kCastText:
	case kCastButton:
		tag = MKTAG('S', 'T', 'X', 'T');
		break;

	case kCastFilmLoop:
		tag = MKTAG('S', 'C', 'V', 'W');
		break;

	case kCastSound:
		tag = isD6 ? MKTAG('e', 'd', 'i', 'M') : MKTAG('s', 'n', 'd', ' ');
		break;

	default:
		return 0;
	}

	Cast *cast = member->getCast();
	int id = -1;
	if (cast->_version < kFileVer400) {
		id = member->getID() + cast->_castIDoffset;
	} else {
		for (auto &it : member->_children) {
			if (it.tag == tag) {
				id = it.index;
				break;
			}
		}
	}

	const Common::SharedPtr<Archive> archive = cast->getArchive();

	return id >= 0 && archive && archive->hasResource(tag, id) ? archive->getOffset(tag, id) : 0;
}

// preLoadCast [from [, to]]
void LB::b_preLoadCast(int nargs) {
	// We always pretend we preloaded all cast
	// Returning the number of the last cast successfully "loaded"
	Movie *movie = g_director->getCurrentMovie();
	const bool isD7 = g_director->getVersion() >= 700;

	if (nargs > 2) {
		g_lingo->dropStack(nargs - 2);
		nargs = 2;
	}

	Datum args[2];
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();

	if (isD7 && nargs == 1 && args[0].type == ARRAY) {
		if (args[0].u.farr->arr.empty()) {
			g_lingo->_theResult = 0;
			return;
		}

		const Datum last = args[0].u.farr->arr.back();
		args[0] = last;
	}

	Common::Array<int> libs;
	for (auto &it : *movie->getCasts())
		libs.push_back(it._key);
	Common::sort(libs.begin(), libs.end());
	if (libs.empty())
		return;

	CastMemberID range[2] = { CastMemberID(1, libs.front()), CastMemberID(g_lingo->getMembersNum(libs.back()), libs.back()) };
	for (int i = 0; i < nargs; i++) {
		const DatumType type = args[i].type;
		if (type == INT || type == FLOAT || type == STRING || type == CASTREF || type == FIELDREF)
			range[i] = args[i].asMemberID();
		else
			range[i] = CastMemberID(-1, 0);
		if (range[i].member < 0 || range[i].member > g_lingo->getMembersNum(range[i].castLib)) {
			g_lingo->lingoError("Cast member name expected");
			return;
		}
	}

	if (nargs == 1)
		range[1] = range[0];

	// Director 7 and later load the members by number until they meet the last one, or all others if there is none.
	// Earlier ones load the members of the range in the order of the file.
	// shortcut: the members of film loops are not included, they only count if the film loop was in memory before
	int result = 0;

	for (int lib : libs) {
		if (lib < range[0].castLib)
			continue;
		if (!isD7 && lib > range[1].castLib)
			break;

		const Cast *cast = movie->getCasts()->getVal(lib);
		const Cast *sharedCast = movie->getSharedCast();
		bool found = false;
		uint32 lastOffset = 0;
		const int membersNum = g_lingo->getMembersNum(lib);
		for (int i = lib == range[0].castLib ? MAX(range[0].member, 1) : 1; i <= membersNum; i++) {
			if (!isD7 && lib == range[1].castLib && i > range[1].member)
				break;

			CastMember *member = cast->_loadedCast ? cast->_loadedCast->getValOrDefault(i, nullptr) : nullptr;
			if (!member && sharedCast && sharedCast->_loadedCast)
				member = sharedCast->_loadedCast->getValOrDefault(i, nullptr);
			if (!member)
				continue;

			const uint32 offset = isD7 ? 0 : getMediaOffset(member);
			if (isD7 || !found || offset > lastOffset) {
				result = i;
				lastOffset = offset;
				found = true;
			}

			if (isD7 && CastMemberID(i, lib) == range[1]) {
				g_lingo->_theResult = result;
				return;
			}
		}
	}

	g_lingo->_theResult = result;
}

// Movies are always loaded when they are played. Only an answer is given: 0, or 209 if the movie is not found.
static void answerForMovie(const Common::String &name) {
	g_lingo->_theResult = Datum(findMoviePath(name).empty() ? 209 : 0);
	g_lingo->push(g_lingo->_theResult);
}

void LB::b_preLoadMovie(int nargs) {
	g_lingo->dropStack(nargs - 1);	// The frames
	answerForMovie(g_lingo->pop().asString());
}

// Drop frame leaves out the first two frames of each minute, but not of each tenth minute.
// The original does it with every frame rate, although it is only right with 30.
static int addDroppedFrames(int frames, int fps) {
	const int tenMinutes = 600 * fps - 18;
	const int rest = frames % tenMinutes - 60 * fps;
	int dropped = frames / tenMinutes * 18;
	if (rest >= 0)
		dropped += 2 + rest / (60 * fps - 2) * 2;
	return frames + dropped;
}

static int removeDroppedFrames(int frames, int fps) {
	const int minute = 60 * fps, tenMinutes = 600 * fps;

	// The two which do not exist count as the next one
	if (frames % tenMinutes / minute != 0) {
		const int frame = frames % tenMinutes % minute;
		if (frame == 0 || frame == 1)
			frames += 2 - frame;
	}

	return frames - frames / tenMinutes * 18 - frames % tenMinutes / minute * 2;
}

void LB::b_framesToHMS(int nargs) {
	const bool isFraction = g_lingo->pop().asInt() != 0;
	const bool isDropFrame = g_lingo->pop().asInt() != 0;
	int fps = g_lingo->pop().asInt();
	int frames = g_lingo->pop().asInt();

	if (isDropFrame)
		frames = addDroppedFrames(frames, fps);
	fps = MAX(1, fps);

	const bool isNegative = frames < 0;
	if (isNegative)
		frames = -frames;

	int rest = frames % fps;
	if (isFraction)
		rest = (1000 * rest / fps + 5) / 10;	// Hundredths of a second
	const int seconds = frames / fps;

	g_lingo->push(Common::String::format("%c%02d:%02d:%02d.%02d%c", isNegative ? '-' : ' ',
		MIN(seconds / 3600, 99), seconds / 60 % 60, seconds % 60, rest, isDropFrame ? 'd' : ' '));
}

// Reads from the right: at most two digits are a number, and any other character ends it.
// "1.5" is one second and 50 frames, "12345" is 1:23:45.
void LB::b_HMStoFrames(int nargs) {
	enum { kHours, kMinutes, kSeconds, kFrames };

	const bool isFraction = g_lingo->pop().asInt() != 0;
	bool isDropFrame = g_lingo->pop().asInt() != 0;
	const int fps = MAX(1, g_lingo->pop().asInt());
	const Common::String text = g_lingo->pop().asString();
	const Datum invalid((int)0x80000000);

	uint start = 0, end = text.size();
	while (start < end && (text[start] == ' ' || text[start] == '\t'))
		start++;
	while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t'))
		end--;
	if (start == end && !text.empty()) {
		g_lingo->push(invalid);
		return;
	}

	if (end > start && (text[end - 1] == 'd' || text[end - 1] == 'D')) {
		isDropFrame = true;
		end--;
	}

	const bool isNegative = start < end && text[start] == '-';
	if (isNegative)
		start++;

	int parts[4] = {};
	int part = kSeconds, value = 0, digits = 0;
	while (end > start && part >= kHours) {
		const char c = text[end - 1];
		if (Common::isDigit(c) && digits < 2) {
			value += (c - '0') * (digits++ ? 10 : 1);
			end--;
			continue;
		}

		if (c == '.') {
			part = kFrames;
			if (digits == 1)
				value *= 10;
		} else if (c != ':' && c != ' ' && c != '\t' && !Common::isDigit(c)) {
			g_lingo->push(invalid);
			return;
		}

		if (!Common::isDigit(c))
			end--;
		parts[part--] += value;
		value = digits = 0;
	}

	if (part >= kHours)
		parts[part] += value;

	int frames = ((parts[kHours] * 60 + parts[kMinutes]) * 60 + parts[kSeconds]) * fps;
	frames += isFraction ? (parts[kFrames] * fps + 50) / 100 : parts[kFrames];
	if (isNegative)
		frames = -frames;
	if (isDropFrame)
		frames = removeDroppedFrames(frames, fps);

	g_lingo->push(frames);
}

void LB::b_param(int nargs) {
	int pos = g_lingo->pop().asInt();
	Datum result;
	CFrame *cf = g_lingo->_state->callstack[g_lingo->_state->callstack.size() - 1];
	// for named parameters, b_param must return what the current value is (i.e.
	// if the handler has changed it, return that)
	if (pos > 0 && cf->sp.argNames && pos <= (int)cf->sp.argNames->size()) {
		Datum func((*cf->sp.argNames)[pos - 1]);
		func.type = LOCALREF;
		result = g_lingo->varFetch(func);
	} else if (pos > 0 && pos <= (int)cf->paramList.size()) {
		// otherwise, if a function was called with extra unnamed arguments,
		// return that.
		result = cf->paramList[pos - 1];
	} else {
		warning("Invalid argument position %d", pos);
	}
	g_lingo->push(result);
}

void LB::b_printFrom(int nargs) {
	warning("BUILDBOT: printFrom is not supported in ScummVM");

	g_lingo->dropStack(nargs);
}

static bool confirmQuit() {
	// The user has already confirmed to quit
	if (!ConfMan.getBool("confirm_exit") || g_director->shouldQuit())
		return true;

	PauseToken pause = g_director->pauseEngine();
	GUI::MessageDialog dialog(_("Do you really want to quit?\nAny unsaved progress will be lost."), _("Quit"), _("Cancel"));
	return dialog.runModal() == GUI::kMessageOK;
}

void LB::b_quit(int nargs) {
	// The script may run in another window, all of them close with the stage
	Movie *movie = g_director->getCurrentMovie();
	Movie *stageMovie = g_director->getStage()->getCurrentMovie();
	const bool isStopped = stageMovie && stageMovie->getScore()->_playState == kPlayStopped;

	if (isStopped || confirmQuit()) {
		if (movie)
			movie->getScore()->_playState = kPlayStopped;
		if (stageMovie)
			stageMovie->getScore()->_playState = kPlayStopped;
	}

	g_lingo->pushVoid();
}

void LB::b_return(int nargs) {
	CFrame *fp = g_lingo->_state->callstack.back();

	Datum retVal;
	if (nargs > 0) {
		retVal = g_lingo->pop();
		if (retVal.type == NULLVALUE)
			retVal = Datum();
	}

	// clear any temp values from loops
	while (g_lingo->_state->stack.size() > fp->stackSizeBefore)
		g_lingo->pop();

	// Do not allow a factory's mNew method to return a value
	if (nargs > 0 && !(g_lingo->_state->me.type == OBJECT && g_lingo->_state->me.u.obj->getObjType() == kFactoryObj
			&& fp->sp.name->equalsIgnoreCase("mNew"))) {
		g_lingo->push(retVal);
	}

	LC::procret();
}

static void showComputerMessage(const Common::U32String &message) {
	warning("%s", message.encode().c_str());

	if (debugChannelSet(-1, kDebugFewFramesOnly) || g_director->getGameGID() == GID_TEST || g_director->getGameGID() == GID_TESTALL)
		return;

	PauseToken pause = g_director->pauseEngine();
	GUI::MessageDialog dialog(message);
	dialog.runModal();
}

void LB::b_restart(int nargs) {
	showComputerMessage(_("The game wants to restart the computer."));
	g_lingo->pushVoid();
}

void LB::b_shutDown(int nargs) {
	showComputerMessage(_("The game wants to shut down the computer."));
	g_lingo->pushVoid();
}

void LB::b_startTimer(int nargs) {
	// Also resets the lastClick, lastEvent, lastKey and lastRoll
	Movie *movie = g_director->getCurrentMovie();
	movie->_lastTimerReset = g_director->getMacTicks();
	movie->_lastClickReset = movie->_lastEventTime = movie->_lastKeyTime = movie->_lastRollTime = movie->_lastTimerReset;
}

void LB::b_stopEvent(int nargs) {
	// TEquivalent to the dontPassEvent command used in earlier
	//versions of Director, this command also applies to sprite scripts.
	g_lingo->_passEvent = false;
}

///////////////////
// Types
///////////////////
void LB::b_factory(int nargs) {
	Datum factoryName = g_lingo->pop();
	factoryName.type = GLOBALREF;
	Datum o = g_lingo->varFetch(factoryName);
	if (o.type == OBJECT && (o.u.obj->getObjType() & (kFactoryObj | kXObj))
			&& o.u.obj->getName().equalsIgnoreCase(*factoryName.u.s) && o.u.obj->getInheritanceLevel() == 1) {
		g_lingo->push(o);
	} else {
		g_lingo->push(Datum(0));
	}
}

// appMinimize [0 | 1]
void LB::b_appMinimize(int nargs) {
	g_lingo->dropStack(nargs);
	warning("STUB: LB::b_appMinimize(): The window of ScummVM stays as it is");
}

void LB::b_vectorP(int nargs) {
	Datum d = g_lingo->pop();
	g_lingo->push(d.type == OBJECT && d.u.obj->getName().equalsIgnoreCase("vector") ? 1 : 0);
}

void LB::b_floatP(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == FLOAT) ? 1 : 0);
	g_lingo->push(res);
}

static Common::String getIlk(const Datum &d) {
	switch (d.type) {
	case OBJECT:
		switch (d.u.obj->getObjType()) {
		case kValueObj:
			return d.u.obj->getName();

		case kWindowObj:
			return g_director->getVersion() < 500 ? "object" : "window";

		case kScriptObj:
			return d.u.obj->getInheritanceLevel() > 1 ? "instance" : "script";

		case kXtraObj:
			return d.u.obj->getInheritanceLevel() > 1 ? "instance" : "xtra";

		default:
			return "object";
		}

	case ARRAY:
		return g_director->getVersion() < 500 ? "linearList" : "list";

	case PARRAY:
		return "propList";

	case CASTREF:
		return "member";

	case CASTLIBREF:
		return "castLib";

	case SPRITEREF:
		return "sprite";

	default:
		return d.type2str(true);
	}
}

// The types which ilk() accepts for a value besides its own
static bool isIlk(const Datum &d, const Common::String &type) {
	if (type.equalsIgnoreCase(getIlk(d)))
		return true;
	if (type.equalsIgnoreCase("list"))
		return d.isArray() || d.type == PARRAY;
	if (type.equalsIgnoreCase("linearList"))
		return d.type == ARRAY;
	if (type.equalsIgnoreCase("number"))
		return d.type == INT || d.type == FLOAT;
	if (type.equalsIgnoreCase("instance"))
		return getIlk(d).equalsIgnoreCase("sound");

	if (type.equalsIgnoreCase("object")) {
		const Common::String ilk = getIlk(d);
		if (g_director->getVersion() < 1100 && (ilk == "vector" || ilk == "color" || ilk == "date" || ilk == "transform"))
			return false;

		return d.type == OBJECT || d.type == CASTREF || d.type == CASTLIBREF || d.type == SPRITEREF;
	}

	return false;
}

void LB::b_ilk(int nargs) {
	Datum res(0);
	if (nargs == 1) {
		// Single-argument mode returns the type of the item as a symbol.
		// D4 is inconsistent about what types this variant is allowed to work with; e.g. #integer is fine,
		// but #proplist is not. For now, give a response for all types.
		Datum item = g_lingo->pop();
		res = Datum(getIlk(item));
		res.type = SYMBOL;
		g_lingo->push(res);
		return;
	}

	if (nargs > 2) {
		warning("b_ilk: dropping %d extra args", nargs - 2);
		g_lingo->dropStack(nargs - 2);
	}

	// Two argument mode checks the type of the item against a symbol.
	Datum type = g_lingo->pop();
	Datum item = g_lingo->pop();
	if (type.type != SYMBOL) {
		warning("b_ilk: expected a symbol for second arg");
	} else {
		res.u.i = isIlk(item, type.asString());
	}
	g_lingo->push(res);
}

void LB::b_integerp(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == INT) ? 1 : 0);
	g_lingo->push(res);
}

void LB::b_objectp(int nargs) {
	Datum d = g_lingo->pop();
	Datum res;
	if (d.type == OBJECT) {
		// In D4 and D5 a factory itself is none
		const bool isFactory = d.u.obj->getObjType() == kFactoryObj && d.u.obj->getInheritanceLevel() == 1;
		res = !d.u.obj->isDisposed() && !(isFactory && g_director->getVersion() >= 400 && g_director->getVersion() < 600);
	} else if (d.type == ARRAY || d.type == PARRAY || d.type == POINT || d.type == RECT ||
			d.type == CASTREF || d.type == CASTLIBREF || d.type == SPRITEREF) {
		res = 1;
	} else {
		res = 0;
	}
	g_lingo->push(res);
}

void LB::b_pictureP(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == PICTUREREF) ? 1 : 0);
	g_lingo->push(res);
}

void LB::b_stringp(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == STRING) ? 1 : 0);
	g_lingo->push(res);
}

void LB::b_symbol(int nargs) {
	Datum d = g_lingo->pop();
	switch (d.type) {
	case SYMBOL:
		g_lingo->push(d);
		break;
	case STRING:
		{
			Common::U32String payload(d.asString(), Common::kUtf8);
			uint pos = 0;
			payload = scanWord(payload, pos);

			Datum result(payload.encode(Common::kUtf8));
			result.type = SYMBOL;
			g_lingo->push(result);
		}
		break;
	default:
		g_lingo->pushVoid();
		break;
	}
}

void LB::b_symbolp(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == SYMBOL) ? 1 : 0);
	g_lingo->push(res);
}


void LB::b_voidP(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == VOID) ? 1 : 0);
	g_lingo->push(res);
}


///////////////////
// Misc
///////////////////
void LB::b_alert(int nargs) {
	Datum d = g_lingo->pop();

	Common::String alert = d.asString();
	warning("b_alert(%s)", alert.c_str());

	if (g_director->getGameGID() == GID_TEST) {
		warning("b_alert: Skipping due to tests");

		return;
	}

	if (g_lingo->callAlertHook("Script runtime error", alert, "alert"))
		return;

	g_lingo->func_beep(1);

	if (!debugChannelSet(-1, kDebugFewFramesOnly)) {
		// Let the movie know not to record mouse and key events while the alert is shown.
		// The click on its button would cause unpredictable changes
		Movie *movie = g_director->getCurrentMovie();
		movie->_inGuiMessageBox = true;

		g_director->_wm->clearHandlingWidgets();
		showAlert(alert.decode());
		movie->_inGuiMessageBox = false;
	}
}

void LB::b_clearGlobals(int nargs) {
	for (auto &it : g_lingo->_globalvars) {
		if (!it._value.ignoreGlobal) {
			// For some reason, factory objects are not removed
			// by this command.
			if (it._value.type == OBJECT && it._value.u.obj->getObjType() & (kFactoryObj | kScriptObj))
				continue;
			g_lingo->_globalvars.erase(it._key);
		}
	}
}

void LB::b_cursor(int nargs) {
	Datum d = g_lingo->pop();
	g_lingo->func_cursor(d);
}

void LB::b_put(int nargs) {
	// Prints a statement to the Message window
	Common::String output;
	for (int i = nargs - 1; i >= 0; i--) {
		output += g_lingo->peek(i).asString(true);
		if (i > 0)
			output += " ";
	}
	if (g_debugger->isActive()) {
		g_debugger->debugLogFile(output, true);
	} else {
		debug("-- %s", output.c_str());
	}
	g_lingo->dropStack(nargs);
}

// The save file for a text of the folder "Prefs", which is beside the player in the original.
// Empty after a script error.
static Common::String getPrefFileName(const Datum &name) {
	if (name.type != STRING) {
		g_lingo->lingoError("String expected");
		return "";
	}

	Common::String fileName = name.asString();
	for (uint i = 0; i < fileName.size(); i++) {
		if (fileName[i] == ':' || fileName[i] == '\\' || fileName[i] == '/')
			fileName.setChar('_', i);
	}

	const size_t dot = fileName.findFirstOf('.');
	const Common::String extension = dot == Common::String::npos ? "" : fileName.substr(dot);
	if (extension.empty()) {
		fileName += ".txt";
	} else if (!extension.equalsIgnoreCase(".txt") && !extension.equalsIgnoreCase(".htm") &&
			(g_director->getVersion() < 850 || !extension.equalsIgnoreCase(".xml"))) {
		g_lingo->lingoError("Incorrect preference file extension");
		return "";
	}

	return savePrefix() + "prefs-" + fileName;
}

static Common::CodePage getPrefEncoding() {
	return g_director->getVersion() >= 1100 ? Common::kUtf8 : g_director->getPlatformEncoding();
}

void LB::b_setPref(int nargs) {
	const Datum value = g_lingo->pop();
	const Common::String fileName = getPrefFileName(g_lingo->pop());
	if (fileName.empty())
		return;

	if (value.type != STRING) {
		g_lingo->lingoError("String expected");
		return;
	}

	const Common::String text = value.asString().decode(Common::kUtf8).encode(getPrefEncoding());
	Common::SaveFileManager *saves = g_system->getSavefileManager();

	// Before D8 an empty text stays, so that getPref() does not return VOID
	if (text.empty() && g_director->getVersion() >= 800) {
		if (saves->exists(fileName))
			saves->removeSavefile(fileName);
		return;
	}

	Common::ScopedPtr<Common::OutSaveFile> file(saves->openForSaving(fileName, false));
	if (file)
		file->writeString(text);
	if (!file || !file->flush() || file->err())
		warning("LB::b_setPref(): Could not write '%s'", fileName.c_str());
}

void LB::b_showGlobals(int nargs) {
	b_version(0);
	Datum ver = g_lingo->pop();
	Common::String global_out = "-- Global Variables --\nversion = ";
	global_out += ver.asString() + "\n";
	if (g_lingo->_globalvars.size()) {
		for (auto it = g_lingo->_globalvars.begin(); it != g_lingo->_globalvars.end(); it++) {
			if (!it->_value.ignoreGlobal) {
				global_out += it->_key + " = " + it->_value.asString() + "\n";
			}
		}
	}
	g_debugger->debugLogFile(global_out, false);
}

void LB::b_showLocals(int nargs) {
	Common::String local_out = "-- Local Variables --\n";
	if (g_lingo->_state->localVars) {
		for (auto it = g_lingo->_state->localVars->begin(); it != g_lingo->_state->localVars->end(); it++) {
			local_out += it->_key + " = " + it->_value.asString() + "\n";
		}
	}
	g_debugger->debugLogFile(local_out, false);
}

///////////////////
// Score
///////////////////
void LB::b_constrainH(int nargs) {
	Datum num = g_lingo->pop();
	Datum sprite = g_lingo->pop();
	Score *score = g_director->getCurrentMovie()->getScore();
	int res = 0;
	if (score) {
		Channel *ch = score->getChannelById(sprite.asInt());
		if (ch) {
			res = CLIP<int> (num.asInt(), ch->_drawnBbox.left, ch->_drawnBbox.right);
		} else {
			warning("b_constrainH: cannot find channel %d", sprite.asInt());
		}
	} else {
		warning("b_constrainH: no score");
	}

	g_lingo->push(Datum(res));
}

void LB::b_constrainV(int nargs) {
	Datum num = g_lingo->pop();
	Datum sprite = g_lingo->pop();

	Score *score = g_director->getCurrentMovie()->getScore();
	int res = 0;
	if (score) {
		Channel *ch = score->getChannelById(sprite.asInt());
		if (ch) {
			res = CLIP<int> (num.asInt(), ch->_drawnBbox.top, ch->_drawnBbox.bottom);
		} else {
			warning("b_constrainH: cannot find channel %d", sprite.asInt());
		}
	} else {
		warning("b_constrainV: no score");
	}

	g_lingo->push(Datum(res));
}

int LB::getEmptyMemberResult(const CastMemberID &id, int target) {
	const int version = g_director->getVersion();
	const bool isBehindLast = id.member < 1 || id.member > g_lingo->getMembersNum(id.castLib);
	if (isBehindLast) {
		if (version < 700)
			return 0;

		return version < 800 ? -1 : (target ? -2147483646 : -2147483647);
	}

	return version < 700 || version >= 850 ? target : -1;
}

static bool isMember(const CastMemberID &id) {
	const CastMember *member = g_director->getCurrentMovie()->getCastMember(id);
	return member && !member->_erase;
}

void LB::b_copyToClipBoard(int nargs) {
	Datum d = g_lingo->pop();
	g_director->_clipBoard = new CastMemberID(d.asMemberID());
	g_lingo->push(Datum(0));
}

void LB::b_duplicate(int nargs) {
	Datum to;
	Datum from;
	Movie *movie = g_director->getCurrentMovie();

	if (nargs < 1 || g_lingo->peek(MIN(nargs, 2) - 1).type != CASTREF) {
		g_lingo->lingoError("Cast member name expected");
		g_lingo->dropStack(nargs);
		g_lingo->pushVoid();
		return;
	}

	if (nargs >= 2) {
		nargs -= 2;
		g_lingo->dropStack(nargs);
		to = g_lingo->pop();
		from = g_lingo->pop();
		if (to.type == INT)
			to = Datum(CastMemberID(to.asInt(), DEFAULT_CAST_LIB));
		else if (to.type != CASTREF) {
			g_lingo->lingoError("duplicate: Cast member expected, not %s", to.type2str());
			g_lingo->pushVoid();
			return;
		}
	} else {
		// use next available slot in the same cast library
		from = g_lingo->pop();

		if (!movie->getCasts()->contains(from.u.cast->castLib)) {
			g_lingo->lingoError("duplicate: No castLib %d", from.u.cast->castLib);
			g_lingo->pushVoid();
			return;
		}

		Cast *cast = movie->getCasts()->getVal(from.u.cast->castLib);
		if (!isMember(*from.u.cast)) {
			// Before the last member it is the number of the place, although nothing is copied
			const int result = getEmptyMemberResult(*from.u.cast, 0);
			const bool isBehindLast = from.u.cast->member > g_lingo->getMembersNum(from.u.cast->castLib);
			g_lingo->push(Datum(result || isBehindLast ? result : cast->getNextUnusedID()));
			return;
		}

		to = Datum(CastMemberID(cast->getNextUnusedID(), from.u.cast->castLib));
	}

	const int result = isMember(*from.u.cast) ? to.u.cast->member : getEmptyMemberResult(*from.u.cast, to.u.cast->member);
	if (!movie->duplicateCastMember(*from.u.cast, *to.u.cast)) {
		warning("b_duplicate(): failed to copy cast member %s to %s", from.u.cast->asString().c_str(), to.u.cast->asString().c_str());
	}

	movie->getScore()->refreshPointersForCastMemberID(*to.u.cast);
	// Since Director 7, it shows with the next frame or with updateStage
	if (g_director->getVersion() < 700)
		movie->getWindow()->drawChangedMembers();
	g_lingo->push(Datum(result));
}

void LB::b_editableText(int nargs) {
	// editableText is deprecated in D4+ with the addition of "the editableText",
	// but is still a valid function call.
	Score *sc = g_director->getCurrentMovie()->getScore();
	if (!sc) {
		warning("b_editableText: no score");
		g_lingo->dropStack(nargs);
		return;
	}

	if (nargs == 2) {
		Datum state = g_lingo->pop();
		Datum sprite = g_lingo->pop();
		if ((uint)sprite.asInt() < sc->_channels.size()) {
			sc->getSpriteById(sprite.asInt())->_editable = state.asInt();
			sc->getOriginalSpriteById(sprite.asInt())->_editable = state.asInt();
		} else {
			warning("b_editableText: sprite index out of bounds");
		}
	} else if (nargs == 0) {
		g_lingo->dropStack(nargs);

		if (g_lingo->_state->currentChannelId == -1) {
			warning("b_editableText: channel Id is missing");
			return;
		}
		sc->getSpriteById(g_lingo->_state->currentChannelId)->_editable = true;
		sc->getOriginalSpriteById(g_lingo->_state->currentChannelId)->_editable = true;
	} else {
		warning("b_editableText: unexpectedly received %d arguments", nargs);
		g_lingo->dropStack(nargs);
	}
}

void LB::b_erase(int nargs) {
	const CastMemberID id = g_lingo->pop().asMemberID();
	Movie *movie = g_director->getCurrentMovie();
	CastMember *member = movie->getCastMember(id);

	if (!member || member->_erase) {
		const int version = g_director->getVersion();
		const Cast *cast = movie->getCasts()->getValOrDefault(id.castLib, nullptr);

		// Behind the last member it is always an error since Director 8
		if (cast && cast->_erasedMembers.contains(id.member) && (version < 800 || id.member <= g_lingo->getMembersNum(id.castLib)))
			g_lingo->push(Datum(0));
		else if (version >= 850 && id.member > 0 && id.member <= g_lingo->getMembersNum(id.castLib))
			g_lingo->push(Datum(-1));
		else
			g_lingo->push(Datum(getEmptyMemberResult(id, 0)));

		return;
	}

	g_lingo->push(Datum(0));
	bool isShown = false;
	for (auto &it : movie->getScore()->_channels)
		isShown |= it->_sprite->_castId == id;
	if (!isShown) {
		movie->eraseCastMember(id);
		return;
	}

	// The sprites are drawn without it first
	member->_erase = true;
	member->getCast()->removeMemberScript(member->getID());

	// Director 5 and 6 do not redraw the sprites
	if (g_director->getVersion() >= 500 && g_director->getVersion() < 700)
		return;

	for (auto &it : movie->getScore()->_channels) {
		if (it->_sprite->_castId == id)
			it->setDirty();
	}
}

// findEmpty(member), D10+: castLib.findEmpty({member})
void LB::b_findEmpty(int nargs) {
	const Datum from = nargs > 1 ? g_lingo->pop() : Datum(1);
	const Datum d = g_lingo->pop();

	CastMemberID id;
	const bool isValid = d.type == CASTREF ? nargs == 1 : d.type == CASTLIBREF && g_director->getVersion() >= 1000;
	if (d.type == CASTREF)
		id = *d.u.cast;
	else if (isValid)
		id = CastMemberID(from.type == CASTREF ? from.u.cast->member : from.asInt(), d.u.i);

	Cast *cast = g_director->getCurrentMovie()->getCasts()->getValOrDefault(id.castLib ? id.castLib : DEFAULT_CAST_LIB, nullptr);
	if (!isValid || !cast) {
		g_lingo->lingoError("findEmpty: Cast member or cast library expected");
		g_lingo->pushVoid();
		return;
	}

	int num = MAX<int>(id.member, cast->_castArrayStart);
	for (; num <= cast->_castArrayEnd; num++) {
		const CastMember *member = cast->getCastMember(num, false);
		if (!member || member->_type == kCastTypeNull || member->_erase)
			break;
	}

	g_lingo->push(num);
}

// importByteArrayInto(member, byte array, type). The type is a file name or only its ending
void LB::b_importByteArrayInto(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	if (nargs < 3 || args[2].type != STRING) {
		g_lingo->lingoError(nargs < 3 ? "At least 2 parameters expected" : "String expected");
		return;
	}

	const ByteArrayObject *data = LingoByteArray::toByteArray(args[1]);
	Cast *cast = args[0].isCastRef() ? g_director->getCurrentMovie()->getCast(*args[0].u.cast) : nullptr;
	const bool isImported = data && cast && cast->importData(args[0].u.cast->member, data->_data, *args[2].u.s);
	if (isImported)
		g_director->getCurrentMovie()->getScore()->refreshPointersForCastMemberID(args[0].asMemberID());
	g_lingo->push(isImported);
}

void LB::b_importFileInto(int nargs) {
	// D8+: member, file, [#dither: 0, #trimWhiteSpace: 1, #linked: 0]
	bool isTrimmed = true, isLinked = false, isDithered = false;
	if (nargs > 3) {
		g_lingo->dropStack(nargs - 3);
		nargs = 3;
	}

	if (nargs > 2) {
		const Datum options = g_lingo->pop();
		if (options.type != PARRAY) {
			g_lingo->dropStack(2);
			g_lingo->push(0);
			return;
		}

		for (auto &it : options.u.parr->arr) {
			const Common::String name = it.p.asString();
			if (name.equalsIgnoreCase("trimWhiteSpace"))
				isTrimmed = it.v.asInt();
			else if (name.equalsIgnoreCase("linked"))
				isLinked = it.v.asInt();
			else if (name.equalsIgnoreCase("dither"))
				isDithered = it.v.asInt();
		}
	}

	Common::String file = g_lingo->pop().asString();
	Datum dst = g_lingo->pop();

	if (!dst.isCastRef()) {
		warning("b_importFileInto(): bad cast ref field type: %s", dst.type2str());
		g_lingo->push(0);
		return;
	}

	CastMemberID memberID = *dst.u.cast;

	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie->getScore();
	Cast *cast = movie->getCast(memberID);
	if (!cast) {
		g_lingo->push(0);
		return;
	}

	Common::Path path = findPath(file);
	if (path.empty()) {
		warning("b_importFileInto(): couldn't find target file %s", file.c_str());
		g_lingo->push(0);
		return;
	}

	const bool isImported = cast->importFileInto(memberID.member, path, isTrimmed, isLinked, nullptr, isDithered);

	if (isImported && isLinked) {
		cast->setLinkedFile(memberID.member, file);
		CastMember *member = cast->getCastMember(memberID.member, false);
		if (member && member->_type == kCastBitmap)	// It has the picture already, with the options of the import
			member->skipReload();
	}

	score->refreshPointersForCastMemberID(dst.asMemberID());
	if (isImported && g_director->getVersion() < 700)
		movie->getWindow()->drawChangedMembers();
	g_lingo->push(isImported);
}

void menuCommandsCallback(int action, Common::String &text, void *data) {
	g_director->getStage()->getCurrentMovie()->queueInputEvent(kEventMenuCallback, action);
}

static void installMenu(const Common::String &menuStxt);

void LB::b_installMenu(int nargs) {
	// installMenu castNum
	Datum d = g_lingo->pop();

	const Score *score = g_director->getStage()->getCurrentMovie()->getScore();
	if (d.type == STRING && !score->_menusVW.empty()) {
		// VideoWorks has a list of menus with names
		const Common::String name = d.asString();
		if (score->_menusVW.contains(name))
			installMenu(score->_menusVW[name]);
		else
			g_director->_wm->removeMenu();

		return;
	}

	CastMemberID memberID = d.asMemberID(kCastText);
	if (memberID.member == 0) {
		debugC(3, kDebugLoading, "LB::b_installMenu(): removing menu");
		g_director->_wm->removeMenu();

		return;
	}
	// FIXME: it might be possible for other windows than the stage to create and use menus.
	// This would probably mean reworking MacWindowManager to have a per-window menu model.
	Window *window = g_director->getStage();
	Movie *movie = window->getCurrentMovie();
	CastMember *member = movie->getCastMember(memberID);
	if (!member) {
		g_lingo->lingoError("installMenu: Unknown %s", memberID.asString().c_str());
		return;
	}
	if (member->_type != kCastText) {
		g_lingo->lingoError("installMenu: %s is not a field", memberID.asString().c_str());
		return;
	}

	installMenu(static_cast<TextCastMember *>(member)->getRawText());
}

static void addMenuItems(Graphics::MacMenu *menu, Graphics::MacMenuSubMenu *submenu, const Common::String &line, int action) {
	const uint first = submenu->items.size();
	menu->appendMarkedItems(submenu, line.empty() ? " " : line);

	// Director 2 only knows the check mark at the start of the text, elsewhere it is an ordinary character
	const int version = g_director->getVersion();
	const bool isAnywhere = version < 200 || version >= 300 || g_director->_wm->_fontMan->hasBuiltInFonts();
	for (uint i = first; i < submenu->items.size(); i++) {
		if (submenu->items[i]->checkSymbol == 0xc3 && (isAnywhere || (i == first && line[0] == '!')))
			submenu->items[i]->checkSymbol = 0;
		if (submenu->items[i]->iconId)
			loadMenuIcon(submenu->items[i]);
	}

	// The script belongs to the last item
	if (first < submenu->items.size())
		submenu->items.back()->action = action;
}

// The menu is drawn with a Mac font, also on Windows
static Common::String encodeMenuText(const Graphics::MacMenu *menu, const Common::String &text) {
	const Common::CodePage encoding = g_director->getPlatformEncoding();
	if (encoding == menu->getMenuEncoding())
		return text;

	Common::String result;
	for (auto &c : text.decode(encoding)) {
		// The check mark has the same code everywhere
		if (c == 0xc3 && encoding == Common::kWindows1252)
			result += '\xC3';
		else
			result += Common::U32String(c).encode(menu->getMenuEncoding());
	}

	return result;
}

static void installMenu(const Common::String &menuStxt) {
	Movie *movie = g_director->getStage()->getCurrentMovie();
	// clang reports linenum variable is unused
	// int linenum = -1; // We increment it before processing

	Graphics::MacMenu *menu = g_director->_wm->addMenu();
	menu->setGrayItems(true);
	Graphics::MacMenuSubMenu *submenu = nullptr;
	bool isInMenu = false;
	Common::String command;
	int commandId = 100;

	menu->setCommandsCallback(menuCommandsCallback, g_director);

	debugC(3, kDebugLoading, "LB::b_installMenu(): installing menu - '%s'", Common::toPrintable(menuStxt).c_str());

	LingoArchive *mainArchive = movie->getMainLingoArch();

	// STXT sections use Mac-style carriage returns for line breaks.
	const char LINE_BREAK_CHAR = '\x0D';
	// Menu definitions use the character 0xc5 to denote a code separator.
	// For Mac D4 and below, this is ≈. For Windows D4 and below, this is Å.
	char CODE_SEPARATOR_CHAR = '\xC5';
	// FIXME: For some reason there are games which use º (Mac) or ¼ (Win) and it works too?
	char CODE_SEPARATOR_CHAR_2 = '\xBC';
	// D5 changed this to be the pipe | character, the same in Windows and Mac. ≈ also works.
	char CODE_SEPARATOR_CHAR_3 = (g_director->getVersion() >= 500) ? '\x7C' : '\xC5';
	// Continuation character is 0xac to denote a line running over.
	// For Mac, this is ¨. For Windows, this is ¬.
	const char CONTINUATION_CHAR = '\xAC';
	// Menu definitions use the character 0xc3 to denote a checkmark.
	// For Mac, this is √. For Windows, this is Ã.

	Common::String line;

	for (auto it = menuStxt.begin(); it != menuStxt.end(); ++it) {
		line.clear();
		while (it != menuStxt.end() && *it != LINE_BREAK_CHAR) {
			if (*it == CONTINUATION_CHAR) { // fast forward to the next line
				it++;
				if (*it == LINE_BREAK_CHAR) {
					line += ' ';
					it++;
				}
			} else if (*it == LINE_BREAK_CHAR) {
				break;
			} else {
				line += *it++;
			}
		}
		// clang reports linenum variable is unused
		// linenum++;

		if (line.hasPrefixIgnoreCase("menu:")) {
			const char *p = &line.c_str()[5];

			while (*p && (*p == ' ' || *p == '\t'))
				p++;

			if (!strcmp(p, "@"))
				p = "\xf0";	// Apple symbol

			menu->addMenuItem(nullptr, *p == '\xf0' ? Common::String(p) : encodeMenuText(menu, p));
			submenu = nullptr;
			isInMenu = true;

			if (it == menuStxt.end())
				break;
			continue;
		}

		// Text before the first menu is ignored, since Director 7 comments too
		if (!isInMenu || (g_director->getVersion() >= 700 && line.hasPrefix("--"))) {
			if (it == menuStxt.end())
				break;
			continue;
		}

		// Split the line at the code separator
		size_t sepOffset = line.find(CODE_SEPARATOR_CHAR);
		if (sepOffset == Common::String::npos)
			sepOffset = line.find(CODE_SEPARATOR_CHAR_2);
		if (sepOffset == Common::String::npos)
			sepOffset = line.find(CODE_SEPARATOR_CHAR_3);

		Common::String text;

		if (sepOffset != Common::String::npos) {
			text = Common::String(line.c_str(), line.c_str() + sepOffset);
			command = Common::String(line.c_str() + sepOffset + 1);
		} else {
			text = line;
			command = "";
		}

		command.trim();

		int action = 0;
		if (!command.empty()) {
			while (mainArchive->getScriptContext(kEventScript, commandId))
				commandId++;
			mainArchive->replaceCode(command.decode(g_director->getPlatformEncoding()), kEventScript, commandId);
			debugC(3, kDebugLoading, "LB::b_installMenu(): %s -> %s (EventScript %d)", text.c_str(), command.c_str(), commandId);
			action = commandId;
		}

		if (!submenu)
			submenu = menu->addSubMenu(nullptr);
		addMenuItems(menu, submenu, encodeMenuText(menu, text), action);

		if (it == menuStxt.end()) // if we reached end of string, do not increment it but break
			break;
	}
}

void LB::b_label(int nargs) {
	// label functions as marker when the input is an int
	Datum d = g_lingo->pop();
	int marker;
	if (d.type == STRING) {
		marker = g_lingo->func_label(d);
	} else {
		marker = g_lingo->func_marker(d.asInt());
	}
	g_lingo->push(marker);
}

void LB::b_marker(int nargs) {
	// marker functions as label when the input is a string
	Datum d = g_lingo->pop();
	int marker;
	if (d.type == STRING) {
		marker = g_lingo->func_label(d);
	} else {
		marker = g_lingo->func_marker(d.asInt());
	}
	g_lingo->push(marker);
}

void LB::b_move(int nargs) {
	Datum src, dest;

	if (nargs == 1) {
		int id = (int) g_director->getCurrentMovie()->getCast()->_castArrayStart;
		CastMemberID castId(id, DEFAULT_CAST_LIB);
		Datum d = Datum(castId);
		g_lingo->push(d);
		b_findEmpty(1);
	} else if (nargs == 2) {
		// pass
	} else {
		ARGNUMCHECK(2);
		g_lingo->dropStack(nargs);
		return;
	}
	dest = g_lingo->pop();
	src = g_lingo->pop();

	// Convert dest datum to type CASTREF if it is INT.
	// Confirmed to always move to DEFAULT_CAST_LIB in D5
	if (dest.type == INT) {
		dest = Datum(CastMemberID(dest.asInt(), DEFAULT_CAST_LIB));
	}

	// No need to move if src and dest are same
	const int target = dest.asMemberID().member;
	if (isMember(src.asMemberID()) || g_director->getVersion() < 500) {
		g_lingo->push(Datum(target));
	} else {
		const int result = getEmptyMemberResult(src.asMemberID(), target);
		g_lingo->push(Datum(result ? result : -1));
	}

	if (src == dest)
		return;

	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie->getScore();
	uint16 frame = score->getCurrentFrameNum();

	score->renderFrame(frame, kRenderForceUpdate);

	// Moving an empty member empties the destination
	movie->duplicateCastMember(src.asMemberID(), dest.asMemberID());
	movie->eraseCastMember(src.asMemberID());

	score->refreshPointersForCastMemberID(dest.asMemberID());
	score->refreshPointersForCastMemberID(src.asMemberID());

	score->renderFrame(frame, kRenderForceUpdate);
}

// new(#type), new(#type, member(5)) or new(#type, castLib(2))
enum {
	kMaxMemberNum = 32000,
	kNewErrorMember = -2147219496,
	kNewErrorType = -2147221502,
	kNewErrorTypeD5 = -2147219501
};

void LB::b_new(int nargs) {
	if (nargs > 2)
		g_lingo->dropStack(nargs - 2);
	const Datum target = nargs > 1 ? g_lingo->pop() : Datum();
	const Datum type = g_lingo->pop();
	if (type.type != SYMBOL && type.type != STRING) {
		// VOID is most likely the result of an unknown xtra
		if (type.type != VOID)
			g_lingo->lingoError("Symbol expected");
		g_lingo->pushVoid();
		return;
	}

	if (nargs > 1 && target.type != CASTREF && target.type != CASTLIBREF) {
		g_lingo->lingoError("Wrong type");
		g_lingo->pushVoid();
		return;
	}

	Movie *movie = g_director->getCurrentMovie();
	CastMemberID id(0, target.type == CASTLIBREF ? target.u.i : DEFAULT_CAST_LIB);
	if (target.type == CASTREF)
		id = *target.u.cast;
	Cast *cast = movie->getCast(id);
	if (cast && target.type != CASTREF)
		id.member = cast->getNextUnusedID();

	// Errors are numbers
	if (!cast || id.member < 1 || id.member > kMaxMemberNum) {
		warning("LB::b_new(): No place for a member at %s", id.asString().c_str());
		g_lingo->push(Datum(kNewErrorMember));
		return;
	}

	if (!cast->createCastMember(id.member, *type.u.s)) {
		warning("LB::b_new(): Could not create a member of type %s", type.asString(true).c_str());
		g_lingo->push(Datum(g_director->getVersion() < 700 ? kNewErrorTypeD5 : kNewErrorType));
		return;
	}

	movie->getScore()->refreshPointersForCastMemberID(id);
	g_lingo->push(Datum(id));
}

void LB::b_moveableSprite(int nargs) {
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie->getScore();
	Frame *frame = score->_currentFrame;

	if (g_lingo->_state->currentChannelId == -1) {
		warning("b_moveableSprite: channel Id is missing");
		assert(0);
		return;
	}

	// since we are using value copying, in order to make it taking effect immediately. we modify the sprites in channel
	if (score->_channels[g_lingo->_state->currentChannelId])
		score->_channels[g_lingo->_state->currentChannelId]->_sprite->_moveable = true;
	frame->_sprites[g_lingo->_state->currentChannelId]->_moveable = true;
}

void LB::b_pasteClipBoardInto(int nargs) {
	Datum to = g_lingo->pop();
	g_lingo->push(Datum(g_director->_clipBoard ? 0 : 1));
	if (!g_director->_clipBoard) {
		warning("LB::b_pasteClipBoardInto(): Nothing to paste from clipboard, skipping paste..");
		return;
	}

	Movie *movie = g_director->getCurrentMovie();

	CastMember *castMember = movie->getCastMember(*g_director->_clipBoard);
	if (!castMember) {
		warning("LB:B_pasteClipBoardInto(): castMember not found");
		return;
	}

	Score *score = movie->getScore();
	castMember->setModified(true);
	movie->duplicateCastMember(*g_director->_clipBoard, *to.u.cast);
	score->refreshPointersForCastMemberID(to.asMemberID());
}

static const struct PaletteNames {
	const char *name;
	PaletteType type;
} paletteNames[] = {
	{ "System", kClutSystemMac },
	{ "System - Mac", kClutSystemMac },
	{ "Rainbow", kClutRainbow },
	{ "Grayscale", kClutGrayscale },
	{ "Pastels", kClutPastels },
	{ "Vivid", kClutVivid },
	{ "NTSC", kClutNTSC },
	{ "Metallic", kClutMetallic },
	{ "Web 216", kClutWeb216 },
	{ "VGA", kClutVGA },
	{ "System - Win", kClutSystemWinD5 },
	{ "SYSTEM - WIN (DIR 4)", kClutSystemWin },

	// Japanese palette names.
	// TODO: Check encoding. Original is SJIS
	{ "\x83V\x83X\x83""e\x83\x80 - Mac", kClutSystemMac },				// システム - Mac
	{ "\x83\x8C>\x83""C\x83\x93\x83{\x81[", kClutRainbow },				// レインボー
	{ "\x83O\x83>\x8C\x81[\x83X\x83P\x81[\x83\x8B", kClutGrayscale },	// グレースケール
	{ "\x83p\x83>X\x83""e\x83\x8B", kClutPastels },						// パステル
	{ "\x83r\x83>r\x83""b\x83h", kClutVivid },							// ビビッド
	{ "\x83\x81\x83^\x83\x8A\x83""b\x83N", kClutMetallic },				// メタリック
	{ "\x83V\x83X\x83""e\x83\x80 - Win", kClutSystemWinD5 },							// システム - Win
	{ "\x83V\x83X\x83""e\x83\x80 - Win (Dir 4)", kClutSystemWin },		// システム - Win (Dir 4)
};

void LB::b_puppetPalette(int nargs) {
	g_lingo->convertVOIDtoString(0, nargs);
	int numFrames = 0, speed = 0;
	CastMemberID palette(0, 0);
	Datum d;
	Movie *movie = g_director->getCurrentMovie();

	switch (nargs) {
	case 3:
		numFrames = g_lingo->pop().asInt();
		// fall through
	case 2:
		speed = g_lingo->pop().asInt();
		// fall through
	case 1:
		d = g_lingo->pop();

		if (d.type == STRING) {
			// TODO: It seems that there are not strings for Mac and Win system palette
			Common::String palStr = d.asString();

			for (int i = 0; i < ARRAYSIZE(paletteNames); i++) {
				if (palStr.equalsIgnoreCase(paletteNames[i].name)) {
					palette = CastMemberID(paletteNames[i].type, -1);
					if (g_director->getVersion() < 500 && paletteNames[i].type == kClutSystemWinD5)
						palette.member = kClutSystemWin;
					break;
				}
			}

		}
		if (palette.isNull()) {
			CastMember *member = movie->getCastMember(d.asMemberID(kCastPalette));

			if (member && member->_type == kCastPalette)
				palette = ((PaletteCastMember *)member)->getPaletteId();
		}
		break;
	default:
		ARGNUMCHECK(1);
		return;
	}

	Score *score = movie->getScore();
	if (!palette.isNull()) {
		g_director->setPalette(palette);
		g_director->_lastPuppetPalette = palette;
		score->_puppetPalette = true;
	} else {
		// Setting puppetPalette to 0 disables it (Lingo Dictionary, 226)

		score->_puppetPalette = false;
		g_director->_lastPuppetPalette = CastMemberID();
		// FIXME: set system palette decided by platform, should be fixed after windows palette is working.
		// try to set mac system palette if lastPalette is 0.
		if (g_director->_lastPalette.isNull())
			g_director->setPalette(CastMemberID(kClutSystemMac, -1));
		else
			g_director->setPalette(g_director->_lastPalette);
	}

	// TODO: Implement advanced features that use these.
	if (numFrames || speed)
		warning("b_puppetPalette: Skipping extra features");
}

void LB::b_puppetSound(int nargs) {

	if (nargs < 1 || nargs >= 3) {
		warning("b_puppetSound(): needs 1 or 2 args, got %d", nargs);
		if (nargs < 1)
			return;
		g_lingo->dropStack(nargs - 2);
	}

	// TODO
	// Midi variant is similar to playAccel
	//
	// and contains these commands:
	//
	// midiBeat
	// midiContinue
	// midiSong
	// midiSongpointer
	// midiStart
	// midiStop

	DirectorSound *sound = g_director->getCurrentWindow()->getSoundManager();
	Score *score = g_director->getCurrentMovie()->getScore();

	if (!score) {
		warning("b_puppetSound(): no score");
		return;
	}

	// Most variants of puppetSound don't actually play the sound
	// until the playback head moves or updateStage is called.
	// So we'll just queue it to be played later.

	if (nargs == 1) {
		CastMemberID castMember = g_lingo->pop().asMemberID(kCastSound);

		// in D2 manual p206, puppetSound 0 will turn off the puppet status of sound
		sound->setPuppetSound(castMember, 1);
	} else {
		if (g_director->getVersion() < 400) {
			// in D2/3/3.1 interactivity manual, 2 args represent the menu and submenu sounds
			int submenu = g_lingo->pop().asInt();
			int menu = g_lingo->pop().asInt();

			if (menu < kMinSampledMenu || menu > kMaxSampledMenu)
				warning("LB::puppetSound: menu number is not available");

			sound->setPuppetSound(SoundID(kSoundExternal, menu, submenu), 1);
		} else {
			// Two-argument puppetSound is undocumented in D4.
			// It is however documented in the D5 Lingo dictionary.
			Datum arg2 = g_lingo->pop();
			Datum arg1 = g_lingo->pop();
			int channel = 1;
			CastMemberID castMember;
			if (arg1.type == STRING) {
				// Apparently if the first argument is a string, it will be evaluated as per the 1-arg case
				castMember = arg1.asMemberID(kCastSound);
			} else {
				// FIXME: Figure out how to deal with multilib in D5+
				castMember = arg2.asMemberID(kCastSound);
				channel = arg1.asInt();
			}
			sound->setPuppetSound(castMember, channel);

			// The D4 two-arg variant of puppetSound plays
			// immediately for some inexplicable reason.
			sound->playPuppetSound(channel);
		}
	}
}

void LB::b_immediateSprite(int nargs) {
	Score *sc = g_director->getCurrentMovie()->getScore();
	if (!sc) {
		warning("b_immediateSprite: no score");
		g_lingo->dropStack(nargs);
		return;
	}

	if (nargs == 2) {
		Datum state = g_lingo->pop();
		Datum sprite = g_lingo->pop();

		if ((uint)sprite.asInt() < sc->_channels.size()) {
			sc->getSpriteById(sprite.asInt())->_immediate = (bool)state.asInt();
		} else {
			warning("b_immediateSprite: sprite index out of bounds");
		}
	} else if (nargs == 0 && g_director->getVersion() < 400) {
		g_lingo->dropStack(nargs);

		if (g_lingo->_state->currentChannelId == -1) {
			warning("b_immediateSprite: channel Id is missing");
			return;
		}
		sc->getSpriteById(g_lingo->_state->currentChannelId)->_immediate = true;
	} else {
		warning("b_immediateSprite: unexpectedly received %d arguments", nargs);
		g_lingo->dropStack(nargs);
	}
}

void LB::b_puppetSprite(int nargs) {
	Movie *movie = g_director->getCurrentMovie();
	Score *sc = movie->getScore();
	if (!sc) {
		warning("b_puppetSprite: no score");
		g_lingo->dropStack(nargs);
		return;
	}

	if (nargs == 2) {
		Datum state = g_lingo->pop();
		Datum sprite = g_lingo->pop();

		if ((uint)sprite.asInt() < sc->_channels.size()) {
			int spriteId = sprite.asInt();
			Sprite *target = sc->getSpriteById(spriteId);
			bool val = (bool)state.asInt();
			target->setPuppet(val);

			if (!val) {
				sc->_channels[spriteId]->clearQuad();
				sc->_channels[spriteId]->setLocZ(spriteId);
			}
		} else {
			warning("b_puppetSprite: sprite index out of bounds");
		}
	} else if (nargs == 0 && g_director->getVersion() < 400) {
		g_lingo->dropStack(nargs);

		if (g_lingo->_state->currentChannelId == -1) {
			warning("b_puppetSprite: channel Id is missing");
			return;
		}

		sc->getSpriteById(g_lingo->_state->currentChannelId)->setPuppet(true);
	} else {
		warning("b_puppetSprite: unexpectedly received %d arguments", nargs);
		g_lingo->dropStack(nargs);
	}
}

void LB::b_puppetTempo(int nargs) {
	g_director->getCurrentMovie()->getScore()->setPuppetTempo(g_lingo->pop().asInt());
}

void LB::b_puppetTransition(int nargs) {
	// puppetTransition whichTransition [, time] [, chunkSize] [, changeArea]
	Window *stage = g_director->getCurrentWindow();
	uint16 duration = 250, area = 1, chunkSize = 1, type = 0;

	TransitionCastMember *tcast = nullptr;

	switch (nargs) {
	case 4:
		area = g_lingo->pop().asInt();
		// fall through
	case 3:
		chunkSize = g_lingo->pop().asInt();
		// fall through
	case 2:
		// units are quarter-seconds
		duration = g_lingo->pop().asInt() * 250;
		// fall through
	case 1:
		{
			Datum d = g_lingo->pop();
			if (d.type == CASTREF) {
				CastMemberID castId = d.asMemberID();
				CastMember *cast = stage->getCurrentMovie()->getCastMember(castId);
				if (cast && cast->_type == kCastTransition) {
					tcast = (TransitionCastMember *)cast;
				} else {
					warning("b_puppetTransition: expected transition cast member");
					return;
				}
			} else if (d.type == STRING && g_director->getVersion() >= 600) {
				// The name of a transition, other members with that name do not count
				Movie *movie = stage->getCurrentMovie();
				tcast = (TransitionCastMember *)movie->getCastMember(movie->getCastMemberIDByNameAndType(d.asString(), 0, kCastTransition));

				if (!tcast) {
					g_lingo->lingoError("Transition cast member not found: %s", d.asString().c_str());
					return;
				}
			} else {
				type = ((TransitionType)(d.asInt()));
			}
		}
		break;
	default:
		ARGNUMCHECK(1);
		g_lingo->dropStack(nargs);
		return;
	}

	if (stage->_puppetTransition) {
		warning("b_puppetTransition: Transition already queued");
		delete stage->_puppetTransition;
		stage->_puppetTransition = nullptr;
	}
	if (tcast) {
		stage->_puppetTransition = new TransParams(tcast->_durationMillis, tcast->_area, tcast->_chunkSize, tcast->_transType);
		stage->_puppetTransition->xtra = tcast->_xtra;
	} else {
		stage->_puppetTransition = new TransParams(duration, area, chunkSize, ((TransitionType)type));
	}
	debugC(3, kDebugImages, "b_puppetTransition(): type: %d, duration: %d, chunkSize: %d, area: %d",
			stage->_puppetTransition->type, stage->_puppetTransition->duration, stage->_puppetTransition->chunkSize, stage->_puppetTransition->area);

}

void LB::b_ramNeeded(int nargs) {
	const int lastFrame = g_lingo->pop().asInt();
	const int firstFrame = g_lingo->pop().asInt();

	// The sizes of all members in the score, each counts once
	Movie *movie = g_director->getCurrentMovie();
	Common::HashMap<CastMemberID, bool> members;
	int size = 0;
	for (int i = MAX(firstFrame, 1); i <= MIN<int>(lastFrame, movie->getScore()->getFramesNum()); i++) {
		Frame *frame = movie->getScore()->getFrameData(i);
		if (!frame)
			break;

		for (auto &sprite : frame->_sprites) {
			CastMember *member = sprite->_castId.isNull() || members.contains(sprite->_castId) ? nullptr : movie->getCastMember(sprite->_castId);
			if (member) {
				members[sprite->_castId] = true;
				member->load();
				size += member->_size;
			}
		}

		delete frame;
	}

	g_lingo->push(Datum(size));
}

void LB::b_rollOver(int nargs) {
	Datum d(0);
	if (nargs == 1) {
		d = g_lingo->pop();
	}
	Datum res(0);
	int arg = 0;
	if (d.type == SPRITEREF) {
		arg = d.u.i;
	} else {
		arg = d.asInt();
	}

	Score *score = g_director->getCurrentMovie()->getScore();

	if (!score) {
		warning("b_rollOver: Reference to an empty score");
		return;
	}

	if ((arg >= (int32) score->_channels.size()) || (arg < 0)) {
		g_lingo->lingoError("b_rollOver: Sprite number %d out of range", arg);
		return;
	}

	Common::Point pos = g_director->getCurrentWindow()->getMousePos();

	if (arg == 0) {
		if (g_director->getVersion() >= 500) {
			// return the channel ID under the pointer, or 0 for no match
			res.u.i = score->getRollOverSpriteIDFromPos(pos);
			g_lingo->push(res);
			return;
		} else {
			g_lingo->lingoError("b_rollOver: 0 not supported as an argument in D4 or lower");
			return;
		}
	}

	if (score->checkSpriteRollOver(arg, pos))
		res.u.i = 1; // TRUE

	g_lingo->push(res);
}

void LB::b_sendAllSprites(int nargs) {
	bool allowRetVal = g_lingo->pop().asInt() != 0;
	if (nargs < 1) {
		warning("b_sendAllSprites: expected at least 1 arg, got %d", nargs);
		if (allowRetVal)
			g_lingo->pushVoid();
		return;
	}

	int numExtraArgs = nargs - 1;
	Common::Array<Datum> extraArgs;
	for (int i = 0; i < numExtraArgs; i++)
		extraArgs.push_back(g_lingo->pop());

	Datum message = g_lingo->pop();
	Common::String msgName = message.asString();

	MessageCall messageCall(allowRetVal);
	Datum result = getNoAnswer();
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	if (score) {
		score->createScriptInstances(score->getCurrentFrameNum());

		bool anyHandled = false;
		for (uint ch = 1; ch < score->_channels.size(); ch++) {
			Channel *channel = score->_channels[ch];
			if (!channel)
				continue;

			bool handled = sendToBehaviors(movie, channel, ch, msgName, extraArgs, result);
			if (!handled)
				handled = sendToCastScript(movie, channel->_sprite ? channel->_sprite->_castId : CastMemberID(), msgName, extraArgs, result);
			anyHandled |= handled;
		}

		if (!anyHandled)
			sendToFrameAndMovie(movie, msgName, extraArgs, result);
	}

	if (allowRetVal)
		g_lingo->push(result);
	else
		g_lingo->_theResult = result;
}

void LB::b_sendSprite(int nargs) {
	bool allowRetVal = g_lingo->pop().asInt() != 0;
	if (nargs < 2) {
		warning("b_sendSprite: expected at least 2 args, got %d", nargs);
		g_lingo->dropStack(nargs);
		if (allowRetVal)
			g_lingo->pushVoid();
		return;
	}

	int numExtraArgs = nargs - 2;
	Common::Array<Datum> extraArgs;
	for (int i = 0; i < numExtraArgs; i++)
		extraArgs.push_back(g_lingo->pop());

	Datum message = g_lingo->pop();
	int spriteNum = g_lingo->pop().asInt();
	Common::String msgName = message.asString();

	MessageCall messageCall(allowRetVal);
	Datum result = getNoAnswer();
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	if (score && (spriteNum < 1 || spriteNum >= (int)score->_channels.size())) {
		// There is no such sprite, which means the frame script
		sendToFrameAndMovie(movie, msgName, extraArgs, result);
	} else if (score) {
		Channel *channel = score->_channels[spriteNum];
		if (channel->_scriptInstanceList.isVoid() && channel->_sprite && !channel->_sprite->_behaviors.empty())
			score->createScriptInstances(score->getCurrentFrameNum());

		if (!sendToBehaviors(movie, channel, spriteNum, msgName, extraArgs, result) && !sendToCastScript(movie, channel->_sprite ? channel->_sprite->_castId : CastMemberID(), msgName, extraArgs, result))
			sendToFrameAndMovie(movie, msgName, extraArgs, result);
	}

	if (allowRetVal)
		g_lingo->push(result);
	else
		g_lingo->_theResult = result;
}

void LB::b_spriteBox(int nargs) {
	int b = g_lingo->pop().asInt();
	int r = g_lingo->pop().asInt();
	int t = g_lingo->pop().asInt();
	int l = g_lingo->pop().asInt();
	int spriteId = g_lingo->pop().asInt();
	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(spriteId);

	if (!channel)
		return;

	// This automatically sets the stretch mode
	channel->_sprite->_stretch = true;

	channel->setDirty();
	channel->setBbox(
		l < r ? l : r,
		t < b ? t : b,
		r > l ? r : l,
		b > t ? b : t
	);
	if (channel->_sprite->_cast)
		channel->_sprite->_cast->setModified(true);
}

void LB::b_unLoad(int nargs) {
	// No op for us, we do not unload casts

	g_lingo->dropStack(nargs);
}

void LB::b_unLoadCast(int nargs) {
	// No op for us, we do not unload casts

	g_lingo->dropStack(nargs);
}

// It allows a movie in a browser to read from other servers
void LB::b_loadPolicyFile(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
}

void LB::b_unLoadMovie(int nargs) {
	answerForMovie(g_lingo->pop().asString());
}

void LB::b_zoomBox(int nargs) {
	// zoomBox startSprite, endSprite [, delatTicks]
	//   ticks are in 1/60th, default 1
	if (nargs < 2 || nargs > 3) {
		warning("b_zoomBox: expected 2 or 3 arguments, got %d", nargs);

		g_lingo->dropStack(nargs);

		return;
	}

	int delayTicks = 1;
	if (nargs > 2) {
		Datum d = g_lingo->pop();
		delayTicks = d.asInt();
	}

	int endSpriteId = g_lingo->pop().asInt();
	int startSpriteId = g_lingo->pop().asInt();

	Score *score = g_director->getCurrentMovie()->getScore();
	uint16 curFrame = score->getCurrentFrameNum();

	Common::Rect startRect = score->_channels[startSpriteId]->getBbox();
	if (startRect.isEmpty()) {
		warning("b_zoomBox: unknown start sprite #%d", startSpriteId);
		return;
	}

	// Looks for endSprite in the current frame, otherwise
	// Looks for endSprite in the next frame (before D5)
	const bool isOldVersion = g_director->getVersion() < 500;
	Common::Rect endRect;
	if (g_director->getVersion() >= 100)	// VideoWorks always takes the next frame
		endRect = score->_channels[endSpriteId]->getBbox();

	if (endRect.isEmpty() && isOldVersion) {
		if ((uint)curFrame + 1 < score->getFramesNum()) {
			Frame *nextFrame = score->getFrameData(curFrame + 1);
			if (nextFrame) {
				Channel endChannel(nullptr, nextFrame->_sprites[endSpriteId]);
				endRect = endChannel.getBbox();
				delete nextFrame;
			}
		}
	}

	if (endRect.isEmpty() && isOldVersion) {
		if ((uint)curFrame - 1 > 0) {
			Frame *prevFrame = score->getFrameData(curFrame - 1);
			if (prevFrame) {
				Channel endChannel(nullptr, prevFrame->_sprites[endSpriteId]);
				endRect = endChannel.getBbox();
				delete prevFrame;
			}
		}
	}

	const bool isVisible = !endRect.isEmpty();
	if (!isVisible) {
		warning("b_zoomBox: unknown end sprite #%d", endSpriteId);
		if (isOldVersion)
			return;
	}

	Common::Point stageOffset;
	if (Director::g_director->desktopEnabled()) {
		Director::Datum stageRect = Director::g_director->getStage()->getStageRect();
		stageOffset = Common::Point(stageRect.u.farr->arr[0].asInt(), stageRect.u.farr->arr[1].asInt());
		startRect.translate(stageOffset.x, stageOffset.y);
		endRect.translate(stageOffset.x, stageOffset.y);
	}

	const bool isGray = g_director->getVersion() < 700;

	// Up to four boxes are visible, drawing one a second time removes it. The script waits for the end.
	static const byte steps[] = { 1, 2, 3, 4, 1, 5, 2, 6, 3, 7, 4, 8, 5, 6, 7, 8 };
	for (uint i = 0; i < ARRAYSIZE(steps); i++) {
		if (isVisible) {
			// The rounded edges can cross each other, such a box is empty
			Common::Rect box;
			box.left   = startRect.left   + (endRect.left   - startRect.left)   / 8 * steps[i];
			box.top    = startRect.top    + (endRect.top    - startRect.top)    / 8 * steps[i];
			box.right  = startRect.right  + (endRect.right  - startRect.right)  / 8 * steps[i];
			box.bottom = startRect.bottom + (endRect.bottom - startRect.bottom) / 8 * steps[i];

			g_director->_wm->invertOutline(box, isGray, stageOffset);
			g_system->updateScreen();
		}

		g_director->delayMillis(delayTicks * 1000 / 60);
	}
}

void LB::b_updateStage(int nargs) {
	if (g_director->getGameGID() == GID_TEST) {
		warning("b_updateStage: Skipping due to tests");

		return;
	}

	Movie *movie = g_director->getCurrentMovie();
	if (!movie) {
		warning("b_updateStage: no movie");

		return;
	}

	Score *score = movie->getScore();
	Window *window = movie->getWindow();

	if (score->_disableGoPlayUpdateStage) {
		warning("Lingo::b_updateStage(): ignoring updateStage due to disableGoPlayUpdateStage flag");
		return;
	}

	if (movie->_version >= kFileVer700) {
		// Handlers cannot call this again
		score->_disableGoPlayUpdateStage = true;
		score->runMemberEvents();
		score->_disableGoPlayUpdateStage = false;
	}

	// This also ends the updateLock
	movie->_updateLock = false;

	score->updateStageTempo();
	score->updateWidgets(movie->_videoPlayback);
	if (window->_puppetTransition) {
		window->playTransition(score->getCurrentFrameNum(), kRenderModeNormal, window->_puppetTransition->duration, window->_puppetTransition->area, window->_puppetTransition->chunkSize, window->_puppetTransition->type, score->_currentFrame->_mainChannels.scoreCachedPaletteId, -1, 12, &window->_puppetTransition->xtra);
		delete window->_puppetTransition;
		window->_puppetTransition = nullptr;
	} else {
		movie->getWindow()->render();
	}

	// play any puppet sounds that have been queued
	score->playSoundChannel(true);

	if (score->_cursorDirty) {
		score->renderCursor(movie->getWindow()->getMousePos());
		score->_cursorDirty = false;
	}

	g_director->draw();
	g_lingo->_isStageUpdated = true;

	if (debugChannelSet(-1, kDebugFewFramesOnly)) {
		g_director->_framesRan++;
		warning("LB::b_updateStage(): ran frame %0d", g_director->_framesRan);

		if (g_director->_framesRan > kFewFamesMaxCounter) {
			warning("b_updateStage(): exiting due to debug few frames only");
			score->_playState = kPlayStopped;
		}
	}
}

///////////////////
// Score recording
///////////////////

void LB::b_clearFrame(int nargs) {
	g_director->getCurrentMovie()->getScore()->clearRecordedFrame();
	g_lingo->dropStack(nargs);
}

void LB::b_deleteFrame(int nargs) {
	g_director->getCurrentMovie()->getScore()->deleteRecordedFrame();
	g_lingo->dropStack(nargs);
}

void LB::b_duplicateFrame(int nargs) {
	g_director->getCurrentMovie()->getScore()->insertRecordedFrame();
	g_lingo->dropStack(nargs);
}

void LB::b_insertFrame(int nargs) {
	g_director->getCurrentMovie()->getScore()->insertRecordedFrame();
	g_lingo->dropStack(nargs);
}

void LB::b_updateFrame(int nargs) {
	g_director->getCurrentMovie()->getScore()->updateRecordedFrame();
	g_lingo->dropStack(nargs);
}

///////////////////
// Point
///////////////////
// Points and rects keep the fractions of their arguments in D7+
static Datum popCoordinate() {
	const Datum d = g_lingo->pop();
	return g_director->getVersion() >= 700 && d.type == FLOAT ? d : Datum(d.asInt());
}

void LB::b_point(int nargs) {
	Datum y = popCoordinate();
	Datum x = popCoordinate();
	Datum d;

	d.u.farr = new FArray;

	d.u.farr->arr.push_back(x);
	d.u.farr->arr.push_back(y);
	d.type = POINT;

	g_lingo->push(d);
}

void LB::b_rect(int nargs) {
	Datum d(0);

	if (nargs == 4) {
		Datum bottom = popCoordinate();
		Datum right = popCoordinate();
		Datum top = popCoordinate();
		Datum left = popCoordinate();

		d.u.farr = new FArray;
		d.u.farr->arr.push_back(left);
		d.u.farr->arr.push_back(top);
		d.u.farr->arr.push_back(right);
		d.u.farr->arr.push_back(bottom);
		d.type = RECT;
	} else if (nargs == 2) {
		Datum p2 = g_lingo->pop();
		Datum p1 = g_lingo->pop();

		if (p2.type == POINT && p1.type == POINT) {
			d.u.farr = new FArray;
			d.u.farr->arr.push_back(p1.u.farr->arr[0].asInt());
			d.u.farr->arr.push_back(p1.u.farr->arr[1].asInt());
			d.u.farr->arr.push_back(p2.u.farr->arr[0].asInt());
			d.u.farr->arr.push_back(p2.u.farr->arr[1].asInt());
			d.type = RECT;
		} else
			warning("LB::b_rect: Rect need 2 Point variable as argument");

	} else {
		warning("LB::b_rect: Rect doesn't support %d args", nargs);
		g_lingo->dropStack(nargs);
	}

	g_lingo->push(d);
}


void LB::b_intersect(int nargs) {
	Datum d;
	Datum r2 = g_lingo->pop();
	Datum r1 = g_lingo->pop();
	TYPECHECK(r1, RECT);
	TYPECHECK(r2, RECT);
	Common::Rect rect1(r1.u.farr->arr[0].asInt(), r1.u.farr->arr[1].asInt(), r1.u.farr->arr[2].asInt(), r1.u.farr->arr[3].asInt());
	Common::Rect rect2(r2.u.farr->arr[0].asInt(), r2.u.farr->arr[1].asInt(), r2.u.farr->arr[2].asInt(), r2.u.farr->arr[3].asInt());

	// Return the overlapping area as a rect (rect(0,0,0,0) if none).
	Common::Rect inter = rect1.findIntersectingRect(rect2);

	d.type = RECT;
	d.u.farr = new FArray;
	d.u.farr->arr.push_back(Datum((int)inter.left));
	d.u.farr->arr.push_back(Datum((int)inter.top));
	d.u.farr->arr.push_back(Datum((int)inter.right));
	d.u.farr->arr.push_back(Datum((int)inter.bottom));

	g_lingo->push(d);
}

void LB::b_inflate(int nargs) {
	int inflateHeight = g_lingo->pop().asInt();
	int inflateWidth = g_lingo->pop().asInt();
	Datum sR = g_lingo->pop();

	TYPECHECK(sR, RECT);

	Common::Rect sourceRect(sR.u.farr->arr[0].asInt(),
		                    sR.u.farr->arr[1].asInt(),
		                    sR.u.farr->arr[2].asInt(),
		                    sR.u.farr->arr[3].asInt());

	int inflatedLeft = sourceRect.left - inflateWidth;
	int inflatedTop = sourceRect.top - inflateHeight;
	int inflatedRight = sourceRect.right + inflateWidth;
	int inflatedBottom = sourceRect.bottom + inflateHeight;

	Datum inflatedRect;
	inflatedRect.type = RECT;

	inflatedRect.u.farr = new FArray();
	inflatedRect.u.farr->arr.push_back(Datum(inflatedLeft));
	inflatedRect.u.farr->arr.push_back(Datum(inflatedTop));
	inflatedRect.u.farr->arr.push_back(Datum(inflatedRight));
	inflatedRect.u.farr->arr.push_back(Datum(inflatedBottom));

	g_lingo->push(inflatedRect);
}

void LB::b_inside(int nargs) {
	Datum d;
	Datum r2 = g_lingo->pop();
	Datum p1 = g_lingo->pop();

	// A sprite reference can be void before its init handler runs, giving a void
	// rect; return FALSE rather than aborting the builtin with no value.
	if (p1.type != POINT || r2.type != RECT) {
		warning("LB::b_inside(): expected a point and a rect, got %s and %s", p1.type2str(), r2.type2str());
		d = 0;
		g_lingo->push(d);
		return;
	}

	Common::Rect rect2(r2.u.farr->arr[0].asInt(), r2.u.farr->arr[1].asInt(), r2.u.farr->arr[2].asInt(), r2.u.farr->arr[3].asInt());
	Common::Point point1(p1.u.farr->arr[0].asInt(), p1.u.farr->arr[1].asInt());

	d = rect2.contains(point1);

	g_lingo->push(d);
}

void LB::b_map(int nargs) {
	Datum toRect = g_lingo->pop();
	Datum fromRect = g_lingo->pop();
	Datum srcArr = g_lingo->pop();

	if (!(toRect.type == RECT || (toRect.type == ARRAY && toRect.u.farr->arr.size() == 4)) ||
		!(fromRect.type == RECT || (fromRect.type == ARRAY && fromRect.u.farr->arr.size() == 4))) {
		warning("LB::b_map(): Invalid Datum Type of source and destination Rects");
		return;
	}

	if (!(srcArr.type == POINT ||
		srcArr.type == RECT ||
		(srcArr.type == ARRAY && (srcArr.u.farr->arr.size() == 2 || srcArr.u.farr->arr.size() == 4)))) {
		warning("LB::b_map(): Invalid Datum type of input Point / Rect");
		return;
	}

	// Up to D6 the Mac rounds, all others cut the fraction
	const bool rounds = g_director->getVersion() < 700 && g_director->getPlatform() == Common::kPlatformMacintosh;
	const Common::Array<Datum> &src = srcArr.u.farr->arr, &from = fromRect.u.farr->arr, &to = toRect.u.farr->arr;
	Datum d;
	d.type = src.size() == 4 ? RECT : POINT;
	d.u.farr = new FArray();

	for (uint i = 0; i < src.size(); i++) {
		const int axis = i % 2; // x or y
		const int fromSize = from[axis + 2].asInt() - from[axis].asInt();
		const int toSize = to[axis + 2].asInt() - to[axis].asInt();
		const int scaled = (src[i].asInt() - from[axis].asInt()) * toSize;
		int res = 0;
		if (fromSize)
			res = to[axis].asInt() + (rounds ? (int)round((double)scaled / fromSize) : scaled / fromSize);
		d.u.farr->arr.push_back(res);
	}

	g_lingo->push(d);
}

void LB::b_offsetRect(int nargs) {
	Datum vert = g_lingo->pop();
	Datum hori = g_lingo->pop();
	Datum rect = g_lingo->pop();

	if (!vert.isNumeric() || !hori.isNumeric() ||
		!(rect.type == RECT || (rect.type == ARRAY && rect.u.farr->arr.size() >= 4))) {
		warning(" LB::b_offsetRect(): Invalid DatumType of inputs");
		g_lingo->push(rect);
		return;
	}

	// Positive values move to the right and down. The original does not change.
	Datum res;
	res.type = RECT;
	res.u.farr = new FArray();
	for (uint i = 0; i < 4; i++)
		res.u.farr->arr.push_back(rect.u.farr->arr[i].asInt() + (i % 2 ? vert : hori).asInt());

	g_lingo->push(res);
}

void LB::b_union(int nargs) {
	if (nargs != 2) {
		warning("Wrong number of arguments for b_union: Expected 2, got %d", nargs);
		g_lingo->dropStack(nargs);
		g_lingo->push(Datum(0));
		return;
	}

	Datum rect1 = g_lingo->pop();
	Datum rect2 = g_lingo->pop();

	if (rect1.type != RECT || rect2.type != RECT) {
		warning("Wrong type of arguments for b_union");
		g_lingo->push(Datum(0));
		return;
	}

	Datum res;
	res.type = RECT;

	res.u.farr = new FArray();
	res.u.farr->arr.push_back(Datum(MIN(rect1.u.farr->arr[0].asInt(), rect2.u.farr->arr[0].asInt())));
	res.u.farr->arr.push_back(Datum(MIN(rect1.u.farr->arr[1].asInt(), rect2.u.farr->arr[1].asInt())));
	res.u.farr->arr.push_back(Datum(MAX(rect1.u.farr->arr[2].asInt(), rect2.u.farr->arr[2].asInt())));
	res.u.farr->arr.push_back(Datum(MAX(rect1.u.farr->arr[3].asInt(), rect2.u.farr->arr[3].asInt())));

	g_lingo->push(res);
}


///////////////////
// Sound
///////////////////
void LB::b_beep(int nargs) {
	int repeat = 1;
	if (nargs == 1) {
		Datum d = g_lingo->pop();
		repeat = d.u.i;
	}
	g_lingo->func_beep(repeat);
}

// Only for sprites, sound channels have a method
void LB::b_isPastCuePoint(int nargs) {
	if (nargs != 2) {
		g_lingo->dropStack(nargs);
		g_lingo->lingoError("isPastCuePoint: Handler not defined");
		g_lingo->pushVoid();
		return;
	}

	const Datum cuePoint = g_lingo->pop();
	const Datum source = g_lingo->pop();
	if (source.type == SPRITEREF) {
		Sprite *sprite = g_director->getCurrentMovie()->getScore()->getSpriteById(source.u.i);
		if (sprite && sprite->_cast && sprite->_cast->_type == kCastDigitalVideo) {
			DigitalVideoCastMember *video = static_cast<DigitalVideoCastMember *>(sprite->_cast);
			g_lingo->push(Datum(isPastCuePoint(video->getCuePoints(), cuePoint, 0, video->getMovieCurrentTimeMillis(), false)));
			return;
		}
	}

	g_lingo->lingoError("isPastCuePoint: Handler not defined");
	g_lingo->pushVoid();
}

void LB::b_mci(int nargs) {
	Datum d = g_lingo->pop();

	g_lingo->func_mci(d.asString());
}

void LB::b_mciwait(int nargs) {
	Datum d = g_lingo->pop();

	g_lingo->func_mciwait(d.asString());
}

static int getDefaultFadeTicks(const Score *score) {
	// Independent of the tempo at least since then
	if (g_director->getVersion() >= 850)
		return 60;
	return 15 * MAX(60 / MAX<int>(score->_currentFrameRate, 1), 1);
}

void LB::b_sound(int nargs) {
	// Builtin function for sound as used by the Director bytecode engine.
	//
	// Accepted arguments:
	// "close", INT soundChannel
	// "fadeIn", INT soundChannel(, INT ticks)
	// "fadeOut", INT soundChannel(, INT ticks)
	// "playFile", INT soundChannel, STRING fileName
	// "stop", INT soundChannel

	if (nargs < 2 || nargs > 3) {
		warning("b_sound: expected 2 or 3 args, not %d", nargs);
		g_lingo->dropStack(nargs);

		return;
	}

	int ticks;
	Datum secondArg = g_lingo->pop();
	Datum firstArg = g_lingo->pop();
	Datum verb;
	if (nargs > 2) {
		verb = g_lingo->pop();
	} else {
		verb = firstArg;
		firstArg = secondArg;
	}

	if (verb.type != STRING && verb.type != SYMBOL) {
		warning("b_sound: verb arg should be of type STRING, not %s", verb.type2str());
		return;
	}

	DirectorSound *soundManager = g_director->getCurrentWindow()->getSoundManager();
	Score *score = g_director->getCurrentMovie()->getScore();

	if (verb.u.s->equalsIgnoreCase("close") || verb.u.s->equalsIgnoreCase("stop")) {
		if (nargs != 2) {
			warning("sound %s: expected 1 argument, got %d", verb.u.s->c_str(), nargs - 1);
			return;
		}

		TYPECHECK(firstArg, INT);
		soundManager->stopSound(firstArg.u.i);
	} else if (verb.u.s->equalsIgnoreCase("fadeIn")) {
		if (nargs > 2) {
			TYPECHECK2(secondArg, INT, FLOAT);
			ticks = secondArg.asInt();
		} else {
			ticks = getDefaultFadeTicks(score);
		}

		TYPECHECK(firstArg, INT);
		soundManager->registerFade(firstArg.u.i, true, ticks);
		score->_activeFade = true;
		return;
	} else if (verb.u.s->equalsIgnoreCase("fadeOut")) {
		if (nargs > 2) {
			TYPECHECK2(secondArg, INT, FLOAT);
			ticks = secondArg.asInt();
		} else {
			ticks = getDefaultFadeTicks(score);
		}

		TYPECHECK2(firstArg, INT, FLOAT);
		soundManager->registerFade(firstArg.asInt(), false, ticks);
		score->_activeFade = true;
		return;
	} else if (verb.u.s->equalsIgnoreCase("playFile")) {
		ARGNUMCHECK(3)

		TYPECHECK(firstArg, INT);
		TYPECHECK(secondArg, STRING);

		soundManager->playFile(*secondArg.u.s, firstArg.u.i);
	} else {
		warning("b_sound: unknown verb %s", verb.u.s->c_str());
	}
}

void LB::b_soundBusy(int nargs) {
	DirectorSound *sound = g_director->getCurrentWindow()->getSoundManager();
	Datum whichChannel = g_lingo->pop();

	// Horror Tour 2 calls this with a void argument
	TYPECHECK2(whichChannel, INT, VOID);
	int channel = whichChannel.u.i;
	if (whichChannel.type == VOID || channel == 0) {
		channel = 1;
	}

	bool isBusy = sound->isChannelActive(channel);
	Datum result;
	result.type = INT;
	result.u.i = isBusy ? 1 : 0;
	g_lingo->push(result);
}

///////////////////
// Constants
///////////////////
void LB::b_backspace(int nargs) {
	g_lingo->push(Datum(Common::String("\b")));
}

void LB::b_empty(int nargs) {
	g_lingo->push(Datum(Common::String("")));
}

void LB::b_enter(int nargs) {
	g_lingo->push(Datum(Common::String("\03")));
}

void LB::b_false(int nargs) {
	g_lingo->push(Datum(0));
}

void LB::b_quote(int nargs) {
	g_lingo->push(Datum(Common::String("\"")));
}

void LB::b_returnconst(int nargs) {
	g_lingo->push(Datum(Common::String("\r")));
}

void LB::b_space(int nargs) {
	g_lingo->push(Datum(Common::String(" ")));
}

void LB::b_tab(int nargs) {
	g_lingo->push(Datum(Common::String("\t")));
}

void LB::b_true(int nargs) {
	g_lingo->push(Datum(1));
}

void LB::b_version(int nargs) {
	g_lingo->push(getVersionString());
}

///////////////////
// References
///////////////////
void LB::b_castLib(int nargs) {
	Datum d = g_lingo->pop();
	Movie *movie = g_director->getCurrentMovie();
	int id = -1;
	if (d.type == STRING)
		id = movie->getCastLibIDByName(*d.u.s);
	else if (d.isNumeric())
		id = d.asInt();

	if (!movie->getCasts()->contains(id)) {
		if (!movie->_executionStyle10)
			g_lingo->lingoError("Movie cast not found: %s", d.asString(true).c_str());
		g_lingo->push(Datum());
		return;
	}

	Datum res(id);
	res.type = CASTLIBREF;
	g_lingo->push(res);
}

void LB::b_member(int nargs) {
	CastMemberID res;
	if (nargs == 1) {
		Datum member = g_lingo->pop();
		res = member.asMemberID();
	} else if (nargs == 2) {
		if (g_director->getVersion() < 500) {
			warning("b_member: included a castLib argument! These aren't supposed to exist until D5");
		}
		Datum library = g_lingo->pop();
		Datum member = g_lingo->pop();
		res = g_lingo->toCastMemberID(member, library);
	}

	if (res.member < 0 && g_director->getCurrentMovie()->_executionStyle10) {
		g_lingo->pushVoid();
		return;
	}

	if (res.member > g_lingo->getMembersNum(res.castLib)) {
		// D6 and up does not error on non-existing cast members
		if (g_director->getVersion() < 600) {
			debugC(5, kDebugLingoExec, "b_member: Cast member ID %s out of range! In real D5 this would cause Lingo errors for some use cases", res.asString().c_str());
		}
	}
	g_lingo->push(res);
}

void LB::b_script(int nargs) {
	CastMemberID memberID;
	if (nargs == 1) {
		Datum member = g_lingo->pop();
		if (member.type == OBJECT) {
			// Also written "the script of object", for an instance or a script
			ScriptContext *instance = member.u.obj->getObjType() == kScriptObj ? static_cast<ScriptContext *>(member.u.obj) : nullptr;
			if (!instance || !instance->getCast()) {
				g_lingo->lingoError("Script cast member not found");
				g_lingo->push(Datum());
				return;
			}

			memberID = CastMemberID(instance->_id, instance->getCast()->_castLibID);
		} else {
			memberID = member.asMemberID();
		}
	} else if (nargs == 2) {
		Datum library = g_lingo->pop();
		Datum member = g_lingo->pop();
		memberID = g_lingo->toCastMemberID(member, library);
	}
	CastMember *cast = g_director->getCurrentMovie()->getCastMember(memberID);

	if (cast) {
		ScriptContext *script = nullptr;

		if (cast->_type == kCastLingoScript) {
			// script cast can be either a movie script, score script, or parent script (D5+)
			script = g_director->getCurrentMovie()->getScriptContext(kMovieScript, memberID);
			if (!script)
				script = g_director->getCurrentMovie()->getScriptContext(kScoreScript, memberID);
			if (!script)
				script = g_director->getCurrentMovie()->getScriptContext(kParentScript, memberID);
		} else {
			script = g_director->getCurrentMovie()->getScriptContext(kCastScript, memberID);
		}

		if (script) {
			g_lingo->push(script);
			return;
		}
	}
	warning("b_script(): No script context found for '%s'", memberID.asString().c_str());
	g_lingo->push(Datum());
}

void LB::b_sprite(int nargs) {
	Datum d = g_lingo->pop();
	Datum res;
	if (d.type == SPRITEREF) {
		g_lingo->push(d);
		return;
	} else if (d.type != STRING) {
		res = Datum(d.asInt());
	} else {
		res = Datum(g_director->getCurrentMovie()->getScore()->getSpriteByName(d.asString()));
		if (!res.u.i)
			res.u.i = 1;
	}

	res.type = SPRITEREF;
	g_lingo->push(res);
}

void LB::b_channel(int nargs) {
	const Datum d = g_lingo->pop();
	const int channelId = d.type == STRING ? g_director->getCurrentMovie()->getScore()->getChannelByName(d.asString()) : d.asInt();
	g_lingo->push(d.type == STRING && !channelId ? Datum() : Datum(new ChannelObject(channelId)));
}

void LB::b_window(int nargs) {
	if (!nargs && g_director->getVersion() >= 1000) {
		g_lingo->push(Datum(new ConstructorObject("window")));
		return;
	}
	ARGNUMCHECK(1);

	Datum d = g_lingo->pop();
	FArray *windowList = g_lingo->_windowList.u.farr;

	// Refer window by-indexing, lingo can request using "window #index" where #index is the index of window that is previously
	// created, in tutorial workshop `rect of window`, a window is created using 'open(window "ball")' and the same window is
	// referenced by 'window 1', ie 'put the rect of window 1 into field 9'
	if (d.type == INT || d.type == FLOAT) {
		int windowIndex = d.asInt() - 1;

		if (windowIndex >= 0 && windowIndex < (int)windowList->arr.size()) {
			if (windowList->arr[windowIndex].type == OBJECT && windowList->arr[windowIndex].u.obj->getObjType() == kWindowObj) {
				Window *window = static_cast<Window *>(windowList->arr[windowIndex].u.obj);
				g_lingo->push(window);
				return;
			}
		} else {
			// Only names create a window
			g_lingo->lingoError("Window not found: %d", windowIndex + 1);
			g_lingo->push(Datum());
			return;
		}
	}

	Common::String windowName = d.asString();
	if (g_director->getCurrentMovie()->_executionStyle10) {
		// Only window().new() creates one
		Datum none;
		const Datum windows = g_lingo->getTheEntity(kTheWindowList, none, kTheNOField);
		for (auto &it : windows.u.farr->arr) {
			if (it.type == OBJECT && it.u.obj->getObjType() == kWindowObj && it.u.obj->getField(kTheName).asString().equalsIgnoreCase(windowName)) {
				g_lingo->push(it);
				return;
			}
		}

		g_lingo->pushVoid();
		return;
	}

	Window *window = g_director->getOrCreateWindow(windowName);
	bool isNewWindow = true;
	for (auto &it : windowList->arr) {
		if (it.type == OBJECT && it.u.obj == window) {
			isNewWindow = false;
			break;
		}
	}
	if (isNewWindow)
		windowList->arr.push_back(Datum(window));

	g_lingo->push(window);
}

void LB::b_windowPresent(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	bool present = false;
	for (auto &it : g_lingo->_windowList.u.farr->arr) {
		if (it.type == OBJECT && it.u.obj->getObjType() == kWindowObj)
			present |= static_cast<Window *>(it.u.obj)->getName().equalsIgnoreCase(name);
	}
	g_lingo->push(Datum(present));
}

// "put value into member x" and its variants are compiled to these since D7
static void putContents(void (*put)()) {
	Datum value = g_lingo->pop();
	Datum target = g_lingo->pop();
	if (!target.isCastRef() && target.type != CHUNKREF) {
		g_lingo->lingoError("Wrong type");
		return;
	}

	if (put == LC::c_assign && value.isVoid() && target.type == CHUNKREF && g_lingo->isTextXtraRef(target)) {
		g_lingo->push(target);
		LC::c_delete();
		return;
	}

	g_lingo->push(value);
	g_lingo->push(target);
	put();
}

// "delete text.word[2]"
void LB::b_delete(int nargs) {
	LC::c_delete();
}

void LB::b_setContents(int nargs) {
	putContents(LC::c_assign);
}

void LB::b_setContentsAfter(int nargs) {
	putContents(LC::c_putafter);
}

void LB::b_setContentsBefore(int nargs) {
	putContents(LC::c_putbefore);
}

// For the functions "member.charPosToLoc(5)" and so on
static TextCastMember *popField(int nargs, Datum &value) {
	const Datum id = nargs == 2 ? g_lingo->peek(1) : Datum();
	CastMember *member = id.isCastRef() ? g_director->getCurrentMovie()->getCastMember(id.asMemberID()) : nullptr;
	if (!member || !member->isField())
		return nullptr;
	value = g_lingo->pop();
	g_lingo->pop();
	return (TextCastMember *)member;
}

static TextXtraCastMember *popTextXtra(const char *name, int nargs, Datum &value) {
	int start, end;
	TextXtraCastMember *member = nargs == 2 ? g_lingo->getTextXtraRange(g_lingo->peek(1), start, end) : nullptr;
	if (!member) {
		g_lingo->printSTUBWithArglist(name, nargs);
		g_lingo->dropStack(nargs);
		return nullptr;
	}

	value = g_lingo->pop();
	g_lingo->pop();

	return member;
}

void LB::b_charPosToLoc(int nargs) {
	Datum value;
	if (TextCastMember *field = popField(nargs, value)) {
		g_lingo->push(Datum(field->getCharLocation(value.asInt())));
		return;
	}

	TextXtraCastMember *member = popTextXtra("b_charPosToLoc", nargs, value);
	Datum res(member ? member->getCharLocation(value.asInt()) : Common::Point(0, 0));
	g_lingo->push(res);
}

void LB::b_linePosToLocV(int nargs) {
	Datum value;
	if (TextCastMember *field = popField(nargs, value)) {
		g_lingo->push(Datum(field->getLineLocation(value.asInt())));
		return;
	}

	TextXtraCastMember *member = popTextXtra("b_linePosToLocV", nargs, value);
	Datum res(member ? member->getLineLocation(value.asInt()) : 0);
	g_lingo->push(res);
}

void LB::b_locToCharPos(int nargs) {
	Datum value;
	if (TextCastMember *field = popField(nargs, value)) {
		g_lingo->push(Datum(field->getCharAt(value.asPoint())));
		return;
	}

	TextXtraCastMember *member = popTextXtra("b_locToCharPos", nargs, value);
	Datum res(member ? member->getCharAt(value.asPoint()) : 0);
	g_lingo->push(res);
}

void LB::b_locVToLinePos(int nargs) {
	Datum value;
	if (TextCastMember *field = popField(nargs, value)) {
		g_lingo->push(Datum(field->getLineAt(value.asInt())));
		return;
	}

	TextXtraCastMember *member = popTextXtra("b_locVToLinePos", nargs, value);
	Datum res(member ? member->getLineAt(value.asInt()) : 0);
	g_lingo->push(res);
}

// The functions "sprite.pointToChar(point)" and so on. The point is on the Stage.
static void pushPartAt(TextXtraCastMember::PointPart part) {
	const Common::Point location = g_lingo->pop().asPoint();
	const Datum sprite = g_lingo->pop();
	const int spriteId = sprite.type == SPRITEREF ? sprite.u.i : sprite.asInt();
	Channel *channel = spriteId > 0 ? g_director->getCurrentMovie()->getScore()->getChannelById(spriteId) : nullptr;
	const int nothing = part == TextXtraCastMember::kPointHyperlink ? 0 : -1;
	if (!channel || !channel->_sprite->_cast) {
		g_lingo->push(nothing);
		return;
	}

	const Common::Rect bbox = channel->getBbox();
	TextXtraCastMember *member = dynamic_cast<TextXtraCastMember *>(channel->_sprite->_cast);
	if (member && channel->_sprite->isDistorted()) {
		const Common::Point point = TextXtra::getTextLocation(channel, location);
		const Common::Rect rect = member->getInitialRect();
		const bool isInText = Common::Rect(rect.width(), rect.height()).contains(point);
		g_lingo->push(isInText ? member->getPartAt(point + Common::Point(0, member->getScrollTop()), part) : nothing);
		return;
	}

	if (!member)
		warning("STUB: pointToChar() and so on are only supported for text cast members");
	const int right = bbox.left + (member && member->hasScrollBar() ? MIN<int>(member->_initialRect.width(), bbox.width()) : bbox.width());
	const bool isInside = location.x >= bbox.left && location.x <= right && location.y >= bbox.top && location.y <= bbox.bottom;
	g_lingo->push(member && isInside ? member->getPartAt(location - Common::Point(bbox.left, bbox.top - member->getScrollTop()), part) : nothing);
}

// The functions "sprite.mapStageToMember(point)" and "sprite.mapMemberToStage(point)", VOID for points outside
static void mapSpritePoint(bool isToStage) {
	const Datum location = g_lingo->pop();
	const Datum sprite = g_lingo->pop();
	const int spriteId = sprite.type == SPRITEREF ? sprite.u.i : sprite.asInt();
	if (location.type != POINT) {
		g_lingo->lingoError("mapStageToMember(), mapMemberToStage(): Point expected");
		g_lingo->push(Datum());
		return;
	}

	Channel *channel = spriteId > 0 ? g_director->getCurrentMovie()->getScore()->getChannelById(spriteId) : nullptr;
	if (!channel || !channel->_sprite->_cast) {
		g_lingo->push(Datum());
		return;
	}

	const Common::Rect rect = channel->_sprite->_cast->_initialRect;
	const Common::Point point = location.asPoint();
	Datum id(spriteId);
	const Datum corners = g_lingo->getTheEntity(kTheSprite, id, kTheQuad);
	double quad[8];
	for (int i = 0; i < 8; i++)
		quad[i] = corners.u.farr->arr[i / 2].u.farr->arr[i % 2].asFloat();

	double u, v, x, y;
	if (isToStage) {
		if (!rect.contains(point)) {
			g_lingo->push(Datum());
			return;
		}

		u = (double)(point.x - rect.left) / rect.width();
		v = (double)(point.y - rect.top) / rect.height();
		x = (1 - v) * ((1 - u) * quad[0] + u * quad[2]) + v * ((1 - u) * quad[6] + u * quad[4]);

		y = (1 - v) * ((1 - u) * quad[1] + u * quad[3]) + v * ((1 - u) * quad[7] + u * quad[5]);
	} else {
		if (!getPlaceInQuad(quad, point.x, point.y, u, v)) {
			g_lingo->push(Datum());
			return;
		}

		x = rect.left + u * rect.width();
		y = rect.top + v * rect.height();
	}

	const double half = 0.5 + 1e-6;
	g_lingo->push(Datum(Common::Point((int16)(x + half), (int16)(y + half))));
}

void LB::b_mapMemberToStage(int nargs) {
	mapSpritePoint(true);
}

void LB::b_mapStageToMember(int nargs) {
	mapSpritePoint(false);
}

// The key of a character on an American keyboard, with or without shift
static int getKeyOfChar(byte c) {
	const char *const shifted = "!@#$%^&*()_+{}|:\"<>?~", *const plain = "1234567890-=[]\\;',./`";
	if (const char *found = c ? strchr(shifted, c) : nullptr)
		return plain[found - shifted];

	switch (c) {
	case 0:
	case 127:
		return Common::KEYCODE_INVALID;
	case 8:
	case 9:
	case 13:
	case 27:
		return c;
	case 28:
		return Common::KEYCODE_LEFT;
	case 29:
		return Common::KEYCODE_RIGHT;
	case 30:
		return Common::KEYCODE_UP;
	case 31:
		return Common::KEYCODE_DOWN;
	default:
		// Control characters are the letters
		return c < 27 ? c + 'a' - 1 : tolower(c);
	}
}

void LB::b_keyPressed(int nargs) {
	const Datum d = g_lingo->pop().eval();
	bool found = false;

	if (d.type == INT) {
		for (auto &key : g_director->_pressedKeys)
			found |= g_director->_KeyCodes.contains(key._key) && g_director->_KeyCodes[key._key] == d.u.i;
	} else if (d.type == STRING) {
		const Common::String text = d.asString();
		found = !text.empty() && g_director->_pressedKeys.contains(getKeyOfChar(text[0]));
	} else {
		g_lingo->lingoError("keyPressed: Wrong type");
	}

	g_lingo->push(Datum((int)found));
}

void LB::b_pointInHyperlink(int nargs) {
	pushPartAt(TextXtraCastMember::kPointHyperlink);
}

void LB::b_pointToChar(int nargs) {
	pushPartAt(TextXtraCastMember::kPointChar);
}

void LB::b_pointToItem(int nargs) {
	pushPartAt(TextXtraCastMember::kPointItem);
}

void LB::b_pointToLine(int nargs) {
	pushPartAt(TextXtraCastMember::kPointLine);
}

void LB::b_pointToWord(int nargs) {
	pushPartAt(TextXtraCastMember::kPointWord);
}

static void scrollText(const char *name, bool byPage) {
	const int count = g_lingo->pop().asInt();
	CastMemberID id = g_lingo->pop().asMemberID();
	CastMember *cast = g_director->getCurrentMovie()->getCastMember(id);
	if (!cast) {
		g_lingo->lingoError("%s: Could not resolve cast member %s", name, id.asString().c_str());
	} else if (TextXtraCastMember *text = dynamic_cast<TextXtraCastMember *>(cast)) {
		byPage ? text->scrollByPage(count) : text->scrollByLine(count);
	} else if (cast->_type != kCastText) {
		g_lingo->lingoError("%s: Expected cast member %s to be text, got %s", name, id.asString().c_str(), castType2str(cast->_type));
	} else {
		TextCastMember *field = (TextCastMember *)cast;
		byPage ? field->scrollByPage(count) : field->scrollByLine(count);
	}
}

void LB::b_scrollByLine(int nargs) {
	ARGNUMCHECK(2);
	scrollText("b_scrollByLine", false);
}

void LB::b_scrollByPage(int nargs) {
	ARGNUMCHECK(2);
	scrollText("b_scrollByPage", true);
}

void LB::b_lineHeight(int nargs) {
	Datum lineNum = g_lingo->pop();
	Datum castRef = g_lingo->pop();

	if (castRef.type != CASTREF) {
		g_lingo->lingoError("Incorrect argument type for lineHeight");
		g_lingo->push(1);
        return;
	}

	CastMember *member = g_director->getCurrentMovie()->getCastMember(*castRef.u.cast);

	if (!member->isField()) {
		g_lingo->lingoError("Incorrect member type for lineHeight");
		g_lingo->push(1);
		return;
	}

	// MacText::getLineHeigt() is zero-indexed, we are one-indexed
	int lineHeight = ((TextCastMember *)member)->getLineHeight(lineNum.u.i - 1);
	g_lingo->push(lineHeight);
}

void LB::b_numberofchars(int nargs) {
	Datum d = g_lingo->pop();
	LC::checkChunkSource(d);
	Datum chunkRef = LC::lastChunk(kChunkChar, d);
	g_lingo->push(chunkRef.u.cref->startChunk);
}

void LB::b_numberofitems(int nargs) {
	Datum d = g_lingo->pop();
	LC::checkChunkSource(d);
	Datum chunkRef = LC::lastChunk(kChunkItem, d);
	g_lingo->push(chunkRef.u.cref->startChunk);
}

void LB::b_numberoflines(int nargs) {
	Datum d = g_lingo->pop();
	LC::checkChunkSource(d);
	Datum chunkRef = LC::lastChunk(kChunkLine, d);
	g_lingo->push(chunkRef.u.cref->startChunk);
}

void LB::b_numberofwords(int nargs) {
	Datum d = g_lingo->pop();
	LC::checkChunkSource(d);
	Datum chunkRef = LC::lastChunk(kChunkWord, d);
	g_lingo->push(chunkRef.u.cref->startChunk);
}

// The video of a member or a sprite
static DigitalVideoCastMember *getVideo(const Datum &d, const char *function) {
	CastMember *member = nullptr;
	if (d.type == SPRITEREF) {
		Sprite *sprite = g_director->getCurrentMovie()->getScore()->getSpriteById(d.u.i);
		member = sprite ? sprite->_cast : nullptr;
	} else {
		member = g_director->getCurrentMovie()->getCastMember(d.asMemberID());
	}

	if (!member || member->_type != kCastDigitalVideo) {
		g_lingo->lingoError("%s: %s is not a digital video", function, d.asString(true).c_str());
		return nullptr;
	}
	return static_cast<DigitalVideoCastMember *>(member);
}

void LB::b_trackCount(int nargs) {
	DigitalVideoCastMember *video = getVideo(g_lingo->pop(), "trackCount");
	g_lingo->push(video ? video->getTrackCount() : 0);
}

void LB::b_trackStartTime(int nargs) {
	const int track = g_lingo->pop().asInt();
	DigitalVideoCastMember *video = getVideo(g_lingo->pop(), "trackStartTime");
	g_lingo->push(video ? video->getTrackTime(track, false) : 0);
}

void LB::b_trackStopTime(int nargs) {
	const int track = g_lingo->pop().asInt();
	DigitalVideoCastMember *video = getVideo(g_lingo->pop(), "trackStopTime");
	g_lingo->push(video ? video->getTrackTime(track, true) : 0);
}

void LB::b_trackType(int nargs) {
	const int track = g_lingo->pop().asInt();
	DigitalVideoCastMember *video = getVideo(g_lingo->pop(), "trackType");
	const char *type = video ? video->getTrackType(track) : nullptr;
	if (!type) {
		g_lingo->pushVoid();
		return;
	}

	Datum result(type);
	result.type = SYMBOL;
	g_lingo->push(result);
}

void LB::b_trackEnabled(int nargs) {
	const int track = g_lingo->pop().asInt();
	DigitalVideoCastMember *video = getVideo(g_lingo->pop(), "trackEnabled");
	g_lingo->push(video && video->getTrackEnabled(track) ? 1 : 0);
}

void LB::b_setTrackEnabled(int nargs) {
	const bool isEnabled = g_lingo->pop().asInt();
	const int track = g_lingo->pop().asInt();
	if (DigitalVideoCastMember *video = getVideo(g_lingo->pop(), "setTrackEnabled"))
		video->setTrackEnabled(track, isEnabled);
}

static void findTrackSample(bool isForward, bool onlyKeyFrames, const char *function) {
	const int track = g_lingo->pop().asInt();
	DigitalVideoCastMember *video = getVideo(g_lingo->pop(), function);
	g_lingo->push(video ? video->findTrackSample(track, isForward, onlyKeyFrames) : 0);
}

void LB::b_trackNextKeyTime(int nargs) {
	findTrackSample(true, true, "trackNextKeyTime");
}

void LB::b_trackNextSampleTime(int nargs) {
	findTrackSample(true, false, "trackNextSampleTime");
}

void LB::b_trackPreviousKeyTime(int nargs) {
	findTrackSample(false, true, "trackPreviousKeyTime");
}

void LB::b_trackPreviousSampleTime(int nargs) {
	findTrackSample(false, false, "trackPreviousSampleTime");
}

void LB::b_trackText(int nargs) {
	const int track = g_lingo->pop().asInt();
	DigitalVideoCastMember *video = getVideo(g_lingo->pop(), "trackText");
	const char *type = video ? video->getTrackType(track) : nullptr;
	if (type && !strcmp(type, "text"))
		g_lingo->push(video->getTrackText(track));
	else
		g_lingo->pushVoid();
}

void LB::b_scummvmassert(int nargs) {
	Datum line = g_lingo->pop();
	Datum d = g_lingo->pop();

	if (d.asInt() == 0) {
		warning("BUILDBOT: LB::b_scummvmassert: is false at line %d", line.asInt());
	}
	if (debugChannelSet(-1, kDebugLingoStrict)) {
		assert(d.asInt() != 0);
	}
}

void LB::b_scummvmassertequal(int nargs) {
	Datum line = g_lingo->pop();
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();

	int result;

	if (d1.type == ARRAY && d2.type == ARRAY) {
		result = LC::eqData(d1, d2).u.i;
	} else if (d1.type == PARRAY && d2.type == PARRAY) {
		result = LC::eqData(d1, d2).u.i;
	} else if (d1.type == FLOAT && d2.type == FLOAT) {
		// Use tolerance
		result = (ABS(d1.asFloat() - d2.asFloat()) < 0.000001) ? 1 : 0;
	} else {
		result = (d1 == d2);
	}

	if (!result) {
		warning("BUILDBOT: LB::b_scummvmassertequal: %s is not equal %s at line %d", formatStringForDump(d1.asString()).c_str(), formatStringForDump(d2.asString()).c_str(), line.asInt());
	}
	if (debugChannelSet(-1, kDebugLingoStrict)) {
		assert(result == 1);
	}
}

void LB::b_scummvmNoFatalError(int nargs) {
	Datum flag = g_lingo->pop();

	g_director->_noFatalLingoError = (flag.asInt() != 0);

	debug("> scummvmNoFatalEror is set to %d", g_director->_noFatalLingoError);
}

void LB::b_getVolumes(int nargs) {
	// Right now, only "Journeyman Project 2: Buried in Time" is known to check
	// for its volume name.
	Datum d;
	d.type = ARRAY;
	d.u.farr = new FArray;
	d.u.farr->arr.push_back(Datum("Buried in Time\252 1"));

	g_lingo->push(d);
}

void LB::b_beginRecording(int nargs) {
	g_director->getCurrentMovie()->getScore()->beginRecording();
	g_lingo->dropStack(nargs);
}

void LB::b_endRecording(int nargs) {
	g_director->getCurrentMovie()->getScore()->endRecording();
	g_lingo->dropStack(nargs);
}

void LB::b_flushInputEvents(int nargs) {
	g_lingo->push(g_director->flushInputEvents() ? 1 : 0);
}

void LB::b_mergeDisplayTemplate(int nargs) {
	if (nargs == 1) {
		const Datum list = g_lingo->pop();
		WindowOptions::merge(WindowOptions::getTemplate(g_director->getCurrentWindow()).u.obj, list);
	} else {
		g_lingo->dropStack(nargs);
		g_lingo->lingoError("One parameter expected");
	}
}

// Shockwave D6
void LB::b_externalParamCount(int nargs) {
	// Only the page of a browser has parameters
	g_lingo->push(0);
}

void LB::b_externalParamName(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
}

void LB::b_externalParamValue(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
}

void LB::b_frameReady(int nargs) {
	// Movies are never streamed, so everything is there
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(1));
}

void LB::b_getPref(int nargs) {
	const Common::String fileName = getPrefFileName(g_lingo->pop());

	// Not openForLoading(), which takes texts like "80" for compressed files and refuses those of one character
	Common::ScopedPtr<Common::SeekableReadStream> file(fileName.empty() ? nullptr : g_system->getSavefileManager()->openRawFile(fileName));
	if (!file) {
		g_lingo->pushVoid();
		return;
	}

	g_lingo->push(file->readString(0, file->size()).decode(getPrefEncoding()).encode(Common::kUtf8));
}

void LB::b_netPresent(int nargs) {
	// Once NETLINGO.X32 is implmemented, this should return 1
	g_lingo->printSTUBWithArglist("b_netPresent", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

} // End of namespace Director
