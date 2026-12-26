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

/*************************************
 *
 * USED IN:
 * The Apartment
 *
 *************************************/

/*
 * --PopMenu, Tool, 1.0, 4/1/90
 * --© 1989, 1990 MacroMind, Inc.
 * -- by Jeff Tanner
 * ------------------------------------------------
 * ------------------------------------------------
 * --  IMPORTANT NOTE:  In Lingo, build PopMenus after using
 * --    the command installMenu.  On the Mac, Pop-up menus are
 * --    extensions of the menu bar.  When the command installMenu
 * --    is called, this will remove all menus currently on
 * --    the menubar (including pop-up menus) and only install those
 * --    menus defined in the text window referenced by the
 * --    castNum parameter.  If installMenu is used after
 * --    creating PopMenus, these PopMenus must be disposed of
 * --    and then recreated.
 * ------------------------------------------------
 * --  MENULIST NOTE: In Lingo, there are several ways
 * --      to build the menu list for a PopUp menu.
 * --
 * --      - a menulist can be a continuous string
 * --          with items separated by semicolons.
 * --          example: "item1;item2;item3"
 * --
 * --      - a menulist can be a set of strings, each
 * --          representing an item, separated by
 * --          &return& and ending with &return
 * --          example: "item1"&return&"item2"&return
 * --
 * --      - a menulist could come from a cast member with
 * --          each menu item separated by a carrage return.
 * --          example: set menulist to the text of cast A31
 * ------------------------------------------------
 * --  MENUITEM NOTE: Use only alphanumeric characters,
 * --      0 - 9 and A - Z.  Avoid dashes.  Indicate
 * --      style by "item1;item2<B;item3<U"
 * --      To change an item's style, add < followed by a
 * --      character at the end of the menu item text:
 * --          <B  Bold
 * --          <U  Underlined
 * --          <I  Italics
 * --          <S  Shadowed
 * --          <O  Outlined
 * ------------------------------------------------
 * ------------------------------------------------
 * --=METHODS=--
 * XSI     mNew, menuList, menuID --Creates a new instance of the XObject.
 * --   menuItemList - "item1;item2<B;item3<U"
 * --      Separate all items with semicolons.
 * --      Maximum character length of menulist is 256.
 * --   menuID - to avoid resourse conflict with Director,
 * --      use a menu ID between 100 and 1000.
 * --
 * X   mDispose --Disposes of the XObject instance.
 * S   mName --Returns the name of the XObject.
 * ------------------------------------------------
 * ------------------------------------------------
 * XS  mAppendMenu, menuList --Adds items to menuList.
 * XI  mDisableItem, itemNum --Disables item in pop up menu.
 * XI  mEnableItem, itemNum --Enables item in pop up menu.
 * SI  mGetItem, itemNum --Returns item in pop up menu.
 * I   mGetMenuID --Returns the assigned Menu ID number.
 * ------------------------------------------------
 * ------------------------------------------------
 * IIII    mPopNum, Left, Top, itemNum --Returns selected item's number.
 * SIII    mPopText, Left, Top, itemNum --Returns selected item's text.
 * ------------------------------------------------
 * ------------------------------------------------
 * XIS mSetItem, itemNum, newItemText --Sets changes to an item in pop up menu
 * XI  mSetItemMark, markNum --Sets marker for pop up menu: default is check.
 * XI  mSmart, TrueOrFalse --Remembers last selection if itemNum is 0
 * XII mSetItemIcon, itemNum, iconID --Attaches an icon to menu item, id# 257 - 511
 * ------------------------------------------------
 * ------------------------------------------------
 */

#include "common/events.h"
#include "common/system.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/archive.h"
#include "director/window.h"

#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/p/popupmenuxobj.h"

#include "graphics/macgui/macpopupmenu.h"

