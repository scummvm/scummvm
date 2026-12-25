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

#ifndef DIRECTOR_LINGO_XLIBS_PANEL_H
#define DIRECTOR_LINGO_XLIBS_PANEL_H

namespace Director {

class WindowXObject;

class PanelXObject : public Object<PanelXObject> {
public:
	enum Kind {
		kPushButton,
		kCheckBox,
		kRadioButton,
		kStaticText,
		kPicture
	};

	PanelXObject(ObjectType objType);
	PanelXObject(const PanelXObject &obj);

	void dispose() override;
	bool isControl() const { return _kind <= kRadioButton; }
	void draw(Graphics::ManagedSurface *surface, bool pressed);
	void redraw();

	Kind _kind = kPushButton;
	Datum _panelName;
	Common::String _title;
	Datum _value;
	int _hilite = 0;
	bool _visible = false;
	Common::Rect _rect;
	WindowXObject *_owner = nullptr;	// Until one of them is disposed

private:
	void drawBitmap(Graphics::ManagedSurface *surface);
};

namespace PanelXObj {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_name(int nargs);
void m_show(int nargs);
void m_hide(int nargs);
void m_update(int nargs);
void m_move(int nargs);
void m_size(int nargs);
void m_drag(int nargs);
void m_setValue(int nargs);
void m_getValue(int nargs);
void m_setHilite(int nargs);
void m_getHilite(int nargs);
void m_setTitle(int nargs);
void m_getTitle(int nargs);
void m_mouseDown(int nargs);
void m_bounds(int nargs);

} // End of namespace PanelXObj

} // End of namespace Director

#endif
