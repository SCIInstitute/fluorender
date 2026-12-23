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

#ifndef _RENDERVIEW_H_
#define _RENDERVIEW_H_

#include <TreeLayer.h>
#include <Size.h>
#include <Value.hpp>
#include <StopWatch.hpp>
#include <SpatialGrid.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <string>
#include <memory>
#include <optional>
#include <functional>

#define INIT_BOUNDS  1
#define INIT_CENTER  2
#define INIT_TRANSL  4
#define INIT_ROTATE  8
#define INIT_OBJ_TRANSL  16

//information bits
#define INFO_DISP	1
#define INFO_POS	2
#define INFO_FRAME	4
#define INFO_FPS	8
#define INFO_T		16
#define INFO_X		32
#define INFO_Y		64
#define INFO_Z		128

class XboxController;
class RenderViewPanel;
class BaseState;
class IdleState;
class MouseState;
class VolumeData;
class MeshData;
class AnnotData;
class VolumeGroup;
class MeshGroup;
class TrackGroup;
class RenderMixModeGuard;

namespace flvr
{
	class RenderTask;
	class MultiVolumeRenderer;
	class TextRenderer;
	enum class FaceWinding : int;
	class Framebuffer;
	enum class RenderMode : int;
	enum class ColormapProj : int;
	enum class ColorMode : int;
}
namespace flrd
{
	class CelpList;
	class RulerList;
	class Ruler;
}
namespace fluo
{
	enum class ClipPlane : int;
	class Quaternion;
}

enum class ChannelMixMode : int
{
	Layered = 1,
	Depth,
	CompositeAdd
};

enum class InteractiveMode : int
{
	Disabled,
	Viewport,			//1-normal viewing
	BrushSelect,		//2-painting
	BrushSelectUpdate,	//4-one-time rendering update in painting mode
	Clipplane,			//3-rotate clipping planes
	Ruler,				//5-ruler mode
	EditRulerPoint,		//6-edit ruler by moving point
	BrushRuler,			//7-paint with locator
	BrushRulerUpdate,	//8-same as 4, but for paint ruler mode
	MoveRuler,			//9-move ruler
	Grow,				//10-grow, click and hold to activate
	GrowRuler,			//12-grow with ruler
	RulerDelPoint,		//14-delete ruler point
	RulerLockPoint,		//11-lock ruler point for relaxing
	Pencil,				//13-pencil with multipoint ruler
	Magnet,				//15-edit ruler by magnet
	CropFrame,			//16-edit crop frame
	CenterClick			//17-center render view on click
};

class RenderView : public TreeLayer
{
public:
	RenderView();
	RenderView(RenderView& copy);
	virtual ~RenderView();

	//add new members here
	void Init();
	void StopWatchSample();
	double GetFps() const;
	void SetSortBricks();
	void SetPreDraw(bool val) { m_pre_draw = val; }
	bool GetPreDraw() const { return m_pre_draw; }
	void SetCapture(bool val) { m_capture = val; }
	bool GetCapture() const { return m_capture; }
	void SetCaptureFile(const std::wstring& filename) { m_cap_file = filename; }
	std::wstring GetCaptureFile() const { return m_cap_file; }
	void SetRetainFinalBuffer(bool val) { m_retain_finalbuffer = val; }
	bool GetRetainFinalBuffer() const { return m_retain_finalbuffer; }
	void SetDrawInfo(int val) { m_draw_info = val; }
	int GetDrawInfo() const { return m_draw_info; }
	double GetScaleFactor() const { return m_scale_factor; }
	bool GetPinCameraCenter() const { return m_pin_rot_ctr; }
	double GetCameraCenterSize() const { return m_camctr_size; }
	int GetColormapDisp() const { return m_colormap_disp; }
	void CalcFogRange();

	//layer list
	std::vector<std::shared_ptr<TreeLayer>>& GetLayerList() { return m_layer_list; }
	//reload volume list
	void SetVolumeListDirty(bool bval = true) { m_volume_list_dirty = bval; }
	bool GetVolumeListDirty() const { return m_volume_list_dirty; }
	std::vector<std::weak_ptr<VolumeData>>& GetVolumeList() { return m_volume_list; }
	//reload mesh list
	void SetMeshListDirty(bool bval = true) { m_mesh_list_dirty = bval; }
	bool GetMeshListDirty() const { return m_mesh_list_dirty; }
	std::vector<std::weak_ptr<MeshData>>& GetMeshList() { return m_mesh_list; }
	//annot list
	void SetAnnotListDirty(bool bval = true) { m_annot_list_dirty = bval; }
	bool GetAnnotListDirty() const { return m_annot_list_dirty; }
	std::vector<std::weak_ptr<AnnotData>>& GetAnnotList() { return m_annot_list; }
	//current volume
	std::shared_ptr<VolumeData> GetCurrentVolume() const { return m_cur_vol.lock(); }
	std::shared_ptr<VolumeData> GetDepthVolume() const
	{
		auto vd = GetCurrentVolume();
		if (!vd && !m_volume_list.empty())
			return m_volume_list[0].lock();
		return vd;
	}
	bool GetAnyVolumeInMip();
	std::vector<std::weak_ptr<VolumeData>> GetVolumesWithShading();
	std::vector<std::weak_ptr<VolumeData>> GetVolumesWithShadow();
	std::vector<std::weak_ptr<VolumeData>> GetVolumesWithOutline();

