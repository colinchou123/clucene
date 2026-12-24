/*------------------------------------------------------------------------------
* Copyright (C) 2003-2006 Ben van Klinken and the CLucene Team
*
* Distributable under the terms of either the Apache License (Version 2.0) or
* the GNU Lesser General Public License, as specified in the COPYING file.
------------------------------------------------------------------------------*/
#include "CLucene/StdHeader.h"
#include "CLucene/_clucene-config.h"
#include "DemoIO.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
# ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
# endif
# ifndef NOMINMAX
#  define NOMINMAX
# endif
# include <windows.h>
# include <io.h>
#endif

namespace demo {

void initConsole(){
#ifdef _WIN32
	//The demo prints UTF-8 (see lucene_vfnwprintf); make the console understand it.
	if ( _isatty(_fileno(stdout)) ){
		SetConsoleOutputCP(CP_UTF8);
	}
#endif
}

/*
* Decode bytes into UTF-16. On Windows UTF-8 is tried first (with strict
* validation) and the system ANSI code page (e.g. GBK) is used as fallback,
* so both UTF-8 and legacy GBK input are accepted.
*/
static std::basic_string<TCHAR> decodeBytes(const char* data, size_t len){
#ifndef _WIN32
	std::basic_string<TCHAR> out;
	size_t i = 0;
	while ( i < len ){
		wchar_t wc = 0;
		size_t r = lucene_utf8towc(wc, data + i);
		if ( r == 0 ){
			wc = (wchar_t)(unsigned char)data[i];
			r = 1;
		}
		out.push_back((TCHAR)wc);
		i += r;
	}
	return out;
#else
	if ( len == 0 )
		return std::basic_string<TCHAR>();
	if ( len > (size_t)INT_MAX )
		len = (size_t)INT_MAX;
	int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, data, (int)len, NULL, 0);
	UINT cp = CP_UTF8;
	DWORD flags = MB_ERR_INVALID_CHARS;
	if ( n <= 0 ){
		cp = CP_ACP;
		flags = 0;
		n = MultiByteToWideChar(cp, flags, data, (int)len, NULL, 0);
	}
	if ( n <= 0 )
		return std::basic_string<TCHAR>();
	std::basic_string<TCHAR> out((size_t)n, (TCHAR)0);
	MultiByteToWideChar(cp, flags, data, (int)len, &out[0], n);
	return out;
#endif
}

bool readLineWide(TCHAR* buf, size_t cap){
	if ( buf == NULL || cap == 0 )
		return false;
	buf[0] = 0;
	fflush(stdout);

#ifdef _WIN32
	HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
	DWORD mode = 0;
	if ( hIn != INVALID_HANDLE_VALUE && GetConsoleMode(hIn, &mode) ){
		//Interactive console: read UTF-16 directly, independent of the code page.
		std::basic_string<TCHAR> acc;
		while (true){
			TCHAR tmp[512];
			DWORD nread = 0;
			if ( !ReadConsoleW(hIn, tmp, (DWORD)(sizeof(tmp)/sizeof(tmp[0])), &nread, NULL) || nread == 0 ){
				if ( acc.empty() )
					return false;
				break;
			}
			acc.append(tmp, (size_t)nread);
			if ( acc.find_first_of(_T("\r\n")) != std::basic_string<TCHAR>::npos )
				break;
		}
		size_t e = acc.find_first_of(_T("\r\n"));
		if ( e != std::basic_string<TCHAR>::npos )
			acc.erase(e);
		size_t n = acc.size() < cap - 1 ? acc.size() : cap - 1;
		_tcsncpy(buf, acc.c_str(), n);
		buf[n] = 0;
		return true;
	}
#endif
	//Redirected/piped input: read a byte line and decode it.
	std::string line;
	int c;
	while ( (c = fgetc(stdin)) != EOF && c != '\n' )
		line.push_back((char)c);
	if ( c == EOF && line.empty() )
		return false;
	if ( !line.empty() && line[line.size()-1] == '\r' )
		line.erase(line.size()-1);
	std::basic_string<TCHAR> ws = decodeBytes(line.data(), line.size());
	size_t n = ws.size() < cap - 1 ? ws.size() : cap - 1;
	_tcsncpy(buf, ws.c_str(), n);
	buf[n] = 0;
	return true;
}

std::string wideToNativePath(const TCHAR* path){
	if ( path == NULL )
		return std::string();
#ifdef _WIN32
	int n = WideCharToMultiByte(CP_ACP, 0, path, -1, NULL, 0, NULL, NULL);
	if ( n <= 1 )
		return std::string();
	std::string out((size_t)(n - 1), '\0');
	WideCharToMultiByte(CP_ACP, 0, path, -1, &out[0], n, NULL, NULL);
	return out;
#else
	return lucene_wcstoutf8string(path, wcslen(path));
#endif
}

std::vector<TCHAR> readTextFileToWide(const char* path){
	std::vector<TCHAR> result;
	FILE* fh = fopen(path, "rb");
	if ( fh == NULL ){
		result.push_back(0);
		return result;
	}
	std::string data;
	char buf[4096];
	size_t r;
	while ( (r = fread(buf, 1, sizeof(buf), fh)) > 0 )
		data.append(buf, r);
	fclose(fh);

	size_t off = 0;
	if ( data.size() >= 3 &&
		(unsigned char)data[0] == 0xEF &&
		(unsigned char)data[1] == 0xBB &&
		(unsigned char)data[2] == 0xBF )
		off = 3; //skip UTF-8 BOM

	std::basic_string<TCHAR> ws = decodeBytes(data.data() + off, data.size() - off);
	result.assign(ws.begin(), ws.end());
	result.push_back(0);
	return result;
}

}
