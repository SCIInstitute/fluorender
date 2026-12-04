/*
For more information, please see: http://software.sci.utah.edu

The MIT License

Copyright (c) 2026 Scientific Computing and Imaging Institute,
University of Utah.


Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the "Software"),
to deal in the Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, sublicense,
and/or sell copies of the Software, and to permit persons to whom the
Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included
in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
*/

#ifndef ViewRenderer_h
#define ViewRenderer_h

#include <BaseRenderer.h>
#include <memory>

class RenderView;
namespace flvr
{
	class Framebuffer;
}
namespace flrd
{
	struct ViewRenderContext : public RenderContext
	{
		std::weak_ptr<RenderView> view;
		bool clearFramebuffer = true;//from m_retain_finalbuffer in renderview
		bool loadUpdate = false;//from m_load_update in renderview
		bool restartLoop = true;
		bool interactive = false;
		bool lgChanged = true;
		bool resizing = false;
	};
	class ViewRenderer : public BaseRenderer
	{
	public:
		ViewRenderer() {}

		void setContext(const std::shared_ptr<RenderContext>& settings) override {
			context_ = std::dynamic_pointer_cast<ViewRenderContext>(settings);
		}

		std::shared_ptr<RenderContext> getContext() override
		{
			return context_;
		}

		void render() override;

		std::string type() const override
		{
			return "ViewRenderer";
		}

	private:
		std::shared_ptr<ViewRenderContext> context_;
		std::weak_ptr<RenderView> view_;

		//members from render view
		bool m_force_clear = false;
		//interactive state control
		bool m_interactive = false;//main control
		bool m_updating = false;
		bool m_resizing = false;

		bool m_drawing = false;
		int m_draw_type = 1;

	private:
		//entry point for drawing the view
		bool Draw();			//return if swap buffers
		void DrawDefault();		//draw the base fbo to default on canvas
		//pre draw and post draw actions
		void PreDraw();
		void PostDraw();
		//draw data
		void DrawData();		//draw volumes only
		void DrawDataPeel();	//draw volumes and meshes with depth peeling

		//draw calls used internally
		//different modes
		//mesh and volume
		void DrawMesh(int peel = 0);//0: no dp
									//1: draw depth after 15 (15)
									//2: draw mesh after 14 (14, 15)
									//3: draw mesh after 13 and before 15 (13, 14, 15)
									//4: draw mesh before 15 (at 14) (14, 15)
									//5: draw mesh at 15 (15)
		void DrawVolumes(int peel = 0); //0: no dep
										//1: draw volume befoew 15 (15)
										//2: draw volume after 15 (14, 15)
										//3: draw volume after 14 and before 15 (13, 14, 15)
										//4: same as 3 (14, 15)
										//5: same as 2 (15)
		//effect overlays
		void DrawOverlayScatteringMesh();
		void DrawOverlayShadowMesh(double darkenss);
		void DrawOverlayOutlineMesh();
		//get mesh effects and return strength/darkness
		bool CheckMeshShadowExist(double& val);
		bool CheckMeshOutlineExist();

		//draw quad for framebuffer texture
		void DrawViewQuad();

		//data elements
		void DrawBounds();
		//other data types
		void DrawAnnots();
		//rulers
		void DrawRulers();
		//cells
		void DrawCells();
		//tracks
		void DrawTracks();
		//draw view parts
		void DrawGradBg();
		void DrawGrid();
		void DrawClippingPlanes(flvr::FaceWinding face_winding);
		void DrawCamCtr();
		void DrawLegend();
		void DrawScaleBar();
		void DrawColormap();
		void DrawCropFrame();
		void DrawInfo(int nx, int ny, bool intactive);

		//painting
		void DrawBrushOutlines();
		void DrawBrushCircles(
			double cx, double cy,
			double r1, double r2,
			fluo::Color& color,
			glm::mat4& matrix);
		void GenerateBrushStrokes();
		void DrawBrushStrokes();

		//start loop update
		void StartLoopUpdate();
		void HaltLoopUpdate();

		//sort bricks after view change
		void SetSortBricks();

		//buffers
		std::string GetBufferName(const std::string& base, int sn = -1) const;
		void PrepareStereoFramebuffer();
		//framebuffer for final output including vr and lg
		void BindViewBaseFramebuffer();
		void ClearViewBaseFramebuffer();
		//vr buffers
		void DrawHologramFramebuffer();
		//draw out the framebuffer after composition
		std::shared_ptr<flvr::Framebuffer> PrepareDataFramebuffer(int nx, int ny);
		std::shared_ptr<flvr::Framebuffer> GetDataFramebuffer() const;
		void DrawDataFramebuffer();
		void DrawPeelBuffers();

		//transform
		void HandleProjection(int nx, int ny, bool vr = false);
		void HandleCamera(bool vr = false);
		//handle camera
		void GetCameraSettings(glm::vec3& eye, glm::vec3& center, glm::vec3& up);
		void GetCameraSettingsOrthoFligt(glm::vec3& eye, glm::vec3& center, float& dist) const;
		float GetDistancePerspFlight() const;

		//reset enlargement for capture
		void ResetEnlarge();

		//read pixels
		void ReadPixels(
			int chann, bool fp32,
			int& x, int& y, int& w, int& h,
			void** image);
		void ReadPixelsQuilt(
			int chann, bool fp32,
			int& x, int& y, int& w, int& h,
			void** image);

		void CalcFogRange();

	};
}

#endif//ViewRenderer_h