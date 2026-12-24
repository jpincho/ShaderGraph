#include "ShaderGraph.h"
#include "ShaderGraphInternal.h"
#include <Platform/Platform.h>
#include <Platform/PointerArray.h>
#include <Platform/Logger.h>

sgGraphHandle sgCreate ( void )
	{
	sgGraph *Graph = calloc ( 1, sizeof ( sgGraph ) );
	if ( Graph == NULL )
		return sgGraphHandle_Invalid;
	PointerArray_Initialize ( &Graph->Nodes );
	PointerArray_Initialize ( &Graph->Connections );
	Graph->NextNodeID = 1;
	return GetHandleFromGraph ( Graph );
	}

void sgClear ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return;

	for ( unsigned Index = 0; Index < Graph->Connections.Count; ++Index )
		{
		sgConnection *Connection = ( sgConnection * ) PointerArray_Get ( &Graph->Connections, Index );
		free ( Connection );
		}
	PointerArray_Clear ( &Graph->Connections );

	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		DestroyNodePinArrays ( Node );
		free ( Node );
		}
	PointerArray_Clear ( &Graph->Nodes );

	Graph->VertexPositionNode = sgNodeHandle_Invalid;
	Graph->FragmentColorNode = sgNodeHandle_Invalid;
	Graph->NextNodeID = 1;
	}

void sgDestroy ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return;
	sgClear ( GraphHandle );
	PointerArray_Destroy ( &Graph->Nodes );
	PointerArray_Destroy ( &Graph->Connections );
	free ( Graph );
	}

sgNodeHandle sgAddAttribute ( const sgGraphHandle GraphHandle, const char *Name, const sgValueType Type )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( ( Graph == NULL ) || ( Name == NULL ) || ( Name[0] == '\0' ) || ( Type == sgValueType_Void ) )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, Name, sgNodeType_Attribute );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Outputs[0], Name, Type );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddUniform ( const sgGraphHandle GraphHandle, const char *Name, const sgValueType Type )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( ( Graph == NULL ) || ( Name == NULL ) || ( Name[0] == '\0' ) || ( Type == sgValueType_Void ) )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, Name, sgNodeType_Uniform );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Outputs[0], Name, Type );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddUniformArray ( const sgGraphHandle GraphHandle, const char *Name, const sgValueType Type, const unsigned Count )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( ( Graph == NULL ) || ( Name == NULL ) || ( Name[0] == '\0' ) || ( Type == sgValueType_Void ) || ( Count == 0 ) )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, Name, sgNodeType_Uniform );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "Index", sgValueType_Unsigned );
	Node->InputCount = 1;
	SetPin ( &Node->Outputs[0], Name, Type );
	Node->OutputCount = 1;
	Node->ArrayCount = Count;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddBlinnPhongNode ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	if ( sgGetNodeCountByType ( GraphHandle, sgNodeType_BlinnPhong ) != 0 )
		{
		LOG_ERROR ( "Only one Blinn Phong node is allowed per graph" );
		return sgNodeHandle_Invalid;
		}
	sgNode *Node = CreateNode ( Graph, "BlinnPhong", sgNodeType_BlinnPhong );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "Diffuse", sgValueType_Vec4 );
	SetPin ( &Node->Inputs[1], "Specular", sgValueType_Vec4 );
	SetPin ( &Node->Inputs[2], "Shininess", sgValueType_Float );
	SetPin ( &Node->Inputs[3], "Normal", sgValueType_Vec3 );
	SetPin ( &Node->Inputs[4], "WorldPosition", sgValueType_Vec3 );
	SetPin ( &Node->Inputs[5], "CameraPosition", sgValueType_Vec3 );
	Node->InputCount = 6;
	SetPin ( &Node->Outputs[0], "Color", sgValueType_Vec4 );
	Node->OutputCount = 1;
	Node->BlinnPhong.LightCount = 8;
	return GetHandleFromNode ( Node );
	}

bool sgSetBlinnPhongLightCount ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle, const unsigned LightCount )
	{
	if ( ( LightCount == 0 ) || ( IsValidNode ( GraphHandle, NodeHandle ) == false ) )
		return false;
	sgNode *Node = GetNodeFromHandle ( NodeHandle );
	if ( Node->Type != sgNodeType_BlinnPhong )
		return false;
	Node->BlinnPhong.LightCount = LightCount;
	return true;
	}

