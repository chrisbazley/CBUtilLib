cmake_minimum_required(VERSION 3.14)
project(CBUtilLib C)

option(USE_OPTIONAL "Enable the _Optional qualifier" OFF)
option(USE_FORTIFY "Enable Fortify memory-allocation checking" OFF)
option(ENABLE_CLANG_TIDY "Run clang-tidy during compilation" OFF)
option(WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

if(USE_OPTIONAL)
    include(CheckCSourceCompiles)
    check_c_source_compiles("_Optional int *p; int main(void) { return p != 0; }"
        HAVE_C_OPTIONAL_QUALIFIER)
    if(NOT HAVE_C_OPTIONAL_QUALIFIER)
        message(FATAL_ERROR "USE_OPTIONAL requires compiler support for _Optional")
    endif()

    add_compile_definitions(USE_OPTIONAL)

    if(CMAKE_GENERATOR STREQUAL "Xcode")
        set(CMAKE_XCODE_ATTRIBUTE_RUN_CLANG_STATIC_ANALYZER "YES")
        set(CMAKE_XCODE_ATTRIBUTE_CLANG_ANALYZER_OTHER_FLAGS
            "-analyzer-checker optionality,core -analyzer-max-loop 32")
    endif()
endif()

if(USE_FORTIFY)
    include(FetchContent)

    FetchContent_Declare(Fortify
        GIT_REPOSITORY https://github.com/chrisbazley/Fortify.git
        GIT_TAG main
    )

    FetchContent_MakeAvailable(Fortify)
endif()

include(CTest)

if(CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    add_compile_options(--std-c99 --max-allocs-per-node 100
        "SHELL:--disable-warning 110" "SHELL:--disable-warning 126")
    if(BUILD_TESTING)
        # Keep test assertions active without filling the Z80 address space
        # with expression strings. runtime.c supplies the failure handler.
        add_compile_options("-Wp-include,${PROJECT_SOURCE_DIR}/tests/sdcc/compat.h")
    endif()
endif()

set(CMAKE_C_STANDARD 99)
set(CMAKE_XCODE_ATTRIBUTE_RUN_CLANG_STATIC_ANALYZER "YES")

if(MSVC)
    # MSVC equivalent of -Wall -Wextra is /W4
    add_compile_options(/W4 /wd4200 /wd4996 /wd4130)
elseif(NOT CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    # For GCC and Clang
    add_compile_options(-Wall -Wextra -Wsign-compare -pedantic)
endif()

if(WARNINGS_AS_ERRORS AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    if(MSVC)
        add_compile_options(/WX)
    elseif(CMAKE_C_COMPILER_ID STREQUAL "SDCC")
        add_compile_options(--Werror)
        if(USE_OPTIONAL)
            find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
            set(CMAKE_C_COMPILER_LAUNCHER
                "${Python3_EXECUTABLE}"
                "${PROJECT_SOURCE_DIR}/cmake/sdcc-diagnostics.py")
        endif()
    else()
        add_compile_options(-Werror)
        if(USE_OPTIONAL)
            add_compile_options(-Werror=null-to-nonoptional)
        endif()
    endif()
endif()

if(ENABLE_CLANG_TIDY AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang|AppleClang")
        message(FATAL_ERROR "ENABLE_CLANG_TIDY requires Clang")
    endif()

    find_program(CLANG_TIDY_EXE
        NAMES clang-tidy
        HINTS "/opt/homebrew/opt/llvm/bin"
    )

    if(NOT CLANG_TIDY_EXE)
        message(FATAL_ERROR
            "ENABLE_CLANG_TIDY is ON, but clang-tidy was not found")
    endif()

    set(CMAKE_C_CLANG_TIDY
        "${CLANG_TIDY_EXE}"
        "--checks=-*,clang-analyzer-*,-clang-analyzer-security.insecureAPI.*"
        "--warnings-as-errors=clang-analyzer-*"
    )

    message(STATUS "clang-tidy: ${CLANG_TIDY_EXE}")
    message(STATUS "_Optional static analysis enabled")
endif()

if(MSVC)
    # MSVC equivalent of -Wall -Wextra is /W4
    add_compile_options(/W4 /wd4200 /wd4996 /wd4130)
elseif(NOT CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    # For GCC and Clang
    add_compile_options(-Wall -Wextra -Wsign-conversion -pedantic)
endif()

if(CMAKE_C_COMPILER_ID STREQUAL "clang")
    set(CMAKE_C_FLAGS_CLANGANALYSIS          "${CMAKE_C_FLAGS_DEBUG}")
    set(CMAKE_C_FLAGS_CLANGOPTIONAL          "${CMAKE_C_FLAGS_DEBUG}")
    set(CMAKE_C_FLAGS_CLANGANALYSISOPTIONAL  "${CMAKE_C_FLAGS_DEBUG}")

    add_compile_options(
        $<$<OR:$<CONFIG:ClangAnalysis>,$<CONFIG:ClangAnalysisOptional>>:--analyze>
    )

    set(FORK_CHECKERS "-xanalyzer -analyzer-checker=optionality,nullability,core --analyzer-no-default-checks")
    add_compile_options(
        $<$<CONFIG:ClangAnalysisOptional>:${FORK_CHECKERS}>
    )
endif()

set(SOURCES
    CSV.c
    IntDict.c
    IntDictVIt.c
    LinkedList.c
    StrDict.c
    StrDictVIt.c
    StrInflate.c
    StrTail.c
    StringBuf2.c
    StringBuff.c
)

if(NOT CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    list(APPEND SOURCES ArgUtils.c FileRWInt.c StringBuf3.c TrigTable.c)
    if(NOT MSVC)
        list(APPEND SOURCES Strdup.c)
    endif()
endif()

if(NOT MSVC)
    list(APPEND SOURCES Stricmp.c Strnicmp.c)
endif()

file(GLOB PUBLIC_HEADERS "*.h")
file(GLOB PRIVATE_HEADERS "Internal/*.h")

add_library(CBUtil STATIC ${SOURCES} ${PUBLIC_HEADERS} ${PRIVATE_HEADERS})

set_target_properties(CBUtil PROPERTIES 
    PUBLIC_HEADER "${PUBLIC_HEADERS}" 
    DEBUG_POSTFIX "dbg"
    MAP_IMPORTED_CONFIG_CLANG                  DEBUG
    MAP_IMPORTED_CONFIG_CLANGANALYSIS          DEBUG
    MAP_IMPORTED_CONFIG_CLANGOPTIONAL          DEBUG
    MAP_IMPORTED_CONFIG_CLANGANALYSISOPTIONAL  DEBUG
)

# StringBuffer embeds strb_t, so clients need its header and library too.
if(NOT TARGET strb)
    include(FetchContent)
    FetchContent_Declare(strb
        GIT_REPOSITORY https://github.com/chrisbazley/strb_t.git
        GIT_TAG c2cd07ce3ea681d5339511a690beb3fd7ed90d28)

    if(CMAKE_C_COMPILER_ID STREQUAL "SDCC")
        # CBUtil's SDCC subset does not use hosted formatting. Build only the
        # strb operations needed by the wrapper; upstream's hosted target
        # also compiles vsnprintf and FILE-based debugging, absent on Z80.
        FetchContent_GetProperties(strb)
        if(NOT strb_POPULATED)
            FetchContent_Populate(strb)
        endif()
        add_library(strb STATIC
            ${strb_SOURCE_DIR}/strb_core.c
            ${strb_SOURCE_DIR}/strb_dynamic.c
            ${strb_SOURCE_DIR}/strb_mode.c
            ${strb_SOURCE_DIR}/strb_pos.c
            ${strb_SOURCE_DIR}/strb_error.c
            ${strb_SOURCE_DIR}/strb_write.c
            ${strb_SOURCE_DIR}/strb_split.c)
        target_include_directories(strb PUBLIC ${strb_SOURCE_DIR})
        install(TARGETS strb ARCHIVE DESTINATION lib)
        install(FILES ${strb_SOURCE_DIR}/strb.h DESTINATION include)
    else()
        FetchContent_MakeAvailable(strb)
    endif()
endif()

target_include_directories(CBUtil PUBLIC .)
target_link_libraries(CBUtil PUBLIC strb)

if(CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    # SDCC's library lacks FILE streams and formatted buffer append.
    target_compile_definitions(CBUtil PUBLIC CBUTIL_SDCC)
    if(BUILD_TESTING)
        set_source_files_properties(${SOURCES} PROPERTIES
            OBJECT_DEPENDS "${PROJECT_SOURCE_DIR}/tests/sdcc/compat.h")
    endif()
endif()

if(USE_FORTIFY)
    target_link_libraries(CBUtil PRIVATE Fortify)
endif()

target_compile_definitions(CBUtil PRIVATE 
    $<$<OR:$<CONFIG:Debug>,$<CONFIG:ClangAnalysis>,$<CONFIG:ClangOptional>,$<CONFIG:ClangAnalysisOptional>>:DEBUG_OUTPUT>
    $<$<OR:$<CONFIG:ClangOptional>,$<CONFIG:ClangAnalysisOptional>>:USE_OPTIONAL>
)

if(UNIX)
    target_link_libraries(CBUtil PRIVATE m)
endif()

install(TARGETS CBUtil
    ARCHIVE DESTINATION lib
    PUBLIC_HEADER DESTINATION include
)

# Dependency builds use the library without building its test suite.
if(BUILD_TESTING AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR
   AND IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    add_subdirectory(tests)

    # The tests call Fortify's fault-injection interface directly. Fortify is
    # deliberately a private dependency of CBUtil, so link it separately here
    # to provide the tests with its interface and FORTIFY definition.
    if(USE_FORTIFY)
        target_link_libraries(CBUtilTests PRIVATE Fortify)
    endif()
endif()
