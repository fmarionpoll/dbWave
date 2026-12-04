
#include "StdAfx.h"
#include "DlgCopyAs.h"
#include "ChartWnd.h"
#include "options_view_data.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

DlgCopyAs::DlgCopyAs(CWnd* p_parent /*=NULL*/)
	: CDialog(IDD, p_parent)
{
}

void DlgCopyAs::DoDataExchange(CDataExchange* p_dx)
{
	CDialog::DoDataExchange(p_dx);
	DDX_Text(p_dx, IDC_NABCISSA, m_n_abscissa);
	DDX_Text(p_dx, IDC_NORDINATES, m_n_ordinates);
}

BEGIN_MESSAGE_MAP(DlgCopyAs, CDialog)

END_MESSAGE_MAP()

void DlgCopyAs::OnOK()
{
	if (!UpdateData(TRUE))
		return;
	if ((graphics_only_ || (table_export_ && IsDlgButtonChecked(IDC_RADIO1))) && (m_n_abscissa < 120 || m_n_abscissa > 32767 || m_n_ordinates < 100 || m_n_ordinates > 32767))
	{
		AfxMessageBox(_T("Enter a width from 120 to 32767 pixels and a height from 100 to 32767 pixels."), MB_OK | MB_ICONEXCLAMATION);
		return;
	}
	m_i_option = 0;
	if (static_cast<CButton*>(GetDlgItem(IDC_COPYMIDDLE))->GetCheck())
		m_i_option = 1;
	m_i_unit = 0;
	if (static_cast<CButton*>(GetDlgItem(IDC_UNITMILLIVOLTS))->GetCheck())
		m_i_unit = 1;
	b_graphics = 0;
	if (static_cast<CButton*>(GetDlgItem(IDC_RADIO1))->GetCheck())
		b_graphics = 1;
	CDialog::OnOK();
}