unsigned sgGetBlinnPhongLightCount ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle )
	{
	if ( IsValidNode ( GraphHandle, NodeHandle ) == false )
		return 0;
	sgNode *Node = GetNodeFromHandle ( NodeHandle );
	if ( Node->Type != sgNodeType_BlinnPhong )
		return 0;
	return Node->BlinnPhong.LightCount;
	}

sgNodeHandle sgAddConstant ( const sgGraphHandle GraphHandle, const sgValue Value )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;

	sgNode *Node = CreateNode ( Graph, NULL, sgNodeType_Constant );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	Node->ConstantValue.Value.Type = Value.Type;
	if ( sgSetConstantNodeValue ( GraphHandle, GetHandleFromNode ( Node ), Value ) == false )
		{
		sgRemoveNode ( GraphHandle, GetHandleFromNode ( Node ) );
		return sgNodeHandle_Invalid;
		}
	SetPin ( &Node->Outputs[0], "Value", Value.Type );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddConstantFloat ( const sgGraphHandle GraphHandle, const float Value )
	{
	sgValue NewValue;
	memset ( &NewValue, 0, sizeof ( NewValue ) );
	NewValue.Float = Value;
	NewValue.Type = sgValueType_Float;
	return sgAddConstant ( GraphHandle, NewValue );
	}

sgNodeHandle sgAddConstantUnsigned ( const sgGraphHandle GraphHandle, const unsigned Value )
	{
	sgValue NewValue;
	memset ( &NewValue, 0, sizeof ( NewValue ) );
	NewValue.Unsigned = Value;
	NewValue.Type = sgValueType_Unsigned;
	return sgAddConstant ( GraphHandle, NewValue );
	}

sgNodeHandle sgAddConstantVec2 ( const sgGraphHandle GraphHandle, const float X, const float Y )
	{
	sgValue NewValue;
	memset ( &NewValue, 0, sizeof ( NewValue ) );
	NewValue.Vec2[0] = X;
	NewValue.Vec2[1] = Y;
	NewValue.Type = sgValueType_Vec2;
	return sgAddConstant ( GraphHandle, NewValue );
	}

sgNodeHandle sgAddConstantVec3 ( const sgGraphHandle GraphHandle, const float X, const float Y, const float Z )
	{
	sgValue NewValue;
	memset ( &NewValue, 0, sizeof ( NewValue ) );
	NewValue.Vec3[0] = X;
	NewValue.Vec3[1] = Y;
	NewValue.Vec3[2] = Z;
	NewValue.Type = sgValueType_Vec3;
	return sgAddConstant ( GraphHandle, NewValue );
	}

sgNodeHandle sgAddConstantVec4 ( const sgGraphHandle GraphHandle, const float X, const float Y, const float Z, const float W )
	{
	sgValue NewValue;
	memset ( &NewValue, 0, sizeof ( NewValue ) );
	NewValue.Vec4[0] = X;
	NewValue.Vec4[1] = Y;
	NewValue.Vec4[2] = Z;
	NewValue.Vec4[3] = W;
	NewValue.Type = sgValueType_Vec4;
	return sgAddConstant ( GraphHandle, NewValue );
	}

sgNodeHandle sgAddIdentityMat4 ( const sgGraphHandle GraphHandle )
	{
	sgValue NewValue;
	memset ( &NewValue, 0, sizeof ( NewValue ) );
	NewValue.Matrix4[0] = NewValue.Matrix4[5] = NewValue.Matrix4[10] = NewValue.Matrix4[15] = 1.0f;
	NewValue.Type = sgValueType_Mat4;
	return sgAddConstant ( GraphHandle, NewValue );
	}

