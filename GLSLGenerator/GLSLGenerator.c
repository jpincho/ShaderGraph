#include "GLSLGenerator.h"
#include "ShaderGraphInternal.h"
#include "StringBuilder.h"
#include <Platform/Logger.h>
#include "GLSLNodeSnippets.h"
#include "GeneratorUtils.h"


static unsigned EncodeGLSLVersion ( const unsigned Major, unsigned Minor )
	{
	if ( Minor < 10 )
		Minor *= 10;
	const unsigned Encoded = Major * 100 + Minor;
	if ( Encoded == 0 )
		return 400;
	return Encoded;
	}

static bool EmitNodeStatement ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage )
	{
	switch ( Node->Type )
		{
		case sgNodeType_Attribute:
		case sgNodeType_Uniform:
			return true;
		case sgNodeType_Constant:
			return AddGLSLBody_Constant ( Body, Node, Stage );
		case sgNodeType_TextureSample:
			return AddGLSLBody_TextureSample ( Body, Node, Stage );
		case sgNodeType_Multiply:
			return AddGLSLBody_Multiplication ( Body, Node, Stage );
		case sgNodeType_Add:
			return AddGLSLBody_Addition ( Body, Node, Stage );
		case sgNodeType_Normalize:
			return AddGLSLBody_Normalize ( Body, Node, Stage );
		case sgNodeType_ComposeVec2:
		case sgNodeType_ComposeVec3:
		case sgNodeType_ComposeVec4:
			return AddGLSLBody_ComposeVec ( Body, Node, Stage );
		case sgNodeType_Swizzle:
			return AddGLSLBody_Swizzle ( Body, Node, Stage );
		case sgNodeType_Mat3Cast:
			return AddGLSLBody_Mat3Cast ( Body, Node, Stage );
		case sgNodeType_Skinning:
			return AddGLSLBody_Skinning ( Body, Node, Stage );
		case sgNodeType_TBN:
			return AddGLSLBody_TBN ( Body, Node, Stage );
		case sgNodeType_NormalMap:
			return AddGLSLBody_NormalMap ( Body, Node, Stage );
		case sgNodeType_BlinnPhong:
			return AddGLSLBody_BlinnPhong ( Body, Node, Stage );
		case sgNodeType_VertexPosition:
			return AddGLSLBody_VertexPosition ( Body, Node, Stage );
		case sgNodeType_FragmentColor:
			return AddGLSLBody_FragmentColor ( Body, Node, Stage );
		case sgNodeType_Vec3ToVec4:
			return AddGLSLBody_Vec3ToVec4 ( Body, Node, Stage );
		case sgNodeType_FormMVP:
			return AddGLSLBody_FormMVP ( Body, Node, Stage );
		case sgNodeType_Invalid:
			LOG_ERROR ( "Unsupported node type '%s'", sgStringifyNodeType ( Node->Type ) );
			return false;
		}
	return false;
	}

static const char *InterpolationPrefix ( const sgValueType Type )
	{
	if ( ( Type == sgValueType_Unsigned ) || ( Type == sgValueType_UVec2 ) || ( Type == sgValueType_UVec3 ) || ( Type == sgValueType_UVec4 ) )
		return "flat ";
	return "";
	}

