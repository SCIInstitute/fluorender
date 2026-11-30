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

#include <VolumeListBuilder.h>
#include <RenderView.h>
#include <VolumeData.h>
#include <VolumeGroup.h>

void VolumeListBuilder::build()
{
	auto view = view_.lock();
	if (!view)
		return;

	if (!view->GetVolumeListDirty())
		return;

	auto vol_list = view->GetVolumeList();
	auto layer_list = view->GetLayerList();
	vol_list.clear();

	for (auto& it : layer_list)
	{
		if (!it)
			return;
		switch (it->IsA())
		{
		case 2://volume data
		{
			auto vd = std::dynamic_pointer_cast<VolumeData>(it);
			if (vd->GetDisp())
				vol_list.push_back(vd);
		}
		break;
		case 5://volume group
		{
			auto group = std::dynamic_pointer_cast<VolumeGroup>(it);
			if (!group->GetDisp())
				continue;
			for (int j = 0; j < group->GetVolumeNum(); j++)
			{
				if (group->GetVolumeData(j) &&
					group->GetVolumeData(j)->GetDisp())
					vol_list.push_back(group->GetVolumeData(j));
			}
		}
		break;
		}
	}
	view->SetVolumeListDirty(false);
}