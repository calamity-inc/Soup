#include "../bindings/soup.h"

#include "base.hpp"

// Don't want to produce bindings when building Soup as a static lib.
#if defined(SOUP_STANDALONE) || defined(_WINDLL) || SOUP_EMSCRIPTEN || SOUP_CODE_INSPECTOR

#include <string>

#include "base64.hpp"
#include "Canvas.hpp"
#include "QrCode.hpp"

using namespace soup;

static std::string ret_str_buf{};

[[nodiscard]] static const char* ret_str(std::string&& str)
{
	ret_str_buf = std::move(str);
	return ret_str_buf.c_str();
}

#define returnString(x) return ret_str(x);

SOUP_CEXPORT const char* generate_qrcode_uri(const char* text, int ecc, int border, int fg, int bg, int scale)
{
	if (ecc > static_cast<int>(QrCode::ecc::HIGH))
	{
		ecc = static_cast<int>(QrCode::ecc::HIGH);
	}
	auto c = QrCode::encodeText(text, static_cast<QrCode::ecc>(ecc)).toCanvas(border, Rgb(fg), Rgb(bg));
	c.resizeNearestNeighbour(c.width * scale, c.height * scale);
	returnString("data:image/png;base64," + base64::encode(c.toPng()));
}

#endif