bool sgSetConstantNodeValue ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle, const sgValue Value )
	{
	if ( IsValidNode ( GraphHandle, NodeHandle ) == false )
		return false;

	sgNode *Node = GetNodeFromHandle ( NodeHandle );
	if ( Node->Type != sgNodeType_Constant )
		return false;
	switch ( Value.Type )
		{
		case sgValueType_Float:
			snprintf ( Node->Name, sizeof ( Node->Name ), "%g", Value.Float );
			break;
		case sgValueType_Vec2:
			snprintf ( Node->Name, sizeof ( Node->Name ), "vec2 ( %g, %g )", Value.Vec2[0], Value.Vec2[1] );
			break;
		case sgValueType_Vec3:
			snprintf ( Node->Name, sizeof ( Node->Name ), "vec3 ( %g, %g, %g )", Value.Vec3[0], Value.Vec3[1], Value.Vec3[2] );
			break;
		case sgValueType_Vec4:
			snprintf ( Node->Name, sizeof ( Node->Name ), "vec4 ( %g, %g, %g, %g )", Value.Vec4[0], Value.Vec4[1], Value.Vec4[2], Value.Vec4[3] );
			break;
		case sgValueType_Unsigned:
			snprintf ( Node->Name, sizeof ( Node->Name ), "%uu", Value.Unsigned );
			break;
		case sgValueType_UVec2:
			snprintf ( Node->Name, sizeof ( Node->Name ), "uvec2 ( %uu, %uu )", Value.UVec2[0], Value.UVec2[1] );
			break;
		case sgValueType_UVec3:
			snprintf ( Node->Name, sizeof ( Node->Name ), "uvec3 ( %uu, %uu, %uu )", Value.UVec3[0], Value.UVec3[1], Value.UVec3[2] );
			break;
		case sgValueType_UVec4:
			snprintf ( Node->Name, sizeof ( Node->Name ), "uvec4 ( %uu, %uu, %uu, %uu )", Value.UVec4[0], Value.UVec4[1], Value.UVec4[2], Value.UVec4[3] );
			break;
		case sgValueType_Mat3:
			snprintf ( Node->Name, sizeof ( Node->Name ), "mat3" );
			break;
		case sgValueType_Mat4:
			snprintf ( Node->Name, sizeof ( Node->Name ), "mat4" );
			break;
		default:
			LOG_ERROR ( "Unhandled value type" );
			return false;
		}
	if ( CopyValue ( &Value, &Node->ConstantValue.Value ) == false )
		return false;
	return true;
	}

bool sgGetConstantNodeValue ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle, sgValue *Value )
	{
	if ( IsValidNode ( GraphHandle, NodeHandle ) == false )
		return false;

	sgNode *Node = GetNodeFromHandle ( NodeHandle );
	if ( Node->Type != sgNodeType_Constant )
		return false;
	return CopyValue ( &Node->ConstantValue.Value, Value );
	}

sgNodeHandle sgAddTextureSample ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, "TextureSample", sgNodeType_TextureSample );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "Texture", sgValueType_Sampler2D );
	SetPin ( &Node->Inputs[1], "UV", sgValueType_Vec2 );
	Node->InputCount = 2;
	SetPin ( &Node->Outputs[0], "Color", sgValueType_Vec4 );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddMultiplication ( const sgGraphHandle GraphHandle )
	{
	return sgAddMultiplicationTyped ( GraphHandle, sgValueType_Vec4, sgValueType_Vec4 );
	}

sgNodeHandle sgAddMultiplicationTyped ( const sgGraphHandle GraphHandle, const sgValueType AType, const sgValueType BType )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	const sgValueType OutType = MultiplyOutputType ( AType, BType );
	if ( OutType == sgValueType_Void )
		{
		LOG_ERROR ( "Unsupported multiply operand types" );
		return sgNodeHandle_Invalid;
		}
	sgNode *Node = CreateNode ( Graph, "Multiply", sgNodeType_Multiply );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "A", AType );
	SetPin ( &Node->Inputs[1], "B", BType );
	Node->InputCount = 2;
	SetPin ( &Node->Outputs[0], "Result", OutType );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddAddition ( const sgGraphHandle GraphHandle )
	{
	return sgAddAdditionTyped ( GraphHandle, sgValueType_Vec4, sgValueType_Vec4 );
	}

