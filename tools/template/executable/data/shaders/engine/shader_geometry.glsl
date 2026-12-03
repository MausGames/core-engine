///////////////////////////////////////////////////////////
//*-----------------------------------------------------*//
//| Part of the Core Engine (https://www.maus-games.at) |//
//*-----------------------------------------------------*//
//| Copyright (c) 2013 Martin Mauersics                 |//
//| Released under the zlib License                     |//
//*-----------------------------------------------------*//
///////////////////////////////////////////////////////////


#if defined(_CORE_GEOMETRY_SHADER_)

    // shader input
    in b_Varying
    {
        flat   mediump vec4 v_v4VarColor;
        smooth mediump vec2 v_av2TexCoord[CORE_NUM_TEXTURES_2D];
        smooth highp   vec4 v_av4LightPos[CORE_NUM_LIGHTS];
        smooth mediump vec4 v_av4LightDir[CORE_NUM_LIGHTS];
        smooth highp   vec3 v_v3TangentPos;
        smooth highp   vec3 v_v3TangentCam;
    }
    In[];

    // shader output
    out b_Varying
    {
        flat   mediump vec4 v_v4VarColor;
        smooth mediump vec2 v_av2TexCoord[CORE_NUM_TEXTURES_2D];
        smooth highp   vec4 v_av4LightPos[CORE_NUM_LIGHTS];
        smooth mediump vec4 v_av4LightDir[CORE_NUM_LIGHTS];
        smooth highp   vec3 v_v3TangentPos;
        smooth highp   vec3 v_v3TangentCam;
    }
    Out;

    // main function
    void GeometryMain();
    void ShaderMain()
    {
        GeometryMain();
    }

#endif