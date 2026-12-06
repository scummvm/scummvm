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

#include "gk3/Engine/Sheep/API/SheepAPI_Reports.h"

#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

// TRACING
shpvoid PrintFloat(float value) {
	gReportManager->Log("SheepScript", Common::String::format("%f", value));
	return 0;
}
RegFunc1(PrintFloat, void, float, IMMEDIATE, DEV_FUNC);

shpvoid PrintFloatX(const Common::String &category, float value) {
	gReportManager->Log(category, Common::String::format("%f", value));
	return 0;
}
RegFunc2(PrintFloatX, void, string, float, IMMEDIATE, DEV_FUNC);

shpvoid PrintInt(int value) {
	gReportManager->Log("SheepScript", Common::String::format("%d", value));
	return 0;
}
RegFunc1(PrintInt, void, int, IMMEDIATE, DEV_FUNC);

shpvoid PrintIntX(const Common::String &category, int value) {
	gReportManager->Log(category, Common::String::format("%d", value));
	return 0;
}
RegFunc2(PrintIntX, void, string, int, IMMEDIATE, DEV_FUNC);

shpvoid PrintIntHex(int value) {
	gReportManager->Log("SheepScript", Common::String::format("%02X", value));
	return 0;
}
RegFunc1(PrintIntHex, void, int, IMMEDIATE, DEV_FUNC);

shpvoid PrintIntHexX(const Common::String &category, int value) {
	gReportManager->Log(category, Common::String::format("%02X", value));
	return 0;
}
RegFunc2(PrintIntHexX, void, string, int, IMMEDIATE, DEV_FUNC);

shpvoid PrintString(const Common::String &string) {
	gReportManager->Log("SheepScript", string);
	return 0;
}
RegFunc1(PrintString, void, string, IMMEDIATE, DEV_FUNC);

shpvoid PrintStringX(const Common::String &category, const Common::String &string) {
	gReportManager->Log(category, string);
	return 0;
}
RegFunc2(PrintStringX, void, string, string, IMMEDIATE, DEV_FUNC);

// REPORTS/STREAMS
shpvoid AddStreamContent(const Common::String &streamName, const Common::String &content) {
	if (content.equalsIgnoreCase("begin")) {
		gReportManager->AddStreamContent(streamName, ReportContent::Begin);
	} else if (content.equalsIgnoreCase("content")) {
		gReportManager->AddStreamContent(streamName, ReportContent::Content);
	} else if (content.equalsIgnoreCase("end")) {
		gReportManager->AddStreamContent(streamName, ReportContent::End);
	} else if (content.equalsIgnoreCase("category")) {
		gReportManager->AddStreamContent(streamName, ReportContent::Category);
	} else if (content.equalsIgnoreCase("date")) {
		gReportManager->AddStreamContent(streamName, ReportContent::Date);
	} else if (content.equalsIgnoreCase("time")) {
		gReportManager->AddStreamContent(streamName, ReportContent::Time);
	} else if (content.equalsIgnoreCase("timeblock")) {
		gReportManager->AddStreamContent(streamName, ReportContent::Timeblock);
	} else if (content.equalsIgnoreCase("location")) {
		gReportManager->AddStreamContent(streamName, ReportContent::Location);
	} else if (content.equalsIgnoreCase("machine")) {
		gReportManager->AddStreamContent(streamName, ReportContent::Machine);
	} else if (content.equalsIgnoreCase("user")) {
		gReportManager->AddStreamContent(streamName, ReportContent::User);
	} else if (content.equalsIgnoreCase("all")) {
		gReportManager->AddStreamContent(streamName, ReportContent::All);
	} else {
		gReportManager->Log("Warning", Common::String::format("Error: %s is not a valid content type. Call HelpCommand(\"AddStreamContent\") for information on possible content types.", content.c_str()));
		ExecError();
	}
	return 0;
}
RegFunc2(AddStreamContent, void, string, string, IMMEDIATE, DEV_FUNC);

