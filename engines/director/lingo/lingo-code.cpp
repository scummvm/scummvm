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

// Heavily inspired by hoc
// Copyright (C) AT&T 1995
// All Rights Reserved
//
// Permission to use, copy, modify, and distribute this software and
// its documentation for any purpose and without fee is hereby
// granted, provided that the above copyright notice appear in all
// copies and that both that the copyright notice and this
// permission notice and warranty disclaimer appear in supporting
// documentation, and that the name of AT&T or any of its entities
// not be used in advertising or publicity pertaining to
// distribution of the software without specific, written prior
// permission.
//
// AT&T DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE,
// INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS.
// IN NO EVENT SHALL AT&T OR ANY OF ITS ENTITIES BE LIABLE FOR ANY
// SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
// WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER
// IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
// ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF
// THIS SOFTWARE.

#include "graphics/macgui/macwindowmanager.h"
#include "graphics/macgui/mactext.h"

#include "director/director.h"
#include "director/debugger.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/channel.h"
#include "director/castmember/castmember.h"
#include "director/lingo/xtras-cast/textxtra.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-sound.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"

namespace Director {

static const struct FuncDescr {
	const inst func;
	const char *name;
	const char *args;
} funcDescr[] = {
	{ nullptr,					"STOP",				""  },
	{ LC::c_asserterror,	"c_asserterror",	"" },
	{ LC::c_asserterrordone,"c_asserterrordone","" },
	{ LC::c_add,			"c_add",			"" },
	{ LC::c_ampersand,		"c_ampersand",		"" },
	{ LC::c_and,			"c_and",			"" },
	{ LC::c_argcnoretpush,	"c_argcnoretpush",	"i" },
	{ LC::c_argcpush,		"c_argcpush",		"i" },
	{ LC::c_arraypush,		"c_arraypush",		"i" },
	{ LC::c_assign,			"c_assign",			""  },
	{ LC::c_callcmd,		"c_callcmd",		"si" },
	{ LC::c_callfunc,		"c_callfunc",		"si" },
	{ LC::c_charToOf,		"c_charToOf",		"" },	// D3
	{ LC::c_charToOfRef,	"c_charToOfRef",	"" },	// D3
	{ LC::c_concat,			"c_concat",			"" },
	{ LC::c_constpush,		"c_constpush",		"s" },
	{ LC::c_contains,		"c_contains",		"" },
	{ LC::c_delete,			"c_delete", 		"" },
	{ LC::c_div,			"c_div",			"" },
	{ LC::c_eq,				"c_eq",				"" },
	{ LC::c_field,			"c_field",			"" },
	{ LC::c_fieldref,		"c_fieldref",		"" },
	{ LC::c_floatpush,		"c_floatpush",		"f" },
	{ LC::c_globalinit,		"c_globalinit",		"s" },
	{ LC::c_globalpush,		"c_globalpush",		"s" },
	{ LC::c_globalrefpush,	"c_globalrefpush",	"s" },
	{ LC::c_ge,				"c_ge",				"" },
	{ LC::c_gt,				"c_gt",				"" },
	{ LC::c_hilite,			"c_hilite",			"" },
	{ LC::c_intersects,		"c_intersects",		"" },
	{ LC::c_intpush,		"c_intpush",		"i" },
	{ LC::c_itemToOf,		"c_itemToOf",		"" },	// D3
	{ LC::c_itemToOfRef,	"c_itemToOfRef",	"" },	// D3
	{ LC::c_jump,			"c_jump",			"o" },
	{ LC::c_jumpifz,		"c_jumpifz",		"o" },
	{ LC::c_le,				"c_le",				"" },
	{ LC::c_lineToOf,		"c_lineToOf",		"" },	// D3
	{ LC::c_lineToOfRef,	"c_lineToOfRef",	"" },	// D3
	{ LC::c_localpush,		"c_localpush",		"s" },
	{ LC::c_localrefpush,	"c_localrefpush",	"s" },
	{ LC::c_lt,				"c_lt",				"" },
	{ LC::c_mod,			"c_mod",			"" },
	{ LC::c_mul,			"c_mul",			"" },
	{ LC::c_namepush,		"c_namepush",		"s" },
	{ LC::c_negate,			"c_negate",			"" },
	{ LC::c_neq,			"c_neq",			"" },
	{ LC::c_not,			"c_not",			"" },
	{ LC::c_objectpropassign,"c_objectpropassign","s" }, // prop
	{ LC::c_objectproppush,	"c_objectproppush","s" }, // prop
	{ LC::c_of,				"c_of",				"" },
	{ LC::c_or,				"c_or",				"" },
	{ LC::c_procret,		"c_procret",		"" },
	{ LC::c_proparraypush,	"c_proparraypush",	"i" },
	{ LC::c_proppush,		"c_proppush",		"s" },
	{ LC::c_proprefpush,	"c_proprefpush",	"s" },
	{ LC::c_putafter,		"c_putafter",		"" },	// D3
	{ LC::c_putbefore,		"c_putbefore",		"" },	// D3
	{ LC::c_starts,			"c_starts",			"" },
	{ LC::c_stringpush,		"c_stringpush",		"s" },
	{ LC::c_sub,			"c_sub",			"" },
	{ LC::c_swap,			"c_swap",			"" },
	{ LC::c_symbolpush,		"c_symbolpush",		"s" },	// D3
	{ LC::c_tell,			"c_tell",			"" },
	{ LC::c_telldone,		"c_telldone",		"" },
	{ LC::c_theentityassign,"c_theentityassign","EF" },
	{ LC::c_theentitypush,	"c_theentitypush",	"EF" }, // entity, field
	{ LC::c_themenuentitypush,"c_themenuentitypush","EF" },
	{ LC::c_varpush,		"c_varpush",		"s" },
	{ LC::c_varrefpush,		"c_varrefpush",		"s" },
	{ LC::c_voidpush,		"c_voidpush",		""  },
	{ LC::c_whencode,		"c_whencode",		"s" },
	{ LC::c_within,			"c_within",			"" },
	{ LC::c_wordToOf,		"c_wordToOf",		"" },	// D3
	{ LC::c_wordToOfRef,	"c_wordToOfRef",	"" },	// D3
	{ LC::c_xpop,			"c_xpop",			""  },
	{ LC::cb_call,			"cb_call",			"s" },
	{ LC::cb_chunkvarrefpush, "cb_chunkvarrefpush", "i" },
	{ LC::cb_delete,		"cb_delete",		"i" },
	{ LC::cb_hilite,		"cb_hilite",		"" },
	{ LC::cb_globalassign,	"cb_globalassign",	"s" },
	{ LC::cb_globalpush,	"cb_globalpush",	"s" },
	{ LC::cb_list,			"cb_list",			"" },
	{ LC::cb_proplist,		"cb_proplist",		"" },
	{ LC::cb_localcall,		"cb_localcall",		"i" },
	{ LC::cb_objectcall,	"cb_objectcall",	"i" },
	{ LC::cb_objectfieldassign, "cb_objectfieldassign", "s" },
	{ LC::cb_objectfieldpush, "cb_objectfieldpush", "s" },
	{ LC::cb_coreobjectpush,	"cb_coreobjectpush",	"N" },
	{ LC::cb_newobject,			"cb_newobject",			"N" },
	{ LC::cb_objectfieldrefpush, "cb_objectfieldrefpush", "s" },
	{ LC::cb_varrefpush,	"cb_varrefpush",	"s" },
	{ LC::cb_theassign,		"cb_theassign",		"s" },
	{ LC::cb_theassign2,	"cb_theassign2",	"s" },
	{ LC::cb_thepush,		"cb_thepush",		"s" },
	{ LC::cb_thepush2,		"cb_thepush2",		"s" },
	{ LC::cb_unk,			"cb_unk",			"i" },
	{ LC::cb_unk1,			"cb_unk1",			"ii" },
	{ LC::cb_unk2,			"cb_unk2",			"iii" },
	{ LC::cb_varassign,		"cb_varassign",		"s" },
	{ LC::cb_varpush,		"cb_varpush",		"s" },
	{ LC::cb_v4assign,		"cb_v4assign",		"i" },
	{ LC::cb_v4assign2,		"cb_v4assign2",		"i" },
	{ LC::cb_v4theentitypush,"cb_v4theentitypush","i" },
	{ LC::cb_v4theentitynamepush,"cb_v4theentitynamepush","s" },
	{ LC::cb_v4theentityassign,"cb_v4theentityassign","i" },
	{ LC::cb_zeropush,		"cb_zeropush",		"" },
	{ LC::c_stackpeek,		"c_stackpeek",		"i" },
	{ LC::c_stackdrop,		"c_stackdrop",		"i" },
	{ LC::c_stackswap,		"c_stackswap",		"" },
	{ nullptr, nullptr, nullptr }
};

void Lingo::initFuncs() {
	Symbol sym;
	for (const FuncDescr *fnc = funcDescr; fnc->name; fnc++) {
		sym.u.func = fnc->func;
		_functions[(void *)sym.u.s] = new FuncDesc(fnc->name, fnc->args);
	}
}

void Lingo::cleanupFuncs() {
	for (auto &it : _functions)
		delete it._value;
}

void Lingo::push(Datum d) {
	_state->stack.push_back(d);
}

Datum Lingo::getVoid() {
	Datum d;
	d.u.s = nullptr;
	d.type = VOID;
	return d;
}

void Lingo::pushVoid() {
	Datum d = getVoid();
	push(d);
}

Datum Lingo::pop() {
	assert (_state->stack.size() != 0);

	Datum ret = _state->stack.back();
	_state->stack.pop_back();

	return ret;
}

Datum Lingo::peek(uint offset) {
	assert (_state->stack.size() > offset);

	Datum ret = _state->stack[_state->stack.size() - 1 - offset];

	return ret;
}

void LC::c_xpop() {
	g_lingo->pop();
}

void Lingo::switchStateFromWindow() {
	Window *window = _vm->getCurrentWindow();
	_state = window->getLingoState();
}

void Lingo::pushContext(const Symbol funcSym, bool allowRetVal, Datum defaultRetVal, int paramCount, int nargs) {
	Common::Array<CFrame *> &callstack = _state->callstack;

	debugC(5, kDebugLingoExec, "Pushing frame %d", callstack.size() + 1);
	CFrame *fp = new CFrame;

	fp->retPC = _state->pc;
	fp->retScript = _state->script;
	fp->retContext = _state->context;
	fp->retLocalVars = _state->localVars;
	fp->retMe = _state->me;
	fp->sp = funcSym;
	fp->allowRetVal = allowRetVal;
	fp->defaultRetVal = defaultRetVal;
	fp->paramCount = paramCount;  // number of args, excluding nulls for missing named args
	for (int i = 0; i < nargs; i++) { // number of args on the stack
		fp->paramList.insert_at(0, pop());
	}

	_state->script = funcSym.u.defn;

	// Do not set the context for anonymous functions that are called from factory
	// ie something like b_do(), which is called from mNew() should have access to instance
	// variables, thus it is in same context as the caller.
	if (!(funcSym.anonymous && _state->me.type == OBJECT && _state->me.u.obj->getObjType() & (kFactoryObj | kScriptObj)))
		_state->me = funcSym.target;

	if (funcSym.ctx) {
		_state->context = funcSym.ctx;
		_state->context->incRefCount();
	}

	// Run the handler in the window that owns its script (MIAW scoping); mirrors c_tell()
	if (funcSym.ctx && funcSym.ctx->getCast() && funcSym.ctx->getCast()->getMovie()) {
		Window *targetWindow = funcSym.ctx->getCast()->getMovie()->getWindow();
		Window *currentWindow = _vm->getCurrentWindow();
		if (targetWindow && targetWindow != currentWindow) {
			fp->retWindow = currentWindow;
			currentWindow->incRefCount();
			currentWindow->moveLingoState(targetWindow);
			_vm->setCurrentWindow(targetWindow);
		}
	}

	DatumHash *localvars = new DatumHash;

	// Since 4, `do` in the text of `do` does not see the variables of the first caller
	const bool isNested = g_director->getVersion() >= 400 && !callstack.empty() && callstack.back()->sp.anonymous;
	if (funcSym.anonymous && _state->localVars && !isNested) {
		// Execute anonymous functions within the current var frame.
		for (auto it = _state->localVars->begin(); it != _state->localVars->end(); ++it) {
			localvars->setVal(it->_key, it->_value);
		}
	}

	if (funcSym.argNames) {
		if (funcSym.argNames->size() > fp->paramList.size()) {
			debugC(1, kDebugLingoExec, "%d arg names defined for %d args! Ignoring the last %d names", funcSym.argNames->size(), fp->paramList.size(), funcSym.argNames->size() - fp->paramList.size());
		}
		for (int i = (int)funcSym.argNames->size() - 1; i >= 0; i--) {
			Common::String name = (*funcSym.argNames)[i];
			if (!localvars->contains(name)) {
				if (i < (int)fp->paramList.size()) {
					Datum value = fp->paramList[i];
					(*localvars)[name] = value;
				} else {
					(*localvars)[name] = Datum();
				}
			} else {
				warning("Argument %s already defined", name.c_str());
			}
		}
	}
	if (funcSym.varNames) {
		for (auto &it : *funcSym.varNames) {
			Common::String name = it;
			if (!localvars->contains(name)) {
				(*localvars)[name] = Datum();
			} else {
				warning("Variable %s already defined", name.c_str());
			}
		}
	}
	_state->localVars = localvars;

	fp->stackSizeBefore = _state->stack.size();

	callstack.push_back(fp);

	if (debugChannelSet(2, kDebugLingoExec)) {
		printCallStack(0);
	}
	_state->pc = 0;
	g_debugger->pushContextHook();
}

void Lingo::popContext(bool aborting) {
	Common::Array<CFrame *> &callstack = _state->callstack;

	debugC(5, kDebugLingoExec, "Popping frame %d", callstack.size());
	CFrame *fp = callstack.back();
	callstack.pop_back();

	// An error can leave values of an expression, they are not the result
	while (aborting && _state->stack.size() > fp->stackSizeBefore)
		pop();

	if (_state->stack.size() == fp->stackSizeBefore + 1) {
		if (!fp->allowRetVal) {
			debugC(5, kDebugLingoExec, "dropping return value, storing as the result");
			Datum res = pop();
			if (res.type != VOID)
				g_lingo->_theResult = res;
		}
	} else if (_state->stack.size() == fp->stackSizeBefore) {
		if (fp->allowRetVal) {
			debugC(5, kDebugLingoExec, "handler %s did not return value", fp->sp.name->c_str());
			push(fp->defaultRetVal);
		}
	} else if (_state->stack.size() > fp->stackSizeBefore) {
		error("handler %s returned extra %d values", fp->sp.name->c_str(), _state->stack.size() - fp->stackSizeBefore);
	} else {
		error("handler %s popped extra %d values", fp->sp.name->c_str(), fp->stackSizeBefore - _state->stack.size());
	}

	_state->context->decRefCount();

	_state->script = fp->retScript;
	_state->context = fp->retContext;
	_state->pc = fp->retPC;
	_state->me = fp->retMe;

	// For anonymous functions, copy the local var state back to the parent
	const bool isNested = g_director->getVersion() >= 400 && !callstack.empty() && callstack.back()->sp.anonymous;
	if (fp->sp.anonymous && fp->retLocalVars && !isNested) {
		for (auto it = _state->localVars->begin(); it != _state->localVars->end(); ++it) {
			// New variables stayed with the caller before 4
			if (g_director->getVersion() < 400 || fp->retLocalVars->contains(it->_key))
				fp->retLocalVars->setVal(it->_key, it->_value);
		}
	}
	cleanLocalVars();
	_state->localVars = fp->retLocalVars;

	if (debugChannelSet(2, kDebugLingoExec)) {
		printCallStack(_state->pc);
	}

	// Undo the pushContext window switch.
	Window *retWindow = fp->retWindow;
	if (fp->retSpriteNum >= 0 && _vm->getCurrentMovie())
		_vm->getCurrentMovie()->_currentSpriteNum = fp->retSpriteNum;

	delete fp;

	if (retWindow) {
		// If the window was closed while the handler ran, don't switch back.
		if (_vm->getCurrentWindow() != retWindow && _vm->isWindowRegistered(retWindow)) {
			_vm->getCurrentWindow()->moveLingoState(retWindow);
			_vm->setCurrentWindow(retWindow);
		}
		retWindow->decRefCount();
	}

	g_debugger->popContextHook();
}

void Lingo::freezeState() {
	Window *window = _vm->getCurrentWindow();
	if (_vm->getCurrentMovie())
		_state->currentSpriteNum = _vm->getCurrentMovie()->_currentSpriteNum;
	window->freezeLingoState();
	switchStateFromWindow();
}

void Lingo::freezePlayState() {
	Window *window = _vm->getCurrentWindow();
	if (_vm->getCurrentMovie())
		_state->currentSpriteNum = _vm->getCurrentMovie()->_currentSpriteNum;
	window->freezeLingoPlayState();
	switchStateFromWindow();
}

void Lingo::requeuePlayState() {
	Window *window = _vm->getCurrentWindow();
	if (window->requeueLingoPlayState()) {
		window->thawLingoState();
		switchStateFromWindow();
	}
}


void LC::c_constpush() {
	Common::String name(g_lingo->readString());

	Symbol funcSym;
	if (g_lingo->_builtinConsts.contains(name)) {
		funcSym = g_lingo->_builtinConsts[name];
	}

	LC::call(funcSym, 0, true);
}

void LC::c_intpush() {
	int value = g_lingo->readInt();
	g_lingo->push(Datum(value));
}

void LC::c_voidpush() {
	Datum d;
	d.u.s = nullptr;
	d.type = VOID;
	g_lingo->push(d);
}

void LC::c_floatpush() {
	double value = g_lingo->readFloat();
	g_lingo->push(Datum(value));
}

void LC::c_stringpush() {
	char *s = g_lingo->readString();
	g_lingo->push(Datum(Common::String(s)));
}

void LC::c_symbolpush() {
	char *s = g_lingo->readString();

	// TODO: FIXME: Currently we push string
	// If you change it, you must also fix func_play for "play done"
	// command
	Datum d = Datum(Common::String(s));
	d.type = SYMBOL;

	g_lingo->push(d);
}

void LC::c_namepush() {
	Datum d(g_lingo->readString());
	d.type = SYMBOL;
	g_lingo->push(d);
}

void LC::c_argcpush() {
	Datum d;
	int argsSize = g_lingo->readInt();

	d.u.i = argsSize;
	d.type = ARGC;
	g_lingo->push(d);
}

void LC::c_argcnoretpush() {
	Datum d;
	int argsSize = g_lingo->readInt();

	d.u.i = argsSize;
	d.type = ARGCNORET;
	g_lingo->push(d);
}

void LC::c_arraypush() {
	Datum d;
	int arraySize = g_lingo->readInt();

	d.type = ARRAY;
	d.u.farr = new FArray;

	for (int i = 0; i < arraySize; i++)
		d.u.farr->arr.insert_at(0, g_lingo->pop());

	g_lingo->push(d);
}

void LC::c_proparraypush() {
	Datum d;
	int arraySize = g_lingo->readInt();

	d.type = PARRAY;
	d.u.parr = new PArray;

	for (int i = 0; i < arraySize; i++) {
		Datum v = g_lingo->pop();
		Datum p = g_lingo->pop();

		PCell cell = PCell(p, v);
		d.u.parr->arr.insert_at(0, cell);
	}

	g_lingo->push(d);
}

void LC::c_globalinit() {
	Common::String name(g_lingo->readString());
	if (!g_lingo->_globalvars.contains(name) || g_lingo->_globalvars[name].type == VOID) {
		g_lingo->_globalvars[name] = Datum(0);
	}
}

void LC::c_varrefpush() {
	Common::String name(g_lingo->readString());
	Datum d(name);
	d.type = VARREF;
	g_lingo->push(d);
}

void LC::c_globalrefpush() {
	Common::String name(g_lingo->readString());
	Datum d(name);
	d.type = GLOBALREF;
	g_lingo->push(d);
}

void LC::c_localrefpush() {
	Common::String name(g_lingo->readString());
	Datum d(name);
	d.type = LOCALREF;
	g_lingo->push(d);
}

void LC::c_proprefpush() {
	Common::String name(g_lingo->readString());
	Datum d(name);
	d.type = PROPREF;
	g_lingo->push(d);
}

void LC::c_varpush() {
	LC::c_varrefpush();
	Datum d = g_lingo->pop();
	g_lingo->push(g_lingo->varFetch(d));
}

void LC::c_globalpush() {
	LC::c_globalrefpush();
	Datum d = g_lingo->pop();
	g_lingo->push(g_lingo->varFetch(d));
}

void LC::c_localpush() {
	LC::c_localrefpush();
	Datum d = g_lingo->pop();
	g_lingo->push(g_lingo->varFetch(d));
}

void LC::c_proppush() {
	LC::c_proprefpush();
	Datum d = g_lingo->pop();
	g_lingo->push(g_lingo->varFetch(d));
}

void LC::c_stackpeek() {
	int peekOffset = g_lingo->readInt();
	g_lingo->push(g_lingo->peek(peekOffset));
}

void LC::c_stackdrop() {
	int dropCount = g_lingo->readInt();
	for (int i = 0; i < dropCount; i++) {
		g_lingo->pop();
	}
}

void LC::c_stackswap() {
	Datum d1 = g_lingo->pop();
	Datum d2 = g_lingo->pop();
	g_lingo->push(d1);
	g_lingo->push(d2);
}

void LC::c_assign() {
	Datum d1, d2;
	d1 = g_lingo->pop();
	d2 = g_lingo->pop();

	g_lingo->varAssign(d1, d2);
}

void LC::c_theentitypush() {
	Datum id = g_lingo->pop();

	int entity = g_lingo->readInt();
	int field  = g_lingo->readInt();

	if ((entity == kTheMenu || entity == kTheMenuItems) && id.type != MENUREF) {
		Datum menuRef;
		menuRef.type = MENUREF;
		menuRef.u.menu = new MenuReference();
		if (id.type == STRING)
			menuRef.u.menu->menuIdStr = id.u.s;
		else
			menuRef.u.menu->menuIdNum = id.asInt();

		g_lingo->push(g_lingo->getTheEntity(entity, menuRef, field));
		return;
	}

	Datum d = g_lingo->getTheEntity(entity, id, field);
	g_lingo->push(d);
}

void LC::c_themenuentitypush() {
	int entity = g_lingo->readInt();
	int field  = g_lingo->readInt();

	Datum menuId = g_lingo->pop();
	Datum menuItemId;
	Datum menuRef;
	menuRef.u.menu = new MenuReference();
	if (menuId.type == INT) {
		menuRef.u.menu->menuIdNum = menuId.u.i;
	} else if (menuId.type == STRING) {
		menuRef.u.menu->menuIdStr = menuId.u.s;
	} else {
		warning("LC::c_themenuentitypush : Unknown type of menu Reference %d", menuId.type);
		g_lingo->push(Datum());
		return;
	}

	if (entity != kTheMenuItems) { // "<entity> of menuitems" has 1 parameter
		menuItemId = g_lingo->pop();
		if (menuItemId.type == INT) {
			menuRef.u.menu->menuItemIdNum = menuItemId.u.i;
		} else if (menuItemId.type == STRING) {
			menuRef.u.menu->menuItemIdStr = menuItemId.u.s;
		} else {
			warning("LC::c_themenuentitypush : Unknown type of menuItem Reference %d", menuId.type);
			g_lingo->push(Datum());
			return;
		}
	}

	Datum d = g_lingo->getTheEntity(entity, menuRef, field);
	g_lingo->push(d);
}

void LC::c_theentityassign() {
	Datum id = g_lingo->pop();

	int entity = g_lingo->readInt();
	int field  = g_lingo->readInt();

	if (entity == kTheMenuItem) {
		Datum itemRef = g_lingo->pop();
		Datum menuRef;
		menuRef.u.menu = new MenuReference();
		menuRef.type = MENUREF;
		if (id.type == STRING) {
			menuRef.u.menu->menuIdStr = id.u.s;
		} else if (id.type == INT) {
			menuRef.u.menu->menuIdNum = id.u.i;
		} else {
			warning("LC::c_theentityassign : Unknown menu reference type %d", id.type);
			return;
		}

		if (itemRef.type == STRING) {
			menuRef.u.menu->menuItemIdStr = itemRef.u.s;
		} else if (itemRef.type == INT) {
			menuRef.u.menu->menuItemIdNum = itemRef.u.i;
		} else {
			warning("LC::c_theentityassign : Unknown menuItem reference type %d", id.type);
			return;
		}

		Datum d = g_lingo->pop();
		g_lingo->setTheEntity(entity, menuRef, field, d);
	} else {
		Datum d = g_lingo->pop();
		g_lingo->setTheEntity(entity, id, field, d);
	}
}

void LC::c_objectproppush() {
	Datum obj = g_lingo->pop();
	Common::String propName = g_lingo->readString();

	g_lingo->getObjectProp(obj, propName);
}

void LC::c_objectpropassign() {
	Datum obj = g_lingo->pop();
	Common::String propName = g_lingo->readString();

	Datum d = g_lingo->pop();

	g_lingo->setObjectProp(obj, propName, d);
}

void LC::c_swap() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(d2);
	g_lingo->push(d1);
}

