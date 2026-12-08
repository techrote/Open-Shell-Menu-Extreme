// UXUI-Extreme: native settings-session adapter for workspace presets.
// Included by SettingsUI.cpp after the upstream style helpers.
// SPDX-License-Identifier: MIT
#pragma once
#include "ExtremeMenuPresets.h"
#include <array>

namespace
{
static_assert(MENU_CLASSIC1==0 && MENU_CLASSIC2==1 && MENU_WIN7==2,"Preset menu style mapping changed");
static_assert(PROGRAMS_CASCADING==0 && PROGRAMS_INLINE==1 && PROGRAMS_HIDDEN==2,"Preset program style mapping changed");
static_assert(SEARCHBOX_HIDDEN==0 && SEARCHBOX_NORMAL==1 && SEARCHBOX_TAB==2,"Preset search-box mapping changed");
struct ExtremePresetAdapter
{
	static CSetting *Resolve( const wchar_t *name )
	{
		CSetting *setting=FindSetting(name);
		return setting && setting->pLinkTo?setting->pLinkTo:setting;
	}

	bool CanSet( const ExtremeMenuPresets::Field &field, int ) const
	{
		const CSetting *setting=Resolve(field.key);
		return setting && !setting->IsLocked() && !setting->IsForcedDefault() &&
			setting->type==(field.boolean?CSetting::TYPE_BOOL:CSetting::TYPE_INT);
	}

	void Set( const ExtremeMenuPresets::Field &field, int value )
	{
		CSetting *setting=Resolve(field.key);
		setting->value=CComVariant(value);
		setting->flags&=~CSetting::FLAG_DEFAULT;
	}
};

class CExtremeWorkspaceDlg: public CResizeableDlg<CExtremeWorkspaceDlg>
{
public:
	BEGIN_MSG_MAP(CExtremeWorkspaceDlg)
		MESSAGE_HANDLER(WM_INITDIALOG,OnInitDialog)
		MESSAGE_HANDLER(WM_SIZE,OnSize)
		COMMAND_HANDLER(IDC_EXTREME_PRESET,CBN_SELCHANGE,OnSelection)
		COMMAND_HANDLER(IDC_EXTREME_PRESET_APPLY,BN_CLICKED,OnApply)
	END_MSG_MAP()

	BEGIN_RESIZE_MAP
		RESIZE_CONTROL(IDC_EXTREME_PRESET_TITLE,MOVE_SIZE_X)
		RESIZE_CONTROL(IDC_EXTREME_PRESET,MOVE_SIZE_X)
		RESIZE_CONTROL(IDC_EXTREME_PRESET_DESC,MOVE_SIZE_X)
		RESIZE_CONTROL(IDC_EXTREME_PRESET_VALUES,MOVE_SIZE_X|MOVE_SIZE_Y)
		RESIZE_CONTROL(IDC_EXTREME_PRESET_APPLY,MOVE_MOVE_Y)
		RESIZE_CONTROL(IDC_EXTREME_PRESET_FOOTER,MOVE_SIZE_X|MOVE_MOVE_Y)
		RESIZE_CONTROL(IDC_EXTREME_PRESET_STATUS,MOVE_SIZE_X|MOVE_MOVE_Y)
	END_RESIZE_MAP

