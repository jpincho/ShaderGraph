#pragma once
#include "../ShaderGraph.h"

typedef struct
	{
	struct
		{
		unsigned Major, Minor;
		} GLSLVersion;
	bool AllowInlining;
	} GLSLGeneratorOptions;

GLSLGeneratorOptions sgGetDefaultGLSLGeneratorOptions ( void );
bool sgGenerateGLSL ( const sgGraphHandle GraphHandle, const GLSLGeneratorOptions Options, char **OutVertexShader, char **OutFragmentShader );

const char *sgStringifyNodeType ( const sgNodeType Value );
const char *sgStringifyValueType ( const sgValueType Value );