sgNodeHandle sgAddAdditionTyped ( const sgGraphHandle GraphHandle, const sgValueType AType, const sgValueType BType )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	const sgValueType OutType = AdditionOutputType ( AType, BType );
	if ( OutType == sgValueType_Void )
		{
		LOG_ERROR ( "Unsupported addition operand types" );
		return sgNodeHandle_Invalid;
		}
	sgNode *Node = CreateNode ( Graph, "Add", sgNodeType_Add );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "A", AType );
	SetPin ( &Node->Inputs[1], "B", BType );
	Node->InputCount = 2;
	SetPin ( &Node->Outputs[0], "Result", OutType );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddNormalize ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, "Normalize", sgNodeType_Normalize );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "Vector", sgValueType_Vec3 );
	Node->InputCount = 1;
	SetPin ( &Node->Outputs[0], "Result", sgValueType_Vec3 );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddComposeVector ( const sgGraphHandle GraphHandle, const sgValueType Type, const unsigned ComponentCount )
	{
	if ( ( ComponentCount < 2 ) || ( ComponentCount > 4 ) || ( ( Type != sgValueType_Float ) && ( Type != sgValueType_Unsigned ) ) )
		return sgNodeHandle_Invalid;

	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	char Name[SG_MAX_NODE_NAME_LENGTH];
	snprintf ( Name, sizeof ( Name ), "ComposeVector%u", ComponentCount );

	const sgNodeType NodeType = ( sgNodeType ) ( sgNodeType_ComposeVec2 + ComponentCount - 2 );
	const sgValueType OutType = ( Type == sgValueType_Float ) ? ( sgValueType ) ( sgValueType_Vec2 + ComponentCount - 2 ) : ( sgValueType ) ( sgValueType_UVec2 + ComponentCount - 2 );
	sgNode *Node = CreateNode ( Graph, Name, NodeType );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	const char *Names[4] = { "X", "Y", "Z", "W" };
	for ( unsigned Index = 0; Index < ComponentCount; ++Index )
		SetPin ( &Node->Inputs[Index], Names[Index], Type );

	Node->InputCount = ComponentCount;
	SetPin ( &Node->Outputs[0], "Result", OutType );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddSwizzle ( const sgGraphHandle GraphHandle, const char *Swizzle, const sgValueType InputType, const sgValueType OutputType )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( ( Graph == NULL ) || ( Swizzle == NULL ) || ( Swizzle[0] == '\0' ) ||
	        ( IsValidSwizzle ( Swizzle, InputType, OutputType ) == false ) )
		{
		if ( Graph != NULL )
			LOG_ERROR ( "Invalid swizzle" );
		return sgNodeHandle_Invalid;
		}
	sgNode *Node = CreateNode ( Graph, "Swizzle", sgNodeType_Swizzle );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	CopyString ( Node->Swizzle, sizeof ( Node->Swizzle ), Swizzle );
	SetPin ( &Node->Inputs[0], "Value", InputType );
	Node->InputCount = 1;
	SetPin ( &Node->Outputs[0], "Result", OutputType );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddMat3Cast ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, "Mat3Cast", sgNodeType_Mat3Cast );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "Matrix", sgValueType_Mat4 );
	Node->InputCount = 1;
	SetPin ( &Node->Outputs[0], "Result", sgValueType_Mat3 );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddSkinning ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, "Skinning", sgNodeType_Skinning );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "Position", sgValueType_Vec3 );
	SetPin ( &Node->Inputs[1], "Normal", sgValueType_Vec3 );
	SetPin ( &Node->Inputs[2], "Indices", sgValueType_UVec4 );
	SetPin ( &Node->Inputs[3], "Weights", sgValueType_Vec4 );
	Node->InputCount = 4;
	SetPin ( &Node->Outputs[0], "Position", sgValueType_Vec3 );
	SetPin ( &Node->Outputs[1], "Normal", sgValueType_Vec3 );
	Node->OutputCount = 2;
	Node->ArrayCount = Node->Skinning.BoneCount = 50;// Default 50 bones
	return GetHandleFromNode ( Node );
	}

bool sgSetSkinningBoneCount ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle, const unsigned BoneCount )
	{
	if ( BoneCount == 0 )
		return false;
	if ( IsValidNode ( GraphHandle, NodeHandle ) == false )
		return false;
	sgNode *Node = GetNodeFromHandle ( NodeHandle );
	if ( Node->Type != sgNodeType_Skinning )
		return false;
	Node->ArrayCount = BoneCount;
	Node->Skinning.BoneCount = BoneCount;
	return true;
	}

unsigned sgGetSkinningBoneCount ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle )
	{
	if ( IsValidNode ( GraphHandle, NodeHandle ) == false )
		return 0;
	sgNode *Node = GetNodeFromHandle ( NodeHandle );
	if ( Node->Type != sgNodeType_Skinning )
		return 0;
	return Node->Skinning.BoneCount;
	}

sgNodeHandle sgAddTBN ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, "TBN", sgNodeType_TBN );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "Normal", sgValueType_Vec3 );
	SetPin ( &Node->Inputs[1], "Tangent", sgValueType_Vec3 );
	SetPin ( &Node->Inputs[2], "Bitangent", sgValueType_Vec3 );
	Node->InputCount = 3;
	SetPin ( &Node->Outputs[0], "TBN", sgValueType_Mat3 );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddNormalMap ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, "NormalMap", sgNodeType_NormalMap );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "TBN", sgValueType_Mat3 );
	SetPin ( &Node->Inputs[1], "Sample", sgValueType_Vec3 );
	Node->InputCount = 2;
	SetPin ( &Node->Outputs[0], "Normal", sgValueType_Vec3 );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddVertexPosition ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	if ( Graph->VertexPositionNode != sgNodeHandle_Invalid )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, "VertexPosition", sgNodeType_VertexPosition );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "Position", sgValueType_Vec4 );
	Node->InputCount = 1;
	Graph->VertexPositionNode = GetHandleFromNode ( Node );
	return Graph->VertexPositionNode;
	}

