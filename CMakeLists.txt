cmake_minimum_required(VERSION 3.24)
project(freeimage_formula LANGUAGES C CXX)
if(PROJECT_IS_TOP_LEVEL AND NOT PORT_IMAGING_INNER)
    include(CTest)
endif()

function(imaging_add_roundtrip)
    if(BUILD_TESTING)
        add_executable(png_roundtrip png_roundtrip.cpp)
        target_link_libraries(png_roundtrip PRIVATE port_freeimage port_png)
        set_target_properties(png_roundtrip PROPERTIES BUILD_WITH_INSTALL_RPATH FALSE)
        add_test(NAME png_roundtrip COMMAND png_roundtrip)
    endif()
endfunction()

set(codecs port_webp port_tiff4 port_rawlite port_openjpeg port_openexr port_jxr port_jpeg)
if(CMAKE_SYSTEM_NAME STREQUAL "OpenBSD" AND NOT PORT_IMAGING_INNER)
    include(../OpenBSD.cmake)
    if(NOT TARGET port_png)
        add_subdirectory(../png png)
    endif()
    openbsd_imaging_port(freeimage FreeImage.h ${codecs})
    add_dependencies(freeimage_build png_build)
    set_property(TARGET port_freeimage APPEND PROPERTY INTERFACE_LINK_LIBRARIES port_png)
    if(PROJECT_IS_TOP_LEVEL OR IMAGING_STANDALONE_TESTS)
        imaging_add_roundtrip()
    endif()
    return()
endif()

include(../Imaging.cmake)

imaging_source(port_freeimage 33cbe1f8bf710d58b5b55589d5f48d5567141c82
    1266796df84e094bc43963bc950064c3712bdbed70c47120a7360007103b702c)
imaging_source(port_jpeg f2e87d8ad88476b2c9b57d0a2f4b71ae0099e36c
    524bb29bfe78d9bb0e1769d401e1a609b8420d54d3261342055387f92b1733c6)
imaging_source(port_jxr b77c3ef5f90a6b52dfa08c7f63354023776d0260
    c509d0f2ce951c8d918dc745186dd865e39929be8b2dfac8cf6fd806cfc6603c)
imaging_source(port_openexr ebe00f0e23d1acef8b3667c59535ddaf2aa0e735
    41b418ae62323535417b85d22296b0d72395252fedead040fdb72ff49cc5f423)
imaging_source(port_openjpeg 96d0dcddf5730ddc3433d9e4e743e7c6173a44ca
    74ab83f63f885f6534b62b0efca6612e0965f9368a0c274bcca9cfbed480d70b)
imaging_source(port_rawlite 38247b6b5800b2b5a857b4c3f2a7f1b07744f590
    8a337bb821c93f30966bc83b06d17fd4d68f7a5677a1470cc93bdf4289061916)
imaging_source(port_tiff4 2a9417d029f9fcfa3987a86bec2478dbdc59350f
    001195fe6b00a856e8a5d77f0decc8c82b0af185b7f8f1410021c46d4b0a68be)
imaging_source(port_webp 7545b7236129b61b349277a3e582adb8a733e758
    4133f6283af1c8412446ce5bf7ad147aaf7f842b268231aa6c109e97bd1b2bb8)

# Adapt the dd4379d driver to the formula-only imaging checkout.
if(CMAKE_SYSTEM_NAME STREQUAL "OpenBSD")
    add_library(port_png SHARED IMPORTED)
    set_target_properties(port_png PROPERTIES
        IMPORTED_LOCATION "${CMAKE_INSTALL_PREFIX}/library/libport_png.so"
        INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_INSTALL_PREFIX}/include;${CMAKE_INSTALL_PREFIX}/include/port_png")
elseif(NOT TARGET port_png)
    add_subdirectory(../png png)
endif()
set(CMAKE_CXX_STANDARD 20)
set(FREEIMAGE_USE_SYSTEM_LIBRARIES OFF)
set(USE_SYSTEM_JPEG OFF)
include_directories("${workspace}/port/common" "${workspace}/port/include" "${config}")
foreach(name IN ITEMS ${codecs} port_freeimage)
    include_directories("${${name}_SOURCE_DIR}/include")
endforeach()
foreach(name IN ITEMS ${codecs} port_freeimage)
    if(PORT_IMAGING_INNER AND NOT name STREQUAL "port_freeimage")
        string(REGEX REPLACE "^port_" "" package "${name}")
        set(codec_build_dir "${EXTERNAL_BUILD_ROOT}/_port/imaging/${package}/${imaging_profile}")
    else()
        set(codec_build_dir "${name}")
    endif()
    add_subdirectory("${${name}_SOURCE_DIR}" "${codec_build_dir}" EXCLUDE_FROM_ALL)
    target_include_directories(${name} BEFORE PRIVATE "${config}/${name}")
