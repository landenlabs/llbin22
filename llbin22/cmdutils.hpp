//-------------------------------------------------------------------------------------------------
//
// File: cmdutils.hpp   Author: Dennis Lang   Desc: Command utility functions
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

#pragma once

#include "ll_stdhdr.hpp"
#include "lstring.hpp"

#include <string>
#include <vector>
#include <regex>
#include <cstdint>

typedef std::vector<std::regex> PatternList;

namespace CmdUtils {
const std::string quote(const std::string& str);

std::string GetErrorMsg(unsigned int error);
const char* RunExtension(std::string& exeName);
bool RunCommand(const char* command, unsigned int* pExitCode, int waitMsec);

// Convert key text to 64bit seed.
uint64_t hashKey(const std::string& key);
// Pseudo random word at position in key stream.
uint64_t keyStreamWord(uint64_t seed, uint64_t wordIdx);
}
