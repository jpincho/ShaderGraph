#include "GeneratorUtils.h"
#include "GLSLNodeSnippets.h"
#include <Platform/Logger.h>
#include <stdio.h>
#include <string.h>

bool GetInputSymbolName ( StringBuilder *SymbolName, const sgNode *Node, const unsigned PinIndex, const sgShaderStage Stage );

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

			StringBuilder IndexSymbol = {0};
			StringBuilder_Initialize ( &IndexSymbol );
			bool Success = GetInputExpression ( &IndexSymbol, Node, 0, Stage );
			if ( Success )
				Success = StringBuilder_Appendf ( SymbolName, "u_%s[%s]", Node->Name, IndexSymbol.Data );
			StringBuilder_Destroy ( &IndexSymbol );
			return Success;
			}
		case sgNodeType_Skinning:
			if ( Stage == sgStage_Fragment )
				return StringBuilder_Appendf ( SymbolName, "v_n%u_%s", Node->NodeID, Node->Outputs[PinIndex].PinName );
			break;
		default:
			break;
		}

	if ( Node->OutputCount > 1 )
		return StringBuilder_Appendf ( SymbolName, "n%u_%s", Node->NodeID, Node->Outputs[PinIndex].PinName );
	return StringBuilder_Appendf ( SymbolName, "n%u", Node->NodeID );
	}


bool GetInputExpression ( StringBuilder *Expression, const sgNode *Node, const unsigned PinIndex, const sgShaderStage Stage )
	{
	if ( ( Node == NULL ) || ( Expression == NULL ) || ( PinIndex >= Node->InputCount ) )
		return false;
	const sgConnection *Connection = Node->Inputs[PinIndex].InputConnection;
	if ( ( Connection == NULL ) || ( Connection->OutputNode == NULL ) )
		return false;
	return BuildGLSLNodeExpression ( Expression, Connection->OutputNode, Connection->OutputPinIndex, Stage );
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

/**
 * This function recursively visits every connected node that is active in this stage, and adds it to the output array
 */
static bool VisitNode ( sgNode *Node, const sgShaderStage Stage, PointerArray *Ordered )
	{
	if ( Node == NULL )
		return true;
	if ( Node->UsedInShaderStage[Stage] == false )
		return true;
	if ( Node->VisitingState == Visited )
		return true;
	if ( Node->VisitingState == Visiting )
		{
		LOG_ERROR ( "Cycle detected while ordering node '%s'", Node->Name );
		return false;
		}

	Node->VisitingState = Visiting;
	for ( unsigned PinIndex = 0; PinIndex < Node->InputCount; ++PinIndex )
		{
		const sgConnection *Connection = Node->Inputs[PinIndex].InputConnection;
		if ( ( Connection != NULL ) && ( VisitNode ( Connection->OutputNode, Stage, Ordered ) == false ) )
			return false;
		}
	Node->VisitingState = Visited;
	return PointerArray_AddAtEnd ( Ordered, Node );
	}

/**
 * Gets an ordered array of all the nodes used in a specific shader stage
 */
bool BuildUsedNodeArray ( const sgGraph *Graph, const sgShaderStage Stage, PointerArray *Ordered )
	{
	ClearVisitingStates ( Graph );

	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		if ( VisitNode ( Node, Stage, Ordered ) == false )
			return false;
		}
	return true;
	}

void ClearUsedNodeFlagsInGraph ( sgGraph *Graph )
	{
	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		Node->UsedInShaderStage[sgStage_Vertex] = false;
		Node->UsedInShaderStage[sgStage_Fragment] = false;
		}
	}

static void MarkUsedNodes ( sgNode *Node, const sgShaderStage Stage )
	{
	if ( Node == NULL )
		return;
	if ( Node->UsedInShaderStage[Stage] )
		return;
	Node->UsedInShaderStage[Stage] = true;

	for ( unsigned PinIndex = 0; PinIndex < Node->InputCount; ++PinIndex )
		{
		const sgConnection *Connection = Node->Inputs[PinIndex].InputConnection;
		if ( Connection != NULL )
			MarkUsedNodes ( Connection->OutputNode, Stage );
		}
	}

void MarkUsedNodesInGraph ( sgGraph *Graph )
	{
	ClearUsedNodeFlagsInGraph ( Graph );
	MarkUsedNodes ( GetNodeFromHandle ( Graph->VertexPositionNode ), sgStage_Vertex );
	MarkUsedNodes ( GetNodeFromHandle ( Graph->FragmentColorNode ), sgStage_Fragment );

	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		if ( ( Node->Type == sgNodeType_Skinning ) && Node->UsedInShaderStage[sgStage_Fragment] )
			MarkUsedNodes ( Node, sgStage_Vertex );
		}
	}