namespace Director {

const char *const PopUpMenuXObj::xlibName = "PopMenu";
const XlibFileDesc PopUpMenuXObj::fileNames[] = {
	{ "PopMenu",			nullptr },
	{ "PopUp Menu XObj",	nullptr },
	{ nullptr,				nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				PopUpMenuXObj::m_new,			 2, 2,	200 },	// D2
	{ "AppendMenu",			PopUpMenuXObj::m_appendMenu,	 1, 1,	200 },	// D2
	{ "DisableItem",		PopUpMenuXObj::m_disableItem,	 1, 1,	200 },	// D2
	{ "EnableItem",			PopUpMenuXObj::m_enableItem,	 1, 1,	200 },	// D2
	{ "GetItem",			PopUpMenuXObj::m_getItem,		 1, 1,  200 },	// D2
	{ "GetMenuID",			PopUpMenuXObj::m_getMenuID,		 0, 0,  200 },	// D2
	{ "PopNum",				PopUpMenuXObj::m_popNum,		 3, 3,  200 },	// D2
	{ "PopText",			PopUpMenuXObj::m_popText,		 3, 3,  200 },	// D2
	{ "SetItem",			PopUpMenuXObj::m_setItem,		 2, 2,  200 },	// D2
	{ "SetItemMark",		PopUpMenuXObj::m_setItemMark,	 1, 1,  200 },	// D2
	{ "Smart",				PopUpMenuXObj::m_smart,			 1, 1,  200 },	// D2
	{ "SetItemIcon",		PopUpMenuXObj::m_setItemIcon,	 2, 2,  200 },	// D2
	{ nullptr, nullptr, 0, 0, 0 }
};

void PopUpMenuXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		PopUpMenuXObject::initMethods(xlibMethods);
		PopUpMenuXObject *xobj = new PopUpMenuXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);

		// The icons of the items can be in the file of the XObject
		if (!path.empty() && !g_director->_allSeenResFiles.contains(path)) {
			Common::SharedPtr<Archive> archive(new MacArchive());
			if (archive->openFile(path)) {
				g_director->_allSeenResFiles.setVal(path, archive);
				g_director->addArchiveToOpenList(path);
			}
		}
	}
}

