
/******************************************************************************
 *                      Copyright Statement
 *              CONFIDENTIAL VISTEON CORPORATION
 *
 *  This is an unpublished work of authorship, which contains trade secrets,
 *  created in 2017. Visteon Corporation owns all rights to this work and
 *  intends to maintain it in confidence to preserve its trade secret status.
 *  Visteon Corporation reserves the right, under the copyright laws of the
 *  United States or those of any other country that may have jurisdiction,
 *  to protect this work as an unpublished work, in the event of an inadvertent
 *  or deliberate unauthorized publication. Visteon Corporation also reserves
 *  its rights under all copyright laws to protect this work as a published
 *  work, when appropriate. Those having access to this work may not copy it,
 *  use it, modify it or disclose the information contained in it without the
 *  written authorization of Visteon Corporation.
 *
 ******************************************************************************
 *
 *
 *
 *  Author:             chethan TC-->ctc@visteon.com
 *  Compiler/Assembler:
 *  Target Hardware:
 *  Date:               06-06-2023
 *
 ******************************************************************************/


#ifndef IMAGE_H
#define IMAGE_H

#include <string>
//#include "pnglibs/libpng/png.h"


class PNG
{
public:
	PNG(const std::string &file_name);
	~PNG();
	unsigned int get_width();
	unsigned int get_height();
	bool has_alpha();
	unsigned char *get_data();

private:
	std::string file_name_;
	unsigned char *data_;
	png_uint_32 width_, height_;
	int bit_depth_, color_type_, interlace_type_;
	int compression_type_, filter_method_;
};
#endif // GL2JNI_IMAGE_TEST_H
