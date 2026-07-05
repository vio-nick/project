
#include "../common/image_convert.h"
#include "../common/property_ids.h"

#include "ImageModel.h"

bool ImageModel::load(const char *file)
{
	Fl_PNG_Image *pimg = new Fl_PNG_Image(file);
	if (pimg->fail()) {
		delete pimg;
		return false;
	}
	if (pimg->d() != 3) {
		delete pimg;
		return false;
	}

	m_data.set_size(pimg->w(), pimg->h());
	ImageConvertHelper::fill_image_data(*pimg, m_data.get_address());
	delete pimg;

	m_trigger.fire(PROP_ID_IMAGE);

	return true;
}
