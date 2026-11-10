add_subdirectory(QHotkey)

# ORDER IS LOAD-BEARING: vtextedit must be added before vxcore.
#
# The cmark fork is vendored TWICE -- as libs/vtextedit/libs/cmark and as
# libs/vxcore/third_party/cmark. The two are NOT symmetric:
# libs/vtextedit/libs/CMakeLists.txt calls add_subdirectory(cmark)
# UNCONDITIONALLY (no if(NOT TARGET cmark) guard), while
# libs/vxcore/third_party/CMakeLists.txt guards its own copy with
# `if(NOT TARGET cmark)`. With vtextedit first, vtextedit's copy is the one
# compiled, vxcore's guard sees the target already exists and skips its copy,
# and vxcore links vtextedit's cmark.
#
# Consequence: both pins MUST stay identical, or vxcore is silently built
# against a cmark it was never tested with (its standalone build,
# libs/vxcore/build_test and ci-linux-tsan.yml, uses its own copy). That is
# enforced by tests/utils/test_cmark_pin_drift.cpp.
#
# Swapping these two add_subdirectory() calls does NOT simply flip which copy
# wins: vxcore would define `cmark` first, then vtextedit's unguarded
# add_subdirectory(cmark) would try to define the same target again and CMake
# would fail at CONFIGURE time. Making that order work would require adding a
# guard inside the vtextedit submodule, and would additionally move vxcore's
# set(CMAKE_MSVC_RUNTIME_LIBRARY ... FORCE) (libs/vxcore/third_party/CMakeLists.txt)
# ahead of vtextedit's configure, applying it to syntax-highlighting, katevi,
# sonnet, hunspell and VTextEdit. Do not reorder.
# The native Typst editor stack (typstcompiler, VTextEditTypst) needs Qt6Pdf;
# the Qt 5.15 / Windows 7 variant builds without it, and vnote guards its own
# Typst call sites with the VTEXTEDIT_ENABLE_TYPST compile definition that
# vtextedit exports only when this is ON.
if(QT_DEFAULT_MAJOR_VERSION GREATER 5)
    set(VTEXTEDIT_ENABLE_TYPST ON CACHE BOOL "Build the required native Typst editor" FORCE)
else()
    set(VTEXTEDIT_ENABLE_TYPST OFF CACHE BOOL "Typst editor requires Qt 6" FORCE)
endif()
set(VTEXTEDIT_BUILD_DEMOS OFF CACHE BOOL "Disable vtextedit demo applications" FORCE)
set(VTEXTEDIT_BUILD_TESTS ${VNOTE_BUILD_TESTS} CACHE BOOL "Build vtextedit tests with VNote tests" FORCE)
# VNote uses the embedded catalog only, independent of user/system KDE data folders.
set(QRC_SYNTAX ON CACHE BOOL "Embed VNote syntax definitions" FORCE)
set(NO_STANDARD_PATHS ON CACHE BOOL "Use only VNote's built-in syntax catalog" FORCE)
add_subdirectory(vtextedit)

# cmark is pure C (its project only declares CXX for incidental tooling) and
# uses no Qt at all, yet the root's global CMAKE_AUTOMOC/AUTORCC/AUTOUIC make
# generate-time autogen look up the Qt tools IN CMARK'S SCOPE. Qt5's imported
# tool targets (Qt5::moc, Qt5::rcc, ...) are directory-local to whichever
# subdirectory first called find_package(Qt5), so on Qt5 builds this aborts
# with "AUTOMOC/AUTORCC for target cmark: Could not find <tool> executable
# target Qt5::<tool>". Qt6's tool targets are GLOBAL, which is why only Qt5
# builds hit this. Nothing in cmark needs autogen -- skip it entirely.
if(TARGET cmark)
    set_target_properties(cmark PROPERTIES AUTOMOC OFF AUTORCC OFF AUTOUIC OFF)
endif()

# vxcore - VNote core library (notebook management, tags, search)
# Disable building tests and CLI when used as a submodule
set(VXCORE_BUILD_TESTS OFF CACHE BOOL "Disable vxcore tests" FORCE)
set(VXCORE_BUILD_CLI OFF CACHE BOOL "Disable vxcore CLI" FORCE)
set(VXCORE_BUILD_SHARED OFF CACHE BOOL "Build vxcore as static library" FORCE)
set(VXCORE_INSTALL OFF CACHE BOOL "Disable vxcore install targets" FORCE)
add_subdirectory(vxcore)

# qwindowkit - Frameless window support
set(QWINDOWKIT_BUILD_STATIC ON CACHE BOOL "Build qwindowkit as static library" FORCE)
set(QWINDOWKIT_BUILD_WIDGETS ON CACHE BOOL "Build qwindowkit Widgets module" FORCE)
set(QWINDOWKIT_BUILD_QUICK OFF CACHE BOOL "Disable qwindowkit Quick module" FORCE)
set(QWINDOWKIT_BUILD_EXAMPLES OFF CACHE BOOL "Disable qwindowkit examples" FORCE)
set(QWINDOWKIT_INSTALL OFF CACHE BOOL "Disable qwindowkit install targets" FORCE)
set(QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS ON CACHE BOOL "Enable Win10/11 native top border" FORCE)
add_subdirectory(qwindowkit)

# m3 - Native mind-map editor
set(M3_BUILD_SHARED OFF CACHE BOOL "Build m3 as static libraries" FORCE)
set(M3_BUILD_QT ON CACHE BOOL "Build m3 Qt editor" FORCE)
set(M3_BUILD_QT_DEMO OFF CACHE BOOL "Disable m3 Qt demo" FORCE)
set(M3_BUILD_TESTS OFF CACHE BOOL "Disable m3 tests" FORCE)
set(M3_USE_CMARK ON CACHE BOOL "Encode mind-map Markdown with VNote's cmark" FORCE)
set(M3_INSTALL OFF CACHE BOOL "Disable m3 install targets" FORCE)
add_subdirectory(m3)
