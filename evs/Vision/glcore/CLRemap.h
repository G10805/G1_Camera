/*
 * CLRemap.h
 *
 * Header file for CLRemap kernel.
 * 
 * This file contains the kernel code for remapping UYVY image data.
 * The remapping operation is performed using the OpenCL framework.
 * 
 *  Author:             knavjeet@visteon.com, gphalke@visteon.com
 *  Date:               15-02-2024
 */

#ifndef CL_REMAP_H_
#define CL_REMAP_H_

const char* kernelCode  =   "__kernel void "
                            "remapUYVYImage(__global const uchar* inputImage, "
                            "__global uchar* outputImage, "
                            "__global float* mapX, "
                            "__global float* mapY, "
                            "const int width, "
                            "const int height, "
                            "__global int* inputBufferId, "
                            "__global int* outputBufferId) "
                            "{ "
                                "*outputBufferId = *inputBufferId; "
                                
                                "int gidX = get_global_id(0); "
                                "int gidY = get_global_id(1); "

                                "if (gidX < width && gidY < height) { "

                                    "int x0 = (int)floor(mapX[gidY * width + gidX]); "
                                    "int y0 = (int)floor(mapY[gidY * width + gidX]); "

                                    "int x1 = x0 + 1; "
                                    "int y1 = y0 + 1; "

                                    "float tx = mapX[gidY * width + gidX] - x0; "
                                    "float ty = mapY[gidY * width + gidX] - y0; "

                                    // Get UYVY components.
                                    // Bilinear interpolation for U component.
                                    "int interpolated_u = (1 - tx) * (1 - ty) * inputImage[ ( y0 * width /2 + x0/2 ) * 4 ] + "
                                                        "tx * (1 - ty) * inputImage[ ( y0 * width /2 + x1/2 ) * 4 ] + "
                                                        "(1 - tx) * ty * inputImage[ ( y1 * width /2 + x0/2 ) * 4 ] + "
                                                        "tx * ty * inputImage[ ( y1 * width /2 + x1/2 ) * 4 ]; "

                                    // Bilinear interpolation for Y0 component.
                                    "int interpolated_y0 = (1 - tx) * (1 - ty) * inputImage[ ( y0 * width * 2 + x0 * 2 ) + 1] + "
                                                        "tx * (1 - ty) * inputImage[ ( y0 * width * 2 + x1 * 2 ) + 1] + "
                                                        "(1 - tx) * ty * inputImage[ ( y1 * width * 2 + x0 * 2 ) + 1] + "
                                                        "tx * ty * inputImage[ ( y1 * width * 2 + x1 * 2 ) + 1]; "
                                    // Bilinear interpolation for V component.

                                    "int interpolated_v = (1 - tx) * (1 - ty) * inputImage[ ( (y0 * width /2 + x0/2 ) * 4) + 2] + "
                                                        "tx * (1 - ty) * inputImage[ ( (y0 * width /2 + x1/2 ) * 4) + 2] + "
                                                        "(1 - tx) * ty * inputImage[ ( (y1 * width /2 + x0/2 ) * 4) + 2] + "
                                                        "tx * ty * inputImage[ ( (y1 * width /2 + x1/2 ) * 4) + 2]; "

                                    // Calculate the index for the current pixel in the output buffer.
                                    "outputImage[(gidY * width * 2 + gidX * 2)] = (uchar)(interpolated_v); " // Y0.
                                    "outputImage[(gidY * width * 2 + gidX * 2) + 1] = (uchar)(interpolated_y0); " // U/V (chrominance).
                                    "outputImage[(gidY * width / 2 + gidX / 2) * 4] = (uchar)(interpolated_u); " // Y1.
                                "} "
                            "} ";
#endif //CL_REMAP_H_
