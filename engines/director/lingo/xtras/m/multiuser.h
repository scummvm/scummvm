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

#ifndef DIRECTOR_LINGO_XTRAS_M_MULTIUSER_H
#define DIRECTOR_LINGO_XTRAS_M_MULTIUSER_H

namespace Director {

class MultiuserXtraObject : public Object<MultiuserXtraObject> {
public:
	MultiuserXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	bool _isUsed = false;	// Messages can be asked for
};

namespace MultiuserXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_BreakConnection(int nargs);
void m_CheckNetMessages(int nargs);
void m_ConnectToNetServer(int nargs);
void m_GetNetAddressCookie(int nargs);
void m_GetNetErrorString(int nargs);
void m_GetNetMessage(int nargs);
void m_GetNetOutgoingBytes(int nargs);
void m_GetNumberWaitingNetMessages(int nargs);
void m_GetPeerConnectionList(int nargs);
void m_SendNetMessage(int nargs);
void m_SetNetBufferLimits(int nargs);
void m_SetNetMessageHandler(int nargs);
void m_WaitForNetConnection(int nargs);

} // End of namespace MultiuserXtra

} // End of namespace Director

#endif