sgNodeHandle sgAddFragmentColor ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	if ( Graph->FragmentColorNode != sgNodeHandle_Invalid )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, "FragmentColor", sgNodeType_FragmentColor );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "Color", sgValueType_Vec4 );
	Node->InputCount = 1;
	Graph->FragmentColorNode = GetHandleFromNode ( Node );
	return Graph->FragmentColorNode;
	}

sgNodeHandle sgAddVec3ToVec4 ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, "Vec3ToVec4", sgNodeType_Vec3ToVec4 );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "Vec3", sgValueType_Vec3 );
	SetPin ( &Node->Inputs[1], "W", sgValueType_Float );
	Node->InputCount = 2;
	SetPin ( &Node->Outputs[0], "Vec4", sgValueType_Vec4 );
	Node->OutputCount = 1;
	return GetHandleFromNode ( Node );
	}

sgNodeHandle sgAddFormMVP ( const sgGraphHandle GraphHandle, const sgNodeHandle ModelHandle, const sgNodeHandle ViewHandle, const sgNodeHandle ProjectionHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	sgNode *Node = CreateNode ( Graph, "FormMVP", sgNodeType_FormMVP );
	if ( Node == NULL )
		return sgNodeHandle_Invalid;
	SetPin ( &Node->Inputs[0], "Model", sgValueType_Mat4 );
	SetPin ( &Node->Inputs[1], "View", sgValueType_Mat4 );
	SetPin ( &Node->Inputs[2], "Projection", sgValueType_Mat4 );
	sgNodeHandle NodeHandle = GetHandleFromNode ( Node );
	Node->InputCount = 3;
	SetPin ( &Node->Outputs[0], "MVP", sgValueType_Mat4 );
	Node->OutputCount = 1;

	if ( ( sgAddConnection ( GraphHandle, ModelHandle, 0, NodeHandle, 0 ) == false ) ||
	        ( sgAddConnection ( GraphHandle, ViewHandle, 0, NodeHandle, 1 ) == false ) ||
	        ( sgAddConnection ( GraphHandle, ProjectionHandle, 0, NodeHandle, 2 ) == false ) )
		{
		sgRemoveNode ( GraphHandle, NodeHandle );
		return sgNodeHandle_Invalid;
		}
	return NodeHandle;
	}

sgNodeHandle sgAddMultiplyMat4ByVec4 ( const sgGraphHandle GraphHandle, const sgNodeHandle Matrix, const sgNodeHandle Vector )
	{
	sgNodeHandle Product = sgAddMultiplicationTyped ( GraphHandle, sgValueType_Mat4, sgValueType_Vec4 );
	if ( ( sgAddConnection ( GraphHandle, Matrix, 0, Product, 0 ) == false ) ||
	        ( sgAddConnection ( GraphHandle, Vector, 0, Product, 1 ) == false ) )
		return sgNodeHandle_Invalid;
	return Product;
	}

sgNodeHandle sgAddMultiplyMat3ByVec3 ( const sgGraphHandle GraphHandle, const sgNodeHandle Matrix, const sgNodeHandle Vector )
	{
	sgNodeHandle Product = sgAddMultiplicationTyped ( GraphHandle, sgValueType_Mat3, sgValueType_Vec3 );
	if ( ( sgAddConnection ( GraphHandle, Matrix, 0, Product, 0 ) == false ) ||
	        ( sgAddConnection ( GraphHandle, Vector, 0, Product, 1 ) == false ) )
		return sgNodeHandle_Invalid;
	return Product;
	}

bool sgRemoveNode ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle )
	{
	if ( IsValidNode ( GraphHandle, NodeHandle ) == false )
		return false;
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	sgNode *Node = GetNodeFromHandle ( NodeHandle );
	RemoveAllConnectionsAtNode ( Graph, Node );
	if ( Graph->VertexPositionNode == NodeHandle )
		Graph->VertexPositionNode = sgNodeHandle_Invalid;
	if ( Graph->FragmentColorNode == NodeHandle )
		Graph->FragmentColorNode = sgNodeHandle_Invalid;
	const int Index = PointerArray_Find ( &Graph->Nodes, Node );
	PointerArray_RemoveAndShift ( &Graph->Nodes, ( unsigned ) Index );
	DestroyNodePinArrays ( Node );
	free ( Node );
	return true;
	}

