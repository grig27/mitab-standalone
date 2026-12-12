cmake_minimum_required(VERSION 3.20)
project(mitab_standalone LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(GDAL_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/upstream/gdal" CACHE PATH "GDAL source checkout")
include(CheckTypeSize)
check_type_size("unsigned long" SIZEOF_UNSIGNED_LONG)
check_type_size("long" SIZEOF_LONG_INT)
set(SIZEOF_INT 4)
set(SIZEOF_VOIDP ${CMAKE_SIZEOF_VOID_P})
set(SIZEOF_SIZE_T ${CMAKE_SIZEOF_VOID_P})
set(CPL_DISABLE_DLL 1)
if(UNIX)
  set(CPL_MULTIPROC_PTHREAD 1)
  set(HAVE_PTHREAD_MUTEX_RECURSIVE 1)
  set(HAVE_GCC_ATOMIC_BUILTINS 1)
  set(HAVE_ICONV 1)
  set(HAVE_DLFCN_H 1)
  set(HAVE_UNISTD_H 1)
  set(HAVE_SYS_TYPES_H 1)
  set(HAVE_GETCWD 1)
  set(HAVE_LOCALE_H 1)
  set(HAVE_VSNPRINTF 1)
  set(HAVE_USELOCALE 1)
  set(HAVE_SHARED_MUTEX 1)
  set(HAVE_MMAP 1)
  set(HAVE_CTIME_R 1)
  set(HAVE_LOCALTIME_R 1)
  set(HAVE_GMTIME_R 1)
  set(VSI_STAT64_T stat)
  set(VSI_STAT64 stat)
  set(VSI_OPEN64 open)
  set(VSI_FTRUNCATE64 ftruncate)
  set(VSI_LSEEK64 lseek)
elseif(WIN32)
  set(VSI_STAT64 _stat64)
  if(MSVC)
    set(VSI_STAT64_T __stat64)
  else()
    set(VSI_STAT64_T _stat64)
  endif()
  set(HAVE_DIRECT_H 1)
  set(HAVE_SYS_TYPES_H 1)
  set(HAVE_LOCALE_H 1)
  set(HAVE_VSNPRINTF 1)
else()
  message(FATAL_ERROR "Unsupported platform; use Linux or Windows")
endif()
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
configure_file("${GDAL_ROOT}/cmake/template/cpl_config.h.in" generated/cpl_config.h)
configure_file("${GDAL_ROOT}/gcore/gdal_version.h.in" generated/gdal_version.h COPYONLY)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated/gdal_version_full")
configure_file("${GDAL_ROOT}/gcore/gdal_version.h.in" generated/gdal_version_full/gdal_version.h COPYONLY)
configure_file("${GDAL_ROOT}/ogr/ogr_sfcgal.h.in" generated/ogr_sfcgal.h @ONLY)
include(cmake/sources.cmake)
include(cmake/dependencies.cmake)
set(MITAB_PROJ_TARGET proj sqlite3)
find_package(Threads REQUIRED)
add_library(mitab SHARED src/mitab_capi.cpp
  ${MITAB_SOURCES} ${OGR_SOURCES} ${GENERIC_SOURCES} ${CPL_SOURCES} ${CORE_SOURCES} ${JSON_SOURCES})
target_include_directories(mitab PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}/generated"
  "${GDAL_ROOT}/port" "${GDAL_ROOT}/ogr" "${GDAL_ROOT}/gcore"
  "${GDAL_ROOT}/ogr/ogrsf_frmts" "${GDAL_ROOT}/ogr/ogrsf_frmts/mitab"
  "${GDAL_ROOT}/ogr/ogrsf_frmts/geojson/libjson"
  "${GDAL_ROOT}/alg" "${GDAL_ROOT}/apps" "${GDAL_ROOT}/third_party" "${GDAL_ROOT}/third_party/fast_float"
  "${GDAL_ROOT}/gcore/multidim" "${GDAL_ROOT}/ogr/ogrsf_frmts/gml"
  ${PROJ_INCLUDE_DIR})
target_compile_definitions(mitab PRIVATE GDAL_COMPILATION MITAB_USE_OFTDATETIME HAVE_MITAB MITAB_CAPI_BUILD
  INST_DATA="${GDAL_ROOT}/gcore/data" HAVE_DECL_INFINITY HAVE_DECL_ISINF HAVE_DECL_ISNAN HAVE_DECL_NAN
)
target_compile_definitions(mitab PRIVATE PROJ_STATIC)
target_link_libraries(mitab PRIVATE ${MITAB_PROJ_TARGET} Threads::Threads ${CMAKE_DL_LIBS})
if(MSVC)
 target_compile_options(mitab PRIVATE /Gy /Gw /bigobj /utf-8)
 target_link_options(mitab PRIVATE /OPT:REF /OPT:ICF)
 target_link_libraries(mitab PRIVATE ws2_32 advapi32 shell32 shlwapi)
elseif(MINGW)
 target_compile_options(mitab PRIVATE -ffunction-sections -fdata-sections)
 target_link_options(mitab PRIVATE -Wl,--gc-sections -Wl,--no-undefined)
 target_link_libraries(mitab PRIVATE ws2_32 advapi32 shell32 shlwapi)
elseif(UNIX)
 target_compile_options(mitab PRIVATE -ffunction-sections -fdata-sections)
 target_link_options(mitab PRIVATE -Wl,--gc-sections -Wl,--no-undefined "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/exports.map")
endif()
set_source_files_properties("${GDAL_ROOT}/ogr/ogr2gmlgeometry.cpp" PROPERTIES INCLUDE_DIRECTORIES "${GDAL_ROOT}/ogr/ogrsf_frmts/gmlutils")

include(CTest)
if(BUILD_TESTING)
  add_executable(mitab_smoke tests/smoke.cpp)
  target_include_directories(mitab_smoke PRIVATE src)
  target_link_libraries(mitab_smoke PRIVATE mitab)
  add_test(NAME roundtrip COMMAND mitab_smoke "${CMAKE_CURRENT_BINARY_DIR}/test-data")
endif()
if(BUILD_TESTING AND MSVC)
  target_compile_options(mitab_smoke PRIVATE /utf-8)
endif()

if(TARGET mitab_smoke)
  set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT mitab_smoke)
  set_target_properties(mitab_smoke PROPERTIES
    VS_DEBUGGER_COMMAND_ARGUMENTS "\"${CMAKE_BINARY_DIR}/test-data\""
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:mitab_smoke>"
    VS_DEBUGGER_ENVIRONMENT "PROJ_DATA=${CMAKE_BINARY_DIR}/proj/data")
  set_tests_properties(roundtrip PROPERTIES ENVIRONMENT "PROJ_DATA=${CMAKE_BINARY_DIR}/proj/data")
