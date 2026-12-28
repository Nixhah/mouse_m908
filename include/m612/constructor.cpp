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

#include "../rd_mouse.h"

// Constructor, set the default settings (these are the values found on the mouse)
mouse_m612::mouse_m612(){
	
	_s_profile = profile_1;
	_s_scrollspeeds.fill( 0x01 );
	_s_lightmodes = {{ {0x05, 0x01}, {0x02, 0x03}, {0x02, 0x01}, {0x04, 0x01}, {0x01, 0x01} }};
	_s_colors.fill( {0xff, 0x00, 0x00} );
	_s_brightness_levels.fill( 0x03 );
	_s_speed_levels = { 0x08, 0x08, 0x08, 0x08, 0x05 };
	_s_report_rates.fill( r_500Hz );
	
	// dpi: 500, 1000, 2000, 3000, 4000
	_s_dpi_active = { 1, 1, 2, 3, 4 };
	_s_dpi_enabled.fill( {true, true, true, true, true} );
	_s_dpi_levels.fill( {{ {0x0e, 0x00, 0x0e, 0x00}, {0x1b, 0x00, 0x1b, 0x00}, {0x35, 0x00, 0x35, 0x00},
		{0x4f, 0x00, 0x4f, 0x00}, {0x6a, 0x00, 0x6a, 0x00} }} );
	
	// button mapping
	_s_keymap_data.fill( _c_default_keymap );
	
	// macros, stored as a complete usb data packet, the actions start at byte 8
	for( int i = 0; i < _c_macro_count; i++ ){
		uint16_t address = _c_addr_macros + i * _c_macro_size;
		_s_macro_data[i].fill( 0x00 );
		_s_macro_data[i][0] = 0x04;
		_s_macro_data[i][1] = 0xf3;
		_s_macro_data[i][2] = address & 0xff;
		_s_macro_data[i][3] = address >> 8;
		_s_macro_data[i][4] = _c_macro_size;
	}
}
