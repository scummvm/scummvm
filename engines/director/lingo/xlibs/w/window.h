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

#ifndef DIRECTOR_LINGO_XLIBS_WINDOW_H
#define DIRECTOR_LINGO_XLIBS_WINDOW_H

namespace Director {

class PanelXObject;
class XObjectWindow;

class WindowXObject : public Object<WindowXObject> {
public:
	WindowXObject(ObjectType objType);
	WindowXObject(const WindowXObject &obj);

	void dispose() override;
	/** Forget everything without the window manager, which deletes the windows itself at the end. */
	void release();
	void create(const Common::String &kind, const Common::String &title);
	void setVisible(bool visible);
	void redraw();

	void addPanel(const Datum &name, const Datum &panel);
	Datum getPanel(const Datum &name) const;
	/** The last panel at this place, VOID if there is none. */
	Datum findPanel(const Common::Point &pos) const;

	XObjectWindow *_window = nullptr;	// Belongs to the window manager
	Common::Array<Datum> _panels;
	Datum _handler;
};

namespace WindowXObj {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_name(int nargs);
void m_select(int nargs);
void m_show(int nargs);
void m_hide(int nargs);
void m_move(int nargs);
void m_size(int nargs);
void m_addPanel(int nargs);
void m_getPanel(int nargs);
void m_setHandler(int nargs);
void m_getHandler(int nargs);
void m_idle(int nargs);
void m_activate(int nargs);
void m_update(int nargs);
void m_mouseUp(int nargs);
void m_mouseDown(int nargs);
void m_keyDown(int nargs);
void m_windowPtr(int nargs);
void m_setTitle(int nargs);
void m_disposeAll(int nargs);
void m_nthWindow(int nargs);

} // End of namespace WindowXObj

} // End of namespace Director

#endif