static DatumType getArrayAlignedType(Datum &d1, Datum &d2) {
	if (d1.type == POINT && (d2.type == RECT || (d2.type == ARRAY && d2.u.farr->arr.size() != 2)))
		return ARRAY;

	if (d1.type == POINT)
		return POINT;

	if (d1.type == RECT && (d2.type == POINT || (d2.type == ARRAY && d2.u.farr->arr.size() != 4)))
		return ARRAY;

	if (d1.type == RECT)
		return RECT;

	if (!d1.isArray())
		return d2.type;

	return ARRAY;
}

Datum LC::mapBinaryOp(Datum (*mapFunc)(Datum &, Datum &), Datum &d1, Datum &d2) {
	// At least one of d1 and d2 must be an array
	uint arraySize;

	if (d1.isArray() && d2.isArray()) {
		arraySize = MIN(d1.u.farr->arr.size(), d2.u.farr->arr.size());
	} else if (d1.type == PARRAY && d2.type == PARRAY) {
		arraySize = MIN(d1.u.parr->arr.size(), d2.u.parr->arr.size());
	// if d1 and d2 are different arrays, result is [x+d2 for x in d1], with type of d1
	} else if (d1.isArray() && d2.type == PARRAY) {
		arraySize = d1.u.farr->arr.size();
	} else if (d1.type == PARRAY && d2.isArray()) {
		arraySize = d1.u.parr->arr.size();
	} else if (d1.isArray() || d1.type == PARRAY) {
		arraySize = d1.type == PARRAY ? d1.u.parr->arr.size() : d1.u.farr->arr.size();
	} else {
		arraySize = d2.type == PARRAY ? d2.u.parr->arr.size() : d2.u.farr->arr.size();
	}
	Datum res;
	if (d1.type == PARRAY) {
		res.type = PARRAY;
		res.u.parr = new PArray(arraySize);
	} else {
		res.type = getArrayAlignedType(d1, d2);
		res.u.farr = new FArray(arraySize);
	}
	Datum a = d1;
	Datum b = d2;
	for (uint i = 0; i < arraySize; i++) {
		if (d1.isArray()) {
			a = d1.u.farr->arr[i];
		} else if (d1.type == PARRAY) {
			a = d1.u.parr->arr[i].v;
		}
		if (d2.isArray()) {
			b = d2.u.farr->arr[i];
		} else if (d2.type == PARRAY) {
			b = d2.u.parr->arr[i].v;
		}
		if (res.type == PARRAY) {
			res.u.parr->arr[i] = PCell(d1.u.parr->arr[i].p, mapFunc(a, b));
		} else {
			res.u.farr->arr[i] = mapFunc(a, b);
		}
	}
	return res;
}

