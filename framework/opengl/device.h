// ----------------------------------------------------------------
// File: device.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef __OPENGL_DEVICE_H__
#define __OPENGL_DEVICE_H__

#error REMOVEME: legacy crap

#include <framework/func/vector.h>
#include <framework/math/vector2.h>
#include <framework/math/vector3.h>
#include <framework/math/matrix3.h>
#include <framework/math/matrix4.h>

//
// NFramework
//
namespace NFramework
{
	enum
	{
		//
		EProjection_Ortho,
		EProjection_Perspective,
		EProjection_InfPerspective,

		//
		EByte									= 0x1400,
		EUnsignedByte							= 0x1401,
		EShort									= 0x1402,
		EUnsignedShort							= 0x1403,
		EInt									= 0x1404,
		EUnsignedInt							= 0x1405,
		EFloat									= 0x1406,
		EDouble									= 0x140A,

		EMatrixMode_Modelview					= 0x1700,
		EMatrixMode_Projection					= 0x1701,
		EMatrixMode_Texture						= 0x1702,

		EPrimitive_Points						= 0x0000,
		EPrimitive_Lines						= 0x0001,
		EPrimitive_LineLoop						= 0x0002,
		EPrimitive_LineStrip					= 0x0003,
		EPrimitive_Triangles					= 0x0004,
		EPrimitive_TriangleStrip				= 0x0005,
		EPrimitive_TriangleFan					= 0x0006,
		EPrimitive_Quads						= 0x0007,
		EPrimitive_QuadStrip					= 0x0008,
		EPrimitive_ConvexPolygon				= 0x0009,

		EPoint									= 0x1B00,
		ELine									= 0x1B01,
		EFill									= 0x1B02,

		// Point Sprite
		EPointSprite							= 0x8861,
		EPointSizeMin							= 0x8126,
		EPointSizeMax							= 0x8127,
		EPointFadeThresholdSize					= 0x8128,
		EPointDistanceAttenuation				= 0x8129,
		ETexCoordReplace						= 0x8862,

		// Attribs
		EAllAttribBits							= 0x000FFFFF,
		EViewPortBit							= 0x00000800,
		EEnableBit								= 0x00002000,
		EListBit								= 0x00020000,
		EScissorBit								= 0x00080000,
		EColorBuffer							= 0x00004000,
		EDepthBuffer							= 0x00000100,
		EStencilBuffer							= 0x00000400,	

		EColorWriteMask							= 0x0C23,
		EDepthWriteMask							= 0x0B72,

		EDepthTest								= 0x0B71,
		EStencilTest							= 0x0B90,
		ECullFace								= 0x0B44,

		EFront									= 0x0404,
		EBack									= 0x0405,
		EFrontAndBack							= 0x0408,

		// Pixel Format
		ERGB									= 0x1907,
		ERGBA									= 0x1908,
		EBGR									= 0x80E0,
		EBGRA									= 0x80E1,
		ELuminance								= 0x1909,

		// Texturing
		ETextureRect							= 0x84F5,
		ETexture2D								= 0x0DE1,
		ETexture3D								= 0x806F,
		ETextureCubeMap							= 0x8513,
		ETextureCubeMapPosX						= 0x8515,
		ETextureCubeMapNegX						= 0x8516,
		ETextureCubeMapPosY						= 0x8517,
		ETextureCubeMapNegY						= 0x8518,
		ETextureCubeMapPosZ						= 0x8519,
		ETextureCubeMapNegZ						= 0x851A,

		ECompressedRGB_DXT1						= 0x83F0,
        ECompressedRGBA_DXT1					= 0x83F1,
        ECompressedRGBA_DXT3					= 0x83F2,
        ECompressedRGBA_DXT5					= 0x83F3,

		EMaxRectTextureSize						= 0x84F8,

		ETextureEnv								= 0x2300,
		ETextureEnvMode							= 0x2200,
		ECombine								= 0x8570,
		ECombineRGB								= 0x8571,
		EModulate								= 0x2100,
		ERGBScale								= 0x8573,

		ELuminance4								= 0x803F,
		ELuminance8								= 0x8040,
		ELuminance12							= 0x8041,
		ELuminance16							= 0x8042,
		ELuminance16f							= 0x881E,
		ELuminance32f							= 0x8818,
		ERGB8									= 0x8051,
		ERGB16									= 0x8054,
		ERGBA8									= 0x8058,
		ERGBA16									= 0x805B,
		ERGB16f									= 0x881B,
		ERGB32f									= 0x8815,
		ERGBA16f								= 0x881A,
		ERGBA32f								= 0x8814,

