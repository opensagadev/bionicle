// from matohero src/nu2api/nu3d/pc/shadergen_tables.cpp
#include "nu2api/nu3d/shadergen.h"

/* The shader generator's text (the PS2-style HLSL source it writes, one line per string; the
 * loops in shadergen.cpp append a table and a newline for each string). */

const char *shadergen_strings_619e00[32] = {
    "float4x4 mtxWorld                 : SEMANTIC_MTXWORLD;",
    "float4 MaterialColor              : SEMANTIC_MATERIALCOLOR;",
    "float4 AlphaAnimUV                : SEMANTIC_ALPHAANIMUV;",
    "float4 BumpAnimUV                 : SEMANTIC_BUMPANIMUV;",
    "float  fFloorLevelY               : SEMANTIC_FLOORLEVELY;",
    "float3 hdrLight1                  : SEMANTIC_HDRLIGHT1;",
    "float1 hdrLight1Falloff           : SEMANTRIC_HDRLIGHTFALLOFF1;",
    "float4 CameraPosition             : SEMANTIC_CAMERAPOSITION;",
    "",
    "shared matrix mtxView             : SEMANTIC_MTXVIEW;",
    "shared matrix mtxProjection       : SEMANTIC_MTXPROJECTION;",
    "shared float4x4 mtxViewProjection : SEMANTIC_MTXVIEWPROJECTION;",
    "shared float4 AmbientColor        : SEMANTIC_AMBIENTCOLOR;",
    "shared float3 colorLight0         : SEMANTIC_COLORLIGHT0;",
    "shared float3 colorLight1         : SEMANTIC_COLORLIGHT1;",
    "shared float3 colorLight2         : SEMANTIC_COLORLIGHT2;",
    "shared float3 dirLight0           : SEMANTIC_DIRLIGHT0;",
    "shared float3 dirLight1           : SEMANTIC_DIRLIGHT1;",
    "shared float3 dirLight2           : SEMANTIC_DIRLIGHT2;",
    "",
    "texture textureDiffuse            : SEMANTIC_TEXTUREDIFFUSE;",
    "",
    "sampler samplerDiffuse =  sampler_state",
    "{",
    "\tTexture = <textureDiffuse>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = Linear;",
    "\tAddressU  = WRAP;",
    "\tAddressV  = WRAP;",
    "};",
    "",
};

const char *shadergen_strings_619e80[9] = {
    "texture textureBump : SEMANTIC_TEXTUREBUMP;",
    "sampler samplerBump =  sampler_state",
    "{",
    "\tTexture = <textureBump>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = Linear;",
    "};",
    "",
};

const char *shadergen_strings_619ea4[1] = {
    "float4x3 mtxSkinMatrix[16] : SEMANTIC_MTXSKINMATRIX;",
};

const char *shadergen_strings_619ea8[23] = {
    "texture textureBump : SEMANTIC_TEXTUREBUMP;",
    "sampler samplerBump = sampler_state",
    "{",
    "\tTexture = <textureBump>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = Linear;",
    "\tAddressU  = WRAP;",
    "\tAddressV  = WRAP;",
    "};",
    "",
    "texture textureEnv : SEMANTIC_TEXTUREENVCUBE;",
    "samplerCUBE samplerEnv = sampler_state",
    "{",
    "\tTexture = <textureEnv>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = Linear;",
    "\tAddressU = CLAMP;",
    "\tAddressV = CLAMP;",
    "\tAddressW = CLAMP;",
    "};",
    "",
};

const char *shadergen_strings_619f04[12] = {
    "texture textureBackBuffer : SEMANTIC_TEXTURE_ENVBACKBUFFER;",
    "",
    "float4x4 mtxEnvMtx : SEMANTIC_MTXENVIRONMENT;",
    "float EnviromentMapStrenth : SEMANTIC_ENVIROMENTMAPSTRENGTH;",
    "",
    "sampler samplerBackBuffer =  sampler_state",
    "{",
    "\tTexture = <textureBackBuffer>;",
    "\tAddressU  = WRAP;",
    "\tAddressV  = WRAP;",
    "};",
    "",
};

const char *shadergen_strings_619f34[4] = {
    "struct PSOUT",
    "{",
    "\tfloat4 Color[1]\t: COLOR0; // Backbuffer colour.",
    "};",
};

