//-------------------------------------------------------------------------------------------------
//
// File: cmdutils.cpp   Author: Dennis Lang   Desc: Command utility functions
//
//-------------------------------------------------------------------------------------------------
//
// Author: Dennis Lang - 2026
// https://landenlabs.com
//
// This file is part of llbin22 project.
//
// ----- License ----
//
// Copyright (c) 2026 Dennis Lang
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
// of the Software, and to permit persons to whom the Software is furnished to do
// so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
// FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
// COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
// IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
// CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#include "cmdutils.hpp"
#include "ll_stdhdr.hpp"
#include "commands.hpp"
#include "directory.hpp"

#include <stdio.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctype.h>
#include <vector>
#include <map>
#include <algorithm>
#include <regex>
#include <exception>
#include <errno.h>

namespace CmdUtils {

//-------------------------------------------------------------------------------------------------
// FNV-1a 64bit hash. Do not change, existing files encrypted with -key depend on it.
uint64_t hashKey(const std::string& key) {
    uint64_t hash = 0xcbf29ce484222325ULL;
    for (size_t idx = 0; idx < key.length(); idx++) {
        hash ^= (unsigned char)key[idx];
        hash *= 0x100000001b3ULL;
    }
    return hash;
}

//-------------------------------------------------------------------------------------------------
// Return pseudo random word at position in key stream (splitmix64).
// Do not change, existing files encrypted with -key depend on it.
uint64_t keyStreamWord(uint64_t seed, uint64_t wordIdx) {
    uint64_t z = seed + (wordIdx + 1) * 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

//-------------------------------------------------------------------------------------------------
const string Q2 = "\"";
const string quote(const string& str) {
    return (str.find(" ") == string::npos) ? str : (Q2 + str + Q2);
}

#ifdef HAVE_WIN

//-------------------------------------------------------------------------------------------------
std::string GetErrorMsg(unsigned int error) {
    std::string errMsg;
    if (error != 0) {
        LPTSTR pszMessage;
        FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER |
            FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL,
            error,
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            (LPTSTR)&pszMessage,
            0, NULL);

        errMsg = pszMessage;
        LocalFree(pszMessage);
        int eolPos = (int)errMsg.find_first_of('\r');
        errMsg.resize(eolPos);
        errMsg.append(" ");
    }
    return errMsg;
}

//-------------------------------------------------------------------------------------------------
// Has statics - not thread safe.
const char* RunExtension(std::string& exeName) {
    // Cache results - return previous match
    static const char* s_extn = NULL;
    static std::string s_lastExeName;
    if (s_lastExeName == exeName)
        return s_extn;
    s_lastExeName = exeName;

    /*
    static char ext[_MAX_EXT];
    _splitpath(exeName.c_str(), NULL, NULL, NULL, ext);

    if (ext[0] == '.')
        return ext;
    */

    // Expensive - search PATH for executable.
    char fullPath[MAX_PATH];
    static const char* s_extns[] = { NULL, ".exe", ".com", ".cmd", ".bat", ".ps" };
    for (unsigned idx = 0; idx != ARRAYSIZE(s_extns); idx++) {
        s_extn = s_extns[idx];
        DWORD foundPathLen = SearchPath(NULL, exeName.c_str(), s_extn, ARRAYSIZE(fullPath), fullPath, NULL);
        if (foundPathLen != 0)
            return s_extn;
    }

    return NULL;
}

//-------------------------------------------------------------------------------------------------
bool RunCommand(const char* command, unsigned int* pExitCode, int waitMsec) {
    std::string tmpCommand(command);
    /*
    const char* pEndExe = strchr(command, ' ');
    if (pEndExe == NULL)
        pEndExe = strchr(command, '\0');
    std::string exeName(command, pEndExe);

    const char* exeExtn = RunExtension(exeName);
    static const char* s_extns[] = { ".cmd", ".bat", ".ps" };
    if (exeExtn != NULL)
    {
        for (unsigned idx = 0; idx != ARRAYSIZE(s_extns); idx++)
        {
            const char* extn = s_extns[idx];
            if (strcmp(exeExtn, extn) == 0)
            {
                // Add .bat or .cmd to executable name.
                tmpCommand = exeName + extn + pEndExe;
                break;
            }
        }
    }
    */

    STARTUPINFO si;
    PROCESS_INFORMATION pi;

    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    memset(&pi, 0, sizeof(pi));

    // Start the child process.
    if (! CreateProcess(
        NULL,   // No module name (use command line)
        (LPSTR)tmpCommand.c_str(), // Command line
        NULL,           // Process handle not inheritable
        NULL,           // Thread handle not inheritable
        FALSE,          // Set handle inheritance to FALSE
        0,              // No creation flags
        NULL,           // Use parent's environment block
        NULL,           // Use parent's starting directory
        &si,            // Pointer to STARTUPINFO structure
        &pi)) {         // Pointer to PROCESS_INFORMATION structure
        DWORD err = GetLastError();
        if (pExitCode)
            *pExitCode = err;
        std::cerr << "Failed " << tmpCommand << " " << GetErrorMsg(err) << std::endl;
        return false;
    }

    // Wait until child process exits.
    DWORD createStatus = WaitForSingleObject(pi.hProcess, waitMsec);

    if (pExitCode) {
        *pExitCode = createStatus;
        DWORD exitCode = 0;
        if (createStatus == 0 && ! GetExitCodeProcess(pi.hProcess, &exitCode))
            exitCode = (unsigned int) -1;
        *pExitCode = exitCode;
    }

    // Close process and thread handles.
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return true;
}



#else
//-------------------------------------------------------------------------------------------------
bool RunCommand(const char* command, DWORD* pExitCode, int waitMsec) {
    std::vector<char> buffer(128);
    std::string result;

    auto pipe = popen(command, "r"); // get rid of shared_ptr
    if (! pipe)
        throw std::runtime_error("popen() failed!");

    while (! feof(pipe)) {
        if (fgets(buffer.data(), 128, pipe) != nullptr)
            result += buffer.data();
    }

    auto rc = pclose(pipe);

    if (pExitCode != NULL) {
        *pExitCode = rc;
    }
    if (rc == EXIT_SUCCESS) { // == 0
    } else if (rc == EXIT_FAILURE) {  // EXIT_FAILURE is not used by all programs, maybe needs some adaptation.
    }
    return true;
}
#endif


// End namespace
}
