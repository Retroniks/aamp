#include <cstdio>
#include <glew/glew.h>
#include <framework/base/log.h>
#include <framework/base/array.h>
#include <framework/base/random.h>
#include <framework/base/timer.h>
#include <framework/base/file.h>
#include <framework/base/filepath.h>
#include <framework/base/fileutil.h>
#include <framework/base/system.h>
#include <framework/input/inputkit.h>
#include <framework/graphics/image.h>
#include <framework/graphics/texture.h>
#include <framework/graphics/graphicsdevice.h>

using namespace NFramework;

const int MAX_PRECACHE = 4;

struct SImagePrecache
{
	CImage m_Image;
	CMutex m_Mutex;
	const char* m_pFilename;
};

static void LoadImageAsync(void *pData)
{
	SImagePrecache *pImage = (SImagePrecache*)pData;

	pImage->m_Mutex.Lock();

	CFileReader Stream(pImage->m_pFilename);

	pImage->m_Image.Destroy();
	pImage->m_Image.Load(Stream);
	pImage->m_Mutex.Unlock();
}

class CApplication : public NFileUtil::CTraverseCallback
{
public:
	CApplication(const char *pPath)
	{
		// Init
		InitializeDisplay();
		NInputKit::Initialize();
		NInputKit::ShowSystemCursor();

		m_iLoadImage = 0;
		m_iDisplayImage = 0;
		m_Files.Reserve(50000);

		// Collect files
		NFileUtil::Traverse(CFilePath(pPath, true), "*.*", true, this);

		// Slideshow
		DoSlideShow();
	}
	
	~CApplication()
	{
		NInputKit::Finalize();

		FinalizeDisplay();
	}
	
	void InitializeDisplay()
	{
		NGraphics::CreateContext("ImageView", 1280/2, 1024/2, 32, 0, 0/*, NGraphics::FLAG_FULLSCREEN*/);
		NGraphics::QuickLoadOrthoProjection();

		glColor3f(1.0f, 1.0f, 1.0f);
		glEnable(GL_TEXTURE_2D);
		glDisable(GL_CULL_FACE);
		glDisable(GL_DEPTH_TEST);
	}
	
	void FinalizeDisplay()
	{
		NGraphics::GetContext().Destroy();
	}

	void OnFile(const CFilePath &ParentDirectory, const char *pName)
	{
		CString CompletePath = ParentDirectory;
		CompletePath += pName;

		m_Files.PushBack(CompletePath);
	}
	
	void DoSlideShow()
	{
		if (m_Files.IsEmpty())
			return;

		CTimer Timer;

		NInputKit::CKeyboardController Keyboard;
		NInputKit::AddController(&Keyboard);
	
		while (!Keyboard.IsKeyPressed(NInputKit::KEY_ESC))
		{
			// Precache images
			{
				bool bLoadImageInvalid = !m_Precache[m_iLoadImage].m_Image.IsOk();

				if (bLoadImageInvalid)
				{
					if (m_Order.IsEmpty())
						GenSlideShowOrder();

					int iFile = m_Order.GetLast();

					m_Order.PopBack();
					m_Precache[m_iLoadImage].m_pFilename = m_Files[iFile].GetPointer();

					CreateThread(LoadImageAsync, &m_Precache[m_iLoadImage]);

					m_iLoadImage = (m_iLoadImage+1) % MAX_PRECACHE;
				}
			}

			// Update display image
			{
				m_Precache[m_iDisplayImage].m_Mutex.Lock();

				bool bTimeIsUp = Timer.GetElapsedTime() > 2.0f;
				bool bSpacePressed = Keyboard.IsKeyPressed(NInputKit::KEY_SPACE);
				bool bDisplayImageInvalid = !m_Precache[m_iDisplayImage].m_Image.IsOk();

				if (bSpacePressed || bDisplayImageInvalid || bTimeIsUp)
				{
					m_Precache[m_iDisplayImage].m_Image.Destroy();
					m_Precache[m_iDisplayImage].m_Mutex.Unlock();

					m_iDisplayImage = (m_iDisplayImage+1) % MAX_PRECACHE;

					m_Precache[m_iDisplayImage].m_Mutex.Lock();
					m_DisplayTexture.Create(m_Precache[m_iDisplayImage].m_Image, false);
					m_Precache[m_iDisplayImage].m_Mutex.Unlock();

					Timer.Reset();
				}
				else
					m_Precache[m_iDisplayImage].m_Mutex.Unlock();
			}

			if (m_DisplayTexture.IsOk())
				DrawTexture(m_DisplayTexture);

			NFramework::Sleep(0.05f);
			NInputKit::Update(0.0f);

			for (int i = 0; i < MAX_PRECACHE; i++)
			{
				int bOk = m_Precache[i].m_Image.IsOk();

				if (m_iDisplayImage == i)
					CLog::Write("%id ", bOk);
				else if (m_iLoadImage == i)
					CLog::Write("%il ", bOk);
				else
					CLog::Write("%i ", bOk);
			}
			CLog::Write("\n");
		}

		NInputKit::RemoveController(&Keyboard);
	}

	void GenSlideShowOrder()
	{
		int Size = m_Files.GetSize();

		m_Order.SetSize(Size);

		for (int i = 0; i < Size; i++)
		{
			m_Order[i] = Randomizer.RandomInt32(Size-1);
		}
	}

	void DrawTexture(const CTexture &Texture)
	{
		Texture.Bind(0);

		int w = Texture.GetWidth();
		int h = Texture.GetHeight();
		int sw = NGraphics::GetContext().GetWidth();
		int sh = NGraphics::GetContext().GetHeight();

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
		NGraphics::Clear(NGraphics::CLEAR_COLOR);

		glLoadIdentity();
		glTranslatef(fp32((sw - w) / 2), fp32((sh - h) / 2), 0);

		glBegin(GL_QUADS);
			glTexCoord2i(0, 0);
			glVertex2i(0, 0);
			glTexCoord2i(0, 1);
			glVertex2i(0, h);
			glTexCoord2i(1, 1);
			glVertex2i(w, h);
			glTexCoord2i(1, 0);
			glVertex2i(w, 0);
		glEnd();

		NGraphics::GetContext().SwapBuffers();
		NMemoryManager::ValidateMemory();
	}

private:
	int m_iLoadImage;
	int m_iDisplayImage;

	CTexture m_DisplayTexture;
	SImagePrecache m_Precache[MAX_PRECACHE];

	TArray<CString> m_Files;
	TPodArray<int32> m_Order;
};

int main(int argc, char **argv)
{
	if (argc < 2)
	{
		printf("Usage: imageview <path>\n\n");
		return 1;
	}

	CApplication App(argv[1]);

	return 0;
}

