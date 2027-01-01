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
#include "director/lingo/xlibs/c/commport.h"

/**************************************************
 *
 * USED IN:
 *
 **************************************************/

/*
-- CommPort External Factory. 01-Feb-93 PTM
ISII   mNew, PortName, IRecvBufSize, IXmitBufSize --Creates a new instance
X      mDispose                --Disposes of XObject instance
S      mName                   --Returns name of XObject (CommPort)
S      mPortName               --Returns name of port (e.g., COM1)
I      mStatus                 --Returns numeric status of last method call
SI     mError, IErrorCode      --Returns error string from error code
IIII   mSetup, IBaudRate, lStopBits, lParity --Sets up the COM port
II     mSetBaudRate, IBaudRate --Sets the baud rate
I      mBaudRate               --Returns the baud rate
II     mSetDataBits, IDataBits --Sets the number of data bits
I      mDataBits               --Returns the number of data bits
II     mSetStopBits, IStopBits --Sets the number of stop bits (10,15,20)
I      mStopBits               --Returns the number of stop bits
IS     mSetParity              --Sets parity (Odd,Even,Mark,Space,None)
S      mParity                 --Returns parity (as string)
IS     mSetFlowCtl             --Sets flow control (XonXoff,Hardware,None)
S      mFlowCtl                --Returns flow control (as string)
II     mWriteChar, ICharNum    --Writes a single character
IS     mWriteString, String    --Writes a null-terminated string
I      mWriteCount             --Returns write count of last transmission
I      mWriteFlush             --Flushes transmit buffer
I      mReadChar               --Reads a single character (returns ASCII)
S      mReadString             --Reads a null-terminated string
I      mReadCount              --Returns a read count of pending receive
I      mReadFlush              --Flushes the receive buffer

- mNew returns a negative error code instead of an object if the port cannot be opened. The port is opened by it and
  closed by mDispose. PortName is "COM1" to "COM4", the sizes are in bytes. At the start there is no flow control.
- mSetup: 8 data bits. Stop bits 10, 15 or 20 for 1, 1.5 or 2, parity 0 none, 1 odd, 2 even.
- mSetBaudRate and mSetDataBits take what the driver of the port takes.
- mSetParity: "Odd", "Even", "Mark", "Space", "None". mSetFlowCtl: "XonXoff", "Hardware", "None".
- mSetup and the methods which set, write or flush return 0 or an error code, like mStatus.
- mStatus, mError: 0 no error, else the sum of flags: 1 receive queue full, 2 overrun, 4 parity, 8 framing, 16 break,
  32 CTS timeout, 64 DSR timeout, 128 RLSD timeout, 256 send queue full, 512 to 4096 errors of printers. Or a negative
  number: -1 bad port, -2 already open, -3 not open, -4 no memory, -5 bad defaults, -10 no hardware, -11 byte size,
  -12 baud rate, -32768 mode. mError knows only single flags.
- mReadChar, mReadCount and mReadString do not wait. mReadChar is -1 after an error, mReadString everything which arrived.
- mWriteCount is the number of characters which are still to be sent.
Not implemented: there are no serial ports, mNew always returns -10.
 */

