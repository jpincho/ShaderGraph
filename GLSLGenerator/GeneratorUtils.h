#pragma once
#include "ShaderGraphInternal.h"

const char *sgValueTypeToGLSL ( const sgValueType Type );
bool GetOutputSymbolName ( StringBuilder *SymbolName, const sgNode *Node, const unsigned PinIndex, const sgShaderStage Stage );
bool GetInputExpression ( StringBuilder *Expression, const sgNode *Node, const unsigned PinIndex, const sgShaderStage Stage );
sgNode *GetFirstNodeOfTypeInStage ( const sgGraph *Graph, const sgNodeType Type, const sgShaderStage Stage );
void ClearVisitingStates ( const sgGraph *Graph );
bool BuildUsedNodeArray ( const sgGraph *Graph, const sgShaderStage Stage, PointerArray *Ordered );
void ClearUsedNodeFlagsInGraph ( sgGraph *Graph );
void MarkUsedNodesInGraph ( sgGraph *Graph );