static bool AppendDeclarations ( StringBuilder *Header, const sgGraph *Graph, const sgShaderStage Stage )
	{
	unsigned AttributeLocation = 0;

	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		const sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		ASSERT_FAIL ( Node != NULL );
		if ( Node->UsedInShaderStage[Stage] == false )
			continue;

		if ( Node->Type == sgNodeType_Attribute )
			{
			if ( Stage == sgStage_Vertex )
				{
				if ( StringBuilder_Appendf ( Header, "layout ( location = %u ) in %s a_%s;\n",
				                             AttributeLocation, sgValueTypeToGLSL ( Node->Outputs[0].ValueType ), Node->Name ) == false )
					return false;
				++AttributeLocation;
				if ( Node->UsedInShaderStage[sgStage_Fragment] )
					{
					if ( StringBuilder_Appendf ( Header, "%sout %s v_%s;\n",
					                             InterpolationPrefix ( Node->Outputs[0].ValueType ),
					                             sgValueTypeToGLSL ( Node->Outputs[0].ValueType ), Node->Name ) == false )
						return false;
					}
				}
			else if ( Node->UsedInShaderStage[sgStage_Fragment] )
				{
				if ( StringBuilder_Appendf ( Header, "%sin %s v_%s;\n",
				                             InterpolationPrefix ( Node->Outputs[0].ValueType ),
				                             sgValueTypeToGLSL ( Node->Outputs[0].ValueType ), Node->Name ) == false )
					return false;
				}
			}
		else if ( Node->Type == sgNodeType_Uniform )
			{
			if ( Node->ArrayCount > 0 )
				{
				if ( StringBuilder_Appendf ( Header, "uniform %s u_%s[%u];\n",
				                             sgValueTypeToGLSL ( Node->Outputs[0].ValueType ), Node->Name, Node->ArrayCount ) == false )
					return false;
				}
			else
				{
				if ( StringBuilder_Appendf ( Header, "uniform %s u_%s;\n",
				                             sgValueTypeToGLSL ( Node->Outputs[0].ValueType ), Node->Name ) == false )
					return false;
				}
			}
		}

	if ( Stage == sgStage_Vertex )
		{
		const sgNode *SkinningNode = GetFirstNodeOfTypeInStage ( Graph, sgNodeType_Skinning, sgStage_Vertex );
		if ( SkinningNode != NULL )
			{
			if ( StringBuilder_Append ( Header, "\n" ) == false )
				return false;
			if ( AddGLSLDeclaration_Skinning ( Header, SkinningNode, sgStage_Vertex ) == false )
				return false;
			}
		}

	if ( Stage == sgStage_Fragment )
		{
		if ( StringBuilder_Append ( Header, "out vec4 FragColor;\n" ) == false )
			return false;
		const sgNode *BlinnPhongNode = GetFirstNodeOfTypeInStage ( Graph, sgNodeType_BlinnPhong, sgStage_Fragment );
		if ( BlinnPhongNode != NULL )
			{
			if ( StringBuilder_Append ( Header, "\n" ) == false )
				return false;
			if ( AddGLSLDeclaration_BlinnPhong ( Header, BlinnPhongNode, sgStage_Fragment ) == false )
				return false;
			}
		}

	return true;
	}

static char *BuildVertexShaderSource ( const sgGraph *Graph, const GLSLGeneratorOptions Options )
	{
	PointerArray Ordered;
	PointerArray_Initialize ( &Ordered );
	if ( BuildUsedNodeArray ( Graph, sgStage_Vertex, &Ordered ) == false )
		{
		PointerArray_Destroy ( &Ordered );
		return NULL;
		}

	StringBuilder Source = {0};
	StringBuilder OutputName = {0};
	StringBuilder_Initialize ( &Source );
	StringBuilder_Initialize ( &OutputName );

	if ( ( StringBuilder_Appendf ( &Source, "#version %u core\n\n", EncodeGLSLVersion ( Options.GLSLVersion.Major, Options.GLSLVersion.Minor ) ) == false ) ||
	        ( AppendDeclarations ( &Source, Graph, sgStage_Vertex ) == false ) ||
	        ( StringBuilder_Append ( &Source, "\nvoid main ( )\n{\n" ) == false ) )
		goto OnError;

	for ( unsigned Index = 0; Index < Ordered.Count; ++Index )
		{
		const sgNode *Node = ( sgNode* ) PointerArray_Get ( &Ordered, Index );
		ASSERT_FAIL ( Node != NULL );
		if ( Node->UsedInShaderStage[sgStage_Vertex] == false )
			continue;
		if ( EmitNodeStatement ( &Source, Node, sgStage_Vertex ) == false )
			goto OnError;
		}

	// Adds all varying statements
	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		const sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		if ( Node->Type != sgNodeType_Attribute )
			continue;
		if ( Node->UsedInShaderStage[sgStage_Fragment] == false )
			continue;
		if ( GetOutputSymbolName ( &OutputName, Node, 0, sgStage_Vertex ) == false )
			goto OnError;
		if ( StringBuilder_Appendf ( &Source, "\tv_%s = %s;\n", Node->Name, OutputName.Data ) == false )
			goto OnError;
		StringBuilder_Destroy ( &OutputName );
		}

	if ( StringBuilder_Append ( &Source, "}\n" ) == false )
		goto OnError;

	PointerArray_Destroy ( &Ordered );
	return StringBuilder_Take ( &Source );