	//task list
	void SetTaskListDirty(bool bval = true) { m_task_list_dirty = bval; }
	bool GetTaskListDirty() const { return m_task_list_dirty; }
	void SetCurrentTask(size_t idx) { m_current_task = idx; }
	size_t GetCurrentTask() const { return m_current_task; }
	bool TaskListFinished() const { return m_current_task + 1 >= m_task_list.size(); }
	std::vector<std::unique_ptr<flvr::RenderTask>>& GetTaskList() { return m_task_list; }
	void SetUpdateLoopStarted(bool bval = true) { m_update_loop_started = bval; }
	bool GetUpdateLoopStarted() const { return m_update_loop_started; }
	void SetUpdateLoopRunning(bool bval = true) { m_update_loop_running = bval; }
	bool GetUpdateLoopRunning() const { return m_update_loop_running; }
	int GetFinishedBrickNum() const { return 0; }

	//spatial grid
	void SetSpatialGridDirty(bool bval = true) { m_spatial_grid_dirty = bval; }
	bool GetSpatialGridDirty() { return m_spatial_grid_dirty; }
	fluo::SpatialGrid& GetSpatialGrid() { return m_spatial_grid; }

	//openxr
	bool GetUseOpenXr() const { return m_use_openxr; }
	int GetVrEyeIndex() const { return m_vr_eye_idx; }
	void SwapVrEyeIndex() { m_vr_eye_idx = !m_vr_eye_idx; }

	//toggle hiding/displaying
	void SetDrawAll(bool bval = true) { m_draw_all = bval; }
	void ToggleDrawAll() { m_draw_all = !m_draw_all; }
	bool GetDrawAll() const { return m_draw_all; }

	bool GetDrawCameraCenter() const { return m_draw_camctr; }
	bool GetDrawLegend() const { return m_draw_legend; }
	bool GetDrawCropFrame() const { return m_draw_crop_frame; }
	bool GetDrawBrush() const
	{
		return m_draw_brush &&
			PointInView();
	}
	//determine if point in current view
	bool PointInView() const
	{
		if (old_mouse_X < m_client_x ||
			old_mouse_X > m_client_x +
			m_client_w * m_dpi_factor ||
			old_mouse_Y < m_client_y ||
			old_mouse_Y > m_client_y +
			m_client_h * m_dpi_factor)
			return false;
		else
			return true;
	}
	bool GetPaintEnabled() const { return m_paint_enable; }
	bool GetDrawBrushStrokes() const { return m_draw_brush_strokes; }

	//camera
	void SetModelView(const glm::mat4& mat) { m_mv_mat = mat; }
	glm::mat4 GetModelView() const { return m_mv_mat; }
	void SetProjection(const glm::mat4& mat) { m_proj_mat = mat; }
	glm::mat4 GetProjection() const { return m_proj_mat; }
	fluo::Transform GetInvOffsetMat() const { return m_offset_tf; };
	glm::mat4 ComputeObjectMat() const;
	glm::mat4 ComputeDrawMat() const;
	glm::mat4 ComputeInverseMat() const;
	glm::mat4 ComputeDrawWorldMat() const;
	fluo::Vector ComputeSideVec() const;

	//interactive mode
	InteractiveMode GetInteractiveMode() const { return m_int_mode; }
	//interactive
	void SetInteractive(bool val = false) { m_interactive = val; }
	bool GetInteractive() const { return m_interactive; }

	//resizing
	void ResetResizing() { if (m_resizing) m_resizing = false; }
	//enlarge output image
	void SetEnlarge(bool value);
	bool GetEnlarge() const { return m_enlarge; }
	void SetKeepEnlarge(bool value) { m_keep_enlarge = value; }
	bool GetKeepEnlarge() const { return m_keep_enlarge; }
	void ResetEnlarge() { if (m_enlarge) m_enlarge = false; }
	void SetEnlargeScale(double value);
	double GetEnlargeScale() const { return m_enlarge_scale; }
	void SetGLSizeEnlarged()
	{
		if (m_enlarge)
			m_gl_size = Size2D(static_cast<int>(std::round(m_size.w() * m_enlarge_scale)),
				static_cast<int>(std::round(m_size.h() * m_enlarge_scale)));
		else
			m_gl_size = m_size;
	}
	void GetPixelRect(int& x, int& y, int& w, int& h);

	//handle
	void SetHandle(void* hWnd) { m_hWnd = hWnd; }
	void* GetHandle() { return m_hWnd; }
	//set render view panel
	void SetRenderViewPanel(RenderViewPanel* panel);