endif()

# Prevent Windows SDK min/max macro conflicts
if(WIN32)
    target_compile_definitions(mitab PRIVATE NOMINMAX)
endif()

# Standalone MITAB: disable GDAL DLL exports
if(WIN32)
    target_compile_definitions(mitab PRIVATE
        CPL_DISABLE_DLL
        NOMINMAX
    )
endif()

# MITAB_STANDALONE_LINK_FIX
if(MSVC)
    target_compile_definitions(mitab PRIVATE
        CPL_DISABLE_DLL
        NOMINMAX
    )

    get_target_property(_mitab_sources mitab SOURCES)

    list(FILTER _mitab_sources EXCLUDE
        REGEX "gdalthreadsafedataset[.]cpp$")

    set_property(TARGET mitab
        PROPERTY SOURCES "${_mitab_sources}")

    set_target_properties(mitab PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS OFF
    )

    target_link_options(mitab PRIVATE
        /INCREMENTAL:NO
        /OPT:REF
        /OPT:NOICF
    )
endif()

# MITAB_STANDALONE_LINK_FIX_2
if(MSVC)
    target_sources(mitab PRIVATE
        "${GDAL_ROOT}/ogr/ogr_wkb.cpp"
        "${GDAL_ROOT}/ogr/ogrsf_frmts/geojson/libjson/debug.c"
        "src/mitab_compat.cpp"
    )
endif()

 target_sources(mitab PRIVATE src/mitab_capi.h "${GDAL_ROOT}/ogr/ogrsf_frmts/mitab/mitab.h" "${GDAL_ROOT}/ogr/ogrsf_frmts/mitab/mitab_priv.h")
 source_group("API" FILES src/mitab_capi.cpp src/mitab_capi.h src/mitab_compat.cpp)
 source_group("MITAB" FILES ${MITAB_SOURCES} "${GDAL_ROOT}/ogr/ogrsf_frmts/mitab/mitab.h" "${GDAL_ROOT}/ogr/ogrsf_frmts/mitab/mitab_priv.h")
 if(BUILD_TESTING)
   add_executable(mitab_benchmark tests/benchmark.cpp)
   target_include_directories(mitab_benchmark PRIVATE src)
   target_link_libraries(mitab_benchmark PRIVATE mitab)
   add_executable(mitab_edit_test tests/edit.cpp)
   target_include_directories(mitab_edit_test PRIVATE src)
   target_link_libraries(mitab_edit_test PRIVATE mitab)
   add_test(NAME edit_roundtrip COMMAND mitab_edit_test "${CMAKE_BINARY_DIR}/edit-test")
 endif()

# MITAB_ENCODING_TESTS
if(BUILD_TESTING)
  add_executable(mitab_encoding_test tests/encoding.cpp)
  target_include_directories(mitab_encoding_test PRIVATE src)
  target_link_libraries(mitab_encoding_test PRIVATE mitab)
  if(MSVC)
    target_compile_options(mitab_encoding_test PRIVATE /utf-8)
  endif()
  foreach(fmt tab mif)
    add_test(NAME encoding_${fmt} COMMAND mitab_encoding_test "${CMAKE_CURRENT_BINARY_DIR}/encoding-test" ${fmt})
    set_tests_properties(encoding_${fmt} PROPERTIES ENVIRONMENT "PROJ_DATA=${CMAKE_BINARY_DIR}/proj/data")
  endforeach()
  set_target_properties(mitab_encoding_test PROPERTIES VS_DEBUGGER_COMMAND_ARGUMENTS "\"${CMAKE_CURRENT_BINARY_DIR}/encoding-test\" tab")
endif()
