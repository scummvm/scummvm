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

#include "gk3/Engine/Platform/FileSystem.h"

#include <cstring>
#include <fstream>

#include "gk3/Engine/Util/Log.h"
#include "gk3/Engine/Util/StringUtil.h"

#if defined(PLATFORM_MAC)
#include <CoreFoundation/CoreFoundation.h>
#endif

#if defined(PLATFORM_WINDOWS)
#include <Windows.h>
#include "gk3/Engine/Util/TextEncoding/TextEncode.h"
#endif

#if defined(HAVE_DIRENT_H)
#include <dirent.h>
#endif

#if defined(HAVE_FNMATCH_H)
#include <fnmatch.h>
#endif

#if defined(HAVE_STAT_H)
#include <sys/stat.h>
#endif

namespace GK3 {

std::string Path::Combine(std::initializer_list<std::string> paths)
{
    // Can't combine zero paths!
    if(paths.size() == 0) { return std::string(); }

    // Start the combined path with the first path piece.
    auto it = paths.begin();
    std::string combined = *it;
    it++;

    // Append each path piece to the combined value.
    while(it != paths.end())
    {
        // Skip empty pieces.
        if(it->empty())
        {
            it++;
            continue;
        }

        // Place path separator ('/' or '\') between elements.
        // Empty check stops us from putting separators at beginning of path accidentally.
        if(!combined.empty())
        {
            combined += kSeparator;
        }

        // Add path piece.
        combined += *it;

        // Move to next element.
        it++;
    }
    return combined;
}

bool Path::FindFullPath(const std::string& fileName, const std::string& relativeSearchPath, std::string& outPath)
{
    #if defined(PLATFORM_LINUX)
    // Linux is case-sensitive, which poses a problem because GK3 assets do not always have consistently cased file names.
    // Scripts sometimes specify file names using cases that differ from what's actually on disk.
    // And worse, different localizations of the game include files with different cases.

    // To combat this, we need to make Linux act case-insensitive.
    // The only way I can think to do this is to manually list directory contents and do a case-insensitive filename comparison.

    // Since this function will be called frequently and possibly from different threads, specify a thread local vector to reuse.
    thread_local std::vector<std::string> files;

    // Clear the list and populate with names of all files in this directory.
    files.clear();
    Directory::List(files, relativeSearchPath, FILETYPE_FILE);

    // See if any file on disk has the same name as the passed in file name (ignoring case).
    for(auto& file : files)
    {
        if(StringUtil::EqualsIgnoreCase(fileName, file))
        {
            outPath = Path::Combine({ relativeSearchPath, file });
            return true;
        }
    }
    //NOTE: worst case, falls through to failsafe method below.
    #endif

    #if defined(PLATFORM_MAC)
    // Get ref to the main bundle. This is the ".app" bundle the app is executing in.
    // Even if NOT running in a bundle (like as a command line tool), this still works - OS just "pretends" the directory of the app is the bundle root.
    // Supposedly though, this can be null in some case...so gotta check.
    CFBundleRef bundleRef = CFBundleGetMainBundle();
    if(bundleRef != nullptr)
    {
        // We're in Apple land...gotta use CFStrings.
        CFStringRef searchPathCFStr = CFStringCreateWithCString(CFAllocatorGetDefault(), relativeSearchPath.c_str(), kCFStringEncodingUTF8);
        CFStringRef fileNameCFStr = CFStringCreateWithCString(CFAllocatorGetDefault(), fileName.c_str(), kCFStringEncodingUTF8);

        // Moment of truth: ask for the resource's URL, using the file name and search path.
        // The OS does a bunch of stuff to determine whether this asset exists and return it.
        //TODO: This call is case-sensitive, even if OSX is not case-sensitive! Ideally, this should be case-insensitive like the OS is.
        CFURLRef resourceUrl = CFBundleCopyResourceURL(bundleRef, fileNameCFStr, NULL, searchPathCFStr);
        if(resourceUrl != nullptr)
        {
            // Converts the URL to a string that can be used to read from the file system.
            // The URL probably is like "file://Dir1/Dir2/File.txt", while the string is like "/Dir1/Dir2/File.txt"
            CFStringRef resourceUrlStr = CFURLCopyFileSystemPath(resourceUrl, kCFURLPOSIXPathStyle);
            outPath = std::string(CFStringGetCStringPtr(resourceUrlStr, kCFStringEncodingUTF8));
            CFRelease(resourceUrlStr);
        }

        CFRelease(searchPathCFStr);
        CFRelease(fileNameCFStr);

        // File exists if resource URL is not null.
        if(resourceUrl != nullptr)
        {
            return true;
        }
    }
    //NOTE: if can't get a bundle ref or resource url, we purposely drop through to "failsafe" method below.
    #endif

    // Worst case, if no platform-specific way to get a file path, we can just combine the search path and filename.
    // This'll probably give us something like "Assets/File.txt"
    // C++ is able to load relative files, assuming the current working directory (cwd) is as expected.
    outPath = Path::Combine({ relativeSearchPath, fileName });

    // Use some method to determine if the file exists or not.
    return File::Exists(outPath);
}

std::string Path::GetFileName(const std::string& path)
{
    // Make sure there's any content in the path argument.
    if(path.empty()) { return path; }

    // Find the last index of the separator character.
    size_t pos = path.find_last_of(kSeparator);

    // If no separator exists, just return the path as-is...
    // it's either invalid or a single element like "MyFile".
    if(pos == std::string::npos)
    {
        return path;
    }

    // If pos is at end of string, return empty string.
    // Something like "/Users/Bob/" should return "".
    if(pos + 1 >= path.size())
    {
        return "";
    }

    // Get everything after the separator and return it
    return path.substr(pos + 1, std::string::npos);
}

std::string Path::GetFileNameNoExtension(const std::string& path)
{
    // Get filename with extension first.
    std::string filename = GetFileName(path);

    // Find extension separator, if any.
    size_t pos = filename.find_last_of('.');

    // If no extension, we can just return the filename as-is.
    if(pos == std::string::npos)
    {
        return filename;
    }

    // Return everything before the extension separator.
    return filename.substr(0, pos);
}

bool Path::HasExtension(const std::string& path, const std::string& expectedExtension)
{
    // If empty, no extension.
    if(path.empty()) { return false; }

    // Having an expected extension can actually make this easier.
    // Just make sure the path ends with the expected extension.
    if(!expectedExtension.empty())
    {
        // If the expected extension includes the dot, just make sure the path ends with this extension.
        if(expectedExtension[0] == '.')
        {
            return StringUtil::EndsWithIgnoreCase(path, expectedExtension);
        }
        else // expected extension doesn't include a dot
        {
            // We still need the path to end with the expected extension.
            // However, we also need to verify that the character before the expected extension is a dot in the path!
            return path.size() > expectedExtension.size() &&
                path[path.size() - expectedExtension.size() - 1] == '.' &&
                StringUtil::EndsWithIgnoreCase(path, expectedExtension);
        }
    }
    else // No expected extension - we just need to verify ANY extension is present.
    {
        // Find last dot in path.
        size_t lastExtensionPos = path.find_last_of('.');

        // No period in the string? Guess we have no extension.
        if(lastExtensionPos == std::string::npos)
        {
            return false;
        }

         // Need to make sure last '.' is in the last part of the path.
        // "Assets/Foo.proj/Blah" is not considered to have an extension, for example.
        size_t lastSeparatorPos = path.find_last_of(kSeparator);

        // We definitely have an extension period in the path to get here.
        // So, if no separator exists, an extension exists. Or, if last separator is before extension period, an extension exists.
        return (lastSeparatorPos == std::string::npos || lastSeparatorPos < lastExtensionPos);
    }
}

std::string Path::GetExtension(const std::string& path, bool includeDot)
{
    // Find last dot in path.
    size_t lastExtensionPos = path.find_last_of('.');

    // No period in the string? Guess we have no extension.
    if(lastExtensionPos == std::string::npos)
    {
        return std::string();
    }

    // Need to make sure last '.' is in the last part of the path.
    // "Assets/Foo.proj/Blah" is not considered to have an extension, for example.
    size_t lastSeparatorPos = path.find_last_of(kSeparator);
    if(lastSeparatorPos != std::string::npos && lastSeparatorPos > lastExtensionPos)
    {
        return std::string();
    }

    // Return the extension part of the path.
    if(includeDot)
    {
        return path.substr(lastExtensionPos);
    }
    return path.substr(lastExtensionPos + 1);
}

std::string Path::SetExtension(const std::string& path, const std::string& extension)
{
    // If an extension already exists, remove it.
    std::string updatedPath = path;
    if(HasExtension(path))
    {
        updatedPath = RemoveExtension(path);
    }

    // Make sure the dot is present between before the extension.
    // If the passed in extension already has a dot, we don't need to do this.
    if(extension.empty() || extension[0] != '.')
    {
        updatedPath.push_back('.');
    }

    // Return path with extension added.
    return updatedPath + extension;
}

bool Directory::Exists(const std::string& path)
{
    #if defined(PLATFORM_WINDOWS)
    {
        DWORD fileAttributes = GetFileAttributesW(TextEncode::Utf8ToUtf16(path).c_str());

        // In this case, the provided path might be malformed.
        if(fileAttributes == INVALID_FILE_ATTRIBUTES) { return false; }

        // If attribute has directory flag, it is a directory and it does exist!
        if((fileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) { return true; }

        // This is not a directory.
        return false;
    }
    #elif defined(HAVE_DIRENT_H)
    {
        DIR* directoryStream = opendir(path.c_str());
        if(directoryStream == nullptr)
        {
            //TODO: Detect whether the directory doesn't exist, or an error occurred.
            //TODO: If an error occurred, we don't know for sure whether the directory exists or not.
            return false;
        }
        closedir(directoryStream);
        return true;
    }
    #else
        #error "No implementation for Directory::Exists!"
    #endif
}

bool Directory::Create(const std::string& path)
{
    #if defined(PLATFORM_WINDOWS)
    {
        // Make the directory.
        bool result = CreateDirectoryW(TextEncode::Utf8ToUtf16(path).c_str(), NULL);

        // A false result indicates an error.
        if(!result)
        {
            // If error is that directory already exists...great, wonderful, ok!
            if(GetLastError() == ERROR_ALREADY_EXISTS) { return true; }

            // Some error occurred.
            Logf("Failed to create directory at %s.", path.c_str());
            return false;
        }
        return true;
    }
    #elif defined(HAVE_STAT_H)
    {
        // Makes the directory with Read/Write/Execute permissions for User and Group, Read/Execute for Other.
        const int result = mkdir(path.c_str(), S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);

        // A non-zero result indicates an error.
        if(result != 0)
        {
            // If error is that directory already exists...great, wonderful, ok!
            if(errno == EEXIST) { return true; }

            // Some error occurred.
            Logf("Failed to create directory at %s.", path.c_str());
            return false;
        }
        return true;
    }
    #else
        #error "No implementation for Directory::Create!"
        return false;
    #endif
}

bool Directory::CreateAll(const std::string& path)
{
    // Split path into tokens.
    StringTokenizer tokenizer(path, { Path::kSeparator });

    // If the first character of the path was the path separator, then this appears to be an absolute Unix path.
    // Make sure the build path is correctly started with the path separator in that case.
    // Windows paths (e.g. "C:\") should be handled correctly automatically?
    std::string buildPath;
    if(!path.empty() && path[0] == Path::kSeparator)
    {
        buildPath.push_back('/');
    }

    // Iterate and build the path, creating each directory if it doesn't exist.
    while(tokenizer.HasNext())
    {
        // Add next token to path.
        buildPath += tokenizer.GetNext();

        // Only need to create directory if it doesn't exist.
        if(!Directory::Exists(buildPath))
        {
            // Try to create directory, fail if can't do it.
            bool madeDirectory = Create(buildPath);
            if(!madeDirectory)
            {
                Logf("Failed to create directory %s!", buildPath.c_str());
                return false;
            }
        }

        // Append separator.
        buildPath += Path::kSeparator;
    }
    return true;
}

std::vector<std::string> Directory::List(const std::string& path, FileType fileTypeMask, const std::string& filter)
{
    std::vector<std::string> files;
    List(files, path, fileTypeMask, filter);
    return files;
}

void Directory::List(std::vector<std::string>& files, const std::string& path, FileType fileTypeMask, const std::string& filter)
{
    #if defined(PLATFORM_WINDOWS)
    {
        // Decide on search string.
        std::string searchPath = path;
        if(filter.empty())
        {
            searchPath += "\\*"; // no filter, return everything
        }
        else
        {
            searchPath += "\\" + filter; // only files matching a filter
        }

        // Use Windows FindFirstFile/FindNextFile to iterate contents of directory.
        WIN32_FIND_DATA fd;
        HANDLE hFind = ::FindFirstFileW(TextEncode::Utf8ToUtf16(searchPath).c_str(), &fd);
        if(hFind != INVALID_HANDLE_VALUE)
        {
            do
            {
                // Ignore current directory and parent directory entries.
                if(wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0)
                {
                    continue;
                }

                // Ignore hidden and system files completely.
                if((fd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) || (fd.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM))
                {
                    continue;
                }

                // If this is a directory, only include it if we want to include directories.
                // Likewise, if this is not a directory, only include it if we want to include normal files.
                bool isDirectory = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
                if((isDirectory && (fileTypeMask & FILETYPE_DIRECTORY)) ||
                   (!isDirectory && (fileTypeMask & FILETYPE_FILE)))
                {
                    files.emplace_back(TextEncode::Utf16ToUtf8(fd.cFileName));
                }
            }
            while(::FindNextFileW(hFind, &fd));
            ::FindClose(hFind);
        }
    }
    #elif defined(HAVE_DIRENT_H) && defined(HAVE_FNMATCH_H)
    {
        // Open the directory for reading.
        DIR* dir = opendir(path.c_str());
        if(dir != nullptr)
        {
            // Iterate and read each file in the directory. Null is returned when we reach the end.
            dirent* dirEntry = nullptr;
            while((dirEntry = readdir(dir)) != nullptr)
            {
                // Ignore current directory and parent directory entries.
                if(strcmp(dirEntry->d_name, ".") == 0 || strcmp(dirEntry->d_name, "..") == 0)
                {
                    continue;
                }

                // If this is a regular file and we want regular files...
                // Or if this is a directory and we want directories...
                if((dirEntry->d_type == DT_REG && (fileTypeMask & FILETYPE_FILE) != 0) ||
                   (dirEntry->d_type == DT_DIR && (fileTypeMask & FILETYPE_DIRECTORY) != 0))
                {
                    // Include in final list depending on filter.
                    if(filter.empty() || fnmatch(filter.c_str(), dirEntry->d_name, FNM_CASEFOLD) == 0)
                    {
                        files.emplace_back(dirEntry->d_name);
                    }
                }
            }

            // Must close directory once finished to avoid leaking handles.
            closedir(dir);
        }
    }
    #else
        #error "No implementation for Directory::List!"
    #endif
}

bool File::Exists(const std::string& filePath)
{
    // There are plenty of ways to do this, see this link: https://stackoverflow.com/a/12774387
    // Could be optimized in a per-platform way, if desired...

    #if defined(HAVE_STAT_H)
    // On systems that have stat.h header, we can use this method. This is technically POSIX-only, but Windows has the header too...
    // Some people on StackOverflow found this to be faster than other methods: https://stackoverflow.com/a/12774387/782181
    struct stat buffer;
    return (stat(filePath.c_str(), &buffer) == 0);
    #else
    // Using just standard C++, we can tell if a file exists by opening a stream and seeing if it works.
    std::ifstream f(filePath.c_str());
    return f.good();
    #endif
}

uint64_t File::Size(const std::string& filePath)
{
    #if defined(PLATFORM_WINDOWS)
    {
        // Use Windows function to get attributes and return size.
        WIN32_FILE_ATTRIBUTE_DATA file_attr_data { };
        if(GetFileAttributesExW(TextEncode::Utf8ToUtf16(filePath).c_str(), GetFileExInfoStandard, &file_attr_data))
        {
            // For compatibility reasons, the size is stored as two 32-bit ints, but it's meant to represent a 64-bit int.
            // Can use the LARGE_INTEGER struct to convert to int64.
            ULARGE_INTEGER fileSize = { { 0 } };
            fileSize.LowPart = file_attr_data.nFileSizeLow;
            fileSize.HighPart = file_attr_data.nFileSizeHigh;
            return fileSize.QuadPart;
        }
    }
    #elif defined(HAVE_STAT_H)
    {
        // This should work on Mac/Linux. (it may even work on Windows, depending on version)
        struct stat stat_buf { };
        int rc = stat(filePath.c_str(), &stat_buf);
        if(rc == 0)
        {
            return stat_buf.st_size;
        }
    }
    #else
        #error "No implementation for File::Size!"
    #endif

    // Failed to get size, so just return 0.
    return 0;
}

uint8_t* File::ReadIntoBuffer(const std::string& filePath, uint32_t& outBufferSize)
{
    // Open the file, or error if failed.
    std::ifstream file(filePath, std::iostream::in | std::iostream::binary);
    if(!file.good())
    {
        outBufferSize = 0;
        return nullptr;
    }

    // Get size of file, so we can make a buffer for its contents.
    uint64_t size = File::Size(filePath);

    // Create buffer and read in data.
    // This may be a binary or text asset. But to be on the safe side, let's stick a null terminator on there.
    uint8_t* buffer = new uint8_t[size + 1];
    file.read(reinterpret_cast<char*>(buffer), size);
    buffer[size] = '\0';

    // Pass out buffer size and return buffer.
    outBufferSize = size + 1;
    return buffer;
}

std::string File::ReadIntoString(const std::string& filePath)
{
    // Open file.
    std::ifstream file(filePath, std::iostream::in | std::iostream::binary);
    if(!file.good())
    {
        return "";
    }

    // Read contents into a string.
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

} // namespace GK3
