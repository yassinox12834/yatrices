if(YATRICES_BUILD_PYTHON)
    find_package(Python COMPONENTS Interpreter Development.Module)
    if(Python_FOUND)
        find_package(pybind11 CONFIG QUIET)
    endif()

    if(Python_FOUND AND pybind11_FOUND)
        pybind11_add_module(_yatricespy bindings/bindings.cpp)
        target_link_libraries(_yatricespy PRIVATE Yatrices::Engine)

        if(MINGW)
            target_link_options(_yatricespy PRIVATE -static -static-libgcc -static-libstdc++)
        endif()

        install(TARGETS _yatricespy DESTINATION yatricespy)
    else()
        message(WARNING
            "YATRICES_BUILD_PYTHON is ON, but Python or pybind11 was not found, "
            "so the yatricespy module is skipped. Either install pybind11 "
            "(python -m pip install pybind11) and configure again with "
            "-Dpybind11_DIR=<output of: python -m pybind11 --cmakedir>, "
            "or pass -DYATRICES_BUILD_PYTHON=OFF to silence this warning.")
    endif()
endif()

if(YATRICES_BUILD_CAPI)
    add_subdirectory(capi)
endif()
