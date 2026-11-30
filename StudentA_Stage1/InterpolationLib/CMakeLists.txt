add_library(InterpolationStatic STATIC
    src/Interpolation.cpp
    src/InterpolationTask.cpp
    include/Interpolation.h
    include/InterpolationExceptions.h
    include/InterpolationTask.h
    include/ScopeLogger.h
)

target_include_directories(InterpolationStatic PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(InterpolationStatic PUBLIC cxx_std_20)

if(INTERP_INJECT_FAULT)
    target_compile_definitions(InterpolationStatic PUBLIC INTERP_INJECT_FAULT)
endif()
