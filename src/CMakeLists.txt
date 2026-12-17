# Copyright (C) 2022 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

qt_internal_get_filename_path_mode(path_mode)
get_filename_component(WEBENGINE_ROOT_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.." ${path_mode})
get_filename_component(WEBENGINE_ROOT_BUILD_DIR "${PROJECT_BINARY_DIR}" ${path_mode})


##
#  RUN CONFIGURE
##

qt_webengine_configure_begin()
qt_webengine_run_configure(../configure.cmake)

if(NOT QT_FEATURE_qtwebengine_build AND NOT QT_FEATURE_qtpdf_build)
    qt_webengine_configure_end()
    return()
endif()

##
#  HOST PROJECT
##

if(CMAKE_CROSSCOMPILING AND NOT IOS AND NOT MACOS AND NOT WIN32)

    if(NOT Gn_FOUND)
        message(FATAL_ERROR "\nHost gn not found - cross compilation not possible")
    endif()

    set(hostBuildDir ${CMAKE_CURRENT_BINARY_DIR}/host)
    message(STATUS "Configuring host project in ${hostBuildDir}")
    execute_process(
        COMMAND ${CMAKE_COMMAND} -E env
                --unset=_QT_TOOLCHAIN_VARS_INITIALIZED
                --unset=CMAKE_TOOLCHAIN_FILE
            ${CMAKE_COMMAND}
            -S ${CMAKE_CURRENT_LIST_DIR}/host
            -B ${hostBuildDir}
            "-G${CMAKE_GENERATOR}"
            "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
            "-DCMAKE_TOOLCHAIN_FILE=${QT_HOST_PATH_CMAKE_DIR}/Qt6/qt.toolchain.cmake"
            -DQT_USE_ORIGINAL_COMPILER=ON
            "-DWEBENGINE_ROOT_BUILD_DIR=${PROJECT_BINARY_DIR}"
            "-DWEBENGINE_ROOT_SOURCE_DIR=${WEBENGINE_ROOT_SOURCE_DIR}"
            -DGN_TARGET_CPU=${TEST_architecture_arch}
            -DCMAKE_C_FLAGS=
            -DCMAKE_CXX_FLAGS=
            -DQT_FEATURE_qtwebengine_build=${QT_FEATURE_qtwebengine_build}
            -DQT_FEATURE_qtpdf_build=${QT_FEATURE_qtpdf_build}
            -DGCC_LEGACY_SUPPORT=${QT_FEATURE_webengine_gcc_legacy_support}
        RESULT_VARIABLE hostResult
        OUTPUT_VARIABLE hostOutput
        ERROR_VARIABLE hostOutput
    )
    if(NOT hostResult EQUAL 0)
        message(FATAL_ERROR "\nHost project configuration failed:\n${hostOutput}")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_LIST_DIR}/host/CMakeLists.txt
    )
    load_cache(${hostBuildDir} READ_WITH_PREFIX QTWEBENGINE_HOST_ GN_ARGS)
    if(NOT QTWEBENGINE_HOST_GN_ARGS)
        message(FATAL_ERROR "\nHost project did not provide GN_ARGS in ${hostBuildDir}")
    endif()
    unset(hostResult)
    unset(hostOutput)
endif()

##
#  MODULES
##

if(QT_FEATURE_qtwebengine_build)
    # Use implicit PROJECT_NAME.
    qt_internal_sbom_begin_qt_repo_project()
    qt_webengine_sbom_project_begin(WebEngine WebEngineCore)
endif()
if(QT_FEATURE_qtwebengine_core_build)
    add_subdirectory(core)
    add_subdirectory(process)
    qt_webengine_generate_documentation(
        core/doc/src/qtwebengine-platform-notes.qdoc.in
        core/api/qtwebengine-platform-notes.qdoc
    )
endif()
if(QT_FEATURE_qtwebengine_widgets_build)
    add_subdirectory(webenginewidgets)
endif()
if(QT_FEATURE_qtwebengine_quick_build)
    add_subdirectory(webenginequick)
