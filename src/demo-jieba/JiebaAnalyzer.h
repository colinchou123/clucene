/*------------------------------------------------------------------------------
* Copyright (C) 2003-2006 Ben van Klinken and the CLucene Team
*
* Distributable under the terms of either the Apache License (Version 2.0) or
* the GNU Lesser General Public License, as specified in the COPYING file.
------------------------------------------------------------------------------*/
#ifndef _clucene_demo_jieba_JiebaAnalyzer_
#define _clucene_demo_jieba_JiebaAnalyzer_

#include "CLucene/StdHeader.h"
#include "CLucene/_clucene-config.h"
#include "CLucene/analysis/AnalysisHeader.h"

namespace cppjieba {
class Jieba;
}

/**
* CLucene Analyzer backed by cppjieba. Text is segmented with cppjieba
* (CutForSearch) and each word becomes a token.
*/
class JiebaAnalyzer : public CL_NS(analysis)::Analyzer {
public:
	explicit JiebaAnalyzer(cppjieba::Jieba* jieba);
	virtual ~JiebaAnalyzer();

	CL_NS(analysis)::TokenStream* tokenStream(const TCHAR* fieldName, CL_NS(util)::Reader* reader);

private:
	cppjieba::Jieba* jieba_;
};

#endif