	void Refresh( void )
	{
		if (!m_Presets.m_hWnd) return;
		int selected=static_cast<int>(m_Presets.SendMessage(CB_GETCURSEL));
		if (selected<0 || selected>=static_cast<int>(ExtremeMenuPresets::PresetCount)) return;
		const auto &preset=ExtremeMenuPresets::Presets[selected];
		SetDlgItemText(IDC_EXTREME_PRESET_DESC,preset.description);

		std::array<CString,ExtremeMenuPresets::FIELD_COUNT> current;
		CString preserved[2];
		bool enabled=true;
		{
			// FindSetting is the upstream writable lookup and requires this lock
			// even when the resulting settings are only inspected for preview.
			CSettingsLockWrite lock;
			ExtremePresetAdapter adapter;
			for (int i=0;i<ExtremeMenuPresets::FIELD_COUNT;++i)
			{
				const auto &field=ExtremeMenuPresets::Fields[i];
				const CSetting *setting=ExtremePresetAdapter::Resolve(field.key);
				if (setting && setting->value.vt==VT_I4)
					current[i]=FormatValue(i,setting->value.intVal);
				else
					current[i]=L"Unavailable";
				if (!adapter.CanSet(field,preset.values[i]))
				{
					current[i]+=L" [locked]";
					enabled=false;
				}
			}
			const wchar_t *keys[2]={L"PinnedPrograms",L"RecentPrograms"};
			for (int i=0;i<2;++i)
			{
				const CSetting *setting=ExtremePresetAdapter::Resolve(keys[i]);
				if (setting && setting->value.vt==VT_I4)
					preserved[i].Format(L"%d (preserved)",setting->value.intVal);
				else
					preserved[i]=L"Unavailable";
				if (!setting || setting->type!=CSetting::TYPE_INT || setting->value.vt!=VT_I4 ||
					setting->IsLocked() || setting->IsForcedDefault())
				{
					preserved[i]+=L" [locked]";
					enabled=false;
				}
			}
		}
		m_Values.SetRedraw(FALSE);
		ListView_DeleteAllItems(m_Values);
		for (int i=0;i<ExtremeMenuPresets::FIELD_COUNT;++i)
		{
			InsertRow(i,ExtremeMenuPresets::Fields[i].label);
			SetCell(i,1,current[i]);
			SetCell(i,2,FormatValue(i,preset.values[i]));
		}
		const wchar_t *preservedLabels[2]={L"Pinned program source (retained)",L"Recent program mode (retained)"};
		for (int i=0;i<2;++i)
		{
			int row=ExtremeMenuPresets::FIELD_COUNT+i;
			InsertRow(row,preservedLabels[i]);
			SetCell(row,1,preserved[i]);
			SetCell(row,2,preserved[i]);
		}
		m_Values.SetRedraw(TRUE);
		m_Values.Invalidate();
		GetDlgItem(IDC_EXTREME_PRESET_APPLY).EnableWindow(enabled);
		SetDlgItemText(IDC_EXTREME_PRESET_STATUS,enabled?
			L"Review values; staging does not save them.":L"A required setting is policy-locked. The preset cannot be staged.");
		ResizeColumns();
	}

private:
	CWindow m_Presets;
	CWindow m_Values;

	// The host uses ATL CWindow and Win32 controls, not WTL control wrappers.
	void InsertColumn( int index, const wchar_t *text, int width )
	{
		LVCOLUMN column={LVCF_FMT|LVCF_TEXT|LVCF_WIDTH,LVCFMT_LEFT,width,const_cast<wchar_t*>(text)};
		ListView_InsertColumn(m_Values,index,&column);
	}

	void InsertRow( int index, const wchar_t *text )
	{
		LVITEM item={LVIF_TEXT,index,0,0,0,const_cast<wchar_t*>(text)};
		ListView_InsertItem(m_Values,&item);
	}

	void SetCell( int row, int column, const wchar_t *text )
	{
		LVITEM item={0};
		item.iSubItem=column;
		item.pszText=const_cast<wchar_t*>(text);
		m_Values.SendMessage(LVM_SETITEMTEXT,row,reinterpret_cast<LPARAM>(&item));
	}

	static CString FormatValue( int field, int value )
	{
		const wchar_t *name=ExtremeMenuPresets::ValueName(static_cast<ExtremeMenuPresets::FieldId>(field),value);
		if (name) return CString(name);
		CString text;
		text.Format(L"%d",value);
		return text;
	}

	void ResizeColumns( void )
	{
		if (!m_Values.m_hWnd) return;
		RECT rect;
		m_Values.GetClientRect(&rect);
		int width=(rect.right-rect.left)-8;
		if (width<80) width=80;
		ListView_SetColumnWidth(m_Values,0,width*50/100);
		ListView_SetColumnWidth(m_Values,1,width*25/100);
		ListView_SetColumnWidth(m_Values,2,width-width*50/100-width*25/100);
	}