		ETextureMagFilter						= 0x2800,
		ETextureMinFilter						= 0x2801,
		ETextureWrapS							= 0x2802,
		ETextureWrapT							= 0x2803,
		ETextureWrapR							= 0x8072,
		EClampToEdge							= 0x812F,
		EClamp									= 0x2900,
		ERepeat									= 0x2901,

		ENearest								= 0x2600,
		ELinear									= 0x2601,
		ENearestMipMapNearest					= 0x2700,
		ELinearMipMapNearest					= 0x2701,
		ENearestMipMapLinear					= 0x2702,
		ELinearMipMapLinear						= 0x2703,

		// Blending
		EBlend									= 0x0BE2,
		EZero									= 0x0,
		EOne									= 0x1,
		ESrcColor								= 0x0300,
		EOneMinusSrcColor						= 0x0301,
		ESrcAlpha								= 0x0302,
		EOneMinusSrcAlpha						= 0x0303,
		EDstAlpha								= 0x0304,
		EOneMinusDstAlpha						= 0x0305,
		EDstColor								= 0x0306,
		EOneMinusDstColor						= 0x0307,
		ESrcAlphaSaturate						= 0x0308,

		//
		ENever									= 0x0200,
		ELess									= 0x0201,
		EEqual									= 0x0202,
		ELEqual									= 0x0203,
		EGreater								= 0x0204,
		ENotEqual								= 0x0205,
		EGEqual									= 0x0206,
		EAlways									= 0x0207,

		// Client State
		EClientState_VertexArray				= 0x8074,
		EClientState_NormalArray				= 0x8075,
		EClientState_TexCoordArray				= 0x8078,
		EClientState_ColorArray					= 0x8076,

		// Alpha Test
		EAlphaTest								= 0x0BC0,
		EAlphaTestRef							= 0x0BC2,
		EAlphaTestFunc							= 0x0BC1,

		// Stencil
		EKeep									= 0x1E00,
		EReplace								= 0x1E01,
		EIncrease								= 0x1E02,
		EDecrease								= 0x1E03,
		EIncreaseWrap							= 0x8507,
		EDecreaseWrap							= 0x8508,
		EInvert									= 0x150A,

		// Occlusion Query
		ESamplesPassed							= 0x8914,
		EQueryCounterBits						= 0x8864,
		ECurrentQuery							= 0x8865,
		EQueryResult							= 0x8866,
		EQueryResultAvailable					= 0x8867,

		// GLSL
		EShadingLanguageVersion					= 0x8B8C,
		EProgramObject							= 0x8B40,

		EObjectType								= 0x8B4E,
		EObjectSubType							= 0x8B4F,
		EObjectDeleteStatus						= 0x8B80,
		EObjectCompileStatus					= 0x8B81,
		EObjectLinkStatus						= 0x8B82,
		EObjectValidateStatus					= 0x8B83,
		EObjectInfoLogLength					= 0x8B84,
		EObjectAttachedObjects					= 0x8B85,
		EObjectActiveUniforms					= 0x8B86,
		EObjectActiveUniformMaxLength			= 0x8B87,
		EObjectShaderSourceLength				= 0x8B88,
		EShaderObject							= 0x8B48,

		EFloatVec2								= 0x8B50,
		EFloatVec3								= 0x8B51,
		EFloatVec4								= 0x8B52,
		EIntVec2								= 0x8B53,
		EIntVec3								= 0x8B54,
		EIntVec4								= 0x8B55,
		EBool									= 0x8B56,
		EBoolVec2								= 0x8B57,
		EBoolVec3								= 0x8B58,
		EBoolVec4								= 0x8B59,
		EFloatMat2								= 0x8B5A,
		EFloatMat3								= 0x8B5B,
		EFloatMat4								= 0x8B5C,

		EVertexShader							= 0x8B31,
		EFragmentShader							= 0x8B30
	};

	//
	// CDevice
	//
	class CDevice
	{
	public:
		CDevice();
		~CDevice();

		bool						Init(int,int);
		void						Shutdown();

		void						DumpStates();

		//
		// Low-Level Operations
		//
		void						ClearBuffers(int);

		void						Begin(int);
		void						End();
		void						Flush();

		void						SetColor(int,int,int);
		void						SetColor(int,int,int,int);
		void						SetColor(fp32,fp32,fp32);
		void						SetColor(fp32,fp32,fp32,fp32);
		void						SetColor(const ivec3 &);
		void						SetColor(const vec3 &);

		void						Vertex(const ivec2 &);
		void						Vertex(const ivec3 &);
		void						Vertex(const vec2 &);
		void						Vertex(const vec3 &);
		void						Vertex(int,int);
		void						Vertex(int,int,int);
		void						Vertex(int,int,int,int);
		void						Vertex(fp32,fp32);
		void						Vertex(fp32,fp32,fp32);
		void						Vertex(fp32,fp32,fp32,fp32);

