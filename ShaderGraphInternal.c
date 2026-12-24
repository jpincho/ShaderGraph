#include "ShaderGraphInternal.h"
#include <string.h>

sgNode *CreateNode ( sgGraph *Graph, const char *Name, const sgNodeType Type )
	{
	if ( Graph == NULL )
		return NULL;
	if ( ( Name != NULL ) && ( IsTakenShaderName ( Graph, Name, NULL ) ) )
		{
		LOG_ERROR ( "Shader name '%s' is already used", Name );
		return NULL;
		}

	sgNode *NewNode = calloc ( 1, sizeof ( sgNode ) );
	if ( NewNode == NULL )
		return NULL;
	NewNode->Type = Type;
	NewNode->NodeID = Graph->NextNodeID++;
	CopyString ( NewNode->Name, sizeof ( NewNode->Name ), Name );
	if ( PointerArray_AddAtEnd ( &Graph->Nodes, NewNode ) == false )
		{
		free ( NewNode );
		return NULL;
		}
	NewNode->AllowInlining = true;
	return NewNode;
	}

void CopyString ( char *Dest, const unsigned DestSize, const char *Src )
	{
	if ( ( Dest == NULL ) || ( DestSize == 0 ) )
		return;
	if ( Src == NULL )
		{
		Dest[0] = '\0';
		return;
		}
	strncpy ( Dest, Src, DestSize - 1 );
	Dest[DestSize - 1] = '\0';
	}

bool CompareString ( const char *String1, const char *String2 )
	{
	if ( ( String1 == NULL ) && ( String2 == NULL ) )
		return true;
	if ( ( String1 == NULL ) || ( String2 == NULL ) )
		return false;
	if ( strcmp ( String1, String2 ) == 0 )
		return true;
	return false;
	}

bool IsValidNode ( const sgGraphHandle GraphHandle, const sgNodeHandle NodeHandle )
	{
	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	sgNode *Node = GetNodeFromHandle ( NodeHandle );
	if ( ( Graph == NULL ) || ( Node == NULL ) )
		return false;
	return PointerArray_Find ( &Graph->Nodes, Node ) != -1;
	}

bool IsTakenShaderName ( const sgGraph *Graph, const char *Name, const sgNode *Except )
	{
	if ( ( Graph == NULL ) || ( Name == NULL ) || ( Name[0] == '\0' ) )
		return true;
	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		const sgNode *Node = PointerArray_Get ( &Graph->Nodes, Index );
		if ( ( Node == Except ) || ( ( Node->Type != sgNodeType_Attribute ) && ( Node->Type != sgNodeType_Uniform ) ) )
			continue;
		if ( strcmp ( Node->Name, Name ) == 0 )
			return true;
		}
	return false;
	}

void SetPin ( sgInternalPin *Pin, const char *Name, const sgValueType Type )
	{
	memset ( Pin, 0, sizeof ( *Pin ) );
	CopyString ( Pin->PinName, sizeof ( Pin->PinName ), Name );
	Pin->ValueType = Type;
	}

bool CopyValue ( const sgValue *Origin, sgValue *Destination )
	{
	if ( ( Origin == NULL ) || ( Destination == NULL ) )
		return false;
	memset ( Destination, 0, sizeof ( sgValue ) );
	switch ( Origin->Type )
		{
		case sgValueType_Float:
		case sgValueType_Vec2:
		case sgValueType_Vec3:
		case sgValueType_Vec4:
			{
			const unsigned ComponentCount = ( unsigned ) ( Origin->Type - sgValueType_Float ) + 1;
			for ( unsigned Index = 0; Index < ComponentCount; ++Index )
				Destination->Vec4[Index] = Origin->Vec4[Index];
			break;
			}
		case sgValueType_Unsigned:
		case sgValueType_UVec2:
		case sgValueType_UVec3:
		case sgValueType_UVec4:
			{
			const unsigned ComponentCount = ( unsigned ) ( Origin->Type - sgValueType_Unsigned ) + 1;
			for ( unsigned Index = 0; Index < ComponentCount; ++Index )
				Destination->UVec4[Index] = Origin->UVec4[Index];
			break;
			}
		case sgValueType_Mat3:
		case sgValueType_Mat4:
			{
			unsigned Sizes[2] = {9, 16};
			unsigned ComponentCount = Sizes[Origin->Type - sgValueType_Mat3];
			for ( unsigned Index = 0; Index < ComponentCount; ++Index )
				Destination->Matrix4[Index] = Origin->Matrix4[Index];
			break;
			}
		default:
			{
			LOG_ERROR ( "Unhandled type" );
			return false;
			}
		}
	Destination->Type = Origin->Type;
	return true;
	}

