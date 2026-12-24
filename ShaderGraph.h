#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <Platform/Platform.h>

BEGIN_C_DECLARATIONS

typedef void *sgNodeHandle;
typedef void *sgGraphHandle;

#define sgGraphHandle_Invalid NULL
#define sgNodeHandle_Invalid NULL

typedef enum
	{
	sgNodeType_Invalid = -1,
	sgNodeType_Attribute = 0,
	sgNodeType_Uniform,
	sgNodeType_Constant,
	sgNodeType_TextureSample,

	sgNodeType_Multiply,
	sgNodeType_Divide,
	sgNodeType_Add,
	sgNodeType_Subtract,
	sgNodeType_Normalize,

	sgNodeType_ComposeVec2,
	sgNodeType_ComposeVec3,
	sgNodeType_ComposeVec4,
	sgNodeType_Swizzle,
	sgNodeType_Mat3Cast,
	sgNodeType_Skinning,
	sgNodeType_TBN,
	sgNodeType_NormalMap,
	sgNodeType_BlinnPhong,
	sgNodeType_VertexPosition,
	sgNodeType_FragmentColor,
	sgNodeType_Vec3ToVec4,
	sgNodeType_FormMVP
	} sgNodeType;

typedef enum
	{
	sgValueType_Float = 0,
	sgValueType_Vec2,
	sgValueType_Vec3,
	sgValueType_Vec4,
	sgValueType_Unsigned,
	sgValueType_UVec2,
	sgValueType_UVec3,
	sgValueType_UVec4,
	sgValueType_Mat3,
	sgValueType_Mat4,
	sgValueType_Sampler2D,
	sgValueType_Void
	} sgValueType;

typedef struct
	{
	union
		{
		float Matrix3[9];
		float Matrix4[16];
		float Float;
		float Vec2[2];
		float Vec3[3];
		float Vec4[4];
		unsigned Unsigned;
		unsigned UVec2[2];
		unsigned UVec3[3];
		unsigned UVec4[4];
		};
	sgValueType Type;
	} sgValue;

sgGraphHandle sgCreate ( void );
void sgClear ( const sgGraphHandle GraphHandle );
void sgDestroy ( const sgGraphHandle GraphHandle );
sgNodeHandle sgAddAttribute ( const sgGraphHandle GraphHandle, const char *Name, const sgValueType Type );
sgNodeHandle sgAddUniform ( const sgGraphHandle GraphHandle, const char *Name, const sgValueType Type );
sgNodeHandle sgAddUniformArray ( const sgGraphHandle GraphHandle, const char *Name, const sgValueType Type, const unsigned Count );

sgNodeHandle sgAddBlinnPhongNode ( const sgGraphHandle GraphHandle );
bool sgSetBlinnPhongLightCount ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle, const unsigned LightCount );
unsigned sgGetBlinnPhongLightCount ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle );

sgNodeHandle sgAddConstant ( const sgGraphHandle GraphHandle, const sgValue Value );
sgNodeHandle sgAddConstantFloat ( const sgGraphHandle GraphHandle, const float Value );
sgNodeHandle sgAddConstantUnsigned ( const sgGraphHandle GraphHandle, const unsigned Value );
sgNodeHandle sgAddConstantVec2 ( const sgGraphHandle GraphHandle, const float X, const float Y );
sgNodeHandle sgAddConstantVec3 ( const sgGraphHandle GraphHandle, const float X, const float Y, const float Z );
sgNodeHandle sgAddConstantVec4 ( const sgGraphHandle GraphHandle, const float X, const float Y, const float Z, const float W );
sgNodeHandle sgAddIdentityMat4 ( const sgGraphHandle GraphHandle );
bool sgSetConstantNodeValue ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle, const sgValue Value );
bool sgGetConstantNodeValue ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle, sgValue *Value );

sgNodeHandle sgAddTextureSample ( const sgGraphHandle GraphHandle );
sgNodeHandle sgAddMultiplication ( const sgGraphHandle GraphHandle );
sgNodeHandle sgAddMultiplicationTyped ( const sgGraphHandle GraphHandle, const sgValueType AType, const sgValueType BType );
sgNodeHandle sgAddAddition ( const sgGraphHandle GraphHandle );
sgNodeHandle sgAddAdditionTyped ( const sgGraphHandle GraphHandle, const sgValueType AType, const sgValueType BType );
sgNodeHandle sgAddNormalize ( const sgGraphHandle GraphHandle );
sgNodeHandle sgAddComposeVector ( const sgGraphHandle GraphHandle, const sgValueType Type, const unsigned ComponentCount );
sgNodeHandle sgAddSwizzle ( const sgGraphHandle GraphHandle, const char *Swizzle, const sgValueType InputType, const sgValueType OutputType );
sgNodeHandle sgAddMat3Cast ( const sgGraphHandle GraphHandle );
sgNodeHandle sgAddSkinning ( const sgGraphHandle GraphHandle );
bool sgSetSkinningBoneCount ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle, const unsigned BoneCount );
unsigned sgGetSkinningBoneCount ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle );
sgNodeHandle sgAddTBN ( const sgGraphHandle GraphHandle );
sgNodeHandle sgAddNormalMap ( const sgGraphHandle GraphHandle );
sgNodeHandle sgAddVertexPosition ( const sgGraphHandle GraphHandle );
sgNodeHandle sgAddFragmentColor ( const sgGraphHandle GraphHandle );
sgNodeHandle sgAddVec3ToVec4 ( const sgGraphHandle GraphHandle );
sgNodeHandle sgAddFormMVP ( const sgGraphHandle GraphHandle, const sgNodeHandle ModelHandle, const sgNodeHandle ViewHandle, const sgNodeHandle ProjectionHandle );
sgNodeHandle sgAddMultiplyMat4ByVec4 ( const sgGraphHandle GraphHandle, const sgNodeHandle Matrix, const sgNodeHandle Vector );
sgNodeHandle sgAddMultiplyMat3ByVec3 ( const sgGraphHandle GraphHandle, const sgNodeHandle Matrix, const sgNodeHandle Vector );

bool sgRemoveNode ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle );
unsigned sgGetNodeCount ( const sgGraphHandle GraphHandle );
unsigned sgGetNodeCountByType ( const sgGraphHandle GraphHandle, const sgNodeType Type );
sgNodeHandle sgFindNodeByIndex ( const sgGraphHandle GraphHandle, const unsigned Index );
sgNodeHandle sgFindNodeByID ( const sgGraphHandle GraphHandle, const unsigned ID );
unsigned sgGetNodeID ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle );
sgNodeType sgGetNodeType ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle );
bool sgSetNodeName ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle, const char *Name );
const char *sgGetNodeName ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle );

bool sgAddConnection ( const sgGraphHandle GraphHandle, const sgNodeHandle FromNodeHandle, const unsigned SourcePinIndex, const sgNodeHandle ToNodeHandle, const unsigned TargetPinIndex );
bool sgRemoveConnection ( const sgGraphHandle GraphHandle, const sgNodeHandle FromNodeHandle, const unsigned SourcePinIndex, const sgNodeHandle ToNodeHandle, const unsigned TargetPinIndex );
bool sgValidateGraph ( const sgGraphHandle GraphHandle );
END_C_DECLARATIONS
