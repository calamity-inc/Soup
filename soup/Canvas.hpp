#pragma once

#include <string>
#include <vector>

#include "base.hpp"
#include "fwd.hpp"

#include "Rgb.hpp"

NAMESPACE_SOUP
{
	class Canvas
	{
	public:
		unsigned int width = 0;
		unsigned int height = 0;
		std::vector<Rgb> pixels{};

		Canvas() noexcept = default;

		Canvas(unsigned int size) SOUP_EXCAL
			: Canvas(size, size)
		{
		}

		Canvas(unsigned int width, unsigned int height) SOUP_EXCAL
			: width(width), height(height)
		{
			pixels.resize(width * height);
		}

		Canvas(unsigned int width, unsigned int height, const std::vector<bool>& black_white_data)
			: Canvas(width, height)
		{
			loadBlackWhiteData(black_white_data);
		}

		void fill(const Rgb colour) noexcept;
		void set(unsigned int x, unsigned int y, Rgb colour) noexcept;
		[[nodiscard]] Rgb get(unsigned int x, unsigned int y) const; // throws if out-of-range
		[[nodiscard]] Rgb& ref(unsigned int x, unsigned int y); // throws if out-of-range
		[[nodiscard]] const Rgb& ref(unsigned int x, unsigned int y) const; // throws if out-of-range

		void loadBlackWhiteData(const std::vector<bool>& black_white_data); // throws if black_white_data is greater than this->width * this->height

		void addText(unsigned int x, unsigned int y, const std::string& text, const RasterFont& font) noexcept;
		void addText(unsigned int x, unsigned int y, const std::u32string& text, const RasterFont& font) noexcept;
		void addCanvas(unsigned int x_offset, unsigned int y_offset, const Canvas& b) noexcept;
		void addRect(unsigned int x_offset, unsigned int y_offset, unsigned int width, unsigned int height, Rgb colour) noexcept;

		void resize(unsigned int width, unsigned int height) SOUP_EXCAL; // Fine for change in height; either trims excess or inserts black pixels below.
		void resizeWidth(unsigned int new_width) SOUP_EXCAL; // Resize algorithm for width; either trims excess or inserts black pixels to the right.
		void ensureWidthAndHeightAreEven() SOUP_EXCAL;
		void ensureHeightIsEven() SOUP_EXCAL;

		void resizeNearestNeighbour(unsigned int desired_width, unsigned int desired_height) SOUP_EXCAL; // Resizes the canvas and its contents, works for all changes.
		void resizeAveraged(unsigned int desired_width, unsigned int desired_height) SOUP_EXCAL; // Resizes the canvas and its contents, works for all changes.

		[[nodiscard]] Rgb getAverageOfArea(unsigned int x, unsigned int y, unsigned int width, unsigned int height) const; // throws if out-of-range

		[[nodiscard]] std::string toString(bool explicit_nl) const SOUP_EXCAL;
		[[nodiscard]] std::string toStringDoublewidth(bool explicit_nl) const SOUP_EXCAL;
		[[nodiscard]] std::u16string toStringDownsampled(bool explicit_nl, bool reset_on_nl) SOUP_EXCAL;
		[[nodiscard]] std::string toStringDownsampledUtf8(bool explicit_nl, bool reset_on_nl) SOUP_EXCAL;
		[[nodiscard]] std::u16string toStringDownsampledDoublewidth(bool explicit_nl, bool reset_on_nl, std::optional<Rgb> filter = std::nullopt) SOUP_EXCAL;
		[[nodiscard]] std::string toStringDownsampledDoublewidthUtf8(bool explicit_nl, bool reset_on_nl, std::optional<Rgb> filter = std::nullopt) SOUP_EXCAL;
	private:
		[[nodiscard]] static char16_t downsampleChunkToChar(uint8_t chunkset) noexcept;

	public:
		[[nodiscard]] static Canvas fromBmp(Reader& r) SOUP_EXCAL;
		[[nodiscard]] static Canvas fromPng(Reader& r) SOUP_EXCAL;

		[[nodiscard]] std::string toPng(uint_fast8_t compression_level/*0..9*/ = 6) const;
		void toPng(Writer& w, uint_fast8_t compression_level/*0..9*/ = 6) const;
		[[nodiscard]] std::string toSvg(unsigned int scale = 1) const SOUP_EXCAL;
		[[nodiscard]] std::string toPpm() const SOUP_EXCAL; // Bit of a niche format, but dead simple to write. You can load images of this type with GIMP.
		[[nodiscard]] std::string toBmp() const SOUP_EXCAL;
		bool toBmp(Writer& w) const SOUP_EXCAL;
	};
}