static bool objectBinaryOp(char op, const Datum &d1, const Datum &d2, Datum &res) {
	if (d1.type == OBJECT && d1.u.obj->getObjType() == kValueObj && d1.u.obj->binaryOp(op, d1, d2, res))
		return true;

	const bool isList2 = d2.isArray() || d2.type == PARRAY;
	if (d1.type == OBJECT && d1.u.obj->getObjType() == kValueObj && isList2) {
		res = Datum(0);
		return true;
	}

	// Lists on the left are calculated by element
	if (d1.isArray() || d1.type == PARRAY)
		return false;

	return d2.type == OBJECT && d2.u.obj->getObjType() == kValueObj && d2.u.obj->binaryOp(op, d1, d2, res);
}

Datum LC::addData(Datum &d1, Datum &d2) {
	if (d1.type == CASTREF || d2.type == CASTREF) {
		warning("LC::addData(): attempting to add a cast reference! This always produces 0, but might be a sign that an earlier part of the script has returned incorrect data.");
		return Datum(0);
	}

	Datum objectRes;
	if (objectBinaryOp('+', d1, d2, objectRes))
		return objectRes;

	if (d1.isArray() || d2.isArray() || d1.type == PARRAY || d2.type == PARRAY) {
		return LC::mapBinaryOp(LC::addData, d1, d2);
	}

	int alignedType = g_lingo->getAlignedType(d1, d2, false);

	Datum res;
	if (alignedType == FLOAT) {
		res = Datum(d1.asFloat() + d2.asFloat());
	} else if (alignedType == INT) {
		res = Datum(d1.asInt() + d2.asInt());
	} else {
		res = Datum(d1.asInt() + d2.asInt());
		warning("LC::addData(): not supported between types %s and %s", d1.type2str(), d2.type2str());
	}
	return res;
}

void LC::c_add() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(LC::addData(d1, d2));
}

Datum LC::subData(Datum &d1, Datum &d2) {
	if (d1.type == CASTREF || d2.type == CASTREF) {
		warning("LC::subData(): attempting to subtract a cast reference! This always produces 0, but might be a sign that an earlier part of the script has returned incorrect data.");
		return Datum(0);
	}

	Datum objectRes;
	if (objectBinaryOp('-', d1, d2, objectRes))
		return objectRes;

	if (d1.isArray() || d2.isArray() || d1.type == PARRAY || d2.type == PARRAY) {
		return LC::mapBinaryOp(LC::subData, d1, d2);
	}

	int alignedType = g_lingo->getAlignedType(d1, d2, false);

	Datum res;
	if (alignedType == FLOAT) {
		res = Datum(d1.asFloat() - d2.asFloat());
	} else if (alignedType == INT) {
		res = Datum(d1.asInt() - d2.asInt());
	} else {
		res = Datum(d1.asInt() - d2.asInt());
		warning("LC::subData(): not supported between types %s and %s", d1.type2str(), d2.type2str());
	}
	return res;
}

void LC::c_sub() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(LC::subData(d1, d2));
}

Datum LC::mulData(Datum &d1, Datum &d2) {
	if (d1.type == CASTREF || d2.type == CASTREF) {
		warning("LC::mulData(): attempting to multiply a cast reference! This always produces 0, but might be a sign that an earlier part of the script has returned incorrect data.");
		return Datum(0);
	}

	Datum objectRes;
	if (objectBinaryOp('*', d1, d2, objectRes))
		return objectRes;

	if (d1.isArray() || d2.isArray() || d1.type == PARRAY || d2.type == PARRAY) {
		return LC::mapBinaryOp(LC::mulData, d1, d2);
	}

	int alignedType = g_lingo->getAlignedType(d1, d2, false);

	Datum res;
	if (alignedType == FLOAT) {
		res = Datum(d1.asFloat() * d2.asFloat());
	} else if (alignedType == INT) {
		res = Datum(d1.asInt() * d2.asInt());
	} else {
		res = Datum(d1.asInt() * d2.asInt());
		warning("LC::mulData(): not supported between types %s and %s", d1.type2str(), d2.type2str());
	}
	return res;
}

void LC::c_mul() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(LC::mulData(d1, d2));
}

Datum LC::divData(Datum &d1, Datum &d2) {
	if (d1.type == CASTREF || d2.type == CASTREF) {
		warning("LC::divData(): attempting to divide a cast reference! This always produces 0, but might be a sign that an earlier part of the script has returned incorrect data.");
		return Datum(0);
	}

	Datum objectRes;
	if (objectBinaryOp('/', d1, d2, objectRes))
		return objectRes;

	if (d1.isArray() || d2.isArray() || d1.type == PARRAY || d2.type == PARRAY) {
		return LC::mapBinaryOp(LC::divData, d1, d2);
	}

	int alignedType = g_lingo->getAlignedType(d1, d2, false);

	if (g_director->getVersion() < 400)	// pre-D4 is INT-only
		alignedType = INT;

	if (alignedType == FLOAT ? d2.asFloat() == 0.0 : d2.asInt() == 0) {
		// From D7 on, a text without a number is no error, the result is accidental
		if (d2.type == STRING && alignedType != FLOAT && g_director->getVersion() >= 700)
			return Datum(0);

		g_lingo->lingoError("LC::divData(): division by zero");
		return d1;
	}

	if (alignedType == FLOAT)
		return Datum(d1.asFloat() / d2.asFloat());

	if (alignedType != INT)
		warning("LC::divData(): not supported between types %s and %s", d1.type2str(), d2.type2str());
	return Datum(d1.asInt() / d2.asInt());
}

void LC::c_div() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(divData(d1, d2));
}

Datum LC::modData(Datum &d1, Datum &d2) {
	if (d1.isArray() || d2.isArray()) {
		return LC::mapBinaryOp(LC::modData, d1, d2);
	}

	int i1 = d1.asInt();
	int i2 = d2.asInt();
	if (i2 == 0) {
		warning("LC::modData(): division by zero");
		return Datum(0);
	}

	Datum res(i1 % i2);
	return res;
}

void LC::c_mod() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(LC::modData(d1, d2));
}

Datum LC::negateData(Datum &d) {
	if (d.isArray()) {
		uint arraySize = d.u.farr->arr.size();
		Datum res;
		res.type = d.type;
		res.u.farr = new FArray(arraySize);
		for (uint i = 0; i < arraySize; i++) {
			res.u.farr->arr[i] = LC::negateData(d.u.farr->arr[i]);
		}
		return res;
	}

	Datum res;
	if (objectBinaryOp('*', d, Datum(-1), res)) {
		return res;
	} else if (d.type == INT) {
		res = Datum(-d.asInt());
	} else if (d.type == FLOAT) {
		res = Datum(-d.asFloat());
	} else if (d.type == VOID) {
		res = Datum(0);
	} else {
		warning("LC::negateData(): not supported for type %s", d.type2str());
		res = Datum(-d.asInt());
	}

	return res;
}

void LC::c_negate() {
	Datum d = g_lingo->pop();
	g_lingo->push(negateData(d));
}

void LC::c_ampersand() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();

	Datum res(joinStrings(d1.asString(), d2.asString()));
	g_lingo->push(res);
}

// Since D7, text is added to the cast member in a variable, not to the variable
static Datum getPutTarget(const Datum &var) {
	if (g_director->getVersion() >= 700 && var.isVarRef()) {
		const Datum value = g_lingo->varFetch(var, true);
		if (value.isCastRef())
			return value;
	}
	return var;
}

void LC::c_putbefore() {
	Datum var = g_lingo->pop();
	Datum a = g_lingo->pop();
	var = getPutTarget(var);
	int start, end;
	if (TextXtraCastMember *member = g_lingo->getTextXtraRange(var, start, end)) {
		member->replaceText(start, start, a.asString().decode(Common::kUtf8));
		return;
	}

	Datum b = g_lingo->varFetch(var);

	Datum res(joinStrings(a.asString(), b.asString()));
	g_lingo->varAssign(var, res);
}

void LC::c_putafter() {
	Datum var = g_lingo->pop();
	Datum a = g_lingo->pop();
	var = getPutTarget(var);

	int start, end;
	if (TextXtraCastMember *member = g_lingo->getTextXtraRange(var, start, end)) {
		// Before Director 11.5 text after the member itself does not continue the style of its last character
		member->replaceText(end, end, a.asString().decode(Common::kUtf8), var.type != CHUNKREF && g_director->getVersion() < 1150);
		return;
	}

	Datum b = g_lingo->varFetch(var);

	// text cast members get one more space after a word beyond their end
	const bool isMissingWord = var.type == CHUNKREF && var.u.cref->type == kChunkWord && var.u.cref->start < 0;
	const char *space = isMissingWord && g_lingo->isTextXtraRef(var) ? " " : "";

	Datum res(joinStrings(space + b.asString(), a.asString()));
	g_lingo->varAssign(var, res);
}

void LC::c_concat() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();

	Datum res(d1.asString() + " " + d2.asString());
	g_lingo->push(res);
}

// These work with two strings only, other values are not converted. An empty string is in every other one.
void LC::c_contains() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();

	int res = 0;
	if (d1.isText() && d2.isText()) {
		const Common::String s2 = d2.asString();
		res = s2.empty() || findString(d1.asString(), s2) != Common::U32String::npos;
	}

	g_lingo->push(Datum(res));
}

void LC::c_starts() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();

	int res = 0;
	if (d1.isText() && d2.isText()) {
		const Common::U32String s2 = foldString(d2.asString());
		res = foldString(d1.asString()).substr(0, s2.size()) == s2;
	}

	g_lingo->push(Datum(res));
}

