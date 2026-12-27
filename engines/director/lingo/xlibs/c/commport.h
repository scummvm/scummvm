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

#ifndef DIRECTOR_LINGO_XLIBS_C_COMMPORT_H
#define DIRECTOR_LINGO_XLIBS_C_COMMPORT_H

namespace Director {

class CommPortXObject : public Object<CommPortXObject> {
public:
	CommPortXObject(ObjectType objType);
};

namespace CommPortXObj {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_dispose(int nargs);
void m_name(int nargs);
void m_portName(int nargs);
void m_status(int nargs);
void m_error(int nargs);
void m_setup(int nargs);
void m_setBaudRate(int nargs);
void m_baudRate(int nargs);
void m_setDataBits(int nargs);
void m_dataBits(int nargs);
void m_setStopBits(int nargs);
void m_stopBits(int nargs);
void m_setParity(int nargs);
void m_parity(int nargs);
void m_setFlowCtl(int nargs);
void m_flowCtl(int nargs);
void m_writeChar(int nargs);
void m_writeString(int nargs);
void m_writeCount(int nargs);
void m_writeFlush(int nargs);
void m_readChar(int nargs);
void m_readString(int nargs);
void m_readCount(int nargs);
void m_readFlush(int nargs);

} // End of namespace CommPortXObj

} // End of namespace Director

#endif