shpvoid ClearStreamContent(const Common::String &streamName) {
	gReportManager->ClearStreamContent(streamName);
	return 0;
}
RegFunc1(ClearStreamContent, void, string, IMMEDIATE, DEV_FUNC);

shpvoid RemoveStreamContent(const Common::String &streamName, const Common::String &content) {
	if (content.equalsIgnoreCase("begin")) {
		gReportManager->RemoveStreamContent(streamName, ReportContent::Begin);
	} else if (content.equalsIgnoreCase("content")) {
		gReportManager->RemoveStreamContent(streamName, ReportContent::Content);
	} else if (content.equalsIgnoreCase("end")) {
		gReportManager->RemoveStreamContent(streamName, ReportContent::End);
	} else if (content.equalsIgnoreCase("category")) {
		gReportManager->RemoveStreamContent(streamName, ReportContent::Category);
	} else if (content.equalsIgnoreCase("date")) {
		gReportManager->RemoveStreamContent(streamName, ReportContent::Date);
	} else if (content.equalsIgnoreCase("time")) {
		gReportManager->RemoveStreamContent(streamName, ReportContent::Time);
	} else if (content.equalsIgnoreCase("timeblock")) {
		gReportManager->RemoveStreamContent(streamName, ReportContent::Timeblock);
	} else if (content.equalsIgnoreCase("location")) {
		gReportManager->RemoveStreamContent(streamName, ReportContent::Location);
	} else if (content.equalsIgnoreCase("machine")) {
		gReportManager->RemoveStreamContent(streamName, ReportContent::Machine);
	} else if (content.equalsIgnoreCase("user")) {
		gReportManager->RemoveStreamContent(streamName, ReportContent::User);
	} else if (content.equalsIgnoreCase("all")) {
		gReportManager->RemoveStreamContent(streamName, ReportContent::All);
	} else {
		gReportManager->Log("Warning", Common::String::format("Error: %s is not a valid content type. Call HelpCommand(\"AddStreamContent\") for information on possible content types.", content.c_str()));
		ExecError();
	}
	return 0;
}
RegFunc2(RemoveStreamContent, void, string, string, IMMEDIATE, DEV_FUNC);

shpvoid AddStreamOutput(const Common::String &streamName, const Common::String &output) {
	if (output.equalsIgnoreCase("console")) {
		gReportManager->AddStreamOutput(streamName, ReportOutput::Console);
	} else if (output.equalsIgnoreCase("debugger")) {
		gReportManager->AddStreamOutput(streamName, ReportOutput::Debugger);
	} else if (output.equalsIgnoreCase("file")) {
		gReportManager->AddStreamOutput(streamName, ReportOutput::File);
	} else if (output.equalsIgnoreCase("memory")) {
		gReportManager->AddStreamOutput(streamName, ReportOutput::SharedMemory);
	} else if (output.equalsIgnoreCase("dialog")) {
		gReportManager->AddStreamOutput(streamName, ReportOutput::OSDialog);
	} else {
		gReportManager->Log("Warning", Common::String::format("Error: %s is not a valid output type. Call HelpCommand(\"AddStreamOutput\") for information on possible output types.", output.c_str()));
		ExecError();
	}
	return 0;
}
RegFunc2(AddStreamOutput, void, string, string, IMMEDIATE, DEV_FUNC);

shpvoid ClearStreamOutput(const Common::String &streamName) {
	gReportManager->ClearStreamOutput(streamName);
	return 0;
}
RegFunc1(ClearStreamOutput, void, string, IMMEDIATE, DEV_FUNC);