const char *shadergen_strings_619f44[4] = {
    "struct PSOUT",
    "{",
    "\tfloat4 Color[2]\t: COLOR; // Backbuffer colour, MRT colour.",
    "};",
};

const char *shadergen_strings_619f54[13] = {
    "float3 Compute3DiffuseLights(float3 Normal)",
    "{",
    "\t// diffuse term for: 3 directional lights + 3 colors + ambient",
    "\t",
    "\tfloat3 Lighting;",
    "\t",
    "\tLighting.xyz  = max(0, dot(dirLight0.xyz, Normal)) * colorLight0.xyz;",
    "\tLighting.xyz += max(0, dot(dirLight1.xyz, Normal)) * colorLight1.xyz;",
    "\tLighting.xyz += max(0, dot(dirLight2.xyz, Normal)) * colorLight2.xyz;",
    "\tLighting.xyz += AmbientColor.xyz;",
    "\t",
    "\treturn Lighting;",
    "}",
};

const char *shadergen_strings_619f88[13] = {
    "\t// Apply per pixel lighting from 1 light",
    "\tfloat3 Lighting;",
    "\tLighting  = max(0, dot(pinput.Light0, BumpPixel.xyz)) * colorLight0.xyz;",
    "\tLighting += AmbientColor.xyz;",
    "\tpoutput.Color[0].xyz *= Lighting;",
    "\t",
    "\t// Apply per pixel lighting from 2 lights",
    "\tfloat3 Lighting;",
    "\tLighting  = max(0, dot(pinput.Light0, BumpPixel.xyz)) * colorLight0.xyz;",
    "\tLighting += max(0, dot(pinput.Light1, BumpPixel.xyz)) * colorLight1.xyz;",
    "\tLighting += AmbientColor.xyz;",
    "\tpoutput.Color[0].xyz *= Lighting;",
    "\t",
};

const char *shadergen_strings_619fbc[8] = {
    "\t// Apply per pixel lighting from 3 lights",
    "\tfloat3 Lighting;",
    "\tLighting  = max(0, dot(normalize(pinput.Light0), BumpPixel.xyz)) * colorLight0.xyz;",
    "\tLighting += max(0, dot(normalize(pinput.Light1), BumpPixel.xyz)) * colorLight1.xyz;",
    "\tLighting += max(0, dot(normalize(pinput.Light2), BumpPixel.xyz)) * colorLight2.xyz;",
    "\tLighting += AmbientColor.xyz;",
    "\tpoutput.Color[0].xyz *= Lighting;",
    "\t",
};

const char *shadergen_strings_619fdc[4] = {
    "\t// Modulate surface normal",
    "\tfloat3 Binormal = cross(pinput.Tangent, pinput.Normal.xyz);",
    "\tfloat3 N = pinput.Normal.xyz * BumpPixel.z + pinput.Tangent * BumpPixel.x + Binormal * BumpPixel.y;",
    "",
};

const char *shadergen_strings_619fec[3] = {
    "\t// Modulate surface normal",
    "\tfloat3 N = pinput.Normal.xyz * BumpPixel.z + pinput.Tangent * BumpPixel.x + pinput.Binormal * BumpPixel.y;",
    "",
};

const char *shadergen_strings_619ff8[4] = {
    "\t// Calculate environment map contribution",
    "\tfloat3 Reflection = -reflect(pinput.Incident, N);",
    "\tfloat4 embm = texCUBE(samplerEnv, Reflection);",
    "\t",
};

const char *shadergen_strings_61a008[4] = {
    "\t//\tOutput tangent and incident vector",
    "\toutput.Tangent = Tan;",
    "\toutput.Incident = normalize(CameraPosition.xyz - worldPos.xyz);",
    "\t",
};

const char *shadergen_strings_61a018[5] = {
    "\t//\tOutput tangent binormal and incident vector",
    "\toutput.Tangent = Tan;",
    "\toutput.Binormal = Bin;",
    "\toutput.Incident = normalize(CameraPosition.xyz - worldPos.xyz);",
    "\t",
};

const char *shadergen_strings_61a02c[4] = {
    "\t//\tTangent space matrix",
    "\tfloat3x3 matT = float3x3(Tan, Bin, Normal);",
    "\tmatT = transpose(matT);",
    "\t",
};

