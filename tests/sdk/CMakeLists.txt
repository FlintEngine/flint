# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

cmake_minimum_required(VERSION 3.25)

project(FlintSDKSmoke LANGUAGES CXX)

find_package(Flint CONFIG REQUIRED)

add_executable(FlintSDKSmoke main.cpp)

target_link_libraries(FlintSDKSmoke PRIVATE
        Flint::Flint
)

message(STATUS "Flint package: ${Flint_DIR}")
