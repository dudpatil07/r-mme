cmake_minimum_required(VERSION 3.16)
project(rmme VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick Network Widgets)
find_package(KF6Kirigami REQUIRED)
find_package(KF6I18n REQUIRED)
find_package(KF6CoreAddons REQUIRED)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(rmme
    src/main.cpp
    src/tracker.h
    src/tracker.cpp
)

qt_add_qml_module(rmme
    URI RMme
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_link_libraries(rmme PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::Network
    Qt6::Widgets
    KF6::Kirigami
    KF6::I18n
    KF6::I18nQml
    KF6::CoreAddons
)

include(GNUInstallDirs)
install(TARGETS rmme
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES r-mme.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