const char *shadergen_strings_61a03c[5] = {
    "\toutput.Light0 = mul(dirLight0, matT);", "\t", "\toutput.Light0 = mul(dirLight0, matT);",
    "\toutput.Light1 = mul(dirLight1, matT);", "\t",
};

const char *shadergen_strings_61a050[4] = {
    "\toutput.Light0 = mul(dirLight0, matT);",
    "\toutput.Light1 = mul(dirLight1, matT);",
    "\toutput.Light2 = mul(dirLight2, matT);",
    "\t",
};

const char *shadergen_strings_61a060[3] = {
    "\tfloat4 spec = saturate((tex2D(samplerSpecular, pinput.UVspec.xy) * SpecularStrength) * 2.0f);",
    "\tpoutput.Color[0].xyz += spec.xyz;",
    "\t",
};

const char *shadergen_strings_61a06c[1] = {
    "\toutput.UVspec.xy = mul( Normal, mtxSpecularMatrix);\toutput.UVspec.xy += 0.5f;\t",
};

const char *shadergen_strings_61a070[4] = {
    "\t// vertex lighting",
    "\toutput.Color[0].xyz *= Compute3DiffuseLights(Normal);",
    "\toutput.Color[0].w = input.Diffuse.w;",
    "\t",
};

const char *shadergen_strings_61a080[4] = {
    "\t// fresnel",
    "\tfloat3 I = normalize(worldPos - CameraPosition);",
    "\toutput.ReflectionFactor = min(fresnelBias + fresnelScale * pow(1 + dot(I, Normal), fresnelPower), 0.5f);",
    "\t",
};

const char *shadergen_strings_61a090[9] = {
    "float4x4 mtxSpecularMatrix : SEMANTIC_MTXSPECULARMATRIX;",
    "float SpecularStrength : SEMANTIC_SPECULARSTRENGTH;",
    "texture textureSpecular : SEMANTIC_TEXTURESPECULAR;",
    "sampler samplerSpecular =  sampler_state",
    "{",
    "    Texture = <textureSpecular>;",
    "    AddressU  = CLAMP;",
    "    AddressV  = CLAMP;",
    "};",
};

const char *shadergen_strings_61a0b4[5] = {
    "\t// HDR overbrighten.",
    "\tfloat bright = clamp((hdrLight1Falloff - pinput.LightDist) / hdrLight1Falloff, 0, 1) * 5.0f;",
    "\tpoutput.Color[0].x *= (1.0f + bright);",
    "\tpoutput.Color[0].y *= (1.0f + bright);",
    "\tpoutput.Color[0].z *= (1.0f + bright);",
};

const char *shadergen_strings_61a0c8[8] = {
    "texture textureEnviromentCUBE : SEMANTIC_TEXTUREENVIROMENTCUBE;",
    "samplerCUBE samplerEnviromentCUBE = sampler_state ",
    "{ ",
    "\tTexture = (textureEnviromentCUBE); ",
    "};",
    "float3 PlayerPosition : SEMANTIC_PLAYERPOSITION;",
    "float4 LegoParameters : SEMANTIC_LEGOPARAMETERS;",
    "",
};

const char *shadergen_strings_61a0e8[8] = {
    "\t// Lego plastic...",
    "\toutput.View = normalize(worldPos - CameraPosition);",
    "\tCameraPosition.y -= 0.5f;",
    "\tfloat3 camnew = PlayerPosition - CameraPosition;",
    "\tcamnew = normalize(camnew) * 0.5f;",
    "\tcamnew = PlayerPosition - camnew;",
    "\toutput.LocalView = normalize(camnew - worldPos);",
    "\t",
};

const char *shadergen_strings_61a108[22] = {
    "\t// Lego plastic pixel shader from here...",
    "\tfloat3 reflColor;",
    "\tfloat KrMax = LegoParameters.y;",
    "\tfloat KrMin = LegoParameters.x;",
    "\tfloat fres;",
    "\t",
    "\tfloat3 Vu = normalize(pinput.LocalView);",
    "\tfloat3 Nu = normalize(pinput.Normal.xyz);",
    "\tfloat3 V = normalize(pinput.View); ",
    "\t",
    "\t// Compute strength of fresnel effect for given angle.",
    "\tfloat vdn = 1.0 - abs(dot(V,Nu));",
    "\tfres = KrMin + (KrMax - KrMin) * smoothstep(LegoParameters.z, LegoParameters.w, vdn);",
    "\t// Compute reflected eye vector.",
    "\tfloat3 reflVect = -reflect(Vu,Nu);",
    "\t// Look up reflected vector in cube map and return sampled reflected colour scaled by fresnel term.",
    "\treflColor = fres * texCUBE(samplerEnviromentCUBE,reflVect).xyz;",
    "\t// Add in reflection colour.",
    "\tpoutput.Color[0].xyz += reflColor.xyz;",
    "\tpoutput.Color[0].xyz *= 0.5f;",
    "\t// ...to here",
    "\t",
};

