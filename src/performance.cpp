// Performance: removes work and waiting that do not change the picture.
#include "gtmod.h"
#include "places.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <vector>

namespace
{
	const gtm_api* gt;

	struct
	{
		float sky = 1, rate = 1;
	} set;

	template <typename T>
	T& at( void* object, size_t offset )
	{
		return *( T* )( ( char* )object + offset );
	}

	asm( ".section .rdata,\"dr\"\n"
	     "	.balign 16\n"
	     "engine_map:\n"
	     "	.incbin \"" ENGINE_MAP "\"\n"
	     "engine_map_end:\n"
	     "	.text" );
	extern "C" const char engine_map[], engine_map_end[];

	// Finds the places of places.h in this build of the game. Returns how many are not found.
	int find_places()
	{
		std::vector<gtm_found> found;
		for ( place* p = place::first; p; p = p->next )
		{
			found.push_back( { p->name, 0 } );
		}
		const int lost = gt->engine_find( engine_map, ( size_t )( engine_map_end - engine_map ), found.data(), ( int )found.size() );
		size_t    i    = 0;
		for ( place* p = place::first; p; p = p->next )
		{
			p->value = found[i++].value;
		}
		return lost;
	}

	// The sky: i_defrender draws all its tables again in each frame, also those whose inputs are the same as before.
	const size_t technique_size = 0x18; // the techniques of the tables follow each other

	// A shader input, the numbers of it that count, and a change of it that is too small to see.
	struct input
	{
		const char* name;
		int         first, last;
		float       least;
		char*       list  = nullptr; // of the inputs of the effect, where index was found
		int         index = -1;
	};
	input air[]    = { { "v_sky_atm", 1, 3, 0 }, { "v_sky_aer", 0, 0, 0 } };
	input clouds[] = {
		{ "v_sky_sun", 0, 2, 0.005f }, // directions
		{ "v_sky_moon", 0, 2, 0.005f },
		{ "v_sky_sun", 3, 3, 0 },
		{ "v_sky_moon", 3, 3, 0 },
		{ "v_sky_light", 0, 3, 0 },
		{ "v_sky_exp", 0, 3, 0 },
		{ "v_sky_atm", 0, 3, 0 },
		{ "v_sky_aer", 0, 0, 0 },
		{ "v_sky_lit", 0, 3, 0 },
		{ "v_sky_mdisk", 0, 0, 0 },
		{ "v_sky_cld", 0, 3, 0 },
		{ "v_sky_cld2", 0, 1, 0 },
		{ "v_sky_cld2", 2, 3, 0.02f }, // the time of the clouds, and of one frame
		{ "v_sky_csb", 0, 3, 0 },
		{ "v_sky_cld3", 0, 3, 0 },
		{ "v_sky_cld4", 0, 3, 0.02f }, // how far the wind moved the clouds, in km
		{ "v_sky_cld5", 0, 3, 0 },
		{ "m_view_n", 12, 14, 10 }, // the place of the camera in metres
	};

	struct table
	{
		const place &technique, &target;
		uint32_t     every, turn; // drawn in one of so many frames, in different ones to keep the frames even
		float        share;       // the part of its value by which an input may change before that
		input*       inputs;
		size_t       count;
		void*        drawn; // the target that holds a result
		uint32_t     frame;
		float        values[64]; // its inputs then: more than clouds has numbers
	} tables[] = {
		{ defrender_through, defrender_through_to, 64, 0, 0, air, std::size( air ), nullptr, 0, {} },      // what the air lets through
		{ defrender_scatter, defrender_scatter_to, 64, 0, 0, air, std::size( air ), nullptr, 0, {} },      // what the air scatters
		{ defrender_high, defrender_high_to, 4, 1, 0.01f, clouds, std::size( clouds ), nullptr, 0, {} },   // high clouds
		{ defrender_lit, defrender_lit_to, 8, 7, 0.01f, clouds, std::size( clouds ), nullptr, 0, {} },     // the light on the clouds
		{ defrender_light, defrender_light_to, 4, 3, 0.01f, clouds, std::size( clouds ), nullptr, 0, {} }, // the light of the sky: size 0 and one of 5 others in each frame, so never one in 5
	};

	void*    sky;
	uint32_t frame, all_until; // frames of the sky; before all_until each cell of the clouds is drawn
	bool     cell_left_out;
	uint32_t drawn, left_out, changed;

	using draw_fn = void ( * )( void* self, void* technique, void* layout, void* a, uint64_t b );
	draw_fn draw;

	// The numbers of a shader input of a technique, or NULL.
	const float* numbers( input& in, void* technique )
	{
		void* inputs = at<void*>( *at<void**>( technique, 8 ), 0x10 );
		char* list   = at<char*>( inputs, inputs_list );
		if ( in.list != list )
		{
			auto find = ( int ( * )( void*, const char* ) )( ( char* )gt->module( "basic_render" ) + find_input );
			in.index  = find( inputs, in.name );
			in.list   = list;
		}
		void* value = in.index < 0 ? nullptr : at<void*>( list, ( size_t )in.index * input_size + input_value );
		return value ? at<const float*>( value, 0 ) : nullptr;
	}

	bool needed( table& t, void* technique )
	{
		if ( t.frame == frame ) // the rest of a table that is drawn in parts
		{
			return true;
		}
		float now[std::size( t.values )] = {};
		int   count                      = 0;
		bool  moved                      = false;
		for ( size_t i = 0; i < t.count; ++i )
		{
			const float* from = numbers( t.inputs[i], technique );
			for ( int n = t.inputs[i].first; n <= t.inputs[i].last; ++n, ++count )
			{
				now[count] = from ? from[n] : NAN;
				moved |= !( std::fabs( now[count] - t.values[count] ) <= std::fmax( std::fabs( t.values[count] ) * t.share, t.inputs[i].least ) );
			}
		}
		void* target = at<void*>( sky, t.target );
		if ( !moved && t.drawn == target && at<uint8_t>( sky, defrender_ready ) && frame % t.every != t.turn )
		{
			return false;
		}
		if ( moved && t.drawn )
		{
			++changed;
			all_until = frame + 2 * at<uint32_t>( sky, defrender_cells );
		}
		t.drawn = target;
		t.frame = frame;
		memcpy( t.values, now, sizeof now );
		return true;
	}

