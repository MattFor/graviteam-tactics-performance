// The places in the engine: the address of a function in its library, the offset of a field, the size of a structure.
// The numbers are of the build that engine.map was made from. The mod puts those of the running game in. gtmap of the modkit
// reads and writes these lines.
#pragma once
#include <cstddef>

struct place
{
	const char*          name;
	size_t               value;
	place*               next;
	static inline place* first = nullptr;

	place( const char* n, size_t v ) :
		name( n ),
		value( v ),
		next( first )
	{
		first = this;
	}
	place( const place& ) = delete;
	operator size_t() const
	{
		return value;
	}
};
#define PLACE( name, value ) inline place name( #name, value )

// i_defrender draws the sky in tables: textures that hold a part of its light. Each has a technique and a target.
PLACE( defrender_drawer, 0x138 );      // the object that draws a technique
PLACE( defrender_cell, 0x20f8 );       // u32: cells drawn of the panorama of the clouds
PLACE( defrender_cells, 0x216c );      // u32: cells that it has
PLACE( defrender_ready, 0x20fc );      // u8: 0 after the targets were made again
PLACE( defrender_first, 0x2048 );      // the shadow of the clouds: the first technique of each frame
PLACE( defrender_cloud_cell, 0x2120 ); // one cell of the panorama
PLACE( defrender_cloud_copy, 0x2138 ); // and its copy into the panorama
PLACE( defrender_through, 0x1fa0 );    // what the air lets through
PLACE( defrender_through_to, 0x1f38 );
PLACE( defrender_scatter, 0x1fb8 ); // what the air scatters
PLACE( defrender_scatter_to, 0x1f40 );
PLACE( defrender_high, 0x2258 ); // high clouds
PLACE( defrender_high_to, 0x2248 );
PLACE( defrender_lit, 0x2000 ); // the light on the clouds
PLACE( defrender_lit_to, 0x1f58 );
PLACE( defrender_light, 0x2018 ); // the light of the sky
PLACE( defrender_light_to, 0x1f60 );

// A technique has an effect, and that has a list of inputs. technique + 8 is an effect**, effect + 0x10 the inputs.
PLACE( draw_technique, 0x675f0 ); // adv_render: void( drawer, technique*, void*, void*, u64 )
PLACE( find_input, 0x7e0f0 );     // basic_render: int( inputs, char* name ), -1 without it
PLACE( inputs_list, 0x8 );
PLACE( input_size, 0x30 );
PLACE( input_value, 0x28 ); // float**

// The frame pacer of i_render
PLACE( pacer_set_mode, 0xa0a90 ); // basic_render: void( pacer, u32 mode )
PLACE( render_pacer, 0x46e8 );    // u32: its mode, then the refreshes for one picture
PLACE( render_option, 0x4678 );   // u32: the mode of the game's option
PLACE( render_able, 0x4673 );     // u8: 0 when the pacer does not work with this screen