const char *shadergen_strings_61a160[3] = {
    "\t// Pixel lighting...",
    "\tpoutput.Color[0].xyz *= Compute3DiffuseLights(pinput.Normal.xyz);",
    "\t",
};

const char *shadergen_strings_61a16c[9] = {
    "// ---------------------------------------------",
    "// sphere enviroment mapping function",
    "// ---------------------------------------------",
    "float2 ComputeEnvMapVector(float4 wpos, float3 normal, float4 campos)",
    "{",
    "\tfloat3 Temp = mul( normal, (float3x3)mtxEnvMtx);",
    "\treturn ( Temp );",
    "}",
};

const char *shadergen_strings_61a190[17] = {
    "\t// Skinning",
    "\tfloat4 worldPos, Temp;",
    "\tfloat3 Normal;",
    "\tfloat4 Temp2 = input.Weights.x + input.Weights.y;",
    "\tTemp2 = 1.0f - Temp2;",
    "\t",
    "\t// Skin position",
    "\tTemp.xyz = mul(input.Position, mtxSkinMatrix[input.BlendIndices.x]);",
    "\tworldPos.xyz = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(input.Position, mtxSkinMatrix[input.BlendIndices.y]);",
    "\tworldPos.xyz += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(input.Position, mtxSkinMatrix[input.BlendIndices.z]);",
    "\tworldPos.xyz += (Temp.xyz * Temp2.xyz);",
    "\tworldPos.w = 1.0f;",
    "\t",
};

const char *shadergen_strings_61a1d4[11] = {
    "\t// Skin normal",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.x]);",
    "\tNormal.xyz = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.y]);",
    "\tNormal.xyz += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.z]);",
    "\tNormal.xyz += (Temp.xyz * Temp2);",
    "\tNormal = normalize(Normal);",
    "\t",
};

const char *shadergen_strings_61a200[11] = {
    "\t// Skin tangent",
    "\tTemp.xyz = mul(input.Tangent, (float3x3)mtxSkinMatrix[input.BlendIndices.x]);",
    "\tfloat3 Tan = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(input.Tangent, (float3x3)mtxSkinMatrix[input.BlendIndices.y]);",
    "\tTan += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(input.Tangent, (float3x3)mtxSkinMatrix[input.BlendIndices.z]);",
    "\tTan += (Temp.xyz * Temp2);",
    "\tTan = normalize(Tan);",
    "\t",
};

const char *shadergen_strings_61a22c[3] = {
    "\t// Skin binormal",
    "\tfloat3 Bin = cross(Tan, Normal);",
    "\t",
};

const char *shadergen_strings_61a238[12] = {
    "\t// Skin binormal",
    "\tTemp.xyz = mul(input.Binormal, (float3x3)mtxSkinMatrix[input.BlendIndices.x]);",
    "\tfloat3 Bin = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(input.Binormal, (float3x3)mtxSkinMatrix[input.BlendIndices.y]);",
    "\tBin += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(input.Binormal, (float3x3)mtxSkinMatrix[input.BlendIndices.z]);",
    "\tBin += (Temp.xyz * Temp2);",
    "\tBin = normalize(Bin);",
    "\t",
};

const char *shadergen_strings_61a268[19] = {
    "\t//  Blending",
    "\tfloat4 worldPos, Temp;",
    "\tfloat3 Normal;",
    "\tfloat4 Temp2 = input.Weights.x + input.Weights.y;",
    "\tTemp2 = 1.0f - Temp2;",
    "\tfloat4 blending = input.Position;",
    "\tblending.xyz += input.BlendOffsets0.xyz;",
    "\t",
    "\t// position",
    "\tTemp.xyz = mul(blending, mtxSkinMatrix[input.BlendIndices.x]);",
    "\tworldPos.xyz = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(blending, mtxSkinMatrix[input.BlendIndices.y]);",
    "\tworldPos.xyz += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(blending, mtxSkinMatrix[input.BlendIndices.z]);",
    "\tworldPos.xyz += (Temp.xyz * Temp2.xyz);",
    "\tworldPos.w = 1.0f;",
    "\t",
};

