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

#ifndef DIRECTOR_LINGO_XTRAS_N_NETLINGO_H
#define DIRECTOR_LINGO_XTRAS_N_NETLINGO_H

namespace Director {

enum NetLingoOperation {
	kNetText,
	kNetPreload,
	kNetDownload,
	kNetMovie
};

// Results of netError()
enum NetLingoError {
	kNetFileNotFound = 6,
	kNetCannotWrite = 7,
	kNetMovieNotFound = 20,
	kNetNotStreaming = 900,
	kNetStringExpected = 2012,
	kNetOneArgExpected = 2017,
	kNetNoConnection = 4146,
	kNetNotSupported = 4159	// FTP, and posting to a file
};

class NetLingoXtraObject : public Object<NetLingoXtraObject> {
public:
	NetLingoXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void idle() override;

	struct Operation {
		int id = 0;
		NetLingoOperation type = kNetText;
		Common::String url;
		Common::String label;
		Common::String text;
		Common::String mime;
		int bytes = 0;
		int error = 0;
		int counter = 6;	// Completed operations are forgotten after some new ones
		bool isDone = false;
		Window *window = nullptr;	// Where it was started
	};
	// A call of the handler streamStatus which is still to be made
	struct Report {
		Common::String url;
		const char *state;
		int error;
	};
	struct Proxy {
		Common::String address;
		int port = -1;
	};

	Operation *find(int id);
	int add(NetLingoOperation type, const Common::String &url, int error = 0);
	void start(int id, const Common::String &target = Common::String());
	void service();
	void report(const Common::String &url, const char *state, int error);

	Common::Array<Operation> _operations;
	Proxy _proxies[2];
	Common::String _browserName;
	int _lastID = 0;
	int _cacheSize = 2000;
	bool _verifiesAlways = false;
	bool _usesBrowser = true;
	bool _tellsStatus = false;
	Movie *_statusMovie = nullptr;	// Only to compare it, it can be closed
	Common::Array<Report> _reports;
};

namespace NetLingoXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

extern const BuiltinProto builtins[];

// A file which is given by an URL or a path
Common::SeekableReadStream *openURL(const Common::String &url);

void m_new(int nargs);
void m_netStatus(int nargs);
void m_getNetText(int nargs);
void m_gotoNetMovie(int nargs);
void m_preloadNetThing(int nargs);
void m_netAbort(int nargs);
void m_gotoNetPage(int nargs);
void m_getLatestNetID(int nargs);
void m_netError(int nargs);
void m_netDone(int nargs);
void m_netTextResult(int nargs);
void m_netMime(int nargs);
void m_netLastModDate(int nargs);
void m_externalEvent(int nargs);
void m_netPresent(int nargs);
void m_downloadNetThing(int nargs);
void m_clearCache(int nargs);
void m_cacheSize(int nargs);
void m_cacheDocVerify(int nargs);
void m_proxyServer(int nargs);
void m_browserName(int nargs);
void m_tellStreamStatus(int nargs);
void m_postNetText(int nargs);
void m_getStreamStatus(int nargs);
void m_urlEncode(int nargs);

} // End of namespace NetLingoXtra

} // End of namespace Director

#endif
