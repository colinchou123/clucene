/*------------------------------------------------------------------------------
* Copyright (C) 2003-2006 Ben van Klinken and the CLucene Team
*
* Distributable under the terms of either the Apache License (Version 2.0) or
* the GNU Lesser General Public License, as specified in the COPYING file.
------------------------------------------------------------------------------*/
#include <stdio.h>

#include <string>
#include <vector>

#include "CLucene/StdHeader.h"
#include "CLucene/_clucene-config.h"
#include "CLucene.h"
#include "CLucene/config/repl_tchar.h"
#include "CLucene/config/repl_wchar.h"
#include "CLucene/util/CLStreams.h"
#include "CLucene/util/Misc.h"
#include "DemoIO.h"
#include "JiebaAnalyzer.h"

#include "cppjieba/Jieba.hpp"

using namespace lucene::analysis;
using namespace lucene::util;

namespace {

std::string dictPath(const char* name) {
	std::string dir = CPPJIEBA_DICT_DIR;
	if ( !dir.empty() && dir[dir.size() - 1] != '/' && dir[dir.size() - 1] != '\\' )
		dir += '/';
	return dir + name;
}

}

int main(int32_t argc, char** argv) {
	(void)argc;
	(void)argv;

	demo::initConsole();

	try {
		cppjieba::Jieba jieba(
			dictPath("jieba.dict.utf8"),
			dictPath("hmm_model.utf8"),
			dictPath("user.dict.utf8"),
			dictPath("idf.utf8"),
			dictPath("stop_words.utf8"));

		JiebaAnalyzer analyzer(&jieba);
		TCHAR line[1024];

		while (true) {
			printf("Enter text to tokenize (empty line to quit): ");
			if (!demo::readLineWide(line, 1024))
				break;
			if (_tcslen(line) == 0)
				break;

			StringReader reader(line);
			TokenStream* stream = analyzer.tokenStream(_T("contents"), &reader);
			Token token;
			int32_t index = 0;

			while (stream->next(&token)) {
				// Copy the token text so it is guaranteed to be null-terminated
				// for printing.
				size_t len = token.termLength();
				std::vector<TCHAR> text(len + 1, 0);
				if (len > 0)
					_tcsncpy(&text[0], token.termBuffer(), len);
				text[len] = 0;

				_tprintf(_T("[%d] \"%s\" start=%d end=%d type=%s\n"),
					index,
					&text[0],
					token.startOffset(),
					token.endOffset(),
					token.type() ? token.type() : _T(""));
				index++;
			}

			_tprintf(_T("Total tokens: %d\n\n"), index);

			stream->close();
			_CLDELETE(stream);
		}
	} catch (CLuceneError& err) {
		printf("Error: %s\n", err.what());
	} catch (std::exception& err) {
		printf("Error: %s\n", err.what());
	} catch (...) {
		printf("Unknown error\n");
	}

	_lucene_shutdown();
	return 0;
}