unsigned sgGetNodeCount ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return 0;
	return PointerArray_GetSize ( &Graph->Nodes );
	}

unsigned sgGetNodeCountByType ( const sgGraphHandle GraphHandle, const sgNodeType Type )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return 0;
	unsigned NodeCount = 0;
	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		const sgNode *Node = PointerArray_Get ( &Graph->Nodes, Index );
		if ( Node->Type == Type )
			++NodeCount;
		}
	return NodeCount;
	}

sgNodeHandle sgFindNodeByIndex ( const sgGraphHandle GraphHandle, const unsigned Index )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( ( Graph == NULL ) || ( Index >= Graph->Nodes.Count ) )
		return sgNodeHandle_Invalid;
	return GetHandleFromNode ( PointerArray_Get ( &Graph->Nodes, Index ) );
	}

sgNodeHandle sgFindNodeByID ( const sgGraphHandle GraphHandle, const unsigned ID )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return sgNodeHandle_Invalid;
	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		if ( Node->NodeID == ID )
			return GetHandleFromNode ( Node );
		}
	return sgNodeHandle_Invalid;
	}

unsigned sgGetNodeID ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle )
	{
	if ( IsValidNode ( GraphHandle, NodeHandle ) == false )
		return 0;
	return GetNodeFromHandle ( NodeHandle )->NodeID;
	}

sgNodeType sgGetNodeType ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle )
	{
	if ( IsValidNode ( GraphHandle, NodeHandle ) == false )
		return sgNodeType_Invalid;
	return GetNodeFromHandle ( NodeHandle )->Type;
	}

bool sgSetNodeName ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle, const char *Name )
	{
	if ( ( IsValidNode ( GraphHandle, NodeHandle ) == false ) || ( Name == NULL ) || ( Name[0] == '\0' ) )
		return false;
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	sgNode *Node = GetNodeFromHandle ( NodeHandle );
	if ( ( Node->Type == sgNodeType_Attribute ) || ( Node->Type == sgNodeType_Uniform ) )
		{
		if ( IsTakenShaderName ( Graph, Name, Node ) )
			{
			LOG_ERROR ( "Shader name '%s' is already used", Name );
			return false;
			}
		}
	CopyString ( Node->Name, sizeof ( Node->Name ), Name );
	return true;
	}

const char *sgGetNodeName ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle )
	{
	if ( IsValidNode ( GraphHandle, NodeHandle ) == false )
		return "";
	return GetNodeFromHandle ( NodeHandle )->Name;
	}

bool sgAddConnection ( const sgGraphHandle GraphHandle, const sgNodeHandle SourceNodeHandle, const unsigned SourcePinIndex, const sgNodeHandle DestinationNodeHandle, const unsigned DestinationPinIndex )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return false;
	if ( IsValidNode ( GraphHandle, SourceNodeHandle ) == false )
		return false;
	if ( IsValidNode ( GraphHandle, DestinationNodeHandle ) == false )
		return false;
	sgNode *SourceNode = GetNodeFromHandle ( SourceNodeHandle );
	sgNode *DestinationNode = GetNodeFromHandle ( DestinationNodeHandle );

	if ( SourcePinIndex >= SourceNode->OutputCount )
		{
		LOG_ERROR ( "SourcePinIndex %u is out of range for SourceNode with %u outputs", SourcePinIndex, SourceNode->OutputCount );
		return false;
		}
	if ( DestinationPinIndex >= DestinationNode->InputCount )
		{
		LOG_ERROR ( "DestinationPinIndex %u is out of range for DestinationNode with %u inputs", DestinationPinIndex, DestinationNode->InputCount );
		return false;
		}
	if ( SourceNode->Outputs[SourcePinIndex].ValueType != DestinationNode->Inputs[DestinationPinIndex].ValueType )
		{
		LOG_ERROR ( "Incompatible pin types between SourceNode and DestinationNode" );
		return false;
		}
	if ( DestinationNode->Inputs[DestinationPinIndex].InputConnection != NULL )
		{
		LOG_ERROR ( "Destination pin is already connected" );
		return false;
		}
	const int CycleCheck = WouldCreateCycle ( SourceNode, DestinationNode );
	if ( CycleCheck < 0 )
		{
		LOG_ERROR ( "Failed to check whether the connection would create a cycle" );
		return false;
		}
	if ( CycleCheck > 0 )
		{
		LOG_ERROR ( "Connection would create a cycle" );
		return false;
		}

	sgConnection *Connection = calloc ( 1, sizeof ( sgConnection ) );
	if ( Connection == NULL )
		return false;
	Connection->OutputNode = SourceNode;
	Connection->InputNode = DestinationNode;
	Connection->OutputPinIndex = SourcePinIndex;
	Connection->InputPinIndex = DestinationPinIndex;
	if ( PointerArray_AddAtEnd ( &Graph->Connections, Connection ) == false )
		{
		free ( Connection );
		return false;
		}
	if ( PointerArray_AddAtEnd ( &SourceNode->Outputs[SourcePinIndex].OutputConnections, Connection ) == false )
		{
		PointerArray_RemoveAndShift ( &Graph->Connections, Graph->Connections.Count - 1 );
		free ( Connection );
		return false;
		}
	DestinationNode->Inputs[DestinationPinIndex].InputConnection = Connection;
	return true;
	}

