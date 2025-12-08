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
 *  Module:             BaseShader.cpp
 *  Description:        This file contains implementation for shader and render
 *
 *
 *  Author:             chethan TC-->ctc@visteon.com
 *  Compiler/Assembler:
 *  Target Hardware:
 *  Date:               06-03-2023
 *
 ******************************************************************************
 *  History:
 ******************************************************************************
 *  06-03-2023     v0.01   ctc      Initial version
 ******************************************************************************/

/******************************************************************************
 *                                 System Includes                            *
 ******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
/******************************************************************************
 *                                 Project Includes                           *
 ******************************************************************************/
#include "BaseShader.hpp"
/******************************************************************************
 *                                 Namespace Declarations                     *
 ******************************************************************************/
/******************************************************************************
 *                                 Macro Definitions                          *
 ******************************************************************************/
/******************************************************************************
 *                                 Enumeration Declaration                    *
 ******************************************************************************/
/******************************************************************************
 *                                 Type Declaration                           *
 ******************************************************************************/
/******************************************************************************
 *                                  Implementation                            *
 ******************************************************************************/

/**
 * @fn Constructor
 * @brief
 * Constructor
 */
BaseShader::BaseShader(GLchar *vertShaderSrc, GLchar *fragShaderSrc)
    : m_vertexSrc(vertShaderSrc), m_fragmentSrc(fragShaderSrc)
{
}

/**
 * @fn ~BaseShader
 * @brief
 *  Destructor
 */
BaseShader::~BaseShader()
{
   destroyShader();
}

/**
 * @fn ~esLoadShader
 * @brief
 *  This method to load the shader.
 * return shader object ID
 */
GLuint BaseShader::esLoadShader(GLenum type, const GLchar *shaderSrc)
{
   GLuint shader;
  // GLint compiled;
   GLint compiled = 0;

   // Create the shader object
   shader = glCreateShader(type);

   if (shader == 0)
      return 0;

   // Load the shader source
   glShaderSource(shader, 1, &shaderSrc, NULL);

   // Compile the shader source code
   glCompileShader(shader);

   // Check the compile status
   glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

   if (!compiled)
   {
      GLint infoLen = 0;

      glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);

      if (infoLen > 1)
      {
         char *infoLog = (char *)malloc(sizeof(char) * infoLen);

         glGetShaderInfoLog(shader, infoLen, NULL, infoLog);
         //         printf ( "Error compiling shader:\n%s\n", infoLog );

         free(infoLog);
      }

      glDeleteShader(shader);
      return 0;
   }

   return shader;
}

/**
 * @fn ~initShader
 * @brief
 *  This method to create the vertex and fragment shader.
 * return programobjectID
 */
GLuint BaseShader::initShader()
{

   //   GLuint programObject;
   //GLint linked;
   GLint linked = 0;

   // Load the vertex shaders
   mVertexShaderId = esLoadShader(GL_VERTEX_SHADER, m_vertexSrc);
   if (mVertexShaderId == 0)
   {
      return 0;
   }

   // Load the fragment shaders
   mFragmentShaderId = esLoadShader(GL_FRAGMENT_SHADER, m_fragmentSrc);
   if (mFragmentShaderId == 0)
   {
      return 0;
   }

   // Create the program object
   mProgramObject = glCreateProgram();

   if (mProgramObject == 0)
   {
      return 0;
   }

   glAttachShader(mProgramObject, mVertexShaderId);
   glAttachShader(mProgramObject, mFragmentShaderId);

   // Link the program
   glLinkProgram(mProgramObject);

   // Check the link status
   glGetProgramiv(mProgramObject, GL_LINK_STATUS, &linked);

   if (!linked)
   {
      GLint infoLen = 0;

      glGetProgramiv(mProgramObject, GL_INFO_LOG_LENGTH, &infoLen);

      if (infoLen > 1)
      {
         char *infoLog = (char *)malloc(sizeof(char) * infoLen);

         glGetProgramInfoLog(mProgramObject, infoLen, NULL, infoLog);
         //         printf ( "Error linking program:\n%s\n", infoLog );

         free(infoLog);
      }

      glDeleteProgram(mProgramObject);
      return 0;
   }

   // Free up no longer needed shader resources
   glDeleteShader(mVertexShaderId);
   glDeleteShader(mFragmentShaderId);

   return mProgramObject;
}

/**
 * @fn ~destroyShader
 * @brief
 *  This method to clear the shader.
 * return clear status .
 */
void BaseShader::destroyShader()
{
   glDeleteProgram(mProgramObject);
   glDeleteShader(mFragmentShaderId);
   glDeleteShader(mVertexShaderId);
}
