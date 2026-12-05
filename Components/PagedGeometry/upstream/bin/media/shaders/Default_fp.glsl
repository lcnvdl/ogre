#define USE_OGRE_FROM_FUTURE
#include <OgreUnifiedShader.h>

SAMPLER2D(texMap, 0);

uniform vec4 fogColour;
uniform vec4 fogParams;

#ifdef ALPHA_TEST
// 1 for geometry fading in with distance, so its dither pattern complements the one fading out
uniform float ditherInvert;
#include "Dither_fp.glsl"
#endif

MAIN_PARAMETERS
IN(vec4 oUV, TEXCOORD0)
IN(vec4 oColour, COLOR)
IN(float oFogCoord, FOG)
MAIN_DECLARATION
{
    gl_FragColor = texture2D(texMap, oUV.xy);
#ifdef ALPHA_TEST
    // distance fades use screen-door transparency, so fading geometry needs no blending or sorting
    float threshold = pgDitherThreshold(gl_FragCoord.xy, ditherInvert);
    if(gl_FragColor.a < 0.5 || oColour.a <= threshold)
        discard;
#endif
    gl_FragColor *= saturate(oColour);
#ifdef USE_FOG
    // FOG_TYPE as in FFPLib_Fog.glsl: 1 exponential, 2 exponential squared, otherwise linear.
    // The exponential modes begin at the start distance and the alpha of the fog colour caps the fog amount.
    float distance = abs(oFogCoord);
#if FOG_TYPE == 1
    float fogf = exp(-max(distance - fogParams.y, 0.0) * fogParams.x);
#elif FOG_TYPE == 2
    float fogExponent = max(distance - fogParams.y, 0.0) * fogParams.x;
    float fogf = exp(-fogExponent * fogExponent);
#else
    float fogf = (fogParams.z - distance) * fogParams.w;
#endif
    float fogAmount = (1.0 - saturate(fogf)) * saturate(fogColour.a);
    gl_FragColor.rgb = mix(gl_FragColor.rgb, fogColour.rgb, fogAmount);
#endif
}