bool sgRemoveConnection ( const sgGraphHandle GraphHandle, const sgNodeHandle SourceNodeHandle, const unsigned SourcePinIndex, const sgNodeHandle DestinationNodeHandle, const unsigned DestinationPinIndex )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		return false;
	if ( IsValidNode ( GraphHandle, SourceNodeHandle ) == false )
		return false;
	if ( IsValidNode ( GraphHandle, DestinationNodeHandle ) == false )
		return false;
	sgNode *SourceNode = GetNodeFromHandle ( SourceNodeHandle );
	sgNode *DestinationNode = GetNodeFromHandle ( DestinationNodeHandle );
	if ( ( SourcePinIndex >= SourceNode->OutputCount ) || ( DestinationPinIndex >= DestinationNode->InputCount ) )
		return false;

	for ( unsigned Index = 0; Index < Graph->Connections.Count; ++Index )
		{
		sgConnection *Connection = ( sgConnection * ) PointerArray_Get ( &Graph->Connections, Index );
		if ( ( Connection->OutputNode == SourceNode ) && ( Connection->OutputPinIndex == SourcePinIndex ) &&
		        ( Connection->InputNode == DestinationNode ) && ( Connection->InputPinIndex == DestinationPinIndex ) &&
		        ( Connection == DestinationNode->Inputs[DestinationPinIndex].InputConnection ) )
			{
			RemoveConnectionAtIndex ( Graph, Index );
			return true;
			}
		}
	return false;
	}

