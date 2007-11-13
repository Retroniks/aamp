#include <cstdio>
#include <framework/base/log.h>
#include <framework/base/file.h>
#include <framework/graphics/image.h>
#include <framework/graphics/graphics.h>

using namespace NFramework;

class CStdOutLogger : public CLog::CLogger
{
	void Write(const char *pStr)
	{
		printf(pStr);
	}
};

int main()
{
	CLog::Attach(new CStdOutLogger);

	CFileReader File("d:/foo.png");

//	NGraphics::CreateContext(800, 600, 32, 24, 8);

	if (File.IsReady())
	{
		CImage Image;

		if (Image.Load(File))
			CLog::Write("Image loaded OK!\n");
		else
			CLog::Write("Image failed to load!\n");

		if (Image.IsValid())
		{
			CLog::Write("Image size: %ix%i\n", Image.GetWidth(), Image.GetHeight());
		}
	}

//	NGraphics::GetContext()->Destroy();
}
