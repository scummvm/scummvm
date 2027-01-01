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

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/m/multiuser.h"

/**************************************************
 *
 * USED IN:
 * Standard Director Xtra
 *
 **************************************************/

/*
-- xtra Multiuser
new object me
-- Template handlers --
BreakConnection object me, String userID -- break a peer connection.
CheckNetMessages object me, * -- processes waiting messages and calls their handlers.
ConnectToNetServer object me, * -- connect to a server
GetNetAddressCookie object me, * -- returns a cookie to be used for peer to peer connections
GetNetErrorString object me, Integer errorCode -- returns string representation of an error code
GetNetMessage object me -- returns the oldest net message
GetNetOutgoingBytes object me, * -- returns the current size of the outgoing overflow buffer, or a peer connection's outgoing overflow buffer
GetNumberWaitingNetMessages object me -- returns the number of unread messages
GetPeerConnectionList object me -- returns a list of peer connections.
SendNetMessage object me, * -- send a message over the net
SetNetBufferLimits object me, Integer tcpipReadSize, Integer maxMessageSize, Integer maxIncomingUnreadMsgs -- set allocated memory and message limits
SetNetMessageHandler object me, any handler, any handlerObject, * -- set the net message callback handler
WaitForNetConnection object me, * -- wait for connection from other computer

All but GetNetMessage, GetNetErrorString and the lists and numbers return 0 or an error code.
- ConnectToNetServer: one of
  user, password, server, port, movie, [1 for a text connection], [encryption key]
  server, port, [#userID, #password, #movieID and others], [#smus or #text], [encryption key], [UDP port]
  [#remoteAddress, #logonInfo: list as above, #remoteTCPPort, #mode, #encryptionKey, #localAddress, #localTCPPort,
  #localUDPPort]
  The usual port is 1626. The result comes later, as a message with the subject "ConnectToNetServer". #text connects to
  other servers, for example for mail. Then only the content of messages is sent.
- WaitForNetConnection: user, port, [connections, else 4], [encryption key], [UDP port], or one list with #userID,
  #localTCPPort, #maxConnections, #encryptionKey, #localAddress, #localUDPPort. Answers with the subject
  "WaitForNetConnection".
- SendNetMessage: recipients, [subject], [content], [error code], or one list with #recipients, #subject, #content,
  #errorCode, #udp. Recipients are a user, a group "@name", a command of the server or a list of them. "@AllUsers" are all of
  the movie. Content can be any value which is not an object: numbers, strings, symbols, lists, points, rects, colors, dates,
  vectors, transforms, pictures and media of members.
- GetNetMessage: [#errorCode, #recipients, #senderID, #subject, #content, #timeStamp (milliseconds of the server)], and #udp
  since D8.5. The subject is "ConnectionProblem" if the connection was lost.
- SetNetMessageHandler: symbol or 0, object, [subject], [sender], [boolean]. With "" or without them for all subjects and
  senders. With TRUE the message is the argument of the handler, else it calls GetNetMessage.
- CheckNetMessages: [number of messages], else one.
- GetNetOutgoingBytes: [user]. GetPeerConnectionList: list of the names of users.
- GetNetAddressCookie: [encrypt it, else TRUE], [number of the address of this computer]. "" for a wrong number.
- SetNetBufferLimits: at least 1024 (default 16384), 512 and 1.
- Property tcpNoDelay, since D8.5: can only be set. TRUE sends small messages at once.
- Error codes are -2147216223 plus the place in multiuserErrors below, 0 is no error.

Commands of the server, as recipient of a message. The answer has this name as #senderID, and the same subject.
  System.Server: GetVersion, GetTime, GetMovieCount, GetMovies
  System.Movie: GetUserCount, GetGroupCount, GetGroups, Enable, Disable, Delete
  System.Group: Join, Leave, CreateUniqueName, GetUsers, GetUserCount, Enable, Disable, Delete, SetAttribute, GetAttribute,
  GetAttributeNames, DeleteAttribute
  System.User: GetAddress, GetGroupCount, GetGroups, Delete
  System.DBAdmin: CreateUser, DeleteUser, CreateApplication, DeleteApplication, CreateApplicationData,
  DeleteApplicationData, DeclareAttribute, DeleteAttribute
  System.DBUser, System.DBPlayer, System.DBApplication: SetAttribute, GetAttribute, GetAttributeNames, DeleteAttribute,
  the last one also GetApplicationData
  Their arguments are the content, a name, a list of names or a list like [#group: "@name", #attribute: [#name: value]].

Not implemented: every connection. The handlers answer like the original without one.
 */

