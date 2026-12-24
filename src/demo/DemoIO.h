/*------------------------------------------------------------------------------
* Copyright (C) 2003-2006 Ben van Klinken and the CLucene Team
*
* Distributable under the terms of either the Apache License (Version 2.0) or
* the GNU Lesser General Public License, as specified in the COPYING file.
------------------------------------------------------------------------------*/
#ifndef _clucene_demo_DemoIO_
#define _clucene_demo_DemoIO_

#include "CLucene/StdHeader.h"
#include "CLucene/_clucene-config.h"
#include <string>
#include <vector>

namespace demo {

/** Put the console into UTF-8 output mode so Unicode text prints correctly. */
void initConsole();

/**
* Read one line from stdin as TCHAR (UTF-16) text, with the line terminator
* stripped. Works for interactive console input (Chinese/Unicode text typed
* directly) as well as redirected/piped input (decoded as UTF-8, falling back
* to the system ANSI code page).
* Returns false on end of input.
*/
bool readLineWide(TCHAR* buf, size_t cap);

/** Convert TCHAR text into the char* encoding expected by the CRT file APIs. */
std::string wideToNativePath(const TCHAR* path);

/** Read a text file and decode it to TCHAR (UTF-8, fallback ANSI code page). */
std::vector<TCHAR> readTextFileToWide(const char* path);

}

#endif