	void draw_needed( void* self, void* technique, void* layout, void* a, uint64_t b )
	{
		const size_t which = ( size_t )( ( char* )technique - ( char* )sky );
		if ( sky && which >= defrender_through - technique_size && which < defrender_high + technique_size && at<void*>( sky, defrender_drawer ) == self )
		{
			if ( which == defrender_first )
			{
				++frame;
				if ( cell_left_out ) // the engine counted it
				{
					cell_left_out = false;
					--at<uint32_t>( sky, defrender_cell );
				}
			}
			bool is = true;
			for ( table& t : tables )
			{
				if ( t.technique == which )
				{
					is = set.sky == 0 || needed( t, technique );
				}
			}
			if ( ( which == defrender_cloud_cell || which == defrender_cloud_copy ) && set.sky != 0 && at<uint8_t>( sky, defrender_ready ) && ( int32_t )( frame - all_until ) > 0 )
			{
				// The count is one ahead here. The first cell of a panorama also changes the panoramas over.
				const uint32_t all = at<uint32_t>( sky, defrender_cells );
				if ( all && ( at<uint32_t>( sky, defrender_cell ) - 1 ) % all && frame % 2 )
				{
					cell_left_out = true;
					is            = false;
				}
			}
			++( is ? drawn : left_out );
			if ( !is )
			{
				return;
			}
		}
		draw( self, technique, layout, a, b );
	}

	// The frame pacer of i_render holds each picture for the same number of refreshes of the screen: a frame of 17 ms
	// then stays for 33 ms at 60 Hz. Mode 0, a value of the game's own option frame_pacing, shows it at the next refresh.
	bool  sky_known = true, freed;
	void* render;

	void each_frame( void*, void*, void* )
	{
		sky = sky_known ? gt->find( "i_defrender", "defrender" ) : nullptr;
		if ( sky && !draw && at<void*>( sky, defrender_drawer ) )
		{
			void* table = at<void*>( at<void*>( sky, defrender_drawer ), 0 );
			sky_known   = at<char*>( table, 0x18 ) == ( char* )gt->module( "adv_render" ) + draw_technique;
			if ( !sky_known )
			{
				gt->log( "performance: the sky is off, another mod draws it" );
				return;
			}
			draw = ( draw_fn )gt->hook_vtable( table, 0x18, ( void* )draw_needed );
		}
		render = gt->find( "i_render", "render" );
		if ( render && ( set.rate != 0 || freed ) )
		{
			freed               = set.rate != 0;
			const uint32_t mode = freed || !at<uint8_t>( render, render_able ) ? 0 : at<uint32_t>( render, render_option );
			if ( at<uint32_t>( render, render_pacer ) != mode )
			{
				auto set_mode = ( void ( * )( void*, uint32_t ) )( ( char* )gt->module( "basic_render" ) + pacer_set_mode );
				set_mode( &at<uint32_t>( render, render_pacer ), mode );
			}
		}
	}

	void command( const char* args, char* reply, size_t size, void* )
	{
		char  part[8] = "";
		float on      = 0;
		if ( sscanf( args, "%7s %f", part, &on ) == 2 )
		{
			( strcmp( part, "sky" ) ? set.rate : set.sky ) = on;
		}
		const char* const is[]    = { "off", "on" };
		const char*       sky_is  = !sky_known ? "drawn by another mod" : is[set.sky != 0];
		const char*       rate_is = is[set.rate != 0];
		snprintf( reply, size, "sky %s: drawn %u, left out %u, changed %u; free frame rate %s: pacer mode %u, refreshes for one picture %u", sky_is, drawn, left_out, changed, rate_is, render ? at<uint32_t>( render, render_pacer ) : 0, render ? at<uint32_t>( render, render_pacer + 4 ) : 0 );
		drawn = left_out = changed = 0;
	}

	gtm_option page[] = {
		{ GTM_HEADING, nullptr, nullptr, "Draws the slow parts of the sky only when they change. Same picture.", nullptr, 0, 0, 0, nullptr },
		{ GTM_TOGGLE, "performance", "sky", "Steady work for the sky", &set.sky, 0, 0, 0, nullptr },
		{ GTM_HEADING, nullptr, nullptr, "Shows each picture as soon as it is ready. Off: fewer, at even steps.", nullptr, 0, 0, 0, nullptr },
		{ GTM_TOGGLE, "performance", "rate", "Free frame rate", &set.rate, 0, 0, 0, nullptr },
	};
} // namespace

int gtm_mod_init( const gtm_api* api )
{
	if ( api->version < 5 )
	{
		api->log( "performance: this mod needs the modkit 1.5.0 or later" );
		return 1;
	}
	gt = api;
	if ( find_places() )
	{
		gt->log( "performance: this build of the game is too different: the mod stays off until it is updated" );
		return 1;
	}
	gt->menu( "Performance", page, ( int )std::size( page ), nullptr, nullptr );
	gt->add_command( "performance", "state | sky 0|1 | rate 0|1: the parts that are on, and the drawings of the sky since the last call", command, nullptr );
	gt->on_message( "i_cursor", "cursor", "render", GTM_BEFORE, each_frame, nullptr );
	return 0;
}