void LC::c_intersects() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();

	Score *score = g_director->getCurrentMovie()->getScore();
	Channel *sprite1 = nullptr;
	Channel *sprite2 = nullptr;
	if (d1.type == SPRITEREF) {
		sprite1 = score->getChannelById(d1.u.i);
	} else {
		sprite1 = score->getChannelById(d1.asInt());
	}
	if (d2.type == SPRITEREF) {
		sprite2 = score->getChannelById(d2.u.i);
	} else {
		sprite2 = score->getChannelById(d2.asInt());
	}

	if (!sprite1 || !sprite2) {
		g_lingo->push(Datum(0));
		return;
	}

	if (g_director->getVersion() < 100) {
		// VideoWorks only compares the rectangles
		const Common::Rect box1 = sprite1->getBbox(), box2 = sprite2->getBbox();
		g_lingo->push(Datum(!box1.isEmpty() && !box2.isEmpty() && box1.intersects(box2)));
		return;
	}

	// tested in D6:
	// both sprites matte: do a matte-on-matte intersection
	// just S1 matte: do a box-on-box intersection
	// just S2 matte: do a box-on-matte intersection
	// neither sprite matte: do a box-on-box intersection
	// If the cast member is not a bitmap, always treat it as a bounding box collision,
	// even if the ink type is matte and there's visibly no overlap (e.g a kCastShape circle).

	bool s1IsBitmap = sprite1->_sprite->_cast && sprite1->_sprite->_cast->_type == kCastBitmap;
	bool s2IsBitmap = sprite2->_sprite->_cast && sprite2->_sprite->_cast->_type == kCastBitmap;

	// don't regard quick draw shape as matte type
	if ((s1IsBitmap && sprite1->_sprite->_ink == kInkTypeMatte) && (s2IsBitmap && sprite2->_sprite->_ink == kInkTypeMatte)) {
		g_lingo->push(Datum(sprite2->isMatteIntersect(sprite1)));
	} else if ((s2IsBitmap && sprite2->_sprite->_ink == kInkTypeMatte)) {
		g_lingo->push(Datum(sprite2->isMatteBoxIntersect(sprite1)));
	} else {
		g_lingo->push(Datum(sprite2->_drawnBbox.intersects(sprite1->_drawnBbox)));
	}
}

void LC::c_within() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();

	Score *score = g_director->getCurrentMovie()->getScore();
	Channel *sprite1 = nullptr;
	Channel *sprite2 = nullptr;
	if (d1.type == SPRITEREF) {
		sprite1 = score->getChannelById(d1.u.i);
	} else {
		sprite1 = score->getChannelById(d1.asInt());
	}
	if (d2.type == SPRITEREF) {
		sprite2 = score->getChannelById(d2.u.i);
	} else {
		sprite2 = score->getChannelById(d2.asInt());
	}

	if (!sprite1 || !sprite2) {
		g_lingo->push(Datum(0));
		return;
	}

	// don't regard quick draw shape as matte type
	if ((!sprite1->_sprite->isQDShape() && sprite1->_sprite->_ink == kInkTypeMatte) && (!sprite2->_sprite->isQDShape() && sprite2->_sprite->_ink == kInkTypeMatte)) {
		g_lingo->push(Datum(sprite2->isMatteWithin(sprite1)));
	} else {
		g_lingo->push(Datum(sprite2->_drawnBbox.contains(sprite1->_drawnBbox)));
	}
}

Datum LC::chunkRef(ChunkType type, int startChunk, int endChunk, const Datum &src) {
	// A chunk expression is made up of 0 or more chunks within a source text.
	// This function returns a reference to the source text, the start index of the first chunk,
	// and the end index of the last chunk in the chunk expression.

	// startChunk == -30000 means return the last chunk
	if (startChunk < 1 && startChunk != -30000)
		return src;

	// An end before the start leaves only the first chunk, but no characters
	if (endChunk < 1 || startChunk == -30000 || (type != kChunkChar && endChunk < startChunk))
		endChunk = startChunk;

	Common::U32String str = g_lingo->evalChunkRef(src);

	// these hold the bounds of the last chunk in the expression
	int chunkNum = 0;
	int chunkStartIdx = -1;
	int chunkEndIdx = -1;

	// these hold the bounds of the entire chunk expression
	int exprStartIdx = -1;
	int exprEndIdx = -1;

	switch (type) {
	case kChunkChar:
		if (startChunk < 1) {
			// last char was requested. set its bounds.
			chunkNum = str.size();
			chunkStartIdx = str.size() - 1;
			chunkEndIdx = str.size();
		} else if (startChunk <= (int)str.size()) {
			exprStartIdx = MIN(startChunk, (int)str.size()) - 1;
			exprEndIdx = MIN(endChunk, (int)str.size());

			// In older versions put repeats the characters between them
			if (g_director->getVersion() >= 1100)
				exprEndIdx = MAX(exprEndIdx, exprStartIdx);
		}
		break;
	case kChunkWord:
		{
			int idx = 0;
			while (idx < (int)str.size() && Common::isSpace(str[idx])) {
				idx++;
			}
			while (idx < (int)str.size()) {
				// each loop processes one chunk
				chunkNum++;

				// start of chunk
				chunkStartIdx = idx;
				if (chunkNum == startChunk) {
					exprStartIdx = chunkStartIdx;
				}

				while (idx < (int)str.size() && !Common::isSpace(str[idx])) {
					idx++;
				}

				// end of chunk
				chunkEndIdx = idx;

				if (chunkNum == endChunk) {
					exprEndIdx = chunkEndIdx;
					break;
				}

				while (idx < (int)str.size() && Common::isSpace(str[idx])) {
					idx++;
				}
			}
		}
		break;
	case kChunkItem:
	case kChunkLine:
		{
			Common::u32char_type_t delimiter = (type == kChunkItem) ? g_lingo->_itemDelimiter : '\r';

			int idx = 0;
			while (true) {
				// each loop processes one chunk
				chunkNum++;

				// start of chunk
				chunkStartIdx = idx;
				if (chunkNum == startChunk) {
					exprStartIdx = chunkStartIdx;
				}

				while (idx < (int)str.size() && str[idx] != delimiter) {
					idx++;
				}

				// end of chunk
				chunkEndIdx = idx;
				if (chunkNum == endChunk) {
					exprEndIdx = chunkEndIdx;
					break;
				}

				if (idx == (int)str.size())
					break;

				idx++; // skip delimiter
			}
		}
		break;
	}

	if (startChunk == -30000) {
		// return the last chunk we found
		startChunk = chunkNum;
		endChunk = chunkNum;
		exprStartIdx = chunkStartIdx;
		exprEndIdx = chunkEndIdx;
	} else {
		if (exprStartIdx < 0) {
			// we never found the requested start chunk
			exprStartIdx = -1;
		}
		if (exprEndIdx < 0) {
			// we never found the requested end chunk
			exprEndIdx = str.size();
		}
	}

	Datum res;
	res.u.cref = new ChunkReference(src, type, startChunk, endChunk, exprStartIdx, exprEndIdx);
	res.type = CHUNKREF;
	if (debugChannelSet(5, kDebugLingoExec)) {
		debugC(5, kDebugLingoExec, "LC::chunkRef: type: %d, startChunk: %d, endChunk: %d, exprStartIdx: %d, exprEndIdx: %d -> %s", type, startChunk, endChunk, exprStartIdx, exprEndIdx, res.asString(true).c_str());
	}
	return res;
}

Datum LC::lastChunk(ChunkType type, const Datum &src) {
	return chunkRef(type, -30000, 0, src);
}

Datum LC::readChunkRef(const Datum &src) {
	Datum lastLine = g_lingo->pop();
	Datum firstLine = g_lingo->pop();
	Datum lastItem = g_lingo->pop();
	Datum firstItem = g_lingo->pop();
	Datum lastWord = g_lingo->pop();
	Datum firstWord = g_lingo->pop();
	Datum lastChar = g_lingo->pop();
	Datum firstChar = g_lingo->pop();

	// Compiled scripts have "the last word of" and so on in place of the first char
	if (firstChar.asInt() < -30000 && firstChar.asInt() >= -30000 - kChunkLine)
		return lastChunk((ChunkType)(-30000 - firstChar.asInt()), src);

	Datum ref = src;
	if (firstLine.asInt() != 0)
		ref = LC::chunkRef(kChunkLine, firstLine.asInt(), lastLine.asInt(), ref);
	if (firstItem.asInt() != 0)
		ref = LC::chunkRef(kChunkItem, firstItem.asInt(), lastItem.asInt(), ref);
	if (firstWord.asInt() != 0)
		ref = LC::chunkRef(kChunkWord, firstWord.asInt(), lastWord.asInt(), ref);
	if (firstChar.asInt() != 0)
		ref = LC::chunkRef(kChunkChar, firstChar.asInt(), lastChar.asInt(), ref);

	return ref;
}

// Only texts have chunks which can be read, other values are not converted
void LC::checkChunkSource(const Datum &src) {
	if (src.type == CHUNKREF)
		return checkChunkSource(src.u.cref->source);
	const Datum value = src.isVarRef() ? g_lingo->varFetch(src) : src;
	if (value.type != STRING && !value.isRef())
		g_lingo->lingoError("String expected");
}

void LC::c_of() {
	Datum src = g_lingo->pop();
	checkChunkSource(src);
	Datum ref = readChunkRef(src);
	g_lingo->push(ref.eval());
}

void LC::c_charToOfRef() {
	Datum src = g_lingo->pop();
	Datum indexTo = g_lingo->pop();
	Datum indexFrom = g_lingo->pop();

	if ((indexTo.type != INT && indexTo.type != FLOAT) || (indexFrom.type != INT && indexFrom.type != FLOAT)
			|| (src.type != STRING && !src.isRef())) {
		warning("LC::c_charToOfRef(): Called with wrong data types: %s, %s and %s", indexTo.type2str(), indexFrom.type2str(), src.type2str());
		g_lingo->push(Datum(""));
		return;
	}

	g_lingo->push(LC::chunkRef(kChunkChar, indexFrom.asInt(), indexTo.asInt(), src));
}

void LC::c_charToOf() {
	checkChunkSource(g_lingo->peek(0));
	LC::c_charToOfRef();
	Datum ref = g_lingo->pop();
	g_lingo->push(ref.eval());
}

void LC::c_itemToOfRef() {
	Datum src = g_lingo->pop();
	Datum indexTo = g_lingo->pop();
	Datum indexFrom = g_lingo->pop();

	if ((indexTo.type != INT && indexTo.type != FLOAT) || (indexFrom.type != INT && indexFrom.type != FLOAT)
			|| (src.type != STRING && !src.isRef())) {
		warning("LC::c_itemToOfRef(): Called with wrong data types: %s, %s and %s", indexTo.type2str(), indexFrom.type2str(), src.type2str());
		g_lingo->push(Datum(""));
		return;
	}

	g_lingo->push(LC::chunkRef(kChunkItem, indexFrom.asInt(), indexTo.asInt(), src));
}

void LC::c_itemToOf() {
	checkChunkSource(g_lingo->peek(0));
	LC::c_itemToOfRef();
	Datum ref = g_lingo->pop();
	g_lingo->push(ref.eval());
}

void LC::c_lineToOfRef() {
	Datum src = g_lingo->pop();
	Datum indexTo = g_lingo->pop();
	Datum indexFrom = g_lingo->pop();

	if ((indexTo.type != INT && indexTo.type != FLOAT) || (indexFrom.type != INT && indexFrom.type != FLOAT)
			|| (src.type != STRING && !src.isRef())) {
		warning("LC::c_lineToOfRef(): Called with wrong data types: %s, %s and %s", indexTo.type2str(), indexFrom.type2str(), src.type2str());
		g_lingo->push(Datum(""));
		return;
	}

	g_lingo->push(LC::chunkRef(kChunkLine, indexFrom.asInt(), indexTo.asInt(), src));
}

void LC::c_lineToOf() {
	checkChunkSource(g_lingo->peek(0));
	LC::c_lineToOfRef();
	Datum ref = g_lingo->pop();
	g_lingo->push(ref.eval());
}

void LC::c_wordToOfRef() {
	Datum src = g_lingo->pop();
	Datum indexTo = g_lingo->pop();
	Datum indexFrom = g_lingo->pop();

	if ((indexTo.type != INT && indexTo.type != FLOAT) || (indexFrom.type != INT && indexFrom.type != FLOAT)
			|| (src.type != STRING && !src.isRef())) {
		warning("LC::c_wordToOfRef(): Called with wrong data types: %s, %s and %s", indexTo.type2str(), indexFrom.type2str(), src.type2str());
		g_lingo->push(Datum(""));
		return;
	}

	g_lingo->push(LC::chunkRef(kChunkWord, indexFrom.asInt(), indexTo.asInt(), src));
}

void LC::c_wordToOf() {
	checkChunkSource(g_lingo->peek(0));
	LC::c_wordToOfRef();
	Datum ref = g_lingo->pop();
	g_lingo->push(ref.eval());
}

