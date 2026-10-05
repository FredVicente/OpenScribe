cmake_minimum_required(VERSION 3.16)

project(OpenScribe LANGUAGES CXX C)   # C for the bundled miniz zip library

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS Widgets PrintSupport Multimedia MultimediaWidgets REQUIRED)

add_executable(OpenScribe
    WIN32                 # On Windows, build a GUI app (no console window pops up)
    main.cpp
    mainwindow.h
    mainwindow.cpp
    spellchecker.h
    spellchecker.cpp
    docxconverter.h
    docxconverter.cpp
    miniz.h
    miniz.c
    editor.h editor.cpp
    videoplayer.h videoplayer.cpp
    projectmanager.h projectmanager.cpp
    shortcutmanager.h shortcutmanager.cpp
    settingsdialog.h settingsdialog.cpp
    # bundled single-file zip library (public domain)
)

target_link_libraries(OpenScribe PRIVATE Qt6::Widgets Qt6::PrintSupport Qt6::Multimedia Qt6::MultimediaWidgets)

# MSVC compiles source as the system codepage by default, which mangles the
# UTF-8 string literals in the code (e.g. the "—" em dash in the window title).
# Force UTF-8 so those literals compile and display correctly.
if (MSVC)
    target_compile_options(OpenScribe PRIVATE /utf-8)
endif()
