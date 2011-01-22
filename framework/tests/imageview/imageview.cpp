#include <cstdio>
#include <framework/base/array.h>
#include <framework/base/random.h>
#include <framework/base/file.h>
#include <framework/base/filepath.h>
#include <framework/base/stepinfo.h>
#include <framework/system/system.h>
#include <framework/system/threadpool.h>
#include <framework/input/inputdrv.h>
#include <framework/render/image.h>
#include <framework/render/texture.h>
#include <framework/render/renderdrv.h>

#include <sdk/glew/glew.h>

const int MAX_PRECACHE = 8;

class AImagePrecacheJob : public FThreadPoolJob
{
public:
	AImagePrecacheJob() : m_pFilename(0x0) { }

	void operator () ()
	{
		FBlockFileReader Stream(m_pFilename);

		m_Mutex.Lock();
		m_Image.Destroy();
		m_Image.Load(Stream);
		m_Mutex.Unlock();
	}

	FImage m_Image;
	FMutex m_Mutex;
	FThread m_Thread;
	const char* m_pFilename;
};

class AApplication : public FTraverseCallback
{
public:
	AApplication(const char* pPath)
	{
		// Init
		InitializeDisplay();

		NInputKit::Initialize();
		//if (m_RenderDrv.IsFullscreen() == false)
		NInputKit::ShowSystemCursor();

		m_hThread = SYS_THREAD_INVALID;
		m_iLoadImage = 0;
		m_iDisplayImage = 0;
		m_iDisplayImageNext = 0;
		m_DisplayImageId = 0;
		m_Files.Reserve(100000);

		// Collect files
		Sys_TraverseDirectory(CFilePath(pPath, true), true, this);

		// Slideshow
		DoSlideShow();
	}

	~AApplication()
	{
		Sys_ThreadWait(m_hThread);

		m_DisplayTexture.Destroy();

		NInputKit::Finalize();

		FinalizeDisplay();
	}

	void InitializeDisplay()
	{
		const int Width = 640;//1280;
		const int Height = 480;//1024;

		m_RenderDrv.Create(0, Width, Height, "ImageView");

		mat4 P;
		P.LoadOrthoProjection(-Width/2, Width/2, Height/2, -Height/2, -100, 100);

		glColor3f(1.0f, 1.0f, 1.0f);
		glEnable(GL_TEXTURE_2D);
		glDisable(GL_CULL_FACE);
		glDisable(GL_DEPTH_TEST);
	}

	void FinalizeDisplay()
	{
		m_RenderDrv.Destroy();
	}

	void OnFile(const FFilePath& ParentDirectory, const char* pName)
	{
		CString CompletePath = ParentDirectory;
		CompletePath += pName;

		m_Files.PushBack(CompletePath);
	}

	void DoSlideShow()
	{
		if (m_Files.IsEmpty())
			return;

		CKeyboard Keyboard;
		NInputKit::AddController(&Keyboard);

		CStepInfo StepInfo;
		CString DisplayFilename;

		while (!Keyboard.IsKeyPressed(KEY_ESC))
		{
			const fp32 ZoomAmount = 2.0f;
			const fp32 MoveAmount = 4.0f;

			// Check input
			if (Keyboard.IsKeyPressed('X'))
				m_Zoom *= ZoomAmount;
			else if (Keyboard.IsKeyPressed('Z'))
				m_Zoom /= ZoomAmount;

			if (Keyboard.IsKeyDown('W'))
				m_Translation.y += MoveAmount;
			if (Keyboard.IsKeyDown('S'))
				m_Translation.y -= MoveAmount;
			if (Keyboard.IsKeyDown('A'))
				m_Translation.x += MoveAmount;
			if (Keyboard.IsKeyDown('D'))
				m_Translation.x -= MoveAmount;

			// Precache images
			{
				bool bIsThreadIdle = !Sys_ThreadIsActive(m_hThread);

				if (bIsThreadIdle)
				{
					if (m_Order.IsEmpty())
						GenSlideShowOrder();

					bool bLoadImageInvalid = !m_Precache[m_iLoadImage].m_Image.IsValid();

					if (bLoadImageInvalid)
					{
						int iRand = CRandom::ms_Global.RandomInt32(m_Order.GetSize() - 1);
						int iFile = m_Order[iRand];

						m_hThread = SYS_THREAD_INVALID;

						m_Order.RemoveAt(iRand);
						m_Precache[m_iLoadImage].m_pThreadHandle = &m_hThread;
						m_Precache[m_iLoadImage].m_pFilename = m_Files[iFile].GetPtr();
						m_hThread = Sys_ThreadCreate(LoadImageAsync, &m_Precache[m_iLoadImage]);

						Sys_ThreadWait(m_hThread);

						F_TRACE("Loading '%s'...", m_Precache[m_iLoadImage].m_pFilename);
					}

					m_iLoadImage = (m_iLoadImage+1) % MAX_PRECACHE;
				}
			}

			// Update display image
			{
				m_Precache[m_iDisplayImage].m_Mutex.Lock();

				bool bTimeIsUp = m_Timer.GetElapsedTime() > 1.3f;
				bool bSpacePressed = Keyboard.IsKeyPressed(KEY_SPACE);
				bool bDisplayImageValid = m_Precache[m_iDisplayImage].m_Image.IsValid();
				bool bDisplayTextureInvalid = !m_DisplayTexture.IsValid();

				if (bDisplayImageValid && bDisplayTextureInvalid || bTimeIsUp || bSpacePressed)
				{
					m_iDisplayImage = m_iDisplayImageNext;
					DisplayFilename = m_Precache[m_iDisplayImage].m_pFilename;

					m_DisplayTexture.Destroy();
					m_DisplayTexture.Create(m_Precache[m_iDisplayImage].m_Image, RD_FILTER_BILINEAR, RD_CLAMP_EDGE);
					m_Precache[m_iDisplayImage].m_Image.Destroy();
					m_Precache[m_iDisplayImage].m_Mutex.Unlock();
					m_iDisplayImageNext = (m_iDisplayImage+1) % MAX_PRECACHE;
					m_DisplayImageId++;

					m_Timer.Reset();
					m_Zoom = 1.0f;
					m_Translation = vec2(0, 0);
				}
				else
					m_Precache[m_iDisplayImage].m_Mutex.Unlock();
			}

			// Draw
			if (m_DisplayTexture.IsValid())
				DrawTexture(m_DisplayTexture);

			FSystem::Sleep(0.01f);
			NInputKit::Update(StepInfo);

			StepInfo.Step();

			//for (int i = 0; i < MAX_PRECACHE; i++)
			//{
			//	int bOk = m_Precache[i].m_Image.IsValid();

			//	CLog::Write("%i ", bOk);
			//}
			//CLog::Write("\n");
		}

		NInputKit::RemoveController(&Keyboard);
	}