namespace Director {

const char *CommPortXObj::xlibName = "CommPort";
const XlibFileDesc CommPortXObj::fileNames[] = {
	{ "CommPort",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",			CommPortXObj::m_new,			3, 3,	300 },
	{ "dispose",		CommPortXObj::m_dispose,		0, 0,	300 },
	{ "name",			CommPortXObj::m_name,			0, 0,	300 },
	{ "portName",		CommPortXObj::m_portName,		0, 0,	300 },
	{ "status",			CommPortXObj::m_status,			0, 0,	300 },
	{ "error",			CommPortXObj::m_error,			1, 1,	300 },
	{ "setup",			CommPortXObj::m_setup,			3, 3,	300 },
	{ "setBaudRate",	CommPortXObj::m_setBaudRate,	1, 1,	300 },
	{ "baudRate",		CommPortXObj::m_baudRate,		0, 0,	300 },
	{ "setDataBits",	CommPortXObj::m_setDataBits,	1, 1,	300 },
	{ "dataBits",		CommPortXObj::m_dataBits,		0, 0,	300 },
	{ "setStopBits",	CommPortXObj::m_setStopBits,	1, 1,	300 },
	{ "stopBits",		CommPortXObj::m_stopBits,		0, 0,	300 },
	{ "setParity",		CommPortXObj::m_setParity,		1, 1,	300 },
	{ "parity",			CommPortXObj::m_parity,			0, 0,	300 },
	{ "setFlowCtl",		CommPortXObj::m_setFlowCtl,		1, 1,	300 },
	{ "flowCtl",		CommPortXObj::m_flowCtl,		0, 0,	300 },
	{ "writeChar",		CommPortXObj::m_writeChar,		1, 1,	300 },
	{ "writeString",	CommPortXObj::m_writeString,	1, 1,	300 },
	{ "writeCount",		CommPortXObj::m_writeCount,		0, 0,	300 },
	{ "writeFlush",		CommPortXObj::m_writeFlush,		0, 0,	300 },
	{ "readChar",		CommPortXObj::m_readChar,		0, 0,	300 },
	{ "readString",		CommPortXObj::m_readString,		0, 0,	300 },
	{ "readCount",		CommPortXObj::m_readCount,		0, 0,	300 },
	{ "readFlush",		CommPortXObj::m_readFlush,		0, 0,	300 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

CommPortXObject::CommPortXObject(ObjectType ObjectType) :Object<CommPortXObject>("CommPort") {
	_objType = ObjectType;
}

void CommPortXObj::open(ObjectType type, const Common::Path &path) {
    CommPortXObject::initMethods(xlibMethods);
    CommPortXObject *xobj = new CommPortXObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
        g_lingo->_openXtraObjects.push_back(xobj);
    }
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(xlibBuiltins);
}

void CommPortXObj::close(ObjectType type) {
    CommPortXObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

// Error codes of the serial ports of Windows
enum {
	kCommPortNoHardware = -10
};

static int lastError = 0;

// There is never a port, so that the factory is the only object
void CommPortXObj::m_new(int nargs) {
	g_lingo->printSTUBWithArglist("CommPortXObj::m_new", nargs);
	g_lingo->dropStack(nargs);
	lastError = kCommPortNoHardware;
	g_lingo->push(lastError);
}

XOBJSTUBNR(CommPortXObj::m_dispose)

void CommPortXObj::m_name(int nargs) {
	lastError = 0;
	g_lingo->push(Common::String(xlibName));
}

XOBJSTUB(CommPortXObj::m_portName, "")

void CommPortXObj::m_status(int nargs) {
	g_lingo->push(lastError);
}

void CommPortXObj::m_error(int nargs) {
	static const struct {
		int code;
		const char *text;
	} messages[] = {
		{ 0,		"" },
		{ 0x0001,	"Receive Queue overflow" },
		{ 0x0002,	"Receive Overrun Error" },
		{ 0x0004,	"Receive Parity Error" },
		{ 0x0008,	"Receive Framing error" },
		{ 0x0010,	"Break Detected" },
		{ 0x0020,	"CTS Timeout" },
		{ 0x0040,	"DSR Timeout" },
		{ 0x0080,	"RLSD Timeout" },
		{ 0x0100,	"TX Queue is full" },
		{ 0x0200,	"LPTx Timeout" },
		{ 0x0400,	"LPTx I/O Error" },
		{ 0x0800,	"LPTx Device not selected" },
		{ 0x1000,	"LPTx Out-Of-Paper" },
		{ -0x8000,	"Requested mode unsupported" },
		{ -1,		"Invalid or unsupported id" },
		{ -2,		"Device Already Open" },
		{ -3,		"Device Not Open" },
		{ -4,		"Unable to allocate memory" },
		{ -5,		"Error in default parameters" },
		{ -10,		"Hardware Not Present" },
		{ -11,		"Illegal Byte Size" },
		{ -12,		"Unsupported BaudRate" }
	};

	const int16 code = (int16)g_lingo->pop().asInt();
	for (uint i = 0; i < ARRAYSIZE(messages); i++) {
		if (messages[i].code == code) {
			g_lingo->push(Common::String(messages[i].text));
			return;
		}
	}

	g_lingo->push(Common::String("Unknown error"));
}

XOBJSTUB(CommPortXObj::m_setup, 0)
XOBJSTUB(CommPortXObj::m_setBaudRate, 0)
XOBJSTUB(CommPortXObj::m_baudRate, 0)
XOBJSTUB(CommPortXObj::m_setDataBits, 0)
XOBJSTUB(CommPortXObj::m_dataBits, 0)
XOBJSTUB(CommPortXObj::m_setStopBits, 0)
XOBJSTUB(CommPortXObj::m_stopBits, 0)
XOBJSTUB(CommPortXObj::m_setParity, 0)
XOBJSTUB(CommPortXObj::m_parity, "")
XOBJSTUB(CommPortXObj::m_setFlowCtl, 0)
XOBJSTUB(CommPortXObj::m_flowCtl, "")
XOBJSTUB(CommPortXObj::m_writeChar, 0)
XOBJSTUB(CommPortXObj::m_writeString, 0)
XOBJSTUB(CommPortXObj::m_writeCount, 0)
XOBJSTUB(CommPortXObj::m_writeFlush, 0)

// Movies ask for these all the time
static void readNothing(const char *handler, bool &isReported, const Datum &result) {
	if (!isReported)
		warning("STUB: CommPortXObj::%s(): there are no serial ports", handler);
	isReported = true;
	g_lingo->push(result);
}

void CommPortXObj::m_readChar(int nargs) {
	static bool isReported = false;
	readNothing("m_readChar", isReported, 0);
}

void CommPortXObj::m_readString(int nargs) {
	static bool isReported = false;
	readNothing("m_readString", isReported, Common::String());
}

void CommPortXObj::m_readCount(int nargs) {
	static bool isReported = false;
	readNothing("m_readCount", isReported, 0);
}

XOBJSTUB(CommPortXObj::m_readFlush, 0)

} // End of namespace Director