OnError:
	StringBuilder_Destroy ( &OutputName );
	PointerArray_Destroy ( &Ordered );
	StringBuilder_Destroy ( &Source );
	return NULL;
	}


static char *BuildFragmentShaderSource ( const sgGraph *Graph, const GLSLGeneratorOptions Options )
	{
	PointerArray Ordered;
	PointerArray_Initialize ( &Ordered );
	if ( BuildUsedNodeArray ( Graph, sgStage_Fragment, &Ordered ) == false )
		{
		PointerArray_Destroy ( &Ordered );
		return NULL;
		}

	StringBuilder Source = {0};

	if ( ( StringBuilder_Appendf ( &Source, "#version %u core\n\n", EncodeGLSLVersion ( Options.GLSLVersion.Major, Options.GLSLVersion.Minor ) ) == false ) ||
	        ( AppendDeclarations ( &Source, Graph, sgStage_Fragment ) == false ) ||
	        ( StringBuilder_Append ( &Source, "\nvoid main ( )\n{\n" ) == false ) )
		goto OnError;

	for ( unsigned Index = 0; Index < Ordered.Count; ++Index )
		{
		const sgNode *Node = ( sgNode* ) PointerArray_Get ( &Ordered, Index );
		ASSERT_FAIL ( Node != NULL );
		if ( Node->UsedInShaderStage[sgStage_Fragment] == false )
			continue;
		if ( EmitNodeStatement ( &Source, Node, sgStage_Fragment ) == false )
			goto OnError;
		}

	if ( StringBuilder_Append ( &Source, "}\n" ) == false )
		goto OnError;

	PointerArray_Destroy ( &Ordered );
	return StringBuilder_Take ( &Source );

OnError:
	PointerArray_Destroy ( &Ordered );
	StringBuilder_Destroy ( &Source );
	return NULL;
	}

GLSLGeneratorOptions sgGetDefaultGLSLGeneratorOptions ( void )
	{
	static GLSLGeneratorOptions Options = {0};
	if ( Options.GLSLVersion.Major == 0 )
		{
		Options.GLSLVersion.Major = Options.GLSLVersion.Minor = 3;
		}
	return Options;
	}

bool sgGenerateGLSL ( const sgGraphHandle GraphHandle, const GLSLGeneratorOptions Options, char **OutVertexShader, char **OutFragmentShader )
	{
	if ( ( OutVertexShader == NULL ) || ( OutFragmentShader == NULL ) )
		return false;
	*OutVertexShader = NULL;
	*OutFragmentShader = NULL;

	if ( sgValidateGraph ( GraphHandle ) == false )
		return false;

	sgGraph *Graph = GetGraphFromHandle ( GraphHandle );
	MarkUsedNodesInGraph ( Graph );

	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		if ( ( Node->Type == sgNodeType_Attribute ) && Node->UsedInShaderStage[sgStage_Fragment] )
			Node->UsedInShaderStage[sgStage_Vertex] = true;
		}

	char *VertexShader = BuildVertexShaderSource ( Graph, Options );
	char *FragmentShader = BuildFragmentShaderSource ( Graph, Options );

	ClearVisitingStates ( Graph );

	if ( ( VertexShader == NULL ) || ( FragmentShader == NULL ) )
		{
		free ( VertexShader );
		free ( FragmentShader );
		return false;
		}

	*OutVertexShader = VertexShader;
	*OutFragmentShader = FragmentShader;
	return true;
	}
