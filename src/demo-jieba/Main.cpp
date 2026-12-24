/*------------------------------------------------------------------------------
* Copyright (C) 2003-2006 Ben van Klinken and the CLucene Team
*
* Distributable under the terms of either the Apache License (Version 2.0) or
* the GNU Lesser General Public License, as specified in the COPYING file.
------------------------------------------------------------------------------*/
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "CLucene/StdHeader.h"
#include "CLucene/_clucene-config.h"
#include "CLucene.h"
#include "CLucene/config/repl_tchar.h"
#include "CLucene/config/repl_wchar.h"
#include "CLucene/util/Misc.h"
#include "DemoIO.h"
#include "JiebaAnalyzer.h"

#include "cppjieba/Jieba.hpp"

using namespace lucene::analysis;
using namespace lucene::document;
using namespace lucene::index;
using namespace lucene::queryParser;
using namespace lucene::search;
using namespace lucene::util;

namespace {

std::string dictPath(const char* name) {
	std::string dir = CPPJIEBA_DICT_DIR;
	if ( !dir.empty() && dir[dir.size() - 1] != '/' && dir[dir.size() - 1] != '\\' )
		dir += '/';
	return dir + name;
}

void indexFiles(cppjieba::Jieba& jieba, const char* directory, const char* target) {
	JiebaAnalyzer analyzer(&jieba);

	IndexWriter* writer = _CLNEW IndexWriter(target, &analyzer, true);
	writer->setMaxFieldLength(0x7FFFFFFFL);
	writer->setUseCompoundFile(false);

	std::vector<std::string> files;
	Misc::listFiles(directory, files, true);
	std::sort(files.begin(), files.end());

	std::vector<TCHAR> pathWide;
	Document doc;
	uint64_t startTime = Misc::currentTimeMillis();
	int32_t count = 0;

	for ( size_t i = 0; i < files.size(); i++ ){
		const char* path = files[i].c_str();
		TCHAR wpath[CL_MAX_DIR];
		STRCPY_AtoT(wpath, path, CL_MAX_DIR);
		_tprintf(_T("adding file %d: %s\n"), ++count, wpath);

		doc.clear();

		TCHAR tf[CL_MAX_DIR];
		STRCPY_AtoT(tf, path, CL_MAX_DIR);
		doc.add(*_CLNEW Field(_T("path"), tf, Field::STORE_YES | Field::INDEX_UNTOKENIZED));

		pathWide = demo::readTextFileToWide(path);
		if ( !pathWide.empty() )
			doc.add(*_CLNEW Field(_T("contents"), &pathWide[0], Field::STORE_YES | Field::INDEX_TOKENIZED));

		writer->addDocument(&doc);
	}

	writer->setUseCompoundFile(true);
	writer->optimize();
	writer->close();
	_CLLDELETE(writer);

	printf("Indexing took: %d ms.\n\n", (int32_t)(Misc::currentTimeMillis() - startTime));
}

void printStats(const char* directory) {
	IndexReader* reader = IndexReader::open(directory);
	printf("Statistics for %s\n", directory);
	printf("==================================\n");
	printf("Max Docs: %d\n", reader->maxDoc());
	printf("Num Docs: %d\n", reader->numDocs());
	TermEnum* te = reader->terms();
	int32_t nterms = 0;
	while ( te->next() )
		nterms++;
	printf("Term count: %d\n\n", nterms);
	_CLLDELETE(te);
	reader->close();
	_CLLDELETE(reader);
}

void searchFiles(cppjieba::Jieba& jieba, const char* directory) {
	JiebaAnalyzer analyzer(&jieba);
	TCHAR line[1024];

	IndexReader* reader = IndexReader::open(directory);
	while ( true ){
		printf("Enter query string: ");
		if ( !demo::readLineWide(line, 1024) )
			break;
		if ( _tcslen(line) == 0 )
			break;

		// Show how cppjieba segments the query.
		std::string queryUtf8 = lucene_wcstoutf8string(line, _tcslen(line));
		std::vector<std::string> words;
		jieba.CutForSearch(queryUtf8, words, true);
		std::string joined;
		for ( size_t i = 0; i < words.size(); i++ ){
			if ( i > 0 )
				joined += "/";
			joined += words[i];
		}
		printf("Jieba cut: %s\n", joined.c_str());

		IndexReader* newReader = reader->reopen();
		if ( newReader != reader ){
			_CLLDELETE(reader);
			reader = newReader;
		}
		IndexSearcher searcher(reader);

		Query* query = QueryParser::parse(line, _T("contents"), &analyzer);
		TCHAR* queryString = query->toString(_T("contents"));
		_tprintf(_T("Searching for: %s\n\n"), queryString);
		_CLDELETE_LCARRAY(queryString);

		uint64_t startTime = Misc::currentTimeMillis();
		Hits* hits = searcher.search(query);
		uint32_t searchTime = (int32_t)(Misc::currentTimeMillis() - startTime);

		for ( size_t i = 0; i < hits->length(); i++ ){
			Document* doc = &hits->doc(i);
			_tprintf(_T("%d. %s - %f\n"), (int)i, doc->get(_T("path")), hits->score(i));
		}

		printf("\nSearch took: %d ms.\n\n", searchTime);

		_CLLDELETE(hits);
		_CLLDELETE(query);
		searcher.close();
	}
	reader->close();
	_CLLDELETE(reader);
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

		printf("Location of text files to be indexed: ");
		TCHAR wfiles[512];
		if ( !demo::readLineWide(wfiles, 512) )
			return 1;

		printf("Location to store the clucene index: ");
		TCHAR wndx[512];
		if ( !demo::readLineWide(wndx, 512) )
			return 1;

		std::string files = demo::wideToNativePath(wfiles);
		std::string ndx = demo::wideToNativePath(wndx);

		indexFiles(jieba, files.c_str(), ndx.c_str());
		printStats(ndx.c_str());
		searchFiles(jieba, ndx.c_str());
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
