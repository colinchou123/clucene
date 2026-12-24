/*------------------------------------------------------------------------------
* Copyright (C) 2003-2006 Ben van Klinken and the CLucene Team
*
* Distributable under the terms of either the Apache License (Version 2.0) or
* the GNU Lesser General Public License, as specified in the COPYING file.
------------------------------------------------------------------------------*/
#include "CLucene/StdHeader.h"
#include "CLucene/_clucene-config.h"
#include "CLucene/util/CLStreams.h"
#include "CLucene/config/repl_tchar.h"
#include "CLucene/config/repl_wchar.h"
#include "JiebaAnalyzer.h"

#include "cppjieba/Jieba.hpp"

#include <string>
#include <vector>

using namespace lucene::analysis;
using namespace lucene::util;

namespace {

struct TokenEntry {
	std::basic_string<TCHAR> text;
	int32_t start;
	int32_t end;
};

class JiebaTokenizer : public Tokenizer {
public:
	JiebaTokenizer(cppjieba::Jieba* jieba, Reader* in)
		: Tokenizer(in), pos_(0) {
		// Read the whole input into a TCHAR string.
		std::basic_string<TCHAR> content;
		const TCHAR* buf = NULL;
		int32_t n;
		while ( (n = in->read(buf, 1, LUCENE_IO_BUFFER_SIZE)) > 0 )
			content.append(buf, (size_t)n);

		if ( jieba == NULL || content.empty() )
			return;

		// cppjieba works on UTF-8 byte strings.
		std::string utf8 = lucene_wcstoutf8string(content.c_str(), content.size());

		std::vector<cppjieba::Word> words;
		jieba->CutForSearch(utf8, words, true);

		for ( size_t i = 0; i < words.size(); i++ ){
			std::basic_string<TCHAR> tokenText;
			const char* p = words[i].word.c_str();
			while ( *p != 0 ){
				wchar_t wc = 0;
				size_t r = lucene_utf8towc(wc, p);
				if ( r == 0 )
					break;
				tokenText.push_back((TCHAR)wc);
				p += r;
			}
			if ( tokenText.empty() )
				continue;

			// Skip punctuation / whitespace tokens.
			TCHAR first = tokenText[0];
			if ( !(_istalpha(first) || _istdigit(first)) )
				continue;

			// Normalize case (ASCII and Latin letters).
			for ( size_t j = 0; j < tokenText.size(); j++ )
				tokenText[j] = _totlower(tokenText[j]);

			TokenEntry entry;
			entry.text = tokenText;
			entry.start = (int32_t)words[i].unicode_offset;
			entry.end = (int32_t)(words[i].unicode_offset + words[i].unicode_length);
			if ( entry.end < entry.start )
				entry.end = entry.start;
			tokens_.push_back(entry);
		}
	}

	virtual ~JiebaTokenizer() {
	}

	Token* next(Token* token) {
		if ( pos_ >= tokens_.size() )
			return NULL;
		const TokenEntry& entry = tokens_[pos_++];
		token->set(entry.text.c_str(), entry.start, entry.end, _T("word"));
		return token;
	}

private:
	std::vector<TokenEntry> tokens_;
	size_t pos_;
};

}

JiebaAnalyzer::JiebaAnalyzer(cppjieba::Jieba* jieba)
	: jieba_(jieba) {
}

JiebaAnalyzer::~JiebaAnalyzer() {
}

TokenStream* JiebaAnalyzer::tokenStream(const TCHAR* /*fieldName*/, Reader* reader) {
	return _CLNEW JiebaTokenizer(jieba_, reader);
}
