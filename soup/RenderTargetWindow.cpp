#include "RenderTargetWindow.hpp"

#if SOUP_WINDOWS
#pragma comment(lib, "msimg32.lib") // AlphaBlend

#include "ACanvas.hpp"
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

	void RenderTargetWindow::drawCanvas(int x, int y, const ACanvas& c)
	{
		BITMAPINFO bmi{};
		bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		bmi.bmiHeader.biWidth = c.width;
		bmi.bmiHeader.biHeight = -c.height; // top-down
		bmi.bmiHeader.biPlanes = 1;
		bmi.bmiHeader.biBitCount = 32;
		bmi.bmiHeader.biCompression = BI_RGB;

		// A DIB section gives us a bitmap whose memory we can write directly
		void* bits = nullptr;
		HBITMAP bitmap = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
		if (!bitmap) return;

		HDC memDC = CreateCompatibleDC(hdc);
		if (!memDC)
		{
			DeleteObject(bitmap);
			return;
		}
		HGDIOBJ oldBitmap = SelectObject(memDC, bitmap);

		// Convert to premultiplied BGRA (0xAARRGGBB as a uint32_t)
		uint32_t* dst = static_cast<uint32_t*>(bits);
		for (const auto& p : c.pixels)
		{
			const uint32_t a = p.a;
			const uint32_t r = (p.r * a + 127) / 255;
			const uint32_t g = (p.g * a + 127) / 255;
			const uint32_t b = (p.b * a + 127) / 255;
			*dst++ = (a << 24) | (r << 16) | (g << 8) | b;
		}

		BLENDFUNCTION blend{};
		blend.BlendOp = AC_SRC_OVER;
		blend.SourceConstantAlpha = 255;  // extra whole-image opacity
		blend.AlphaFormat = AC_SRC_ALPHA; // use per-pixel alpha

		AlphaBlend(hdc, x, y, c.width, c.height, memDC, 0, 0, c.width, c.height, blend);

		SelectObject(memDC, oldBitmap);
		DeleteDC(memDC);
		DeleteObject(bitmap);
	}
#endif
}