		void						Normal(const vec3 &);

		void						TexCoord(uint8,const ivec2 &);
		void						TexCoord(uint8,const vec2 &);
		void						TexCoord(uint8,const vec3 &);
		void						TexCoord(uint8,const vec4 &);
		void						TexCoord(uint8,int,int);
		void						TexCoord(uint8,fp32,fp32);
		void						TexCoord(uint8,fp32,fp32,fp32);

		void						ReadPixels(int,int,int,int,int,int,void *);

		vec3						Project(const vec3 &);

		// States/Modes
		void						SetState(int,bool);
		bool						StateEnabled(int);
		void						PushAttrib(int);
		void						PopAttrib();

		void						SetColorMask(bool,bool,bool,bool);
		void						SetDepthMask(bool);
		void						SetStencilMask(uintr);
		void						SetStencilFunc(int,int,uintr);
		void						SetStencilOp(int,int,int);
		void						SetStencilFuncSeparate(int _FrontFunc,int _BackFunc,int _Ref,int _Mask);
		void						SetStencilOpSeparate(int _Face,int _Fail,int _ZFail,int _ZPass);
		void						SetAlphaFunc(int,fp32);
		void						SetBlendFunc(int,int);
		void						SetDepthFunc(int);
		void						SetCullFace(int);
		void						SetPointSize(fp32);
		void						SetLineWidth(fp32);
		void						SetClearColor(fp32,fp32,fp32,fp32);
		void						SetViewportRaw(int,int,int,int);
		void						SetPolygonMode(int,int);
		void						PointParameter(int, fp32);
		void						PointParameter(int, const fp32 *);

		// Transforming & Matrices
		void						Translate(const vec3 &);
		void						Translate(fp32,fp32,fp32);
		void						Translate(int,int,int);
		void						Rotate(fp32,const vec3 &);
		void						Rotate(fp32,fp32,fp32,fp32);
		void						Scale(fp32,fp32,fp32);
		void						LookAt(const vec3 &,const vec3 &,const vec3 &);

		void						PushMatrix();
		void						PopMatrix();

		void						MatrixMode(int);
		void						LoadMatrix(const fp32 *);
		void						MultMatrix(const fp32 *);
		void						LoadIdentityMatrix();

		void						SetPerspectiveMatrix(fp32,fp32,fp32,fp32);

		// Textureing
		uintr						Texture_CreateHandle();
		void						Texture_DeleteHandle(uintr);
		void						Texture_Bind(int,uintr);
		void						Texture_Create2D(int _Target, int _InternalFormat, int _Format, int _Size, int _Width, int _Height, const void *_pData);
		void						Texture_Create2DMipmap(int _Target, int _InternalFormat, int _Format, int _Size, int _Width, int _Height, const void *_pData);
		void						Texture_Create3D(int _Target, int _InternalFormat, int _Format, int _Size, int _Width, int _Height, int _Depth, const void *_pData);
		void						Texture_Parameter(int,int,int);
		void						Texture_Parameter(int,int,fp32);
		void						Texture_Env(int,int,int);
		void						Texture_CopyImage2D(int,int,int,int,int,int);
		void						Texture_SetActiveUnit(uint8);
		void						Texture_SetClientActiveUnit(uint8);

		// Display Lists
		uintr						DisplayList_CreateHandles(uint16);
		void						DisplayList_DeleteHandles(uintr,uint16);
		void						DisplayList_New(uintr);
		void						DisplayList_End();
		void						DisplayList_SetBase(int);
		void						DisplayList_Call(uintr);
		void						DisplayList_Call(uintr,uintr,const void *);

		//
		// Vertex Arrays
		//
		void						VA_DrawArray(int _Mode,int _Count);
		void						VA_DrawElements(int _Mode,int _Type,int _Count,const void *_pIndices);
		void						VA_MultiDrawArray(int _Mode,int *_pFirst,int *_pCount,int _PrimCount);
		void						VA_MultiDrawElements(int _Mode,int _Type,int *_pCount,const void **_pIndices,int _PrimCount);

		void						VA_VertexPointer(int _Size,int _Type,const void *_pData);
		void						VA_VertexPointer(int _Size,int _Type,int _Stride,const void *_pData);
		void						VA_NormalPointer(int _Type,const void *_pData);
		void						VA_NormalPointer(int _Type,int _Stride,const void *_pData);
		void						VA_TexCoordPointer(int _Size,int _Type,const void *_pData);
		void						VA_TexCoordPointer(int _Size,int _Type,int _Stride,const void *_pData);
		void						VA_ColorPointer(int _Size,int _Type,const void *_pData);
		void						VA_ColorPointer(int _Size,int _Type,int _Stride,const void *_pData);
		void						VA_LockVertexArrays(uintr,uintr);
		void						VA_UnlockVertexArrays();