const char *shadergen_strings_61a2b4[10] = {
    "\t// Normal blend",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.x]);",
    "\tNormal.xyz = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.y]);",
    "\tNormal.xyz += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.z]);",
    "\tNormal.xyz += (Temp.xyz * Temp2);",
    "\t",
};

const char *shadergen_strings_61a2dc[7] = {
    "\t// Shadow map",
    "\toutput.UVshadow1 = mul( worldPos, mtxShadowMapTransform1);",
    "\t// Face Attenuation - performs back face culling of shadow receive!",
    "\tfloat3 Shadow_Atten;",
    "\tShadow_Atten = mul( input.Normal, (float3x3)mtxShadowLightWorld1 );",
    "\toutput.UVshadow2.x = max( 0.0f, -Shadow_Atten.zzzz );",
    "\t",
};

const char *shadergen_strings_61a2f8[6] = {
    "\t// Shadow code",
    "\tfloat4\tShadow_Atten = pinput.UVshadow1.w <= 0.0 ? 1.0 : tex2Dproj( ShadowMapSampler, pinput.UVshadow1 );",
    "\tShadow_Atten = ( 1.0f - Shadow_Atten ) * pinput.UVshadow2.x;",
    "\tShadow_Atten *= tex2Dproj( ShadowAttenMapSampler, pinput.UVshadow1 );",
    "\tpoutput.Color[0].xyz *= 1.00f - ( 0.25f * Shadow_Atten );",
    "\t",
};

const char *shadergen_strings_61a310[26] = {
    "float4x4 mtxShadowMapTransform1 : SEMANTIC_MTXSHADOWMAPTRANSFORM1;",
    "float4x4 mtxShadowLightWorld1 : SEMANTIC_MTXSHADOWLIGHTWORLD1;",
    "texture ShadowMap : SEMANTIC_SHADOWMAP;",
    "sampler ShadowMapSampler = sampler_state",
    "{",
    "    Texture = <ShadowMap>;",
    "    MinFilter = Linear;",
    "    MagFilter = Linear;",
    "    MipFilter = None;",
    "    AddressU  = Border;",
    "    AddressV  = Border;",
    "\tBorderColor = 0xffffffff;",
    "};",
    "",
    "texture ShadowAttenMap : SEMANTIC_SHADOWATTENMAP;",
    "sampler ShadowAttenMapSampler = sampler_state",
    "{",
    "\tTexture = <ShadowAttenMap>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = None;",
    "\tAddressU  = Border;",
    "\tAddressV  = Border;",
    "\tBorderColor = 0x00000000;",
    "};",
    "",
};

const char *shadergen_strings_61a378[4] = {
    "\tfloat2 duv = pinput.UV01.xy;",
    "\tfloat4 DiffuseColor = tex2D( samplerDiffuse, duv );",
    "\tfloat4 Reflection\t= tex2D( samplerBackBuffer, pinput.UVemap );",
    "\tpoutput.Color[0]= pinput.Color[0] * ( ( Reflection * EnviromentMapStrenth * 2.0f ) + DiffuseColor ) * 2.0f + Reflection * 0.23f;",
};

const char *shadergen_strings_61a388[2] = {
    "\tfloat4 Reflection\t= tex2D( samplerBackBuffer, pinput.UVemap );",
    "\tpoutput.Color[0]= pinput.Color[0] * ( Reflection * EnviromentMapStrenth );",
};

const char *shadergen_strings_61a390[10] = {
    "\t// Glass refraction",
    "\toutput.Color[0].xyz = MaterialColor.xyz;",
    "   output.Color[0].w = input.Diffuse.w;",
    "\tfloat3 screenNormal = mul(Normal, mtxViewProjection);",
    "\tfloat w2 = max(0.0001, abs(output.Position.w));",
    "\toutput.UVglass.x = output.Position.x / w2;",
    "\toutput.UVglass.y = -output.Position.y / w2;",
    "\toutput.UVglass += screenNormal.xy * GlassStrength;",
    "\toutput.UVglass = saturate((output.UVglass * 0.5f) + 0.5f);",
    "\t",
};

