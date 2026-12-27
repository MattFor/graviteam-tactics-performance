// Performance: removes work and waiting that do not change the picture.
#include "gtmod.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>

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

	// The functions of the engine that this mod relies on, with a checksum of their code (Dec 27 2026 and Dec 18 2026).
	struct code
	{
		const char* library;
		uint32_t    place, size, sum;
	};
	const code sky_codes[][3] = {
		{
				{ "adv_render", 0x1fa50, 6166, 0x6b9155df },  // draws the tables of the sky
				{ "adv_render", 0x645e0, 1193, 0xc75172ef },  // draws one technique over the whole target
				{ "basic_render", 0x7e0f0, 251, 0xc40cbea5 }, // finds a shader input by its name
		},
		{
				{ "adv_render", 0x1f720, 6166, 0xfa003292 },
				{ "adv_render", 0x63d40, 1193, 0xf4438193 },
				{ "basic_render", 0x7ded0, 251, 0x8ee5cf85 },
		},
	};
	const code rate_codes[][2] = {
		{
				{ "basic_render", 0xa0a90, 257, 0x940a2633 },  // sets the mode of the frame pacer
				{ "basic_render", 0x9e990, 1773, 0xc08d0fa4 }, // reads the options of the pacer
		},
		{
				{ "basic_render", 0xa0850, 257, 0x940a2633 },
				{ "basic_render", 0x9e760, 1773, 0x5a7a8857 },
		},
	};
	const code *sky_build, *rate_build;

	template <size_t builds, size_t count>
	const code* known( const code ( &sets )[builds][count], const char* part )
	{
		for ( const auto& list : sets )
		{
			bool ok = true;
			for ( const code& c : list )
			{
				auto     byte = ( const uint8_t* )gt->module( c.library );
				auto     pe   = byte ? ( const IMAGE_NT_HEADERS* )( byte + ( ( const IMAGE_DOS_HEADER* )byte )->e_lfanew ) : nullptr;
				bool     has  = pe && c.place + c.size <= pe->OptionalHeader.SizeOfImage; // another version can be smaller
				uint32_t sum  = 0x811c9dc5;                                               // FNV-1a
				for ( uint32_t i = 0; has && i < c.size; ++i )
				{
					sum = ( sum ^ byte[c.place + i] ) * 0x01000193;
				}
				if ( sum != c.sum )
				{
					ok = false;
					break;
				}
			}
			if ( ok )
			{
				return list;
			}
		}
		gt->log( "performance: %s is off, this version of the engine is unknown", part );
		return nullptr;
	}

	// The sky: i_defrender draws all its tables again in each frame, also those whose inputs are the same as before.
	enum : size_t
	{
		drawer       = 0x138,  // the object that draws a technique
		cell         = 0x1fb8, // u32: cells drawn of the panorama of the clouds
		cells        = 0x202c, // u32: cells that it has
		ready        = 0x1fbc, // u8: 0 after the targets were made again
		first_table  = 0x1f08, // the shadow of the clouds: the first technique of each frame, and never left out
		cloud_cell   = 0x1fe0, // one cell of the panorama
		cloud_copy   = 0x1ff8, // and its copy into the panorama
		tables_begin = 0x1e48,
		tables_end   = 0x2130,
	};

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
		size_t   technique, target;
		uint32_t every, turn; // drawn in one of so many frames, in different ones to keep the frames even
		float    share;       // the part of its value by which an input may change before that
		input*   inputs;
		size_t   count;
		void*    drawn; // the target that holds a result
		uint32_t frame;
		float    values[64]; // its inputs then: more than clouds has numbers
	} tables[] = {
		{ 0x1e60, 0x1df8, 64, 0, 0, air, std::size( air ), nullptr, 0, {} },          // what the air lets through
		{ 0x1e78, 0x1e00, 64, 0, 0, air, std::size( air ), nullptr, 0, {} },          // what the air scatters
		{ 0x2118, 0x2108, 4, 1, 0.01f, clouds, std::size( clouds ), nullptr, 0, {} }, // high clouds
		{ 0x1ec0, 0x1e18, 8, 7, 0.01f, clouds, std::size( clouds ), nullptr, 0, {} }, // the light on the clouds
		{ 0x1ed8, 0x1e20, 4, 3, 0.01f, clouds, std::size( clouds ), nullptr, 0, {} }, // the light of the sky: size 0 and one of 5 others in each frame, so never one in 5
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
		char* list   = at<char*>( inputs, 8 );
		if ( in.list != list )
		{
			auto find = ( int ( * )( void*, const char* ) )( ( char* )gt->module( "basic_render" ) + sky_build[2].place );
			in.index  = find( inputs, in.name );
			in.list   = list;
		}
		void* value = in.index < 0 ? nullptr : at<void*>( list, ( size_t )in.index * 0x30 + 0x28 );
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
		if ( !moved && t.drawn == target && at<uint8_t>( sky, ready ) && frame % t.every != t.turn )
		{
			return false;
		}
		if ( moved && t.drawn )
		{
			++changed;
			all_until = frame + 2 * at<uint32_t>( sky, cells );
		}
		t.drawn = target;
		t.frame = frame;
		memcpy( t.values, now, sizeof now );
		return true;
	}

	void draw_needed( void* self, void* technique, void* layout, void* a, uint64_t b )
	{
		const size_t which = ( size_t )( ( char* )technique - ( char* )sky );
		if ( sky && which >= tables_begin && which < tables_end && at<void*>( sky, drawer ) == self )
		{
			if ( which == first_table )
			{
				++frame;
				if ( cell_left_out ) // the engine counted it
				{
					cell_left_out = false;
					--at<uint32_t>( sky, cell );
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
			if ( ( which == cloud_cell || which == cloud_copy ) && set.sky != 0 && at<uint8_t>( sky, ready ) && ( int32_t )( frame - all_until ) > 0 )
			{
				// The count is one ahead here. The first cell of a panorama also changes the panoramas over.
				const uint32_t all = at<uint32_t>( sky, cells );
				if ( all && ( at<uint32_t>( sky, cell ) - 1 ) % all && frame % 2 )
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
	enum : size_t
	{
		pacer  = 0x46e8, // u32: its mode, then the refreshes for one picture
		option = 0x4678, // u32: the mode of the game's option
		able   = 0x4673, // u8: 0 when the pacer does not work with this screen
	};
	bool  sky_known, rate_known, freed;
	void* render;

	void each_frame( void*, void*, void* )
	{
		sky = sky_known ? gt->find( "i_defrender", "defrender" ) : nullptr;
		if ( sky && !draw && at<void*>( sky, drawer ) )
		{
			void* table = at<void*>( at<void*>( sky, drawer ), 0 );
			sky_known   = at<char*>( table, 0x18 ) == ( char* )gt->module( "adv_render" ) + sky_build[1].place;
			if ( !sky_known )
			{
				gt->log( "performance: the sky is off, another mod draws it" );
				return;
			}
			draw = ( draw_fn )gt->hook_vtable( table, 0x18, ( void* )draw_needed );
		}
		render = rate_known ? gt->find( "i_render", "render" ) : nullptr;
		if ( render && ( set.rate != 0 || freed ) )
		{
			freed               = set.rate != 0;
			const uint32_t mode = freed || !at<uint8_t>( render, able ) ? 0 : at<uint32_t>( render, option );
			if ( at<uint32_t>( render, pacer ) != mode )
			{
				auto set_mode = ( void ( * )( void*, uint32_t ) )( ( char* )gt->module( "basic_render" ) + rate_build[0].place );
				set_mode( &at<uint32_t>( render, pacer ), mode );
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
		const char*       sky_is  = !sky_known ? "unknown engine" : is[set.sky != 0];
		const char*       rate_is = !rate_known ? "unknown engine" : is[set.rate != 0];
		snprintf( reply, size, "sky %s: drawn %u, left out %u, changed %u; free frame rate %s: pacer mode %u, refreshes for one picture %u", sky_is, drawn, left_out, changed, rate_is, render ? at<uint32_t>( render, pacer ) : 0, render ? at<uint32_t>( render, pacer + 4 ) : 0 );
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
	if ( api->version < 4 )
	{
		api->log( "performance: this mod needs the modkit 1.4.0 or later" );
		return 1;
	}
	gt         = api;
	sky_build  = known( sky_codes, "the sky" );
	rate_build = known( rate_codes, "the free frame rate" );
	sky_known  = sky_build != nullptr;
	rate_known = rate_build != nullptr;
	if ( !sky_known && !rate_known )
	{
		return 1;
	}
	gt->menu( "Performance", page, ( int )std::size( page ), nullptr, nullptr );
	gt->add_command( "performance", "state | sky 0|1 | rate 0|1: the parts that are on, and the drawings of the sky since the last call", command, nullptr );
	gt->on_message( "i_cursor", "cursor", "render", GTM_BEFORE, each_frame, nullptr );
	return 0;
}
