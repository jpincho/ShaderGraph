#include "InliningUtils.h"

bool NodeExpressionCanBeInlined ( const sgNode *Node, const sgShaderStage Stage )
	{
	if ( Node == NULL )
		return false;

	// Only these node types can be inlined
	switch ( Node->Type )
		{
		case sgNodeType_Constant:
		case sgNodeType_TextureSample:
		case sgNodeType_Multiply:
		case sgNodeType_Divide:
		case sgNodeType_Add:
		case sgNodeType_Subtract:
		case sgNodeType_Normalize:
		case sgNodeType_ComposeVec2:
		case sgNodeType_ComposeVec3:
		case sgNodeType_ComposeVec4:
		case sgNodeType_Swizzle:
		case sgNodeType_Mat3Cast:
		case sgNodeType_TBN:
		case sgNodeType_NormalMap:
		case sgNodeType_BlinnPhong:
		case sgNodeType_Vec3ToVec4:
		case sgNodeType_FormMVP:
			break;
		default:
			return false;
		}

	if ( ( Node->OutputCount != 1 ) || // Only nodes with a single output can be inlined
	        ( ( Stage != sgStage_Vertex ) && ( Stage != sgStage_Fragment ) ) || // Only nodes with a valid stage type
	        ( Node->UsedInShaderStage[Stage] == false ) ) // And nodes that are actually used in this stage
		return false;

	const PointerArray *Connections = &Node->Outputs[0].OutputConnections;
	if ( Connections->Count != 1 ) // Not sure if this is right. Depending on the node being inlined, being connected to more than one node makes sense
		return false;

	const sgConnection *Connection = ( const sgConnection * ) PointerArray_Get ( Connections, 0 );
	ASSERT_FAIL ( Connection->OutputNode == Node );

	if ( ( Connection->OutputPinIndex != 0 ) || ( Connection->InputNode == NULL ) ||
	        ( Connection->InputPinIndex >= Connection->InputNode->InputCount ) ||
	        //( Connection->InputNode->Type == sgNodeType_Skinning ) ||
	        ( Connection->InputNode->UsedInShaderStage[Stage] == false ) )
		return false;

	return Node->AllowInlining;
	}

void ClearInlinableNodeFlagsInGraph ( const sgGraph *Graph )
	{
	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		Node->InlineExpressionInShaderStage[sgStage_Vertex] = Node->InlineExpressionInShaderStage[sgStage_Fragment] = false;
		}
	}

void MarkInlinableNodeFlagsInGraph ( const sgGraph *Graph, const sgShaderStage Stage )
	{
	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		if ( NodeExpressionCanBeInlined ( Node, Stage ) == false )
			continue;

		Node->InlineExpressionInShaderStage[Stage] = true;
		}
	}
