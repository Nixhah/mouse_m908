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

//setter functions

int mouse_m612::set_profile( rd_profile profile ){
	_s_profile = profile;
	return 0;
}

int mouse_m612::set_scrollspeed( rd_profile profile, uint8_t speed ){
	
	//check if bounds exceeded
	if( speed < _c_scrollspeed_min || speed > _c_scrollspeed_max ){
		return 1;
	}
	
	_s_scrollspeeds[profile] = speed;
	
	return 0;
}

int mouse_m612::set_lightmode( rd_profile profile, rd_lightmode lightmode ){
	for( auto& l : _c_lightmode_values ){
		if( l.second == lightmode ){
			_s_lightmodes[profile] = l.first;
			return 0;
		}
	}
	
	return 1;
}

int mouse_m612::set_color( rd_profile profile, std::array<uint8_t, 3> color ){
	_s_colors[profile] = color;
	return 0;
}

int mouse_m612::set_brightness( rd_profile profile, uint8_t brightness ){
	
	//check bounds
	if( brightness < _c_brightness_min || brightness > _c_brightness_max ){
		return 1;
	}
	
	_s_brightness_levels[profile] = brightness;
	return 0;
}

int mouse_m612::set_speed( rd_profile profile, uint8_t speed ){
	
	//check bounds
	if( speed < _c_speed_min || speed > _c_speed_max ){
		return 1;
	}
	
	_s_speed_levels[profile] = speed;
	return 0;
}

int mouse_m612::set_dpi_enable( rd_profile profile, int level, bool enabled ){
	
	//check bounds
	if( level < _c_level_min || level > _c_level_max ){
		return 1;
	}
	
	_s_dpi_enabled[profile][level] = enabled;
	
	// check if at least one level enabled
	int sum = 0;
	for( int i = _c_level_min; i <= _c_level_max; i++ ){
		if( _s_dpi_enabled[profile][i] ){
			sum++;
		}
	}
	
	// if no level enabled: reenable specified level
	if( sum == 0 ){
		_s_dpi_enabled[profile][level] = true;
		return 1;
	}
	
	return 0;
}

int mouse_m612::set_dpi( rd_profile profile, int level, std::string dpi ){
	
	// check DPI level bounds
	if( level < _c_level_min || level > _c_level_max )
		return 1;
	
	std::smatch match;
	uint8_t x, y;
	
	// check format: 1234 (identical value for x and y) or X1234Y1234
	if( std::regex_match( dpi, std::regex("[[:digit:]]+") ) ){
		
		if( _i_encode_dpi( dpi, x ) != 0 )
			return 1;
		y = x;
		
	} else if( std::regex_match( dpi, match, std::regex("X([[:digit:]]+)Y([[:digit:]]+)") ) ){
		
		if( _i_encode_dpi( match[1], x ) != 0 || _i_encode_dpi( match[2], y ) != 0 )
			return 1;
		
	} else{
		return 1;
	}
	
	// Always set both axes, the pointer doesn't move along an axis with a value of 0
	_s_dpi_levels[profile][level] = { x, 0x00, y, 0x00 };
	return 0;
}

int mouse_m612::set_dpi( rd_profile profile, int level, std::array<uint8_t, 2> dpi ){
	
	// check DPI level bounds
	if( level < _c_level_min || level > _c_level_max )
		return 1;
	
	// check bounds
	uint8_t min, max;
	_i_encode_dpi( std::to_string(_c_dpi_real_min), min );
	_i_encode_dpi( std::to_string(_c_dpi_real_max), max );
	if( dpi[0] < min || dpi[0] > max || dpi[1] != 0 )
		return 1;
	
	_s_dpi_levels[profile][level] = { dpi[0], dpi[1], dpi[0], dpi[1] };
	return 0;
}

int mouse_m612::set_key_mapping( rd_profile profile, int key, std::array<uint8_t, 4> mapping ){
	_s_keymap_data[profile][key][0] = mapping[0];
	_s_keymap_data[profile][key][1] = mapping[1];
	_s_keymap_data[profile][key][2] = mapping[2];
	_s_keymap_data[profile][key][3] = mapping[3];
	return 0;
}

int mouse_m612::set_key_mapping( rd_profile profile, int key, std::string mapping ){
	
	// valid key ?
	if( _c_button_names[key] == "" )
		return 1;
	
	// macro slot that doesn't exist on this mouse ?
	std::smatch match;
	if( std::regex_match( mapping, match, std::regex("macro([[:digit:]]{1,3})(:.*)?") ) && std::stoi( match[1] ) > _c_macro_count ){
		std::cerr << "Warning: the M612 supports only " << _c_macro_count << " macros, ignoring " << mapping << "\n";
		return 1;
	}
	
	std::array< uint8_t, 4 > bytes;
	int return_value = _i_encode_button_mapping( mapping, bytes );
	
	if( return_value == 0 ){
		_s_keymap_data[profile][key][0] = bytes[0];
		_s_keymap_data[profile][key][1] = bytes[1];
		_s_keymap_data[profile][key][2] = bytes[2];
		_s_keymap_data[profile][key][3] = bytes[3];
	}
	
	return return_value;
}

int mouse_m612::set_report_rate( rd_profile profile, rd_report_rate report_rate ){
	_s_report_rates[profile] = report_rate;
	return 0;
}


int mouse_m612::set_macro( int macro_number, std::string file ){
	
	//check if macro_number is valid
	if( macro_number < 1 || macro_number > _c_macro_count ){
		std::cerr << "The M612 supports only " << _c_macro_count << " macros.\n";
		return 1;
	}
	
	//open file
	std::ifstream config_in( file );
	if( !config_in.is_open() ){
		return 1;
	}
	
	std::array< uint8_t, 256 > macro_bytes;
	_i_encode_macro( macro_bytes, config_in, 8 );
	std::copy( macro_bytes.begin()+8, macro_bytes.end(), _s_macro_data[macro_number-1].begin()+8 );
	
	config_in.close();
	return 0;
}

int mouse_m612::set_all_macros( std::string file ){
	
	//open file
	std::ifstream config_in( file );
	if( !config_in.is_open() ){
		return 1;
	}
	
	int macro_number = 0; // initially invalid
	std::array< std::stringstream, _c_macro_count > macro_streams;
	
	// get all macros from file
	for( std::string line; std::getline(config_in, line); ){
		
		// empty line → skip
		if( line.length() == 0 )
			continue;
		
		// macro header → set macro_number
		if( std::regex_match( line, std::regex(";## macro[0-9]*") ) ){
			macro_number = stoi( std::regex_replace( line, std::regex(";## macro"), "" ), 0, 10 );
			
			if( macro_number > _c_macro_count )
				std::cerr << "Warning: the M612 supports only " << _c_macro_count << " macros, ignoring macro" << macro_number << "\n";
		}
		
		// macro action
		if( std::regex_match( line, std::regex(";# .*") ) ){
			
			// valid macronumber ?
			if( macro_number < 1 || macro_number > _c_macro_count )
				continue;
			
			macro_streams.at( macro_number-1 ) << std::regex_replace( line, std::regex(";# "), "" ) << "\n";
		}
		
	}
	
	// encode and store all macros
	for( int i = 0; i < _c_macro_count; i++ ){
		
		std::array< uint8_t, 256 > macro_bytes;
		_i_encode_macro( macro_bytes, macro_streams.at(i), 8 );
		std::copy( macro_bytes.begin()+8, macro_bytes.end(), _s_macro_data.at(i).begin()+8 );
		
	}
	
	return 0;
}
