<?php
$soup = FFI::cdef(
	str_replace("SOUP_CEXPORT ", "",
		file_get_contents(__DIR__."/soup.h")
	),
	defined("PHP_WINDOWS_VERSION_MAJOR") ? __DIR__."/soup.dll" : __DIR__."/libsoup.so"
);

echo $soup->generate_qrcode_uri("https://soup.do/#hello", 0, 4, 0xffffff, 0x000000, 4)."\n";
