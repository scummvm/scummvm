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

#ifndef DIRECTOR_LINGO_XLIBS_E_EUCLID_H
#define DIRECTOR_LINGO_XLIBS_E_EUCLID_H

namespace Director {

class EuclidXObject : public Object<EuclidXObject> {
public:
	EuclidXObject(ObjectType objType);
};

namespace EuclidXObj {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_dispose(int nargs);
void m_degtoRad(int nargs);
void m_radtoDeg(int nargs);
void m_sin(int nargs);
void m_cos(int nargs);
void m_tan(int nargs);
void m_csc(int nargs);
void m_sec(int nargs);
void m_cot(int nargs);
void m_arcTan(int nargs);
void m_power(int nargs);
void m_natExp(int nargs);
void m_natLog(int nargs);

} // End of namespace EuclidXObj

} // End of namespace Director

#endif