endif()
if(QT_FEATURE_qtwebengine_build)
    qt_webengine_sbom_project_end()
    qt_internal_sbom_end_qt_repo_project()
endif()

if(QT_FEATURE_qtpdf_build)
    qt_internal_sbom_begin_qt_repo_project(SBOM_PROJECT_NAME QtPdf)
    qt_webengine_sbom_project_begin(Pdf Pdf)
    add_subdirectory(pdf)
endif()
if(QT_FEATURE_qtpdf_widgets_build)
    add_subdirectory(pdfwidgets)
endif()
if(QT_FEATURE_qtpdf_quick_build)
    add_subdirectory(pdfquick)
endif()

# Keep log order, pdf build after webengine

if(QT_FEATURE_qtpdf_build)
    if(QT_FEATURE_qtwebengine_core_build)
        add_dependencies(run_pdf_NinjaReady WebEngineCore)
    endif()
    if(QT_FEATURE_qtwebengine_widgets_build)
        add_dependencies(run_pdf_NinjaReady WebEngineWidgets)
    endif()
    if(QT_FEATURE_qtwebengine_quick_build)
        add_dependencies(run_pdf_NinjaReady WebEngineQuick)
    endif()
endif()

# No SBOM information will be generated for any targets created past this point in the file
# or any add_subdirectory calls. For the external project GN, we'll have to come up with some
# additional API.
if(QT_FEATURE_qtpdf_build)
    qt_webengine_sbom_project_end()
    qt_internal_sbom_end_qt_repo_project()
endif()

qt_webengine_install_version_overrides()

set(installDir ${PROJECT_BINARY_DIR}/install)

##
#  GN PROJECT
##

if(CMAKE_CROSSCOMPILING AND NOT Gn_FOUND)
   message(FATAL_ERROR "No gn found for cross-compilation")
endif()

if(NOT Gn_FOUND)
    qt_webengine_externalproject_add(gn
        SOURCE_DIR  ${CMAKE_CURRENT_LIST_DIR}/gn
        BINARY_DIR  ${CMAKE_CURRENT_BINARY_DIR}/gn
        INSTALL_DIR ${installDir}
        EXCLUDE_FROM_ALL TRUE
    )
    if(QT_FEATURE_qtwebengine_core_build)
        add_dependencies(run_core_GnReady gn)
    endif()
    if(QT_FEATURE_qtpdf_build)
        add_dependencies(run_pdf_GnReady gn)
    endif()
endif()

string(REGEX REPLACE "(.)" "\\\\\\1" path_to_match "${installDir}")
if(NOT Gn_FOUND OR Gn_EXECUTABLE MATCHES "^${path_to_match}")
    set(INSTALL_GN 1 CACHE INTERNAL "")
endif()

# install gn for cross build
if((LINUX OR MACOS OR WIN32) AND INSTALL_GN)
    if(NOT QT_WILL_INSTALL)
        set(copyOutput
            ${QT_BUILD_DIR}/${INSTALL_LIBEXECDIR}/gn${CMAKE_EXECUTABLE_SUFFIX}
        )
        if(Gn_FOUND)
            set(copyInput ${Gn_EXECUTABLE})
            set(copyDep ${Gn_EXECUTABLE})
        else()
            set(copyInput ${installDir}/bin/gn${CMAKE_EXECUTABLE_SUFFIX})
            set(copyDep gn)
        endif()
        add_custom_target(copy-gn ALL DEPENDS ${copyOutput})
        add_custom_command(
            OUTPUT ${copyOutput}
            COMMAND ${CMAKE_COMMAND} -E copy ${copyInput} ${QT_BUILD_DIR}/${INSTALL_LIBEXECDIR}
            DEPENDS ${copyDep}
            USES_TERMINAL
        )
    else()
        get_install_config(installConfig)
        install(
            PROGRAMS "${installDir}/bin/gn${CMAKE_EXECUTABLE_SUFFIX}"
            CONFIGURATIONS ${installConfig}
            RUNTIME DESTINATION "${INSTALL_LIBEXECDIR}"
        )
    endif()
endif()

qt_webengine_configure_end()
