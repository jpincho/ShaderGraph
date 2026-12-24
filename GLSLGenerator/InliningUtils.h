#pragma once
#include "ShaderGraphInternal.h"

bool NodeExpressionCanBeInlined ( const sgNode *Node, const sgShaderStage Stage );
void ClearInlinableNodeFlagsInGraph ( const sgGraph *Graph );
void MarkInlinableNodeFlagsInGraph ( const sgGraph *Graph, const sgShaderStage Stage );