	//size
	void SetSize(const Size2D size);
	Size2D GetSize() const { return m_size; }
	void ResetSize();
	Size2D GetCanvasSize() const;
	Size2D GetRenderSize() const;
	Size2D GetGLSize() const;
	void SetClient(int x, int y, int w, int h) { m_client_x = x; m_client_y = y; m_client_w = w; m_client_h = h; }
	void SetDpiFactor(double factor) { m_dpi_factor = factor; }
	double GetDpiFactor() const { return m_dpi_factor; }
	std::string GetOGLVersion() const;

	//mouse position
	int GetMouseX() const { return old_mouse_X; }
	int GetMouseY() const { return old_mouse_Y; }
	int GetPreviousMouseX() const { return prv_mouse_X; }
	int GetPreviousMouseY() const { return prv_mouse_Y; }
	int GetMouseClientX() { return m_mouse_x; }
	int GetMouseClientY() { return m_mouse_y; }

	//clear paint
	void SetClearPaint(bool bval) { m_clear_paint = bval; }
	bool GetClearPaint() const { return m_clear_paint; }

	//recalculate view according to object bounds
	void InitView(unsigned int type = INIT_BOUNDS);

	//Clear all layers
	void ClearAll();
	void Clear();
	void ClearVolList();
	void ClearMeshList();

	ChannelMixMode GetChannelMixMode() const { return m_channel_mix_mode; }
	void SetChannelMixMode(ChannelMixMode mode) { m_channel_mix_mode = mode; }
	void UpdateChannelMixMode(ChannelMixMode mode, fluo::ValueCollection& vc);

	//data management
	int GetAny();
	int GetDispVolumeNum();
	int GetAllVolumeNum() const;
	int GetMeshNum();
	int GetGroupNum() const;
	int GetLayerNum() const;
	std::shared_ptr<VolumeData> GetAllVolumeData(int index) const;
	std::shared_ptr<VolumeData> GetDispVolumeData(int index);
	std::shared_ptr<MeshData> GetMeshData(int index);
	std::shared_ptr<TreeLayer> GetLayer(int index) const;
	std::optional<std::reference_wrapper<flvr::MultiVolumeRenderer>> GetMultiVolumeData() const;
	std::shared_ptr<VolumeData> GetVolumeData(const std::wstring &name) const;
	std::shared_ptr<MeshData> GetMeshData(const std::wstring &name) const;
	std::shared_ptr<AnnotData> GetAnnotData(const std::wstring &name) const;
	std::shared_ptr<VolumeGroup> GetGroup(const std::wstring &name) const;
	std::shared_ptr<VolumeGroup> GetGroup(int index) const;
	std::shared_ptr<VolumeGroup> GetGroup(const std::shared_ptr<VolumeData>& vd) const;
	std::shared_ptr<MeshGroup> GetMGroup(const std::wstring &str) const;
	int GetMeshIndex(const std::shared_ptr<MeshData>& md) const;
	//add
	std::shared_ptr<VolumeGroup> AddVolumeData(const std::shared_ptr<VolumeData>& vd, const std::wstring &group_name = L"");
	void AddMeshData(const std::shared_ptr<MeshData>& md);
	void AddAnnotData(const std::shared_ptr<AnnotData>& ann);
	std::wstring AddGroup(const std::wstring& str, const std::wstring& prev_group = L"");
	std::shared_ptr<VolumeGroup> AddOrGetGroup();
	std::wstring AddMGroup(const std::wstring& str);
	std::shared_ptr<MeshGroup> AddOrGetMGroup();
	//remove
	void RemoveVolumeData(const std::wstring &name);
	void ReplaceVolumeData(const std::wstring &name, const std::shared_ptr<VolumeData>& dst);
	void RemoveMeshData(const std::wstring &name);
	void RemoveAnnotData(const std::wstring &name);
	void RemoveGroup(const std::wstring &name);
	//isolate
	void Isolate(int type, const std::wstring& name);
	void ShowAll();
	//move
	void MoveLayerinView(const std::wstring &src_name, const std::wstring &dst_name);
	//move volume
	void MoveLayerinGroup(const std::wstring &group_name, const std::wstring &src_name, const std::wstring &dst_name);
	void MoveLayertoView(const std::wstring &group_name, const std::wstring &src_name, const std::wstring &dst_name);
	void MoveLayertoGroup(const std::wstring &group_name, const std::wstring &src_name, const std::wstring &dst_name);
	void MoveLayerfromtoGroup(const std::wstring &src_group_name, const std::wstring &dst_group_name, const std::wstring &src_name, const std::wstring &dst_name);
	//move mesh
	void MoveMeshinGroup(const std::wstring &group_name, const std::wstring &src_name, const std::wstring &dst_name);
	void MoveMeshtoView(const std::wstring &group_name, const std::wstring &src_name, const std::wstring &dst_name);
	void MoveMeshtoGroup(const std::wstring &group_name, const std::wstring &src_name, const std::wstring &dst_name);
	void MoveMeshfromtoGroup(const std::wstring &src_group_name, const std::wstring &dst_group_name, const std::wstring &src_name, const std::wstring &dst_name);
	//
	void PopVolumeList();
	//reorganize layers in view
	void OrganizeLayers();
	//randomize color
	void RandomizeColor();

