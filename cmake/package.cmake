# Package protoc-gen-unreal_grpc binary with LICENSE and README.md via CMake's archiver.

get_filename_component(DIST_DIR_ABS "${DIST_DIR}" ABSOLUTE)
set(STAGE "${DIST_DIR_ABS}/stage-${ARTIFACT}")
file(REMOVE_RECURSE "${STAGE}")
file(MAKE_DIRECTORY "${STAGE}" "${DIST_DIR_ABS}")

get_filename_component(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
file(COPY "${BINARY}" "${REPO_ROOT}/LICENSE" "${REPO_ROOT}/README.md" DESTINATION "${STAGE}")
get_filename_component(BIN_NAME "${BINARY}" NAME)

set(OUT_ARCHIVE "${DIST_DIR_ABS}/${ARTIFACT}.${ARCHIVE_EXT}")
if(ARCHIVE_EXT STREQUAL "zip")
    set(TAR_ARGS cf)
    set(FORMAT_ARGS --format=zip)
else()
    set(TAR_ARGS czf)
    set(FORMAT_ARGS "")
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" -E tar ${TAR_ARGS} "${OUT_ARCHIVE}" ${FORMAT_ARGS} -- "${BIN_NAME}" LICENSE README.md
    WORKING_DIRECTORY "${STAGE}"
    RESULT_VARIABLE RC
)
if(NOT RC EQUAL 0)
    message(FATAL_ERROR "Failed to create ${OUT_ARCHIVE}")
endif()

file(REMOVE_RECURSE "${STAGE}")
message(STATUS "Packaged ${OUT_ARCHIVE}")