shpvoid RemoveStreamOutput(const Common::String &streamName, const Common::String &output) {
	if (output.equalsIgnoreCase("console")) {
		gReportManager->RemoveStreamOutput(streamName, ReportOutput::Console);
	} else if (output.equalsIgnoreCase("debugger")) {
		gReportManager->RemoveStreamOutput(streamName, ReportOutput::Debugger);
	} else if (output.equalsIgnoreCase("file")) {
		gReportManager->RemoveStreamOutput(streamName, ReportOutput::File);
	} else if (output.equalsIgnoreCase("memory")) {
		gReportManager->RemoveStreamOutput(streamName, ReportOutput::SharedMemory);
	} else if (output.equalsIgnoreCase("dialog")) {
		gReportManager->RemoveStreamOutput(streamName, ReportOutput::OSDialog);
	} else {
		gReportManager->Log("Warning", Common::String::format("Error: %s is not a valid output type. Call HelpCommand(\"AddStreamOutput\") for information on possible output types.", output.c_str()));
		ExecError();
	}
	return 0;
}
RegFunc2(RemoveStreamOutput, void, string, string, IMMEDIATE, DEV_FUNC);

shpvoid DisableStream(const Common::String &streamName) {
	gReportManager->DisableStream(streamName);
	return 0;
}
RegFunc1(DisableStream, void, string, IMMEDIATE, DEV_FUNC);

shpvoid EnableStream(const Common::String &streamName) {
	gReportManager->EnableStream(streamName);
	return 0;
}
RegFunc1(EnableStream, void, string, IMMEDIATE, DEV_FUNC);

shpvoid HideReportGraph(const Common::String &graphType) {
	// No op - will not implement.
	return 0;
}
RegFunc1(HideReportGraph, void, string, IMMEDIATE, DEV_FUNC);

shpvoid ShowReportGraph(const Common::String &graphType) {
	// No op - will not implement.
	return 0;
}
RegFunc1(ShowReportGraph, void, string, IMMEDIATE, DEV_FUNC);

shpvoid SetStreamAction(const Common::String &streamName, const Common::String &action) {
	if (action.equalsIgnoreCase("log")) {
		gReportManager->SetStreamAction(streamName, ReportAction::Log);
	} else if (action.equalsIgnoreCase("prompt")) {
		gReportManager->SetStreamAction(streamName, ReportAction::Prompt);
	} else if (action.equalsIgnoreCase("fatal")) {
		gReportManager->SetStreamAction(streamName, ReportAction::Fatal);
	} else {
		gReportManager->Log("Warning", Common::String::format("Error: %s is not a valid action type. Call HelpCommand(\"SetStreamAction\") for information on possible action types.", action.c_str()));
		ExecError();
	}
	return 0;
}
RegFunc2(SetStreamAction, void, string, string, IMMEDIATE, DEV_FUNC);

shpvoid SetStreamFilename(const Common::String &streamName, const Common::String &filename) {
	gReportManager->SetStreamFilename(streamName, filename);
	return 0;
}
RegFunc2(SetStreamFilename, void, string, string, IMMEDIATE, DEV_FUNC);

shpvoid SetStreamFileTruncate(const Common::String &streamName, int truncate) {
	gReportManager->SetStreamFileTruncate(streamName, truncate != 0);
	return 0;
}
RegFunc2(SetStreamFileTruncate, void, string, int, IMMEDIATE, DEV_FUNC);

void LinkSheepAPI_Reports() {
	PrintFloat_Register();
	PrintFloatX_Register();
	PrintInt_Register();
	PrintIntX_Register();
	PrintIntHex_Register();
	PrintIntHexX_Register();
	PrintString_Register();
	PrintStringX_Register();
	AddStreamContent_Register();
	ClearStreamContent_Register();
	RemoveStreamContent_Register();
	AddStreamOutput_Register();
	ClearStreamOutput_Register();
	RemoveStreamOutput_Register();
	DisableStream_Register();
	EnableStream_Register();
	HideReportGraph_Register();
	ShowReportGraph_Register();
	SetStreamAction_Register();
	SetStreamFilename_Register();
	SetStreamFileTruncate_Register();
}

} // namespace GK3