		void						VA_EnableClientState(uintr);
		void						VA_DisableClientState(uintr);
		void						VA_EnableVertexArray();
		void						VA_DisableVertexArray();
		void						VA_EnableNormalArray();
		void						VA_DisableNormalArray();
		void						VA_EnableTexCoordArray();
		void						VA_DisableTexCoordArray();
		void						VA_EnableColorArray();
		void						VA_DisableColorArray();

		//
		// Vertex Buffer Objects
		//
		void						VBO_Create(uintr *);
		void						VBO_Delete(uintr *);
		void						VBO_Bind(uintr);
		void						VBO_BufferData(const void *,uintr);

		//
		// Occlusion Query
		//
		void						OQ_CreateHandles(int,uintr *);
		void						OQ_DeleteHandles(int,const uintr *);
		void 						OQ_BeginQuery(int,uintr);
		void 						OQ_EndQuery(int);
		void 						OQ_GetQuery(int,int,int *);
		void 						OQ_GetQueryObject(uintr,int,int *);
		void 						OQ_GetQueryObject(uintr,int,uintr *);

		//
		// GLSL
		//
		uintr						GLSL_CreateProgramObject();
		uintr						GLSL_CreateShaderObject(uintr);
		void						GLSL_DeleteObject(uintr);
		void						GLSL_GetObjectParameter(uintr,uintr,int &);
		void						GLSL_GetInfoLog(uintr,uintr,char *);
		void						GLSL_UseProgramObject(uintr);
		void						GLSL_AttachObject(uintr,uintr);
		void						GLSL_ShaderSource(uintr,int,const char *);
		int							GLSL_CompilerShader(uintr);
		int							GLSL_LinkProgram(uintr);

		int							GLSL_GetUniformLocation(uintr,const char *);
		void						GLSL_SetUniform(int,int);
		void						GLSL_SetUniform(int,fp32);
		void						GLSL_SetUniform(int,const vec2 &);
		void						GLSL_SetUniform(int,const vec3 &);
		void						GLSL_SetUniform(int,const mat3 &,bool);
		void						GLSL_SetUniform(int,const mat4 &,bool);

		//
		//
		//
		void						UpdateMatrices();
		void						LoadProjectionBiasMatrix();

		void						SetFOV(int);
		void						SetNearClip(fp32);
		void						SetFarClip(fp32);
		uint8						FOV()													const	{ return m_FOV;						}
		float						NearClip()												const	{ return m_NearClip;				}
		float						FarClip()												const	{ return m_FarClip;					}
		const fp32*					ModelviewMatrix()										const	{ return m_ModelviewMatrix;			}
		const fp32*					ProjectionMatrix()										const	{ return m_ProjectionMatrix;		}

		void						SetViewport(int,int,int,int);
		void						ResetViewport();
		void						SetClipRegion(int,int,int,int);
		void						DisableClipRegion();
		void						SetCurrentProjection();
		void						SetPerspectiveProjection();
		void						SetInfinityPerspectiveProjection();
		void						SetOrthoProjection();
		void						SetNormOrthoProjection();
		void						SwitchToOrtho();
		void						SwitchToOrtho(int w, int h);
		void						SwitchToNormOrtho();
		void						PopProjection();

		//
		// Device Information
		//
		int							Vendor();
		int							Model();
		const char*					NameString();
		const char*					VendorString();
		const char*					VersionString();
		const char*					ExtensionString();
		const char*					ShadingLanguageVersionString();

		int							TextureUnits()											const	{ return m_TextureUnits;		}

		bool						ExtensionSupported(const char *);

	private:
		int							m_Vendor;
		int							m_Model;

		//
		int							m_DisplayWidth;
		int							m_DisplayHeight;

		int32						m_CurrentProjection;
		int32						m_PrevProjection;
		uint16						m_ViewportWidth;
		uint16						m_ViewportHeight;
		int							m_TextureUnits;

		fp32						m_NearClip;
		fp32						m_FarClip;
		uint8						m_FOV;

		fp32						m_ModelviewMatrix[16];
		fp32						m_ProjectionMatrix[16];
		mat4						m_ProjectionBiasMatrix;

		TVector<uintr>				m_TextureNames;
		TVector<uintr>				m_DisplayLists;
		TVector<uintr>				m_ProgramObjects;
		TVector<uintr>				m_ShaderObjects;
	};

	extern CDevice *g_pGLDevice;

}

#endif
