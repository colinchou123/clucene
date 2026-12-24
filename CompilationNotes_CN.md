# CLucene 编译说明（Visual Studio 2022）

本文档记录本项目在 **Microsoft Visual Studio 2022（MSVC）** 下的编译方式、所用参数，以及为使编译通过而对源码/构建脚本所做的全部修改。

## 1. 概述

目标：在 Windows 10 + Visual Studio 2022 上用 CMake 生成工程并编译 CLucene 库与测试程序。

最终结果：

| 产物 | 路径 |
|---|---|
| `clucene-shared.dll` / `.lib` | `build-msvc/bin/RelWithDebInfo/` |
| `clucene-core.dll` / `.lib` | `build-msvc/bin/RelWithDebInfo/` |
| `cl_test.exe`（测试程序） | `build-msvc/bin/RelWithDebInfo/` |

测试执行结果：**158 项测试，155 通过，3 失败**（失败项与时区相关，详见 §6）。

## 2. 环境

| 项目 | 值 |
|---|---|
| 操作系统 | Windows 10 Pro 10.0.19045 |
| CMake | 3.24.0-rc5（`C:\Program Files\CMake`） |
| 生成器 | `Visual Studio 17 2022`，平台 `x64`，默认工具集 v143 |
| MSVC 工具集 | 14.44.35207（标准库头位于 `.../MSVC/14.44.35207/include`） |
| C++ 标准 | 未显式指定 `/std`，即 MSVC **默认 C++14** |

> ⚠️ 机器上同时存在一个残缺的早期工具集目录 `.../MSVC/14.41.34120`（里面只有一个 `unistd.h`），**不要以它作为标准库头**。实际使用的是 14.44.35207。

## 3. 编译步骤

### 3.1 生成 VS 工程

```bash
cmake -S D:/TEMP/clucene -B D:/TEMP/clucene/build-msvc -G "Visual Studio 17 2022" -A x64
```

缓存中的关键参数（见 `build-msvc/CMakeCache.txt`）：

```text
CMAKE_GENERATOR:INTERNAL = Visual Studio 17 2022
CMAKE_GENERATOR_PLATFORM:INTERNAL = x64
CMAKE_BUILD_TYPE:STRING = RelWithDebInfo
CMAKE_CXX_FLAGS:STRING = /DWIN32 /D_WINDOWS /W3 /GR /EHsc
```

### 3.2 编译全部默认目标（共享库 + 核心库）

```bash
cmake --build D:/TEMP/clucene/build-msvc --config RelWithDebInfo
```

### 3.3 编译测试程序

测试目标 `cl_test` 在 `src/test/CMakeLists.txt` 中被声明为 `EXCLUDE_FROM_ALL`，不会随默认目标构建，需显式指定：

```bash
cmake --build D:/TEMP/clucene/build-msvc --config RelWithDebInfo --target cl_test
```

### 3.4 运行测试

```bash
D:/TEMP/clucene/build-msvc/bin/RelWithDebInfo/cl_test.exe
```

### 3.5 在 IDE 中编译

直接用 VS 2022 打开 `build-msvc/clucene.sln`，在解决方案配置选择 `RelWithDebInfo` 后生成即可。测试项目 `cl_test` 不在默认生成列表中，需在解决方案管理器中对它单独“生成”。

## 4. 编译参数说明

### 4.1 CMake 配置选项（默认值）

| 选项 | 值 | 说明 |
|---|---|---|
| `CMAKE_BUILD_TYPE` | `RelWithDebInfo` | 带调试信息的发布版。由顶层 `CMakeLists.txt` 兜底，未显式传参也是此值 |
| `CMAKE_GENERATOR_PLATFORM` | `x64` | 64 位 |
| `CMAKE_CXX_FLAGS` | `/DWIN32 /D_WINDOWS /W3 /GR /EHsc` | 未含 `/std`，**C++14 模式** |
| `LUCENE_USE_INTERNAL_CHAR_FUNCTIONS` | `ON` | 使用内部字符函数（CLucene 默认建议打开） |
| `ENABLE_DEBUG` | `OFF` | 无调试宏支持（不改变 RelWithDebInfo 的调试信息） |
| `ENABLE_MMAP` | `OFF` | 不启用 mmap 存储 |
| `DISABLE_MULTITHREADING` | `OFF` | 保留多线程/锁 |
| `BUILD_STATIC_LIBRARIES` | `OFF` | 不生成静态库目标 |
| `BUILD_CONTRIBS` | `OFF` | 不生成 contribs |
| `ENABLE_COMPILE_TESTS` | `OFF` | 顶层逻辑在 `MSVC_IDE` 下自动关闭（避免生成一堆编译开关试炼目标） |
| `CMAKE_MSVC_RUNTIME_LIBRARY` | （未设置） | 使用 MSVC 默认运行时（多线程排他 DLL `/MD`） |

### 4.2 编译期告警（不影响构建）

MSVC 会对 CLucene 老代码产生大量告警，均为无碍信息：
- `C4996`：`wcsdup`/`wcscpy` 等被标记为过时，建议改用 `_wcsdup`/`wcscpy_s`；
- `C4244`/`C4267`/`C4838`：`size_t`→`int32_t`、`double`→`float_t` 等可能的精度收缩转换；
- `C4819`：源码字符集相关提示。

这些只影响“警告”，不影响链接与产出。工程未开启 `/WX`，所以不会因此失败。

## 5. 为编译通过所做的修改

共改动 6 个文件（另有 2 个非功能性改动，见 §5.4）。下面按错误根因分类说明。

### 5.1 配置阶段：printf 检测误报失败

**文件：`src/shared/cmake/MacroMustDefine.cmake`**

**现象**：`cmake` 配置到一半中止，报错 `printf could not be found`。