const char *shadergen_strings_61a3b8[8] = {
    "\t// Glass refraction",
    "\toutput.Color[0].xyz = MaterialColor.xyz;",
    "   output.Color[0].w = input.Diffuse.w;",
    "\tfloat3 screenNormal = mul(Normal, mtxViewProjection);",
    "\toutput.UVglass2.xyz = output.Position.xyw;",
    "\toutput.UVglass2.xy += screenNormal.xy * GlassStrength * output.UVglass2.zz;",
    "\toutput.UVglass2.y = -output.UVglass2.y;",
    "\toutput.UVglass2.xy = 0.5 * (output.UVglass2.xy + output.UVglass2.zz);\t",
};

const char *shadergen_strings_61a3d8[6] = {
    "\t// Water refraction",
    "\tfloat w2 = max(0.0001, abs(output.Position.w));",
    "\toutput.UVglass = ( output.Position.xy + RefractStrength * WaterAttributes.z * mtxWaterTable[input.Index].xy ) / w2;",
    "\toutput.UVglass.y = -output.UVglass.y;",
    "\toutput.UVglass = saturate((output.UVglass * 0.5f) + 0.5f);",
    "\t",
};

const char *shadergen_strings_61a3f0[5] = {
    "\t// Water refraction",
    "\toutput.UVglass2.xy = output.Position.xy + RefractStrength * WaterAttributes.z * mtxWaterTable[input.Index].xy;",
    "\toutput.UVglass2.y = -output.UVglass2.y;",
    "\toutput.UVglass2.z = output.Position.w;",
    "\toutput.UVglass2.xy = 0.5 * (output.UVglass2.xy + output.UVglass2.zz);\t",
};

const char *shadergen_strings_61a404[4] = {
    "\t// Glass refraction",
    "\tpoutput.Color[0].xyz *= tex2D(samplerBackBuffer, pinput.UVglass);",
    "\tpoutput.Color[0].w = saturate(poutput.Color[0].w * 2.0f);",
    "\t",
};

const char *shadergen_strings_61a414[4] = {
    "\t// Glass refraction",
    "\tfloat2 screenCoord = pinput.UVglass2.xy/pinput.UVglass2.z;\tpoutput.Color[0].xyz *= tex2D(samplerBackBuffer, screenCoord);",
    "\tpoutput.Color[0].w = saturate(poutput.Color[0].w * 2.0f);",
    "\t",
};

const char *shadergen_strings_61a424[7] = {
    "\t// Water refraction",
    "\tfloat2 wuv = pinput.UV01.xy;",
    "\tpoutput.Color[0] = tex2D(samplerBackBuffer, pinput.UVglass);",
    "\tfloat4 dc = tex2D(samplerWater, wuv);",
    "\tpoutput.Color[0].xyz = saturate(lerp(poutput.Color[0].xyz, dc.xyz, saturate(dc.w * 1.5f)));",
    "\tpoutput.Color[0].w = saturate(pinput.Color[0].w * 2.0f);",
    "\t",
};

const char *shadergen_strings_61a440[7] = {
    "\t// Water refraction",
    "\tfloat2 wuv = pinput.UV01.xy;",
    "\tfloat2 screenCoord = pinput.UVglass2.xy/pinput.UVglass2.z;\tpoutput.Color[0] = tex2D(samplerBackBuffer, screenCoord);",
    "\tfloat4 dc = tex2D(samplerWater, wuv);",
    "\tpoutput.Color[0].xyz = saturate(lerp(poutput.Color[0].xyz, dc.xyz, saturate(dc.w * 1.5f)));",
    "\tpoutput.Color[0].w = saturate(pinput.Color[0].w * 2.0f);",
    "\t",
};

const char *shadergen_strings_61a45c[7] = {
    "\t// Water refraction with embm",
    "\tfloat2 wuv = pinput.UV01.xy;",
    "\tpoutput.Color[0] = tex2D(samplerBackBuffer, pinput.UVglass);",
    "\tfloat4 dc = 2.0f * pinput.Color[0] * tex2D(samplerWater, wuv);",
    "\tpoutput.Color[0].xyz = saturate((embm * 0.45f - 0.225f) + lerp(poutput.Color[0].xyz, dc.xyz, pinput.Color[0].w * 1.2f));",
    "\tpoutput.Color[0].w = 1.0f;",
    "\t",
};

