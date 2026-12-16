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
#include <AnnotData.h>
#include <Color.h>
#include <Transform.h>
#include <TextRenderer.h>
#include <RendererFactory.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace flrd;

void AnnotRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	auto base = glbin_renderer_factory.getOrCreate(gstTextRenderer);
	auto text_renderer = std::dynamic_pointer_cast<TextRenderer>(base);
	if (!text_renderer)
		return;
	auto text_context = std::dynamic_pointer_cast<TextRenderContext>(text_renderer->getContext());
	if (!text_context)
		return;

	auto rsize = view->GetRenderSize();
	int nx = rsize.w();
	int ny = rsize.h();
	float sx = static_cast<float>(2.0 / nx);
	float sy = static_cast<float>(2.0 / ny);
	float px, py;

	fluo::Transform mv;
	fluo::Transform p;
	glm::mat4 vmv = view->GetModelView();
	glm::mat4 vp = view->GetProjection();
	mv.set(glm::value_ptr(vmv));
	p.set(glm::value_ptr(vp));

	fluo::Color text_color = view->GetTextColor();
	bool persp = view->GetPersp();

	auto list = view->GetAnnotList();
	for (auto& it : list)
	{
		auto ann = it.lock();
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
					if (persp && (pos.z() <= 0.0 || pos.z() >= 1.0))
						continue;
					if (!persp && (pos.z() >= 0.0 || pos.z() <= -1.0))
						continue;
					px = static_cast<float>(pos.x() * nx / 2.0);
					py = static_cast<float>(pos.y() * ny / 2.0);

					text_context->text = wstr;
					text_context->color = text_color;
					text_context->x = px * sx;
					text_context->y = py * sy;
					text_context->sx = sx;
					text_context->sy = sy;
					text_renderer->render();
				}
			}
		}
	}
}