// Strings and symbols count as true, also empty ones, and up to D8 0.0 as well
static bool isTrue(const Datum &d) {
	switch (d.type) {
	case VOID:
	case NULLVALUE:
		return false;
	case INT:
	case SPRITEREF:
		return d.u.i != 0;
	case FLOAT:
		return g_director->getVersion() < 850 || d.u.f != 0.0;
	default:
		return true;
	}
}

static bool isList(const Datum &d) {
	return d.isArray() || d.type == PARRAY;
}

static Datum andData(Datum &d1, Datum &d2) {
	if (isList(d1) || isList(d2))
		return isList(d1) || d2.isArray() ? LC::mapBinaryOp(andData, d1, d2) : LC::mapBinaryOp(andData, d2, d1);
	return Datum(isTrue(d1) && isTrue(d2) ? 1 : 0);
}

static Datum orData(Datum &d1, Datum &d2) {
	if (isList(d1) || isList(d2))
		return isList(d1) || d2.isArray() ? LC::mapBinaryOp(orData, d1, d2) : LC::mapBinaryOp(orData, d2, d1);
	return Datum(isTrue(d1) || isTrue(d2) ? 1 : 0);
}

void LC::c_and() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(andData(d1, d2));
}

void LC::c_or() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(orData(d1, d2));
}

void LC::c_not() {
	const Datum d = g_lingo->pop();
	g_lingo->push(Datum(isTrue(d) ? 0 : 1));
}

// Returns -1, 0 or 1 for less, equal or greater, at least one is a list (D7+). Lists of
// the same kind are compared by their sizes, then by the first values which differ.
// Anything else is compared with each value of the list.
static int compareListOrder(const Datum &d1, const Datum &d2) {
	const bool isProp1 = d1.type == PARRAY, isProp2 = d2.type == PARRAY;
	const bool isPair = isProp1 == isProp2 && (isProp1 || (d1.isArray() && d2.isArray()));
	const bool isList2 = isPair || isProp2 || d2.isArray();
	const bool isList1 = isPair || !isList2;

	const int size1 = !isList1 ? 0 : isProp1 ? d1.u.parr->arr.size() : d1.u.farr->arr.size();
	const int size2 = !isList2 ? 0 : isProp2 ? d2.u.parr->arr.size() : d2.u.farr->arr.size();
	if (isPair && size1 != size2)
		return size1 < size2 ? -1 : 1;

	// Since D11 an empty list is greater than any other value, and the other way around
	if (!isPair && g_director->getVersion() >= 1100 && (isList1 ? d1 : d2).isArray() && !(size1 + size2))
		return 1;

	for (int i = 0; i < MAX(size1, size2); i++) {
		const Datum a = !isList1 ? d1 : isProp1 ? d1.u.parr->arr[i].v : d1.u.farr->arr[i];
		const Datum b = !isList2 ? d2 : isProp2 ? d2.u.parr->arr[i].v : d2.u.farr->arr[i];
		const int order = LC::compareOrder(a, b);
		if (order)
			return order;
	}

	return 0;
}

int LC::compareOrder(const Datum &d1, const Datum &d2) {
	if (d1.isArray() || d2.isArray() || d1.type == PARRAY || d2.type == PARRAY)
		return compareListOrder(d1, d2);
	return d1 < d2 ? -1 : d1 > d2 ? 1 : 0;
}

Datum LC::compareArrays(Datum (*compareFunc)(Datum, Datum), Datum d1, Datum d2, bool location, bool value) {
	// At least one of d1 and d2 must be an array
	bool d1isArr = d1.isArray() || d1.type == PARRAY;
	bool d2isArr = d2.isArray() || d2.type == PARRAY;

	// From D6 on, a list is never equal to anything else. The location mode still
	// needs to compare the entries with a value.
	if ((g_director->getVersion() >= 600) && compareFunc == LC::eqData && !location && (!(d1isArr && d2isArr))) {
		return Datum(0);
	}

	uint32 d1size = d1.isArray() ? d1.u.farr->arr.size() : d1.type == PARRAY ? d1.u.parr->arr.size() : 0;
	uint32 d2size = d2.isArray() ? d2.u.farr->arr.size() : d2.type == PARRAY ? d2.u.parr->arr.size() : 0;
	// The calling convention of this checking function is a bit weird:
	// - If the location flag is set, you're searching for element d2 in list d1
	// - If the location flag is not set and there are two array-like arguments passed, you are comparing
	//   elements and therefore need to truncate output to the smaller size.
	// - Otherwise, you are comparing an array to a single element, and all elements
	//   of the array need to be checked.
	uint arraySize = location ? d1size : ((d1isArr && d2isArr) ? MIN(d1size, d2size) : MAX(d1size, d2size));

	Datum res;
	res = location ? -1 : 1;
	Datum a = d1;
	Datum b = d2;
	for (uint i = 0; i < arraySize; i++) {
		if (d1.isArray()) {
			a = d1.u.farr->arr[i];
		} else if (d1.type == PARRAY) {
			PCell t = d1.u.parr->arr[i];
			a = value ? t.v : t.p;
		}

		if (!location && d2.isArray()) {
			b = d2.u.farr->arr[i];
		} else if (!location && d2.type == PARRAY) {
			PCell t = d2.u.parr->arr[i];
			b = value ? t.v : t.p;
		}

		// Special case, we can retrieve symbolic key by giving their string representation, ie
		// for arr [a: "abc", "b": "def"], both getProp(arr, "a") and getProp(arr, #a) will return "abc",
		// vice-versa is also true, ie getProp(arr, "b") and getProp(arr, #b) will return "def"
		if (a.type == SYMBOL && b.type == STRING) {
			a = Datum(a.asString());
		} else if (a.type == STRING && b.type == SYMBOL) {
            b = Datum(b.asString());
        }

		res = compareFunc(a, b);
		if (!location) {
			if (res.u.i == 0) {
				break;
			}
		} else {
			if (res.u.i == 1) {
				// Lingo indexing starts at 1
				res.u.i = (int)i + 1;
				break;
			}
		}
	}
	return res;
}

Datum LC::eqData(Datum d1, Datum d2) {
	// D4 has a bug, and only checks the elements on the left array.
	// Therefore if the left array is bigger, don't bother checking.
	// LC::compareArrays will trim the inputs to the shortest length.
	// (Mac 4.0.4 is fixed, Win 4.0.4 is not)
	bool hasArrayBug = (g_director->getVersion() < 500 && g_director->getPlatform() == Common::kPlatformWindows) ||
		(g_director->getVersion() < 404 && g_director->getPlatform() == Common::kPlatformMacintosh);

	if (d1.isArray() || d2.isArray() || d1.type == PARRAY || d2.type == PARRAY) {
		bool d1isArr = d1.isArray() || d1.type == PARRAY;
		bool d2isArr = d2.isArray() || d2.type == PARRAY;
		uint32 d1size = d1.isArray() ? d1.u.farr->arr.size() : d1.type == PARRAY ? d1.u.parr->arr.size() : 0;
		uint32 d2size = d2.isArray() ? d2.u.farr->arr.size() : d2.type == PARRAY ? d2.u.parr->arr.size() : 0;
		if (hasArrayBug && d1isArr && d2isArr && d1size > d2size) {
			// D4; only check arrays if the left size is less than or equal to the right side
			return Datum(0);
		} else if (!hasArrayBug && d1isArr && d2isArr && d1size != d2size) {
			// D5 and up is fixed; only check arrays if the sizes are the same.
			return Datum(0);
		}

		if (g_director->getVersion() >= 600 && d1isArr && d2isArr) {
			if ((d1.type == PARRAY) != (d2.type == PARRAY))
				return Datum(0);
			if (g_director->getVersion() >= 700)	// The values are compared as in getPos
				return LC::eqDataStrict(d1, d2);
		}

		return LC::compareArrays(LC::eqData, d1, d2, false, true);
	}
	Datum check;
	check = d1.equalTo(d2);

	return check;
}

static uint getListSize(const Datum &list) {
	return list.type == PARRAY ? list.u.parr->arr.size() : list.u.farr->arr.size();
}

static const Datum &getListValue(const Datum &list, uint i) {
	return list.type == PARRAY ? list.u.parr->arr[i].v : list.u.farr->arr[i];
}

Datum LC::eqDataStrict(Datum d1, Datum d2) {
	// b_getPos and b_getOne will do case-sensitive
	// string comparison when determining a match.
	// As opposed to, y'know, the whole rest of
	// Director which is case insensitive.
	if (d1.type == STRING && d2.type == STRING) {
		return Datum(*d1.u.s == *d2.u.s ? 1 : 0);
	}

	if ((d1.type == STRING && d2.type == SYMBOL) || (d1.type == SYMBOL && d2.type == STRING))
		return Datum(d1.asString() == d2.asString() ? 1 : 0);

	// A number and a string are compared as strings: 1.0 is "1.0000"
	if ((d1.isNumeric() && d2.type == STRING) || (d1.type == STRING && d2.isNumeric()))
		return Datum(d1.asString() == d2.asString() ? 1 : 0);

	// Unlike for the operator, VOID is not 0
	if (d1.isVoid() || d2.isVoid())
		return Datum(d1.isVoid() && d2.isVoid() ? 1 : 0);

	// Nearly equal is not enough
	if ((d1.type == FLOAT || d2.type == FLOAT) && (d1.type == FLOAT || d1.type == INT) && (d2.type == FLOAT || d2.type == INT))
		return Datum(d1.asFloat() == d2.asFloat() ? 1 : 0);

	const bool isList1 = d1.isArray() || d1.type == PARRAY, isList2 = d2.isArray() || d2.type == PARRAY;
	if (isList1 && isList2) {
		// Before D6, ARRAYs and PARRAYs will do a pointer check, not a contents check
		if (g_director->getVersion() < 600)
			return Datum(d1.type == PARRAY ? d2.type == PARRAY && d1.u.parr == d2.u.parr : d2.type != PARRAY && d1.u.farr == d2.u.farr);

		// The names of properties do not matter
		if (getListSize(d1) != getListSize(d2))
			return Datum(0);

		for (uint i = 0; i < getListSize(d1); i++) {
			const Datum &v1 = getListValue(d1, i), &v2 = getListValue(d2, i);
			if (!(g_director->getVersion() >= 700 ? eqDataStrict(v1, v2) : eqData(v1, v2)).asInt())
				return Datum(0);
		}

		return Datum(1);
	}
	return LC::eqData(d1, d2);
}

void LC::c_eq() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(LC::eqData(d1, d2));
}

static bool isScriptObject(const Datum &d) {
	return d.type == OBJECT && d.u.obj->getObjType() == kScriptObj;
}

Datum LC::neqData(Datum d1, Datum d2) {
	// D4 and D5 never call a script or an instance of it unequal to anything
	if (g_director->getVersion() >= 400 && g_director->getVersion() < 600 && (isScriptObject(d1) || isScriptObject(d2)))
		return Datum(0);
	// invert the output of eqData
	return LC::eqData(d1, d2).asInt() ? 0 : 1;
}

void LC::c_neq() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(LC::neqData(d1, d2));
}

// Objects are neither less nor greater than anything, only two vectors or two dates have an order.
// Before D4 they count as 0. The objects of factories are large numbers in D4 and D5.
static bool haveOrder(Datum &d1, Datum &d2) {
	if (d1.type != OBJECT && d2.type != OBJECT)
		return true;

	if (g_director->getVersion() < 400) {
		if (d1.type == OBJECT)
			d1 = Datum(0);
		if (d2.type == OBJECT)
			d2 = Datum(0);
		return true;
	}

	if (g_director->getVersion() < 600 && !isScriptObject(d1) && !isScriptObject(d2))
		return true;

	return (LingoValues::toVector(d1) && LingoValues::toVector(d2)) || (LingoValues::toDate(d1) && LingoValues::toDate(d2));
}

// A list has no order with an object behind it
static bool isListBeforeObject(const Datum &d1, const Datum &d2) {
	return isList(d1) && (d2.type == OBJECT || d2.type == SPRITEREF || d2.isCastRef()) && g_director->getVersion() >= 600;
}

Datum LC::gtData(Datum d1, Datum d2) {
	if (isListBeforeObject(d1, d2))
		return Datum(0);

	if (d1.isArray() || d2.isArray() || d1.type == PARRAY || d2.type == PARRAY) {
		if (g_director->getVersion() >= 700)
			return Datum(LC::compareOrder(d1, d2) > 0 ? 1 : 0);

		return LC::compareArrays(LC::gtData, d1, d2, false, true);
	}
	Datum check;
	check = haveOrder(d1, d2) && d1 > d2 ? 1 : 0;
	return check;
}

void LC::c_gt() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(LC::gtData(d1, d2));
}

