// UXUI-Extreme: opt-in navigation compositions using existing native settings.
// SPDX-License-Identifier: MIT
#pragma once
#include <cstddef>

namespace ExtremeMenuPresets
{
enum FieldId
{
	MENU_STYLE,PROGRAMS_STYLE,FOLDERS_FIRST,OPEN_PROGRAMS,SEARCH_BOX,SEARCH_SELECT,
	SEARCH_DELAY,PROGRAMS_WIDTH,MIN_MAIN_HEIGHT,MENU_DELAY,SCROLL_TYPE,
	SAME_SIZE_COLUMNS,ENABLE_ACCELERATORS,ALT_ACCELERATORS,RECENT_KEYS,
	MAX_RECENT_PROGRAMS,RECENT_SORT_NAME,RECENT_PROGRAMS_TOP,FIELD_COUNT
};

struct Field
{
	const wchar_t *key;
	const wchar_t *label;
	int minimum,maximum;
	bool boolean;
};

inline const Field Fields[FIELD_COUNT]=
{
	{L"MenuStyle",L"Menu layout",0,2,false},
	{L"ProgramsStyle",L"Programs presentation (Windows 7)",0,2,false},
	{L"FoldersFirst",L"Folders first (inline programs)",0,1,true},
	{L"OpenPrograms",L"Open programs automatically",0,1,true},
	{L"SearchBox",L"Search box",0,2,false},
	{L"SearchSelect",L"Focus search on opening",0,1,true},
	{L"SearchDelay",L"Search typing delay (ms)",10,1000,false},
	{L"ProgramsWidth",L"Programs width (characters)",20,80,false},
	{L"MinMainHeight",L"Minimum rows (Windows 7)",10,40,false},
	{L"MenuDelay",L"Submenu hover delay (ms)",0,1000,false},
	{L"ScrollType",L"Programs scrolling",0,2,false},
	{L"SameSizeColumns",L"Equal cascading column widths",0,1,true},
	{L"EnableAccelerators",L"Keyboard accelerators",0,1,true},
	{L"AltAccelerators",L"Require Alt for accelerators",0,1,true},
	{L"RecentProgKeys",L"Recent program shortcuts",0,3,false},
	{L"MaxRecentPrograms",L"Maximum recent programs",0,40,false},
	{L"RecentSortName",L"Sort recent programs by name",0,1,true},
	{L"RecentProgsTop",L"Recent programs at top",0,1,true},
};

struct Preset
{
	const wchar_t *name;
	const wchar_t *description;
	int values[FIELD_COUNT];
};

inline const Preset Presets[]=
{
	{L"Classic Compact",L"A single classic column with cascading programs and search on Tab. Short numeric shortcuts keep navigation compact.",
		{0,0,1,0,2,0,100,32,16,200,2,1,1,0,2,6,0,1}},
	{L"Workshop Two-column",L"A classic two-column workspace with visible search, cascading programs and recent entries sorted by name.",
		{1,0,1,0,1,0,100,40,20,250,2,1,1,0,2,8,1,0}},
	{L"Programs Desk",L"A wider Windows 7 layout that opens the folders-first programs tree. Search stays visible; recent entries remain available.",
		{2,1,1,1,1,0,80,48,24,250,0,1,1,0,3,10,0,0}},
	{L"Keyboard Launcher",L"A Windows 7 layout focused on search, with a short typing delay and slower hover opening. Enter always uses the current query.",
		{2,1,1,0,1,1,40,40,20,400,0,1,1,0,2,6,0,1}},
};
inline constexpr std::size_t PresetCount=sizeof(Presets)/sizeof(Presets[0]);

inline const wchar_t *ValueName( FieldId field, int value )
{
	if (value<Fields[field].minimum || value>Fields[field].maximum) return nullptr;
	if (Fields[field].boolean) return value?L"Yes":L"No";
	if (field==MENU_STYLE)
	{
		static const wchar_t *names[]={L"Classic",L"Classic two columns",L"Windows 7"};
		return names[value];
	}
	if (field==PROGRAMS_STYLE)
	{
		static const wchar_t *names[]={L"Cascading",L"Inline tree",L"Hidden"};
		return names[value];
	}
	if (field==SEARCH_BOX)
	{
		static const wchar_t *names[]={L"Hidden",L"Visible",L"On Tab"};
		return names[value];
	}
	if (field==SCROLL_TYPE)
	{
		static const wchar_t *names[]={L"Scroll",L"Multiple columns",L"Automatic"};
		return names[value];
	}
	if (field==RECENT_KEYS)
	{
		static const wchar_t *names[]={L"None",L"Normal",L"Digits",L"Hidden digits"};
		return names[value];
	}
	return nullptr;
}

enum class Result { Applied,InvalidPreset,Blocked };

// The adapter owns the settings lock for the entire operation. Set must be
// non-failing after CanSet: native integer VARIANT assignments satisfy this.
// Preflight every field before any write, so policy never causes a partial preset.
template<class Adapter>
Result Apply( std::size_t index, Adapter &adapter, std::size_t &blockedField )
{
	blockedField=FIELD_COUNT;
	if (index>=PresetCount) return Result::InvalidPreset;
	const Preset &preset=Presets[index];
	for (std::size_t i=0;i<FIELD_COUNT;++i)
	{
		const Field &field=Fields[i];
		int value=preset.values[i];
		if (value<field.minimum || value>field.maximum || !adapter.CanSet(field,value))
		{
			blockedField=i;
			return Result::Blocked;
		}
	}
	for (std::size_t i=0;i<FIELD_COUNT;++i)
		adapter.Set(Fields[i],preset.values[i]);
	return Result::Applied;
}
}