	//camera operations
	fluo::Vector GetTranslations() const;
	void SetTranslations(const fluo::Vector& val);
	fluo::Quaternion GetZeroQuat() const { return m_cam_zero_q; }
	void SetZeroQuat(const fluo::Quaternion& val) { m_cam_zero_q = val; }
	fluo::Quaternion GetRotQuat() const { return m_cam_q; }
	fluo::Vector GetRotations() const;
	void SetRotations(const fluo::Vector& val, bool notify);
	int GetOrientation() const;//same as the indices in the view panel
	void SetZeroRotations() { m_cam_zero_q = m_cam_q; }
	fluo::Vector ResetZeroRotations();
	fluo::Point GetCenters() const;
	void SetCenters(const fluo::Point& val);
	double GetCenterEyeDist() const { return m_distance; }
	void SetCenterEyeDist(double dist) { m_distance = dist; }
	double ComputeCenterEyeDist() const { return m_radius / tan(d2r(m_aov / 2.0)) / m_scale_factor; }
	double GetInitDist() const { return m_init_dist; }
	void SetInitDist(double dist) { m_init_dist = dist; }
	double GetRadius() const { return m_radius; }
	void SetRadius(double r) { m_radius = r; }
	fluo::BBox GetBounds() const { return m_bounds; }
	void SetCenter();
	double Get121ScaleFactor() const;
	void SetScale121();
	void SetPinRotCenter(bool, bool);
	void ComputeOrtho(double aspect)
	{
		m_ortho_left = -m_radius * aspect / m_scale_factor;
		m_ortho_right = -m_ortho_left;
		m_ortho_bottom = -m_radius / m_scale_factor;
		m_ortho_top = -m_ortho_bottom;
	}
	fluo::Vector GetCameraTranslation() const { return m_cam_trans; }
	void SetCameraTranslation(const fluo::Vector& t) { m_cam_trans = t; }
	fluo::Vector GetCameraUp() const { return m_cam_up; }
	fluo::Point GetCameraCenter() const { return m_cam_ctr; }
	glm::mat4 ComputePerspectiveProjection(double aspect) const {
		return glm::perspective(glm::radians(m_aov), aspect, m_near_clip, m_far_clip);
	}
	glm::mat4 ComputeOrthographicProjection() const {
		return glm::ortho(m_ortho_left, m_ortho_right, m_ortho_bottom, m_ortho_top,
		-m_far_clip / 100.0, m_far_clip);
	}
	void GetCameraSettings(glm::vec3& eye, glm::vec3& center, glm::vec3& up);

	//object operations
	fluo::Point GetObjCenters() const;
	void SetObjCenters(const fluo::Point& val);
	fluo::Vector GetObjRot() const;
	void SetObjRot(const fluo::Vector& val);
	void SetOffset();
	fluo::Vector GetObjCtrOff() const;
	void SetObjCtrOff(const fluo::Vector& val);
	fluo::Vector GetObjRotCtrOff() const;
	void SetObjRotCtrOff(const fluo::Vector& val);
	fluo::Vector GetObjRotOff() const;
	void SetObjRotOff(const fluo::Vector& val);
	void SetOffsetTransform(const fluo::Transform& tf);
	fluo::Vector GetObjTrans() const;
	void SetObjTrans(const fluo::Vector& val);
	void SetRotLock(bool mode) { m_rot_lock = mode; }
	bool GetRotLock() const { return m_rot_lock; }
	//lock cam center
	fluo::Point GetLockCenter() const { return m_lock_center; }
	void SetLockCamObject(bool bval) { m_lock_cam_object = bval; }
	bool GetLockCamObject() const { return m_lock_cam_object; }
	void SetLockCenter();
	void SetLockCenterVol();
	void SetLockCenterRuler();
	void SetLockCenterSel();

	//camera properties
	void CopyCamera(const std::shared_ptr<RenderView>& src);
	bool GetPersp() const { return m_persp; }
	void SetPersp(bool persp) { m_persp = persp; }
	int GetCamMode() const { return m_cam_mode; }
	void SetCamMode(int mode);
	double GetAov() const { return m_aov; }
	void SetAov(double aov) { m_aov = aov; }
	double GetNearClip() const { return m_near_clip; }
	void SetNearClip(double nc) { m_near_clip = nc; }
	double GetFarClip() const { return m_far_clip; }
	void SetFarClip(double fc) { m_far_clip = fc; }
	fluo::Ray GetViewRay() const;
	double GetOrthoLeft() const { return m_ortho_left; }
	double GetOrthoRight() const { return m_ortho_right; }
	double GetOrthoTop() const { return m_ortho_top; }
	double GetOrthoBottom() const { return m_ortho_bottom; }

