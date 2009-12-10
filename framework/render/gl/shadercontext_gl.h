// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: shadercontext_gl.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/file.h>
#include <framework/base/system.h>
#include <framework/base/filepath.h>
#include <framework/base/streamutil.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CShaderContext_GL
	// Description: OpenGL Shader Context
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CShaderContext_GL : public CTraverseCallback
	{
		enum ESection
		{
			SECTION_VOID,
			SECTION_SETUP,
			SECTION_ALLPROGRAM,
			SECTION_VERTEXPROGRAM,
			SECTION_FRAGMENTPROGRAM
		};

		struct SShaderContent
		{
			CString m_VertexProgramSource;		// #vertexprogram block
			CString m_FragmentProgramSource;		// #fragmentprogram block
			TArray<CString> m_Setup;		// #setup block
		};

	public:
		struct SShader
		{
			SShader() : m_hShader(0), m_nUniforms(0) { }
			~SShader() { }

			uint m_hShader;
			int8 m_nUniforms;
			int16 m_hUniforms[RD_MAX_SHADERUNIFORM];
		};

		CShaderContext_GL();
		~CShaderContext_GL();

		void LoadShaders(const char *pPath);
		void ReloadShaders();

		SShader* GetShader(int32 Shader, int32 Variation);

	private:
		void OnFile(const CFilePath &ParentDirectory, const char *pName);

		bool LoadShader(const CFilePath &Filename);
		void ParseShader(CInputStream &, const CFilePath &, SShaderContent &, ESection = SECTION_VOID);
		void ParseVariationFlags(const SShaderContent &, TArray<CString> &rVariationFlags);

		bool CompileProgram(int hProgram);
		bool CompileCombination(SShader &, const SShaderContent &, const TArray<CString> *pFlagCombination);

		void SetupShader(SShader &, const SShaderContent &);
		void DeleteShaders();

		TArray< TPodArray<int> > GenCombination(int n);

		uint64 GetKey(uint32 Shader, uint32 Variation) { return uint64(Shader) | (uint64(Variation)<<32); }

	private:
		TMap<uint64, SShader> m_Shaders;
		TArray<CString> m_ShaderFilenames;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Name:		CShaderContext_GL
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	CShaderContext_GL::CShaderContext_GL()
	{
		m_Shaders.Reserve(512);
	}
				  
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	~CShaderContext_GL
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	CShaderContext_GL::~CShaderContext_GL()
	{
		DeleteShaders();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	DeleteShaders
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void CShaderContext_GL::DeleteShaders()
	{
		TMap<uint64, SShader>::CIterator It = m_Shaders.GetIterator();

		while (It)
		{
			glDeleteProgram(It->m_hShader);
			++It;
		}

		m_Shaders.Clear();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Name:		LoadShaders
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void CShaderContext_GL::LoadShaders(const char *pPath)
	{
		Sys_TraverseDirectory(pPath, false, this);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	ReloadShaders
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void CShaderContext_GL::ReloadShaders()
	{
#ifndef D_CONF_RELEASE
		DeleteShaders();

		for (int i = 0; i < m_ShaderFilenames.GetSize(); i++)
			LoadShader(m_ShaderFilenames[i]);
#endif
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetShader
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	CShaderContext_GL::SShader* CShaderContext_GL::GetShader(int32 Shader, int32 Variation)
	{
		uint64 Key = GetKey(Shader, Variation);

		TMap<uint64, SShader>::CIterator It = m_Shaders.Find(Key);

		if (It)
			return &*It;

		return 0x0;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Name:		OnFile
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void CShaderContext_GL::OnFile(const CFilePath &ParentDirectory, const char *pName)
	{
		CFilePath CompletePath = ParentDirectory;
		CompletePath.SetFilename(pName);

		if (CompletePath.GetExtension() != "glsl")
			return;

		if (LoadShader(CompletePath))
		{
#ifndef D_CONF_RELEASE
			m_ShaderFilenames.PushBack(CompletePath);
#endif
		}
		else
		{
			F_TRACE("Failed to load shader '%s'\n", pName);
			F_BREAKPOINT;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Name:		LoadShader
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	bool CShaderContext_GL::LoadShader(const CFilePath &Filename)
	{
		// Read shader
		CBufferedFileReader File;

		if (!File.Open(Filename))
		{
			F_TRACE("CShaderContext_GL: '%s' not found\n", Filename.GetString().GetPtr());
			return false;
		}

		// Compute shader hash name
		CFilePath HashName(Filename);
		HashName.StripExtension();
		HashName.StripPath();

		int32 Hash = Hash32(HashName);

		// Return if this shader already is loaded
		if (m_Shaders.Find(GetKey(Hash, 0)).IsValid())
			return false;

		// Read shader
		SShaderContent ShaderContent;
		TArray<CString> VariationFlags;
		CFilePath Path = Filename;
		Path.StripFilename();

		ParseShader(File, Path, ShaderContent);
		ParseVariationFlags(ShaderContent, VariationFlags);

		//if (Vendor == RD_VENDOR_ATI)
		//	CShaderFactory::AddGlobalDefine("D_ATI");
		//else if (Vendor == RD_VENDOR_INTEL)
		//	CShaderFactory::AddGlobalDefine("D_INTEL");
		//else if (Vendor == RD_VENDOR_NVIDIA)
		//	CShaderFactory::AddGlobalDefine("D_NVIDIA");

		// Compile base
		{
			SShader Shader;
			if (!CompileCombination(Shader, ShaderContent, 0x0))
				return false;

			uint64 Key = GetKey(Hash, 0);
			m_Shaders[Key] = Shader;
		}

		// Compile combinations
		TArray< TPodArray<int> > Combination = GenCombination(VariationFlags.GetSize());

		for (int i = Combination.GetSize(); i--;)
		{
			const TPodArray<int> &iFlags = Combination[i];

			SShader Shader;
			int32 CombinationKey = 0;
			TArray<CString> FlagCombination;

			for (int j = iFlags.GetSize(); j--;)
			{
				int iFlag = iFlags[j];
				FlagCombination.PushBack(VariationFlags[iFlag]);
				CombinationKey |= 1 << iFlag;
			}

			if (!CompileCombination(Shader, ShaderContent, &FlagCombination))
				return false;

			uint64 Key = GetKey(Hash, CombinationKey);
			m_Shaders[Key] = Shader;
		}

		RD_CHECKERRORS();

		return true;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	CompileCombination
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	bool CShaderContext_GL::CompileCombination(SShader &rShader, const SShaderContent &ShaderContent, const TArray<CString> *pFlagCombination)
	{
		CString VertexProgramSource;
		CString FragmentProgramSource;

		VertexProgramSource += "#version 140\n";
		VertexProgramSource += "#define VERTEXPROGRAM\n";
		VertexProgramSource += "precision highp float;\n";

		FragmentProgramSource += "#version 140\n";
		FragmentProgramSource += "#define FRAGMENTPROGRAM\n";
		FragmentProgramSource += "precision highp float;\n";

		if (pFlagCombination)
		{
			for (int i = pFlagCombination->GetSize(); i--;)
			{
				VertexProgramSource += "#define ";
				VertexProgramSource += (*pFlagCombination)[i];
				VertexProgramSource += "\n";
				FragmentProgramSource += "#define ";
				FragmentProgramSource += (*pFlagCombination)[i];
				FragmentProgramSource += "\n";
			}
		}

		VertexProgramSource += ShaderContent.m_VertexProgramSource;
		FragmentProgramSource += ShaderContent.m_FragmentProgramSource;

		// Compile vertex program
		int hVertexProgram = 0;

		if (VertexProgramSource.GetLength() > 0)
		{
			const char *pSource = VertexProgramSource.GetPtr();
			const int Length = VertexProgramSource.GetLength();

			hVertexProgram = glCreateShader(GL_VERTEX_SHADER);
			glShaderSource(hVertexProgram, 1, &pSource, &Length);

			if (!CompileProgram(hVertexProgram))
			{
				glDeleteShader(hVertexProgram);
				return false;
			}
		}

		// Compile fragment program
		int hFragmentProgram = 0;

		if (FragmentProgramSource.GetLength() > 0)
		{
			const char *pSource = FragmentProgramSource.GetPtr();
			const int Length = FragmentProgramSource.GetLength();

			hFragmentProgram = glCreateShader(GL_FRAGMENT_SHADER);
			glShaderSource(hFragmentProgram, 1, &pSource, &Length);

			if (!CompileProgram(hFragmentProgram))
			{
				glDeleteShader(hFragmentProgram);
				return false;
			}
		}

		// Link
		{
			int Status = 0;
			int LogLength = 0;
			int hProgram = glCreateProgram();

			// Attach programs
			if (hVertexProgram != 0)
				glAttachShader(hProgram, hVertexProgram);
			if (hFragmentProgram != 0)
				glAttachShader(hProgram, hFragmentProgram);
			//for (int i = 0; i < VertexProgramDeps.GetSize(); i++)
			//	glAttachShader(hProgram, VertexProgramDeps[i]);
			//for (int i = 0; i < FragmentProgramDeps.GetSize(); i++)
			//	glAttachShader(hProgram, FragmentProgramDeps[i]);

			// Delete unused objects
			glDeleteShader(hVertexProgram);
			glDeleteShader(hFragmentProgram);

			// Bind attrib indices
			glBindAttribLocation(hProgram, RD_VERTEXATTRIB_POSITION,	"VPosition");
			glBindAttribLocation(hProgram, RD_VERTEXATTRIB_NORMAL,		"VNormal");
			glBindAttribLocation(hProgram, RD_VERTEXATTRIB_TANGENT,		"VTangent");
			glBindAttribLocation(hProgram, RD_VERTEXATTRIB_TEXCOORD0,	"VTexCoord0");
			glBindAttribLocation(hProgram, RD_VERTEXATTRIB_TEXCOORD1,	"VTexCoord1");
			glBindAttribLocation(hProgram, RD_VERTEXATTRIB_COLOR,		"VColor");

			// Bind color outputs
			//glBindFragDataLocation(hProgram, 0, "gl_FragColor");
			//glBindFragDataLocation(hProgram, 1, "OutColor1");
			//glBindFragDataLocation(hProgram, 2, "OutColor2");
			//glBindFragDataLocation(hProgram, 3, "OutColor3");

			// Link
			glLinkProgram(hProgram);

			// Query link status
			glGetProgramiv(hProgram, GL_LINK_STATUS, &Status);
			glGetProgramiv(hProgram, GL_INFO_LOG_LENGTH, &LogLength);

			if (!Status && LogLength > 0)
			{
				char *pLog = new char [LogLength + 1];

				glGetProgramInfoLog(hProgram, LogLength, 0x0, pLog);
				glDeleteProgram(hProgram);

				F_TRACE("Shader link error: %s\n", pLog);

				F_SAFEARRAYDELETE(pLog);

				return false;
			}

			rShader.m_hShader = hProgram;
		}

		// Setup
		SetupShader(rShader, ShaderContent);

		return true;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Name:		ParseShader
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void CShaderContext_GL::ParseShader(CInputStream &rStream, const CFilePath &Path, SShaderContent &rOutput, ESection InitialSection)
	{
		CString Line;
		ESection Section = InitialSection;

		// Read file
		while (!rStream.IsEOF())
		{
			CStreamUtil::ReadLine(rStream, Line);

			// #include
			if (Line.BeginsWith("#include "))
			{
				CString Filename = Line;
				Filename.Replace("#include ", "");
				Filename.RemoveAll('"');

				CFilePath NewPath = Path;
				NewPath.Concat(Filename);

				// Read file
				CBufferedFileReader FileStream;

				if (!FileStream.Open(NewPath))
				{
					F_TRACE("  error: include file '%s' not found.\n", Filename.GetPtr());
					F_ASSERT(false);
					continue;
				}

				ParseShader(FileStream, Path, rOutput, Section);
			}
			// Setup
			else if (Line == "#setup")
			{
				Section = SECTION_SETUP;
			}
			// Shared
			else if (Line == "#allprogram")
			{
				Section = SECTION_ALLPROGRAM;
			}
			// Vertex Shader
			else if (Line == "#vertexprogram")
			{
				Section = SECTION_VERTEXPROGRAM;
			}
			// Fragment Shader
			else if (Line == "#fragmentprogram")
			{
				Section = SECTION_FRAGMENTPROGRAM;
			}
			else if (Section == SECTION_SETUP)
			{
				rOutput.m_Setup.PushBack(Line);
			}
			else
			{
				Line += '\n';

				if (Section == SECTION_ALLPROGRAM)
				{
					rOutput.m_VertexProgramSource += Line;
					rOutput.m_FragmentProgramSource += Line;
				}
				else if (Section == SECTION_VERTEXPROGRAM)
					rOutput.m_VertexProgramSource += Line;
				else if (Section == SECTION_FRAGMENTPROGRAM)
					rOutput.m_FragmentProgramSource += Line;
			}
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Name:		CompileProgram
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	bool CShaderContext_GL::CompileProgram(int hProgram)
	{
		int Status = 0;
		int LogLength = 0;

		glCompileShader(hProgram);
		glGetShaderiv(hProgram, GL_COMPILE_STATUS, &Status);
		glGetShaderiv(hProgram, GL_INFO_LOG_LENGTH, &LogLength);

		RD_CHECKERRORS();

		if (!Status && LogLength > 0)
		{
			char *pLog = new char [LogLength + 1];

			glGetShaderInfoLog(hProgram, LogLength, 0x0, pLog);

			F_TRACE("Shader compilation error: %s\n", pLog);
			F_SAFEARRAYDELETE(pLog);
		}

		RD_CHECKERRORS();

		return Status != 0;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	ParseVariationFlags
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void CShaderContext_GL::ParseVariationFlags(const SShaderContent &ShaderContent, TArray<CString> &rVariationFlags)
	{
		char pName[256];

		for (int i = 0; i < ShaderContent.m_Setup.GetSize(); i++)
		{
			const CString &Line = ShaderContent.m_Setup[i];

			F_ASSERT(Line.GetLength() < 255);

			if (Line.BeginsWith("bind_variation"))
			{
				*pName = 0;

				StringParse(Line.GetPtr(), "%*s %s", pName);

				if (*pName)
					rVariationFlags.PushBack(pName);
			}
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	SetupShader
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void CShaderContext_GL::SetupShader(SShader &rShader, const SShaderContent &ShaderContent)
	{
		int hProgram = rShader.m_hShader;
		int iSamplerUnit = 0;
		char pName[256];

		for (int i = 0; i < ShaderContent.m_Setup.GetSize(); i++)
		{
			const CString &Line = ShaderContent.m_Setup[i];

			F_ASSERT(Line.GetLength() < 255);

			if (Line.BeginsWith("bind_sampler"))
			{
				StringParse(Line.GetPtr(), "%*s %s %i", pName, &iSamplerUnit);

				int hUniform = glGetUniformLocation(hProgram, pName);
				if (hUniform != -1)
				{
					glUseProgram(hProgram);
					glUniform1i(hUniform, iSamplerUnit);
				}
			}
			else if (Line.BeginsWith("bind_uniform"))
			{
				F_ASSERT2(rShader.m_nUniforms < RD_MAX_SHADERUNIFORM, "Too many shader uniforms");

				StringParse(Line.GetPtr(), "%*s %s", pName);

				int hUniform = glGetUniformLocation(hProgram, pName);
				rShader.m_hUniforms[rShader.m_nUniforms++] = hUniform;
			}
		}

		//int iBlock = glGetUniformBlockIndex(hProgram, "TestUniformBuffer");
		//if (iBlock != GL_INVALID_INDEX)
		//{
		//	int DataSize = 0;
		//	glGetActiveUniformBlockiv(hProgram, iBlock, GL_UNIFORM_BLOCK_DATA_SIZE, &DataSize);


		//	__asm nop;
		//}		
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GenCombination
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	TArray< TPodArray<int> > CShaderContext_GL::GenCombination(int n)
	{
		if (n > 1)
		{
			TArray< TPodArray<int> > res;
			TArray< TPodArray<int> > c = GenCombination(n-1);

			res.Append(c);

			TInplaceArray<TPodArray<int>, 1> a;
			a.Expand(1);
			a[0].PushBack(n-1);

			res.Append(a);

			for (int i = 0; i < c.GetSize(); i++)
			{
				TPodArray<int> t;
				TPodArray<int> b;
				b.PushBack(n-1);

				t.Append(c[i]);
				t.Append(b);

				TInplaceArray< TPodArray<int>, 1 > k;
				k.PushBack(t);

				res.Append(k);
			}

	   		return res;
		}
		else if (n == 1)
		{
			TArray< TPodArray<int> > a;
			a.Expand(1);
			a[0].PushBack(0);
			return a;
		}

		return TArray< TPodArray<int> >();
	}
}
