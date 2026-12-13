cmake_minimum_required(VERSION 3.18)

# --- Windows: find Qt and its MinGW compiler inside C:/Qt automatically ---
#     (so nothing has to be typed in by hand)
if(CMAKE_HOST_WIN32 AND NOT CMAKE_PREFIX_PATH)
    file(GLOB _qt_kits LIST_DIRECTORIES true "C:/Qt/6.*/mingw*_64" "C:/Qt/5.*/mingw*_64")
    if(_qt_kits)
        list(SORT _qt_kits COMPARE NATURAL ORDER DESCENDING)
        list(GET _qt_kits 0 _qt_kit)
        set(CMAKE_PREFIX_PATH "${_qt_kit}" CACHE PATH "Qt kit folder" FORCE)
        message(STATUS "Using Qt from ${_qt_kit}")
    endif()
endif()
if(CMAKE_HOST_WIN32 AND NOT CMAKE_CXX_COMPILER)
    file(GLOB _mingw_dirs LIST_DIRECTORIES true "C:/Qt/Tools/mingw*_64")
    if(_mingw_dirs)
        list(SORT _mingw_dirs COMPARE NATURAL ORDER DESCENDING)
        list(GET _mingw_dirs 0 _mingw)
        set(CMAKE_C_COMPILER "${_mingw}/bin/gcc.exe")
        set(CMAKE_CXX_COMPILER "${_mingw}/bin/g++.exe")
        set(CMAKE_MAKE_PROGRAM "${_mingw}/bin/mingw32-make.exe" CACHE FILEPATH "MinGW make" FORCE)
        message(STATUS "Using MinGW from ${_mingw}")
    endif()
endif()

project(UU_Arcade LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Uses Qt 6 if installed, otherwise Qt 5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

add_executable(UU_Arcade WIN32
    main.cpp
    database/Database.cpp
    gui/MainWindow.cpp
    gui/LoginPage.cpp
    gui/HomePage.cpp
    gui/PlayersPage.cpp
    gui/BallSortPage.cpp
    gui/TicTacToePage.cpp
    gui/SnakePage.cpp
    gui/DSViewPage.cpp
)

target_include_directories(UU_Arcade PRIVATE datastructures database gui)
target_link_libraries(UU_Arcade PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Sql)

# Windows: after every build, copy the Qt DLLs (and the SQLite driver) next to
# UU_Arcade.exe with windeployqt, so the program runs from VS Code or by double-click.
if(WIN32)
    set(_qmake_target Qt${QT_VERSION_MAJOR}::qmake)
    if(TARGET ${_qmake_target})
        get_target_property(_qmake_exe ${_qmake_target} IMPORTED_LOCATION)
        get_filename_component(_qt_bin "${_qmake_exe}" DIRECTORY)
        if(EXISTS "${_qt_bin}/windeployqt.exe")
            add_custom_command(TARGET UU_Arcade POST_BUILD
                COMMAND "${_qt_bin}/windeployqt.exe" --no-translations "$<TARGET_FILE:UU_Arcade>"
                COMMENT "Copying Qt DLLs next to UU_Arcade.exe")
        endif()
    endif()
endif()

# Windows: copy the MinGW runtime DLLs next to the .exe as well
if(WIN32)
    get_filename_component(_mingw_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(_dll libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll)
        if(EXISTS "${_mingw_bin}/${_dll}")
            add_custom_command(TARGET UU_Arcade POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_mingw_bin}/${_dll}" "$<TARGET_FILE_DIR:UU_Arcade>")
        endif()
    endforeach()
endif()
