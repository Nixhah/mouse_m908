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

//helper functions

//init libusb and open mouse
int mouse_m612::open_mouse(){
	return _i_open_mouse( _c_mouse_vid, _c_mouse_pid );
}

// init libusb and open mouse by bus and device
int mouse_m612::open_mouse_bus_device( uint8_t bus, uint8_t device ){
	return _i_open_mouse_bus_device( bus, device );
}

//close mouse
int mouse_m612::close_mouse(){
	return _i_close_mouse();
}

// print current configuration
int mouse_m612::print_settings( std::ostream& output ){
	
	output << "\n# Currently active profile: " << (int)_s_profile+1 << "\n";
	
	for( int i = 0; i < 5; i++ ){
		
		// section header
		output << "\n[profile" << i+1 << "]\n";
		
		// leds
		output << "\n# LED settings\n";
		output << "color=" << std::hex << std::setfill('0');
		for( auto c : _s_colors[i] )
			output << std::setw(2) << (int)c;
		output << "\n" << std::dec;
		output << "brightness=" << (int)_s_brightness_levels[i] << "\n";
		output << "speed=" << (int)_s_speed_levels[i] << "\n";
		
		if( _c_lightmode_values.find(_s_lightmodes[i]) != _c_lightmode_values.end() ){
			output << "lightmode=" << _c_lightmode_strings.at( _c_lightmode_values.at(_s_lightmodes[i]) ) << "\n";
		} else{
			output << "# lightmode unknown, please report as bug: " << std::hex << std::setw(2) << (int)_s_lightmodes[i][0]
				<< " " << std::setw(2) << (int)_s_lightmodes[i][1] << std::dec << "\n";
		}
		
		output << "\n# USB poll rate and scrollspeed\n";
		output << "report_rate=" << _c_report_rate_strings.at( _s_report_rates[i] ) << "\n";
		output << "scrollspeed=" << std::hex << (int)_s_scrollspeeds[i] << std::dec << "\n";
		
		// dpi
		output << "\n# DPI settings\n";
		output << "# Active dpi level for this profile: " << (int)_s_dpi_active[i]+1 << "\n";
		for( int j = 0; j < 5; j++ ){
			
			std::string dpi_string;
			
			output << "dpi" << j+1 << "_enable=" << _s_dpi_enabled[i][j] << "\n";
			if( _i_decode_dpi( _s_dpi_levels[i][j], dpi_string ) == 0 )
				output << "dpi" << j+1 << "=" << dpi_string << "\n";
			else
				output << "# dpi" << j+1 << " unknown, please report as bug: " << dpi_string << "\n";
		}
		
		// button mapping
		output << "\n# Button mapping\n";
		for( auto& button : _c_button_names ){
			
			auto& bytes = _s_keymap_data[i][button.first];
			std::string mapping;
			
			// print unknown mappings as raw bytes, this allows the output to be used as a configuration
			_i_decode_button_mapping( bytes, mapping );
			if( mapping.find("unknown") != std::string::npos ){
				std::stringstream raw;
				raw << "0x" << std::hex << std::setfill('0');
				for( auto b : bytes )
					raw << std::setw(2) << (int)b;
				mapping = raw.str();
			}
			
			output << button.second << "=" << mapping << "\n";
		}
	}
	output << std::setfill(' ');
	
	// macros
	output << "\n# Macros\n";
	for( int i = 0; i < _c_macro_count; i++ ){
		
		auto& data = _s_macro_data[i];
		
		// is macro not defined ?
		if( data[8] == 0x00 && data[9] == 0x00 && data[10] == 0x00 )
			continue;
		
		// print macro (macro data starts at byte 8)
		std::vector< uint8_t > macro_bytes( data.begin(), data.begin() + 8 + _c_macro_size );
		output << "\n;## macro" << i+1 << "\n";
		_i_decode_macro( macro_bytes, output, ";# ", 8 );
	}
	
	return 0;
}

int mouse_m612::_i_encode_dpi( const std::string& dpi, uint8_t& dpi_byte ){
	
	// prevent out of range exceptions
	if( dpi.length() > 5 )
		return 1;
	
	unsigned int value = std::stoi( dpi );
	
	// only multiples of 100 are supported
	if( value < _c_dpi_real_min || value > _c_dpi_real_max || value % 100 != 0 )
		return 1;
	
	// round up, this matches the values found on the mouse
	dpi_byte = (value + _c_dpi_step - 1) / _c_dpi_step;
	return 0;
}

int mouse_m612::_i_decode_dpi( const std::array<uint8_t, 4>& dpi_bytes, std::string& dpi_string ){
	
	// real dpi values, rounded down to a multiple of 100
	unsigned int x = dpi_bytes[0] * _c_dpi_step / 100 * 100;
	unsigned int y = dpi_bytes[2] * _c_dpi_step / 100 * 100;
	uint8_t x_byte = 0, y_byte = 0;
	
	// is this conversion reversible ?
	if( dpi_bytes[1] == 0 && dpi_bytes[3] == 0
		&& _i_encode_dpi( std::to_string(x), x_byte ) == 0 && x_byte == dpi_bytes[0]
		&& _i_encode_dpi( std::to_string(y), y_byte ) == 0 && y_byte == dpi_bytes[2] ){
		
		dpi_string = x == y ? std::to_string(x) : "X" + std::to_string(x) + "Y" + std::to_string(y);
		return 0;
	}
	
	// unknown dpi value
	std::stringstream conversion_stream;
	conversion_stream << "0x" << std::hex << std::setfill('0');
	for( auto b : dpi_bytes )
		conversion_stream << std::setw(2) << (int)b;
	dpi_string = conversion_stream.str();
	return 1;
}
