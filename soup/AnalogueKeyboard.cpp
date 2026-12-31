#include "AnalogueKeyboard.hpp"

#include <cstring> // memset

#include "DigitalKeyboard.hpp"
#include "HidScancode.hpp"
#include "macros.hpp" // COUNT
#include "MemoryRefReader.hpp"
#include "NamedMutex.hpp"
#include "time.hpp"
#if SOUP_WINDOWS
#include "Process.hpp"
#endif

//#include <iostream>
//#include "string.hpp"

#undef min

NAMESPACE_SOUP
{
	[[nodiscard]] static bool areRazerAnalogueReportsEnabled()
	{
#if SOUP_WINDOWS
		return Process::get("RazerAppEngine.exe")
			|| Process::get("Razer Synapse 3.exe")
			;
#else
		return true;
#endif
	}

	[[nodiscard]] static std::string checkDeviceName(const hwHid& hid)
	{
		// Wooting, https://github.com/WootingKb/wooting-analog-sdk/blob/develop/wooting-analog-plugin/src/lib.rs
		if (hid.vendor_id == 0x31E3)
		{
			if (hid.usage_page == 0xFF54 || hid.usage_page == 0xFF53)
			{
				return hid.getProductName();
			}
		}
		else if (hid.vendor_id == 0x03EB)
		{
			if (hid.usage_page == 0xFF54) // Old Firmware only supports v1 interface
			{
				if (hid.product_id == 0xFF01)
				{
					return "Wooting One (Old Firmware)";
				}
				else if (hid.product_id == 0xFF02)
				{
					return "Wooting Two (Old Firmware)";
				}
			}
		}
		// Razer
		else if (hid.vendor_id == 0x1532)
		{
			if (hid.product_id == 0x0266)
			{
				if (hid.hasReportId(7) && areRazerAnalogueReportsEnabled())
				{
					return "Razer Huntsman V2 Analog";
				}
			}
			else if (hid.product_id == 0x0282)
			{
				if (hid.hasReportId(7) && areRazerAnalogueReportsEnabled())
				{
					return "Razer Huntsman Mini Analog";
				}
			}
			else if (hid.product_id == 0x02a6)
			{
				if (hid.hasReportId(11) && areRazerAnalogueReportsEnabled())
				{
					return "Razer Huntsman V3 Pro";
				}
			}
			else if (hid.product_id == 0x02a7)
			{
				if (hid.hasReportId(11) && areRazerAnalogueReportsEnabled())
				{
					return "Razer Huntsman V3 Pro Tenkeyless";
				}
			}
			else if (hid.product_id == 0x02b0)
			{
				if (hid.hasReportId(11) && areRazerAnalogueReportsEnabled())
				{
					return "Razer Huntsman V3 Pro Mini";
				}
			}
		}
		// DrunkDeer
		else if (hid.vendor_id == 0x352d)
		{
			if (hid.hasReportId(4))
			{
				if (hid.product_id == 0x2382)
				{
					return "DrunkDeer G65"; // untested
				}
				else if (hid.product_id == 0x2383) // 0x05ac:0x024f for Mac?
				{
					// Calls itself "Drunkdeer A75 US" for ANSI. Unsurprisingly, the same VID:PID also used for A75 ISO.
					// However, this VID:PID is supposedly also used for the A75 Pro, which is somewhat surprising.
					return "DrunkDeer A75";
				}
				else if (hid.product_id == 0x2384)
				{
					return "DrunkDeer G60"; // untested
				}
				else if (hid.product_id == 0x2386) // DrunkDeer G75 ANSI
				{
					return "DrunkDeer G75"; // untested
				}
				else if (hid.product_id == 0x2391) // DrunkDeer G75 JP
				{
					return "DrunkDeer G75"; // untested
				}
				else
				{
					return hid.getProductName();
				}
			}
		}
		// Keychron
		else if (hid.vendor_id == 0x3434)
		{
			if (hid.usage_page == 0xFF60 && hid.usage == 0x61)
			{
				if (hid.product_id == 0x0B10 // ANSI
					|| hid.product_id == 0x0B11 // ISO
					|| hid.product_id == 0x0B12 // JIS
					)
				{
					return "Keychron Q1 HE";
				}
				if (hid.product_id == 0x0B30) // ANSI
				{
					return "Keychron Q3 HE";
				}
				if (hid.product_id == 0x0B50) // ANSI
				{
					return "Keychron Q5 HE";
				}
				if (hid.product_id == 0x0E20 // ANSI
					|| hid.product_id == 0x0E21 // ISO
					|| hid.product_id == 0x0E22 // JIS
					)
				{
					return "Keychron K2 HE";
				}
			}
		}
		else if (hid.vendor_id == 0x362D) // Lemokey
		{
			if (hid.usage_page == 0xFF60 && hid.usage == 0x61)
			{
				if (hid.product_id == 0x0610) // ANSI
				{
					return "Lemokey P1 HE ANSI"; // Thanks to Azarattum for providing the layout
				}
				if (hid.product_id == 0x0611) // ISO
				{
					return "Lemokey P1 HE ISO";
				}
			}
		}
		// NuPhy
		else if (hid.vendor_id == 0x19f5)
		{
			if (hid.usage_page == 1 && hid.usage == 0)
			{
				return hid.getProductName();
			}
		}
		// Madlions
		else if (hid.vendor_id == 0x373b)
		{
			if (hid.usage_page == 0xff60 && hid.usage == 0x61)
			{
				if (
					hid.product_id == 0x1055 || hid.product_id == 0x1056 || hid.product_id == 0x105D // Mine says 0x105d but their web driver includes these 3
					|| hid.product_id == 0x1053 // https://github.com/AnalogSense/universal-analog-plugin/issues/32
					|| hid.product_id == 0x1054 // https://github.com/AnalogSense/universal-analog-plugin/issues/37
					)
				{
					return "Madlions MAD60HE";
				}
				else if (
					hid.product_id == 0x1058 || hid.product_id == 0x1059 || hid.product_id == 0x105A || hid.product_id == 0x105C
					|| hid.product_id == 0x1125 // MAD68HE V2
					)
				{
					return "Madlions MAD68HE"; // Thanks to CaelTheColher for providing the layout
				}
				else if (hid.product_id == 0x10A7)
				{
					return "Madlions MAD68R"; // Sorta the same as MAD68HE
				}
				// If I wanted to be stupid, I could buy their FIRE68 Ultra & NANO68 Pro just to map in the layouts for the shitty polling interface.
			}
		}
		// AULA
		else if (hid.vendor_id == 0x372e)
		{
			if (hid.usage_page == 0xff60 && hid.usage == 0x61 && hid.product_id == 0x103e)
			{
				return "AULA Hero 68 HE";
			}
		}

		return {};
	}

	[[nodiscard]] static Buffer<> safeReceiveReport(hwHid& hid, uint8_t command_id, uint8_t value_id)
	{
		Buffer<> report = hid.receiveReport();
		while (report.size() < 2 || report[0] != command_id || report[1] != value_id)
		{
			SOUP_IF_UNLIKELY (report.empty())
			{
				return report;
			}
			report = hid.receiveReport();
		}
		return report;
	}

	static const uint8_t layout_keychron_q1_he[] = { 6, 15,
		KEY_ESCAPE,    KEY_F1,    KEY_F2,   KEY_F3,   KEY_F4,   KEY_F5,   KEY_F6,    KEY_F7,   KEY_F8,   KEY_F9,    KEY_F10,       KEY_F11,          KEY_F12,           KEY_DEL,        KEY_NONE /* mute */,
		KEY_BACKQUOTE, KEY_1,     KEY_2,    KEY_3,    KEY_4,    KEY_5,    KEY_6,     KEY_7,    KEY_8,    KEY_9,     KEY_0,         KEY_MINUS,        KEY_EQUALS,        KEY_BACKSPACE,  KEY_PAGE_UP,
		KEY_TAB,       KEY_Q,     KEY_W,    KEY_E,    KEY_R,    KEY_T,    KEY_Y,     KEY_U,    KEY_I,    KEY_O,     KEY_P,         KEY_BRACKET_LEFT, KEY_BRACKET_RIGHT, KEY_BACKSLASH,  KEY_PAGE_DOWN,
		KEY_CAPS_LOCK, KEY_A,     KEY_S,    KEY_D,    KEY_F,    KEY_G,    KEY_H,     KEY_J,    KEY_K,    KEY_L,     KEY_SEMICOLON, KEY_QUOTE,        KEY_ENTER,         KEY_HOME,       KEY_NONE,
		KEY_LSHIFT,    KEY_NONE,  KEY_Z,    KEY_X,    KEY_C,    KEY_V,    KEY_B,     KEY_N,    KEY_M,    KEY_COMMA, KEY_PERIOD,    KEY_NONE,         KEY_SLASH,         KEY_RSHIFT,     KEY_ARROW_UP,
		KEY_LCTRL,     KEY_LMETA, KEY_LALT, KEY_NONE, KEY_NONE, KEY_NONE, KEY_SPACE, KEY_NONE, KEY_NONE, KEY_RMETA, KEY_FN,        KEY_RCTRL,        KEY_ARROW_LEFT,    KEY_ARROW_DOWN, KEY_ARROW_RIGHT,
	};
	static_assert(sizeof(layout_keychron_q1_he) == 2 + 6 * 15);

	static const uint8_t layout_keychron_q3_he[] = { 6, 16,
		KEY_ESCAPE,    KEY_F1,    KEY_F2,   KEY_F3,   KEY_F4,   KEY_F5,   KEY_F6,    KEY_F7,   KEY_F8,   KEY_F9,    KEY_F10,       KEY_F11,          KEY_F12,           KEY_PRINT_SCREEN, KEY_OEM_1,      KEY_OEM_2 /* cycle rgb effect */,
		KEY_BACKQUOTE, KEY_1,     KEY_2,    KEY_3,    KEY_4,    KEY_5,    KEY_6,     KEY_7,    KEY_8,    KEY_9,     KEY_0,         KEY_MINUS,        KEY_EQUALS,        KEY_BACKSPACE,    KEY_INSERT,     KEY_HOME,
		KEY_TAB,       KEY_Q,     KEY_W,    KEY_E,    KEY_R,    KEY_T,    KEY_Y,     KEY_U,    KEY_I,    KEY_O,     KEY_P,         KEY_BRACKET_LEFT, KEY_BRACKET_RIGHT, KEY_BACKSLASH,    KEY_DEL,        KEY_END,
		KEY_CAPS_LOCK, KEY_A,     KEY_S,    KEY_D,    KEY_F,    KEY_G,    KEY_H,     KEY_J,    KEY_K,    KEY_L,     KEY_SEMICOLON, KEY_QUOTE,        KEY_NONE,          KEY_ENTER,        KEY_PAGE_UP,    KEY_PAGE_DOWN,
		KEY_LSHIFT,    KEY_NONE,  KEY_Z,    KEY_X,    KEY_C,    KEY_V,    KEY_B,     KEY_N,    KEY_M,    KEY_COMMA, KEY_PERIOD,    KEY_NONE,         KEY_SLASH,         KEY_RSHIFT,       KEY_NONE,       KEY_ARROW_UP,
		KEY_LCTRL,     KEY_LMETA, KEY_LALT, KEY_NONE, KEY_NONE, KEY_NONE, KEY_SPACE, KEY_NONE, KEY_NONE, KEY_RALT,  KEY_RMETA,     KEY_FN,           KEY_RCTRL,         KEY_ARROW_LEFT,   KEY_ARROW_DOWN, KEY_ARROW_RIGHT,
	};
	static_assert(sizeof(layout_keychron_q3_he) == 2 + 6 * 16);

	static const uint8_t layout_keychron_q5_he[] = { 6, 19,
		KEY_ESCAPE,    KEY_NONE,  KEY_F1,   KEY_F2,   KEY_F3,   KEY_F4,   KEY_F5,    KEY_F6,   KEY_F7,   KEY_F8,    KEY_F9,        KEY_F10,          KEY_F11,           KEY_F12,        KEY_DEL,         KEY_OEM_1,     KEY_OEM_2,         KEY_OEM_3,           KEY_NONE /* mute */,
		KEY_BACKQUOTE, KEY_1,     KEY_2,    KEY_3,    KEY_4,    KEY_5,    KEY_6,     KEY_7,    KEY_8,    KEY_9,     KEY_0,         KEY_MINUS,        KEY_EQUALS,        KEY_BACKSPACE,  KEY_PAGE_UP,     KEY_NUM_LOCK,  KEY_NUMPAD_DIVIDE, KEY_NUMPAD_MULTIPLY, KEY_NUMPAD_SUBTRACT,
		KEY_TAB,       KEY_Q,     KEY_W,    KEY_E,    KEY_R,    KEY_T,    KEY_Y,     KEY_U,    KEY_I,    KEY_O,     KEY_P,         KEY_BRACKET_LEFT, KEY_BRACKET_RIGHT, KEY_BACKSLASH,  KEY_PAGE_DOWN,   KEY_NUMPAD7,   KEY_NUMPAD8,       KEY_NUMPAD9,         KEY_NUMPAD_ADD,
		KEY_CAPS_LOCK, KEY_A,     KEY_S,    KEY_D,    KEY_F,    KEY_G,    KEY_H,     KEY_J,    KEY_K,    KEY_L,     KEY_SEMICOLON, KEY_QUOTE,        KEY_ENTER,         KEY_HOME,       KEY_NONE,        KEY_NUMPAD4,   KEY_NUMPAD5,       KEY_NUMPAD6,         KEY_NONE,
		KEY_LSHIFT,    KEY_NONE,  KEY_Z,    KEY_X,    KEY_C,    KEY_V,    KEY_B,     KEY_N,    KEY_M,    KEY_COMMA, KEY_PERIOD,    KEY_NONE,         KEY_SLASH,         KEY_RSHIFT,     KEY_ARROW_UP,    KEY_NUMPAD1,   KEY_NUMPAD2,       KEY_NUMPAD3,         KEY_NUMPAD_ENTER,
		KEY_LCTRL,     KEY_LMETA, KEY_LALT, KEY_NONE, KEY_NONE, KEY_NONE, KEY_SPACE, KEY_NONE, KEY_NONE, KEY_RMETA, KEY_FN,        KEY_RCTRL,        KEY_ARROW_LEFT,    KEY_ARROW_DOWN, KEY_ARROW_RIGHT, KEY_NONE,      KEY_NUMPAD0,       KEY_NUMPAD_DECIMAL,  KEY_NONE,
	};
	static_assert(sizeof(layout_keychron_q5_he) == 2 + 6 * 19);

	static const uint8_t layout_keychron_k2_he[] = { 6, 16,
		KEY_ESCAPE,    KEY_F1,    KEY_F2,   KEY_F3,   KEY_F4,   KEY_F5,   KEY_F6,    KEY_F7,   KEY_F8,   KEY_F9,    KEY_F10,       KEY_F11,          KEY_F12,           KEY_PRINT_SCREEN, KEY_DEL,         KEY_OEM_2 /* cycle rgb effect */,
		KEY_BACKQUOTE, KEY_1,     KEY_2,    KEY_3,    KEY_4,    KEY_5,    KEY_6,     KEY_7,    KEY_8,    KEY_9,     KEY_0,         KEY_MINUS,        KEY_EQUALS,        KEY_BACKSPACE,    KEY_PAGE_UP,     KEY_NONE,
		KEY_TAB,       KEY_Q,     KEY_W,    KEY_E,    KEY_R,    KEY_T,    KEY_Y,     KEY_U,    KEY_I,    KEY_O,     KEY_P,         KEY_BRACKET_LEFT, KEY_BRACKET_RIGHT, KEY_BACKSLASH,    KEY_PAGE_DOWN,   KEY_NONE,
		KEY_CAPS_LOCK, KEY_A,     KEY_S,    KEY_D,    KEY_F,    KEY_G,    KEY_H,     KEY_J,    KEY_K,    KEY_L,     KEY_SEMICOLON, KEY_QUOTE,        KEY_ENTER,         KEY_HOME,         KEY_NONE,        KEY_NONE,
		KEY_LSHIFT,    KEY_NONE,  KEY_Z,    KEY_X,    KEY_C,    KEY_V,    KEY_B,     KEY_N,    KEY_M,    KEY_COMMA, KEY_PERIOD,    KEY_SLASH,        KEY_RSHIFT,        KEY_ARROW_UP,     KEY_END,         KEY_NONE,
		KEY_LCTRL,     KEY_LMETA, KEY_LALT, KEY_NONE, KEY_NONE, KEY_NONE, KEY_SPACE, KEY_NONE, KEY_NONE, KEY_RALT,  KEY_FN,        KEY_RCTRL,        KEY_ARROW_LEFT,    KEY_ARROW_DOWN,   KEY_ARROW_RIGHT, KEY_NONE,
	};
	static_assert(sizeof(layout_keychron_k2_he) == 2 + 6 * 16);

	static const uint8_t layout_lemokey_p1_he_ansi[] = { 6, 15,
		KEY_ESCAPE,    KEY_F1,    KEY_F2,   KEY_F3,   KEY_F4,   KEY_F5,   KEY_F6,    KEY_F7,   KEY_F8,   KEY_F9,    KEY_F10,       KEY_F11,          KEY_F12,           KEY_DEL,        KEY_NONE /* mute */,
		KEY_BACKQUOTE, KEY_1,     KEY_2,    KEY_3,    KEY_4,    KEY_5,    KEY_6,     KEY_7,    KEY_8,    KEY_9,     KEY_0,         KEY_MINUS,        KEY_EQUALS,        KEY_BACKSPACE,  KEY_HOME,
		KEY_TAB,       KEY_Q,     KEY_W,    KEY_E,    KEY_R,    KEY_T,    KEY_Y,     KEY_U,    KEY_I,    KEY_O,     KEY_P,         KEY_BRACKET_LEFT, KEY_BRACKET_RIGHT, KEY_BACKSLASH,  KEY_PAGE_UP,
		KEY_CAPS_LOCK, KEY_A,     KEY_S,    KEY_D,    KEY_F,    KEY_G,    KEY_H,     KEY_J,    KEY_K,    KEY_L,     KEY_SEMICOLON, KEY_QUOTE,        KEY_ENTER,         KEY_PAGE_DOWN,  KEY_NONE,
		KEY_LSHIFT,    KEY_NONE,  KEY_Z,    KEY_X,    KEY_C,    KEY_V,    KEY_B,     KEY_N,    KEY_M,    KEY_COMMA, KEY_PERIOD,    KEY_NONE,         KEY_SLASH,         KEY_RSHIFT,     KEY_ARROW_UP,
		KEY_LCTRL,     KEY_LMETA, KEY_LALT, KEY_NONE, KEY_NONE, KEY_NONE, KEY_SPACE, KEY_NONE, KEY_NONE, KEY_RMETA, KEY_FN,        KEY_RCTRL,        KEY_ARROW_LEFT,    KEY_ARROW_DOWN, KEY_ARROW_RIGHT,
	};
	static_assert(sizeof(layout_lemokey_p1_he_ansi) == 2 + 6 * 15);

	static const uint8_t layout_lemokey_p1_he_iso[] = { 6, 15,
		KEY_ESCAPE,    KEY_F1,    	    KEY_F2,   KEY_F3,   KEY_F4,   KEY_F5,   KEY_F6,    KEY_F7,   KEY_F8,   KEY_F9,    KEY_F10,       KEY_F11,          KEY_F12,           KEY_DEL,        KEY_NONE /* mute */,
		KEY_BACKQUOTE, KEY_1,     	    KEY_2,    KEY_3,    KEY_4,    KEY_5,    KEY_6,     KEY_7,    KEY_8,    KEY_9,     KEY_0,         KEY_MINUS,        KEY_EQUALS,        KEY_BACKSPACE,  KEY_HOME,
		KEY_TAB,       KEY_Q,     	    KEY_W,    KEY_E,    KEY_R,    KEY_T,    KEY_Y,     KEY_U,    KEY_I,    KEY_O,     KEY_P,         KEY_BRACKET_LEFT, KEY_BRACKET_RIGHT, KEY_ENTER,      KEY_PAGE_UP,
		KEY_CAPS_LOCK, KEY_A,     	    KEY_S,    KEY_D,    KEY_F,    KEY_G,    KEY_H,     KEY_J,    KEY_K,    KEY_L,     KEY_SEMICOLON, KEY_QUOTE,        KEY_BACKSLASH,     KEY_PAGE_DOWN,  KEY_NONE,
		KEY_LSHIFT,    KEY_INTL_BACKSLASH,  KEY_Z,    KEY_X,    KEY_C,    KEY_V,    KEY_B,     KEY_N,    KEY_M,    KEY_COMMA, KEY_PERIOD,    KEY_NONE,         KEY_SLASH,         KEY_RSHIFT,     KEY_ARROW_UP,
		KEY_LCTRL,     KEY_LMETA, 	    KEY_LALT, KEY_NONE, KEY_NONE, KEY_NONE, KEY_SPACE, KEY_NONE, KEY_NONE, KEY_RMETA, KEY_FN,        KEY_RCTRL,        KEY_ARROW_LEFT,    KEY_ARROW_DOWN, KEY_ARROW_RIGHT,
	};
	static_assert(sizeof(layout_lemokey_p1_he_iso) == 2 + 6 * 15);

	[[nodiscard]] static SOUP_PURE uint8_t layout_get_rows(const uint8_t* layout) noexcept { return layout[0]; }
	[[nodiscard]] static SOUP_PURE uint8_t layout_get_cols(const uint8_t* layout) noexcept { return layout[1]; }
	//[[nodiscard]] static SOUP_PURE Key layout_get_item(const uint8_t* layout, uint8_t row, uint8_t col) noexcept { return (Key)layout[2 + row * layout_get_cols(layout) + col]; }
	[[nodiscard]] static SOUP_PURE uint8_t layout_get_size(const uint8_t* layout) noexcept { return layout_get_rows(layout) * layout_get_cols(layout); }
	[[nodiscard]] static SOUP_PURE Key layout_get_item(const uint8_t* layout, uint8_t index) noexcept { return (Key)layout[2 + index]; }
	[[nodiscard]] static SOUP_PURE uint8_t layout_index_to_row(const uint8_t* layout, uint8_t index) noexcept { return index / layout_get_cols(layout); }
	[[nodiscard]] static SOUP_PURE uint8_t layout_index_to_col(const uint8_t* layout, uint8_t index) noexcept { return index % layout_get_cols(layout); }

	static const Key layout_madlions_mad60he[] = {
		KEY_ESCAPE,    KEY_1,     KEY_2,    KEY_3,    KEY_4,    KEY_5,    KEY_6,     KEY_7,    KEY_8,    KEY_9,     KEY_0,         KEY_MINUS,        KEY_EQUALS,        KEY_BACKSPACE,
		KEY_TAB,       KEY_Q,     KEY_W,    KEY_E,    KEY_R,    KEY_T,    KEY_Y,     KEY_U,    KEY_I,    KEY_O,     KEY_P,         KEY_BRACKET_LEFT, KEY_BRACKET_RIGHT, KEY_BACKSLASH,
		KEY_CAPS_LOCK, KEY_A,     KEY_S,    KEY_D,    KEY_F,    KEY_G,    KEY_H,     KEY_J,    KEY_K,    KEY_L,     KEY_SEMICOLON, KEY_QUOTE,        KEY_NONE,          KEY_ENTER,
		KEY_LSHIFT,    KEY_NONE,  KEY_Z,    KEY_X,    KEY_C,    KEY_V,    KEY_B,     KEY_N,    KEY_M,    KEY_COMMA, KEY_PERIOD,    KEY_SLASH,        KEY_NONE,          KEY_RSHIFT,
		KEY_LCTRL,     KEY_LMETA, KEY_LALT, KEY_NONE, KEY_NONE, KEY_NONE, KEY_SPACE, KEY_NONE, KEY_NONE, KEY_RMETA, KEY_RALT,      KEY_CTX,          KEY_RCTRL,         KEY_FN,
	};

	static const Key layout_madlions_mad68he[]  = {
		KEY_ESCAPE,    KEY_1,     KEY_2,    KEY_3,    KEY_4,    KEY_5,    KEY_6,     KEY_7,    KEY_8,    KEY_9,     KEY_0,         KEY_MINUS,        KEY_EQUALS,        KEY_BACKSPACE,  KEY_INSERT,
		KEY_TAB,       KEY_Q,     KEY_W,    KEY_E,    KEY_R,    KEY_T,    KEY_Y,     KEY_U,    KEY_I,    KEY_O,     KEY_P,         KEY_BRACKET_LEFT, KEY_BRACKET_RIGHT, KEY_BACKSLASH,  KEY_DEL,
		KEY_CAPS_LOCK, KEY_A,     KEY_S,    KEY_D,    KEY_F,    KEY_G,    KEY_H,     KEY_J,    KEY_K,    KEY_L,     KEY_SEMICOLON, KEY_QUOTE,        KEY_NONE,          KEY_ENTER,      KEY_PAGE_UP,
		KEY_LSHIFT,    KEY_NONE,  KEY_Z,    KEY_X,    KEY_C,    KEY_V,    KEY_B,     KEY_N,    KEY_M,    KEY_COMMA, KEY_PERIOD,    KEY_SLASH,        KEY_RSHIFT,        KEY_ARROW_UP,   KEY_PAGE_DOWN,
		KEY_LCTRL,     KEY_LMETA, KEY_LALT, KEY_NONE, KEY_NONE, KEY_NONE, KEY_SPACE, KEY_NONE, KEY_NONE, KEY_RALT,  KEY_FN,        KEY_RCTRL,        KEY_ARROW_LEFT,    KEY_ARROW_DOWN, KEY_ARROW_RIGHT,
	};

	AnalogueKeyboard::AnalogueKeyboard(std::string&& name, hwHid&& hid, bool has_ctx_key)
		: name(std::move(name)), hid(std::move(hid)), has_ctx_key(has_ctx_key)
	{
		memset(nuphy.buffer, 0, sizeof(nuphy.buffer)); // also sets razer.consecutive_empty_reports and keychron.state to 0
	}

	std::vector<AnalogueKeyboard> AnalogueKeyboard::getAll(bool include_no_permission)
	{
		auto devices = hwHid::getAll();

		// For Razer keyboards, Synapse needs to be active for the keyboard to send analogue reports.
		// We can enable analogue reports ourselves by setting the device mode to 3.
		// However, this still requires Synapse to be installed (and running, for the V3 Pro series) as otherwise, digital input stops working.
#if false
		for (auto& hid : devices)
		{
			if (hid.vendor_id == 0x1532
				&& (hid.product_id == 0x0266 || hid.product_id == 0x0282)
#if SOUP_WINDOWS
				&& hid.feature_report_byte_length == 91
#endif
				&& hid.havePermission()
				)
			{
				Buffer buf;
				buf.append(
					"\x00" // HID report index
					"\x00\x1f\x00\x00\x00\x02\x00\x04\x03\x00\x00\x00\x00\x00\x00\x00" \
					"\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00" \
					"\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00" \
					"\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00" \
					"\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00" \
					"\x00\x00\x00\x00\x00\x00\x00\x00\x05\x00"
					, 91);
				hid.sendFeatureReport(std::move(buf));
				//hid.receiveFeatureReport(buf);
			}
		}
#endif

		std::vector<AnalogueKeyboard> res{};
		for (auto& hid : devices)
		{
			if (include_no_permission || hid.havePermission())
			{
				// Check if this is a supported device and the right interface for it
				if (auto name = checkDeviceName(hid); !name.empty())
				{
					const bool has_ctx_key = (hid.vendor_id == 0x1532 || hid.vendor_id == 0x373b);
					AnalogueKeyboard& kbd = res.emplace_back(std::move(name), std::move(hid), has_ctx_key);
					if (kbd.hid.vendor_id == 0x3434 // Keychron
						|| kbd.hid.vendor_id == 0x362D // Lemokey (a Keychron brand)
						)
					{
						if (kbd.hid.product_id == 0x0B10 // ANSI
							|| kbd.hid.product_id == 0x0B11 // ISO
							|| kbd.hid.product_id == 0x0B12 // JIS
							)
						{
							kbd.keychron.layout = layout_keychron_q1_he;
						}
						else if (kbd.hid.product_id == 0x0B30)
						{
							kbd.keychron.layout = layout_keychron_q3_he;
						}
						else if (kbd.hid.product_id == 0x0B50)
						{
							kbd.keychron.layout = layout_keychron_q5_he;
						}
						else if (hid.product_id == 0x0E20 // ANSI
							|| hid.product_id == 0x0E21 // ISO
							|| hid.product_id == 0x0E22 // JIS
							)
						{
							kbd.keychron.layout = layout_keychron_k2_he;
						}
						else if (kbd.hid.product_id == 0x0610) // ANSI
						{
							kbd.keychron.layout = layout_lemokey_p1_he_ansi;
						}
						else if (kbd.hid.product_id == 0x0611) // ISO
						{
							kbd.keychron.layout = layout_lemokey_p1_he_iso;
						}
					}
					else if (kbd.hid.vendor_id == 0x373b) // Madlions
					{
						if (hid.product_id == 0x1055 || hid.product_id == 0x1056 || hid.product_id == 0x105D || hid.product_id == 0x1053 || hid.product_id == 0x1054)
						{
							kbd.madlions.layout_size = sizeof(layout_madlions_mad60he);
							kbd.madlions.layout = layout_madlions_mad60he;
						}
						else
						{
							kbd.madlions.layout_size = sizeof(layout_madlions_mad68he);
							kbd.madlions.layout = layout_madlions_mad68he;
						}
					}
					else if (kbd.hid.vendor_id == 0x372e) // AULA
					{
						memset(&kbd.aula, 0, sizeof(kbd.aula));
					}
				}
			}
		}
		return res;
	}

	[[nodiscard]] static Key wooting_scancode_to_soup_key(uint16_t scancode) noexcept
	{
		Key sk;
		SOUP_IF_UNLIKELY ((scancode >> 8) != 0)
		{
			switch (scancode)
			{
			default: sk = KEY_NONE; break;
				// Usage Page 0x0C
			case 0x3B5: sk = KEY_NEXT_TRACK; break;
			case 0x3B6: sk = KEY_PREV_TRACK; break;
			case 0x3B7: sk = KEY_STOP_MEDIA; break;
			case 0x3CD: sk = KEY_PLAY_PAUSE; break;
				// OEM-specific
			case 0x401: sk = KEY_OEM_5; break; // Brightness Up
			case 0x402: sk = KEY_OEM_6; break; // Brightness Down
			case 0x403: sk = KEY_OEM_1; break; // Profile 1
			case 0x404: sk = KEY_OEM_2; break; // Profile 2
			case 0x405: sk = KEY_OEM_3; break; // Profile 3
			case 0x408: sk = KEY_OEM_4; break; // Profile Switch
			case 0x409: sk = KEY_FN; break;
			}
		}
		else
		{
			// Usage Page 0x07
			sk = hid_scancode_to_soup_key(static_cast<uint8_t>(scancode));
		}
		return sk;
	}

	[[nodiscard]] static Key razer_scancode_to_soup_key(uint8_t scancode) noexcept
	{
		switch (scancode)
		{
		case 0x6E: return KEY_ESCAPE;
		case 0x70: return KEY_F1;
		case 0x71: return KEY_F2;
		case 0x72: return KEY_F3;
		case 0x73: return KEY_F4;
		case 0x74: return KEY_F5;
		case 0x75: return KEY_F6;
		case 0x76: return KEY_F7;
		case 0x77: return KEY_F8;
		case 0x78: return KEY_F9;
		case 0x79: return KEY_F10;
		case 0x7A: return KEY_F11;
		case 0x7B: return KEY_F12;

		case 0x01: return KEY_BACKQUOTE;
		case 0x02: return KEY_1;
		case 0x03: return KEY_2;
		case 0x04: return KEY_3;
		case 0x05: return KEY_4;
		case 0x06: return KEY_5;
		case 0x07: return KEY_6;
		case 0x08: return KEY_7;
		case 0x09: return KEY_8;
		case 0x0A: return KEY_9;
		case 0x0B: return KEY_0;
		case 0x0C: return KEY_MINUS;
		case 0x0D: return KEY_EQUALS;
		case 0x0F: return KEY_BACKSPACE;
		case 0x10: return KEY_TAB;
		case 0x11: return KEY_Q;
		case 0x12: return KEY_W;
		case 0x13: return KEY_E;
		case 0x14: return KEY_R;
		case 0x15: return KEY_T;
		case 0x16: return KEY_Y;
		case 0x17: return KEY_U;
		case 0x18: return KEY_I;
		case 0x19: return KEY_O;
		case 0x1A: return KEY_P;
		case 0x1B: return KEY_BRACKET_LEFT;
		case 0x1C: return KEY_BRACKET_RIGHT;
		case 0x2B: return KEY_ENTER;
		case 0x1E: return KEY_CAPS_LOCK;
		case 0x1F: return KEY_A;
		case 0x20: return KEY_S;
		case 0x21: return KEY_D;
		case 0x22: return KEY_F;
		case 0x23: return KEY_G;
		case 0x24: return KEY_H;
		case 0x25: return KEY_J;
		case 0x26: return KEY_K;
		case 0x27: return KEY_L;
		case 0x28: return KEY_SEMICOLON;
		case 0x29: return KEY_QUOTE;
		case 0x2A: return KEY_BACKSLASH;
		case 0x2C: return KEY_LSHIFT;
		case 0x2D: return KEY_INTL_BACKSLASH;
		case 0x2E: return KEY_Z;
		case 0x2F: return KEY_X;
		case 0x30: return KEY_C;
		case 0x31: return KEY_V;
		case 0x32: return KEY_B;
		case 0x33: return KEY_N;
		case 0x34: return KEY_M;
		case 0x35: return KEY_COMMA;
		case 0x36: return KEY_PERIOD;
		case 0x37: return KEY_SLASH;
		case 0x39: return KEY_RSHIFT;
		case 0x3A: return KEY_LCTRL;
		case 0x7F: return KEY_LMETA;
		case 0x3C: return KEY_LALT;
		case 0x3D: return KEY_SPACE;
		case 0x3E: return KEY_RALT;
		case 0x3B: return KEY_FN;
		case 0x81: return KEY_CTX;
		case 0x40: return KEY_RCTRL;

		case 0x7C: return KEY_PRINT_SCREEN;
		case 0x7D: return KEY_PAUSE;
		case 0x7E: return KEY_SCROLL_LOCK;

		case 0x4B: return KEY_INSERT;
		case 0x50: return KEY_HOME;
		case 0x55: return KEY_PAGE_UP;
		case 0x4C: return KEY_DEL;
		case 0x51: return KEY_END;
		case 0x56: return KEY_PAGE_DOWN;

		case 0x53: return KEY_ARROW_UP;
		case 0x4F: return KEY_ARROW_LEFT;
		case 0x54: return KEY_ARROW_DOWN;
		case 0x59: return KEY_ARROW_RIGHT;

		case 0x5A: return KEY_NUM_LOCK;
		case 0x5F: return KEY_NUMPAD_DIVIDE;
		case 0x64: return KEY_NUMPAD_MULTIPLY;
		case 0x69: return KEY_NUMPAD_SUBTRACT;
		case 0x5B: return KEY_NUMPAD7;
		case 0x60: return KEY_NUMPAD8;
		case 0x65: return KEY_NUMPAD9;
		case 0x6A: return KEY_NUMPAD_ADD;
		case 0x5C: return KEY_NUMPAD4;
		case 0x61: return KEY_NUMPAD5;
		case 0x66: return KEY_NUMPAD6;
		case 0x5D: return KEY_NUMPAD1;
		case 0x62: return KEY_NUMPAD2;
		case 0x67: return KEY_NUMPAD3;
		case 0x6C: return KEY_NUMPAD_ENTER;
		case 0x63: return KEY_NUMPAD0;
		case 0x68: return KEY_NUMPAD_DECIMAL;
		}
		return KEY_NONE;
	}

	bool AnalogueKeyboard::isPoll() const noexcept
	{
		return hid.vendor_id == 0x352d // DrunkDeer
			|| (hid.usage_page == 0xFF60 && hid.vendor_id != 0x372e) // Keychron, Madlions (AULA Hero 68 HE streams)
			;
	}

	using ActiveKey = AnalogueKeyboard::ActiveKey;

	std::vector<ActiveKey> AnalogueKeyboard::getActiveKeys()
	{
		if (hid.vendor_id == 0x31E3 || hid.vendor_id == 0x03EB)
		{
			if (hid.usage_page == 0xFF54)
			{
				return getActiveKeysWootingV1();
			}
			else //if (hid.usage_page == 0xFF53)
			{
				return getActiveKeysWootingV2();
			}
		}
		else if (hid.vendor_id == 0x1532)
		{
			return getActiveKeysRazer();
		}
		else if (hid.vendor_id == 0x352d)
		{
			return getActiveKeysDrunkdeer();
		}
		else if (hid.vendor_id == 0x3434 || hid.vendor_id == 0x362D)
		{
			return getActiveKeysKeychron();
		}
		else if (hid.vendor_id == 0x19f5)
		{
			return getActiveKeysNuphy();
		}
		else if (hid.vendor_id == 0x373b)
		{
			return getActiveKeysMadlions();
		}
		else if (hid.vendor_id == 0x372e)
		{
			return getActiveKeysAula();
		}
		else
		{
			SOUP_ASSERT_UNREACHABLE;
		}
	}

	std::vector<ActiveKey> AnalogueKeyboard::getActiveKeysWootingV1()
	{
		std::vector<ActiveKey> keys{};
		const Buffer<>& report = hid.receiveReport();
		SOUP_IF_UNLIKELY (report.empty())
		{
			disconnected = true;
		}
		else
		{
			MemoryRefReader r(report);
			uint16_t scancode;
			uint8_t value;
			while (r.hasMore() // Wooting's report can fit up to 16 keys
				&& r.u16_be(scancode)
				&& scancode != 0
				&& r.u8(value)
				)
			{
				const Key sk = wooting_scancode_to_soup_key(scancode);
				SOUP_IF_LIKELY (sk != KEY_NONE)
				{
					// some keys seem to be getting reported multiple times on older firmware, so just use last reported value
					for (auto& key : keys)
					{
						if (key.getSoupKey() == sk)
						{
							key.fvalue = static_cast<float>(value) / 255.0f;
							goto _no_emplace;
						}
					}
					keys.emplace_back(ActiveKey{
						sk,
						false,
						0xff,
						0xff,
						static_cast<float>(value) / 255.0f
					});
				_no_emplace:;
				}
			}
		}
		return keys;
	}

	// https://github.com/WootingKb/wooting-analog-sdk/blob/be67cbf479eb1e10e2859e71dbdcc12fff7ba266/wooting-analog-sdk/src/plugin.rs#L276
	std::vector<ActiveKey> AnalogueKeyboard::getActiveKeysWootingV2()
	{
		std::vector<ActiveKey> keys{};
		const Buffer<>& report = hid.receiveReport();
		SOUP_IF_UNLIKELY (report.empty())
		{
			disconnected = true;
		}
		else
		{
			MemoryRefReader r(report);
			uint8_t matrix_pos, scancode_lo, packed, value_hi;
			while (r.hasMore()
				&& r.u8(matrix_pos)
				&& r.u8(scancode_lo)
				&& scancode_lo != 0
				&& r.u8(packed)
				&& r.u8(value_hi)
				)
			{
				uint8_t row = (matrix_pos >> 5) & 0x7;
				uint8_t column = matrix_pos & 0x1f;
				//bool actuated = (packed & 1) != 0;
				//bool _reserved = (packed >> 1) & 1;
				uint8_t scancode_hi = (packed >> 2) & 0xf;
				uint8_t value_lo = (packed >> 6) & 0x3;

				uint16_t scancode = (static_cast<uint16_t>(scancode_hi) << 8 | scancode_lo);
				uint16_t value = (static_cast<uint16_t>(value_hi) << 2 | value_lo);

				const Key sk = wooting_scancode_to_soup_key(scancode);
				SOUP_IF_LIKELY (sk != KEY_NONE)
				{
					keys.emplace_back(ActiveKey{
						sk,
						false,
						row,
						column,
						static_cast<float>(value) / 1023.0f
					});
				}
			}
		}
		return keys;
	}

	std::vector<ActiveKey> AnalogueKeyboard::getActiveKeysRazer()
	{
		std::vector<ActiveKey> keys{};

		const Buffer<>& report = hid.receiveReport();
		SOUP_IF_UNLIKELY (report.empty())
		{
			//std::cout << "empty report" << std::endl;
			if (++razer.consecutive_empty_reports == 10)
			{
				disconnected = true;
			}
		}
		else
		{
			razer.consecutive_empty_reports = 0;

			//std::cout << string::bin2hex(report.toString()) << std::endl;

			MemoryRefReader r(report);
			r.skip(1); // skip report id

			if (hid.product_id >= 0x02a6) // Huntsman V3, up to 15 keys
			{
				uint8_t scancode;
				uint8_t value;
				while (r.hasMore()
					&& r.u8(scancode)
					&& scancode != 0
					&& r.u8(value)
					&& r.skip(1) // unclear, might be something like "priority."
					)
				{
					const auto sk = razer_scancode_to_soup_key(scancode);
					SOUP_IF_LIKELY (sk != KEY_NONE)
					{
						keys.emplace_back(ActiveKey{
							sk,
							false,
							0xff,
							0xff,
							static_cast<float>(value) / 255.0f
						});
					}
				}
			}
			else // Huntsman V2, up to 11 keys
			{
				uint8_t scancode;
				uint8_t value;
				while (r.hasMore()
					&& r.u8(scancode)
					&& scancode != 0
					&& r.u8(value)
					)
				{
					const auto sk = razer_scancode_to_soup_key(scancode);
					SOUP_IF_LIKELY (sk != KEY_NONE)
					{
						keys.emplace_back(ActiveKey{
							sk,
							false,
							0xff,
							0xff,
							static_cast<float>(value) / 255.0f
						});
					}
				}
			}
		}

		return keys;
	}

	std::vector<ActiveKey> AnalogueKeyboard::getActiveKeysDrunkdeer()
	{
		std::vector<ActiveKey> keys{};

#if SOUP_WINDOWS
		NamedMutex mtx("DrunkDeerMtx");
		mtx.lock();
#endif

		Buffer buf;
		buf.append(
			"\x04\xb6\x03\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00" \
			"\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00" \
			"\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00" \
			"\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
			, 64);
		hid.discardStaleReports();
		hid.sendReport(std::move(buf));

		Buffer b0 = hid.receiveReport();
		Buffer b1 = hid.receiveReport();
		Buffer b2 = hid.receiveReport();
		SOUP_IF_UNLIKELY (b0.empty() || b1.empty() || b2.empty())
		{
			disconnected = true;
		}
		else
		{
			Buffer combined;
			buf.reserve((64 - 5) * 3);
			combined.append(b0.data() + 5, b0.size() - 5);
			combined.append(b1.data() + 5, b1.size() - 5);
			combined.append(b2.data() + 5, b2.size() - 5);

#define DRUNKDEER_KEY(key, row, column) { \
constexpr auto i = (row * 21) + column; \
if (combined[i]) \
{ \
	keys.emplace_back(ActiveKey{ key, true, row, column, static_cast<float>(combined[i]) / 40.0f }); \
} \
}

			DRUNKDEER_KEY(KEY_ESCAPE, 0, 0);
			DRUNKDEER_KEY(KEY_F1, 0, 2);
			DRUNKDEER_KEY(KEY_F2, 0, 3);
			DRUNKDEER_KEY(KEY_F3, 0, 4);
			DRUNKDEER_KEY(KEY_F4, 0, 5);
			DRUNKDEER_KEY(KEY_F5, 0, 6);
			DRUNKDEER_KEY(KEY_F6, 0, 7);
			DRUNKDEER_KEY(KEY_F7, 0, 8);
			DRUNKDEER_KEY(KEY_F8, 0, 9);
			DRUNKDEER_KEY(KEY_F9, 0, 10);
			DRUNKDEER_KEY(KEY_F10, 0, 11);
			DRUNKDEER_KEY(KEY_F11, 0, 12);
			DRUNKDEER_KEY(KEY_F12, 0, 13);
			DRUNKDEER_KEY(KEY_DEL, 0, 14);

			DRUNKDEER_KEY(KEY_BACKQUOTE, 1, 0);
			DRUNKDEER_KEY(KEY_1, 1, 1);
			DRUNKDEER_KEY(KEY_2, 1, 2);
			DRUNKDEER_KEY(KEY_3, 1, 3);
			DRUNKDEER_KEY(KEY_4, 1, 4);
			DRUNKDEER_KEY(KEY_5, 1, 5);
			DRUNKDEER_KEY(KEY_6, 1, 6);
			DRUNKDEER_KEY(KEY_7, 1, 7);
			DRUNKDEER_KEY(KEY_8, 1, 8);
			DRUNKDEER_KEY(KEY_9, 1, 9);
			DRUNKDEER_KEY(KEY_0, 1, 10);
			DRUNKDEER_KEY(KEY_MINUS, 1, 11);
			DRUNKDEER_KEY(KEY_EQUALS, 1, 12);
			DRUNKDEER_KEY(KEY_BACKSPACE, 1, 13);
			DRUNKDEER_KEY(KEY_HOME, 1, 15);

			DRUNKDEER_KEY(KEY_TAB, 2, 0);
			DRUNKDEER_KEY(KEY_Q, 2, 1);
			DRUNKDEER_KEY(KEY_W, 2, 2);
			DRUNKDEER_KEY(KEY_E, 2, 3);
			DRUNKDEER_KEY(KEY_R, 2, 4);
			DRUNKDEER_KEY(KEY_T, 2, 5);
			DRUNKDEER_KEY(KEY_Y, 2, 6);
			DRUNKDEER_KEY(KEY_U, 2, 7);
			DRUNKDEER_KEY(KEY_I, 2, 8);
			DRUNKDEER_KEY(KEY_O, 2, 9);
			DRUNKDEER_KEY(KEY_P, 2, 10);
			DRUNKDEER_KEY(KEY_BRACKET_LEFT, 2, 11);
			DRUNKDEER_KEY(KEY_BRACKET_RIGHT, 2, 12);
			DRUNKDEER_KEY(KEY_BACKSLASH, 2, 13);
			DRUNKDEER_KEY(KEY_PAGE_UP, 2, 15);

			DRUNKDEER_KEY(KEY_CAPS_LOCK, 3, 0);
			DRUNKDEER_KEY(KEY_A, 3, 1);
			DRUNKDEER_KEY(KEY_S, 3, 2);
			DRUNKDEER_KEY(KEY_D, 3, 3);
			DRUNKDEER_KEY(KEY_F, 3, 4);
			DRUNKDEER_KEY(KEY_G, 3, 5);
			DRUNKDEER_KEY(KEY_H, 3, 6);
			DRUNKDEER_KEY(KEY_J, 3, 7);
			DRUNKDEER_KEY(KEY_K, 3, 8);
			DRUNKDEER_KEY(KEY_L, 3, 9);
			DRUNKDEER_KEY(KEY_SEMICOLON, 3, 10);
			DRUNKDEER_KEY(KEY_QUOTE, 3, 11);
			DRUNKDEER_KEY(KEY_ENTER, 3, 13);
			DRUNKDEER_KEY(KEY_PAGE_DOWN, 3, 15);

			DRUNKDEER_KEY(KEY_LSHIFT, 4, 0);
			DRUNKDEER_KEY(KEY_Z, 4, 2);
			DRUNKDEER_KEY(KEY_X, 4, 3);
			DRUNKDEER_KEY(KEY_C, 4, 4);
			DRUNKDEER_KEY(KEY_V, 4, 5);
			DRUNKDEER_KEY(KEY_B, 4, 6);
			DRUNKDEER_KEY(KEY_N, 4, 7);
			DRUNKDEER_KEY(KEY_M, 4, 8);
			DRUNKDEER_KEY(KEY_COMMA, 4, 9);
			DRUNKDEER_KEY(KEY_PERIOD, 4, 10);
			DRUNKDEER_KEY(KEY_SLASH, 4, 11);
			DRUNKDEER_KEY(KEY_RSHIFT, 4, 13);
			DRUNKDEER_KEY(KEY_ARROW_UP, 4, 14);
			DRUNKDEER_KEY(KEY_END, 4, 15);

			DRUNKDEER_KEY(KEY_LCTRL, 5, 0);
			DRUNKDEER_KEY(KEY_LMETA, 5, 1);
			DRUNKDEER_KEY(KEY_LALT, 5, 2);
			DRUNKDEER_KEY(KEY_SPACE, 5, 6);
			DRUNKDEER_KEY(KEY_RALT, 5, 10);
			DRUNKDEER_KEY(KEY_FN, 5, 11);
			DRUNKDEER_KEY(KEY_OEM_1, 5, 12); // Key says "Menu" on it, doesn't seem to do anything.
			DRUNKDEER_KEY(KEY_ARROW_LEFT, 5, 14);
			DRUNKDEER_KEY(KEY_ARROW_DOWN, 5, 15);
			DRUNKDEER_KEY(KEY_ARROW_RIGHT, 5, 16);
		}

#if SOUP_WINDOWS
		mtx.unlock();
#endif

		return keys;
	}

	std::vector<ActiveKey> AnalogueKeyboard::getActiveKeysKeychron()
	{
		std::vector<ActiveKey> keys{};
#if SOUP_WINDOWS
		NamedMutex mtx("KeychronMtx");
		mtx.lock();
#endif
		SOUP_IF_UNLIKELY (!keychron.state && hid.havePermission())
		{
			uint8_t data[33];
			memset(data, 0, sizeof(data));
			data[1] = 0xa9; // KC_HE
			data[2] = 0x01; // AMC_GET_VERSION
			hid.sendReport(data, sizeof(data));
			const auto report = safeReceiveReport(hid, data[1], data[2]);
			SOUP_IF_UNLIKELY (report.empty())
			{
				disconnected = true;
			}
			else
			{
				keychron.am_version = report.at(2);
				if (report.back() == 0x45) // https://github.com/AnalogSense/qmk_firmware/commit/73dc606a8d29e1c32c343563c571c6da092f96dd
				{
					keychron.state = 0xff;
				}
				else
				{
					keychron.state = 0x1;
				}
			}
		}

		if (keychron.state == 0xff)
		{
			uint8_t data[33];
			memset(data, 0, sizeof(data));
			data[1] = 0xa9; // KC_HE
			data[2] = 0x31; // AMC_GET_REALTIME_TRAVEL_ALL
			hid.discardStaleReports();
			hid.sendReport(data, sizeof(data));
			Buffer b0 = safeReceiveReport(hid, data[1], data[2]);
			Buffer b1 = safeReceiveReport(hid, data[1], data[2]);
			Buffer b2 = safeReceiveReport(hid, data[1], data[2]);
			Buffer b3 = safeReceiveReport(hid, data[1], data[2]);
			/*std::cout << string::bin2hex(b0.toString(), true) << std::endl;
			std::cout << string::bin2hex(b1.toString(), true) << std::endl;
			std::cout << string::bin2hex(b2.toString(), true) << std::endl;
			std::cout << string::bin2hex(b3.toString(), true) << std::endl;
			std::cout << std::endl;*/
			SOUP_IF_UNLIKELY (b0.empty() || b1.empty() || b2.empty() || b3.empty())
			{
				disconnected = true;
			}
			else
			{
				Buffer combined;
				combined.reserve((32 - 2) * 4);
				combined.append(b0.data() + 2, b0.size() - 2);
				combined.append(b1.data() + 2, b1.size() - 2);
				combined.append(b2.data() + 2, b2.size() - 2);
				combined.append(b3.data() + 2, b3.size() - 2);
				for (uint8_t i = 0; i != layout_get_size(keychron.layout); ++i)
				{
					/*if (combined[i] >= 5)
					{
						std::cout << "Key pressed: " << (int)layout_index_to_row(keychron.layout, i) << ", " << (int)layout_index_to_col(keychron.layout, i) << std::endl;
					}*/
					const auto sk = layout_get_item(keychron.layout, i);
					if (sk != KEY_NONE)
					{
						const auto travel = combined[i];
						if (travel >= 5)
						{
							keys.emplace_back(ActiveKey{
								sk,
								true,
								layout_index_to_row(keychron.layout, i),
								layout_index_to_col(keychron.layout, i),
								std::min(static_cast<float>(travel) / 235.0f, 1.0f)
							});
						}
					}
				}
			}
		}
		else if (keychron.state > 0)
		{
#if SOUP_DIGITALKEYBOARD_AVAILABLE
			static DigitalKeyboard dkbd;
#if SOUP_WINDOWS
			static bool dkbd_okay = false;
#endif
			dkbd.update();
#endif
			uint8_t data[33];
			memset(data, 0, sizeof(data));
			data[1] = 0xa9; // KC_HE
			data[2] = 0x30; // AMC_GET_REALTIME_TRAVEL
			for (uint8_t i = 0; i != layout_get_size(keychron.layout); ++i)
			{
				const auto sk = layout_get_item(keychron.layout, i);
				if (sk == KEY_NONE)
				{
					continue;
				}
				if (
#if SOUP_DIGITALKEYBOARD_AVAILABLE
					dkbd.keys[sk] ||
#endif
					keychron.buffer[sk] || keychron.state == (i >> 2) + 1
					)
				{
					data[3] = layout_index_to_row(keychron.layout, i);
					data[4] = layout_index_to_col(keychron.layout, i);
					hid.discardStaleReports();
					hid.sendReport(data, sizeof(data));
					const auto report = safeReceiveReport(hid, data[1], data[2]);
					SOUP_IF_UNLIKELY (report.empty())
					{
						disconnected = true;
						break;
					}
					keychron.buffer[sk] = report.at(keychron.am_version >= 4 ? 6 : 3);

#if SOUP_DIGITALKEYBOARD_AVAILABLE && SOUP_WINDOWS
					if (!dkbd_okay && keychron.buffer[sk] >= 235)
					{
						if (dkbd.keys[sk])
						{
							dkbd_okay = true;
						}
						else
						{
							dkbd.deinit();
						}
					}
#endif
				}
				if (keychron.buffer[sk] >= 5)
				{
					keys.emplace_back(ActiveKey{
						sk,
						true,
						layout_index_to_row(keychron.layout, i),
						layout_index_to_col(keychron.layout, i),
						std::min(static_cast<float>(keychron.buffer[sk]) / 235.0f, 1.0f)
					});
				}
			}
			if (keychron.state++ == (layout_get_size(keychron.layout) >> 2) + 1)
			{
				keychron.state = 1;
			}
		}
#if SOUP_WINDOWS
		mtx.unlock();
#endif
		return keys;
	}

	std::vector<ActiveKey> AnalogueKeyboard::getActiveKeysNuphy()
	{
		std::vector<ActiveKey> keys{};

		const Buffer<>& report = hid.receiveReport();
		SOUP_IF_UNLIKELY (report.empty())
		{
			disconnected = true;
		}
		else
		{
			MemoryRefReader r(report);
			uint8_t type; r.u8(type);
			if (type == 0xA0)
			{
				r.skip(1); // unknown, seems to be 0x10 in most cases
				uint16_t scancode; r.u16_be(scancode);
				uint16_t value; r.u16_be(value); // fvalue * 800
				uint16_t travel; r.u16_be(travel); // fvalue * x where x seems to depend on the maximum key travel set in NuphyIO; on the Field75 HE V2 this is the travel in 0.01 mm
				r.skip(6);
				uint16_t max_travel = 0; r.u16_be(max_travel); // Field75 HE V2: maximum key travel in 0.01 mm (e.g. 0x0141 = 3.21 mm)

				Key sk;
				SOUP_IF_UNLIKELY ((scancode >> 8) != 0)
				{
					switch (scancode)
					{
					default: sk = KEY_NONE; break;
					case 0x100: sk = KEY_LCTRL; break;
					case 0x200: sk = KEY_LSHIFT; break;
					case 0x400: sk = KEY_LALT; break;
					case 0x800: sk = KEY_LMETA; break;
					case 0x1000: sk = KEY_RCTRL; break;
					case 0x2000: sk = KEY_RSHIFT; break;
					case 0x4000: sk = KEY_RALT; break;
					case 0x8000: sk = KEY_RMETA; break; // not observed, but highly likely
					case 0xff05: sk = KEY_FN; break;
					}
				}
				else
				{
					sk = hid_scancode_to_soup_key(static_cast<uint8_t>(scancode));
				}

				SOUP_IF_LIKELY (sk != KEY_NONE)
				{
					if (hid.product_id == 0x6132) // NuPhy Field75 HE V2: 'value' goes up to ~7900, so use travel / max travel instead
					{
						nuphy.buffer[sk] = (max_travel == 0) ? 0 : static_cast<uint8_t>(std::min<uint32_t>(255, static_cast<uint32_t>(travel) * 255 / max_travel));
					}
					else if (hid.product_id == 0x6120 || hid.product_id == 0xFEE0) // NuPhy Air75/60 HE
					{
						nuphy.buffer[sk] = static_cast<uint8_t>(static_cast<float>(value) / 1600.0f * 255.0);
					}
					else // Others
					{
						nuphy.buffer[sk] = static_cast<uint8_t>(static_cast<float>(value) / 800.0f * 255.0);
					}
				}
			}

			for (uint8_t i = 0; i != NUM_KEYS; ++i)
			{
				if (nuphy.buffer[i] != 0)
				{
					keys.emplace_back(ActiveKey{
						static_cast<Key>(i),
						false,
						0xff,
						0xff,
						static_cast<float>(nuphy.buffer[i]) / 255.0f
					});
				}
			}
		}

		return keys;
	}

	std::vector<ActiveKey> AnalogueKeyboard::getActiveKeysMadlions()
	{
		std::vector<ActiveKey> keys{};

#if SOUP_WINDOWS
		NamedMutex mtx("MadlionsMtx");
		mtx.lock();
#endif

#if SOUP_DIGITALKEYBOARD_AVAILABLE
		static DigitalKeyboard dkbd;
#if SOUP_WINDOWS
		static bool dkbd_okay = false;
#endif
		dkbd.update();
#endif

		const uint8_t num_cols = madlions.layout_size / static_cast<uint8_t>(5); // assume 5 rows

		uint8_t report[33];
		memset(report, 0, sizeof(report));
		report[1] = 0x02;
		report[2] = 0x96;
		report[3] = 0x1C;
		report[8] = 4; // Num keys (max. 4, even tho response could fit 5...)
		for (uint8_t offset = 0; offset < madlions.layout_size; offset += 4)
		{
			bool should_request_this_chunk = false;
			for (uint8_t i = 0; i != 4; ++i)
			{
				const auto sk = madlions.layout[offset + i];
				if (sk != KEY_NONE)
				{
					if (
#if SOUP_DIGITALKEYBOARD_AVAILABLE
						dkbd.keys[sk] ||
#endif
						madlions.buffer[sk] || (offset >> 4) == madlions.state
						)
					{
						should_request_this_chunk = true;
					}
				}
			}
			if (!should_request_this_chunk)
			{
				for (uint8_t i = 0; i != 4; ++i)
				{
					const auto sk = madlions.layout[offset + i];
					if (sk != KEY_NONE)
					{
						if (madlions.buffer[sk] != 0)
						{
							keys.emplace_back(ActiveKey{
								sk,
								true,
								static_cast<uint8_t>((offset + i) / num_cols),
								static_cast<uint8_t>((offset + i) % num_cols),
								static_cast<float>(madlions.buffer[sk]) / 255.0f
							});
						}
					}
				}
				continue;
			}

			report[7] = offset;
			hid.discardStaleReports();
			hid.sendReport(report, sizeof(report));
			
			const Buffer<>& resp =  hid.receiveReport();
			SOUP_IF_UNLIKELY (resp.empty())
			{
				disconnected = true;
			}
			else
			{
				MemoryRefReader r(resp);
				r.skip(7);

				for (uint8_t i = 0; i != 4; ++i)
				{
					SOUP_IF_UNLIKELY (offset + i >= madlions.layout_size)
					{
						break;
					}

					r.skip(3);
					uint16_t travel;
					r.u16_be(travel);
				
					const auto sk = madlions.layout[offset + i];
					if (sk != KEY_NONE)
					{
						const auto fvalue = static_cast<float>(travel) / 350.0f;
						madlions.buffer[sk] = static_cast<uint8_t>(fvalue * 255.0f);
						if (travel != 0)
						{
							keys.emplace_back(ActiveKey{
								sk,
								true,
								static_cast<uint8_t>((offset + i) / num_cols),
								static_cast<uint8_t>((offset + i) % num_cols),
								fvalue
							});

#if SOUP_WINDOWS && SOUP_DIGITALKEYBOARD_AVAILABLE
							if (!dkbd_okay && travel == 350)
							{
								if (dkbd.keys[madlions.layout[offset + i]])
								{
									dkbd_okay = true;
								}
								else
								{
									dkbd.deinit();
								}
							}
#endif
						}
					}
				}
			}
		}
		if (madlions.state++ == (madlions.layout_size >> 4))
		{
			madlions.state = 0;
		}

#if SOUP_WINDOWS
		mtx.unlock();
#endif

		return keys;
	}

	struct AulaKeyInfo
	{
		Key sk;
		uint8_t row;
		uint8_t col;
	};

	[[nodiscard]] static AulaKeyInfo aula_hero68he_pos_to_key(uint16_t pos) noexcept
	{
		switch (pos)
		{
		case 1:   return { KEY_ESCAPE, 0, 0 };
		case 15:  return { KEY_1, 0, 1 };
		case 16:  return { KEY_2, 0, 2 };
		case 17:  return { KEY_3, 0, 3 };
		case 18:  return { KEY_4, 0, 4 };
		case 19:  return { KEY_5, 0, 5 };
		case 20:  return { KEY_6, 0, 6 };
		case 21:  return { KEY_7, 0, 7 };
		case 22:  return { KEY_8, 0, 8 };
		case 23:  return { KEY_9, 0, 9 };
		case 24:  return { KEY_0, 0, 10 };
		case 25:  return { KEY_MINUS, 0, 11 };
		case 26:  return { KEY_EQUALS, 0, 12 };
		case 27:  return { KEY_BACKSPACE, 0, 13 };
		case 98:  return { KEY_INSERT, 0, 14 };

		case 28:  return { KEY_TAB, 1, 0 };
		case 29:  return { KEY_Q, 1, 1 };
		case 30:  return { KEY_W, 1, 2 };
		case 31:  return { KEY_E, 1, 3 };
		case 32:  return { KEY_R, 1, 4 };
		case 33:  return { KEY_T, 1, 5 };
		case 34:  return { KEY_Y, 1, 6 };
		case 35:  return { KEY_U, 1, 7 };
		case 36:  return { KEY_I, 1, 8 };
		case 37:  return { KEY_O, 1, 9 };
		case 38:  return { KEY_P, 1, 10 };
		case 39:  return { KEY_BRACKET_LEFT, 1, 11 };
		case 40:  return { KEY_BRACKET_RIGHT, 1, 12 };
		case 41:  return { KEY_BACKSLASH, 1, 13 };
		case 99:  return { KEY_DEL, 1, 14 };

		case 42:  return { KEY_CAPS_LOCK, 2, 0 };
		case 43:  return { KEY_A, 2, 1 };
		case 44:  return { KEY_S, 2, 2 };
		case 45:  return { KEY_D, 2, 3 };
		case 46:  return { KEY_F, 2, 4 };
		case 47:  return { KEY_G, 2, 5 };
		case 48:  return { KEY_H, 2, 6 };
		case 49:  return { KEY_J, 2, 7 };
		case 50:  return { KEY_K, 2, 8 };
		case 51:  return { KEY_L, 2, 9 };
		case 52:  return { KEY_SEMICOLON, 2, 10 };
		case 53:  return { KEY_QUOTE, 2, 11 };
		case 54:  return { KEY_ENTER, 2, 12 };
		case 102: return { KEY_PAGE_UP, 2, 13 };

		case 55:  return { KEY_LSHIFT, 3, 0 };
		case 56:  return { KEY_Z, 3, 1 };
		case 57:  return { KEY_X, 3, 2 };
		case 58:  return { KEY_C, 3, 3 };
		case 59:  return { KEY_V, 3, 4 };
		case 60:  return { KEY_B, 3, 5 };
		case 61:  return { KEY_N, 3, 6 };
		case 62:  return { KEY_M, 3, 7 };
		case 63:  return { KEY_COMMA, 3, 8 };
		case 64:  return { KEY_PERIOD, 3, 9 };
		case 65:  return { KEY_SLASH, 3, 10 };
		case 66:  return { KEY_RSHIFT, 3, 11 };
		case 74:  return { KEY_ARROW_UP, 3, 12 };
		case 103: return { KEY_PAGE_DOWN, 3, 13 };

		case 67:  return { KEY_LCTRL, 4, 0 };
		case 68:  return { KEY_LMETA, 4, 1 };
		case 69:  return { KEY_LALT, 4, 2 };
		case 70:  return { KEY_SPACE, 4, 3 };
		case 71:  return { KEY_RALT, 4, 4 };
		case 72:  return { KEY_FN, 4, 5 };
		case 73:  return { KEY_RCTRL, 4, 6 };
		case 76:  return { KEY_ARROW_LEFT, 4, 7 };
		case 75:  return { KEY_ARROW_DOWN, 4, 8 };
		case 77:  return { KEY_ARROW_RIGHT, 4, 9 };
		}
		return { KEY_NONE, 0xff, 0xff };
	}

	static void aulaSendPacket(const hwHid& hid, uint8_t cmd, uint8_t sub, const uint8_t* data = nullptr, uint8_t len = 0)
	{
		uint8_t buf[64]{};
		buf[0] = 9; // Report ID
		buf[1] = cmd;
		buf[2] = sub;
		buf[3] = 0;
		buf[4] = 1; // packet count
		buf[5] = 0; // packet index
		buf[6] = len;
		if (data && len > 0)
		{
			memcpy(&buf[7], data, len);
		}
		int sum = 9;
		for (int i = 0; i < 62; ++i)
		{
			sum += buf[1 + i];
		}
		buf[63] = static_cast<uint8_t>(255 - (sum % 256));
		hid.sendReport(buf, sizeof(buf));
	}

	[[nodiscard]] static Buffer<> aulaReceiveReport(hwHid& hid, uint8_t cmd, uint8_t sub)
	{
		uint8_t report_id = 0;
		Buffer<> report = hid.receiveReport(report_id);
		while (report_id != 9 || report.size() < 2 || report[0] != cmd || report[1] != sub)
		{
			SOUP_IF_UNLIKELY (report.empty())
			{
				return report;
			}
			report = hid.receiveReport(report_id);
		}
		return report;
	}

	AnalogueKeyboard::AnalogueKeyboard(AnalogueKeyboard&& other) noexcept
	{
		operator=(std::move(other));
	}

	AnalogueKeyboard& AnalogueKeyboard::operator=(AnalogueKeyboard&& other) noexcept
	{
		if (this != &other)
		{
			if (hid.isValid() && hid.vendor_id == 0x372e && aula.initialised && !disconnected)
			{
				for (int i = 0; i < 3; ++i)
				{
					aulaSendPacket(hid, 0x94, 0x04);
				}
			}
			name = std::move(other.name);
			hid = std::move(other.hid);
			has_ctx_key = other.has_ctx_key;
			disconnected = other.disconnected;
			memcpy(&aula, &other.aula, sizeof(aula));
			if (hid.vendor_id == 0x372e)
			{
				other.aula.initialised = false;
			}
			other.disconnected = true;
		}
		return *this;
	}

	AnalogueKeyboard::~AnalogueKeyboard()
	{
		if (hid.isValid() && hid.vendor_id == 0x372e && aula.initialised && !disconnected)
		{
			for (int i = 0; i < 3; ++i)
			{
				aulaSendPacket(hid, 0x94, 0x04);
			}
			aula.initialised = false;
		}
	}

	std::vector<ActiveKey> AnalogueKeyboard::getActiveKeysAula()
	{
		if (!aula.initialised)
		{
			static const uint16_t positions[] = {
				1,15,16,17,18,19,20,21,22,23,24,25,26,27,98,
				28,29,30,31,32,33,34,35,36,37,38,39,40,41,99,
				42,43,44,45,46,47,48,49,50,51,52,53,54,102,
				55,56,57,58,59,60,61,62,63,64,65,66,74,103,
				67,68,69,70,71,72,73,76,75,77
			};
			for (size_t i = 0; i < COUNT(positions); i += 9)
			{
				uint8_t data[18]{};
				uint8_t n = 0;
				for (size_t j = 0; j < 9 && i + j < COUNT(positions); ++j)
				{
					const uint16_t p = positions[i + j];
					data[n * 2] = static_cast<uint8_t>(p >> 8);
					data[n * 2 + 1] = static_cast<uint8_t>(p & 0xff);
					++n;
				}
				aulaSendPacket(hid, 0x94, 0x05, data, static_cast<uint8_t>(n * 2));
				const Buffer<> rng = aulaReceiveReport(hid, 0x94, 0x05);
				SOUP_IF_UNLIKELY (rng.empty())
				{
					disconnected = true;
					return {};
				}
				const uint8_t rlen = rng.size() > 5 ? rng[5] : 0;
				for (uint8_t o = 0; o + 6 <= rlen && 6 + o + 6 <= rng.size(); o += 6)
				{
					const uint16_t pos = (static_cast<uint16_t>(rng[6 + o]) << 8) | rng[7 + o];
					const uint16_t mx = (static_cast<uint16_t>(rng[8 + o]) << 8) | rng[9 + o];
					const uint16_t mn = (static_cast<uint16_t>(rng[10 + o]) << 8) | rng[11 + o];
					if (pos < 104)
					{
						aula.max[pos] = mx;
						aula.min[pos] = mn;
					}
				}
			}
			aulaSendPacket(hid, 0x94, 0x00);
			aula.last_keepalive = time::millis();
			aula.initialised = true;
		}
		else if (time::millisSince(aula.last_keepalive) >= 1000)
		{
			aulaSendPacket(hid, 0x94, 0x00);
			aula.last_keepalive = time::millis();
		}

		uint8_t report_id = 0;
		const Buffer<>& report = hid.receiveReport(report_id);
		SOUP_IF_UNLIKELY (report.empty())
		{
			disconnected = true;
			return {};
		}
		if (report_id == 9 && report.size() >= 6 && report[0] == 0x94 && report[1] == 0x02)
		{
			const uint8_t len = report[5];
			for (uint8_t o = 0; o + 6 <= len && 6 + o + 6 <= report.size(); o += 6)
			{
				const uint16_t pos = (static_cast<uint16_t>(report[6 + o]) << 8) | report[7 + o];
				const uint16_t raw = (static_cast<uint16_t>(report[8 + o]) << 8) | report[9 + o];
				const uint16_t cur = raw & 0x7FFF;
				const uint16_t mn_live = (static_cast<uint16_t>(report[10 + o]) << 8) | report[11 + o];
				if (pos < 104)
				{
					if (mn_live != 0 && (aula.min[pos] == 0 || mn_live < aula.min[pos]))
					{
						aula.min[pos] = mn_live;
					}
					const auto info = aula_hero68he_pos_to_key(pos);
					if (info.sk != KEY_NONE && aula.max[pos] > aula.min[pos])
					{
						float depth = static_cast<float>(aula.max[pos] - cur) / static_cast<float>(aula.max[pos] - aula.min[pos]);
						if (depth < 0.0f) depth = 0.0f;
						if (depth > 1.0f) depth = 1.0f;
						aula.buffer[info.sk] = depth;
					}
				}
			}
		}

		std::vector<ActiveKey> keys{};
		for (uint16_t pos = 0; pos < 104; ++pos)
		{
			const auto info = aula_hero68he_pos_to_key(pos);
			if (info.sk != KEY_NONE && aula.buffer[info.sk] > 0.0f)
			{
				keys.emplace_back(ActiveKey{ info.sk, true, info.row, info.col, aula.buffer[info.sk] });
			}
		}
		return keys;
	}

	uint8_t AnalogueKeyboard::ActiveKey::getHidScancode() const noexcept
	{
		return soup_key_to_hid_scancode(sk);
	}
}
