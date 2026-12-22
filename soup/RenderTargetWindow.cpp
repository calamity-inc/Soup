#include "RenderTargetWindow.hpp"

#if SOUP_WINDOWS
#include "Canvas.hpp"
#endif

NAMESPACE_SOUP
{
#if SOUP_WINDOWS
	void RenderTargetWindow::drawCanvas(int x, int y, const Canvas& c)
	{
		// Convert to BGRA which GDI expects
		std::vector<uint32_t> buf;
		buf.reserve(c.pixels.size());
		for (const auto& p : c.pixels)
		{
			buf.push_back((p.r << 16) | (p.g << 8) | p.b);
		}

		BITMAPINFO bmi{};
		bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		bmi.bmiHeader.biWidth = c.width;
		bmi.bmiHeader.biHeight = -c.height; // top-down
		bmi.bmiHeader.biPlanes = 1;
		bmi.bmiHeader.biBitCount = 32;
		bmi.bmiHeader.biCompression = BI_RGB;
		SetDIBitsToDevice(hdc, x, y, c.width, c.height, 0, 0, 0, c.height, buf.data(), &bmi, DIB_RGB_COLORS);
	}
#endif
}
