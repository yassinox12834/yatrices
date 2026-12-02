add_library(yatrices_c SHARED capi.cpp)
target_link_libraries(yatrices_c PRIVATE Yatrices::Engine)
target_include_directories(yatrices_c
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${PROJECT_SOURCE_DIR}/cpp/src
)
target_compile_definitions(yatrices_c PRIVATE
    YATRICES_C_BUILDING
    YATRICES_VERSION_STRING="${PROJECT_VERSION}"
)
set_target_properties(yatrices_c PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

if(MINGW)
    target_link_options(yatrices_c PRIVATE -static -static-libgcc -static-libstdc++)
endif()

install(TARGETS yatrices_c
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)
install(FILES capi.h DESTINATION include/yatrices)
