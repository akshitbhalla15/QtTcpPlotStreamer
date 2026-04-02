cmake_minimum_required(VERSION 3.16)

project(QtTcpPlotStreamer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS Widgets Network PrintSupport QUIET)
if (Qt6_FOUND)
  set(QT_VERSION_MAJOR 6)
  set(QT_LIBS Qt6::Widgets Qt6::Network Qt6::PrintSupport)
else()
  find_package(Qt5 REQUIRED COMPONENTS Widgets Network PrintSupport)
  set(QT_VERSION_MAJOR 5)
  set(QT_LIBS Qt5::Widgets Qt5::Network Qt5::PrintSupport)
endif()

add_executable(QtTcpPlotStreamer
  main.cpp
  mainwindow.h
  mainwindow.cpp
  transmitter.h
  transmitter.cpp
  receiver.h
  receiver.cpp
  qcustomplot.h
  qcustomplot.cpp
)

target_include_directories(QtTcpPlotStreamer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(QtTcpPlotStreamer PRIVATE ${QT_LIBS})
