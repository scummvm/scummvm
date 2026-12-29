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

#include "common/system.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/n/netlingo.h"

/**************************************************
 *
 * USED IN:
 * Loewenzahn 1 / 2 / 3 / 4 / 5 / 6 / 7 / 8 / Adventskalender / Spielebox
 * TKKG 4 / 7 / 8 / 9 / 10 / 11 / 13 / 14
 * Oscar the Balloonist Discovers the Sea
 * Bioscopia / Biolab
 *
 **************************************************/

/*
-- xtra NetLingo 
* netStatus * --  
* getNetText  * -- 
* gotoNetMovie * -- 
* preloadNetThing  * -- 
* netAbort * -- 
* gotoNetPage * -- 
* getLatestNetID * -- 
* netError * -- 
* netDone * -- 
* netTextResult * -- 
* netMime * -- 
* netLastModDate * -- 
* externalEvent * -- 
* netPresent * -- 
* downloadNetThing  * -- 
* clearCache * -- 
* cacheSize * -- 
* cacheDocVerify * -- 
* proxyServer * -- 
* browserName * -- 
* tellStreamStatus * -- 
* postNetText * --
* getStreamStatus * --
* urlEncode * --

The table of the Xtra has no arguments. ID is the number of an operation, without it the last one is meant.
- getNetText(url, [list], ["Mac" "Win" "Unix"], [character set]), postNetText(url, string or list, [line ends], [character
  set]), preloadNetThing(url), downloadNetThing(url, file), gotoNetMovie("url#marker"): return the ID. The list is
  [#name: value], character set is "ASCII", "AUTO", "EUC" or "JIS".
- gotoNetPage(url, [target]): 1 or 0. Outside of a browser only the target "_new" counts, since D10.
- netAbort(url or ID), getLatestNetID().
- netDone([ID]): TRUE at the end, after an error and if there is no such operation.
- netError([ID]): "" until the end, then "OK" or a number:
  4, 5 and 6 network Xtras are missing, 6 also a bad URL or a missing file, 20 internal error, 900 not a stream,
  905 bad URL, 2012 string expected, 2017 one argument expected,
  4144 failed, 4146 no connection, 4149 data in a wrong format, 4150 connection closed, 4154 timeout, 4155 no memory,
  4156 the server reports an error, 4157 not authenticated, 4159 bad URL, 4164 no socket, 4165 not found, 4166 proxy failed,
  4167 interrupted, 4242 stopped by netAbort, 4836 stopped for other reasons.
- netTextResult([ID]), netMime([ID]) and netLastModDate([ID]): strings, "" until the end.
- getStreamStatus([ID or url]), since D7: [#URL, #state, #bytesSoFar, #bytesTotal, #error]. #state is "NoInformation",
  "Connecting", "Started", "InProgress", "Complete", "PreFetched" or "Error". #bytesTotal is 0 if it is unknown.
- tellStreamStatus([boolean]), since D6: with TRUE this handler of a movie script is called while something loads, also
  for linked members and cast libraries: on streamStatus url, state, bytesSoFar, bytesTotal, error
- urlEncode(string or list, [line ends], [character set]), since D8.
- netStatus(string), externalEvent(string): only for browsers. netPresent(): TRUE if there are network Xtras.
- clearCache(), cacheSize([KB]), cacheDocVerify([#once or #always]).
- proxyServer(#http or #ftp, address, port), proxyServer(#http or #ftp, #port): the port, proxyServer(#http or #ftp): the
  address, proxyServer(#http or #ftp, #stop), proxyServer(#stop).
- browserName([path]), browserName(#enabled, [boolean]).
- setStreamStatusHandler is in no version, only its name exists.
downloadNetThing, clearCache, cacheSize, cacheDocVerify, proxyServer and browserName are errors while the safePlayer is TRUE.
Not implemented: servers, the browser, netLastModDate, character sets. The settings of the cache,
the proxy and the browser are only remembered. netPresent() is FALSE, so that movies leave the network alone.
 */

