#include "GLSLGenerator.h"
#include "ShaderGraphInternal.h"
#include "StringBuilder.h"
#include <Platform/Logger.h>
#include "GLSLNodeSnippets.h"
#include "GeneratorUtils.h"
#include "InliningUtils.h"

static unsigned EncodeGLSLVersion ( const unsigned Major, unsigned Minor )
	{
	if ( Minor < 10 )
		Minor *= 10;
	const unsigned Encoded = Major * 100 + Minor;
	if ( Encoded == 0 )
		return 400;
	return Encoded;
	}

static bool AppendDeclarations ( StringBuilder *Header, const sgGraph *Graph, const sgShaderStage Stage )
	{
	unsigned AttributeLocation = 0;
	for ( unsigned NodeIndex = 0; NodeIndex < Graph->Nodes.Count; ++NodeIndex )
		{
		const sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, NodeIndex );
		ASSERT_FAIL ( Node != NULL );
		if ( Node->UsedInShaderStage[Stage] == false )
			continue;

		switch ( Node->Type )
			{
			case sgNodeType_Attribute:
				{
				bool Result = AddGLSLDeclaration_Attribute ( Header, Node, AttributeLocation, Stage );
				if ( Result == false )
					return false;
				++AttributeLocation;
				break;
				}
			case sgNodeType_Uniform:
				{
				bool Result = AddGLSLDeclaration_Uniform ( Header, Node, Stage );
				if ( Result == false )
					return false;
				break;
				}
			case sgNodeType_Skinning:
				{
				bool Result = AddGLSLDeclaration_Skinning ( Header, Node, Stage );
				if ( Result == false )
					return false;
				break;
				}
			case sgNodeType_BlinnPhong:
				{
				bool Result = AddGLSLDeclaration_BlinnPhong ( Header, Node, Stage );
				if ( Result == false )
					return false;
				break;
				}
			default:
				break;
			}
		}

	if ( Stage == sgStage_Fragment )
		{
		if ( StringBuilder_Append ( Header, "out vec4 FragColor;\n" ) == false )
			return false;
		}

	return true;
	}

static bool AppendNodeStatement ( StringBuilder *Body, const sgNode *Node, const sgShaderStage Stage )
	{
	if ( Node->InlineExpressionInShaderStage[Stage] )
		return true;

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
		case sgNodeType_Divide:
			return AddGLSLBody_Division ( Body, Node, Stage );
		case sgNodeType_Add:
			return AddGLSLBody_Addition ( Body, Node, Stage );
		case sgNodeType_Subtract:
			return AddGLSLBody_Subtraction ( Body, Node, Stage );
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
		if ( AppendNodeStatement ( &Source, Node, sgStage_Vertex ) == false )
			goto OnError;
		}

	// Adds all varying assignments
	for ( unsigned Index = 0; Index < Graph->Nodes.Count; ++Index )
		{
		const sgNode *Node = ( sgNode* ) PointerArray_Get ( &Graph->Nodes, Index );
		if ( Node->UsedInShaderStage[sgStage_Fragment] == false )
			continue;

		if ( Node->Type == sgNodeType_Attribute )
			{
			if ( GetOutputSymbolName ( &OutputName, Node, 0, sgStage_Vertex ) == false )
				goto OnError;
			if ( StringBuilder_Appendf ( &Source, "\tv_%s = %s;\n", Node->Name, OutputName.Data ) == false )
				goto OnError;
			}
		else if ( Node->Type == sgNodeType_Skinning )
			{
			for ( unsigned OutputIndex = 0; OutputIndex < Node->OutputCount; ++OutputIndex )
				{
				StringBuilder VaryingName = {0};
				StringBuilder_Initialize ( &VaryingName );
				if ( ( GetOutputSymbolName ( &OutputName, Node, OutputIndex, sgStage_Vertex ) == false ) ||
				        ( GetOutputSymbolName ( &VaryingName, Node, OutputIndex, sgStage_Fragment ) == false ) ||
				        ( StringBuilder_Appendf ( &Source, "\t%s = %s;\n", VaryingName.Data, OutputName.Data ) == false ) )
					{
					StringBuilder_Destroy ( &VaryingName );
					goto OnError;
					}
				StringBuilder_Destroy ( &VaryingName );
				}
			}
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
		if ( AppendNodeStatement ( &Source, Node, sgStage_Fragment ) == false )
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
		Options.AllowInlining = true;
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

	ClearInlinableNodeFlagsInGraph ( Graph );
	if ( Options.AllowInlining )
		{
		MarkInlinableNodeFlagsInGraph ( Graph, sgStage_Vertex );
		MarkInlinableNodeFlagsInGraph ( Graph, sgStage_Fragment );
		}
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
