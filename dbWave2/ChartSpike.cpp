#include "StdAfx.h"
#include "ChartSpike.h"

#include <vector>


ChartSpike::ChartSpike()
{
	cs_empty_ = _T("no spikes");
	set_b_use_dib(FALSE);
}

ChartSpike::~ChartSpike()
= default;

int ChartSpike::get_color_according_to_plot_mode(const Spike* spike, int plot_mode) const
{
	const auto no_spike_class = spike->get_class_id();
	auto color = BLACK_COLOR;
	switch (plot_mode)
	{
	case PLOT_ONE_CLASS_ONLY:
	case PLOT_ONE_CLASS:
		if (no_spike_class != selected_class_)
			color = SILVER_COLOR;
		break;
	case PLOT_CLASS_COLORS:
		color = no_spike_class % nb_colors;
		break;
	case PLOT_BLACK:
	default:
		color = BLACK_COLOR;
		break;
	}
	return color;
}

boolean ChartSpike::get_spike_list_from_file(const int i_file)
{
	boolean success = true;
	if (b_display_all_files_)
	{
		success = static_cast<boolean>(dbwave_doc_->db_set_current_record_position(i_file));
		if (success) 
		{
			 dbwave_doc_->open_current_spike_file();
			 success = (dbwave_doc_->m_p_spk_doc != nullptr);
			 p_spike_doc_ = dbwave_doc_->m_p_spk_doc;
		}

		if (success)
			p_spike_list_ = dbwave_doc_->m_p_spk_doc->get_spike_list_current();
	}

	if (success)
	{
		if (p_spike_list_ == nullptr || p_spike_list_->get_spikes_count() <= 0)
			success = false;
	}
	return success;
}

void ChartSpike::set_plot_mode(const int mode, const int selected_class)
{
	plot_mode_ = mode;
	selected_class_ = selected_class;
}

void ChartSpike::set_source_data(SpikeList* p_spk_list, CdbWaveDoc* p_document)
{
	dbwave_doc_ = p_document;
	p_spike_doc_ = dbwave_doc_->m_p_spk_doc;
	p_spike_list_ = p_spk_list;
	spike_selected_.clear();
}

void ChartSpike::sub_item_draw(CDC& dc, CRect& rect)
{
	MoveWindow(rect, FALSE); 
	CDC dc_mem;
	CBitmap bmp_mem;
	dc_mem.CreateCompatibleDC(&dc);
	bmp_mem.CreateCompatibleBitmap(&dc, rect.Width(), rect.Height());
	CBitmap* p_old_bmp = dc_mem.SelectObject(&bmp_mem);

	// draw actual data
	set_display_area_size(rect.Width(), rect.Height());
	plot_data_to_dc(&dc_mem); 

	// transfer data to DC and clean the memory DC
	dc.BitBlt(rect.left, rect.top, rect.Width(), rect.Height(), &dc_mem, 0, 0, SRCCOPY);
	dc_mem.SelectObject(p_old_bmp);
	dc_mem.DeleteDC(); 
}

void ChartSpike::sub_item_create(CWnd* parent_wnd, const CRect& rect, int i_id, int i_class, CdbWaveDoc* pdb_doc, SpikeList* spike_list)
{
	Create(_T(""), WS_CHILD | WS_VISIBLE, rect, parent_wnd, i_id);
	const auto n_spikes = spike_list->get_spikes_count();

	set_source_data(spike_list, pdb_doc);
	set_plot_mode(PLOT_ONE_CLASS_ONLY, i_class);
	set_range_mode(RANGE_INDEX);
	set_spk_indexes(0, n_spikes - 1);
	set_b_draw_frame(TRUE);
	set_cursor_max_on_dbl_click(cursor_index_max_);
}

boolean ChartSpike::is_spike_within_range(db_spike& spike_selected) const
{
	if (range_mode_ == RANGE_INDEX
		&& (spike_selected.spike_index > index_last_spike_ || spike_selected.spike_index < index_first_spike_))
		return false;

	const auto spike = dbwave_doc_->get_spike(spike_selected);
	if (spike == nullptr)
		return false;

	const auto ii_time = spike->get_time();
	if (range_mode_ == RANGE_TIME_INTERVALS
		&& (ii_time < l_first_ || ii_time > l_last_))
		return false;

	if (plot_mode_ == PLOT_ONE_CLASS_ONLY
		&& spike->get_class_id() != selected_class_)
		return false;

	return true;
}

db_spike ChartSpike::hit_curve_in_doc(const CPoint point)
{
	const long n_files = b_display_all_files_ ? dbwave_doc_->db_get_records_count() : 1;
	db_spike result(1, -1, -1);

	for (long i_file = 0; i_file < n_files; i_file++)
	{
		if (b_display_all_files_)
		{
			if (dbwave_doc_->db_set_current_record_position(i_file))
				dbwave_doc_->open_current_spike_file();
			p_spike_list_ = dbwave_doc_->m_p_spk_doc->get_spike_list_current();
		}
		if (p_spike_list_ == nullptr || p_spike_list_->get_spikes_count() == 0)
			continue;

		result.record_id = dbwave_doc_->db_get_current_record_id();
		result.spike_list_index = dbwave_doc_->m_p_spk_doc->get_index_current_spike_list();

		result.spike_index = hit_curve(point);
		if (result.spike_index >= 0)
			break;
	}

	return result;
}

bool ChartSpike::draw_metafile(CDC& dc, const CRect& rect, bool overlay, int highlighted_spike) const
{
	auto* list = get_spike_list();
	return list == nullptr || draw_metafile(dc, rect, *list, overlay, highlighted_spike);
}

