cmake_minimum_required(VERSION 3.10)
project(PoissonGS_MPI C)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

find_package(MPI REQUIRED)

include(FetchContent)
include(ExternalProject)

# --- TinyExpr ---
FetchContent_Declare(
    tinyexpr
    GIT_REPOSITORY https://github.com/codeplea/tinyexpr.git
    GIT_TAG master
)
FetchContent_MakeAvailable(tinyexpr)

# --- GSL ---
set(GSL_PREFIX "${CMAKE_BINARY_DIR}/deps/gsl")
ExternalProject_Add(
    gsl_external
    URL https://ftp.gnu.org/gnu/gsl/gsl-2.7.tar.gz
    PREFIX ${GSL_PREFIX}
    CONFIGURE_COMMAND ./configure --prefix=${GSL_PREFIX}/install --enable-shared=no
    BUILD_COMMAND make -j4
    INSTALL_COMMAND make install
    BUILD_IN_SOURCE 1
    LOG_DOWNLOAD ON LOG_CONFIGURE ON LOG_BUILD ON LOG_INSTALL ON
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

# --- cJSON ---
set(CJSON_PREFIX "${CMAKE_BINARY_DIR}/deps/cjson")
ExternalProject_Add(
    cjson_external
    GIT_REPOSITORY https://github.com/DaveGamble/cJSON.git
    GIT_TAG v1.7.17
    PREFIX ${CJSON_PREFIX}
    CMAKE_ARGS
        -DCMAKE_INSTALL_PREFIX=${CJSON_PREFIX}/install
        -DENABLE_CJSON_TEST=Off
        -DBUILD_SHARED_LIBS=Off
        -DCMAKE_BUILD_TYPE=Release
        -DCMAKE_POLICY_VERSION_MINIMUM=3.5
    LOG_DOWNLOAD ON LOG_CONFIGURE ON LOG_BUILD ON LOG_INSTALL ON
)

# --- Наш проект ---
add_executable(poisson_gs
    src/main.c
    src/grid.c
    src/gauss_seidel.c
    src/random_init.c
    src/config_parse.c
    ${tinyexpr_SOURCE_DIR}/tinyexpr.c
)

add_dependencies(poisson_gs gsl_external cjson_external)

target_include_directories(poisson_gs PRIVATE
    ${MPI_C_INCLUDE_PATH}
    include
    ${GSL_PREFIX}/install/include
    ${CJSON_PREFIX}/install/include
    ${CJSON_PREFIX}/install/include/cjson
    ${tinyexpr_SOURCE_DIR}
)

target_link_libraries(poisson_gs PRIVATE
    ${MPI_C_LIBRARIES}
    -L${GSL_PREFIX}/install/lib -lgsl -lgslcblas
    -L${CJSON_PREFIX}/install/lib -lcjson
    m
)