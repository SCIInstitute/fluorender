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
//  

#ifndef MeshRenderer_h
#define MeshRenderer_h

#include <BaseRenderer.h>
#include <Color.h>
#include <ClippingBox.h>
#include <gl_types.h>
#include <glm/glm.hpp>
#include <vector>
#include <cstring>
#include <memory>

typedef struct _GLMmodel GLMmodel;
class MeshData;
class RenderView;
namespace fluo
{
	class Plane;
}
namespace flvr
{
	class VertexArray;
}
namespace flrd
{
	struct MeshRenderContext : public RenderContext
	{
		std::weak_ptr<MeshData> data;
		std::weak_ptr<RenderView> view;
		bool draw_wireframe = false;
		bool draw_integer = false;
	};
	class MeshRenderer : public BaseRenderer
	{
	public:
		MeshRenderer() {}

		void setContext(const std::shared_ptr<RenderContext>& settings) override {
			context_ = std::dynamic_pointer_cast<MeshRenderContext>(settings);
		}

		std::shared_ptr<RenderContext> getContext() override
		{
			return context_;
		}

		void render() override;

		std::string type() const override
		{
			return "MeshRenderer";
		}

	private:
		std::shared_ptr<MeshRenderContext> context_;

		//viewport
		GLint vp_[4];
		//data and display list
		GLMmodel* data_;
		//depth peeling
		int depth_peel_;	//0:no peeling; 1:peel positive; 2:peel both; -1:peel negative
		//clipping planes
		fluo::ClippingBox clipping_box_;
		//draw with clipping
		bool draw_clip_;
		int limit_;
		//matrices
		glm::mat4 m_mv_mat, m_proj_mat;
		//shading
		bool shading_;
		bool flat_shading_;
		double shading_strength_;
		double shading_shine_;
		//color vertex
		bool has_vertex_color_;
		//base color
		fluo::Color color_;
		float alpha_;
		//fog
		bool fog_;
		double m_fog_intensity;
		double m_fog_start;
		double m_fog_end;
		fluo::Color m_fog_color;
		//vertex buffer
		std::weak_ptr<flvr::VertexArray> va_model_;

	private:
		//draw
		void draw();
		void draw_wireframe();
		void draw_integer();

		void set_data(GLMmodel* data)
		{
			data_ = data;
		}
		GLMmodel* get_data()
		{
			return data_;
		}

		std::shared_ptr<flvr::VertexArray> GetOrCreateVertexArray(bool, bool);
		std::shared_ptr<flvr::VertexArray> GetVertexArray()
		{
			return va_model_.lock();
		}

		//set viewport
		void set_viewport(GLint vp[4])
		{
			memcpy(vp_, vp, sizeof(GLint) * 4);
		}

		//depth peeling
		void set_depth_peel(int peel) {depth_peel_ = peel;}
		int get_depth_peel() {return depth_peel_;}

		//clipping planes
		void set_clipping_box(const fluo::ClippingBox& box) { clipping_box_ = box; }
		void sync_clipping_box(const fluo::ClippingBox& box) { clipping_box_.SyncWorld(box); }

		//size limiter
		void set_limit(int val) {limit_ = val;}
		int get_limit() {return limit_;}

		//matrices
		void SetMatrices(glm::mat4 &mv_mat, glm::mat4 &proj_mat)
		{ m_mv_mat = mv_mat; m_proj_mat = proj_mat; }

		//alpha
		void set_alpha(float alpha)
		{ alpha_ = alpha; }
		float get_alpha()
		{ return alpha_; }
		//color
		void set_color(const fluo::Color& color)
		{
			color_ = color;
		}
		fluo::Color get_color()
		{
			return color_;
		}
		//effects
		void set_shading(bool val)
		{ shading_ = val; }
		bool get_shading()
		{ return shading_; }
		void set_flat_shading(bool val)
		{ flat_shading_ = val; }
		bool get_flat_shading()
		{ return flat_shading_; }
		void set_shading_strength(double val)
		{
			shading_strength_ = val;
		}
		double get_shading_strength()
		{
			return shading_strength_;
		}
		void set_shading_shine(double val)
		{
			shading_shine_ = val;
		}
		double get_shading_shine()
		{
			return shading_shine_;
		}
		void set_vertex_color(bool val)
		{ has_vertex_color_ = val; }
		bool get_vertex_color()
		{ return has_vertex_color_; }
		void set_fog(bool use_fog, double fog_intensity, double fog_start, double fog_end)
		{ fog_ = use_fog; m_fog_intensity = fog_intensity; m_fog_start = fog_start; m_fog_end = fog_end; }
		void set_fog_color(const fluo::Color& color)
		{ m_fog_color = color; }
		bool get_fog()
		{ return fog_; }
	};

} // End namespace flvr

#endif 
