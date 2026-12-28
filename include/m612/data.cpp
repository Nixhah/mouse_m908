/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 * 
 */

/*
 * This file contains internal constants and lookup tables
 *
 * Memory map of the M612, obtained by reading the memory of the mouse (little endian):
 * 0x0020         scrollspeed, 5 * 2 bytes
 * 0x002c         active profile
 * 0x0032         usb report rate, 5 * 2 bytes
 * 0x0040         profile 1 (0x0100, 0x01b0, 0x0260, 0x0310 for the profiles 2-5)
 *   + 0x02       active dpi level
 *   + 0x04       dpi levels, 6 bytes each: enabled, x low, x high, y low, y high, 0
 *   + 0x42       button mapping, 4 bytes each
 * 0x0449         leds, 8 bytes per profile: r, g, b, mode, speed, mode (2nd byte), brightness, unknown
 * 0x0478         macros, 200 bytes each
 * 0x0a00         end of the settings, the mouse answers requests for higher addresses with a stall.
 *                The memory starting at 0x0e00 appears to contain the firmware.
 *                Therefore only 7 of the 15 macro slots found on similar mice are usable,
 *                the higher slots must not be written to.
 */

#include "../rd_mouse.h"

const std::string mouse_m612::_c_name = "612";

// usb device vars
const uint16_t mouse_m612::_c_mouse_vid = 0x04d9;
const uint16_t mouse_m612::_c_mouse_pid = 0xfc61;

// Names of the physical buttons
std::map< int, std::string > mouse_m612::_c_button_names = {
	{ 0, "button_left" },
	{ 1, "button_right" },
	{ 2, "button_middle" },
	{ 3, "button_fire" },
	{ 4, "button_forward" },
	{ 5, "button_backward" },
	{ 6, "button_dpi_up" },
	{ 7, "button_dpi_down" },
	{ 8, "button_extra" }, // default mapping is 0x9b080000, function unknown
	{ 9, "button_profile" },
	{ 10, "scroll_up" },
	{ 11, "scroll_down" } };

// The second byte is 1 or 3 for the modes other than 1, it is always 0 on other mice.
// 0x0101, 0x0201, 0x0203, 0x0401 and 0x0501 are used by the default settings,
// the remaining values are derived from the other mice.
std::map< std::array<uint8_t, 2>, rd_mouse::rd_lightmode > mouse_m612::_c_lightmode_values = {
	{ {0x00, 0x00}, rd_mouse::lightmode_off },
	{ {0x01, 0x01}, rd_mouse::lightmode_breathing_rainbow },
	{ {0x01, 0x02}, rd_mouse::lightmode_static },
	{ {0x01, 0x04}, rd_mouse::lightmode_breathing },
	{ {0x01, 0x08}, rd_mouse::lightmode_rainbow },
	{ {0x01, 0x10}, rd_mouse::lightmode_flashing },
	{ {0x02, 0x01}, rd_mouse::lightmode_wave },
	{ {0x02, 0x03}, rd_mouse::lightmode_wave_2 },
	{ {0x03, 0x01}, rd_mouse::lightmode_reactive_button },
	{ {0x04, 0x01}, rd_mouse::lightmode_random },
	{ {0x05, 0x01}, rd_mouse::lightmode_mode_5 },
	{ {0x06, 0x01}, rd_mouse::lightmode_alternating },
	{ {0x07, 0x01}, rd_mouse::lightmode_reactive }
};

std::map< rd_mouse::rd_lightmode, std::string > mouse_m612::_c_lightmode_strings = {
	{ rd_mouse::lightmode_off, "off" },
	{ rd_mouse::lightmode_breathing, "breathing" },
	{ rd_mouse::lightmode_rainbow, "rainbow" },
	{ rd_mouse::lightmode_static, "static" },
	{ rd_mouse::lightmode_wave, "wave" },
	{ rd_mouse::lightmode_wave_2, "wave_2" },
	{ rd_mouse::lightmode_mode_5, "mode_5" },
	{ rd_mouse::lightmode_alternating, "alternating" },
	{ rd_mouse::lightmode_reactive, "reactive" },
	{ rd_mouse::lightmode_flashing, "flashing" },
	{ rd_mouse::lightmode_breathing_rainbow, "breathing_rainbow" },
	{ rd_mouse::lightmode_reactive_button, "reactive_button" },
	{ rd_mouse::lightmode_random, "random" }
};

const std::array<uint16_t, 5> mouse_m612::_c_addr_profiles = { 0x0040, 0x0100, 0x01b0, 0x0260, 0x0310 };

// the last two offsets are not contiguous
const std::array<uint8_t, 20> mouse_m612::_c_button_offsets = {
	0x42, 0x46, 0x4a, 0x4e, 0x52, 0x56, 0x5a, 0x5e, 0x62, 0x66,
	0x6a, 0x6e, 0x72, 0x76, 0x7a, 0x7e, 0x82, 0x86, 0x9a, 0x9e };

const std::array<std::array<uint8_t, 4>, 20> mouse_m612::_c_default_keymap = {{
	{0x81, 0x00, 0x00, 0x00},
	{0x82, 0x00, 0x00, 0x00},
	{0x83, 0x00, 0x00, 0x00},
	{0x99, 0x81, 0x03, 0x00},
	{0x85, 0x00, 0x00, 0x00},
	{0x84, 0x00, 0x00, 0x00},
	{0x8a, 0x00, 0x00, 0x00},
	{0x89, 0x00, 0x00, 0x00},
	{0x9b, 0x08, 0x00, 0x00},
	{0x8d, 0x00, 0x00, 0x00},
	{0x8b, 0x00, 0x00, 0x00},
	{0x8c, 0x00, 0x00, 0x00},
	// not connected to a button
	{0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x00, 0x00},
	{0xff, 0xff, 0xff, 0xff},
	{0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x00, 0x00}
}};
