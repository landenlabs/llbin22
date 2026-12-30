//-------------------------------------------------------------------------------------------------
//
//  llbin22      may-2021       Dennis Lang
//
//  Manipulate binary files (encrypt/decript)
//
//  TODO -
//   1. Add option to output hash / md5 per file (just first block and/or entire file)
//   2. Encrpt/Decrpt - expand extension mapping to define how many blocks to hash,
//      for text files (.txt, .cpp, .hpp, .c, .h) etc  hash entire file,
//      for zip do front and back.
//-------------------------------------------------------------------------------------------------
//
// Author: Dennis Lang - 2026
// https://landenlabs.com/
//
// This file is part of llbin22 project.
//
// ----- TODO -----
//   Add -force to overwrite readonly
//   Add -any to encode any file extension
//   Add class for each extension, to determine length of encoding
//   Add rename only
//   Add option to change mask/encoding
//   Add password to decode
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

// 4291 - No matching operator delete found
#pragma warning( disable : 4291 )
#define _CRT_SECURE_NO_WARNINGS
#define VERSION "v6.05.25"

// Project files
#include "ll_stdhdr.hpp"
#include "commands.hpp"
#include "cmdcrypt.hpp"
#include "cmdhide.hpp"
#include "cmdutils.hpp"
#include "parseutil.hpp"
#include "directory.hpp"

#include <stdio.h>
#include <ctype.h>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <map>
#include <algorithm>
#include <regex>
#include <exception>


using namespace std;

//-------------------------------------------------------------------------------------------------
// Recurse over directories, locate files.
static size_t InspectFiles(Command& command,  lstring& dirname, unsigned depth) {
    static std::vector<size_t> counts(10, 0);

    if (Command::abortFlag) {
        return 0;
    }

    Directory_files directory(dirname);
    lstring fullname;

    size_t fileCount = 0;

    struct stat filestat;
    try {
        if (stat(dirname, &filestat) == 0 && S_ISREG(filestat.st_mode)) {
            fileCount += command.add(dirname, IS_FILE);
            return fileCount;
        }
    } catch (exception ex) {
        // Probably a pattern, let directory scan do its magic.
    }

    while (! Command::abortFlag && directory.more())  {
        directory.fullName(fullname);

        if (directory.is_directory()) {
            counts[depth + 1] = 0;
            fileCount += command.add(fullname, IS_DIR_BEG); // add directory, fullname may change
            fileCount += InspectFiles(command, fullname, depth + 1);
            fileCount += command.add(fullname, IS_DIR_END); // add directory.
        } else if (fullname.length() > 0) {
            fileCount += command.add(fullname, IS_FILE);
        }

        if (fileCount >= counts[depth] + 10) {
            counts[depth] = fileCount;
            std::cerr << "\r ";
            for (unsigned idx = 0; idx <= depth; idx++)
                std::cerr << counts[idx] << " ";
            std::cerr << " " << dirname << "      ";
        }
    }

    return fileCount;
}

//-------------------------------------------------------------------------------------------------
void showHelp(char* name) {
    const char* helpMsg =  "  Dennis Lang " VERSION " (landenlabs.com) " __DATE__   "\n"
        "\nDes: 'Manipulate Binary Files\n"
        "Use: llbin22 [options] directories...   or  files\n"
        "\n"
        " Options (only first unique characters required, options can be repeated): \n"
        "\n"
        "   -_y_encrypt                   ; Encrypt and rename file foo.ext to foo-e.b22 \n"
        "   -_y_decrypt                   ; Decrypt and rename file foo-e.b22 foo.ext \n"
        "\n"
        "   -_y_hide  or -_y_hideFile        ; Hide (obfuscate) file names \n"
        "   -_y_unhide or -_y_unhideFile     ; Reverse obfuscated file names \n"
        "   -_y_hideDir                   ; Hide (obfuscate) directory names \n"
        "   -_y_unhideDir                 ; Reverse obfuscated directory names \n"
        "      Use -_y_hide with -_y_encrypt, or -_y_unhide with -_y_decrypt, to do both \n"
        "\n"
        "   -_y_includeFile=<filePattern> ; Include files by regex match \n"
        "   -_y_excludeFile=<filePattern> ; Exclude files by regex match \n"
        "   -_y_IncludePath=<pathPattern> ; Include path by regex match \n"
        "   -_y_ExcludePath=<pathPattern> ; Exclude path by regex match \n"
        "   -_y_verbose \n"
        "   -_y_norun \n"
        "\n"
        " Optional:\n"
        "   -_y_key=<crypt_key>       ; Any text, for encrypt, decrypt, hide and unhide \n"
        "                         ;  Decrypt and unhide need same key \n"
        "                         ;  Wrong key is only detected if name is hidden \n"
        "   -_y_ext=<extension>       ; Use with -_y_encrypt, -_y_decrypt to replace .b22 \n"
        "                         ;  Decrypt needs same extension \n"
        "\n"
        " Example: \n"
        "   llbin22 -_y_inc=a*.png -_y_inc=*.jpg -_y_ex=foo.jpg -_y_key=123456 -_y_encrypt dir1/subdir dir2 \n"
        "   llbin22 -_y_inc=a*.aax -_y_inc=b*.aax -_y_ex=foo.* -_y_encrypt dir1/subdir dir2/subdir dir3/subdir \n"
        "   llbin22 -_y_key='hello World' -_y_encrypt -_y_hide *.mp4 \n"
        "   llbin22 -_y_key='hello World' -_y_decrypt -_y_unhide *.b22 \n"
        "   llbin22 -_y_key=secret -_y_ext=.xyz -_y_encrypt dir1 \n"
        "   llbin22 -_y_key=secret -_y_ext=.xyz -_y_decrypt dir1 \n"
        "   llbin22 -_y_inc=*b22 -_y_decryp dir1/subdir dir2/subdir dir3/subdir \n"
        "\n"
        "\n";
    std::cerr << Colors::colorize("\n_W_") << name << Colors::colorize(helpMsg);
}

