//-------------------------------------------------------------------------------------------------
//
// File: cmdcrypt.hpp   Author: Dennis Lang   Desc: Encrypt files.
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
#include "cmdhide.hpp"

#include <set>
#include <cstdint>
#include <mutex>

// Optional to enabled threaded encrypt/decriptions
#include "threadjob.hpp"

// Threads Enc   Dec
//   5      75    78
//   2      52    88
//   2      79    74
//   2      47    69
//   0      54    92

class CmdCryptBase : public Command {
protected:
    bool isEncrypt;
    bool hasKey = false;
    uint64_t keySeed = 0;   // hash of keyStr, set in begin()
    NameCipher nameCipher;
    std::mutex lock;        // jobs run in threads

    // XOR block with the fixed masks and, if -key was given, a key derived stream.
    // XOR is its own inverse, so this both encrypts and decrypts.
    void maskBlock(Byte* block, size_t gotLen, size_t fileOffset, uint64_t fileSeed) const;

    // Vary key stream by file size, which is the same before and after encryption.
    uint64_t getFileSeed(size_t fileLen) const;

    bool cryptData(const lstring& fullname, bool doAll) const;
    void failed(const lstring& fullname, const char* why);

    // Get new name and what to do with the data, return false if file should be left alone.
    virtual bool makeNewName(const lstring& fullname, const lstring& name, lstring& newName, bool& doCrypt, bool& doAll) = 0;
    virtual bool allOfFile(const lstring& name) = 0;

public:
    bool hideNames = false;     // also hide (encrypt) or unhide (decrypt) file names

    CmdCryptBase(const char* name, bool _isEncrypt) : Command(name), isEncrypt(_isEncrypt) {}

    virtual bool begin(StringList& fileDirList);
    virtual size_t add( lstring& file, DIR_TYPES dtype);
    virtual void doJob(const lstring& fullname, bool allOfFile);
    virtual bool end();
};


class CmdDecrypt : public CmdCryptBase {
protected:
    virtual bool makeNewName(const lstring& fullname, const lstring& name, lstring& newName, bool& doCrypt, bool& doAll);
    virtual bool allOfFile(const lstring& name);

public:
    CmdDecrypt() : CmdCryptBase("decrypt", false)  { }
};


class CmdEncrypt : public CmdCryptBase {
    std::map<std::string, unsigned int> ignoredExtn;

protected:
    virtual bool makeNewName(const lstring& fullname, const lstring& name, lstring& newName, bool& doCrypt, bool& doAll);
    virtual bool allOfFile(const lstring& name);

public:
    CmdEncrypt() : CmdCryptBase("encrypt", true) { }
    virtual bool end();
};
