#pragma once

#include "RenderTarget.hpp"
#if !SOUP_WASM

#include "Rgb.hpp"
#include "Vector2.hpp"

#if SOUP_WINDOWS
#include <windows.h>
#pragma comment(lib, "gdi32.lib")
#else
#include "X11Api.hpp"
#endif

NAMESPACE_SOUP
{
	struct RenderTargetWindow : public RenderTarget
	{
#if SOUP_WINDOWS
		HDC hdc;

		RenderTargetWindow(LONG width, LONG height, HDC hdc)
			: RenderTarget(width, height), hdc(hdc)
		{
		}

		void drawRect(int x, int y, unsigned int width, unsigned int height, Rgb colour) final
		{
			HBRUSH brush = CreateSolidBrush(RGB(colour.r, colour.g, colour.b));

			RECT r;
			r.left = x;
			r.top = y;
			r.right = (x + width);
			r.bottom = (y + height);
			FillRect(hdc, &r, brush);

			DeleteObject(brush);
		}

		void drawLine(Vector2 a, Vector2 b, Rgb colour) final
		{
			SelectObject(hdc, GetStockObject(DC_PEN));
			SetDCPenColor(hdc, RGB(colour.r, colour.g, colour.b));

			MoveToEx(hdc, static_cast<int>(a.x), static_cast<int>(a.y), nullptr);
			LineTo(hdc, static_cast<int>(b.x), static_cast<int>(b.y));
		}

		void drawCircle(int x, int y, float r, Rgb colour) final
		{
			return drawEllipse(x, y, r, r, colour);
		}

		void drawEllipse(int x, int y, float xr, float yr, Rgb colour) final
		{
			// Outline
			SelectObject(hdc, GetStockObject(DC_PEN));
			SetDCPenColor(hdc, RGB(colour.r, colour.g, colour.b));

			// Filling
			SelectObject(hdc, GetStockObject(DC_BRUSH));
			SetDCBrushColor(hdc, RGB(colour.r, colour.g, colour.b));

			Ellipse(hdc, static_cast<int>(x - xr), static_cast<int>(y - yr), static_cast<int>(x + xr), static_cast<int>(y + yr));
		}

		void drawCanvas(int x, int y, const Canvas& c) final;
		void drawCanvas(int x, int y, const ACanvas& c) final;

		[[nodiscard]] Rgb getPixel(int x, int y) const final
		{
			auto col = GetPixel(hdc, x, y);
			return Rgb{ GetRValue(col), GetGValue(col), GetBValue(col) };
		}
#else
		X11Api::GC gc;
		X11Api::Drawable d;

		RenderTargetWindow(unsigned int width, unsigned int height, X11Api::GC gc, X11Api::Drawable d)
			: RenderTarget(width, height), gc(gc), d(d)
		{
		}

		void drawRect(int x, int y, unsigned int width, unsigned int height, Rgb colour) final
		{
			const auto& xapi = X11Api::get();
			xapi.setForeground(xapi.display, gc, colour.toInt());
			xapi.fillRectangle(xapi.display, d, gc, x, y, width, height);
		}
#endif
	};
}

#endif
