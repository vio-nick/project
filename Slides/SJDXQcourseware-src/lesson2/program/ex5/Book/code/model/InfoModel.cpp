
#include "../common/property_ids.h"

#include "InfoModel.h"

//methods

void InfoModel::change_price(double price) noexcept
{
	if (price != m_info.price) {
		m_info.price = price;
		m_trigger.fire(PROP_ID_BOOK_PRICE);
	}
}
