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

#include <AnnotRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <ShaderProgram.h>
#include <ImgShader.h>
#include <Color.h>
#include <VertexArray.h>

using namespace flrd;

void AnnotRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	int nx, ny;
	GetRenderSize(nx, ny);
	float sx, sy;
	sx = static_cast<float>(2.0 / nx);
	sy = static_cast<float>(2.0 / ny);
	float px, py;

	fluo::Transform mv;
	fluo::Transform p;
	mv.set(glm::value_ptr(m_mv_mat));
	p.set(glm::value_ptr(m_proj_mat));

	fluo::Color text_color = GetTextColor();

	for (auto& it : m_layer_list)
	{
		if (!it)
			continue;
		if (it->IsA() == 4)
		{
			auto ann = std::dynamic_pointer_cast<AnnotData>(it);
			if (!ann)
				continue;
			if (ann->GetDisp())
			{
				fluo::Point pos;
				std::wstring wstr;
				for (int j = 0; j < ann->GetTextNum(); ++j)
				{
					wstr = ann->GetTextText(j);
					pos = ann->GetTextPos(j);
					if (!ann->InsideClippingPlanes(pos))
						continue;
					pos = ann->GetTextTransformedPos(j);
					pos = mv.transform(pos);
					pos = p.transform(pos);
					if (pos.x() >= -1.0 && pos.x() <= 1.0 &&
						pos.y() >= -1.0 && pos.y() <= 1.0)
					{
						if (m_persp && (pos.z() <= 0.0 || pos.z() >= 1.0))
							continue;
						if (!m_persp && (pos.z() >= 0.0 || pos.z() <= -1.0))
							continue;
						px = static_cast<float>(pos.x() * nx / 2.0);
						py = static_cast<float>(pos.y() * ny / 2.0);
						m_text_renderer->render_text(
							wstr, text_color,
							px * sx, py * sy, sx, sy);
					}
				}
			}
		}
	}
}