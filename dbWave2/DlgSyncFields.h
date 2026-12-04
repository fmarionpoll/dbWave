#pragma once

#include "SyncFieldFlags.h"

class DlgSyncFields : public CDialog
{
public:
	explicit DlgSyncFields(SyncDirection direction, CWnd* p_parent = nullptr);

	enum { IDD = IDD_SYNC_FIELDS };

	SyncFieldFlags flags{};

protected:
	SyncDirection direction_{ SyncDirection::db_to_files };

	void DoDataExchange(CDataExchange* pDX) override;
	BOOL OnInitDialog() override;
	void OnOK() override;

	afx_msg void on_select_all();
	afx_msg void on_clear_all();
	void apply_checkboxes(BOOL value);

	DECLARE_MESSAGE_MAP()
};