Datum LC::ltData(Datum d1, Datum d2) {
	if (isListBeforeObject(d1, d2))
		return Datum(0);

	if (d1.isArray() || d2.isArray() || d1.type == PARRAY || d2.type == PARRAY) {
		if (g_director->getVersion() >= 700)
			return Datum(LC::compareOrder(d1, d2) < 0 ? 1 : 0);

		return LC::compareArrays(LC::ltData, d1, d2, false, true);
	}
	Datum check;
	check = haveOrder(d1, d2) && d1 < d2 ? 1 : 0;
	return check;
}

void LC::c_lt() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(LC::ltData(d1, d2));
}

Datum LC::geData(Datum d1, Datum d2) {
	if (isListBeforeObject(d1, d2))
		return Datum(0);

	if (d1.isArray() || d2.isArray() || d1.type == PARRAY || d2.type == PARRAY) {
		if (g_director->getVersion() >= 700)
			return Datum(LC::compareOrder(d1, d2) >= 0 ? 1 : 0);

		return LC::compareArrays(LC::geData, d1, d2, false, true);
	}
	Datum check;
	check = haveOrder(d1, d2) && d1 >= d2 ? 1 : 0;
	return check;
}

void LC::c_ge() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(LC::geData(d1, d2));
}

Datum LC::leData(Datum d1, Datum d2) {
	if (isListBeforeObject(d1, d2))
		return Datum(0);

	if (d1.isArray() || d2.isArray() || d1.type == PARRAY || d2.type == PARRAY) {
		if (g_director->getVersion() >= 700)
			return Datum(LC::compareOrder(d1, d2) <= 0 ? 1 : 0);

		return LC::compareArrays(LC::leData, d1, d2, false, true);
	}
	Datum check;
	check = haveOrder(d1, d2) && d1 <= d2 ? 1 : 0;
	return check;
}

void LC::c_le() {
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();
	g_lingo->push(LC::leData(d1, d2));
}

void LC::c_jump() {
	int jump = g_lingo->readInt();
	g_lingo->_state->pc = g_lingo->_state->pc + jump - 2;
}

void LC::c_jumpifz() {
	int jump = g_lingo->readInt();
	int test = g_lingo->pop().asInt();
	if (test == 0) {
		g_lingo->_state->pc = g_lingo->_state->pc + jump - 2;
	}
}

void LC::c_whencode() {
	Common::String eventname(g_lingo->readString());
	Datum code = g_lingo->pop();
	Datum nullId;

	// the following when events are supported by D3
	if (eventname.equalsIgnoreCase("keyDown")) {
		g_lingo->setTheEntity(kTheKeyDownScript, nullId, kTheNOField, code);
	} else if (eventname.equalsIgnoreCase("keyUp")) {
		g_lingo->setTheEntity(kTheKeyUpScript, nullId, kTheNOField, code);
	} else if (eventname.equalsIgnoreCase("mouseDown")) {
		g_lingo->setTheEntity(kTheMouseDownScript, nullId, kTheNOField, code);
	} else if (eventname.equalsIgnoreCase("mouseUp")) {
		g_lingo->setTheEntity(kTheMouseUpScript, nullId, kTheNOField, code);
	} else if (eventname.equalsIgnoreCase("timeOut")) {
		g_lingo->setTheEntity(kTheTimeoutScript, nullId, kTheNOField, code);
	} else {
		warning("LC::c_whencode(): unsupported event handler %s", eventname.c_str());
	}
}

void LC::c_tell() {
	// swap out current window
	Datum window = g_lingo->pop();
	Window *currentWindow = g_director->getCurrentWindow();
	g_lingo->push(currentWindow);
	if (window.type != OBJECT || window.u.obj->getObjType() != kWindowObj) {
		warning("LC::c_tell(): wrong argument type: %s", window.type2str());
		return;
	}
	Window *w = static_cast<Window *>(window.u.obj);
	if (currentWindow != w) {
		w->ensureMovieIsLoaded();
		if (w->getCurrentMovie() == nullptr) {
			warning("LC::c_tell(): window has no movie");
			return;
		}
	}
	currentWindow->moveLingoState(w);
	g_director->setCurrentWindow(w);

}

void LC::c_telldone() {
	Datum returnWindow = g_lingo->pop();
	Window *currentWindow = g_director->getCurrentWindow();
	if (returnWindow.type != OBJECT || returnWindow.u.obj->getObjType() != kWindowObj) {
		warning("LC::c_telldone(): wrong return window type: %s", returnWindow.type2str());
		return;
	}
	Window *w = static_cast<Window *>(returnWindow.u.obj);
	currentWindow->moveLingoState(w);
	g_director->setCurrentWindow(w);
}


//************************
// Built-in functions
//************************

void LC::c_callcmd() {
	Common::String name(g_lingo->readString());

	int nargs = g_lingo->readInt();

	LC::call(name, nargs, false);
}

void LC::c_callfunc() {
	Common::String name(g_lingo->readString());

	int nargs = g_lingo->readInt();

	LC::call(name, nargs, true);
}

// Since D7, parts of a text can be used like lists. text.word[2..3] is compiled
// to getProp(text, #word, 2, 3), and the others are getPropRef() in the middle
// of a chain, setProp() with the value as the last argument, and count().
// Returns false if it is something else.
static bool callChunk(const Common::String &name, int nargs, bool allowRetVal) {
	const Datum prop = g_lingo->peek(nargs - 2);
	if (prop.type != SYMBOL)
		return false;

	ChunkType type;
	if (prop.u.s->equalsIgnoreCase("char"))
		type = kChunkChar;
	else if (prop.u.s->equalsIgnoreCase("word"))
		type = kChunkWord;
	else if (prop.u.s->equalsIgnoreCase("item"))
		type = kChunkItem;
	else if (prop.u.s->equalsIgnoreCase("line") || prop.u.s->equalsIgnoreCase("paragraph"))
		type = kChunkLine;
	else if (!name.equalsIgnoreCase("count"))
		return false;
	else if (prop.u.s->equalsIgnoreCase("chars"))	// These can only be counted
		type = kChunkChar;
	else if (prop.u.s->equalsIgnoreCase("words"))
		type = kChunkWord;
	else if (prop.u.s->equalsIgnoreCase("items"))
		type = kChunkItem;
	else if (prop.u.s->equalsIgnoreCase("lines") || prop.u.s->equalsIgnoreCase("paragraphs"))
		type = kChunkLine;
	else
		return false;

	const bool isCount = name.equalsIgnoreCase("count"), isRef = name.equalsIgnoreCase("getPropRef"), isSet = name.equalsIgnoreCase("setProp");
	const int indexes = nargs - 2 - isSet;
	if (isCount ? indexes != 0 : !((isRef || isSet || name.equalsIgnoreCase("getProp")) && (indexes == 1 || indexes == 2)))
		return false;

	Datum source = g_lingo->peek(nargs - 1);
	const Datum text = source.isVarRef() ? source.eval() : source;
	if (text.type != STRING)
		source = text;

	if (source.isCastRef()) {
		const CastMember *member = g_director->getCurrentMovie()->getCastMember(*source.u.cast);
		if (!member || !(member->isField() || g_lingo->isTextXtraRef(source)))
			return false;
	} else if (text.isVoid() || text.isNumeric() || text.type == SYMBOL) {
		g_lingo->dropStack(nargs);
		g_lingo->lingoError("Object expected");
		if (allowRetVal)
			g_lingo->pushVoid();
		return true;
	} else if (text.type != STRING && text.type != CHUNKREF) {
		return false;
	}

	Datum value;
	if (isSet)
		value = g_lingo->pop();

	bool isValid = true;
	int range[2] = { 0, 0 };
	for (int i = indexes - 1; i >= 0; i--) {
		const Datum index = g_lingo->pop();
		isValid = isValid && index.isNumeric();
		range[i] = index.type == FLOAT ? (int)round(index.u.f) : index.asInt();
	}

	const int first = range[0], last = range[1];
	g_lingo->dropStack(2);

	Datum result;
	if (!isValid) {
		g_lingo->lingoError("Integer expected");
	} else if (indexes && first < 1 && source.isCastRef()) {
		g_lingo->lingoError("Handler not found in object");
	} else if (last >= 1 && last < first && g_lingo->isTextXtraRef(source)) {
		g_lingo->lingoError("Handler not found in object");
	} else if (isCount) {
		result = LC::lastChunk(type, source).u.cref->startChunk;
	} else if (isSet) {
		if (source.isCastRef() || source.type == CHUNKREF)
			g_lingo->varAssign(LC::chunkRef(type, first, last, source), value.asString());
		else
			g_lingo->lingoError("Wrong type");
	} else {
		result = LC::chunkRef(type, first, last, source);
		if (!isRef)
			result = Datum(Common::String(g_lingo->evalChunkRef(result), Common::kUtf8));
	}

	if (allowRetVal)
		g_lingo->push(result);

	return true;
}

// Lists which are properties of lists and objects: x.list[2] is compiled to
// getProp(x, #list, 2), or getPropRef() in the middle, x.list[2] = 3 to
// setProp(x, #list, 2, 3) and x.list.count to count(x, #list).
// Returns false if it is something else.
static bool callListProp(const Common::String &name, int nargs, bool allowRetVal) {
	const char *method;
	if (nargs == 2 && name.equalsIgnoreCase("count"))
		method = "count";
	else if (nargs == 3 && (name.equalsIgnoreCase("getProp") || name.equalsIgnoreCase("getPropRef")))
		method = "getAt";
	else if (nargs == 4 && name.equalsIgnoreCase("setProp"))
		method = "setAt";
	else
		return false;

	Datum source = g_lingo->peek(nargs - 1);
	const Datum prop = g_lingo->peek(nargs - 2);
	if (source.type == CASTLIBREF && prop.type == SYMBOL && prop.u.s->equalsIgnoreCase("member") && nargs < 4 && g_director->getVersion() >= 1000) {
		const Datum index = nargs == 3 ? g_lingo->pop() : Datum();
		g_lingo->dropStack(2);

		if (nargs == 2) {
			g_lingo->push(Datum(g_lingo->getMembersNum(source.u.i)));
		} else {
			g_lingo->push(index);
			g_lingo->push(source);
			LB::b_member(2);
		}

		if (!allowRetVal)
			g_lingo->pop();
		return true;
	}

	if (prop.type != SYMBOL)
		return false;

	if (source.type == CASTREF) {
		// Only for lists, the rest are chunks and methods
		CastMember *member = g_director->getCurrentMovie()->getCastMember(*source.u.cast);
		if (!member || member->_erase || !member->hasProp(*prop.u.s))
			return false;

		const DatumType type = member->getProp(*prop.u.s).type;
		if (type != ARRAY && type != PARRAY && type != POINT && type != RECT)
			return false;
	} else if (source.type == SPRITEREF) {
		const Sprite *sprite = g_director->getCurrentMovie()->getScore()->getSpriteById(source.u.i);
		if (sprite && sprite->_cast && sprite->_cast->getSpriteMethod(name).type != VOIDSYM)
			return false;
	} else if (source.type != PARRAY && source.type != POINT && source.type != RECT && source.type != OBJECT) {
		return false;
	}

	Common::Array<Datum> args;
	for (int i = 2; i < nargs; i++)
		args.insert_at(0, g_lingo->pop());
	g_lingo->dropStack(2);

	Common::String propName = *prop.u.s;
	g_lingo->getObjectProp(source, propName);
	for (auto &arg : args)
		g_lingo->push(arg);
	const bool isSet = args.size() == 2;
	LC::call(method, args.size() + 1, allowRetVal && !isSet);
	if (allowRetVal && isSet)	// D7 compiles the assignment as a function
		g_lingo->pushVoid();

	return true;
}

// The properties of the style of texts, and since Director 11.5 those of fields, are
// also got with member.getProp(#fontSize) and set with member.setProp(#fontSize, 12)
static bool callStyleProp(CastMember *member, const Common::String &name, int nargs, bool allowRetVal) {
	const bool isSet = nargs == 3 && name.equalsIgnoreCase("setProp");
	if (!isSet && !(nargs == 2 && name.equalsIgnoreCase("getProp")))
		return false;
	const Datum value = isSet ? g_lingo->pop() : Datum();
	const Datum prop = g_lingo->pop();
	g_lingo->dropStack(1);

	Datum result;
	bool isKnown = false;
	if (prop.type == SYMBOL) {
		if (member->isField())
			isKnown = g_director->getVersion() >= 1150 && (prop.u.s->equalsIgnoreCase("font") || prop.u.s->equalsIgnoreCase("fontSize") ||
				prop.u.s->equalsIgnoreCase("fontStyle") || prop.u.s->equalsIgnoreCase("color") || prop.u.s->equalsIgnoreCase("foreColor"));
		else if (member->_type == kCastXtra && member->hasField(kTheText))
			isKnown = TextXtraCastMember::isStyleProp(*prop.u.s) || (!isSet && (prop.u.s->equalsIgnoreCase("text") || prop.u.s->equalsIgnoreCase("hyperlinks")));
	}

	if (!isKnown)
		g_lingo->lingoError(prop.type == SYMBOL ? "Handler not found in object" : "Symbol expected");
	else if (isSet)
		member->setProp(*prop.u.s, value);
	else
		result = member->getProp(*prop.u.s);
	if (allowRetVal)
		g_lingo->push(result);

	return true;
}

