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

// Sheep SysFuncs related to the reports system and logging.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_REPORTS_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_REPORTS_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

namespace GK3 {

// TRACING
shpvoid PrintFloat(float value);
shpvoid PrintFloatX(const std::string& category, float value);

shpvoid PrintInt(int value);
shpvoid PrintIntX(const std::string& category, int value);

shpvoid PrintIntHex(int value);
shpvoid PrintIntHexX(const std::string& category, int value);

shpvoid PrintString(const std::string& message);
shpvoid PrintStringX(const std::string& category, const std::string& message);

// REPORTS/STREAMS
shpvoid AddStreamContent(const std::string& streamName, const std::string& content);
shpvoid ClearStreamContent(const std::string& streamName);
shpvoid RemoveStreamContent(const std::string& streamName, const std::string& content);

shpvoid AddStreamOutput(const std::string& streamName, const std::string& output);
shpvoid ClearStreamOutput(const std::string& streamName);
shpvoid RemoveStreamOutput(const std::string& streamName, const std::string& output);

shpvoid DisableStream(const std::string& stream);
shpvoid EnableStream(const std::string& stream);

shpvoid HideReportGraph(const std::string& graphType);
shpvoid ShowReportGraph(const std::string& graphType);

shpvoid SetStreamAction(const std::string& streamName, const std::string& action);
shpvoid SetStreamFilename(const std::string& streamName, const std::string& filename);
shpvoid SetStreamFileTruncate(const std::string& streamName, int truncate);

} // namespace GK3

#endif
