#pragma once

enum class SyncDirection
{
	db_to_files,
	files_to_db
};

enum class SyncScope
{
	current_record,
	all_records
};

struct SyncFieldFlags
{
	SyncScope scope{ SyncScope::current_record };

	BOOL b_acq_date_time{ TRUE };
	BOOL b_experiment{ TRUE };
	BOOL b_more_comment{ TRUE };
	BOOL b_operator{ TRUE };
	BOOL b_insect{ TRUE };
	BOOL b_strain{ TRUE };
	BOOL b_sex{ TRUE };
	BOOL b_location{ TRUE };
	BOOL b_sensillum{ TRUE };
	BOOL b_stimulus{ TRUE };
	BOOL b_concentration{ TRUE };
	BOOL b_stimulus2{ TRUE };
	BOOL b_concentration2{ TRUE };
	BOOL b_insect_id{ TRUE };
	BOOL b_sensillum_id{ TRUE };
	BOOL b_repeat{ TRUE };
	BOOL b_repeat2{ TRUE };

	static SyncFieldFlags all_checked()
	{
		SyncFieldFlags flags;
		flags.set_all(TRUE);
		return flags;
	}

	void set_all(const BOOL value)
	{
		b_acq_date_time = value;
		b_experiment = value;
		b_more_comment = value;
		b_operator = value;
		b_insect = value;
		b_strain = value;
		b_sex = value;
		b_location = value;
		b_sensillum = value;
		b_stimulus = value;
		b_concentration = value;
		b_stimulus2 = value;
		b_concentration2 = value;
		b_insect_id = value;
		b_sensillum_id = value;
		b_repeat = value;
		b_repeat2 = value;
	}

	BOOL any_checked() const
	{
		return b_acq_date_time || b_experiment || b_more_comment || b_operator
			|| b_insect || b_strain || b_sex || b_location || b_sensillum
			|| b_stimulus || b_concentration || b_stimulus2 || b_concentration2
			|| b_insect_id || b_sensillum_id || b_repeat || b_repeat2;
	}

	void load_from_profile()
	{
		auto* app = AfxGetApp();
		scope = app->GetProfileInt(_T("SyncFields"), _T("Scope"), 0) != 0
			? SyncScope::all_records
			: SyncScope::current_record;
		b_acq_date_time = app->GetProfileInt(_T("SyncFields"), _T("AcqDateTime"), 1);
		b_experiment = app->GetProfileInt(_T("SyncFields"), _T("Experiment"), 1);
		b_more_comment = app->GetProfileInt(_T("SyncFields"), _T("MoreComment"), 1);
		b_operator = app->GetProfileInt(_T("SyncFields"), _T("Operator"), 1);
		b_insect = app->GetProfileInt(_T("SyncFields"), _T("Insect"), 1);
		b_strain = app->GetProfileInt(_T("SyncFields"), _T("Strain"), 1);
		b_sex = app->GetProfileInt(_T("SyncFields"), _T("Sex"), 1);
		b_location = app->GetProfileInt(_T("SyncFields"), _T("Location"), 1);
		b_sensillum = app->GetProfileInt(_T("SyncFields"), _T("Sensillum"), 1);
		b_stimulus = app->GetProfileInt(_T("SyncFields"), _T("Stimulus"), 1);
		b_concentration = app->GetProfileInt(_T("SyncFields"), _T("Concentration"), 1);
		b_stimulus2 = app->GetProfileInt(_T("SyncFields"), _T("Stimulus2"), 1);
		b_concentration2 = app->GetProfileInt(_T("SyncFields"), _T("Concentration2"), 1);
		b_insect_id = app->GetProfileInt(_T("SyncFields"), _T("InsectId"), 1);
		b_sensillum_id = app->GetProfileInt(_T("SyncFields"), _T("SensillumId"), 1);
		b_repeat = app->GetProfileInt(_T("SyncFields"), _T("Repeat"), 1);
		b_repeat2 = app->GetProfileInt(_T("SyncFields"), _T("Repeat2"), 1);
	}

	void save_to_profile() const
	{
		auto* app = AfxGetApp();
		app->WriteProfileInt(_T("SyncFields"), _T("Scope"), scope == SyncScope::all_records ? 1 : 0);
		app->WriteProfileInt(_T("SyncFields"), _T("AcqDateTime"), b_acq_date_time);
		app->WriteProfileInt(_T("SyncFields"), _T("Experiment"), b_experiment);
		app->WriteProfileInt(_T("SyncFields"), _T("MoreComment"), b_more_comment);
		app->WriteProfileInt(_T("SyncFields"), _T("Operator"), b_operator);
		app->WriteProfileInt(_T("SyncFields"), _T("Insect"), b_insect);
		app->WriteProfileInt(_T("SyncFields"), _T("Strain"), b_strain);
		app->WriteProfileInt(_T("SyncFields"), _T("Sex"), b_sex);
		app->WriteProfileInt(_T("SyncFields"), _T("Location"), b_location);
		app->WriteProfileInt(_T("SyncFields"), _T("Sensillum"), b_sensillum);
		app->WriteProfileInt(_T("SyncFields"), _T("Stimulus"), b_stimulus);
		app->WriteProfileInt(_T("SyncFields"), _T("Concentration"), b_concentration);
		app->WriteProfileInt(_T("SyncFields"), _T("Stimulus2"), b_stimulus2);
		app->WriteProfileInt(_T("SyncFields"), _T("Concentration2"), b_concentration2);
		app->WriteProfileInt(_T("SyncFields"), _T("InsectId"), b_insect_id);
		app->WriteProfileInt(_T("SyncFields"), _T("SensillumId"), b_sensillum_id);
		app->WriteProfileInt(_T("SyncFields"), _T("Repeat"), b_repeat);
		app->WriteProfileInt(_T("SyncFields"), _T("Repeat2"), b_repeat2);
	}
};
