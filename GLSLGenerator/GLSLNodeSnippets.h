#pragma once
#include "../StringBuilder.h"
#include "../ShaderGraphInternal.h"

bool AddGLSLDeclaration_Attribute ( StringBuilder *Body, const sgNode *Node, const unsigned AttributeLocation, const sgShaderStage Stage );
bool AddGLSLDeclaration_Uniform ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool BuildGLSLNodeExpression ( StringBuilder *Expression, const sgNode *Node, const unsigned OutputPinIndex, const sgShaderStage Stage );
bool AddGLSLBody_Constant ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_TextureSample ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_Multiplication ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_Division ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_Addition ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_Subtraction ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_Normalize ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_ComposeVec ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_Swizzle ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_Mat3Cast ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLDeclaration_Skinning ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_Skinning ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_TBN ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_NormalMap ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLDeclaration_BlinnPhong ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_BlinnPhong ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_VertexPosition ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_FragmentColor ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_Vec3ToVec4 ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );
bool AddGLSLBody_FormMVP ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage );