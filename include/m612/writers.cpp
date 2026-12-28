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

//writer functions (apply changes to mouse)

int mouse_m612::write_profile(){
	
	uint8_t packets[6][16] = {
		{0x02, 0xf3, _c_addr_profile & 0xff, _c_addr_profile >> 8, 0x02, 0x00, 0x00, 0x00, (uint8_t)_s_profile},
		{0x02, 0xf1, 0x02, 0x01},
		{0x02, 0xf1, 0x02, 0x08},
		{0x02, 0xf1, 0x02, 0x04},
		{0x02, 0xf1, 0x02, 0x02},
		{0x02, 0xf1, 0x02, 0x08}
	};
	
	//send data
	for( auto& packet : packets ){
		if( libusb_control_transfer( _i_handle, 0x21, 0x09, 0x0302, 0x0002, packet, 16, 1000 ) != 16 )
			throw std::string( "Couldn't write to the mouse." );
	}
	
	return 0;
}

std::vector< std::vector<uint8_t> > mouse_m612::_i_settings_packets(){
	
	std::vector< std::vector<uint8_t> > packets;
	
	// write data to an address
	auto write = [&]( uint16_t address, std::vector<uint8_t> data ){
		// larger packets start with 0x03
		bool large = data.size() > 8;
		std::vector<uint8_t> packet = { (uint8_t)(large ? 0x03 : 0x02), 0xf3,
			(uint8_t)(address & 0xff), (uint8_t)(address >> 8), (uint8_t)data.size(), 0x00, 0x00, 0x00 };
		packet.insert( packet.end(), data.begin(), data.end() );
		packet.resize( large ? 64 : 16, 0x00 );
		packets.push_back( packet );
	};
	
	// apply the written settings
	auto apply = [&]( uint8_t what ){
		std::vector<uint8_t> packet = { 0x02, 0xf1, 0x02, what };
		packet.resize( 16, 0x00 );
		packets.push_back( packet );
	};
	
	// leds
	for( int i = 0; i < 5; i++ ){
		write( _c_addr_led + 8*i, { _s_colors[i][0], _s_colors[i][1], _s_colors[i][2],
			_s_lightmodes[i][0], _s_speed_levels[i], _s_lightmodes[i][1] } );
		write( _c_addr_led + 8*i + 6, { _s_brightness_levels[i] } );
	}
	
	// usb report rate
	std::array<uint8_t, 5> rates;
	for( int i = 0; i < 5; i++ )
		rates[i] = _i_encode_report_rate( _s_report_rates[i] );
	write( _c_addr_report_rate, { rates[0], 0x00, rates[1], 0x00, rates[2], 0x00 } );
	write( _c_addr_report_rate + 6, { rates[3], 0x00, rates[4], 0x00 } );
	
	// scrollspeed
	std::vector<uint8_t> scrollspeeds;
	for( auto scrollspeed : _s_scrollspeeds ){
		scrollspeeds.push_back( scrollspeed );
		scrollspeeds.push_back( 0x00 );
	}
	write( _c_addr_scrollspeed, scrollspeeds );
	
	// active dpi level
	for( int i = 0; i < 5; i++ ){
		// the active level has to be enabled
		uint8_t active = _s_dpi_active[i];
		while( !_s_dpi_enabled[i][active] )
			active = (active + 1) % 5;
		write( _c_addr_profiles[i] + 2, { active } );
	}
	apply( 0x02 );
	apply( 0x10 );
	
	// dpi, the x and y axis are independent
	for( int i = 0; i < 5; i++ ){
		for( int j = 0; j < 5; j++ ){
			auto& dpi = _s_dpi_levels[i][j];
			write( _c_addr_profiles[i] + 4 + 6*j, { _s_dpi_enabled[i][j], dpi[0], dpi[1], dpi[2], dpi[3], 0x00 } );
		}
	}
	apply( 0x10 );
	
	// active profile
	write( _c_addr_profile, { (uint8_t)_s_profile, 0x00 } );
	apply( 0x01 );
	
	// button mapping
	for( int i = 0; i < 5; i++ ){
		for( int j = 0; j < 20; j++ ){
			auto& key = _s_keymap_data[i][j];
			write( _c_addr_profiles[i] + _c_button_offsets[j], { key[0], key[1], key[2], key[3] } );
		}
	}
	apply( 0x04 );
	apply( 0x01 );
	apply( 0x02 );
	apply( 0x08 );
	
	return packets;
}

int mouse_m612::write_settings(){
	
	_i_session( true );
	
	for( auto& packet : _i_settings_packets() ){
		if( libusb_control_transfer( _i_handle, 0x21, 0x09, 0x0302, 0x0002, packet.data(), packet.size(), 1000 ) != (int)packet.size() ){
			_i_session( false );
			throw std::string( "Couldn't write to the mouse." );
		}
	}
	
	_i_session( false );
	return 0;
}

int mouse_m612::write_macro( int macro_number ){
	
	// Check if macro_number is valid, this is important because writing
	// to a higher slot would overwrite memory that doesn't contain settings.
	if( macro_number < 1 || macro_number > _c_macro_count )
		return 1;
	
	_i_session( true );
	int size = _s_macro_data[macro_number-1].size();
	int written = libusb_control_transfer( _i_handle, 0x21, 0x09, 0x0302, 0x0002, _s_macro_data[macro_number-1].data(), size, 1000 );
	_i_session( false );
	
	if( written != size )
		throw std::string( "Couldn't write to the mouse." );
	
	return 0;
}
