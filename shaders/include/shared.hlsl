#ifndef SHARED_HLSL
#define SHARED_HLSL

#ifdef __cplusplus
    #include "hlsl++/vector_float_type.h"
    #include "hlsl++/quaternion_type.h"
    #define SHADER_SYNTAX(...)
    #define cbuffer struct
    using namespace hlslpp::interop;
#else
    #define SHADER_SYNTAX(...) __VA_ARGS__
#endif

#endif