	//force clear
	void SetForceClear(bool val) { m_force_clear = val; m_retain_finalbuffer = !val; }
	bool GetForceClear() const { return m_force_clear; }

	//background color
	fluo::Color GetBackgroundColor() const { return m_bg_color; }
	fluo::Color GetTextColor() const;
	void SetBackgroundColor(const fluo::Color &color);

	//disply modes
	void SetFog(bool b = true) { m_use_fog = b; }
	bool GetFog() const { return m_use_fog; }
	void SetFogIntensity(double i) { m_fog_intensity = i; }
	double GetFogIntensity() const { return m_fog_intensity; }
	//movie capture
	void Set3DRotCapture(double start_angle,
		double end_angle,
		double step,
		int frames,
		int rot_axis,
		const std::wstring &cap_file,
		bool rewind,
		int len);
	//time sequence data
	void Set4DSeqCapture(const std::wstring &cap_file, int begin_frame, int end_frame, bool rewind);
	//batch files
	void Set3DBatCapture(const std::wstring &cap_file, int begin_frame, int end_frame);
	//parameter recording/capture
	void SetParamCapture(const std::wstring &cap_file, int begin_frame, int end_frame, bool rewind);
	//set parameters
	void SetParams(double t);
	//reset and stop
	void StopMovie();
	//4d movie frame calculation
	void Get4DSeqRange(int &start_frame, int &end_frame);
	void Set4DSeqFrame(int frame, int start_frame, int end_frame, bool rewind);
	void UpdateVolumeData(int frame, const std::shared_ptr<VolumeData>& vd);
	void UpdateMeshData(int frame, const std::shared_ptr<MeshData>& md);
	void ReloadVolumeData(int frame);
	void ReloadMeshData(int frame);
	//3d batch file calculation
	void Get3DBatRange(int &start_frame, int &end_frame);
	void Set3DBatFrame(int frame, int start_frame, int end_frame, bool rewind);
	int GetFrameNumType() { return m_frame_num_type; }
	int GetParamCurrentFrame() { return m_param_cur_num; }
	int GetSeqCurrentFrame() { return m_tseq_cur_num; }

	//frame for capturing
	void EnableCropFrame() { m_draw_crop_frame = true; }
	void DisableCropFrame() { m_draw_crop_frame = false; };
	void CalcCropFrame();

	//scale bar
	void SetScalebarDisp(int disp) { m_scalebar_disp = disp; }
	int GetScalebarDisp() const { return m_scalebar_disp; }
	void SetScaleBarLen(double len) { m_sb_length = len; }
	double GetScaleBarLen() const { return m_sb_length; }
	void SetSBText(const std::wstring text) { m_sb_text = text; }
	std::wstring GetScaleBarText() { return m_sb_text; }
	void SetScaleBarHeight(double val) { m_sb_height = val; }

	//gamma settings
	fluo::Color GetGammaColor() const { return m_gamma; }
	void SetGammaColor(fluo::Color gamma) { m_gamma = gamma; }
	//brightness adjustment
	fluo::Color GetBrightness() const { return m_brightness; }
	void SetBrightness(fluo::Color brightness) { m_brightness = brightness; }
	//hdr settings
	fluo::Color GetHdr() const { return m_hdr; }
	void SetHdr(fluo::Color hdr) { m_hdr = hdr; }
	//sync values
	bool GetSync(int i) const { if (i >= 0 && i < 3) return m_sync[i]; else return false; }
	void SetSync(int i, bool val) { if (i >= 0 && i < 3) m_sync[i] = val; }

	//inteactive mode selection
	InteractiveMode GetIntMode() const { return m_int_mode; }
	void SetIntMode(InteractiveMode val);

	//set use 2d rendering results
	void SetPaintUse2d(bool use2d);
	bool GetPaintUse2d() const;

	//brush properties
	//change display
	void ChangeBrushSize(int value, bool ctrl);

	//set clip mode
	void SetClipRotMode(int mode);
	int GetClipRotMode() const { return m_clip_rot_mode; }

	void ResetAllClipValues();
	//sync
	virtual void SyncClippingBoxes(const fluo::ClippingBox& cb) override;
	//clip size
	virtual void SetClipValue(fluo::ClipPlane i, int val) override;
	virtual void SetClipValues(fluo::ClipPlane i, int val1, int val2) override;
	virtual void SetClipValues(const std::array<int, 6>& vals) override;
	virtual void ResetClipValues() override;
	virtual void ResetClipValues(fluo::ClipPlane i) override;
	//clip rotation
	virtual void SetClipRotation(int i, double val) override;
	virtual void SetClipRotation(const fluo::Vector& euler) override;
	virtual void SetClipRotation(const fluo::Quaternion& q) override;
	//clip distance
	virtual void SetLink(fluo::ClipPlane i, bool link) override;
	virtual void ResetLink() override;
	virtual void SetLinkedDist(fluo::ClipPlane i, int val) override;