bool sgValidateGraph ( const sgGraphHandle GraphHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	if ( Graph == NULL )
		{
		LOG_ERROR ( "GraphHandle is NULL" );
		return false;
		}

	bool IsValid = true;
	if ( Graph->VertexPositionNode == sgNodeHandle_Invalid )
		{
		LOG_ERROR ( "Graph is missing VertexPosition node" );
		IsValid = false;
		}
	if ( Graph->FragmentColorNode == sgNodeHandle_Invalid )
		{
		LOG_ERROR ( "Graph is missing FragmentColor node" );
		IsValid = false;
		}
	if ( IsValid == false )
		return false;

	for ( unsigned Index = 0; Index < Graph->Connections.Count; ++Index )
		{
		sgConnection *Connection = ( sgConnection * ) PointerArray_Get ( &Graph->Connections, Index );
		if ( ( Connection->OutputNode == NULL ) || ( Connection->InputNode == NULL ) )
			{
			LOG_ERROR ( "Connection at index %u has NULL nodes", Index );
			IsValid = false;
			continue;
			}
		if ( Connection->OutputPinIndex >= Connection->OutputNode->OutputCount )
			{
			LOG_ERROR ( "Connection at index %u has invalid OutputPinIndex %u", Index, Connection->OutputPinIndex );
			IsValid = false;
			}
		if ( Connection->InputPinIndex >= Connection->InputNode->InputCount )
			{
			LOG_ERROR ( "Connection at index %u has invalid InputPinIndex %u", Index, Connection->InputPinIndex );
			IsValid = false;
			}
		if ( ( Connection->InputPinIndex < Connection->InputNode->InputCount ) &&
		        ( Connection != Connection->InputNode->Inputs[Connection->InputPinIndex].InputConnection ) )
			{
			LOG_ERROR ( "Connection at index %u is not registered in the input node", Index );
			IsValid = false;
			}
		if ( ( Connection->OutputPinIndex < Connection->OutputNode->OutputCount ) &&
		        ( PointerArray_Find ( &Connection->OutputNode->Outputs[Connection->OutputPinIndex].OutputConnections, Connection ) == -1 ) )
			{
			LOG_ERROR ( "Connection at index %u is not registered in the output node", Index );
			IsValid = false;
			}
		if ( ( Connection->OutputPinIndex < Connection->OutputNode->OutputCount ) &&
		        ( Connection->InputPinIndex < Connection->InputNode->InputCount ) &&
		        ( Connection->OutputNode->Outputs[Connection->OutputPinIndex].ValueType !=
		          Connection->InputNode->Inputs[Connection->InputPinIndex].ValueType ) )
			{
			LOG_ERROR ( "Connection at index %u has mismatched pin types", Index );
			IsValid = false;
			}
		}
	if ( IsValid == false )
		return false;

	for ( unsigned NodeIndex = 0; NodeIndex < Graph->Nodes.Count; ++NodeIndex )
		{
		sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, NodeIndex );
		for ( unsigned InputIndex = 0; InputIndex < Node->InputCount; ++InputIndex )
			{
			if ( Node->Inputs[InputIndex].InputConnection == NULL )
				{
				LOG_ERROR ( "Unconnected input at node" );
				return false;
				}
			if ( Node->Inputs[InputIndex].InputConnection->InputNode != Node )
				{
				LOG_ERROR ( "Connection input node does not match owning node" );
				return false;
				}
			}
		for ( unsigned OutputIndex = 0; OutputIndex < Node->OutputCount; ++OutputIndex )
			{
			/*if ( Node->Outputs[OutputIndex].InputConnection == NULL )
				{
				LOG_ERROR ( "Unconnected output at node" );
				return false;
				}*/
			for ( unsigned ConnectionIndex = 0; ConnectionIndex < Node->Outputs[OutputIndex].OutputConnections.Count; ++ConnectionIndex )
				{
				sgConnection *Connection = ( sgConnection * ) PointerArray_Get ( &Node->Outputs[OutputIndex].OutputConnections, ConnectionIndex );
				if ( Connection->OutputNode != Node )
					{
					LOG_ERROR ( "Connection output node does not match owning node" );
					return false;
					}
				}
			}
		}
	ClearVisitingStates ( Graph );
	if ( ValidateReachableSubgraph ( GetNodeFromHandle ( Graph->VertexPositionNode ) ) == false )
		IsValid = false;
	ClearVisitingStates ( Graph );
	if ( ValidateReachableSubgraph ( GetNodeFromHandle ( Graph->FragmentColorNode ) ) == false )
		IsValid = false;
	ClearVisitingStates ( Graph );

	return IsValid;
	}

const char *sgStringifyNodeType ( const sgNodeType Value )
	{
#define STRINGIFY(X) case sgNodeType_##X:return #X;
	switch ( Value )
		{
			STRINGIFY ( Invalid );
			STRINGIFY ( Attribute );
			STRINGIFY ( Uniform );
			STRINGIFY ( Constant );
			STRINGIFY ( TextureSample );
			STRINGIFY ( Multiply );
			STRINGIFY ( Divide );
			STRINGIFY ( Add );
			STRINGIFY ( Subtract );
			STRINGIFY ( Normalize );
			STRINGIFY ( ComposeVec2 );
			STRINGIFY ( ComposeVec3 );
			STRINGIFY ( ComposeVec4 );
			STRINGIFY ( Swizzle );
			STRINGIFY ( Mat3Cast );
			STRINGIFY ( Skinning );
			STRINGIFY ( TBN );
			STRINGIFY ( NormalMap );
			STRINGIFY ( BlinnPhong );
			STRINGIFY ( VertexPosition );
			STRINGIFY ( FragmentColor );
			STRINGIFY ( Vec3ToVec4 );
			STRINGIFY ( FormMVP );
		}
#undef STRINGIFY
	return "Unknown sgNodeType";
	}

const char *sgStringifyValueType ( const sgValueType Value )
	{
#define STRINGIFY(X) case sgValueType_##X:return #X;
	switch ( Value )
		{
			STRINGIFY ( Float );
			STRINGIFY ( Vec2 );
			STRINGIFY ( Vec3 );
			STRINGIFY ( Vec4 );
			STRINGIFY ( Unsigned );
			STRINGIFY ( UVec2 );
			STRINGIFY ( UVec3 );
			STRINGIFY ( UVec4 );
			STRINGIFY ( Mat3 );
			STRINGIFY ( Mat4 );
			STRINGIFY ( Sampler2D );
			STRINGIFY ( Void );
		}
#undef STRINGIFY
	return "Unknown sgValueType";
	}
