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

//reader functions (get settings from mouse)

void mouse_m612::_i_session( bool start ){
	uint8_t packet[16] = { 0x02, 0xf5, (uint8_t)(start ? 0x00 : 0x01) };
	libusb_control_transfer( _i_handle, 0x21, 0x09, 0x0302, 0x0002, packet, 16, 1000 );
}

void mouse_m612::_i_read_memory( uint16_t address, uint8_t length, uint8_t* data ){
	
	uint8_t request[64] = { 0x03, 0xf2, (uint8_t)(address & 0xff), (uint8_t)(address >> 8), length };
	uint8_t response[64] = { 0 };
	
	int sent = libusb_control_transfer( _i_handle, 0x21, 0x09, 0x0303, 0x0002, request, 64, 1000 );
	int received = libusb_control_transfer( _i_handle, 0xa1, 0x01, 0x0303, 0x0002, response, 64, 1000 );
	
	if( length > 56 || sent != 64 || received < 8 + length || response[4] != length ){
		_i_session( false );
		throw std::string( "Couldn't read from the mouse." );
	}
	
	std::copy( response + 8, response + 8 + length, data );
}

int mouse_m612::dump_settings( std::ostream& output ){
	
	_i_session( true );
	
	output << std::hex << std::setfill('0');
	for( int address = 0; address < _c_addr_end; address += 16 ){
		
		uint8_t data[16];
		int length = std::min( 16, _c_addr_end - address );
		_i_read_memory( address, length, data );
		
		output << std::setw(4) << address << ":";
		for( int i = 0; i < length; i++ )
			output << " " << std::setw(2) << (int)data[i];
		output << "\n";
	}
	output << std::dec << std::setfill(' ');
	
	_i_session( false );
	return 0;
}

int mouse_m612::read_and_print_settings( std::ostream& output ){
	
	// use a copy to not alter the settings of this object
	mouse_m612 mouse( *this );
	mouse.read_settings();
	
	output << "# Configuration created with mouse_m908 -R.\n";
	output << "# This configuration can be send to the mouse with mouse_m908 -c.\n";
	
	return mouse.print_settings( output );
}

int mouse_m612::read_settings(){
	
	uint8_t data[56];
	
	_i_session( true );
	
	// active profile
	_i_read_memory( _c_addr_profile, 1, data );
	if( data[0] < 5 )
		_s_profile = (rd_profile)data[0];
	
	// scrollspeed
	_i_read_memory( _c_addr_scrollspeed, 10, data );
	for( int i = 0; i < 5; i++ )
		_s_scrollspeeds[i] = data[2*i];
	
	// usb report rate
	_i_read_memory( _c_addr_report_rate, 10, data );
	for( int i = 0; i < 5; i++ ){
		if( _c_report_rate_values.find(data[2*i]) != _c_report_rate_values.end() )
			_s_report_rates[i] = _c_report_rate_values.at(data[2*i]);
	}
	
	for( int i = 0; i < 5; i++ ){
		
		// leds
		_i_read_memory( _c_addr_led + 8*i, 7, data );
		_s_colors[i] = { data[0], data[1], data[2] };
		_s_lightmodes[i] = { data[3], data[5] };
		_s_speed_levels[i] = data[4];
		_s_brightness_levels[i] = data[6];
		
		// dpi
		_i_read_memory( _c_addr_profiles[i] + 2, 32, data );
		if( data[0] < 5 )
			_s_dpi_active[i] = data[0];
		for( int j = 0; j < 5; j++ ){
			uint8_t* level = data + 2 + 6*j;
			_s_dpi_enabled[i][j] = level[0];
			_s_dpi_levels[i][j] = { level[1], level[2], level[3], level[4] };
		}
		
		// button mapping
		for( int j = 0; j < 20; j++ )
			_i_read_memory( _c_addr_profiles[i] + _c_button_offsets[j], 4, _s_keymap_data[i][j].data() );
	}
	
	// macros
	for( int i = 0; i < _c_macro_count; i++ ){
		for( int j = 0; j < _c_macro_size; j += 50 )
			_i_read_memory( _c_addr_macros + i*_c_macro_size + j, 50, _s_macro_data[i].data() + 8 + j );
	}
	
	_i_session( false );
	return 0;
}
