Note that Soup is primarily a C++ library. The C ABI exports in [soup.h](soup.h) are not representative of Soup as a whole at all. This exists mainly as a way to test that Soup compiles successfully (esp. with Emscripten) and the resulting library works as expected.

## Building

To build Soup as a DLL/SO with C ABI exports, run `php build_lib.php` (in the root folder) or `sun` (in this folder).

For WASM, it can be done via `php wasm.php` (in the root folder) or `sun wasm` (in the "soup" folder).