void DestroyNodePinArrays ( sgNode *Node )
	{
	if ( Node == NULL )
		return;
	for ( unsigned PinIndex = 0; PinIndex < Node->InputCount; ++PinIndex )
		PointerArray_Destroy ( &Node->Inputs[PinIndex].OutputConnections );
	for ( unsigned PinIndex = 0; PinIndex < Node->OutputCount; ++PinIndex )
		PointerArray_Destroy ( &Node->Outputs[PinIndex].OutputConnections );
	}

void RemoveConnectionAtIndex ( sgGraph *Graph, const unsigned Index )
	{
	sgConnection *Connection = ( sgConnection * ) PointerArray_Get ( &Graph->Connections, Index );
	sgNode *OutputNode = Connection->OutputNode;
	sgNode *InputNode = Connection->InputNode;

	if ( ( InputNode != NULL ) && ( Connection->InputPinIndex < InputNode->InputCount ) &&
	        ( InputNode->Inputs[Connection->InputPinIndex].InputConnection == Connection ) )
		{
		InputNode->Inputs[Connection->InputPinIndex].InputConnection = NULL;
		}

	if ( ( OutputNode != NULL ) && ( Connection->OutputPinIndex < OutputNode->OutputCount ) )
		{
		const int ConnectionIndex = PointerArray_Find ( &OutputNode->Outputs[Connection->OutputPinIndex].OutputConnections, Connection );
		if ( ConnectionIndex != -1 )
			PointerArray_RemoveAndShift ( &OutputNode->Outputs[Connection->OutputPinIndex].OutputConnections, ( unsigned ) ConnectionIndex );
		}

	free ( Connection );
	PointerArray_RemoveAndShift ( &Graph->Connections, Index );
	}

void RemoveAllConnectionsAtNode ( sgGraph *Graph, const sgNode *Target )
	{
	for ( unsigned Index = 0; Index < Graph->Connections.Count; ++Index )
		{
		sgConnection *Connection = ( sgConnection * ) PointerArray_Get ( &Graph->Connections, Index );
		if ( ( Connection->OutputNode == Target ) || ( Connection->InputNode == Target ) )
			{
			RemoveConnectionAtIndex ( Graph, Index );
			--Index;
			}
		}
	}

/* 1 = reachable, 0 = not reachable, -1 = allocation failure. */
int CanReachForward ( const sgNode *From, const sgNode *Target, PointerArray *Visited )
	{
	if ( ( From == NULL ) || ( Target == NULL ) )
		return 0;
	if ( From == Target )
		return 1;
	if ( PointerArray_Find ( Visited, ( void * ) From ) != -1 )
		return 0;
	if ( PointerArray_AddAtEnd ( Visited, ( void * ) From ) == false )
		return -1;

	for ( unsigned PinIndex = 0; PinIndex < From->OutputCount; ++PinIndex )
		{
		const PointerArray *Outputs = &From->Outputs[PinIndex].OutputConnections;
		for ( unsigned ConnIndex = 0; ConnIndex < Outputs->Count; ++ConnIndex )
			{
			const sgConnection *Connection = ( sgConnection * ) PointerArray_Get ( Outputs, ConnIndex );
			const int Reachable = CanReachForward ( Connection->InputNode, Target, Visited );
			if ( Reachable != 0 )
				return Reachable;
			}
		}
	return 0;
	}

int WouldCreateCycle ( const sgNode *Source, const sgNode *Destination )
	{
	if ( Source == Destination )
		return 1;
	PointerArray Visited;
	PointerArray_Initialize ( &Visited );
	const int Reachable = CanReachForward ( Destination, Source, &Visited );
	PointerArray_Destroy ( &Visited );
	return Reachable;
	}

bool NodeInputsConnected ( const sgNode *Node )
	{
	for ( unsigned PinIndex = 0; PinIndex < Node->InputCount; ++PinIndex )
		{
		if ( Node->Inputs[PinIndex].InputConnection == NULL )
			return false;
		}
	return true;
	}

/**
 * Clears the visiting flag for the entire graph
 */
void ClearVisitingStates ( const sgGraph *Graph )
	{
	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		Node->VisitingState = Unvisited;
		}
	}

/**
 * Checks if a node is reachable from some shader input. This function recursively traverses from the provided node to its inputs until it finds one that has no inputs at all ( assumed to be a shader inpupt )
 */
bool ValidateReachableSubgraph ( sgNode *Node )
	{
	if ( Node == NULL )
		return false;
	if ( Node->VisitingState == Visited )
		return true;
	if ( Node->VisitingState == Visiting )
		{
		LOG_ERROR ( "Cycle detected involving node '%s'", Node->Name );
		return false;
		}
	Node->VisitingState = Visiting;
	if ( NodeInputsConnected ( Node ) == false )
		{
		LOG_ERROR ( "Node '%s' has unconnected inputs", Node->Name );
		Node->VisitingState = Unvisited;
		return false;
		}

	for ( unsigned PinIndex = 0; PinIndex < Node->InputCount; ++PinIndex )
		{
		const sgConnection *Connection = Node->Inputs[PinIndex].InputConnection;
		if ( ValidateReachableSubgraph ( Connection->OutputNode ) == false )
			{
			Node->VisitingState = Unvisited;
			return false;
			}
		}

	Node->VisitingState = Visited;
	return true;
	}