BOOL DlgCopyAs::OnInitDialog()
{
	CDialog::OnInitDialog();
	int IDC = IDC_COPYCONTOURS;
	if (m_i_option == 1)
		IDC = IDC_COPYMIDDLE;
	CheckRadioButton(IDC_COPYCONTOURS, IDC_COPYMIDDLE, IDC);
	IDC = IDC_UNITBINS;
	if (m_i_unit == 1)
		IDC = IDC_UNITMILLIVOLTS;
	CheckRadioButton(IDC_UNITBINS, IDC_UNITMILLIVOLTS, IDC);
	IDC = IDC_RADIO2;
	if (b_graphics)
		IDC = IDC_RADIO1;
	CheckRadioButton(IDC_RADIO1, IDC_RADIO2, IDC);
	if (graphics_only_ || table_export_)
	{
		SetWindowText(table_export_ ? _T("Copy database rows") : _T("Copy graphics"));
		if (graphics_only_)
			GetDlgItem(IDC_RADIO2)->EnableWindow(FALSE);
		for (int id : {IDC_UNITBINS, IDC_UNITMILLIVOLTS})
			GetDlgItem(id)->EnableWindow(FALSE);
		if (!show_contours_)
		{
			GetDlgItem(IDC_COPYCONTOURS)->EnableWindow(FALSE);
			GetDlgItem(IDC_COPYMIDDLE)->EnableWindow(FALSE);
		}
	}
	return TRUE; // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}


bool DlgCopyAs::prompt_graphics(CWnd& owner, options_view_data& options, CSize& size, bool show_contours)
{
	DlgCopyAs dialog(&owner);
	dialog.graphics_only_ = true;
	dialog.show_contours_ = show_contours;
	dialog.b_graphics = TRUE;
	dialog.m_n_abscissa = max(120, options.hz_resolution);
	dialog.m_n_ordinates = max(100, options.vt_resolution);
	dialog.m_i_option = options.b_contours;
	if (dialog.DoModal() != IDOK)
		return false;

	options.hz_resolution = dialog.m_n_abscissa;
	options.vt_resolution = dialog.m_n_ordinates;
	if (show_contours)
		options.b_contours = dialog.m_i_option;
	size = CSize(dialog.m_n_abscissa, dialog.m_n_ordinates);
	return true;
}

bool DlgCopyAs::copy_graphics(CWnd& owner, const CSize& size,
	const std::function<bool(CDC&, const CRect&)>& draw)
{
	CClientDC reference(&owner);
	CDC attributes;
	CMetaFileDC metafile;
	if (!attributes.CreateCompatibleDC(&reference) || !metafile.CreateEnhanced(&reference, nullptr, nullptr, nullptr))
	{
		AfxMessageBox(_T("Could not create the enhanced metafile."), MB_OK | MB_ICONEXCLAMATION);
		return false;
	}

	metafile.SetAttribDC(attributes.GetSafeHdc());
	metafile.SelectStockObject(DEFAULT_GUI_FONT);
	metafile.SetBkMode(TRANSPARENT);
	const CRect page(0, 0, size.cx, size.cy);
	const bool rendered = draw(metafile, page);
	const auto handle = metafile.CloseEnhanced();
	if (!rendered || handle == nullptr)
	{
		if (handle != nullptr)
			::DeleteEnhMetaFile(handle);
		AfxMessageBox(_T("Could not draw the view as an enhanced metafile."), MB_OK | MB_ICONEXCLAMATION);
		return false;
	}

	if (owner.OpenClipboard())
	{
		const auto copied = ::EmptyClipboard() && ::SetClipboardData(CF_ENHMETAFILE, handle) != nullptr;
		::CloseClipboard();
		if (copied)
			return true;
	}
	::DeleteEnhMetaFile(handle);
	AfxMessageBox(IDS_CANNOT_ACCESS_CLIPBOARD, MB_OK | MB_ICONEXCLAMATION);
	return false;
}

bool DlgCopyAs::draw_chart(CDC& destination, CDC& reference, ChartWnd& chart, const CRect& target)
{
	CRect client;
	chart.GetClientRect(&client);
	if (client.IsRectEmpty() || target.IsRectEmpty())
		return false;

	// Each chart sets its own mapping and clipping. Replay its vector records
	// at the destination size without changing the live chart's dimensions.
	const CRect frame(0, 0,
		MulDiv(client.Width(), reference.GetDeviceCaps(HORZSIZE) * 100, reference.GetDeviceCaps(HORZRES)),
		MulDiv(client.Height(), reference.GetDeviceCaps(VERTSIZE) * 100, reference.GetDeviceCaps(VERTRES)));
	CDC attributes;
	CMetaFileDC panel;
	if (!attributes.CreateCompatibleDC(&reference)
		|| !panel.CreateEnhanced(&reference, nullptr, frame.IsRectEmpty() ? nullptr : &frame, nullptr))
		return false;
	panel.SetAttribDC(attributes.GetSafeHdc());
	chart.plot_data_to_dc(&panel);
	const auto handle = panel.CloseEnhanced();
	if (handle == nullptr)
		return false;

	const bool played = ::PlayEnhMetaFile(destination.GetSafeHdc(), handle, &target) != FALSE;
	::DeleteEnhMetaFile(handle);
	return played;
}

void DlgCopyAs::copy_charts(CWnd& owner, const CSize& size, const std::vector<ChartWnd*>& charts, const CString& title)
{
	struct Plot
	{
		ChartWnd* chart;
		CRect bounds;
	};
	std::vector<Plot> plots;
	CRect bounds(0, 0, 0, 0);
	for (auto* chart : charts)
	{
		if (!chart->GetSafeHwnd() || !chart->IsWindowVisible())
			continue;
		CRect rect;
		chart->GetClientRect(&rect);
		if (rect.IsRectEmpty())
			continue;
		chart->ClientToScreen(&rect);
		bounds.UnionRect(&bounds, &rect);
		plots.push_back({chart, rect});
	}
	if (plots.empty())
		return;

	copy_graphics(owner, size, [&](CDC& destination, const CRect& page)
	{
		CClientDC reference(&owner);
		for (const auto& plot : plots)
		{
			constexpr int header = 20;
			const auto scale_x = [&](int x) { return MulDiv(x - bounds.left, page.Width(), bounds.Width()); };
			const auto scale_y = [&](int y) { return header + MulDiv(y - bounds.top, page.Height() - header, bounds.Height()); };
			const CRect target(scale_x(plot.bounds.left), scale_y(plot.bounds.top),
				scale_x(plot.bounds.right), scale_y(plot.bounds.bottom));
			if (!draw_chart(destination, reference, *plot.chart, target))
				return false;
		}
		return destination.TextOut(0, 0, title) != FALSE;
	});
}