endforeach()
if(PORT_IMAGING_INNER)
    # The OpenBSD tiffconf.h provides types only. FreeImage defaults to LZW.
    target_compile_definitions(port_tiff4 PRIVATE
        LZW_SUPPORT PACKBITS_SUPPORT CCITT_SUPPORT ZIP_SUPPORT
        LOGLUV_SUPPORT PIXARLOG_SUPPORT NEXT_SUPPORT THUNDER_SUPPORT)

    # The pinned plugin registry restricts JPEG XR to Windows, although the
    # port builds the plugin on OpenBSD. Adapt build-local copies without
    # modifying downloaded sources.
    set(registry "${port_freeimage_SOURCE_DIR}/Source/FreeImage/Plugin.cpp")
    file(READ "${registry}" plugins)
    string(REPLACE "#if defined(WINDOWS) && (!(defined(_MSC_VER) && (_MSC_VER <= 1310)))"
        "#if 1" plugins "${plugins}")
    file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/Plugin.cpp" CONTENT "@plugins@" @ONLY)
    set_source_files_properties("${registry}" TARGET_DIRECTORY port_freeimage PROPERTIES HEADER_FILE_ONLY TRUE)
    target_sources(port_freeimage PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/Plugin.cpp")

    set(jxr_plugin "${port_freeimage_SOURCE_DIR}/Source/FreeImage/PluginJXR.cpp")
    file(READ "${jxr_plugin}" jxr_src)
    string(REPLACE
        "return IsEqualGUID(*guid_format, GUID_PKPixelFormatDontCare) ? WMP_errSuccess : WMP_errUnsupportedFormat;"
        "return IsEqualGUID(*guid_format, GUID_PKPixelFormatDontCare) ? WMP_errUnsupportedFormat : WMP_errSuccess;"
        jxr_src "${jxr_src}")
    file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/PluginJXR.cpp" CONTENT "@jxr_src@" @ONLY)
    set_source_files_properties("${jxr_plugin}" TARGET_DIRECTORY port_freeimage PROPERTIES HEADER_FILE_ONLY TRUE)
    target_sources(port_freeimage PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/PluginJXR.cpp")
    target_include_directories(port_freeimage PRIVATE "${port_freeimage_SOURCE_DIR}/Source/FreeImage")
endif()
# The dcraw tables contain negative offsets even on unsigned-char ARM hosts.
target_compile_options(port_rawlite PRIVATE -fsigned-char)
foreach(codec port_jxr port_openjpeg port_webp)
    target_link_libraries(${codec} m)
endforeach()
target_include_directories(port_freeimage INTERFACE "${port_freeimage_SOURCE_DIR}/include")
add_custom_target(freeimage_build ALL DEPENDS port_freeimage)
install(TARGETS port_freeimage ${codecs} LIBRARY DESTINATION ${imaging_library_dir})
install(DIRECTORY "${port_freeimage_SOURCE_DIR}/include/" DESTINATION include)
if(CMAKE_SYSTEM_NAME STREQUAL "OpenBSD")
    foreach(codec IN ITEMS ${codecs})
        install(DIRECTORY "${${codec}_SOURCE_DIR}/include/" DESTINATION include)
    endforeach()
    # The public JPEG and TIFF headers also include ca2 configuration helpers.
    install(FILES "${workspace}/port/include/debug/int_equality_c.h"
        "${workspace}/port/include/debug/int_equality_t.h" DESTINATION include/debug)
    foreach(codec IN ITEMS port_jpeg port_tiff4 port_openexr)
        install(FILES "${config}/${codec}/config.h" DESTINATION include/${codec})
    endforeach()
    install(FILES "${config}/port_jpeg/jconfig.h" DESTINATION include/port_jpeg)
    install(FILES "${config}/port_tiff4/tiffconf.h" DESTINATION include/port_tiff4)
endif()
install(FILES "${port_freeimage_SOURCE_DIR}/license-fi.txt"
    "${port_freeimage_SOURCE_DIR}/license-gplv2.txt" "${port_freeimage_SOURCE_DIR}/license-gplv3.txt"
    DESTINATION share/licenses/freeimage)
install(FILES "${port_jpeg_SOURCE_DIR}/README" DESTINATION share/licenses/jpeg)
install(FILES "${port_jxr_SOURCE_DIR}/LICENCE" DESTINATION share/licenses/jxr)
install(DIRECTORY "${port_openexr_SOURCE_DIR}/Copyrights/" DESTINATION share/licenses/openexr
    FILES_MATCHING PATTERN "LICENSE*" PATTERN "COPYING*")
install(FILES "${port_openjpeg_SOURCE_DIR}/LICENSE" DESTINATION share/licenses/openjpeg)
install(FILES "${port_rawlite_SOURCE_DIR}/COPYRIGHT" "${port_rawlite_SOURCE_DIR}/LICENSE.CDDL"
    "${port_rawlite_SOURCE_DIR}/LICENSE.LGPL" DESTINATION share/licenses/rawlite)
install(FILES "${port_tiff4_SOURCE_DIR}/include/port_tiff4/tiff.h" DESTINATION share/licenses/tiff4)
install(FILES "${port_webp_SOURCE_DIR}/COPYING" DESTINATION share/licenses/webp)
if(NOT PORT_IMAGING_INNER)
    imaging_install_runtime(port_freeimage)
    if(PROJECT_IS_TOP_LEVEL)
        imaging_add_roundtrip()
    endif()
endif()
