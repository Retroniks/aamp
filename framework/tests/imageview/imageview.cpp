#include <cstdio>
#include <sdk/glew/glew.h>
#include <framework/base/array.h>
#include <framework/base/random.h>
#include <framework/base/file.h>
#include <framework/base/filepath.h>
#include <framework/base/fileutil.h>
#include <framework/base/system.h>
#include <framework/base/stepinfo.h>
#include <framework/input/inputkit.h>
#include <framework/graphics/image.h>
#include <framework/graphics/texture.h>
#include <framework/graphics/graphicsdevice.h>

using namespace NFramework;

const int MAX_PRECACHE = 8;

struct SImagePrecache
{
	SImagePrecache() : m_pFilename(0x0) { }

	CImage m_Image;
	CMutex m_Mutex;
	const char* m_pFilename;
	int* m_pThreadHandle;
};

static void LoadImageAsync(void *pData)
{
	SImagePrecache *pPrecache = (SImagePrecache*)pData;
	CFileReader Stream(pPrecache->m_pFilename);

	pPrecache->m_Mutex.Lock();
	pPrecache->m_Image.Destroy();
	pPrecache->m_Image.Load(Stream);
	pPrecache->m_Mutex.Unlock();
	*pPrecache->m_pThreadHandle = SYS_THREAD_INVALID;
}

class CApplication : public NFileUtil::CTraverseCallback
{
public:
	CApplication(const char *pPath)
	{
		// Init
		InitializeDisplay();

		NInputKit::Initialize();
		if (NGraphicsKit::GetDisplayContext().IsFullscreen() == false)
			NInputKit::ShowSystemCursor();

		m_hThread = SYS_THREAD_INVALID;
		m_iLoadImage = 0;
		m_iDisplayImage = 0;
		m_iDisplayImageNext = 0;
		m_DisplayImageId = 0;
		m_Files.Reserve(100000);

		// Collect files
		NFileUtil::Traverse(CFilePath(pPath, true), true, this);

		// Slideshow
		DoSlideShow();
	}

	~CApplication()
	{
		Thread_Wait(m_hThread);

		m_DisplayTexture.Destroy();

		NInputKit::Finalize();

		FinalizeDisplay();
	}

	void InitializeDisplay()
	{
		const int Width = 640;//1280;
		const int Height = 480;//1024;

		NGraphicsKit::CreateContext("ImageView", Width, Height, 32, 0, 0, 0);
		NGraphicsKit::LoadOrthoProjection(-Width/2, Width/2, Height/2, -Height/2);

		glColor3f(1.0f, 1.0f, 1.0f);
		glEnable(GL_TEXTURE_2D);
		glDisable(GL_CULL_FACE);
		glDisable(GL_DEPTH_TEST);
	}

	void FinalizeDisplay()
	{
		NGraphicsKit::GetDisplayContext().Destroy();
	}

	void OnFile(const CFilePath &ParentDirectory, const char *pName)
	{
		CString CompletePath = ParentDirectory;
		CompletePath += pName;

		if (CompletePath.Find("pictures/P") != -1)
			m_Files.PushBack(CompletePath);
	}

	void DoSlideShow()
	{
		if (m_Files.IsEmpty())
			return;

		NInputKit::CKeyboardController Keyboard;
		NInputKit::AddController(&Keyboard);

		CStepInfo StepInfo;
		CString DisplayFilename;

		while (!Keyboard.IsKeyPressed(NInputKit::KEY_ESC))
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
				bool bIsThreadIdle = !Thread_IsActive(m_hThread);

				if (bIsThreadIdle)
				{
					if (m_Order.IsEmpty())
						GenSlideShowOrder();

					bool bLoadImageInvalid = !m_Precache[m_iLoadImage].m_Image.IsOk();

					if (bLoadImageInvalid)
					{
						int iRand = CRandom::ms_Global.RandomInt32(m_Order.GetSize() - 1);
						int iFile = m_Order[iRand];

						m_hThread = SYS_THREAD_INVALID;

						m_Order.RemoveAt(iRand);
						m_Precache[m_iLoadImage].m_pThreadHandle = &m_hThread;
						m_Precache[m_iLoadImage].m_pFilename = m_Files[iFile].GetPtr();
						m_hThread = Thread_Create(LoadImageAsync, &m_Precache[m_iLoadImage]);

						Thread_Wait(m_hThread);

						F_TRACE("Loading '%s'...", m_Precache[m_iLoadImage].m_pFilename);
					}

					m_iLoadImage = (m_iLoadImage+1) % MAX_PRECACHE;
				}
			}

			// Update display image
			{
				//m_Precache[m_iDisplayImage].m_Mutex.Lock();

				bool bTimeIsUp = true;//m_Timer.GetElapsedTime() > 1.3f;
				bool bSpacePressed = Keyboard.IsKeyPressed(NInputKit::KEY_SPACE);
				bool bDisplayImageValid = m_Precache[m_iDisplayImage].m_Image.IsOk();
				bool bDisplayTextureInvalid = !m_DisplayTexture.IsOk();

				if (DisplayFilename.Find("55d9d47c-62b5-41d8-b8d6-f4254ebdb19d") != -1)
					bTimeIsUp = false;

				if (bDisplayImageValid && bDisplayTextureInvalid || bTimeIsUp || bSpacePressed)
				{
					m_iDisplayImage = m_iDisplayImageNext;
					DisplayFilename = m_Precache[m_iDisplayImage].m_pFilename;

					m_DisplayTexture.Create(m_Precache[m_iDisplayImage].m_Image, false);
					m_Precache[m_iDisplayImage].m_Image.Destroy();
					//m_Precache[m_iDisplayImage].m_Mutex.Unlock();
					m_iDisplayImageNext = (m_iDisplayImage+1) % MAX_PRECACHE;
					m_DisplayImageId++;

					m_Timer.Reset();
					m_Zoom = 1.0f;
					m_Translation = vec2(0, 0);
				}
//				else
//					m_Precache[m_iDisplayImage].m_Mutex.Unlock();
			}

			// Draw
			if (m_DisplayTexture.IsOk())
				DrawTexture(m_DisplayTexture);

//			NFramework::OS_Sleep(0.01f);
			NInputKit::Update(StepInfo);

			StepInfo.Step();

			//for (int i = 0; i < MAX_PRECACHE; i++)
			//{
			//	int bOk = m_Precache[i].m_Image.IsOk();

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

	void DrawTexture(const CTexture &Texture)
	{
		Texture.Bind(0);

		int w = Texture.GetWidth();
		int h = Texture.GetHeight();
		int sw = NGraphicsKit::GetDisplayContext().GetWidth();
		int sh = NGraphicsKit::GetDisplayContext().GetHeight();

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
		NGraphicsKit::Clear(NGraphicsKit::CLEAR_COLOR);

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

		NGraphicsKit::GetDisplayContext().SwapBuffers();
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

	CTimer m_Timer;

	CTexture m_DisplayTexture;
	SImagePrecache m_Precache[MAX_PRECACHE];

	TArray<CString> m_Files;
	TPodArray<int32> m_Order;
};

int main(int argc, char **argv)
{
	//if (argc < 2)
	//{
	//	printf("Usage: imageview <path>\n\n");
	//	return 1;
	//}

	//CApplication App(argv[1]);
	CApplication App("e:/media/pictures/");
	//CApplication App("d:/");

	return 0;
}