// Method call on a cast member or sprite, provided by an Asset Xtra
static bool callAssetMethod(const Common::String &name, int nargs, bool allowRetVal) {
	const Datum target = g_lingo->peek(nargs - 1);
	Symbol funcSym;
	if (target.type == CASTREF) {
		CastMember *member = g_director->getCurrentMovie()->getCastMember(*target.u.cast);
		if (member)
			funcSym = member->getMethod(name);
		if (member && funcSym.type == VOIDSYM && callStyleProp(member, name, nargs, allowRetVal))
			return true;
	} else if (target.type == SPRITEREF) {
		if (LB::callSpriteFunction(name, nargs, allowRetVal))
			return true;

		Sprite *sprite = g_director->getCurrentMovie()->getScore()->getSpriteById(target.u.i);
		if (sprite && sprite->_cast)
			funcSym = sprite->_cast->getSpriteMethod(name);
		if (funcSym.type == VOIDSYM && LB::callBehaviors(name, nargs, allowRetVal))
			return true;
	}

	if (funcSym.type == VOIDSYM)
		return false;
	if (!allowRetVal)
		g_lingo->_theResult = Datum();	// Like for other Xtras
	LC::call(funcSym, nargs, allowRetVal);
	return true;
}

bool LC::callOwnMethod(const Common::String &name, int nargs, bool allowRetVal) {
	const Datum target = g_lingo->peek(nargs - 1);
	Symbol funcSym;
	switch (target.type) {
	case OBJECT: {
		CoreObject *core = dynamic_cast<CoreObject *>(target.u.obj);
		if (core && core->call(name, nargs, allowRetVal))
			return true;

		funcSym = target.u.obj->getMethod(name);
		break;
	}

	case CASTREF:
	case SPRITEREF:
		return callAssetMethod(name, nargs, allowRetVal);

	case ARRAY:
	case PARRAY:
	case POINT:
	case RECT:
		if (g_lingo->_builtinListHandlers.contains(name) && !name.equalsIgnoreCase("list") && !name.equalsIgnoreCase("listP"))
			funcSym = g_lingo->_builtinListHandlers[name];
		else if (target.type == POINT && (name.equalsIgnoreCase("inside") || name.equalsIgnoreCase("map")))
			funcSym = g_lingo->_builtinFuncs[name];
		else if (target.type == RECT && (name.equalsIgnoreCase("inflate") || name.equalsIgnoreCase("intersect") || name.equalsIgnoreCase("map") || name.equalsIgnoreCase("offset") || name.equalsIgnoreCase("union")))
			funcSym = g_lingo->_builtinFuncs[name];
		break;

	default:
		break;
	}

	if (funcSym.type == VOIDSYM && name.equalsIgnoreCase("ilk"))
		funcSym = g_lingo->_builtinFuncs["ilk"];
	if (funcSym.type == VOIDSYM)
		return false;
	call(funcSym, nargs, allowRetVal);
	return true;
}

// Members and cast libraries know these commands themselves
static bool isObjectCommand(const Datum &object, const Common::String &name) {
	static const char *const memberCommands[] = {
		"copyToClipBoard", "duplicate", "erase", "findEmpty", "importByteArrayInto", "importFileInto",
		"move", "pasteClipBoardInto", "preLoad", "puppetTransition", "recordFont", "unLoad"
	};

	if (object.type == CASTLIBREF)
		return name.equalsIgnoreCase("save");

	if (object.type == CASTREF) {
		for (uint i = 0; i < ARRAYSIZE(memberCommands); i++)
			if (name.equalsIgnoreCase(memberCommands[i]))
				return true;
	}

	return false;
}

void LC::call(const Common::String &name, int nargs, bool allowRetVal) {
	if (debugChannelSet(3, kDebugLingoExec))
		g_lingo->printArgs(name.c_str(), nargs, "call:");

	if (nargs >= 2 && g_director->getVersion() >= 700 && callChunk(name, nargs, allowRetVal))
		return;

	Symbol funcSym;

	if (nargs > 0) {
		Datum firstArg = g_lingo->_state->stack[g_lingo->_state->stack.size() - nargs];

		// Factory/XObject method call
		if (firstArg.isVarRef()) { // first arg could be method name
			Datum objName(name);
			objName.type = VARREF;
			Datum obj = g_lingo->varFetch(objName, true);
			if (obj.type == OBJECT && (obj.u.obj->getObjType() & (kFactoryObj | kXObj))) {
				debugC(3, kDebugLingoExec, "Factory/XObject method called on object: <%s>", obj.asString(true).c_str());
				AbstractObject *target = obj.u.obj;
				if (firstArg.u.s->equalsIgnoreCase("mNew")) {
					target = target->clone();
				}
				funcSym = target->getMethod(*firstArg.u.s);
				if (funcSym.type != VOIDSYM) {
					g_lingo->_state->stack[g_lingo->_state->stack.size() - nargs] = funcSym.target; // Set first arg to target
					call(funcSym, nargs, allowRetVal);
				} else {
					g_lingo->lingoError("Object <%s> has no method '%s'", obj.asString(true).c_str(), firstArg.u.s->c_str());
				}
				return;
			}
			firstArg = g_lingo->_state->stack[g_lingo->_state->stack.size() - nargs] = firstArg.eval();
		}

		// Script/Xtra method call
		if (firstArg.type == OBJECT && !(firstArg.u.obj->getObjType() & (kFactoryObj | kXObj))) {
			debugC(3, kDebugLingoExec, "Script/Xtra method called on object: <%s>", firstArg.asString(true).c_str());
			AbstractObject *target = firstArg.u.obj;
			CoreObject *core = dynamic_cast<CoreObject *>(target);
			if (core && core->call(name, nargs, allowRetVal))
				return;

			// new() of a timeout object or of an instance of a script sets up that object
			if ((name.equalsIgnoreCase("birth") || name.equalsIgnoreCase("new")) && target->getObjType() != kValueObj &&
					!(target->getObjType() == kScriptObj && target->getInheritanceLevel() > 1)) {
				target = target->clone();
			}
			funcSym = target->getMethod(name);
			if (funcSym.type != VOIDSYM) {
				g_lingo->_state->stack[g_lingo->_state->stack.size() - nargs] = target; // Set first arg to target
				call(funcSym, nargs, allowRetVal);
				return;
			}
		}
	}

	if (g_director->getVersion() >= 700 && callListProp(name, nargs, allowRetVal))
		return;

	// Creates a cast member, also inside of a parent script which has its own "new"
	if (nargs > 0 && g_director->getVersion() >= 500 && name.equalsIgnoreCase("new") && g_lingo->peek(nargs - 1).type == SYMBOL) {
		call(g_lingo->_builtinFuncs["new"], nargs, allowRetVal);
		return;
	}

	if (nargs > 0 && (g_director->getVersion() >= 700 || (g_director->getVersion() >= 500 && g_lingo->peek(nargs - 1).type == CASTREF)) && callAssetMethod(name, nargs, allowRetVal))
		return;
	if (nargs > 0 && g_director->getVersion() >= 600 && g_director->getVersion() < 700 && g_lingo->peek(nargs - 1).type == SPRITEREF &&
			LB::callBehaviors(name, nargs, allowRetVal))
		return;

	// These commands of a member also have a result
	if (allowRetVal && nargs == 1 && g_director->getVersion() >= 700 && g_lingo->peek(0).type == CASTREF &&
			(name.equalsIgnoreCase("preload") || name.equalsIgnoreCase("unload"))) {
		const CastMemberID id = g_lingo->pop().asMemberID();
		const CastMember *member = g_director->getCurrentMovie()->getCastMember(id);
		g_lingo->push(Datum(member && !member->_erase ? 0 : LB::getEmptyMemberResult(id, 0)));
		return;
	}

	bool useListBuiltin = false;
	if (g_lingo->_builtinListHandlers.contains(name) && nargs >= 1) {
		Datum firstArg = g_lingo->peek(nargs - 1);
		if (firstArg.type == ARRAY || firstArg.type == PARRAY ||
				firstArg.type == POINT || firstArg.type == RECT) {
			useListBuiltin = true;
		}
	}

	// An object is asked before the scripts, which can have a handler of the same name
	const bool useBuiltin = useListBuiltin ||
		(nargs >= 1 && g_director->getVersion() >= 500 && isObjectCommand(g_lingo->peek(nargs - 1), name));

	// If we're calling from within a me object, and it has a function handler with a
	// matching name, include the me object in the CFrame (so we still get property lookups).
	// Doesn't matter that the first arg isn't the me object (which would have been caught
	// by the Factory/XObject code above).
	//
	// If the method is called from outside and without the object as the first arg,
	// it will still work using the normal getHandler lookup.
	// However properties will return garbage (the number 3??).
	if (!useBuiltin && g_lingo->_state->me.type == OBJECT) {
		AbstractObject *target = g_lingo->_state->me.u.obj;
		funcSym = target->getMethod(name);

		// The predefined methods of factories start with an "m", so "put" is the command and not mPut
		if (funcSym.type == HBLTIN && (target->getObjType() & (kFactoryObj | kXObj)) && !name.hasPrefixIgnoreCase("m"))
			funcSym = Symbol();
		if (funcSym.type != VOIDSYM) {
			call(funcSym, nargs, allowRetVal);
			return;
		}
	}

	// Handler
	if (!useBuiltin)
		funcSym = g_lingo->getHandler(name);

	if (useListBuiltin)
		funcSym = g_lingo->_builtinListHandlers[name];

	if (funcSym.type == VOIDSYM) { // The built-ins could be overridden
		// Builtin
		if (allowRetVal) {
			if (g_lingo->_builtinFuncs.contains(name)) {
				funcSym = g_lingo->_builtinFuncs[name];
			} else if (g_director->getVersion() >= 1000 && g_lingo->_builtinCmds.contains(name)) {
				funcSym = g_lingo->_builtinCmds[name];	// The value is VOID
			}
		} else {
			if (g_lingo->_builtinCmds.contains(name)) {
				funcSym = g_lingo->_builtinCmds[name];
			}
		}
	}

	if (funcSym.type == VOIDSYM && g_director->getVersion() >= 500 && g_lingo->openXtraWithHandler(name))
		funcSym = g_lingo->_builtinFuncs[name];

	// use lingo-the as fallback. we can only use functions as fallback, not properties
	if (funcSym.type == VOIDSYM && g_lingo->_theEntities.contains(name) && g_lingo->_theEntities[name]->isFunction) {
		Datum id;
		Datum res = g_lingo->getTheEntity(g_lingo->_theEntities[name]->entity, id, kTheNOField);
		g_lingo->push(res);
		return;
	}

	call(funcSym, nargs, allowRetVal);
}