	//interpolation
	void SetIntp(bool mode) { m_intp = mode; }
	bool GetIntp() const { return m_intp; }

	//rulers
	std::optional<std::reference_wrapper<flrd::RulerList>> GetRulerList() const;
	void SetCurRuler(const std::shared_ptr<flrd::Ruler>& ruler);
	std::shared_ptr<flrd::Ruler> GetCurRuler() const;

	//track map file
	int GetTrackFileExist(bool save);//0:no trace group; 1:trace groups exists not saved; 2:saved
	std::optional<std::reference_wrapper<TrackGroup>> GetTrackGroup() const;
	std::wstring GetTrackGroupFile() const;
	void CreateTrackGroup();
	TrackGroup* GetTrackGroup() { return m_track_group.get(); }
	int LoadTrackGroup(const std::wstring& filename);
	int SaveTrackGroup(const std::wstring& filename);
	void ExportTrackGroup(const std::wstring& filename, unsigned int id);
	void GetTraces(bool update = false) const;

	void RotateClips();

	//mouse position
	void SetMousePos(int x, int y) { m_mouse_x = x; m_mouse_y = y; }

	//process idle
	void ProcessIdle(IdleState& state);
	//process mouse
	void ProcessMouse(MouseState& state);

	//volume properties
	void SetGammaEnable(bool);
	void SetGamma(double val, bool set_this = true);
	void SetBoundaryEnable(bool);
	void SetBoundaryLow(double, bool set_this = true);
	void SetBoundaryHigh(double, bool set_this = true);
	void SetBoundaryMax(double val);
	void SetMinMaxEnable(bool);
	void SetLowOffset(double, bool set_this = true);
	void SetHighOffset(double, bool set_this = true);
	void SetThreshEnable(bool);
	void SetLeftThresh(double, bool set_this = true);
	void SetRightThresh(double, bool set_this = true);
	void SetLuminanceEnable(bool);
	void SetLuminance(double, bool set_this = true);
	void SetAlphaEnable(bool);
	void SetAlpha(double, bool set_this = true);
	void SetShadingEnable(bool);
	void SetShadingStrength(double);
	void SetShadingShine(double);
	void SetShadowEnable(bool);
	void SetShadowIntensity(double);
	void SetSampleRateEnable(bool);
	void SetSampleRate(double, bool set_this = true);

	void SetColormapDisp(bool disp);
	void SetColormapValues(double low, double high);
	void SetColormapInv(double val);
	void SetColormap(int value);
	void SetColormapProj(flvr::ColormapProj value);
	void SetRenderMode(flvr::RenderMode mode);
	void SetAlphaPower(double val);
	void SetNR(bool val);
	void SetInterpolate(bool mode);
	void SetInvert(bool mode);
	void SetTransparent(bool val);

	//mask mode
	void SetMainMaskMode(flvr::ColorMode mode);
	void SetMaskMode(flvr::ColorMode mode);

private:
	//capture modes
	bool m_capture;
	bool m_capture_rotat;
	bool m_capture_rotate_over;
	bool m_capture_tsequ;
	bool m_capture_bat;
	bool m_capture_param;
	//begin and end frame
	int m_begin_frame;
	int m_begin_play_frame;//frame number when the play button is clicked
	int m_end_frame;
	int m_end_all_frame;//end of all frames
	//counters
	int m_tseq_cur_num;
	int m_tseq_prv_num;
	int m_frame_num_type;//0:tseq;1:param
	int m_param_cur_num;
	int m_total_frames;
	//file name for capturing
	std::wstring m_cap_file;
	//folder name for 3d batch
	std::wstring m_bat_folder;
	//hud
	bool m_retain_finalbuffer;	//sometimes we don't redraw everything,
								//just use the final buffer from last draw
	bool m_draw_camctr;
	double m_camctr_size;
	int m_draw_info;
	bool m_load_update;
	bool m_draw_crop_frame;
	bool m_draw_legend;
	int m_colormap_disp;//0-no display; 1-color map; 2-with text
	bool m_mouse_focus;
	//current volume
	std::weak_ptr<VolumeData> m_cur_vol;
	std::weak_ptr<VolumeData> m_cur_vol_save;
	//clipping settings
	int m_clip_rot_mode;//0-normal; 1-ortho planes; 2-rot difference
	//scale bar
	int m_scalebar_disp;//0-no display; 1-length; 2-with text
	double m_sb_length;
	int m_sb_unit;
	std::wstring m_sb_text;
	std::wstring m_sb_num;
	double m_sb_height;
	//ortho size
	double m_ortho_left;
	double m_ortho_right;
	double m_ortho_bottom;
	double m_ortho_top;
	//scale factor
	double m_scale_factor;
	//scale mode
	int m_scale_mode;//zoom ratio meaning: 0-view; 1-pixel; 2-data(pixel*xy spc)
	//pin rotation center
	bool m_pin_rot_ctr;//enable auto compute of rot center based on data
	bool m_update_rot_ctr;//rot center needs update
	double m_pin_pick_thresh;//ray casting threshold value
	fluo::Point m_pin_ctr;//the center point for view rotation

private:
	//new members added here
	bool m_render_init = false;
	fluo::StopWatch m_frame_timer;

