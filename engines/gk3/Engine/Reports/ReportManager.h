/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// "Reports" are the engine's logging mechanism. Reports are sent to one or more "Report Streams."
//
// Each Report Stream is configurable for output location, write actions, and formatting.
//
#ifndef GK3_ENGINE_REPORTS_REPORTMANAGER_H
#define GK3_ENGINE_REPORTS_REPORTMANAGER_H

#include "common/str.h"

#include "gk3/Engine/Util/Log.h"
#include "gk3/Engine/Reports/ReportStream.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class ReportManager {
public:
	ReportManager();
	~ReportManager();

	void EnableStream(const Common::String &streamName);
	void DisableStream(const Common::String &streamName);

	void AddStreamOutput(const Common::String &streamName, ReportOutput output);
	void RemoveStreamOutput(const Common::String &streamName, ReportOutput output);
	void ClearStreamOutput(const Common::String &streamName);

	void AddStreamContent(const Common::String &streamName, ReportContent content);
	void RemoveStreamContent(const Common::String &streamName, ReportContent content);
	void ClearStreamContent(const Common::String &streamName);

	void SetStreamAction(const Common::String &streamName, ReportAction action);

	void SetStreamFilename(const Common::String &streamName, const Common::String &filename);
	void SetStreamFileTruncate(const Common::String &streamName, bool truncate);

	void Log(const Common::String &streamName, const Common::String &content);
	void Logf(const Common::String &streamName, const char *format, ...);

	ReportStream &GetReportStream(const Common::String &streamName);

private:
	// All defined streams, keyed by stream name.
	// Streams are heap allocated so references handed out by GetReportStream stay valid as the map grows.
	string_map_ci<ReportStream *> mStreams;
};

extern ReportManager *gReportManager;

// Convenience macros for logging to common built-in log streams.
#define LOG_GENERIC(...) gReportManager->Logf("Generic", __VA_ARGS__)
#define LOG_WARNING(...) gReportManager->Logf("Warning", __VA_ARGS__)
#define LOG_ERROR(...) gReportManager->Logf("Error", __VA_ARGS__)
#define LOG_FATAL(...) gReportManager->Logf("Fatal", __VA_ARGS__)

} // namespace GK3

#endif
