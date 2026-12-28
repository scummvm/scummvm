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

#ifndef DIRECTOR_LINGO_XTRAS_R_RESOLUTION_H
#define DIRECTOR_LINGO_XTRAS_R_RESOLUTION_H

namespace Director {

class ResolutionXtraObject : public Object<ResolutionXtraObject> {
public:
	ResolutionXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;

	int _width = 0;		// The mode a movie asked for, 0 without one
	int _height = 0;
	int _depth = 0;
	int _error = 0;
};

namespace ResolutionXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_test_resolution(int nargs);
void m_set_resolution(int nargs);
void m_reset_resolution(int nargs);
void m_set_auto_switching(int nargs);
void m_get_display_modes(int nargs);
void m_get_current_display_mode(int nargs);
void m_center_stage(int nargs);
void m_enable_task_switching(int nargs);
void m_disable_task_switching(int nargs);
void m_hide_desktop(int nargs);
void m_show_desktop(int nargs);
void m_hide_control_strip(int nargs);
void m_show_control_strip(int nargs);
void m_show_taskbar(int nargs);
void m_hide_taskbar(int nargs);
void m_version(int nargs);
void m_get_error(int nargs);

} // End of namespace ResolutionXtra

} // End of namespace Director

#endif