void LC::call(const Symbol &funcSym, int nargs, bool allowRetVal) {
	int paramCount = nargs;
	Datum target = funcSym.target;

	if (funcSym.type == VOIDSYM) {
		if (funcSym.name) {
			// Lingo was also treating all 'the' entities as functions
			if (g_lingo->_theEntities.contains(*funcSym.name) && nargs == 0) {
				warning("Calling builtin '%s' as a function", funcSym.name->c_str());

				const TheEntity *entity = g_lingo->_theEntities[*funcSym.name];
				Datum id;
				id.u.i = 0;
				id.type = VOID;

				g_lingo->push(g_lingo->getTheEntity(entity->entity, id, 0));

				return;
			}

			g_lingo->lingoError("Call to undefined handler '%s'. Dropping %d stack items", funcSym.name->c_str(), nargs);
		} else {
			g_lingo->lingoError("Call to undefined handler. Dropping %d stack items", nargs);
		}

		for (int i = 0; i < nargs; i++)
			g_lingo->pop();

		// Push dummy value
		if (allowRetVal)
			g_lingo->pushVoid();

		return;
	}

	if (funcSym.type != HANDLER && target.type != VOID) {
		// Drop the target argument (only needed for user-defined methods)
		g_lingo->_state->stack.remove_at(g_lingo->_state->stack.size() - nargs);
		nargs--;
	}

	if (funcSym.nargs != -1) {
		if (funcSym.type == HANDLER || funcSym.type == HBLTIN) {
			// Lingo supports providing a different number of arguments than expected,
			// and several games rely on this behaviour.
			if (funcSym.nargs > nargs) {
				debugC(1, kDebugLingoExec, "Incorrect number of arguments for handler '%s' of type %s (%d, expected %d to %d). Adding extra %d voids",
							funcSym.name->c_str(), symbolType2str(funcSym.type), nargs, funcSym.nargs, funcSym.maxArgs, funcSym.nargs - nargs);
				while (nargs < funcSym.nargs) {
					Datum d;
					d.u.s = nullptr;
					d.type = VOID;
					g_lingo->push(d);
					nargs++;
				}
			}

			// mGet and mPut of factories ignore surplus arguments
			while (funcSym.type == HBLTIN && target.type == OBJECT && target.u.obj->getObjType() == kFactoryObj &&
					funcSym.maxArgs >= 0 && nargs > funcSym.maxArgs) {
				g_lingo->pop();
				nargs--;
			}
		} else if (funcSym.nargs > nargs) {
			warning("Incorrect number of arguments for builtin '%s' (%d, expected %d to %d). Dropping %d stack items.",
						funcSym.name->c_str(), nargs, funcSym.nargs, funcSym.maxArgs, nargs);

			for (int i = 0; i < nargs; i++)
				g_lingo->pop();

			// Push dummy value
			if (allowRetVal)
				g_lingo->pushVoid();

			return;
		} else if (funcSym.maxArgs < nargs) {
			// Lingo silently ignores surplus (trailing) arguments to the LIST
			// builtins (getLast/getAt/getOne/getPos/count), and games rely on it --
			// Verified against real Director 5/6/7: only the list builtins tolerate extra arguments
			// Drop the surplus only for list builtins;
			if (funcSym.type == FBLTIN_LIST || funcSym.type == HBLTIN_LIST) {
				debugC(1, kDebugLingoExec, "Dropping %d extra argument(s) for builtin '%s' (%d, expected %d to %d)",
							nargs - funcSym.maxArgs, funcSym.name->c_str(), nargs, funcSym.nargs, funcSym.maxArgs);

				while (nargs > funcSym.maxArgs) {
					g_lingo->pop();
					nargs--;
				}
			} else {
				warning("Incorrect number of arguments for builtin '%s' (%d, expected %d to %d). Dropping %d stack items.",
							funcSym.name->c_str(), nargs, funcSym.nargs, funcSym.maxArgs, nargs);

				for (int i = 0; i < nargs; i++)
					g_lingo->pop();

				if (allowRetVal)
					g_lingo->pushVoid();

				return;
			}
		}
	}

	if (funcSym.type != HANDLER) {
		g_debugger->builtinHook(funcSym);
		uint stackSizeBefore = g_lingo->_state->stack.size() - nargs;
		uint callstackSizeBefore = g_lingo->_state->callstack.size();

		// Methods of Xtras, and sound channels are one, set the result even if they have no value
		if (!allowRetVal && target.type == OBJECT && (target.u.obj->getObjType() == kXtraObj || dynamic_cast<SoundChannelObject *>(target.u.obj)))
			g_lingo->_theResult = Datum();

		if (target.type != VOID) {
			// Only need to update the me obj
			// Pushing an entire stack frame is not necessary
			Datum retMe = g_lingo->_state->me;
			g_lingo->_state->me = target;

			// WORKAROUND: m_Perform needs to know if value should be returned or not (to create a new context frames for handles)
			if (funcSym.name->equals("perform"))
				g_lingo->push(Datum(allowRetVal));

			(*funcSym.u.bltin)(nargs);
			g_lingo->_state->me = retMe;
		} else {
			// sendSprite/sendAllSprites/call/send can be used both as a command and
			// as a function (returning the handler's result).
			if (funcSym.name && (funcSym.name->equalsIgnoreCase("sendSprite") ||
					funcSym.name->equalsIgnoreCase("sendAllSprites") ||
					funcSym.name->equalsIgnoreCase("call") ||
					funcSym.name->equalsIgnoreCase("send") ||
					funcSym.name->equalsIgnoreCase("callAncestor") ||
					funcSym.name->equalsIgnoreCase("sendAncestor")))
				g_lingo->push(Datum(allowRetVal));

			(*funcSym.u.bltin)(nargs);
		}

		uint stackSize = g_lingo->_state->stack.size();

		if (funcSym.u.bltin != LB::b_return && funcSym.u.bltin != LB::b_value) {
			if (g_lingo->_state->callstack.size() < callstackSizeBefore) {
				// The builtin called a handler, and an error there ended all of
				// the scripts
				g_lingo->dropStack(stackSize);
			} else if (stackSize == stackSizeBefore + 1) {
				if (!allowRetVal) {
					Datum extra = g_lingo->pop();

					// A value nobody takes becomes the result, as with handlers
					if (extra.type != VOID || funcSym.type == HBLTIN_LIST || funcSym.type == FBLTIN_LIST)
						g_lingo->_theResult = extra;
					if (extra.type != VOID && target.type == VOID && funcSym.type != HBLTIN_LIST && funcSym.type != HBLTIN)
						warning("Builtin '%s' dropping return value: %s", funcSym.name->c_str(), extra.asString(true).c_str());
				}
			} else if (stackSize == stackSizeBefore) {
				if (!allowRetVal && funcSym.type == HBLTIN_LIST) {
					g_lingo->_theResult = Datum(0);
				} else if (allowRetVal) {
					// After a script error there is none
					const bool hasError = g_lingo->_abort || (g_lingo->_expectError && g_lingo->_caughtError);
					if (!hasError && funcSym.type == HBLTIN_LIST) {
						g_lingo->push(Datum(0));	// Commands which change lists
						return;
					}

					if (!hasError && (funcSym.type != CBLTIN || g_director->getVersion() < 1000))
						g_lingo->lingoError("Builtin '%s' did not return value", funcSym.name->c_str());
					g_lingo->pushVoid();
				}
			} else if (stackSize > stackSizeBefore) {
				// It has left arguments below its value
				warning("BUILDBOT: Builtin '%s' returned extra %d values", funcSym.name->c_str(), stackSize - stackSizeBefore);
				const Datum value = g_lingo->pop();
				g_lingo->dropStack(stackSize - stackSizeBefore - 1);
				if (allowRetVal)
					g_lingo->push(value);
			} else {
				error("Builtin '%s' popped extra %d values", funcSym.name->c_str(), stackSizeBefore - stackSize);
			}
		}
		return;
	}

	Datum defaultRetVal;
	if (funcSym.target && funcSym.target->getObjType() == kFactoryObj && funcSym.name->equalsIgnoreCase("mNew")) {
		defaultRetVal = funcSym.target; // return me
	}

	g_lingo->pushContext(funcSym, allowRetVal, defaultRetVal, paramCount, nargs);
}

void LC::c_procret() {
	// Equivalent of Lingo's "exit" command.
	// If we hit this instruction, wipe whatever new is on the Lingo stack,
	// as we could e.g. be in a loop.
	// Returning a value must be done by calling LB::b_return().
	Common::Array<CFrame *> &callstack = g_lingo->_state->callstack;
	CFrame *fp = callstack.back();
	int extra = g_lingo->_state->stack.size() - fp->stackSizeBefore;
	if (extra > 0) {
		debugC(5, kDebugLingoExec, "c_procret: dropping %d items", extra);
		g_lingo->dropStack(extra);
	} else if (extra < 0) {
		error("c_procret: handler %s has a stack delta size of %d", fp->sp.name->c_str(), extra);
	}

	procret();
}

void LC::procret() {
	// Lingo stack must be empty or have one value
	Common::Array<CFrame *> &callstack = g_lingo->_state->callstack;

	if (callstack.size() == 0) {
		warning("LC::c_procret(): Call stack underflow");
		g_lingo->_abort = true;
		return;
	}

	g_lingo->popContext();

	if (callstack.size() == 0) {
		debugC(5, kDebugLingoExec, "Call stack empty, returning");
		g_lingo->_abort = true;
		return;
	}
}


void LC::c_delete() {
	Datum d = g_lingo->pop();

	Datum field;
	int start, end;
	if (d.type == CHUNKREF) {
		// bail out if the chunk is invalid
		if (d.u.cref->start == -1)
			return;
		start = d.u.cref->start;
		end = d.u.cref->end;
		field = d.u.cref->source;
		while (field.type == CHUNKREF) {
			if (field.u.cref->start == -1)
				return;
			start += field.u.cref->start;
			end += field.u.cref->start;
			field = field.u.cref->source;
		}
		if (!field.isVarRef() && !field.isCastRef()) {
			warning("BUILDBOT: c_delete: bad chunk ref field type: %s", field.type2str());
			return;
		}
	} else if (d.isRef()) {
		field = d;
		start = 0;
		end = -1;
	} else {
		warning("BUILDBOT: c_delete: bad field type: %s", d.type2str());
		return;
	}

	if (start < 0)
		return;
	// Characters with the end before the start. Older versions repeat what is between them.
	if (d.type == CHUNKREF && end < start && g_director->getVersion() >= 700)
		return;

	Common::U32String text = g_lingo->evalChunkRef(field);
	if (d.type == CHUNKREF) {
		switch (d.u.cref->type) {
		case kChunkChar:
			break;
		case kChunkWord:
			while (end < (int)text.size() && Common::isSpace(text[end]))
				end++;
			break;
		case kChunkItem:
		case kChunkLine:
			{
				Common::u32char_type_t split = (d.u.cref->type == kChunkItem) ? g_lingo->_itemDelimiter : '\r';
				bool isFirstItem = (start == 0) || ((start > 0) && (text[start-1] != split));
				bool isLastItem = (end == ((int)text.size())) || ((end < ((int)text.size())) && (text[end] != split));
				if (isFirstItem && isLastItem) {
					// if the target is a whole line, change nothing
				} else if (g_lingo->isTextXtraRef(field)) {
					// items keep their delimiters, lines go with the one after them
					if (d.u.cref->type == kChunkLine && end < (int)text.size())
						end++;
				} else if (isFirstItem) {
					// when deleting the first item, include the delimiter after the item
					end++;
				} else {
					// deleting another item, remove the delimiter in front
					start--;
				}
			}
			break;
		}
	}

	int unused;
	if (TextXtraCastMember *member = g_lingo->getTextXtraRange(field, unused, unused)) {
		member->replaceText(start, end >= 0 ? end : text.size(), Common::U32String());
		return;
	}

	Common::U32String res = text.substr(0, start);
	if (end >= 0) {
		res += text.substr(end);
	}
	Datum s;
	s.u.s = new Common::String(res, Common::kUtf8);
	s.type = STRING;
	g_lingo->varAssign(field, s);
}

void LC::c_hilite() {
	Datum d = g_lingo->pop();

	CastMemberID fieldId;
	int start, end;
	if (d.type == CHUNKREF) {
		start = d.u.cref->start;
		end = d.u.cref->end;
		Datum src = d.u.cref->source;
		while (src.type == CHUNKREF) {
			start += src.u.cref->start;
			end += src.u.cref->start;
			src = src.u.cref->source;
		}
		if (src.isCastRef()) {
			fieldId = *src.u.cast;
		} else {
			warning("BUILDBOT: c_hilite: bad chunk ref field type: %s", src.type2str());
			return;
		}
	} else if (d.isCastRef()) {
		fieldId = *d.u.cast;
		start = 0;
		end = -1;
	} else {
		warning("BUILDBOT: c_hilite: bad field type: %s", d.type2str());
		return;
	}

	if (start < 0)
		return;

	Score *score = g_director->getCurrentMovie()->getScore();
	uint16 spriteId = score->getSpriteIdByMemberId(fieldId);
	if (spriteId == 0)
		return;

	Channel *channel = score->getChannelById(spriteId);
	if (channel->_sprite->_cast && channel->_sprite->_cast->_type == kCastText && channel->_widget) {
		((Graphics::MacText *)channel->_widget)->setSelection(start, true);
		((Graphics::MacText *)channel->_widget)->setSelection(end, false);
	}
}

void LC::c_fieldref() {
	Datum castLib;
	if (g_director->getVersion() >= 500)
		castLib = g_lingo->pop();
	Datum member = g_lingo->pop();
	Datum res = g_lingo->toCastMemberID(member, castLib, kCastText);
	res.type = FIELDREF;
	g_lingo->push(res);
}

void LC::c_field() {
	LC::c_fieldref();
	Datum d = g_lingo->pop();
	Datum ref = d.eval();
	g_lingo->push(ref.eval());
}

void LC::c_asserterror() {
	g_lingo->_expectError = true;
	g_lingo->_caughtError = false;
}

void LC::c_asserterrordone() {
	if (!g_lingo->_caughtError) {
		warning("BUILDBOT: c_asserterrordone: did not catch error");
	}
	g_lingo->_expectError = false;
}

} // End of namespace Director