bool ChartSpike::draw_metafile(CDC& dc, const CRect& rect, SpikeList& list, bool overlay,
	int highlighted_spike, bool show_class_numbers) const
{
	if (list.get_spikes_count() == 0)
		return true;

	const auto first = get_time_first();
	const auto last = get_time_last();
	const auto samples = last - first + 1;
	const int length = list.get_spike_length();
	if (samples <= 0)
		return false;
	if (overlay && length < 2)
		return true;

	int extent = get_yw_extent();
	int zero = get_yw_org();
	if (extent <= 1)
	{
		int high, low;
		list.get_total_max_min(TRUE, &high, &low);
		extent = max(1, high - low);
		zero = low + extent / 2;
	}

	const auto ordinate = [&](int bin)
	{
		const auto y = rect.CenterPoint().y - MulDiv(bin - zero, rect.Height(), extent);
		return max(rect.top, min(rect.bottom, y));
	};
	const auto segment = [&](LONG x1, LONG y1, LONG x2, LONG y2)
	{
		const POINT points[] = {{x1, y1}, {x2, y2}};
		return dc.Polyline(points, _countof(points)) != FALSE;
	};

	auto* old_pen = dc.SelectStockObject(BLACK_PEN);
	bool rendered = true;
	std::vector<POINT> points;
	if (overlay)
	{
		points.resize(length);
		const int x_extent = get_xw_extent() > 1 ? get_xw_extent() : length;
		for (int i = 0; i < length; ++i)
		{
			const auto x = rect.left + MulDiv(i + 1 - get_xw_org(), rect.Width(), x_extent);
			points[i].x = max(rect.left, min(rect.right, x));
		}
	}
	else
	{
		const auto baseline = ordinate(list.get_acq_bin_zero());
		rendered = segment(rect.left, baseline, rect.right, baseline);
	}

	CPen pens[nb_colors];
	CPen selected_pen(PS_SOLID, 0, col_red);
	const auto draw_spike = [&](int index, bool highlighted = false)
	{
		const auto* spike = list.get_spike(index);
		const auto time = spike->get_time();
		if (time < first || time > last
			|| (plot_mode_ == PLOT_ONE_CLASS_ONLY && spike->get_class_id() != selected_class_))
			return true;

		const int color = max(0, get_color_according_to_plot_mode(spike, plot_mode_));
		if (!pens[color].GetSafeHandle())
			pens[color].CreatePen(PS_SOLID, 0, color_spike_class[color]);
		dc.SelectObject(highlighted ? &selected_pen : &pens[color]);

		if (overlay)
		{
			const auto* bins = spike->get_p_data();
			if (bins == nullptr)
				return true;
			for (int j = 0; j < length; ++j)
				points[j].y = ordinate(bins[j]);
			return dc.Polyline(points.data(), length) != FALSE;
		}

		const auto x = rect.left + MulDiv(time - first, rect.Width(), samples);
		int high, low;
		spike->get_max_min(&high, &low);
		const auto y = ordinate(low);
		const bool bar = segment(x, ordinate(high), x, y);
		if (!show_class_numbers || spike->get_class_id() == 0)
			return bar;

		CString label;
		label.Format(_T("%d"), spike->get_class_id());
		const auto label_size = dc.GetTextExtent(label);
		const auto old_color = dc.SetTextColor(highlighted ? col_red : color_spike_class[color]);
		const bool text = dc.TextOut(max(rect.left, min(x, rect.right - label_size.cx)),
			max(rect.top, min(y, rect.bottom - label_size.cy)), label) != FALSE;
		dc.SetTextColor(old_color);
		return bar && text;
	};

	const int first_index = range_mode_ == RANGE_INDEX ? max(0, index_first_spike_) : 0;
	const int last_index = range_mode_ == RANGE_INDEX
		? min(index_last_spike_, list.get_spikes_count() - 1) : list.get_spikes_count() - 1;
	for (int i = first_index; i <= last_index; ++i)
	{
		if (i != highlighted_spike)
			rendered = draw_spike(i) && rendered;
	}

	if (highlighted_spike >= first_index && highlighted_spike <= last_index)
		rendered = draw_spike(highlighted_spike, true) && rendered;
	dc.SelectObject(old_pen);
	return rendered;
}

bool ChartSpike::draw_metafile_guides(CDC& dc, const CRect& rect)
{
	bool rendered = true;
	for (int i = 0; i < vt_tags.get_tag_list_size(); ++i)
	{
		const int x = rect.left + MulDiv(vt_tags.get_tag_pixel(i) - display_rect_.left,
			rect.Width(), max(1, display_rect_.Width()));
		if (x <= rect.left || x >= rect.right)
			continue;
		for (int y = rect.top; y < rect.bottom; y += 6)
		{
			const POINT dash[] = {{x, y}, {x, min(y + 3, rect.bottom)}};
			rendered = dc.Polyline(dash, _countof(dash)) && rendered;
		}
	}
	for (int i = 0; i < hz_tags.get_tag_list_size(); ++i)
	{
		const int y = rect.top + MulDiv(hz_tags.get_tag_pixel(i) - display_rect_.top,
			rect.Height(), max(1, display_rect_.Height()));
		if (y <= rect.top || y >= rect.bottom)
			continue;
		for (int x = rect.left; x < rect.right; x += 6)
		{
			const POINT dash[] = {{x, y}, {min(x + 3, rect.right), y}};
			rendered = dc.Polyline(dash, _countof(dash)) && rendered;
		}
	}
	return rendered;
}
