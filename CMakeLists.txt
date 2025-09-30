cmake_minimum_required(VERSION 3.20)
project(SpinUpVM VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBVIRT libvirt)

qt_standard_project_setup()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

include_directories(${CMAKE_SOURCE_DIR}/include)
if(LIBVIRT_FOUND)
    include_directories(${LIBVIRT_INCLUDE_DIRS})
endif()

set(SOURCES
    src/cpp/main.cpp
    src/cpp/core/vm_manager.cpp
    src/cpp/core/resource_manager.cpp
    src/cpp/core/distro_manager.cpp
    src/cpp/core/config.cpp
    src/cpp/gui/main_window.cpp
    src/cpp/gui/vm_creation_dialog.cpp
    src/cpp/gui/vm_list_widget.cpp
    src/cpp/gui/resource_monitor.cpp
    src/cpp/gui/download_progress_dialog.cpp
    src/cpp/vm/vm_instance.cpp
    src/cpp/vm/vm_controller.cpp
    src/cpp/utils/system_utils.cpp
    src/cpp/utils/network_utils.cpp
)

set(HEADERS
    include/core/vm_manager.h
    include/core/resource_manager.h
    include/core/distro_manager.h
    include/gui/main_window.h
    include/gui/vm_creation_dialog.h
    include/gui/vm_list_widget.h
    include/gui/resource_monitor.h
    include/gui/download_progress_dialog.h
    include/vm/vm_instance.h
    include/vm/vm_controller.h
    include/utils/system_utils.h
    include/utils/network_utils.h
    include/common/types.h
    include/common/config.h
)

qt_add_executable(spinupavm ${SOURCES} ${HEADERS})

set(LINK_LIBRARIES
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
    pthread
)

if(LIBVIRT_FOUND)
    list(APPEND LINK_LIBRARIES ${LIBVIRT_LIBRARIES})
    target_compile_options(spinupavm PRIVATE ${LIBVIRT_CFLAGS_OTHER})
endif()

target_link_libraries(spinupavm PRIVATE ${LINK_LIBRARIES})

qt_add_resources(spinupavm "resources"
    PREFIX "/"
    FILES
        resources/images/vm.svg
        resources/images/ubuntu.svg
        resources/images/fedora.svg
        resources/images/debian.svg
        resources/images/centos.svg
        resources/images/arch.svg
        resources/images/alpine.svg
        resources/images/opensuse.svg
)

install(TARGETS spinupavm
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)