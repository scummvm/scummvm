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

#include <string>

#include "gk3/Engine/Util/Log.h"
#include "gk3/Engine/Reports/ReportStream.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class ReportManager
{
public:
    ReportManager();

    void EnableStream(const std::string& streamName);
    void DisableStream(const std::string& streamName);

    void AddStreamOutput(const std::string& streamName, ReportOutput output);
    void RemoveStreamOutput(const std::string& streamName, ReportOutput output);
    void ClearStreamOutput(const std::string& streamName);

    void AddStreamContent(const std::string& streamName, ReportContent content);
    void RemoveStreamContent(const std::string& streamName, ReportContent content);
    void ClearStreamContent(const std::string& streamName);

    void SetStreamAction(const std::string& streamName, ReportAction action);

    void SetStreamFilename(const std::string& streamName, const std::string& filename);
    void SetStreamFileTruncate(const std::string& streamName, bool truncate);

    void Log(const std::string& streamName, const std::string& content);
    void Logf(const std::string& streamName, const char* format, ...);

    ReportStream& GetReportStream(const std::string& streamName);

private:
    // All defined streams, keyed by stream name.
    std::string_map_ci<ReportStream> mStreams;
};

extern ReportManager gReportManager;

// Convenience macros for logging to common built-in log streams.
#define LOG_GENERIC(x, ...) gReportManager.Logf("Generic", x, ##__VA_ARGS__)
#define LOG_WARNING(x, ...) gReportManager.Logf("Warning", x, ##__VA_ARGS__)
#define LOG_ERROR(x, ...) gReportManager.Logf("Error", x, ##__VA_ARGS__)
#define LOG_FATAL(x, ...) gReportManager.Logf("Fatal", x, ##__VA_ARGS__)

} // namespace GK3

#endif