	//real data list
	std::vector<std::shared_ptr<TreeLayer>> m_layer_list;
	//linearized lists of data
	bool m_volume_list_dirty = true;
	std::vector<std::weak_ptr<VolumeData>> m_volume_list;
	bool m_mesh_list_dirty = true;
	std::vector<std::weak_ptr<MeshData>> m_mesh_list;
	bool m_annot_list_dirty = true;
	std::vector<std::weak_ptr<AnnotData>> m_annot_list;

	//render task list for streamed rendering
	bool m_task_list_dirty = true;
	std::vector<std::unique_ptr<flvr::RenderTask>> m_task_list;
	size_t m_current_task = 0;
	bool m_update_loop_started = false;
	bool m_update_loop_running = false;

	//spatial grid for rendering volume data
	bool m_spatial_grid_dirty = true;
	fluo::SpatialGrid m_spatial_grid;

	void* m_hWnd;
	RenderViewPanel* m_render_view_panel;
	Size2D m_canvas_size;//size from wxwidgets window
	Size2D m_size;//size with dpi factor
	Size2D m_gl_size;//actual render size
	double m_dpi_factor;
	std::string m_GLversion;

	ChannelMixMode m_channel_mix_mode;

	//ruler list
	std::unique_ptr<flrd::RulerList> m_ruler_list;
	std::shared_ptr<flrd::Ruler> m_cur_ruler;
	//traces
	std::unique_ptr<TrackGroup> m_track_group;
	//multivolume
	std::unique_ptr<flvr::MultiVolumeRenderer> m_mvr;
	//initializaion
	bool m_initialized;
	bool m_init_view;
	//bg color
	fluo::Color m_bg_color;
	fluo::Color m_bg_color_inv;
	//frustrum
	double m_aov;
	double m_near_clip;
	double m_far_clip;
	//interpolation
	bool m_intp;

	//interactive modes
	InteractiveMode m_int_mode;
	int m_crop_type;
	bool m_force_clear;
	bool m_grow_on;//flag for grow is currently on for idle events
	//resizing
	bool m_resizing = false;
	//brush tools
	bool m_draw_brush;
	bool m_paint_enable;
	bool m_draw_brush_strokes;
	//paint buffer
	bool m_clear_paint;

	//interactive state control
	bool m_interactive;//main control

	//camera controls
	bool m_persp;
	int m_cam_mode;//changed free to camera operation mode: 0-global; 1-flight;
	//camera distance
	double m_distance;
	double m_init_dist;
	//camera translation
	fluo::Vector m_cam_trans;
	//camera rotation
	fluo::Vector m_cam_rot;
	//zero camera rotation
	fluo::Vector m_cam_rot_zero;
	//double m_zrotx, m_zroty, m_zrotz;
	//camera center
	fluo::Point m_cam_ctr;
	//double m_ctrx, m_ctry, m_ctrz;
	fluo::Quaternion m_cam_q;
	fluo::Quaternion m_cam_zero_q;//zero rotation
	fluo::Vector m_cam_up;
	mutable fluo::Vector m_cam_head;

	//object center
	fluo::Point m_obj_ctr;
	//object rotation
	fluo::Vector m_obj_rot;
	//flag for using offset values
	bool m_offset;
	//obj center offset (for registration currently)
	fluo::Vector m_obj_ctr_off;
	//obj rotation center offset
	fluo::Vector m_obj_rot_ctr_off;
	//obj rotation offset (for registration currently)
	fluo::Vector m_obj_rot_off;
	//offset transform
	fluo::Transform m_offset_tf;
	//object translation
	fluo::Vector m_obj_trans;
	//rotation lock
	bool m_rot_lock;

	//lock on object
	bool m_lock_cam_object;
	fluo::Point m_lock_center;
	bool m_pick_lock_center;

	//object bounding box
	fluo::BBox m_bounds;
	double m_radius;

	//draw controls
	bool m_draw_all;

	//fog
	bool m_use_fog;
	double m_fog_intensity;
	double m_fog_start;
	double m_fog_end;

	//movie properties
	double m_init_angle;
	double m_start_angle;
	double m_end_angle;
	double m_cur_angle;
	double m_step;
	int m_rot_axis; //0-X; 1-Y; 2-Z;
	int m_movie_seq;
	bool m_rewind;
	int m_stages; //0-moving to start angle; 1-moving to end; 2-rewind
	bool m_4d_rewind;

	//post image processing
	fluo::Color m_gamma;
	fluo::Color m_brightness;
	fluo::Color m_hdr;
	bool m_sync[3];//for rgb