	void GenSlideShowOrder()
	{
		int Size = m_Files.GetSize();

		m_Order.SetSize(Size);

		for (int i = 0; i < Size; i++)
			m_Order[i] = i;
	}

	void DrawTexture(const FTexture& Texture)
	{
		uint glTexture = *((uint*)&Texture+3);

		glBindTexture(GL_TEXTURE_2D, glTexture);

		int w = Texture.GetWidth();
		int h = Texture.GetHeight();
		int sw = m_RenderDrv.GetMainRenderTargetSize().x;
		int sh = m_RenderDrv.GetMainRenderTargetSize().y;

		// Scale down
		if (w > sw)
		{
			int num = sw;
			int denom = w;

			w = w * num / denom;
			h = h * num / denom;
		}
		if (h > sh)
		{
			int num = sh;
			int denom = h;

			w = w * num / denom;
			h = h * num / denom;
		}

		// Scale up
		{
			int num = (sw-w) < (sh-h) ? sw : sh;
			int denom = (sw-w) < (sh-h) ? w : h;

			w = w * num / denom;
			h = h * num / denom;
		}

		// Draw
		glClear(GL_COLOR_BUFFER_BIT);

		glLoadIdentity();
		glScalef(m_Zoom, m_Zoom, 1);
		glTranslatef(m_Translation.x, m_Translation.y, 0);

		fp32 HalfW = w / 2.0f;
		fp32 HalfH = h / 2.0f;

		glBegin(GL_QUADS);
		glTexCoord2i(0, 0);
		glVertex2f(-HalfW, -HalfH);
		glTexCoord2i(0, 1);
		glVertex2f(-HalfW, HalfH);
		glTexCoord2i(1, 1);
		glVertex2f(HalfW, HalfH);
		glTexCoord2i(1, 0);
		glVertex2f(HalfW, -HalfH);
		glEnd();

		m_RenderDrv.PageFlip();
		NMemoryManager::ValidateMemory();
	}

private:
	int m_iLoadImage;
	int m_iDisplayImage;
	int m_iDisplayImageNext;
	int m_DisplayImageId;
	int m_hThread;
	fp32 m_Zoom;
	vec2 m_Translation;

	FSharedPtr<FRenderDriver> m_RenderDrv;

	FTimer m_Timer;

//	CTexture m_DisplayTexture;
	SImagePrecache m_Precache[MAX_PRECACHE];

	TArray<CString> m_Files;
	TArrayPOD<int32> m_Order;
};

int main(int argc, char** argv)
{
	//if (argc < 2)
	//{
	//	printf("Usage: imageview <path>\n\n");
	//	return 1;
	//}

	//AApplication App(argv[1]);
	AApplication App("e:/media/pictures/");
	//AApplication App("d:/");

	return 0;
}