const char *shadergen_strings_61a478[7] = {
    "\t// Water refraction with embm",
    "\tfloat2 wuv = pinput.UV01.xy;",
    "\tfloat2 screenCoord = pinput.UVglass2.xy/pinput.UVglass2.z;\tpoutput.Color[0] = tex2D(samplerBackBuffer, screenCoord);",
    "\tfloat4 dc = 2.0f * pinput.Color[0] * tex2D(samplerWater, wuv);",
    "\tpoutput.Color[0].xyz = saturate((embm * 0.45f - 0.225f) + lerp(poutput.Color[0].xyz, dc.xyz, pinput.Color[0].w * 1.2f));",
    "\tpoutput.Color[0].w = 1.0f;",
    "\t",
};

const char *shadergen_strings_61a494[4] = {
    "\t// Combine lit material with embm using bumpmap alpha to modulate",
    "\tembm = embm * 1.5f + 0.25f;",
    "\tpoutput.Color[0].xyz = saturate(poutput.Color[0].xyz * lerp(1.0f, embm.xyz, BumpPixel.w));",
    "\t",
};

const char *shadergen_strings_61a4a4[8] = {
    "float GlassStrength : SEMANTIC_GLASSSTRENGTH;",
    "texture textureBackBuffer : SEMANTIC_TEXTURE_GLASSWATERBACKBUFFER;",
    "sampler samplerBackBuffer =  sampler_state",
    "{",
    "    Texture = <textureBackBuffer>;",
    "    AddressU  = CLAMP;",
    "    AddressV  = CLAMP;",
    "};",
};

const char *shadergen_strings_61a4c4[10] = {
    "float GlassStrength : SEMANTIC_GLASSSTRENGTH;",
    "texture textureBackBuffer : SEMANTIC_TEXTURE_GLASSWATERBACKBUFFER;",
    "sampler samplerBackBuffer =  sampler_state",
    "{",
    "    Texture = <textureBackBuffer>;",
    "    AddressU  = CLAMP;",
    "    AddressV  = CLAMP;",
    "    MinFilter = Linear;",
    "    MagFilter = Linear;",
    "};",
};

const char *shadergen_strings_61a4ec[14] = {
    "float4 WaterAttributes : SEMANTIC_WATERATTRIBUTES;",
    "float RefractStrength : SEMANTIC_REFRACTSTRENGTH;",
    "texture textureWater : SEMANTIC_TEXTUREWATER;",
    "sampler samplerWater =  sampler_state",
    "{",
    "\tTexture = <textureWater>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = Linear;",
    "\tAddressU  = WRAP;",
    "\tAddressV  = WRAP;",
    "};",
    "",
    "float4 mtxWaterTable[32] : SEMANTIC_MTXWATERTABLE;",
};

const char *shadergen_strings_61a524[1] = {
    "\tinput.Position.y += 0.5f * mtxWaterTable[input.Index].w;",
};

const char *shadergen_strings_61a528[1] = {
    "\toutput.UV01.xy = input.UV0.xy + AlphaAnimUV.xy + (0.05f * WaterAttributes.z * mtxWaterTable[input.Index].xy);",
};

const char *shadergen_strings_61a52c[1] = {
    "\toutput.UV01.zw = input.UV1.xy + BumpAnimUV.xy + (0.05f * WaterAttributes.z * mtxWaterTable[input.Index].xy);",
};

const char *shadergen_strings_61a530[1] = {
    "technique TECHNIQUE_BUILTSHADER\n{\n    pass P0\n    {\n\t\tVertexShader = compile vs_2_0 VertexShader();\n\t\tPixelShader = compile "
    "ps_2_0 PixelShader();\n    }\n}\n",
};

const char *shadergen_strings_61a534[1] = {
    "technique TECHNIQUE_BUILTSHADER\n{\n    pass P0\n    {\n\t\tVertexShader = compile vs_1_1 VertexShader();\n\t\tPixelShader = compile "
    "ps_1_1 PixelShader();\n    }\n}\n",
};
