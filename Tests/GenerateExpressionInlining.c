#include "../ShaderGraph.h"
#include "../GLSLGenerator/GLSLGenerator.h"
#include "TestUtils/GLSLangCheck.h"
#include <Platform/Logger.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool ShaderContainsNodeTemporary ( const sgGraphHandle Graph, const char *Shader, const sgNodeHandle Node )
	{
	char Name[32];
	if ( snprintf ( Name, sizeof ( Name ), "n%u", sgGetNodeID ( Graph, Node ) ) < 0 )
		return true;
	return strstr ( Shader, Name ) != NULL;
	}

int main ( void )
	{
	char *VertexShader = NULL;
	char *FragmentShader = NULL;
	int TestResult = 0;
	sgGraphHandle Graph = sgCreate ();
	if ( Graph == sgGraphHandle_Invalid )
		{
		LOG_ERROR ( "Failed to create graph" );
		return -1;
		}

	sgNodeHandle Position = sgAddAttribute ( Graph, "Position", sgValueType_Vec4 );
	sgNodeHandle Model = sgAddUniform ( Graph, "Model", sgValueType_Mat4 );
	sgNodeHandle View = sgAddUniform ( Graph, "View", sgValueType_Mat4 );
	sgNodeHandle Projection = sgAddUniform ( Graph, "Projection", sgValueType_Mat4 );
	sgNodeHandle MVP = sgAddFormMVP ( Graph, Model, View, Projection );
	sgNodeHandle TransformPosition = sgAddMultiplicationTyped ( Graph, sgValueType_Mat4, sgValueType_Vec4 );
	sgNodeHandle VertexPosition = sgAddVertexPosition ( Graph );

	sgNodeHandle UV = sgAddAttribute ( Graph, "UV", sgValueType_Vec2 );
	sgNodeHandle Normal = sgAddAttribute ( Graph, "Normal", sgValueType_Vec3 );
	sgNodeHandle Tangent = sgAddAttribute ( Graph, "Tangent", sgValueType_Vec3 );
	sgNodeHandle Bitangent = sgAddAttribute ( Graph, "Bitangent", sgValueType_Vec3 );
	sgNodeHandle WorldPosition = sgAddAttribute ( Graph, "WorldPosition", sgValueType_Vec3 );
	sgNodeHandle Sampler = sgAddUniform ( Graph, "NormalTexture", sgValueType_Sampler2D );
	sgNodeHandle Sample = sgAddTextureSample ( Graph );
	sgNodeHandle SampleXYZ = sgAddSwizzle ( Graph, "xyz", sgValueType_Vec4, sgValueType_Vec3 );
	sgNodeHandle NormalizedNormal = sgAddNormalize ( Graph );
	sgNodeHandle NormalMatrix = sgAddUniform ( Graph, "NormalMatrix", sgValueType_Mat4 );
	sgNodeHandle NormalMatrix3 = sgAddMat3Cast ( Graph );
	sgNodeHandle TransformTangent = sgAddMultiplicationTyped ( Graph, sgValueType_Mat3, sgValueType_Vec3 );
	sgNodeHandle TBN = sgAddTBN ( Graph );
	sgNodeHandle NormalMap = sgAddNormalMap ( Graph );
	sgNodeHandle CameraPosition = sgAddUniform ( Graph, "CameraPosition", sgValueType_Vec3 );
	sgNodeHandle Diffuse = sgAddConstantVec4 ( Graph, 1.0f, 0.2f, 0.2f, 1.0f );
	sgNodeHandle Specular = sgAddConstantVec4 ( Graph, 1.0f, 1.0f, 1.0f, 1.0f );
	sgNodeHandle Shininess = sgAddConstantFloat ( Graph, 32.0f );
	sgNodeHandle Lighting = sgAddBlinnPhongNode ( Graph );
	sgNodeHandle One = sgAddConstantFloat ( Graph, 1.0f );
	sgNodeHandle Color = sgAddVec3ToVec4 ( Graph );
	sgNodeHandle Add = sgAddAddition ( Graph );
	sgNodeHandle FragmentColor = sgAddFragmentColor ( Graph );

	const sgNodeHandle Nodes[] =
		{
		Position, Model, View, Projection, MVP, TransformPosition, VertexPosition,
		UV, Normal, Tangent, Bitangent, WorldPosition, Sampler, Sample, SampleXYZ,
		NormalizedNormal, NormalMatrix, NormalMatrix3, TransformTangent, TBN, NormalMap,
		CameraPosition, Diffuse, Specular, Shininess, Lighting, One, Color, Add, FragmentColor
		};
	for ( unsigned Index = 0; Index < sizeof ( Nodes ) / sizeof ( Nodes[0] ); ++Index )
		{
		if ( Nodes[Index] == sgNodeHandle_Invalid )
			{
			LOG_ERROR ( "Failed to create graph nodes" );
			TestResult = -1;
			goto End;
			}
		}

	if ( sgAddConnection ( Graph, Position, 0, TransformPosition, 1 ) == false ||
	        sgAddConnection ( Graph, MVP, 0, TransformPosition, 0 ) == false ||
	        sgAddConnection ( Graph, TransformPosition, 0, VertexPosition, 0 ) == false ||
	        sgAddConnection ( Graph, Sampler, 0, Sample, 0 ) == false ||
	        sgAddConnection ( Graph, UV, 0, Sample, 1 ) == false ||
	        sgAddConnection ( Graph, Sample, 0, SampleXYZ, 0 ) == false ||
	        sgAddConnection ( Graph, Normal, 0, NormalizedNormal, 0 ) == false ||
	        sgAddConnection ( Graph, NormalMatrix, 0, NormalMatrix3, 0 ) == false ||
	        sgAddConnection ( Graph, NormalMatrix3, 0, TransformTangent, 0 ) == false ||
	        sgAddConnection ( Graph, Tangent, 0, TransformTangent, 1 ) == false ||
	        sgAddConnection ( Graph, NormalizedNormal, 0, TBN, 0 ) == false ||
	        sgAddConnection ( Graph, TransformTangent, 0, TBN, 1 ) == false ||
	        sgAddConnection ( Graph, Bitangent, 0, TBN, 2 ) == false ||
	        sgAddConnection ( Graph, TBN, 0, NormalMap, 0 ) == false ||
	        sgAddConnection ( Graph, SampleXYZ, 0, NormalMap, 1 ) == false ||
	        sgAddConnection ( Graph, Diffuse, 0, Lighting, 0 ) == false ||
	        sgAddConnection ( Graph, Specular, 0, Lighting, 1 ) == false ||
	        sgAddConnection ( Graph, Shininess, 0, Lighting, 2 ) == false ||
	        sgAddConnection ( Graph, NormalMap, 0, Lighting, 3 ) == false ||
	        sgAddConnection ( Graph, WorldPosition, 0, Lighting, 4 ) == false ||
	        sgAddConnection ( Graph, CameraPosition, 0, Lighting, 5 ) == false ||
	        sgAddConnection ( Graph, Bitangent, 0, Color, 0 ) == false ||
	        sgAddConnection ( Graph, One, 0, Color, 1 ) == false ||
	        sgAddConnection ( Graph, Lighting, 0, Add, 0 ) == false ||
	        sgAddConnection ( Graph, Color, 0, Add, 1 ) == false ||
	        sgAddConnection ( Graph, Add, 0, FragmentColor, 0 ) == false )
		{
		LOG_ERROR ( "Failed to connect graph nodes" );
		TestResult = -1;
		goto End;
		}

	if ( sgGenerateGLSL ( Graph, sgGetDefaultGLSLGeneratorOptions (), &VertexShader, &FragmentShader ) == false )
		{
		LOG_ERROR ( "Failed to generate GLSL" );
		TestResult = -1;
		goto End;
		}
	if ( sgTestGLSL ( VertexShader, FragmentShader ) == false )
		{
		LOG_ERROR ( "Generated shader failed to compile" );
		TestResult = -1;
		goto End;
		}

	if ( strstr ( VertexShader, "gl_Position = ( ( u_Projection * u_View * u_Model ) * a_Position );" ) == NULL ||
	        strstr ( FragmentShader, "texture ( u_NormalTexture, v_UV )" ) == NULL ||
	        strstr ( FragmentShader, "EvaluateLights (" ) == NULL ||
	        strstr ( FragmentShader, "FragColor = (" ) == NULL )
		{
		LOG_ERROR ( "Expected operations were not inlined:\n%s\n%s\n", VertexShader, FragmentShader );
		TestResult = -1;
		goto End;
		}

	const sgNodeHandle VertexInlineNodes[] = { MVP, TransformPosition };
	for ( unsigned Index = 0; Index < sizeof ( VertexInlineNodes ) / sizeof ( VertexInlineNodes[0] ); ++Index )
		{
		if ( ShaderContainsNodeTemporary ( Graph, VertexShader, VertexInlineNodes[Index] ) )
			{
			LOG_ERROR ( "Vertex shader contains an inlined-node temporary:\n%s", VertexShader );
			TestResult = -1;
			goto End;
			}
		}

	const sgNodeHandle FragmentInlineNodes[] =
		{
		Sample, SampleXYZ, NormalizedNormal, NormalMatrix3, TransformTangent, TBN,
		NormalMap, Diffuse, Specular, Shininess, Lighting, One, Color, Add
		};
	for ( unsigned Index = 0; Index < sizeof ( FragmentInlineNodes ) / sizeof ( FragmentInlineNodes[0] ); ++Index )
		{
		if ( ShaderContainsNodeTemporary ( Graph, FragmentShader, FragmentInlineNodes[Index] ) )
			{
			LOG_ERROR ( "Fragment shader contains an inlined-node temporary:\n%s", FragmentShader );
			TestResult = -1;
			goto End;
			}
		}

End:
	SAFE_DEL_C ( VertexShader );
	SAFE_DEL_C ( FragmentShader );
	sgDestroy ( Graph );
	return TestResult;
	}
