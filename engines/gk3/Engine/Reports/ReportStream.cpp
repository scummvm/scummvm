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

#include "gk3/Engine/Reports/ReportStream.h"

#include "common/system.h"

#include "gk3/console.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/Engine/GEngine.h"
#include "gk3/GK3/LocationManager.h"
#include "gk3/Engine/Util/Log.h"
#include "gk3/Engine/Platform/OSDialog.h"
#include "gk3/Engine/Platform/SystemUtil.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

ReportStream::ReportStream(const Common::String &name) : mName(name),
														 mFilePath(name + ".log") {
}

void ReportStream::Log(const Common::String &content) {
	// Easy part: don't do anything if not enabled.
	if (!mEnabled) {
		return;
	}

	// Build output string based on desired contents.
	Common::String output = BuildOutputString(content);

	// Handle console output type
	if ((mOutput & ReportOutput::Console) != ReportOutput::None) {
		ConsolePrint(output);
	}

	// Under ScummVM there are no log files: the "file" streams are the ones reporting problems,
	// so their message (without the log file framing) goes to warning().
	bool reported = false;
	if ((mOutput & ReportOutput::File) != ReportOutput::None) {
		Common::String message = content;
		message.trim();
		GK3::LogWarning(message.c_str());
		reported = true;
	}

	// Handle shared memory output type (or rather...DON'T!).
	if ((mOutput & ReportOutput::SharedMemory) != ReportOutput::None) {
		// Do nothing, not supported for now...
	}

	// Handle OS dialog output type
	if ((mOutput & ReportOutput::OSDialog) != ReportOutput::None) {
		OSDialog::Ok(OSDIALOG_INFO, output);
	}

	// Handle debugger output type.
	if (!reported && (mOutput & ReportOutput::Debugger) != ReportOutput::None) {
		// "Log" automatically adds a newline to outputs, so if the output has a newline at the end, remove that.
		if (!output.empty() && output.lastChar() == '\n') {
			output.deleteLastChar();
		}
		GK3::Log(output.c_str());
	}

	// If this report stream has an action associated with it, take that action.
	if (mAction == ReportAction::Fatal) {
		OSDialog::Ok(OSDIALOG_ERROR,
					 "Cannot continue after previous error (category '" + mName + "') [see error log for more information]. Aborting...");
		GEngine::Instance()->Quit();
	} else if (mAction == ReportAction::Prompt) {
		if (!OSDialog::YesNo(OSDIALOG_ERROR,
							 "Continue Playing?",
							 "An error has occurred and we recommend that you quit and reload the game. Ignore this advice and keep playing anyway?")) {
			OSDialog::Ok(OSDIALOG_ERROR, "The game will now quit.");
			GEngine::Instance()->Quit();
		}
	}
}

void ReportStream::Logf(const char *format, ...) {
	// Convert to va_list and pass to other Logf.
	va_list args;
	va_start(args, format);
	Logf(format, args);
	va_end(args);
}

void ReportStream::Logf(const char *format, va_list args) {
	// Format to an Common::String and pass to the basic Log function.
	Log(Common::String::vformat(format, args));
}

void ReportStream::SetFilePath(const Common::String &filePath) {
	mFilePath = filePath;
}

Common::String ReportStream::BuildOutputString(const Common::String &content) const {
	// If we want "Begin" content, we'll add some data before the real content.
	Common::String outputStr;
	bool addedContent = false;
	if ((mContent & ReportContent::Begin) != ReportContent::None) {
		// The begin string always starts with 5 dashes.
		outputStr += Common::String("-----");

		// Go through each of the possible begin header bits that we could add to the begin content.
		// These are added in order with a * char between them. For example, we might get:
		// ----- 'Dump' * TB: '110a' * Loc: 'r25' * 03/16/2019 * 11:41:25 -----
		if ((mContent & ReportContent::Category) != ReportContent::None) {
			outputStr += Common::String(" '") + mName + Common::String("' ");
		}
		if ((mContent & ReportContent::Machine) != ReportContent::None) {
			if (outputStr.size() > 5) {
				outputStr += Common::String("*");
			}
			outputStr += Common::String(" ") + SystemUtil::GetMachineName() + Common::String(" ");
		}
		if ((mContent & ReportContent::User) != ReportContent::None) {
			if (outputStr.size() > 5) {
				outputStr += Common::String("*");
			}
			outputStr += Common::String(" ") + SystemUtil::GetCurrentUserName() + Common::String(" ");
		}
		if ((mContent & ReportContent::Timeblock) != ReportContent::None) {
			if (outputStr.size() > 5) {
				outputStr += Common::String("*");
			}
			outputStr += Common::String(" TB: '") + gGameProgress->GetTimeblock().ToString() + Common::String("' ");
		}
		if ((mContent & ReportContent::Location) != ReportContent::None) {
			if (outputStr.size() > 5) {
				outputStr += Common::String("*");
			}
			outputStr += Common::String(" Loc: '") + gLocationManager->GetLocation() + Common::String("' ");
		}
		if ((mContent & ReportContent::Date) != ReportContent::None) {
			if (outputStr.size() > 5) {
				outputStr += Common::String("*");
			}

			// Outputs date in MM/dd/yyyy format.
			// Using setw/setfill to ensure leading zeros on single digit months/days.
			TimeDate now;
			g_system->getTimeAndDate(now);
			outputStr += Common::String::format(" %02d/%02d/%d ", now.tm_mon + 1, now.tm_mday, now.tm_year + 1900);
		}
		if ((mContent & ReportContent::Time) != ReportContent::None) {
			if (outputStr.size() > 5) {
				outputStr += Common::String("*");
			}

			// Outputs time in hh:mm:ss format.
			// Using setw/setfill to ensure leading zeros on single digit hours/minutes/seconds.
			TimeDate now;
			g_system->getTimeAndDate(now);
			outputStr += Common::String::format(" %02d:%02d:%02d ", now.tm_hour, now.tm_min, now.tm_sec);
		}

		// If we added any begin content above, we simply cap off the begin string with 5 more dashes.
		// If NO begin content was added, the final string should be 25 dashes only.
		if (outputStr.size() > 5) {
			outputStr += Common::String("-----");
		} else {
			outputStr += Common::String("--------------------");
		}
		addedContent = true;
	}

	// If we want "Content" content, that means we want to output what was passed in!
	// It seems pretty rare to NOT do this...but you can!
	if ((mContent & ReportContent::Content) != ReportContent::None) {
		// Add a newline before the main content if we added begin content.
		if (addedContent) {
			outputStr += Common::String("\n");
		}
		outputStr += content;
		addedContent = true;
	}

	// If we want "End" content, we'll add an empty line for spacing.
	if ((mContent & ReportContent::End) != ReportContent::None) {
		if (addedContent) {
			outputStr += Common::String("\n");
		}
		outputStr += Common::String("\n");
	}
	return outputStr;
}

} // namespace GK3