	//for selection
	bool m_pick = false;

	//mask
	bool m_main_mode_flag = false;
	bool m_mask_mode_flag = false;
	bool m_clear_mask = false;
	bool m_save_mask = false;

	//move view
	bool m_move_left = false;
	bool m_move_right = false;
	bool m_move_up = false;
	bool m_move_down = false;
	//move time
	bool m_tseq_forward = false;
	bool m_tseq_backward = false;
	//move clip
	bool m_clip_up = false;
	bool m_clip_down = false;
	//full cell
	bool m_cell_full = false;
	//link cell
	bool m_cell_link = false;
	//new cell id
	bool m_cell_new_id = false;
	//comp include
	bool m_comp_include = false;
	//comp exclude
	bool m_comp_exclude = false;
	//relax ruler
	bool m_ruler_relax = false;

	//predraw in streaming mode
	bool m_pre_draw = false;

	//glm matrices
	glm::mat4 m_mv_mat;
	glm::mat4 m_proj_mat;
	glm::mat4 m_tex_mat = glm::mat4(1.0);

	//enlargement
	bool m_keep_enlarge;
	bool m_enlarge;
	double m_enlarge_scale;

	//nodraw count
	int m_nodraw_count;

	//VolumeLoader m_loader;
	bool m_load_in_main_thread;

	int m_res_mode;

	//enable vr
	bool m_use_openxr;
	int m_vr_eye_idx;//0: left; 1: right

	//mouse position
	int old_mouse_X, old_mouse_Y;
	int prv_mouse_X, prv_mouse_Y;

	//mouse position (client)
	int m_mouse_x;
	int m_mouse_y;
	//client
	int m_client_x;
	int m_client_y;
	int m_client_w;
	int m_client_h;

#if defined(_WIN32) && defined(USE_XINPUT)
	std::unique_ptr<XboxController> m_controller;
	bool m_control_connected;
#endif

private:
	//different volume drawing modes
	void DrawVolumesStandardDepth(const std::vector<std::weak_ptr<VolumeData>> &list, int peel = 0);
	void DrawVolumesMipDepth(const std::vector<std::weak_ptr<VolumeData>> &list, int peel = 0);
	void DrawVolumesComp(const std::vector<std::weak_ptr<VolumeData>> &list, int peel = 0);
	void DrawVolumeCompMip(const std::weak_ptr<VolumeData>& vd, int peel = 0);
	void DrawVolumeCompStandard(const std::weak_ptr<VolumeData>& vd, int peel = 0);
	//effect overlays
	void DrawOverlayShadingVolume(const std::vector<std::weak_ptr<VolumeData>>& list);
	void DrawOverlayScatteringVolume(const std::vector<std::weak_ptr<VolumeData>>& list);
	void DrawOverlayShadowVolume(const std::vector<std::weak_ptr<VolumeData>>& list);
	void DrawOverlayOutlineVolume(const std::vector<std::weak_ptr<VolumeData>>& list);

	//depth
	double CalcZ(double z);

	fluo::Quaternion Trackball(double dx, double dy);
	void Q2A();
	void A2Q();

	//brush states update
	bool UpdateBrushState(IdleState& state);

	//selection
	void Pick(BaseState& state);
	bool PickMesh(BaseState& state);
	bool PickVolume(BaseState& state);
	void SetCompSelection(fluo::Point& p, int mode);//node: 0-exclusive; 1-add or remove

	//find crop frame
	int HitCropFrame(fluo::Point& mp);
	void ChangeCropFrame(fluo::Point& mp);

	void switchLevel(const std::shared_ptr<VolumeData>& vd);

	//controller interactions
	void ControllerMoveHorizontal(double dval, int nx, int ny);
	void ControllerZoomDolly(double dval, int nx, int ny);
	void ControllerRotate(double dx, double dy, int nx, int ny);
	void ControllerPan(double dx, double dy, int nx, int ny);
	void GrabRotate(const glm::mat4& pose);

};

class ChannelMixModeGuard
{
public:
	ChannelMixModeGuard(RenderView& view)
		: m_view(view)
	{
		m_old_mode = m_view.GetChannelMixMode();
	}
	~ChannelMixModeGuard()
	{
		m_view.SetChannelMixMode(m_old_mode);
	}

private:
	RenderView& m_view;
	ChannelMixMode m_old_mode;
};

class ModelViewGuard
{
public:
	explicit ModelViewGuard(RenderView& view)
		: view_(view),
		saved_(view.GetModelView())
	{
	}

	~ModelViewGuard()
	{
		view_.SetModelView(saved_);
	}

private:
	RenderView& view_;
	glm::mat4 saved_;
};

class FogGuard
{
public:
	explicit FogGuard(RenderView& view)
		: view_(view),
		saved_(view.GetFog())
	{
	}

	~FogGuard()
	{
		view_.SetFog(saved_);
	}

private:
	RenderView& view_;
	bool saved_;
};
#endif//_RENDERVIEW_H_