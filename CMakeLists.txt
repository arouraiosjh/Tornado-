cmake_minimum_required(VERSION 3.16)
project(kwin6_effect_tornado_minimize)

set(QT_MAJOR_VERSION 6)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ECM REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets DBus Qml)
find_package(KF6 REQUIRED COMPONENTS Config CoreAddons WindowSystem KCMUtils)
find_package(KWin REQUIRED)

kcoreaddons_add_plugin(kwin6_effect_tornado_minimize INSTALL_NAMESPACE "kwin/effects/plugins")
target_sources(kwin6_effect_tornado_minimize PRIVATE
    main.cpp
    tornadoeffect.cpp
    tornadoeffect.h
)
target_link_libraries(kwin6_effect_tornado_minimize
    Qt6::Core
    Qt6::Gui
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::WindowSystem
    KWin::kwin
)

kcoreaddons_add_plugin(kcm_kwin6_effect_tornado_minimize INSTALL_NAMESPACE "kwin/effects/configs")
target_sources(kcm_kwin6_effect_tornado_minimize PRIVATE
    tornadoeffect_config.cpp
)
target_link_libraries(kcm_kwin6_effect_tornado_minimize
    Qt6::Core
    Qt6::Widgets
    Qt6::DBus
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::KCMUtils
)