//-------------------------------------------------------------------------------------------------
// Normalize encrypted file extension, leading dot is optional. Return false if not usable.
static bool setExtension(lstring& extension, const lstring& value) {
    lstring ext = value;
    if (! ext.empty() && ext[0] == '.')
        ext.erase(0, 1);
    // Must be a single extension, decrypt removes only the last one.
    if (ext.empty() || ext.find_first_of("./\\:*?\"<>| ") != std::string::npos)
        return false;
    extension = ".";
    extension += ext;
    return true;
}

//-------------------------------------------------------------------------------------------------
int main(int argc, char* argv[]) {
    ParseUtil   parser;
    CmdEncrypt  encryptFile;
    CmdDecrypt  decryptFile;

    CmdHide     hideDir(IS_DIR_END);
    CmdUnhide   unhideDir(IS_DIR_END);
    CmdHide     hideFile(IS_FILE);
    CmdUnhide   unhideFile(IS_FILE);

    BinNone     doNothing;

    Command*    commandPtr = &doNothing;    // holds options, shared with actions after parsing
    bool        doEncrypt = false, doDecrypt = false;
    bool        doHideFile = false, doUnhideFile = false;
    bool        doHideDir = false, doUnhideDir = false;
    StringList  fileDirList;


    if (argc == 1)  {
        showHelp(argv[0]);
    } else {
        Command::init();

        bool doParseCmds = true;
        string endCmds = "--";
        for (int argn = 1; argn < argc; argn++) {
            if (doParseCmds && endCmds == argv[argn]) {
                doParseCmds = false;    // "--" ends options, remaining args are files/dirs
                continue;
            }
            if (*argv[argn] == '-' && doParseCmds) {
                lstring argStr(argv[argn]);
                Split cmdValue(argStr, "=", 2);
                if (cmdValue.size() == 2) {
                    lstring cmd = cmdValue[0];
                    lstring value = cmdValue[1];
                    
                    if (cmd.length() > 2 && cmd[0] == '-' && cmd[1] == '-')
                        cmd.erase(0, 1);   // allow -- prefix on commands
                    
                    const char* cmdName = cmd + 1;
                    switch (cmd[(unsigned)1]) {
                    case 's':   // -separator="blah"
                        if (parser.validOption("separator", cmdName)) {
                            commandPtr->separator = ParseUtil::convertSpecialChar(value);
                        }
                        break;
                    case 'e':   // -excludeFile=<patFile>
                        // Require "ext", shorter -e= and -ex= are excludeFile
                        if (strlen(cmdName) >= 3 && parser.validOption("extension", cmdName, false))  {
                            if (! setExtension(commandPtr->extension, value)) {
                                std::cerr << "Invalid extension '" << value << "', use a single extension such as -ext=.b22\n";
                                parser.optionErrCnt++;
                            }
                        }  else  {
                            parser.validPattern(commandPtr->excludeFilePatList, value, "excludeFile", cmdName);
                        }
                        break;
                    case 'E':   // -ExcludeDir=<patPath>
                        parser.validPattern(commandPtr->excludePathPatList, value, "ExcludeDir", cmdName);
                        break;
                    case 'i':   // -includeFile=<patFile>
                        parser.validPattern(commandPtr->includeFilePatList, value, "includeFile", cmdName);
                        break;
                    case 'I':   // -IncludeDir=<patPath>
                        parser.validPattern(commandPtr->includePathPatList, value, "includeDir", cmdName);
                        break;
                    case 'k':   // encrypt/decrypt or hide/unhide key
                        if (parser.validOption("key", cmdName))  {
                            if (value.empty()) {
                                std::cerr << "Empty -key= not allowed\n";
                                parser.optionErrCnt++;
                            }
                            commandPtr->keyStr = value;
                        }
                        break;
                    default:
                        parser.showUnknown(argStr);
                        break;
                    }
                } else {
                    const char* cmdName = argStr + 1;
                    if (argStr.length() > 2 && *cmdName == '-')
                        cmdName++;  // allow -- prefix on commands
                    switch (*cmdName) {
                    case 'd': //
                        if (parser.validOption("decrypt", cmdName)) {
                            doDecrypt = true;
                        }
                        break;
                    case 'e': //
                        if (parser.validOption("encrypt", cmdName)) {
                            doEncrypt = true;
                        }
                        break;
                    case 'h':
                        if (parser.validOption("help", cmdName, false)) {
                            showHelp(argv[0]);
                        } else  if (parser.validOption("hidefile", cmdName, false)) {
                            doHideFile = true;      // includes -hide
                        } else  if (parser.validOption("hidedir", cmdName)) {
                            doHideDir = true;
                        }
                        break;
                    case 'n':
                        if (parser.validOption("norun", cmdName)) {
                            commandPtr->dryRun = true;
                        }
                        break;
                    case 'u':
                        if (parser.validOption("unhidefile", cmdName, false)) {
                            doUnhideFile = true;    // includes -unhide
                        } else  if (parser.validOption("unhidedir", cmdName)) {
                            doUnhideDir = true;
                        }
                        break;
                    case 'v':
                        commandPtr->verbose = true;
                        commandPtr->showFile = true;
                        break;
                    case '?':
                        showHelp(argv[0]);
                        break;
                    default:
                        parser.showUnknown(argStr);
                    }
                }
            } else {
                // Store file directories
                fileDirList.push_back(argv[argn]);
            }
        }
        
        if ((doEncrypt || doHideFile || doHideDir) && (doDecrypt || doUnhideFile || doUnhideDir)) {
            std::cerr << "Cannot mix -encrypt or -hide with -decrypt or -unhide\n";
            parser.optionErrCnt++;
        }

        // File content and file name are changed together, directory names in a second pass.
        std::vector<Command*> actions;
        if (doEncrypt) {
            encryptFile.hideNames = doHideFile;
            actions.push_back(&encryptFile);
        } else if (doDecrypt) {
            decryptFile.hideNames = doUnhideFile;
            actions.push_back(&decryptFile);
        } else if (doHideFile) {
            actions.push_back(&hideFile);
        } else if (doUnhideFile) {
            actions.push_back(&unhideFile);
        }
        if (doHideDir) {
            actions.push_back(&hideDir);
        } else if (doUnhideDir) {
            actions.push_back(&unhideDir);
        }
        for (Command* action : actions)
            action->share(doNothing);
        if (actions.empty())
            actions.push_back(&doNothing);

        if (! doNothing.begin(fileDirList)) {
            // No files or directories
        } else if (parser.patternErrCnt == 0 && parser.optionErrCnt == 0) {
            time_t startT;
            lstring outTmStr;
            std::cerr << Colors::colorize("\n_G_ +Start ") << ParseUtil::fmtDateTime(outTmStr, startT) << Colors::colorize("_X_\n");

            if (fileDirList.size() == 1 && fileDirList[0] == "-") {
                fileDirList.clear();
                lstring filePath;
                while (std::getline(std::cin, filePath))
                    fileDirList.push_back(filePath);
            }

            // First pass renames files, so get list for directory pass before starting.
            StringList dirList;
            for (const lstring& filePath : fileDirList) {
                struct stat info;
                if (stat(filePath, &info) != 0 || ! S_ISREG(info.st_mode))
                    dirList.push_back(filePath);
            }

            for (Command* action : actions) {
                bool dirPass = (action == &hideDir || action == &unhideDir);
                StringList& pathList = dirPass ? dirList : fileDirList;
                if (action->begin(pathList)) {
                    for (lstring& filePath : pathList)  {
                        size_t filesChecked = InspectFiles(*action, filePath, 0);
                        std::cerr << "\n  Files Checked=" << filesChecked << std::endl;
                    }
                    action->end();      // waits for threads
                }
            }

            time_t endT;
            ParseUtil::fmtDateTime(outTmStr, endT);
            std::cerr << Colors::colorize("_G_ +End ")
                << outTmStr
                << ", Elapsed "
                << std::difftime(endT, startT)
                << Colors::colorize(" (sec)_X_\n");
        }

        std::cerr << std::endl;
    }

    return 0;
}
