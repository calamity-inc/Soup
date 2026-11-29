#ifndef _SOUP_H
#define _SOUP_H
	#if !defined(SOUP_CEXPORT) || SOUP_CODE_INSPECTOR
		#ifdef _WIN32
			#define SOUP_EXPORT __declspec(dllexport)
		#else
			#define SOUP_EXPORT
		#endif
		#define SOUP_CEXPORT extern "C" SOUP_EXPORT
	#endif

	SOUP_CEXPORT const char* generate_qrcode_uri(const char* text, int ecc, int border, int fg, int bg, int scale);
#endif // #ifndef _SOUP_H
