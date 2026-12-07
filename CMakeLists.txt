cmake_minimum_required(VERSION 3.20)

project(vpc LANGUAGES CXX)

option(VPC_WARNINGS_AS_ERRORS "Treat VPC compiler warnings as errors" OFF)
option(VPC_ENABLE_WARNINGS "Enable compiler warnings for VPC" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(VPC_COMMON_SOURCES
    utils/vpc/baseprojectdatacollector.cpp
    utils/vpc/conditionals.cpp
    utils/vpc/configuration.cpp
    utils/vpc/crccheck_shared.cpp
    utils/vpc/dependencies.cpp
    utils/vpc/exprsimplifier.cpp
    utils/vpc/generatordefinition.cpp
    utils/vpc/groupscript.cpp
    utils/vpc/macros.cpp
    utils/vpc/main.cpp
    utils/vpc/projectgenerator_codelite.cpp
    utils/vpc/projectgenerator_makefile.cpp
    utils/vpc/projectscript.cpp
    utils/vpc/scriptsource.cpp
    utils/vpc/solutiongenerator_codelite.cpp
    utils/vpc/solutiongenerator_makefile.cpp
    utils/vpc/solutiongenerator_xcode.cpp
    utils/vpc/sys_utils.cpp
)

set(VPC_TIER1_SOURCES
    tier1/characterset.cpp
    tier1/checksum_crc.cpp
    tier1/checksum_md5.cpp
    tier1/convar.cpp
    tier1/exprevaluator.cpp
    tier1/generichash.cpp
    tier1/interface.cpp
    tier1/keyvalues.cpp
    tier1/mempool.cpp
    tier1/memstack.cpp
    tier1/splitstring.cpp
    tier1/stringpool.cpp
    tier1/strtools.cpp
    tier1/tier1.cpp
    tier1/utlbuffer.cpp
    tier1/utlstring.cpp
    tier1/utlsymbol.cpp
)

set(VPC_VSTDLIB_SOURCES
    vstdlib/cvar.cpp
    vstdlib/keyvaluessystem.cpp
    vstdlib/random.cpp
    vstdlib/vstrtools.cpp
)

if(WIN32)
    set(VPC_PLATFORM_SOURCES
        interfaces/interfaces.cpp
        tier0/assert_dialog.cpp
        tier0/commandline.cpp
        tier0/cpu.cpp
        tier0/cputopology.cpp
        tier0/dbg.cpp
        tier0/dlmalloc/malloc.cpp
        tier0/etwprof.cpp
        tier0/fasttimer.cpp
        tier0/logging.cpp
        tier0/mem.cpp
        tier0/mem_helpers.cpp
        tier0/memdbg.cpp
        tier0/memstd.cpp
        tier0/minidump.cpp
        tier0/pch_tier0.cpp
        tier0/platform.cpp
        tier0/pme.cpp
        tier0/pmelib.cpp
        tier0/stacktools.cpp
        tier0/threadtools.cpp
        tier0/tier0_strtools.cpp
        tier0/valobject.cpp
        tier0/vprof.cpp
        tier0/win32consoleio.cpp
        utils/vpc/projectgenerator_vcproj.cpp
        utils/vpc/projectgenerator_win32.cpp
        utils/vpc/projectgenerator_win32_2010.cpp
        utils/vpc/solutiongenerator_win32.cpp
    )
else()
    set(VPC_PLATFORM_SOURCES
        interfaces/interfaces.cpp
        tier0/assert_dialog.cpp
        tier0/commandline.cpp
        tier0/cpu.cpp
        tier0/cpu_posix.cpp
        tier0/dbg.cpp
        tier0/fasttimer.cpp
        tier0/logging.cpp
        tier0/mem.cpp
        tier0/mem_helpers.cpp
        tier0/memdbg.cpp
        tier0/memstd.cpp
        tier0/pch_tier0.cpp
        tier0/platform_posix.cpp
        tier0/pme_posix.cpp
        tier0/threadtools.cpp
        tier0/tier0_strtools.cpp
        tier0/valobject.cpp
        tier0/vprof.cpp
    )
endif()

add_executable(vpc
    ${VPC_COMMON_SOURCES}
    ${VPC_PLATFORM_SOURCES}
    ${VPC_TIER1_SOURCES}
    ${VPC_VSTDLIB_SOURCES}
)

target_include_directories(vpc PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/public"
    "${CMAKE_CURRENT_SOURCE_DIR}/public/tier0"
    "${CMAKE_CURRENT_SOURCE_DIR}/public/tier1"
    "${CMAKE_CURRENT_SOURCE_DIR}/public/tier2"
    "${CMAKE_CURRENT_SOURCE_DIR}/public/vstdlib"
    "${CMAKE_CURRENT_SOURCE_DIR}/utils/vpc"
)

target_compile_definitions(vpc PRIVATE
    NO_PERFORCE
    STANDALONE_VPC
    STATIC_TIER0
    STATIC_VSTDLIB
)

if(WIN32)
    target_compile_definitions(vpc PRIVATE WIN32 COMPILER_MSVC _CONSOLE)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        target_compile_definitions(vpc PRIVATE COMPILER_MSVC64 PLATFORM_64BITS X64BITS)
    else()
        target_compile_definitions(vpc PRIVATE COMPILER_MSVC32)
    endif()
    target_link_libraries(vpc PRIVATE advapi32)
else()
    target_compile_definitions(vpc PRIVATE POSIX COMPILER_GCC _POSIX)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_compile_definitions(vpc PRIVATE PLATFORM_LINUX _LINUX LINUX)
    elseif(APPLE)
        target_compile_definitions(vpc PRIVATE OSX _OSX)
    endif()
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        target_compile_definitions(vpc PRIVATE PLATFORM_64BITS X64BITS)
    endif()

    find_package(Threads REQUIRED)
    target_link_libraries(vpc PRIVATE Threads::Threads ${CMAKE_DL_LIBS})

    find_package(Iconv)
    if(Iconv_FOUND)
        target_link_libraries(vpc PRIVATE Iconv::Iconv)
    endif()
endif()

set_target_properties(vpc PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin"
)

if(VPC_ENABLE_WARNINGS)
    if(MSVC)
        target_compile_options(vpc PRIVATE /W4)
    else()
        target_compile_options(vpc PRIVATE -Wall -Wextra)
    endif()
endif()

if(VPC_WARNINGS_AS_ERRORS)
    if(MSVC)
        target_compile_options(vpc PRIVATE /WX)
    else()
        target_compile_options(vpc PRIVATE -Werror)
    endif()
endif()

if(MSVC)
    set_property(TARGET vpc PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

    # The minidump handler installs a structured-exception translator.
    # /EHa is required for MSVC to translate SEH exceptions through C++ handlers.
    set_source_files_properties(tier0/minidump.cpp PROPERTIES COMPILE_OPTIONS "/EHa")
endif()