namespace Director {

const char *NetLingoXtra::xlibName = "NetLingo";
const XlibFileDesc NetLingoXtra::fileNames[] = {
	{ "netlingo",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ nullptr, nullptr, 0, 0, 0 }
};

const BuiltinProto NetLingoXtra::builtins[] = {
	{ "netStatus",			NetLingoXtra::m_netStatus,			-1, 0,	500, HBLTIN },
	{ "getNetText",			NetLingoXtra::m_getNetText,			-1, 0,	500, HBLTIN },
	{ "gotoNetMovie",		NetLingoXtra::m_gotoNetMovie,		-1, 0,	500, HBLTIN },
	{ "preloadNetThing",	NetLingoXtra::m_preloadNetThing,	-1, 0,	500, HBLTIN },
	{ "netAbort",			NetLingoXtra::m_netAbort,			-1, 0,	500, HBLTIN },
	{ "gotoNetPage",		NetLingoXtra::m_gotoNetPage,		-1, 0,	500, HBLTIN },
	{ "getLatestNetID",		NetLingoXtra::m_getLatestNetID,		-1, 0,	500, HBLTIN },
	{ "netError",			NetLingoXtra::m_netError,			-1, 0,	500, HBLTIN },
	{ "netDone",			NetLingoXtra::m_netDone,			-1, 0,	500, HBLTIN },
	{ "netTextResult",		NetLingoXtra::m_netTextResult,		-1, 0,	500, HBLTIN },
	{ "netMime",			NetLingoXtra::m_netMime,			-1, 0,	500, HBLTIN },
	{ "netLastModDate",		NetLingoXtra::m_netLastModDate,		-1, 0,	500, HBLTIN },
	{ "externalEvent",		NetLingoXtra::m_externalEvent,		-1, 0,	500, HBLTIN },
	{ "netPresent",			NetLingoXtra::m_netPresent,			-1, 0,	500, HBLTIN },
	{ "downloadNetThing",	NetLingoXtra::m_downloadNetThing,	-1, 0,	500, HBLTIN },
	{ "clearCache",			NetLingoXtra::m_clearCache,			-1, 0,	500, HBLTIN },
	{ "cacheSize",			NetLingoXtra::m_cacheSize,			-1, 0,	500, HBLTIN },
	{ "cacheDocVerify",		NetLingoXtra::m_cacheDocVerify,		-1, 0,	500, HBLTIN },
	{ "proxyServer",		NetLingoXtra::m_proxyServer,		-1, 0,	500, HBLTIN },
	{ "browserName",		NetLingoXtra::m_browserName,		-1, 0,	500, HBLTIN },
	{ "tellStreamStatus",	NetLingoXtra::m_tellStreamStatus,	-1, 0,	600, HBLTIN },
	{ "postNetText",		NetLingoXtra::m_postNetText,		-1, 0,	700, HBLTIN },
	{ "getStreamStatus",	NetLingoXtra::m_getStreamStatus,	-1, 0,	700, HBLTIN },
	{ "urlEncode",			NetLingoXtra::m_urlEncode,			-1, 0,	800, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

// All operations belong to the Xtra, its handlers are global
static NetLingoXtraObject *net = nullptr;

NetLingoXtraObject::NetLingoXtraObject(ObjectType ObjectType) :Object<NetLingoXtraObject>("NetLingo") {
	_objType = ObjectType;
}

bool NetLingoXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum NetLingoXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(NetLingoXtra::xlibName);
	warning("NetLingoXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void NetLingoXtra::open(ObjectType type, const Common::Path &path) {
    NetLingoXtraObject::initMethods(xlibMethods);
    NetLingoXtraObject *xobj = new NetLingoXtraObject(type);
	net = xobj;
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(builtins);
}

void NetLingoXtra::close(ObjectType type) {
	net = nullptr;
	g_lingo->cleanupBuiltIns(builtins);
    NetLingoXtraObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

void NetLingoXtra::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

static bool isRemote(const Common::String &url) {
	return url.hasPrefixIgnoreCase("http:") || url.hasPrefixIgnoreCase("https:") || url.hasPrefixIgnoreCase("ftp:");
}

// file:///C|/folder/my%20file.txt, or a path like everywhere else
static Common::String getLocalPath(const Common::String &url) {
	if (!url.hasPrefixIgnoreCase("file:"))
		return url;

	uint start = 5;
	while (start < url.size() && url[start] == '/')
		start++;
	if (url.substr(start).hasPrefixIgnoreCase("localhost/"))
		start += 10;

	Common::String path;
	for (uint i = start; i < url.size(); i++) {
		char c = url[i];
		if (c == '%' && i + 2 < url.size() && Common::isXDigit(url[i + 1]) && Common::isXDigit(url[i + 2])) {
			c = (char)strtol(url.substr(i + 1, 2).c_str(), nullptr, 16);
			i += 2;
		} else if (c == '/') {
			c = g_director->_dirSeparator;
		} else if (c == '|') {
			c = ':';
		}

		path += c;
	}

	return path;
}

Common::SeekableReadStream *NetLingoXtra::openURL(const Common::String &url) {
	if (isRemote(url)) {
		warning("STUB: NetLingoXtra::openURL(): there is no network, '%s'", url.c_str());
		return nullptr;
	}
	const Common::String path = getLocalPath(url);
	return path.empty() ? nullptr : FileIOXtra::openFile(path);
}

NetLingoXtraObject::Operation *NetLingoXtraObject::find(int id) {
	for (auto &it : _operations)
		if (it.id == id)
			return &it;
	return nullptr;
}

int NetLingoXtraObject::add(NetLingoOperation type, const Common::String &url, int error) {
	// Some completed ones are remembered
	for (int i = (int)_operations.size() - 1; i >= 0; i--) {
		if (_operations[i].isDone && _operations[i].counter-- <= 0)
			_operations.remove_at(i);
	}

	Operation op;
	op.id = ++_lastID;
	op.type = type;
	op.url = url;
	op.error = error;
	op.isDone = error != 0;
	op.window = g_director->getCurrentWindow();
	_operations.push_back(op);

	return op.id;
}

// Local files are there at once
void NetLingoXtraObject::start(int id, const Common::String &target) {
	Operation &op = *find(id);
	if (op.url.hasPrefixIgnoreCase("ftp:")) {
		op.isDone = true;
		op.error = kNetNotSupported;
		return;
	}

	if (isRemote(op.url)) {
		report(op.url, "Connecting", 0);
		g_lingo->callIdle(this);
		return;
	}

	op.isDone = true;
	Common::SeekableReadStream *stream = NetLingoXtra::openURL(op.url);
	if (!stream) {
		op.error = kNetFileNotFound;
		op.url.clear();
		return;
	}

	op.url = getLocalPath(op.url);
	if (!op.url.contains(g_director->_dirSeparator))
		op.url = g_director->getCurrentAbsolutePath() + op.url;
	const size_t dot = op.url.findLastOf('.');
	if (dot != Common::String::npos && op.url.find(g_director->_dirSeparator, dot) == Common::String::npos)
		op.mime = op.url.substr(dot);
	op.bytes = stream->size();

	if (op.type == kNetText) {
		op.text = stream->readString(0, stream->size());

		// Lines end with RETURN
		Common::String text;
		for (uint i = 0; i < op.text.size(); i++) {
			if (op.text[i] == '\n' && i && op.text[i - 1] == '\r')
				continue;

			text += op.text[i] == '\n' ? '\r' : op.text[i];
		}

		op.bytes = text.size();
		op.text = g_director->getVersion() >= 1100 ? text : text.decode(g_director->getPlatformEncoding()).encode(Common::kUtf8);
	} else if (op.type == kNetDownload) {
		Common::Array<byte> data(stream->size());
		if (!data.empty())
			stream->read(data.data(), data.size());
		if (!FileIOXtra::writeFile(target, data))
			op.error = kNetCannotWrite;
	}

	delete stream;
}

// Without a network every request to a server fails, later than the call as it takes some time
void NetLingoXtraObject::service() {
	for (auto &it : _operations) {
		if (it.isDone || !isRemote(it.url))
			continue;

		warning("STUB: NetLingoXtraObject::service(): there is no network, '%s'", it.url.c_str());
		it.isDone = true;
		it.error = kNetNoConnection;
		report(it.url, "Error", it.error);
	}
}

// Local files are not reported
void NetLingoXtraObject::report(const Common::String &url, const char *state, int error) {
	if (_tellsStatus) {
		const Report entry = { url, state, error };
		_reports.push_back(entry);
	}
}

void NetLingoXtraObject::idle() {
	service();

	// The handler can stop them, or start others
	while (!_reports.empty()) {
		const Report entry = _reports.remove_at(0);
		if (_statusMovie != g_director->getCurrentMovie() || g_lingo->getHandler("streamStatus").type == VOIDSYM)
			continue;

		g_lingo->push(entry.url);
		g_lingo->push(Common::String(entry.state));
		g_lingo->push(0);	// Bytes so far and in all
		g_lingo->push(0);
		g_lingo->push(entry.error);
		g_lingo->executeHandler("streamStatus", 5);
	}

	for (uint i = 0; i < _operations.size(); i++) {
		Operation &op = _operations[i];
		if (op.isDone || op.type != kNetMovie || op.window != g_director->getCurrentWindow())
			continue;

		op.isDone = true;
		Datum frame = op.label.empty() ? Datum() : Datum(op.label);
		Datum movie = getLocalPath(op.url);
		g_lingo->func_goto(frame, movie, true);
		return;
	}
}

// Before D11 a wrong call was no error of the script, but had this result
static void failCall(int result, const char *message) {
	if (g_director->getVersion() >= 1100)
		g_lingo->lingoError("%s", message);
	else
		g_lingo->push(result);
}

static const int kWrongCount = -2147483647 - 1;
static const int kWrongType = -2147483647;

static Common::Array<Datum> popArgs(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	return args;
}

// The id is the last one without an argument
static NetLingoXtraObject::Operation *popOperation(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	return net->find(!args.empty() && (args[0].type == INT || args[0].type == FLOAT) ? args[0].asInt() : net->_lastID);
}

static Datum getErrorValue(const NetLingoXtraObject::Operation *op) {
	if (!op || !op->isDone)
		return Common::String();
	return op->error ? Datum(op->error) : Datum(Common::String("OK"));
}

// Movies from the network get at no files and settings
static bool isForbidden() {
	if (!g_lingo->_safePlayer)
		return false;
	g_lingo->lingoError("Not allowed while the safePlayer is TRUE");
	return true;
}

static bool isStringArg(NetLingoOperation type, const Common::Array<Datum> &args) {
	if (args.empty()) {
		net->add(type, Common::String(), kNetOneArgExpected);
		failCall(kWrongCount, "One parameter expected");
		return false;
	}

	if (args[0].type != STRING) {
		net->add(type, Common::String(), kNetStringExpected);
		failCall(kWrongType, "String expected");
		return false;
	}

	return true;
}

static Common::String encodeURL(const Common::String &text, const Common::String &newline) {
	const Common::String bytes = g_director->getVersion() >= 1100 ? text : text.decode(Common::kUtf8).encode(g_director->getPlatformEncoding());
	Common::String result;
	for (uint i = 0; i < bytes.size(); i++) {
		const byte c = bytes[i];
		if (c == '\r' || c == '\n') {
			if (c == '\r' && i + 1 < bytes.size() && bytes[i + 1] == '\n')
				i++;
			result += newline;
		} else if (c == ' ') {
			result += '+';
		} else if ((c < 0x80 && Common::isAlnum(c)) || (c && strchr("$-_.!*'(),", c))) {
			result += (char)c;
		} else {
			result += Common::String::format("%%%02x", c);
		}
	}

	return result;
}

// A string, or a property list which becomes "name=value&name=value"
static bool encodeData(const Common::Array<Datum> &args, uint index, Common::String &result) {
	Common::String newline = "%0a";
	if (index + 1 < args.size() && args[index + 1].type == STRING) {
		if (args[index + 1].u.s->equalsIgnoreCase("Mac"))
			newline = "%0d";
		else if (args[index + 1].u.s->equalsIgnoreCase("Win"))
			newline = "%0d%0a";
	}

	if (index + 2 < args.size() && args[index + 2].type == STRING && !args[index + 2].u.s->equalsIgnoreCase("ASCII") && !args[index + 2].u.s->equalsIgnoreCase("AUTO"))
		warning("STUB: NetLingoXtra::encodeData(): character set '%s'", args[index + 2].u.s->c_str());

	if (args[index].type == STRING) {
		result = encodeURL(*args[index].u.s, newline);
		return true;
	}

	if (args[index].type != PARRAY)
		return false;

	for (auto &it : args[index].u.parr->arr) {
		if (!result.empty())
			result += '&';
		result += encodeURL(it.p.asString(), newline) + '=' + (it.v.type == VOID ? Common::String() : encodeURL(it.v.asString(), newline));
	}

	return true;
}

void NetLingoXtra::m_getNetText(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (!isStringArg(kNetText, args))
		return;

	Common::String url = *args[0].u.s;

	// Another argument may be a list of values, or already the kind of the line ends
	if (args.size() >= 2 && args[1].type == PARRAY) {
		Common::String query;
		encodeData(args, 1, query);
		url += "?" + query;
	}

	const int id = net->add(kNetText, url);
	net->start(id);
	g_lingo->push(id);
}

void NetLingoXtra::m_postNetText(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (!isStringArg(kNetText, args))
		return;

	const Common::String url = *args[0].u.s;

	// Only servers take data
	const int id = net->add(kNetText, url, isRemote(url) ? 0 : kNetNotSupported);
	if (isRemote(url))
		net->start(id);
	g_lingo->push(id);
}

void NetLingoXtra::m_preloadNetThing(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (!isStringArg(kNetPreload, args))
		return;
	const int id = net->add(kNetPreload, *args[0].u.s);
	net->start(id);
	g_lingo->push(id);
}

void NetLingoXtra::m_downloadNetThing(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (isForbidden())
		return;

	if (args.size() < 2) {
		failCall(kWrongType, "Two parameters expected");
		return;
	}

	if (!isStringArg(kNetDownload, args))
		return;

	if (args[1].type != STRING) {
		net->add(kNetDownload, Common::String(), kNetStringExpected);
		failCall(kWrongType, "String expected");
		return;
	}

	const int id = net->add(kNetDownload, *args[0].u.s);
	net->start(id, *args[1].u.s);
	g_lingo->push(id);
}

void NetLingoXtra::m_gotoNetMovie(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (!isStringArg(kNetMovie, args))
		return;

	// Only the last movie of a window counts
	for (int i = (int)net->_operations.size() - 1; i >= 0; i--)
		if (net->_operations[i].type == kNetMovie && !net->_operations[i].isDone && net->_operations[i].window == g_director->getCurrentWindow())
			net->_operations.remove_at(i);

	const Common::String url = *args[0].u.s;
	const size_t hash = url.find('#');
	const int id = net->add(kNetMovie, url.substr(0, hash));
	NetLingoXtraObject::Operation &op = *net->find(id);
	if (hash != Common::String::npos)
		op.label = url.substr(hash + 1);
	if (!isRemote(op.url) && (op.url.empty() || findMoviePath(getLocalPath(op.url)).empty())) {
		op.isDone = true;
		op.error = kNetMovieNotFound;
	}

	if (isRemote(op.url))
		net->report(op.url, "Connecting", 0);
	g_lingo->callIdle(net);
	g_lingo->push(id);
}

void NetLingoXtra::m_gotoNetPage(int nargs) {
	g_lingo->printSTUBWithArglist("NetLingoXtra::m_gotoNetPage", nargs);
	g_lingo->dropStack(nargs);
	// No browser was started
	g_lingo->push(0);
}

void NetLingoXtra::m_netAbort(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	const bool isURL = !args.empty() && args[0].type == STRING;
	const int id = args.empty() || isURL ? net->_lastID : args[0].asInt();
	for (int i = (int)net->_operations.size() - 1; i >= 0; i--) {
		const NetLingoXtraObject::Operation &op = net->_operations[i];
		if (!op.isDone && (isURL ? op.url.equalsIgnoreCase(*args[0].u.s) : op.id == id))
			net->_operations.remove_at(i);
	}

	g_lingo->_theResult = Datum();
	g_lingo->push(Datum());
}

void NetLingoXtra::m_getLatestNetID(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(net->_lastID);
}

void NetLingoXtra::m_netDone(int nargs) {
	const NetLingoXtraObject::Operation *op = popOperation(nargs);
	g_lingo->push(!op || op->isDone ? 1 : 0);
	// Movies can wait for the end in a loop
	net->service();
}

void NetLingoXtra::m_netError(int nargs) {
	g_lingo->push(getErrorValue(popOperation(nargs)));
}

void NetLingoXtra::m_netTextResult(int nargs) {
	const NetLingoXtraObject::Operation *op = popOperation(nargs);
	g_lingo->push(op && op->isDone ? op->text : Common::String());
}

void NetLingoXtra::m_netMime(int nargs) {
	const NetLingoXtraObject::Operation *op = popOperation(nargs);
	g_lingo->push(op ? op->mime : Common::String());
}

XOBJSTUB(NetLingoXtra::m_netLastModDate, Common::String())

void NetLingoXtra::m_getStreamStatus(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (args.size() > 1) {
		failCall(kWrongCount, "Wrong number of parameters");
		return;
	}

	Common::String url;
	const char *state = "NoInformation";
	int bytesSoFar = 0, bytesTotal = 0;
	Datum error = Common::String();
	if (!args.empty() && args[0].type == STRING) {
		url = *args[0].u.s;
		state = "Error";
		error = kNetNotStreaming;
	} else if (const NetLingoXtraObject::Operation *op = net->find(args.empty() ? net->_lastID : args[0].asInt())) {
		url = op->url;
		state = !op->isDone ? "Connecting" : op->error ? "Error" : "Complete";
		bytesSoFar = bytesTotal = op->bytes;
		error = getErrorValue(op);
	}

	Datum result = newPropList();
	addSymbolProp(result, "url", url);
	addSymbolProp(result, "state", Common::String(state));
	addSymbolProp(result, "bytesSoFar", bytesSoFar);
	addSymbolProp(result, "bytesTotal", bytesTotal);
	addSymbolProp(result, "error", error);
	g_lingo->push(result);
	net->service();
}

void NetLingoXtra::m_tellStreamStatus(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (args.size() > 1) {
		failCall(kWrongCount, "One parameter expected");
		return;
	}

	if (!args.empty()) {
		if (args[0].type != INT && args[0].type != FLOAT) {
			failCall(kWrongType, "Integer expected");
			return;
		}

		const bool tells = args[0].asInt() == 1;
		if (tells != net->_tellsStatus) {
			net->_tellsStatus = tells;
			net->_statusMovie = g_director->getCurrentMovie();
			net->_reports.clear();
		}
	}

	g_lingo->push(net->_tellsStatus ? 1 : 0);
}

void NetLingoXtra::m_urlEncode(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Common::String result;
	if (!args.empty() && !encodeData(args, 0, result)) {
		failCall(kWrongType, "Invalid parameter");
		return;
	}
	g_lingo->push(result);
}

// The status line and the scripts of a browser. Nothing happens outside of one.
static void sendToBrowser(int nargs, bool isStatus) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (args.empty())
		failCall(kWrongCount, "One parameter expected");
	else if (args[0].type != STRING)
		failCall(kWrongType, "String expected");
	else if (isStatus && g_director->getVersion() < 1100)
		g_lingo->push(kWrongType);
	else
		g_lingo->push(Datum());
}

void NetLingoXtra::m_netStatus(int nargs) {
	sendToBrowser(nargs, true);
}

void NetLingoXtra::m_externalEvent(int nargs) {
	sendToBrowser(nargs, false);
}

XOBJSTUB(NetLingoXtra::m_netPresent, 0)

// Settings which movies can only read back, as nothing comes from a network
void NetLingoXtra::m_clearCache(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->_theResult = Datum();
	g_lingo->push(Datum());
}

void NetLingoXtra::m_cacheSize(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (!args.empty()) {
		if (args[0].type != INT && args[0].type != FLOAT) {
			failCall(kWrongType, "Integer expected");
			return;
		}

		net->_cacheSize = args[0].asInt();
	}

	g_lingo->push(net->_cacheSize);
}

void NetLingoXtra::m_cacheDocVerify(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (args.empty()) {
		g_lingo->push(newSymbol(net->_verifiesAlways ? "always" : "once"));
		return;
	}

	if (args[0].type != SYMBOL) {
		g_lingo->push(Datum());
		return;
	}

	if (args[0].u.s->equalsIgnoreCase("always"))
		net->_verifiesAlways = true;
	else if (args[0].u.s->equalsIgnoreCase("once"))
		net->_verifiesAlways = false;

	g_lingo->push(args[0]);
}

void NetLingoXtra::m_proxyServer(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (isForbidden())
		return;

	if (args.empty()) {
		failCall(kWrongCount, "Wrong number of parameters");
		return;
	}

	const Common::String protocol = args[0].type == SYMBOL ? *args[0].u.s : Common::String();
	const bool isStop = protocol.equalsIgnoreCase("stop");
	const bool isFtp = protocol.equalsIgnoreCase("ftp");
	if (!isStop && !isFtp && !protocol.equalsIgnoreCase("http")) {
		failCall(kWrongType, "Symbol expected");
		return;
	}

	NetLingoXtraObject::Proxy &proxy = net->_proxies[isFtp];
	const Common::String second = args.size() == 2 && args[1].type == SYMBOL ? *args[1].u.s : Common::String();
	if ((args.size() == 1 && isStop) || second.equalsIgnoreCase("stop")) {
		net->_proxies[0] = net->_proxies[1] = NetLingoXtraObject::Proxy();
		g_lingo->push(Datum());
	} else if (args.size() == 1) {
		g_lingo->push(proxy.address);
	} else if (args.size() == 2) {
		if (second.equalsIgnoreCase("port"))
			g_lingo->push(proxy.port);
		else
			failCall(-2147483646, "Symbol expected");
	} else if (args[1].type != STRING) {
		failCall(kWrongType, "String expected");
	} else if (args[2].type != INT && args[2].type != FLOAT) {
		failCall(kWrongType, "Integer expected");
	} else {
		proxy.address = *args[1].u.s;
		proxy.port = args[2].asInt();
		g_lingo->push(Datum());
	}
}

void NetLingoXtra::m_browserName(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (isForbidden())
		return;

	if (args.empty()) {
		g_lingo->push(net->_browserName);
	} else if (args[0].type == SYMBOL && (args[0].u.s->equalsIgnoreCase("enabled") || args[0].u.s->equalsIgnoreCase("enable"))) {
		if (args.size() >= 2)
			net->_usesBrowser = args[1].asInt() != 0;
		g_lingo->push(net->_usesBrowser ? 1 : 0);
	} else if (args[0].type == STRING || args[0].type == SYMBOL) {
		net->_browserName = *args[0].u.s;
		g_lingo->push(Datum());
	} else {
		failCall(kWrongType, "String expected");
	}
}

} // End of namespace Director
