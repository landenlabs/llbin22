//-------------------------------------------------------------------------------------------------
//
// File: cmdhide.cpp    Author: Dennis Lang   Desc: Scramble (obfuscate) file and/or directory names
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

#include "cmdhide.hpp"
#include "cmdutils.hpp"
#include "parseutil.hpp"

#include <iostream>
#include <string.h>

// Do not change any of these, existing hidden names depend on them.
// Characters which get scrambled, others are left alone. Excludes invalid filename characters <>:"/\|?*
static const char NAME_CHARS[] = "abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ-0123456789 ~`!@#$%^&()+={}[];',";
static const unsigned NAME_CHARS_LEN = sizeof(NAME_CHARS) - 1;

// Single case, so names stay unique on file systems which ignore case.
static const char CHECK_CHARS[] = "abcdefghijklmnopqrstuvwxyz0123456789";
static const unsigned CHECK_CHARS_LEN = sizeof(CHECK_CHARS) - 1;
static const unsigned CHECK_LEN = 3;

static const char HIDE_PREFIX[] = "#_";
static const size_t HIDE_PREFIX_LEN = sizeof(HIDE_PREFIX) - 1;

//-------------------------------------------------------------------------------------------------
// Split name at last dot, extension includes the dot.
static void splitName(const lstring& name, lstring& stem, lstring& extn) {
    size_t pos = name.rfind('.');
    stem = name.substr(0, pos);
    extn = (pos == std::string::npos) ? lstring() : name.substr(pos);
}

//-------------------------------------------------------------------------------------------------
void NameCipher::setKey(const lstring& key) {
    seed = CmdUtils::hashKey("name:" + key.toConstString());
}

//-------------------------------------------------------------------------------------------------
bool NameCipher::isHidden(const lstring& name) {
    return name.compare(0, HIDE_PREFIX_LEN, HIDE_PREFIX) == 0;
}

//-------------------------------------------------------------------------------------------------
lstring NameCipher::makeCheck(const lstring& stem) const {
    uint64_t value = CmdUtils::keyStreamWord(seed, CmdUtils::hashKey(stem));
    lstring check;
    for (unsigned idx = 0; idx < CHECK_LEN; idx++) {
        check += CHECK_CHARS[value % CHECK_CHARS_LEN];
        value /= CHECK_CHARS_LEN;
    }
    return check;
}

//-------------------------------------------------------------------------------------------------
lstring NameCipher::shiftChars(const lstring& stem, const lstring& check, bool hideIt) const {
    const uint64_t nameSeed = CmdUtils::keyStreamWord(seed, CmdUtils::hashKey(check));
    lstring out = stem;
    for (size_t idx = 0; idx < stem.length(); idx++) {
        const char* pos = (const char*)memchr(NAME_CHARS, stem[idx], NAME_CHARS_LEN);
        if (pos != NULL) {
            unsigned shift = (unsigned)(CmdUtils::keyStreamWord(nameSeed, idx) % NAME_CHARS_LEN);
            if (! hideIt)
                shift = NAME_CHARS_LEN - shift;
            out[idx] = NAME_CHARS[((unsigned)(pos - NAME_CHARS) + shift) % NAME_CHARS_LEN];
        }
    }
    return out;
}

//-------------------------------------------------------------------------------------------------
lstring NameCipher::hide(const lstring& name) const {
    lstring stem, extn;
    splitName(name, stem, extn);
    lstring check = makeCheck(stem);
    lstring out = HIDE_PREFIX;
    out += shiftChars(stem, check, true);
    out += check;
    out += extn;
    return out;
}

//-------------------------------------------------------------------------------------------------
bool NameCipher::unhide(const lstring& name, lstring& outName) const {
    lstring stem, extn;
    splitName(name, stem, extn);
    if (! isHidden(stem) || stem.length() < HIDE_PREFIX_LEN + CHECK_LEN)
        return false;

    lstring check = stem.substr(stem.length() - CHECK_LEN);
    stem = shiftChars(stem.substr(HIDE_PREFIX_LEN, stem.length() - HIDE_PREFIX_LEN - CHECK_LEN), check, false);
    if (makeCheck(stem) != check)
        return false;
    outName = stem;
    outName += extn;
    return true;
}

// ===========================================================================
bool CmdHideBase::begin(StringList& fileDirList) {
    nameCipher.setKey(keyStr);
    return true;
}

//-------------------------------------------------------------------------------------------------
// Rename matching files or directories which are not in exclude list.
size_t CmdHideBase::add(lstring& fullname, DIR_TYPES _dtype) {
    lstring name;
    DirUtil::getName(name, fullname);

    if (_dtype != dtype
            || name.empty()
            || ParseUtil::FileMatches(fullname, excludePathPatList, false)
            || ! ParseUtil::FileMatches(fullname, includePathPatList, true)
            || ParseUtil::FileMatches(name, excludeFilePatList, false)
            || ! ParseUtil::FileMatches(name, includeFilePatList, true)
            || NameCipher::isHidden(name) == hideIt) {
        return 0;
    }

    lstring newName;
    if (hideIt) {
        newName = nameCipher.hide(name);
    } else if (! nameCipher.unhide(name, newName)) {
        countError++;
        std::cerr << my_name << " failed on " << fullname << ", name was not hidden with this key" << std::endl;
        return 0;
    }

    lstring newPath = fullname.substr(0, fullname.length() - name.length()) + newName;
    if (DirUtil::fileExists(newPath)) {
        countError++;
        std::cerr << my_name << " failed on " << fullname << ", already exists " << newPath << std::endl;
        return 0;
    }
    if (! dryRun && rename(fullname, newPath) != 0) {
        countError++;
        std::cerr << my_name << " failed on " << fullname << ", unable to rename to " << newPath << std::endl;
        return 0;
    }
    if (showFile) {
        std::cout << "From: " << fullname << std::endl
            << "  to: " << newPath << std::endl;
    }
    return 1;
}
