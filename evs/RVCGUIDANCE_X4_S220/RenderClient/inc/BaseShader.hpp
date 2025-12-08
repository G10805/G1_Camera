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
 *  Module:             BaseShader.hpp
 *  Description:        BaseShader class
 *  Project Scope:      SmartCore 
 *
 *  Author:             chethan TC-->ctc@visteon.com
 *  Compiler/Assembler:
 *  Target Hardware:
 *  Date:               06-03-2023
 *
 ******************************************************************************/
#ifndef __BASE_SHADER_HPP__
#define __BASE_SHADER_HPP__
/******************************************************************************
 *                                 System Includes                            *
 ******************************************************************************/
#include <GLES2/gl2.h>
#include <EGL/egl.h>
/******************************************************************************
 *                                 Project Includes                           *
 ******************************************************************************/

#include "Window.hpp"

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
 *                                 Classes                                    *
 ******************************************************************************/

/**
 * @class BaseShader
 * @brief
 * This class is responsible to create and shader object.
 * singleton class.
 */
class BaseShader
{
public:
  /**
   * @fn Constructor
   * @brief
   * Constructor
   */
  BaseShader(GLchar *vertShaderSrc, GLchar *fragShaderSrc);
  /**
   * @fn ~BaseShader
   * @brief
   *  Destructor
   */
  virtual ~BaseShader();
  /**
   * @fn initShader
   * @brief
   *  This method to create the vertex and fragment shader.
   * return programobjectID
   */
  GLuint initShader();

protected:
  GLuint mProgramObject;

private:
  GLuint mFragmentShaderId;
  GLuint mVertexShaderId;
  /**
   * @fn ~esLoadShader
   * @brief
   *  This method to load the shader.
   * return shader object ID
   */
  GLuint esLoadShader(GLenum type, const char *shaderSrc);

private:
  /**
   * @fn ~destroyShader
   * @brief
   *  This method to clear the shader.
   * None.
   */
  void destroyShader();
  GLchar *m_vertexSrc;
  GLchar *m_fragmentSrc;
};

#endif //__BASE_SHADER_HPP__
