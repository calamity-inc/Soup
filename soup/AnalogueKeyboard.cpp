#include "AnalogueKeyboard.hpp"

#include <algorithm> // binary_search, find
#include <cstring> // memset

#include "DigitalKeyboard.hpp"
#include "HidScancode.hpp"
#include "macros.hpp" // COUNT
#include "MemoryRefReader.hpp"
#include "NamedMutex.hpp"
#include "os.hpp"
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

	// VID:PID pairs used by ROYUAN gen2 magnetic boards, from sharkfin's registry (https://github.com/dniminenn/sharkfin). Most are shared with other boards, so the device id decides.
	static const uint32_t royuan_magnetic_vid_pids[] = {
		0x046A012D, 0x046A0141, 0x0DB032C0, 0x0DB0EBBE, 0x14A5C046, 0x2EA82124, 0x31515025, 0x31515029,
		0x3151502C, 0x3151502D, 0x3151502E, 0x3151502F, 0x31515030, 0x31515054, 0x31515056, 0x31519016,
		0x3299273F, 0x331A3010, 0x374AA213, 0x374AA216, 0x374AA219, 0x374AA225, 0x374AA228, 0x374AA232,
		0x374AA233, 0x374AA236, 0x374AA264, 0x379A1803, 0x379A1809, 0x38A90000, 0x38A90006, 0x38A90015,
		0x38A99016, 0x38EE0001, 0x38EE0009, 0x38EE0016, 0x38EE0040, 0x391D2001, 0x391D200D, 0x391D200F,
		0x391D2017, 0x398403E8, 0x398403E9, 0x398403EA, 0x39A89016, 0x39AB9016, 0x54ABD022,
	};

	// Device ids (as answered to 0x8F) of ROYUAN gen2 boards with magnetic switches, sorted.
	static const uint16_t royuan_magnetic_ids[] = {
		2114, 2116, 2220, 2227, 2234, 2246, 2247, 2255, 2268, 2270, 2278, 2279, 2281, 2299, 2301, 2303,
		2304, 2305, 2306, 2307, 2308, 2310, 2311, 2314, 2320, 2326, 2328, 2330, 2334, 2335, 2336, 2338,
		2343, 2344, 2348, 2352, 2356, 2368, 2370, 2371, 2376, 2381, 2384, 2386, 2387, 2398, 2406, 2410,
		2421, 2425, 2426, 2436, 2445, 2446, 2447, 2450, 2453, 2454, 2464, 2465, 2472, 2485, 2494, 2496,
		2499, 2501, 2505, 2507, 2510, 2515, 2518, 2520, 2527, 2534, 2535, 2536, 2546, 2552, 2554, 2555,
		2560, 2563, 2572, 2574, 2576, 2578, 2581, 2585, 2586, 2589, 2590, 2592, 2593, 2594, 2599, 2600,
		2601, 2605, 2608, 2609, 2611, 2618, 2619, 2621, 2622, 2624, 2626, 2628, 2629, 2633, 2634, 2637,
		2638, 2642, 2648, 2650, 2651, 2652, 2653, 2660, 2664, 2669, 2670, 2671, 2674, 2677, 2679, 2680,
		2681, 2683, 2690, 2699, 2703, 2704, 2708, 2709, 2710, 2711, 2712, 2721, 2723, 2729, 2731, 2737,
		2740, 2743, 2744, 2746, 2749, 2752, 2755, 2756, 2757, 2761, 2762, 2763, 2764, 2766, 2769, 2770,
		2772, 2773, 2775, 2776, 2780, 2781, 2782, 2785, 2788, 2789, 2790, 2791, 2792, 2793, 2795, 2796,
		2797, 2798, 2799, 2800, 2802, 2806, 2807, 2808, 2810, 2811, 2816, 2819, 2828, 2829, 2831, 2832,
		2833, 2834, 2835, 2836, 2839, 2844, 2845, 2848, 2852, 2853, 2856, 2857, 2858, 2859, 2865, 2866,
		2869, 2870, 2871, 2872, 2874, 2875, 2876, 2879, 2881, 2883, 2885, 2886, 2887, 2892, 2893, 2897,
		2899, 2901, 2902, 2903, 2904, 2905, 2906, 2912, 2916, 2917, 2918, 2919, 2920, 2921, 2924, 2928,
		2929, 2930, 2932, 2935, 2938, 2939, 2942, 2949, 2955, 2957, 2959, 2960, 2964, 2966, 2967, 2968,
		2969, 2972, 2973, 2976, 2978, 2980, 2981, 2982, 2986, 2988, 2991, 2996, 2998, 2999, 3002, 3003,
		3005, 3007, 3011, 3012, 3017, 3025, 3026, 3032, 3033, 3035, 3036, 3037, 3038, 3040, 3043, 3044,
		3052, 3054, 3055, 3063, 3064, 3065, 3066, 3067, 3068, 3069, 3070, 3075, 3076, 3078, 3079, 3086,
		3087, 3088, 3089, 3091, 3096, 3098, 3099, 3100, 3105, 3106, 3108, 3111, 3112, 3113, 3114, 3115,
		3122, 3123, 3125, 3126, 3129, 3131, 3137, 3138, 3140, 3144, 3145, 3146, 3151, 3155, 3157, 3159,
		3162, 3163, 3166, 3167, 3171, 3187, 3189, 3193, 3194, 3195, 3196, 3200, 3203, 3204, 3215, 3218,
		3219, 3221, 3225, 3226, 3236, 3237, 3242, 3243, 3244, 3246, 3248, 3250, 3257, 3264, 3267, 3269,
		3270, 3271, 3273, 3275, 3277, 3278, 3284, 3288, 3289, 3290, 3291, 3292, 3294, 3299, 3300, 3302,
		3316, 3321, 3322, 3332, 3333, 3334, 3335, 3336, 3340, 3341, 3342, 3343, 3344, 3345, 3350, 3355,
		3356, 3357, 3359, 3362, 3365, 3366, 3367, 3371, 3376, 3378, 3379, 3380, 3383, 3386, 3388, 3389,
		3390, 3391, 3397, 3401, 3402, 3403, 3404, 3409, 3414, 3417, 3421, 3424, 3425, 3427, 3429, 3431,
		3436, 3437, 3439, 3449, 3459, 3460, 3463, 3464, 3465, 3466, 3467, 3468, 3473, 3474, 3475, 3481,
		3486, 3487, 3496, 3503, 3508, 3512, 3513, 3518, 3520, 3524, 3530, 3531, 3536, 3537, 3539, 3542,
		3547, 3556, 3566, 3567, 3570, 3576, 3578, 3587, 3588, 3590, 3591, 3595, 3598, 3605, 3606, 3607,
		3609, 3611, 3613, 3627, 3628, 3629, 3640, 3643, 3650, 3662, 3663, 3664, 3669, 3670, 3675, 3676,
		3677, 3678, 3679, 3680, 3682, 3683, 3691, 3692, 3693, 3694, 3697, 3701, 3703, 3705, 3708, 3711,
		3714, 3719, 3722, 3725, 3727, 3728, 3733, 3734, 3735, 3736, 3737, 3738, 3742, 3743, 3746, 3748,
		3754, 3755, 3756, 3757, 3759, 3760, 3771, 3773, 3779, 3782, 3785, 3791, 3793, 3795, 3796, 3798,
		3799, 3800, 3801, 3802, 3804, 3805, 3809, 3812, 3813, 3814, 3815, 3817, 3820, 3823, 3827, 3833,
		3834, 3838, 3842, 3845, 3848, 3851, 3853, 3856, 3867, 3869, 3871, 3872, 3878, 3883, 3884, 3885,
		3886, 3900, 3901, 3902, 3903, 3905, 3906, 3909, 3910, 3911, 3924, 3931, 3932, 3933, 3934, 3935,
		3939, 3940, 3947, 3948, 3949, 3950, 3951, 3953, 3956, 3957, 3964, 3965, 3968, 3970, 3973, 3982,
		3984, 3986, 3988, 3989, 3996, 4002, 4004, 4006, 4008, 4022, 4030, 4031, 4035, 4048, 4049, 4051,
		4060, 4068, 4070, 4071, 4079, 4086, 4088, 4089, 4095, 4096, 4102, 4106, 4108, 4110, 4111, 4113,
		4117, 4121, 4122, 4123, 4125, 4129, 4132, 4133, 4134, 4136, 4137, 4138, 4139, 4144, 4145, 4151,
		4157, 4158, 4161, 4166, 4176, 4177, 4180, 4190, 4192, 4194, 4195, 4204, 4207, 4208, 4211, 4212,
		4214, 4217, 4223, 4226, 4227, 4230, 4231, 4239, 4242, 4254, 4257, 4258, 4263, 4264, 4271, 4272,
		4290, 4294, 4295, 4297, 4298, 4310, 4312, 4314, 4323, 4327, 4328, 4332, 4335, 4341, 4343, 4356,
		4367, 4370, 4372, 4373, 4383, 4396, 4414, 4421, 4422, 4436, 4442, 4456, 4460,
	};


	// ROYUAN boards (MonsGeek, Akko, Epomaker, Womier, ...): settings are 64-byte feature reports on report id 0 of a 0xFFFF collection.
	// Gen2 firmware with magnetic switches streams live travel after 0x1B 01, as input reports [05 1B lo hi slot] on a 0xFFFF:0x0001 collection.
	// The stream flag is kept in RAM and the reports go to the USB endpoint only, so this works over cable but not via the 2.4 GHz receiver.
	// Protocol: https://github.com/dniminenn/sharkfin/blob/main/docs/PROTOCOL.md
	[[nodiscard]] static bool isRoyuanMagnetic(const hwHid& hid) noexcept
	{
		const uint32_t vid_pid = (static_cast<uint32_t>(hid.vendor_id) << 16) | hid.product_id;
		return std::find(std::begin(royuan_magnetic_vid_pids), std::end(royuan_magnetic_vid_pids), vid_pid) != std::end(royuan_magnetic_vid_pids);
	}

	[[nodiscard]] static bool isRoyuanTravelInterface(const hwHid& hid) noexcept
	{
#if SOUP_LINUX
		// hidraw is per interface and its usage page is that of the first collection
		return hid.hasReportId(5) && hid.input_report_byte_length > 1;
#else
		return hid.usage_page == 0xFFFF && hid.usage == 0x0001 && hid.input_report_byte_length > 1;
#endif
	}

	[[nodiscard]] static bool isRoyuanSettingsInterface(const hwHid& hid) noexcept
	{
		return hid.usage_page == 0xFFFF
			&& (hid.usage == 0x0001 || hid.usage == 0x0002)
			&& hid.feature_report_byte_length >= 64
			;
	}

	static bool royuanSend(const hwHid& hid, uint8_t opcode, std::initializer_list<uint8_t> payload) noexcept
	{
		uint8_t data[1 + 64]{}; // report id 0, then the packet
		data[1] = opcode;
		uint8_t i = 2;
		for (const auto b : payload)
		{
			data[i++] = b;
		}
		uint32_t sum = 0;
		for (uint8_t j = 1; j != 8; ++j)
		{
			sum += data[j];
		}
		data[8] = static_cast<uint8_t>(0xFF - (sum & 0xFF));
		Buffer buf;
		buf.append(data, sizeof(data));
		const bool ok = hid.sendFeatureReport(std::move(buf));
		os::sleep(12); // the firmware stalls its control endpoint on faster writes
		return ok;
	}

	[[nodiscard]] static Buffer<> royuanRead(const hwHid& hid)
	{
		Buffer buf;
		buf.push_back(0);
		hid.receiveFeatureReport(buf);
		if (buf.size() == 1 + 64 && buf[0] == 0)
		{
			buf.erase(0, 1);
		}
		return buf;
	}

	[[nodiscard]] static Buffer<> royuanRoundtrip(const hwHid& hid, uint8_t opcode, std::initializer_list<uint8_t> payload)
	{
		if (royuanSend(hid, opcode, payload))
		{
			for (unsigned int attempt = 1; attempt <= 5; ++attempt)
			{
				os::sleep(10 * attempt);
				auto reply = royuanRead(hid);
				if (reply.size() >= 9 && reply[0] == opcode)
				{
					return reply;
				}
			}
		}
		return {};
	}

	// Identifies the board on its settings interface and starts the travel stream. Nothing is written unless the board is a known magnetic gen2 board.
	[[nodiscard]] static bool royuanInit(AnalogueKeyboard& kbd, const hwHid& settings)
	{
		const auto ident = royuanRoundtrip(settings, 0x8F, {});
		if (ident.empty())
		{
			return false;
		}
		const uint32_t id = ident[1] | (ident[2] << 8) | (ident[3] << 16) | (static_cast<uint32_t>(ident[4]) << 24);
		if (id > 0xFFFF || !std::binary_search(std::begin(royuan_magnetic_ids), std::end(royuan_magnetic_ids), static_cast<uint16_t>(id)))
		{
			return false;
		}

		// One travel count is 0.1 mm below firmware 3.00, 0.01 mm from 3.00, 0.005 mm from 5.00.
		const uint16_t revision = ident[7] | (ident[8] << 8);
		kbd.royuan.mm_per_count = (revision >= 0x0500 ? 0.005f : (revision != 0 && revision < 0x0300) ? 0.1f : 0.01f);
		kbd.royuan.max_count = 0;

		// Slots are matrix positions, so take the keys from the base layer of the active profile. [00 00 usage 00] is a plain key.
		uint8_t profile = 0;
		if (const auto reply = royuanRoundtrip(settings, 0x84, {}); !reply.empty() && reply[1] < 8)
		{
			profile = reply[1];
		}
		for (uint8_t page = 0; page != 8; ++page)
		{
			royuanSend(settings, 0x8A, { profile, 0xFF, page, 0 });
			os::sleep(10);
			const auto data = royuanRead(settings);
			for (uint8_t i = 0; i != 16; ++i)
			{
				const uint8_t slot = page * 16 + i;
				kbd.royuan.layout[slot] = KEY_NONE;
				if (data.size() >= (i + 1) * 4u
					&& data[i * 4] == 0 && data[i * 4 + 1] == 0 && data[i * 4 + 3] == 0
					)
				{
					kbd.royuan.layout[slot] = hid_scancode_to_soup_key(data[i * 4 + 2]);
				}
			}
		}

		return royuanSend(settings, 0x1B, { 1 });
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

		// ROYUAN
		if (isRoyuanMagnetic(hid) && isRoyuanTravelInterface(hid))
		{
			return hid.getProductName();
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
			SOUP_IF_UNLIKELY (!hid.isValid())
			{
				continue; // already taken
			}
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
					else if (isRoyuanMagnetic(kbd.hid))
					{
						memset(kbd.royuan.layout, KEY_NONE, sizeof(kbd.royuan.layout));
						memset(kbd.royuan.buffer, 0, sizeof(kbd.royuan.buffer));
						bool ok = false;
						if (kbd.hid.havePermission())
						{
							for (auto& other : devices)
							{
								if (other.isValid()
									&& other.vendor_id == kbd.hid.vendor_id
									&& other.product_id == kbd.hid.product_id
									&& isRoyuanSettingsInterface(other)
									&& other.havePermission()
									&& other.isSamePhysicalDeviceAs(kbd.hid)
									)
								{
									ok = royuanInit(kbd, other);
									break;
								}
							}
							if (!ok && isRoyuanSettingsInterface(kbd.hid))
							{
								ok = royuanInit(kbd, kbd.hid);
							}
						}
						if (!ok && kbd.hid.havePermission())
						{
							res.pop_back();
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
			|| hid.usage_page == 0xFF60 // Keychron, Madlions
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
		else if (isRoyuanMagnetic(hid))
		{
			return getActiveKeysRoyuan();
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

	std::vector<ActiveKey> AnalogueKeyboard::getActiveKeysRoyuan()
	{
		std::vector<ActiveKey> keys{};

		const Buffer<>& report = hid.receiveReportWithReportId();
		SOUP_IF_UNLIKELY (report.empty())
		{
			disconnected = true;
		}
		else
		{
			// A report is sent while a key moves past ~15 counts and once more with 0 on release. A key held still sends nothing.
			if (report.size() >= 5 && report[0] == 5 && report[1] == 0x1B)
			{
				const uint16_t count = report[2] | (report[3] << 8);
				const uint8_t slot = report[4];
				if (slot < 128)
				{
					const auto sk = royuan.layout[slot];
					if (sk != KEY_NONE)
					{
						// Full travel differs by switch (about 4.05 mm on the TK75HE-V2), so scale to the deepest press seen, at least 3.5 mm.
						royuan.max_count = (std::max)(royuan.max_count, count);
						const float full = (std::max)(3.5f, royuan.max_count * royuan.mm_per_count);
						royuan.buffer[sk] = static_cast<uint8_t>(std::min(1.0f, count * royuan.mm_per_count / full) * 255.0f);
					}
				}
			}

			for (uint8_t i = 0; i != NUM_KEYS; ++i)
			{
				if (royuan.buffer[i] != 0)
				{
					keys.emplace_back(ActiveKey{
						static_cast<Key>(i),
						false,
						0xff,
						0xff,
						static_cast<float>(royuan.buffer[i]) / 255.0f
					});
				}
			}
		}

		return keys;
	}

	uint8_t AnalogueKeyboard::ActiveKey::getHidScancode() const noexcept
	{
		return soup_key_to_hid_scancode(sk);
	}
}
