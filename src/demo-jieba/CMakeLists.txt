PROJECT(cl_demo_jieba)

INCLUDE (DefineOptions)
DEFINE_OPTIONS(EXTRA_OPTIONS EXTRA_LIBS)
ADD_DEFINITIONS(${EXTRA_OPTIONS})

SET(CMAKE_CXX_STANDARD 17)
SET(CMAKE_CXX_STANDARD_REQUIRED ON)

INCLUDE_DIRECTORIES( ${clucene-demo-jieba_SOURCE_DIR} )
INCLUDE_DIRECTORIES( ${clucene_SOURCE_DIR}/src/core )
INCLUDE_DIRECTORIES( ${clucene_SOURCE_DIR}/src/demo )

INCLUDE(FetchContent)
FetchContent_Declare(cppjieba
    GIT_REPOSITORY https://github.com/yanyiwu/cppjieba.git
    GIT_TAG v5.6.7
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR no-build
)
FetchContent_MakeAvailable(cppjieba)

INCLUDE_DIRECTORIES(
    ${cppjieba_SOURCE_DIR}/include
    ${cppjieba_SOURCE_DIR}/deps/limonp/include
)

ADD_EXECUTABLE(cl_demo_jieba EXCLUDE_FROM_ALL
./Main.cpp
./JiebaAnalyzer.cpp
../demo/DemoIO.cpp
)

TARGET_COMPILE_DEFINITIONS(cl_demo_jieba PRIVATE
    CPPJIEBA_DICT_DIR="${cppjieba_SOURCE_DIR}/dict"
)

TARGET_LINK_LIBRARIES(cl_demo_jieba clucene-core clucene-shared ${EXTRA_LIBS})

ADD_EXECUTABLE(cl_tokenize_jieba EXCLUDE_FROM_ALL
./TokenizeTest.cpp
./JiebaAnalyzer.cpp
../demo/DemoIO.cpp
)

TARGET_COMPILE_DEFINITIONS(cl_tokenize_jieba PRIVATE
    CPPJIEBA_DICT_DIR="${cppjieba_SOURCE_DIR}/dict"
)

TARGET_LINK_LIBRARIES(cl_tokenize_jieba clucene-core clucene-shared ${EXTRA_LIBS})
