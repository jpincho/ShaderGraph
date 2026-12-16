#include "GeneratorUtils.h"
#include <Platform/Logger.h>
#include <stdio.h>
#include <string.h>

const char *sgValueTypeToGLSL ( const sgValueType Type )
	{
	switch ( Type )
		{
		case sgValueType_Float:
			return "float";
		case sgValueType_Vec2:
			return "vec2";
		case sgValueType_Vec3:
			return "vec3";
		case sgValueType_Vec4:
			return "vec4";
		case sgValueType_Unsigned:
			return "uint";
		case sgValueType_UVec2:
			return "uvec2";
		case sgValueType_UVec3:
			return "uvec3";
		case sgValueType_UVec4:
			return "uvec4";
		case sgValueType_Mat3:
			return "mat3";
		case sgValueType_Mat4:
			return "mat4";
		case sgValueType_Sampler2D:
			return "sampler2D";
		case sgValueType_Void:
		default:
			return "void";
		}
	}

bool GetOutputSymbolName ( StringBuilder *SymbolName, const sgNode *Node, const unsigned PinIndex, const sgShaderStage Stage )
	{
	if ( ( Node == NULL ) || ( SymbolName == NULL ) || ( PinIndex >= Node->OutputCount ) )
		return false;
	StringBuilder_Clear ( SymbolName );
	switch ( Node->Type )
		{
		// Attributes that are to be read in the vertex buffer are named a_Attribute. When passed to an output variable for the fragment buffer, it goes as v_Attribute
		case sgNodeType_Attribute:
			{
			if ( Stage == sgStage_Fragment )
				return StringBuilder_Appendf ( SymbolName, "v_%s", Node->Name );
			return StringBuilder_Appendf ( SymbolName, "a_%s", Node->Name );
			}
		// Uniforms start with u_
		case sgNodeType_Uniform:
			{
			// If it a simple uniform...
			if ( Node->ArrayCount == 0 )
				return StringBuilder_Appendf ( SymbolName, "u_%s", Node->Name );
			break;
			}
		default:
			break;
		}

	if ( Node->OutputCount > 1 )
		return StringBuilder_Appendf ( SymbolName, "n%u_%s", Node->NodeID, Node->Outputs[PinIndex].PinName );
	return StringBuilder_Appendf ( SymbolName, "n%u", Node->NodeID );
	}


bool GetInputSymbolName ( StringBuilder *SymbolName, const sgNode *Node, const unsigned PinIndex, const sgShaderStage Stage )
	{
	if ( ( Node == NULL ) || ( SymbolName == NULL ) || ( PinIndex >= Node->InputCount ) )
		return false;
	const sgConnection *Connection = Node->Inputs[PinIndex].InputConnection;
	if ( Connection == NULL )
		return false;
	return GetOutputSymbolName ( SymbolName, Connection->OutputNode, Connection->OutputPinIndex, Stage );
	}

sgNode *GetFirstNodeOfTypeInStage ( const sgGraph *Graph, const sgNodeType Type, const sgShaderStage Stage )
	{
	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		if ( ( Node->Type == Type ) && ( Node->UsedInShaderStage[Stage] == true ) )
			return Node;
		}
	return NULL;
	}