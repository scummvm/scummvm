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

// TRACING
namespace GK3 {

shpvoid PrintFloat(float value);
shpvoid PrintFloatX(const Common::String &category, float value);

shpvoid PrintInt(int value);
shpvoid PrintIntX(const Common::String &category, int value);

shpvoid PrintIntHex(int value);
shpvoid PrintIntHexX(const Common::String &category, int value);

shpvoid PrintString(const Common::String &message);
shpvoid PrintStringX(const Common::String &category, const Common::String &message);

// REPORTS/STREAMS
shpvoid AddStreamContent(const Common::String &streamName, const Common::String &content);
shpvoid ClearStreamContent(const Common::String &streamName);
shpvoid RemoveStreamContent(const Common::String &streamName, const Common::String &content);

shpvoid AddStreamOutput(const Common::String &streamName, const Common::String &output);
shpvoid ClearStreamOutput(const Common::String &streamName);
shpvoid RemoveStreamOutput(const Common::String &streamName, const Common::String &output);

shpvoid DisableStream(const Common::String &stream);
shpvoid EnableStream(const Common::String &stream);

shpvoid HideReportGraph(const Common::String &graphType);
shpvoid ShowReportGraph(const Common::String &graphType);

shpvoid SetStreamAction(const Common::String &streamName, const Common::String &action);
shpvoid SetStreamFilename(const Common::String &streamName, const Common::String &filename);
shpvoid SetStreamFileTruncate(const Common::String &streamName, int truncate);

} // namespace GK3

#endif