void PopUpMenuXObj::close(ObjectType type) {
	if (type == kXObj) {
		PopUpMenuXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

PopUpMenuXObject::PopUpMenuXObject(ObjectType ObjectType) : Object<PopUpMenuXObject>("PopMenu") {
	_objType = ObjectType;
}

// Lingo has Unicode, the menu the characters of its font
static Common::String popMenuText() {
	return g_lingo->pop().asString().decode(Common::kUtf8).encode(g_director->getPlatformEncoding());
}

static void pushItemText(const Graphics::MacMenuItem *item) {
	g_lingo->push(Datum(item ? item->text.decode(g_director->getPlatformEncoding()).encode(Common::kUtf8) : Common::String()));
}

void PopUpMenuXObj::m_new(int nargs) {
	PopUpMenuXObject *me = static_cast<PopUpMenuXObject *>(g_lingo->_state->me.u.obj);

	int menuId = g_lingo->pop().asInt();
	Common::String menuList = popMenuText();
	if (menuId < 100 || menuId > 1000) {
		warning("PopUpMenuXObj::m_new: Menu ID %d is not between 100 and 1000", menuId);
		g_lingo->push(Datum(-50));
		return;
	}

	me->_menu = Common::SharedPtr<Graphics::MacPopUp>(new Graphics::MacPopUp(g_director->_wm, menuList));
	me->_menuId = menuId;

	g_lingo->push(g_lingo->_state->me);
}

static PopUpMenuXObject *getMenu() {
	PopUpMenuXObject *me = static_cast<PopUpMenuXObject *>(g_lingo->_state->me.u.obj);
	if (!me->_menu)
		warning("PopUpMenuXObj: The object has no menu");
	return me->_menu ? me : nullptr;
}

static Graphics::MacMenuItem *getMenuItem(int item) {
	PopUpMenuXObject *me = getMenu();
	return me ? me->_menu->getItem(item) : nullptr;
}

static int popUp() {
	int itemNum = g_lingo->pop().asInt();
	int top = g_lingo->pop().asInt();
	int left = g_lingo->pop().asInt();
	PopUpMenuXObject *me = getMenu();
	if (!me)
		return 0;
	if (itemNum < 0) {
		warning("PopUpMenuXObj: Item %d is less than zero", itemNum);
		return 0;
	}

	const bool isRemembered = me->_isSmart && !itemNum;
	if (isRemembered)
		itemNum = me->_lastItem;

	// It is only marked while the menu is open
	Graphics::MacMenuItem *item = me->_menu->getItem(itemNum);
	if (item) {
		item->checked = me->_mark != 0;
		item->checkSymbol = me->_mark;
	}
	const Common::Rect windowRect = g_director->getCurrentWindow()->getMacWindow()->getInnerDimensions();
	const int selected = me->_menu->run(left + windowRect.left, top + windowRect.top, itemNum);
	if (item)
		item->checked = false;

	if (isRemembered)
		me->_lastItem = selected;
	if (g_system->getEventManager()->shouldQuit())
		g_director->processEventQUIT();
	return selected;
}

void PopUpMenuXObj::m_popNum(int nargs) {
	g_lingo->push(Datum(popUp()));
}

void PopUpMenuXObj::m_popText(int nargs) {
	pushItemText(getMenuItem(popUp()));
}

void PopUpMenuXObj::m_smart(int nargs) {
	PopUpMenuXObject *me = static_cast<PopUpMenuXObject *>(g_lingo->_state->me.u.obj);
	me->_isSmart = g_lingo->pop().asInt() != 0;
}

void PopUpMenuXObj::m_appendMenu(int nargs) {
	Common::String items = popMenuText();
	PopUpMenuXObject *me = getMenu();
	if (me)
		me->_menu->appendItems(items);
}

void PopUpMenuXObj::m_disableItem(int nargs) {
	Graphics::MacMenuItem *item = getMenuItem(g_lingo->pop().asInt());
	if (item)
		item->enabled = false;
}

void PopUpMenuXObj::m_enableItem(int nargs) {
	Graphics::MacMenuItem *item = getMenuItem(g_lingo->pop().asInt());
	if (item)
		item->enabled = true;
}

void PopUpMenuXObj::m_getItem(int nargs) {
	pushItemText(getMenuItem(g_lingo->pop().asInt()));
}

void PopUpMenuXObj::m_getMenuID(int nargs) {
	g_lingo->push(Datum(static_cast<PopUpMenuXObject *>(g_lingo->_state->me.u.obj)->_menuId));
}

void PopUpMenuXObj::m_setItem(int nargs) {
	Common::String text = popMenuText();
	Graphics::MacMenuItem *item = getMenuItem(g_lingo->pop().asInt());
	if (item)
		item->text = text;
}

void PopUpMenuXObj::m_setItemMark(int nargs) {
	PopUpMenuXObject *me = static_cast<PopUpMenuXObject *>(g_lingo->_state->me.u.obj);
	me->_mark = g_lingo->pop().asInt() & 0xff;
}

void PopUpMenuXObj::m_setItemIcon(int nargs) {
	int iconId = g_lingo->pop().asInt();
	int itemNum = g_lingo->pop().asInt();
	PopUpMenuXObject *me = getMenu();
	if (!me)
		return;
	if (iconId < 256 || iconId > 512) {
		warning("PopUpMenuXObj::m_setItemIcon: Icon %d is not between 256 and 512", iconId);
		return;
	}

	Common::Array<uint32> icon;
	for (auto &it : g_director->_allOpenResFiles) {
		Common::SharedPtr<Archive> archive = g_director->_allSeenResFiles.getValOrDefault(it);
		if (!archive || !archive->hasResource(MKTAG('I', 'C', 'O', 'N'), iconId))
			continue;
		Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(archive->getResource(MKTAG('I', 'C', 'O', 'N'), iconId));
		for (int i = 0; i < 32; i++)
			icon.push_back(stream->readUint32BE());
		break;
	}
	if (icon.empty())
		warning("PopUpMenuXObj::m_setItemIcon: There is no icon %d", iconId);
	me->_menu->setIcon(itemNum, icon);
}

} // End of namespace Director
