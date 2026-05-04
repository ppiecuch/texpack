
#include <sys/stat.h>
#include <stdint.h>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>

#include "rectpack.h"

using std::string;

namespace {
    bool fileExists(std::string f) {
        struct stat finfo;
        return ((stat(f.c_str(), &finfo) == 0)?true:false);
    }

    struct CharDescriptor
    {
        //clean 16 bytes
        int16_t x, y;
        int16_t width, height;
        float xoffset, yoffset;
        float xadvance;
        uint16_t page;

        CharDescriptor() : x( 0 ), y( 0 ), width( 0 ), height( 0 ), xoffset( 0 ), yoffset( 0 ), xadvance( 0 ), page( 0 ) { }
    };

    struct Charset
    {
        uint16_t lineHeight;
        uint16_t base;
        uint16_t width, height;
        uint16_t pages;
        CharDescriptor chars[256];
    };
}

// ---------------------------------------------------------

static bool ReparseFont( std::istream& Stream, std::istream& OutStream )
{
    Charset CharsetDesc;

    string Line, Read, Key, Value;
    std::size_t i;

    while( !Stream.eof() )
    {
        std::stringstream LineStream;
        std::getline( Stream, Line );
        LineStream << Line;

        //read the line's type
        LineStream >> Read;
        if( Read == "common" )
        {
            //this holds common data
            while( !LineStream.eof() )
            {
                std::stringstream Converter;
                LineStream >> Read;
                i = Read.find( '=' );
                Key = Read.substr( 0, i );
                Value = Read.substr( i + 1 );

                //assign the correct value
                Converter << Value;
                if( Key == "lineHeight" )  Converter >> CharsetDesc.lineHeight;
                else if( Key == "base" )   Converter >> CharsetDesc.base;
                else if( Key == "scaleW" ) Converter >> CharsetDesc.width;
                else if( Key == "scaleH" ) Converter >> CharsetDesc.height;
                else if( Key == "pages" )  Converter >> CharsetDesc.pages;
            }
        }
        else if( Read == "char" )
        {
            //this is data for a specific char
            unsigned short CharID = 0;

            while( !LineStream.eof() )
            {
                std::stringstream Converter;
                LineStream >> Read;
                i = Read.find( '=' );
                Key = Read.substr( 0, i );
                Value = Read.substr( i + 1 );

                //assign the correct value
                Converter << Value;
                if( Key == "id" )            Converter >> CharID;
                else if( Key == "x" )        Converter >> CharsetDesc.chars[CharID].x;
                else if( Key == "y" )        Converter >> CharsetDesc.chars[CharID].y;
                else if( Key == "width" )    Converter >> CharsetDesc.chars[CharID].width;
                else if( Key == "height" )   Converter >> CharsetDesc.chars[CharID].height;
                else if( Key == "xoffset" )  Converter >> CharsetDesc.chars[CharID].xoffset;
                else if( Key == "yoffset" )  Converter >> CharsetDesc.chars[CharID].yoffset;
                else if( Key == "xadvance" ) Converter >> CharsetDesc.chars[CharID].xadvance;
                else if( Key == "page" )     Converter >> CharsetDesc.chars[CharID].page;
            }
        }
    }

    return true;
}

bool scale_font_descr(const IRect &rect, const string &in_file, const string &out_file)
{
    if ( !fileExists(in_file) ) return false;

    std::ifstream fin(in_file);
    std::ifstream fout(out_file);

    ReparseFont( fin, fout );
}
