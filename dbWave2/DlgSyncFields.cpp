#include "stdafx.h"
#include "DlgSyncFields.h"

DlgSyncFields::DlgSyncFields(const SyncDirection direction, CWnd* p_parent)
	: CDialog(IDD, p_parent)
	, direction_(direction)
{
	flags.load_from_profile();
}

void DlgSyncFields::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	int scope = flags.scope == SyncScope::all_records ? 1 : 0;
	DDX_Radio(pDX, IDC_SYNC_SCOPE_CURRENT, scope);
	if (pDX->m_bSaveAndValidate)
		flags.scope = scope != 0 ? SyncScope::all_records : SyncScope::current_record;

	DDX_Check(pDX, IDC_SYNC_ACQ_DATE, flags.b_acq_date_time);
	DDX_Check(pDX, IDC_SYNC_EXPERIMENT, flags.b_experiment);
	DDX_Check(pDX, IDC_SYNC_MORE, flags.b_more_comment);
	DDX_Check(pDX, IDC_SYNC_OPERATOR, flags.b_operator);
	DDX_Check(pDX, IDC_SYNC_INSECT, flags.b_insect);
	DDX_Check(pDX, IDC_SYNC_STRAIN, flags.b_strain);
	DDX_Check(pDX, IDC_SYNC_SEX, flags.b_sex);
	DDX_Check(pDX, IDC_SYNC_LOCATION, flags.b_location);
	DDX_Check(pDX, IDC_SYNC_SENSILLUM, flags.b_sensillum);
	DDX_Check(pDX, IDC_SYNC_STIMULUS, flags.b_stimulus);
	DDX_Check(pDX, IDC_SYNC_CONC, flags.b_concentration);
	DDX_Check(pDX, IDC_SYNC_STIMULUS2, flags.b_stimulus2);
	DDX_Check(pDX, IDC_SYNC_CONC2, flags.b_concentration2);
	DDX_Check(pDX, IDC_SYNC_INSECT_ID, flags.b_insect_id);
	DDX_Check(pDX, IDC_SYNC_SENSILLUM_ID, flags.b_sensillum_id);
	DDX_Check(pDX, IDC_SYNC_REPEAT, flags.b_repeat);
	DDX_Check(pDX, IDC_SYNC_REPEAT2, flags.b_repeat2);
}

BEGIN_MESSAGE_MAP(DlgSyncFields, CDialog)
	ON_BN_CLICKED(IDC_SYNC_SELECT_ALL, &DlgSyncFields::on_select_all)
	ON_BN_CLICKED(IDC_SYNC_CLEAR_ALL, &DlgSyncFields::on_clear_all)
END_MESSAGE_MAP()

BOOL DlgSyncFields::OnInitDialog()
{
	CDialog::OnInitDialog();

	SetWindowText(direction_ == SyncDirection::db_to_files
		? _T("Synchronize: database to data files")
		: _T("Synchronize: data files to database"));

	UpdateData(FALSE);
	return TRUE;
}

void DlgSyncFields::OnOK()
{
	UpdateData(TRUE);
	if (!flags.any_checked())
	{
		AfxMessageBox(_T("Select at least one field to synchronize."), MB_OK | MB_ICONINFORMATION);
		return;
	}
	flags.save_to_profile();
	CDialog::OnOK();
}

void DlgSyncFields::apply_checkboxes(const BOOL value)
{
	UpdateData(TRUE);
	flags.set_all(value);
	UpdateData(FALSE);
}

void DlgSyncFields::on_select_all()
{
	apply_checkboxes(TRUE);
}

void DlgSyncFields::on_clear_all()
{
	apply_checkboxes(FALSE);
}
