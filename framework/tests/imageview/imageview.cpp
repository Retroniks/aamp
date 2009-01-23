#include <cstdio>
#include <glew/glew.h>
#include <framework/base/array.h>
#include <framework/base/random.h>
#include <framework/base/file.h>
#include <framework/base/filepath.h>
#include <framework/base/fileutil.h>
#include <framework/base/system.h>
#include <framework/graphics/texture.h>
#include <framework/graphics/graphicsdevice.h>

using namespace NFramework;

class CApplication : public NFileUtil::CTraverseCallback
{
public:
	CApplication(const char *pPath)
	{
		// Init
		m_Files.Reserve(50000);

		// Init display
		InitializeDisplay();

		// Collect files
		NFileUtil::Traverse(CFilePath(pPath), "*.*", true, this);

		// Slideshow
		DoSlideShow();
	}
	
	~CApplication()
	{
		FinalizeDisplay();
	}
	
	void InitializeDisplay()
	{
		NGraphics::CreateContext("ImageView", 640, 480, 32, 0, 0);
		NGraphics::QuickLoadOrthoProjection(0, 1, 0, 1);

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
	
		while (true)
		{
			if (m_Order.IsEmpty())
				GenSlideShowOrder();

			int iFile = m_Order.GetLast();
			m_Order.PopBack();

			CTexture Tex;
			CFileReader Stream(m_Files[iFile]);

			if (Tex.Create(Stream))
			{
				DrawTexture(Tex);
				Sleep(1.0f);
			}
		}
	}
	
	void GenSlideShowOrder()
	{
		int Size = m_Files.GetSize();

		m_Order.SetSize(Size);

		for (int i = 0; i < Size; i++)
		{
			m_Order[i] = Randomizer.RandomInt32(Size);
		}
	}

	void DrawTexture(const CTexture &Texture)
	{
		Texture.Bind(0);

		glBegin(GL_QUADS);
			glTexCoord2i(0, 1);
			glVertex2i(0, 0);
			glTexCoord2i(0, 0);
			glVertex2i(0, 1);
			glTexCoord2i(1, 0);
			glVertex2i(1, 1);
			glTexCoord2i(1, 1);
			glVertex2i(1, 0);
		glEnd();

		NGraphics::GetContext().SwapBuffers();
	}

private:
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

