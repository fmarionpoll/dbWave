#pragma once

#include <functional>
#include <vector>

class ChartWnd;
class options_view_data;

class DlgCopyAs : public CDialog
{
public:
	DlgCopyAs(CWnd* p_parent = nullptr); 

	enum { IDD = IDD_COPYAS };

	int m_n_abscissa{ 0 };
	int m_n_ordinates{ 0 };
	int m_i_option{ 0 };
	int m_i_unit{ 0 };
	BOOL b_graphics{ false };

	// Prompt for a graphics export and return the requested page size.
	static bool prompt_graphics(CWnd& owner, options_view_data& options, CSize& size, bool show_contours = false);
	static bool copy_graphics(CWnd& owner, const CSize& size, const std::function<bool(CDC&, const CRect&)>& draw);
	static void copy_charts(CWnd& owner, const CSize& size, const std::vector<ChartWnd*>& charts, const CString& title);

	void set_table_export() { table_export_ = true; }
	static bool draw_chart(CDC& destination, CDC& reference, ChartWnd& chart, const CRect& target);

protected:
	void DoDataExchange(CDataExchange* p_dx) override; 

	void OnOK() override;
	BOOL OnInitDialog() override;

	bool table_export_ = false;
	bool graphics_only_ = false;
	bool show_contours_ = false;

	DECLARE_MESSAGE_MAP()
};