	LRESULT OnInitDialog( UINT, WPARAM, LPARAM, BOOL& )
	{
		InitResize();
		EnableThemeDialogTexture(m_hWnd,ETDT_ENABLETAB);
		m_Presets=GetDlgItem(IDC_EXTREME_PRESET);
		m_Values=GetDlgItem(IDC_EXTREME_PRESET_VALUES);
		ListView_SetExtendedListViewStyle(m_Values,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
		InsertColumn(0,L"Setting",240);
		InsertColumn(1,L"Current",110);
		InsertColumn(2,L"Proposed",110);
		for (const auto &preset:ExtremeMenuPresets::Presets)
			m_Presets.SendMessage(CB_ADDSTRING,0,reinterpret_cast<LPARAM>(preset.name));
		m_Presets.SendMessage(CB_SETCURSEL,0);
		Refresh();
		return TRUE;
	}

	LRESULT OnSize( UINT, WPARAM, LPARAM, BOOL& )
	{
		CResizeableDlg<CExtremeWorkspaceDlg>::OnSize();
		ResizeColumns();
		return 0;
	}

	LRESULT OnSelection( WORD, WORD, HWND, BOOL& )
	{
		Refresh();
		return 0;
	}

	LRESULT OnApply( WORD, WORD, HWND, BOOL& )
	{
		int selected=static_cast<int>(m_Presets.SendMessage(CB_GETCURSEL));
		if (selected<0) return 0;
		std::size_t blocked;
		ExtremeMenuPresets::Result result;
		{
			CSettingsLockWrite lock;
			// Changing menu style has two upstream dependent defaults not owned by
			// the preset. Preserve their current behaviour across save/restart.
			CSetting *recent=ExtremePresetAdapter::Resolve(L"RecentPrograms");
			CSetting *pinned=ExtremePresetAdapter::Resolve(L"PinnedPrograms");
			if (!recent || !pinned || recent->type!=CSetting::TYPE_INT || pinned->type!=CSetting::TYPE_INT ||
				recent->value.vt!=VT_I4 || pinned->value.vt!=VT_I4 || recent->IsLocked() || pinned->IsLocked() ||
				recent->IsForcedDefault() || pinned->IsForcedDefault())
			{
				SetDlgItemText(IDC_EXTREME_PRESET_STATUS,L"Pinned/recent settings are unavailable or policy-locked. Nothing was staged.");
				return 0;
			}
			int recentValue=recent->value.intVal,pinnedValue=pinned->value.intVal;
			ExtremePresetAdapter adapter;
			result=ExtremeMenuPresets::Apply(static_cast<std::size_t>(selected),adapter,blocked);
			if (result==ExtremeMenuPresets::Result::Applied)
			{
				TMenuStyle style=static_cast<TMenuStyle>(ExtremeMenuPresets::Presets[selected].values[ExtremeMenuPresets::MENU_STYLE]);
				int styleFlag=style==MENU_WIN7?CSetting::FLAG_MENU_WIN7:
					(style==MENU_CLASSIC2?CSetting::FLAG_MENU_CLASSIC2:CSetting::FLAG_MENU_CLASSIC1);
				SetSettingsStyle(styleFlag,CSetting::FLAG_MENU_MASK);
				CMenuStyleDlg::UpdateDefaults();
				if (!recent->IsLocked() && !recent->IsForcedDefault())
				{
					recent->value=CComVariant(recentValue);
					recent->flags&=~CSetting::FLAG_DEFAULT;
				}
				if (!pinned->IsLocked() && !pinned->IsForcedDefault())
				{
					pinned->value=CComVariant(pinnedValue);
					pinned->flags&=~CSetting::FLAG_DEFAULT;
				}
				CCustomMenuDlg::UpdateWarnings(style);
				SetSettingsDirty();
			}
		}
		Refresh();
		if (result==ExtremeMenuPresets::Result::Applied)
			SetDlgItemText(IDC_EXTREME_PRESET_STATUS,L"Preset staged. OK saves; Cancel, then No, discards changes.");
		else
			SetDlgItemText(IDC_EXTREME_PRESET_STATUS,L"Preset blocked. No settings were changed.");
		return 0;
	}
};

class CExtremeWorkspacePanel: public ISettingsPanel
{
public:
	virtual HWND Create( HWND parent )
	{
		if (!m_Dialog.m_hWnd)
			m_Dialog.Create(parent,LoadDialogEx(IDD_EXTREME_WORKSPACE));
		return m_Dialog.m_hWnd;
	}
	virtual HWND Activate( CSetting*, const RECT &rect, bool )
	{
		m_Dialog.SetWindowPos(HWND_TOP,&rect,SWP_SHOWWINDOW);
		m_Dialog.Refresh();
		return m_Dialog.m_hWnd;
	}
	virtual bool Validate( HWND ) { return true; }
private:
	CExtremeWorkspaceDlg m_Dialog;
};
static CExtremeWorkspacePanel g_ExtremeWorkspacePanel;
}
