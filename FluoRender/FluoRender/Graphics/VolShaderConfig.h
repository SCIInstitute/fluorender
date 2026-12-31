//  
//  For more information, please see: http://software.sci.utah.edu
//  
//  The MIT License
//  
//  Copyright (c) 2026 Scientific Computing and Imaging Institute,
//  University of Utah.
//  
//  
//  Permission is hereby granted, free of charge, to any person obtaining a
//  copy of this software and associated documentation files (the "Software"),
//  to deal in the Software without restriction, including without limitation
//  the rights to use, copy, modify, merge, publish, distribute, sublicense,
//  and/or sell copies of the Software, and to permit persons to whom the
//  Software is furnished to do so, subject to the following conditions:
//  
//  The above copyright notice and this permission notice shall be included
//  in all copies or substantial portions of the Software.
//  
//  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
//  OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
//  THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
//  FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
//  DEALINGS IN THE SOFTWARE.

#ifndef VolShaderConfig_h
#define VolShaderConfig_h

#include <ShaderProgram.h>
#include <Vector4f.h>
#include <Vector4i.h>
#include <array>
#include <cstdint>
#include <memory>
#include <glm/glm.hpp>

class ShaderProgram;

namespace flvr
{
	struct VolShaderConfig
	{
		// Shader program selected during task construction.
		std::shared_ptr<ShaderProgram> shader;

		//switches
		bool shading_enabled = false;
		bool fog_enabled = false;
		int depth_peel_level = 0;
		bool gradient_enabled = false;
		bool has_mask = false;
		bool has_label = false;
		ColorMode main_color_mode = ColorMode::SingleColor;
		ColorMode mask_color_mode = ColorMode::SingleColor;
		RenderMode render_mode = RenderMode::Standard;
		int colormap_type = 0;
		ColormapProj colormap_proj = ColormapProj::Normal;
		bool solid = false;
		bool depth = false;

		// Lighting and shading
		fluo::Vector4f lighting1;             // Local param 0
		fluo::Vector4f lighting2;           // Local param 1

		// Transfer function
		fluo::Vector4f transfer1{ 0.0f };    // Local param 2
		fluo::Vector4f transfer2{ 0.0f };   // Local param 3

		// Volume spacing
		fluo::Vector4f spacing{ 0.0f };           // Local param 5

		// Colormap
		fluo::Vector4f colormap{ 0.0f };    // Local param 6

		// size
		fluo::Vector4f view_size{ 0.0f };        // Local param 7

		// Fog
		fluo::Vector4f fog{ 0.0f };               // Local param 8

		// Colors
		fluo::Vector4f color{ 0.0f };             // Local param 9
		fluo::Vector4f mask_color{ 0.0f };        // Local param 16
		fluo::Vector4f fog_color{ 0.0f };         // Local param 19

		// Clipping planes (local params 10-15)
		std::array<fluo::Vector4f, 6> clipping_planes{};

		// Gradient magnitude
		fluo::Vector4f gradient{ 0.0f };          // Local param 17

		// Alpha and luminance
		fluo::Vector4f alpha{ 0.0f };             // Local param 18

		// Colormap projection (local params 22-23)
		fluo::Vector4f radial_center{ 0.0f };
		fluo::Vector4f linear_plane1{ 0.0f };
		fluo::Vector4f linear_plane2{ 0.0f };

		// Time projection (unsigned integer local params 0-1)
		std::uint32_t time_index = 0;
		std::uint32_t time_count = 0;

		// Whether the corresponding projection uniforms are used.
		bool use_time_projection = false;
		bool use_projection0 = false;
		bool use_projection1 = false;

		// Shared transformation matrices
		glm::mat4 projection_matrix{ 1.0f }; // Matrix param 0
		glm::mat4 texture_matrix{ 1.0f };    // Matrix param 1
	};
}

#endif//VolShaderConfig_h