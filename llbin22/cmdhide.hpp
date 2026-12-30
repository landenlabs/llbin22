//-------------------------------------------------------------------------------------------------
//
// File: cmdhide.hpp    Author: Dennis Lang   Desc: Scramble (obfuscate) file and/or directory names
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
#include "commands.hpp"

#include <cstdint>

// Scramble names using key text. Hidden name is:
//    #_<scrambled name><3 check characters>.<original extension>
// The check characters are used to vary the scramble and to detect a wrong key.
class NameCipher {
    uint64_t seed = 0;

    lstring makeCheck(const lstring& stem) const;
    lstring shiftChars(const lstring& stem, const lstring& check, bool hideIt) const;

public:
    void setKey(const lstring& key);

    // Names only, without directory.
    lstring hide(const lstring& name) const;
    bool unhide(const lstring& name, lstring& outName) const;   // false if not hidden with this key

    static bool isHidden(const lstring& name);
};


// Hide or unhide file or directory names.
class CmdHideBase : public Command {
    DIR_TYPES dtype;    // IS_FILE or IS_DIR_END
    bool hideIt;
    NameCipher nameCipher;

public:
    CmdHideBase(const char* name, DIR_TYPES _dtype, bool _hideIt) : Command(name), dtype(_dtype), hideIt(_hideIt) {}

    virtual bool begin(StringList& fileDirList);
    virtual size_t add( lstring& file, DIR_TYPES dtype);
};

class CmdHide : public CmdHideBase {
public:
    CmdHide(DIR_TYPES dtype = IS_DIR_END) : CmdHideBase("hide", dtype, true) {}
};

// Reverse CmdHide.
class CmdUnhide : public CmdHideBase {
public:
    CmdUnhide(DIR_TYPES dtype = IS_DIR_END) : CmdHideBase("unhide", dtype, false) {}
};