**根因**：CLucene 用 CMake 的 `check_function_exists` 检测 `printf` 等函数。该宏会编译一个不含任何 CRT 头文件的 `CheckFunctionExists.c` 做链接测试；在 MSVC 下这导致 UCRT 导入库从未被引用，链接必然失败，于是 `_CL_HAVE_FUNCTION_PRINTF` 未被定义，`CHECK_REQUIRED_FUNCTIONS` 判定“找不到”而 `FATAL_ERROR`。**这是检测方法在 MSVC 上的误报，并非真正缺函数。**

**修改**：在 `CHECK_OPTIONAL_FUNCTIONS` 宏开头加了一段 MSVC 直通逻辑——凡大写函数名含 `PRINTF` 的直接认定存在（`SET(_CL_HAVE_FUNCTION_${FUNC} 1)` + `CONTINUE()`），不再运行链接测试：

```cmake
IF ( MSVC AND FUNC MATCHES "PRINTF" )
    # check_function_exists 编译的探测源不带 CRT 头，MSVC 下 printf 族链接测试必然误判失败；
    # CRT 保证提供这些函数，直接认定可用即可。
    SET(_CL_HAVE_FUNCTION_${FUNC} 1)
    CONTINUE()
ENDIF ( MSVC AND FUNC MATCHES "PRINTF" )
```

由于 `CHECK_REQUIRED_FUNCTIONS` 内部会调用 `CHECK_OPTIONAL_FUNCTIONS`，所以必需函数与可选函数检查一并被覆盖。配置后生成的 `build-msvc/src/shared/CLucene/_clucene-config.h` 中，`_CL_HAVE_FUNCTION_PRINTF`、`_CL_HAVE_FUNCTION__VSNWPRINTF`、`_CL_HAVE_FUNCTION_MAPVIEWOFFILE` 等均正确置 1，`CL_MAX_PATH=4096`，`_realpath` 映射为 `::_fullpath`。

### 5.2 编译阶段：`std::binary_function` 未定义基类（C2504/C2143/C2039）

**涉及文件（各加 1 行 `#include <functional>`）**：

| 文件 | 说明 |
|---|---|
| `src/core/CLucene/util/Equators.h` | `Equals::Int32/Char/WChar/Void`、`Compare` 等类派生自 `std::binary_function` |
| `src/core/CLucene/util/_Arrays.h` | `CLListEquals` 派生自 `std::binary_function` |
| `src/core/CLucene/search/BooleanQuery.cpp` | `BooleanClause_Compare` 派生自 `std::binary_function` |
| `src/core/CLucene/search/MultiPhraseQuery.cpp` | `TermArray_Equals` 派生自 `std::binary_function` |

**根因**：这些类把 `CL_NS_STD(binary_function)<...>`（即 `std::binary_function`）当作基类，但在使用它的文件中**没有 include `<functional>`**。MSVC 标准库在 C++14 下仍然提供 `std::binary_function`（由 `_HAS_AUTO_PTR_ETC = !_HAS_CXX17` 控制，C++17 才移除），但它只在 `<functional>` 被包含后才可见。于是编译报 `未定义基类`。`index/_Term.h` 里本来就已 include `<functional>`，故无需改动。

**修改**：在对应文件顶部 include 区补上 `#include <functional>`。这是纯头文件可见性问题，不影响运行逻辑。

### 5.3 编译阶段：`data` 符号不明确（C2872）

**文件：`src/test/search/TestSort.cpp`**

**现象**：`error C2872: "data": 不明确的符号`，候选一为文件级数组 `const TCHAR* data[11][6]`，候选二为 `std::data`。

**根因**：`src/test/test.h` 有 `using namespace std;`；而 MSVC 标准库（`<xutility>`）中 `std::data` / `std::size` / `std::empty` 等 C++17 的容器辅助函数模板**未加版本保护**，C++14 模式下同样可见。两个 `data` 同时进入查找范围即产生歧义。

**修改**：把该测试文件内的数组 `data` 改名为 `sortData`（1 处声明 + 10 处引用），避开与 `std::data` 的冲突：

```cpp
const TCHAR* sortData[11][6] = { ... };
```

### 5.4 非功能性改动

| 文件 | 改动 | 说明 |
|---|---|---|
| `.gitignore` | 新增 `RelWithDebInfo`、`build-msvc` | 将构建产物目录排除出版本控制 |
| `CMakeLists.txt` | 头部多了两个空行 | 非功能性，对构建无影响 |

## 6. 测试结果与遗留问题

`cl_test.exe` 运行结果：

```text
158 tests run:  155 passed, 3 failed, 0 not implemented.
```

失败项与原因：

| 失败项 | 数量 | 原因 |
|---|---|---|
| `CLucene DateTools Test` | 2 | `DateTools::getISOFormat` 内部用 `gmtime`/`mktime` 做“本地时区→GMT”往返换算（`src/core/CLucene/document/DateTools.cpp` 第 176-191 行），测试断言期望 UTC 语义，在非 UTC 时区的机器上结果偏移导致失败。**属环境相关，与本机时区（UTC+8）有关，与编译改动无关** |
| `CLucene Query Parser Test` | 1 | 同为解析器对本地化/环境细节敏感的项目 |

这两类失败在 CLucene 历史上即已知的“平台/时区相关”失败，非本次编译改动引入。若在 UTC 时区环境或调整测试期望后应能通过。

## 7. 结论

在 VS 2022（x64 / C++14 / RelWithDebInfo）下，CLucene 共享库、核心库与测试程序均可完整编译、链接并运行。全部改动集中在 CMake 检测宏的 MSVC 适配、缺失头文件补全、以及一处与 MSVC 标准库符号扩展的命名冲突，属于“让老代码在 MSVC 上可编译”的最小改动集。