bool IsValidSwizzle ( const char *Swizzle, const sgValueType InputType, const sgValueType OutputType )
	{
	const unsigned InputComponents = VectorComponentCount ( InputType );
	const unsigned OutputComponents = VectorComponentCount ( OutputType );
	if ( ( InputComponents == 0 ) || ( OutputComponents == 0 ) )
		return false;
	if ( IsFloatVector ( InputType ) != IsFloatVector ( OutputType ) )
		return false;

	const char *Sets[3] = { "xyzw", "rgba", "stpq" };
	int ActiveSet = -1;
	unsigned Length = 0;
	for ( const char *Cursor = Swizzle; *Cursor != '\0'; ++Cursor )
		{
		if ( Length >= 4 )
			return false;
		int Component = -1;
		int SetIndex = -1;
		for ( int CandidateSet = 0; ( Component < 0 ) && ( CandidateSet < 3 ); ++CandidateSet )
			{
			for ( int Index = 0; Index < 4; ++Index )
				{
				if ( Sets[CandidateSet][Index] == *Cursor )
					{
					Component = Index;
					SetIndex = CandidateSet;
					break;
					}
				}
			}
		if ( Component < 0 )
			return false;
		if ( ( unsigned ) Component >= InputComponents )
			return false;
		if ( ActiveSet < 0 )
			ActiveSet = SetIndex;
		else if ( ActiveSet != SetIndex )
			return false;
		++Length;
		}
	return Length == OutputComponents;
	}

sgValueType AdditionOutputType ( const sgValueType A, const sgValueType B )
	{
	if ( ( A == B ) && IsNumericValue ( A ) )
		return A;
	if ( ( A == sgValueType_Float ) && ( IsFloatVector ( B ) || IsSquareMatrix ( B ) ) )
		return B;
	if ( ( B == sgValueType_Float ) && ( IsFloatVector ( A ) || IsSquareMatrix ( A ) ) )
		return A;
	if ( ( A == sgValueType_Unsigned ) && IsUnsignedVector ( B ) )
		return B;
	if ( ( B == sgValueType_Unsigned ) && IsUnsignedVector ( A ) )
		return A;
	return sgValueType_Void;
	}

sgValueType MultiplyOutputType ( const sgValueType A, const sgValueType B )
	{
	if ( ( A == sgValueType_Mat4 ) && ( B == sgValueType_Mat4 ) )
		return sgValueType_Mat4;
	if ( ( A == sgValueType_Mat4 ) && ( B == sgValueType_Vec4 ) )
		return sgValueType_Vec4;
	if ( ( A == sgValueType_Mat3 ) && ( B == sgValueType_Mat3 ) )
		return sgValueType_Mat3;
	if ( ( A == sgValueType_Mat3 ) && ( B == sgValueType_Vec3 ) )
		return sgValueType_Vec3;
	if ( ( A == sgValueType_Float ) && ( IsFloatVector ( B ) || IsSquareMatrix ( B ) ) )
		return B;
	if ( ( B == sgValueType_Float ) && ( IsFloatVector ( A ) || IsSquareMatrix ( A ) ) )
		return A;
	if ( ( A == B ) && ( IsFloatVector ( A ) || IsUnsignedVector ( A ) ) )
		return A;
	return sgValueType_Void;
	}

unsigned VectorComponentCount ( const sgValueType Type )
	{
	switch ( Type )
		{
		case sgValueType_Float:
		case sgValueType_Unsigned:
			return 1;
		case sgValueType_Vec2:
		case sgValueType_UVec2:
			return 2;
		case sgValueType_Vec3:
		case sgValueType_UVec3:
			return 3;
		case sgValueType_Vec4:
		case sgValueType_UVec4:
			return 4;
		default:
			return 0;
		}
	}

bool IsFloatVector ( const sgValueType Type )
	{
	return ( Type == sgValueType_Float ) || ( Type == sgValueType_Vec2 ) || ( Type == sgValueType_Vec3 ) || ( Type == sgValueType_Vec4 );
	}

bool IsUnsignedVector ( const sgValueType Type )
	{
	return ( Type == sgValueType_Unsigned ) || ( Type == sgValueType_UVec2 ) || ( Type == sgValueType_UVec3 ) || ( Type == sgValueType_UVec4 );
	}

bool IsSquareMatrix ( const sgValueType Type )
	{
	return ( Type == sgValueType_Mat3 ) || ( Type == sgValueType_Mat4 );
	}

bool IsNumericValue ( const sgValueType Type )
	{
	return IsFloatVector ( Type ) || IsUnsignedVector ( Type ) || IsSquareMatrix ( Type );
	}