namespace Director {

const char *MultiuserXtra::xlibName = "Multiuser";
const XlibFileDesc MultiuserXtra::fileNames[] = {
	{ "multiuser",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",							MultiuserXtra::m_new,							0, 0,	600 },
	{ "BreakConnection",				MultiuserXtra::m_BreakConnection,				1, 1,	600 },
	{ "CheckNetMessages",				MultiuserXtra::m_CheckNetMessages,				-1, 0,	600 },
	{ "ConnectToNetServer",				MultiuserXtra::m_ConnectToNetServer,			-1, 0,	600 },
	{ "GetNetAddressCookie",			MultiuserXtra::m_GetNetAddressCookie,			-1, 0,	600 },
	{ "GetNetErrorString",				MultiuserXtra::m_GetNetErrorString,				1, 1,	600 },
	{ "GetNetMessage",					MultiuserXtra::m_GetNetMessage,					0, 0,	600 },
	{ "GetNetOutgoingBytes",			MultiuserXtra::m_GetNetOutgoingBytes,			-1, 0,	600 },
	{ "GetNumberWaitingNetMessages",	MultiuserXtra::m_GetNumberWaitingNetMessages,	0, 0,	600 },
	{ "GetPeerConnectionList",			MultiuserXtra::m_GetPeerConnectionList,			0, 0,	600 },
	{ "SendNetMessage",					MultiuserXtra::m_SendNetMessage,				-1, 0,	600 },
	{ "SetNetBufferLimits",				MultiuserXtra::m_SetNetBufferLimits,			3, 3,	600 },
	{ "SetNetMessageHandler",			MultiuserXtra::m_SetNetMessageHandler,			-1, 0,	600 },
	{ "WaitForNetConnection",			MultiuserXtra::m_WaitForNetConnection,			-1, 0,	600 },
	{ nullptr, nullptr, 0, 0, 0 }
};

MultiuserXtraObject::MultiuserXtraObject(ObjectType ObjectType) :Object<MultiuserXtraObject>("Multiuser") {
	_objType = ObjectType;
}

bool MultiuserXtraObject::hasProp(const Common::String &propName) {
	return propName == "name" || propName.equalsIgnoreCase("tcpNoDelay");
}

Datum MultiuserXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(MultiuserXtra::xlibName);

	if (propName.equalsIgnoreCase("tcpNoDelay")) {
		g_lingo->lingoError("Property not found");
		return Datum();
	}

	warning("MultiuserXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void MultiuserXtraObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("tcpNoDelay"))
		warning("STUB: MultiuserXtraObject::setProp(): there is no network, so tcpNoDelay has no effect");
}

void MultiuserXtra::open(ObjectType type, const Common::Path &path) {
	MultiuserXtraObject::initMethods(xlibMethods);
	MultiuserXtraObject *xobj = new MultiuserXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
}

void MultiuserXtra::close(ObjectType type) {
	MultiuserXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();

}

// See getErrorCode()
enum MultiuserError {
	kMultiuserUnknown = 0,
	kMultiuserMovieID = 1,
	kMultiuserUserID = 2,
	kMultiuserServerName = 5,
	kMultiuserParameter = 7,
	kMultiuserNoConnection = 9,
	kMultiuserNoMessage = 10,
	kMultiuserWrongCount = 12,
	kMultiuserInternal = 13
};

static const char *const multiuserErrors[] = {
	"Unknown Error",
	"Invalid Movie ID",
	"Invalid User ID",
	"Invalid Password",
	"Incoming data has been lost",
	"Invalid Server Name",
	"Server or movie is full, no connections available",
	"Bad Parameter",
	"No Socket Manager Present",
	"There is no current connection",
	"No waiting message",
	"Bad Connection ID",
	"Wrong Number Of Parameters",
	"Unknown internal error",
	"Connection was refused",
	"Message is too large, or message buffer is full",
	"Invalid message format",
	"Invalid message length",
	"Message is missing",
	"Server initialization failed",
	"Server send failed",
	"Server close failed",
	"Connection is a duplicate",
	"Invalid number of message recipients",
	"Invalid message recipient",
	"Invalid message",
	"Server internal error",
	"Error joining group",
	"Error leaving group",
	"Invalid group name",
	"Invalid server commmand",
	"Not permitted with this user level",
	"Error with database",
	"Invalid server initialization file",
	"Error writing database",
	"Error reading database",
	"User ID not found in database",
	"Error adding new user",
	"Database is locked",
	"Data record is not unique",
	"No current record",
	"Record does not exist",
	"Moved past beginning or end of database",
	"Data not found",
	"No current tag selected",
	"No current database",
	"Can't find configuration file",
	"Current database record is not locked",
	"Operation not allowed at current security level.",
	"The requested data or object was not found",
	"Message content contains error information",
	"Data concurrency error",
	"UDP socket error",
};

static int getErrorCode(MultiuserError error) {
	return -2147216223 + error;
}

static MultiuserXtraObject *getMe() {
	return static_cast<MultiuserXtraObject *>(g_lingo->_state->me.u.obj);
}

static Common::Array<Datum> popArgs(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	return args;
}

static Common::String getListString(const Datum &list, const char *name) {
	for (auto &it : list.u.parr->arr)
		if ((it.p.type == SYMBOL || it.p.type == STRING) && it.p.u.s->equalsIgnoreCase(name))
			return it.v.type == STRING ? *it.v.u.s : Common::String();
	return Common::String();
}

static Common::String getArgString(const Datum &d) {
	return d.type == STRING ? *d.u.s : Common::String();
}

void MultiuserXtra::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

// Either one list, or a server, a port, a list and options, or a user, a password, a server, a port, a movie and options
void MultiuserXtra::m_ConnectToNetServer(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (nargs < 1 || nargs > 7) {
		g_lingo->push(getErrorCode(kMultiuserWrongCount));
		return;
	}
	getMe()->_isUsed = true;

	Datum logonInfo;
	Common::String server, user, movie;
	if (nargs == 1) {
		if (args[0].type == PARRAY) {
			for (auto &it : args[0].u.parr->arr)
				if (it.p.type == SYMBOL && it.p.u.s->equalsIgnoreCase("logonInfo"))
					logonInfo = it.v;

			server = getListString(args[0], "remoteAddress");
		}

		if (logonInfo.type != PARRAY || server.empty()) {
			g_lingo->push(getErrorCode(kMultiuserParameter));
			return;
		}
	} else {
		for (int i = 0; i < nargs && nargs > 2 && logonInfo.type != PARRAY; i++)
			if (args[i].type == PARRAY)
				logonInfo = args[i];

		const uint serverIndex = logonInfo.type == PARRAY ? 0 : 2;
		if (serverIndex < args.size())
			server = getArgString(args[serverIndex]);
		if (server.empty()) {
			g_lingo->push(getErrorCode(kMultiuserServerName));
			return;
		}
	}

	if (logonInfo.type == PARRAY) {
		user = getListString(logonInfo, "userID");
		movie = getListString(logonInfo, "movieID");
	} else if (nargs >= 5) {
		user = getArgString(args[0]);
		movie = getArgString(args[4]);
	}

	if (user.empty()) {
		g_lingo->push(getErrorCode(kMultiuserUserID));
		return;
	}

	if (movie.empty()) {
		g_lingo->push(getErrorCode(kMultiuserMovieID));
		return;
	}

	warning("STUB: MultiuserXtra::m_ConnectToNetServer(): there is no network, '%s'", server.c_str());
	g_lingo->push(getErrorCode(kMultiuserInternal));
}

void MultiuserXtra::m_WaitForNetConnection(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (nargs < 1 || nargs > 4) {
		g_lingo->push(getErrorCode(kMultiuserWrongCount));
		return;
	}

	getMe()->_isUsed = true;
	if ((nargs == 1 && args[0].type != PARRAY) || (nargs > 1 && args[1].type == INT && args[1].asInt() < 1)) {
		g_lingo->push(getErrorCode(kMultiuserParameter));
		return;
	}

	warning("STUB: MultiuserXtra::m_WaitForNetConnection(): there is no network");
	g_lingo->push(getErrorCode(kMultiuserInternal));
}

void MultiuserXtra::m_BreakConnection(int nargs) {
	// There are no users to disconnect
	g_lingo->dropStack(nargs);
	getMe()->_isUsed = true;
	g_lingo->push(getErrorCode(kMultiuserParameter));
}

void MultiuserXtra::m_SendNetMessage(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(getErrorCode(nargs < 1 || nargs > 4 ? kMultiuserWrongCount : kMultiuserNoConnection));
}

void MultiuserXtra::m_CheckNetMessages(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(nargs > 1 ? getErrorCode(kMultiuserWrongCount) : 0);
}

void MultiuserXtra::m_GetNetMessage(int nargs) {
	if (!getMe()->_isUsed) {
		g_lingo->push(Datum());
		return;
	}

	Datum message = newPropList();
	addSymbolProp(message, "errorCode", getErrorCode(kMultiuserNoMessage));
	addSymbolProp(message, "recipients", Datum());
	addSymbolProp(message, "senderID", Common::String());
	addSymbolProp(message, "subject", Common::String());
	addSymbolProp(message, "content", Common::String());
	addSymbolProp(message, "timeStamp", 0);
	g_lingo->push(message);
}

void MultiuserXtra::m_GetNumberWaitingNetMessages(int nargs) {
	g_lingo->push(0);
}

void MultiuserXtra::m_GetNetOutgoingBytes(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(0);
}

void MultiuserXtra::m_GetPeerConnectionList(int nargs) {
	getMe()->_isUsed = true;
	g_lingo->push(newList());
}

void MultiuserXtra::m_SetNetBufferLimits(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	for (auto &it : args) {
		if (it.type != INT && it.type != FLOAT) {
			g_lingo->lingoError("Integer expected");
			return;
		}
	}

	getMe()->_isUsed = true;
	const bool isRight = args[0].asInt() >= 1024 && args[1].asInt() >= 512 && args[2].asInt() >= 1;
	g_lingo->push(isRight ? 0 : getErrorCode(kMultiuserParameter));
}

// No message arrives without a network, so the handler is only checked
void MultiuserXtra::m_SetNetMessageHandler(int nargs) {
	g_lingo->dropStack(nargs);
	if (nargs < 2 || nargs > 5) {
		g_lingo->lingoError("Wrong number of parameters");
		return;
	}
	warning("STUB: MultiuserXtra::m_SetNetMessageHandler(): there is no network, so the handler is never called");
	g_lingo->push(0);
}

void MultiuserXtra::m_GetNetErrorString(int nargs) {
	const Datum d = g_lingo->pop();
	if (d.type != INT && d.type != FLOAT) {
		g_lingo->lingoError("Integer expected");
		return;
	}

	if (d.asInt() == 0) {
		g_lingo->push(Common::String("No Error"));
		return;
	}

	const uint error = (uint)d.asInt() - (uint)getErrorCode(kMultiuserUnknown);
	g_lingo->push(Common::String(multiuserErrors[error < ARRAYSIZE(multiuserErrors) ? error : 0]));
}

XOBJSTUB(MultiuserXtra::m_GetNetAddressCookie, Common::String())

} // End of namespace Director
