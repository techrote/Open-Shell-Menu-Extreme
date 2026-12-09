// UXUI-Extreme: opt-in preset transaction and policy contract.
// SPDX-License-Identifier: MIT
#include "../../Src/StartMenu/StartMenuDLL/ExtremeMenuPresets.h"
#include <array>
#include <cstdlib>
#include <cwchar>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
unsigned long assertions=0;
void Check( bool result, const char *description )
{
	++assertions;
	if (!result) { std::cerr<<"FAIL: "<<description<<'\n'; std::exit(1); }
}
struct Adapter
{
	std::map<std::wstring,int> values;
	std::set<std::wstring> locked;
	std::vector<std::wstring> writes;
	unsigned int inspected=0;

	Adapter()
	{
		for (const auto &field:ExtremeMenuPresets::Fields) values[field.key]=field.minimum;
		// Representative user-owned state outside the preset contract.
		values[L"PinnedPrograms"]=1;
		values[L"RecentPrograms"]=0;
		values[L"SearchFiles"]=0;
		values[L"SearchTrack"]=0;
		values[L"EnableStartButton"]=0;
		values[L"AutoStart"]=0;
		values[L"WinKey"]=2;
	}
	bool CanSet( const ExtremeMenuPresets::Field &field, int )
	{
		++inspected;
		return values.count(field.key) && !locked.count(field.key);
	}
	void Set( const ExtremeMenuPresets::Field &field, int value )
	{
		Check(inspected==ExtremeMenuPresets::FIELD_COUNT,"complete preflight precedes first mutation");
		values[field.key]=value;
		writes.push_back(field.key);
	}
};
}

int main()
{
	using namespace ExtremeMenuPresets;
	Check(PresetCount==4,"four named workspace choices");
	std::set<std::wstring> keys;
	for (const auto &field:Fields)
	{
		Check(field.key && *field.key && field.label && *field.label,"named native field");
		Check(keys.insert(field.key).second,"unique field keys");
		Check(field.minimum<=field.maximum,"valid field interval");
	}
	for (const auto key:{L"AutoStart",L"EnableStartButton",L"WinKey",L"SearchFiles",L"SearchTrack",L"PinnedPrograms",L"RecentPrograms",L"MenuItems1",L"MenuItems2",L"MenuItems7",L"Skin1",L"Skin2",L"SkinW7",L"PinnedItemsPath"})
		Check(!keys.count(key),"protected settings are not authored by presets");
	for (std::size_t p=0;p<PresetCount;++p)
	{
		const auto &preset=Presets[p];
		Check(preset.name && *preset.name && preset.description && *preset.description,"preset has reviewable identity");
		Adapter adapter;
		auto initial=adapter.values;
		std::size_t blocked=0;
		Check(Apply(p,adapter,blocked)==Result::Applied,"known preset applies");
		Check(blocked==FIELD_COUNT,"no blocked field after success");
		Check(adapter.writes.size()==FIELD_COUNT,"writes exactly the declared field set");
		for (int i=0;i<FIELD_COUNT;++i)
		{
			Check(preset.values[i]>=Fields[i].minimum && preset.values[i]<=Fields[i].maximum,"all authored values bounded");
			Check(adapter.values[Fields[i].key]==preset.values[i],"correct proposed value");
			if (Fields[i].boolean) Check(ValueName(static_cast<FieldId>(i),preset.values[i])!=nullptr,"boolean has human label");
		}
		for (const auto &value:initial)
			if (!keys.count(value.first)) Check(adapter.values[value.first]==value.second,"unrelated user state preserved");

		// Every position is blocked independently. In particular, the last field
		// must prevent mutation of all preceding fields.
		for (int i=0;i<FIELD_COUNT;++i)
		{
			Adapter policy;
			auto before=policy.values;
			policy.locked.insert(Fields[i].key);
			Check(Apply(p,policy,blocked)==Result::Blocked,"locked field rejects entire preset");
			Check(blocked==static_cast<std::size_t>(i),"reports blocked field");
			Check(policy.values==before && policy.writes.empty(),"policy failure is atomic");
			Adapter missing;
			missing.values.erase(Fields[i].key);
			auto missingBefore=missing.values;
			Check(Apply(p,missing,blocked)==Result::Blocked,"missing upstream field fails closed");
			Check(missing.values==missingBefore && missing.writes.empty(),"missing field cannot partially stage");
		}
	}
	for (auto invalid:{PresetCount,PresetCount+1,static_cast<std::size_t>(-1)})
	{
		Adapter adapter;
		auto before=adapter.values;
		std::size_t blocked=0;
		Check(Apply(invalid,adapter,blocked)==Result::InvalidPreset,"unknown preset rejected");
		Check(adapter.values==before && adapter.writes.empty() && adapter.inspected==0,"unknown preset has no side effects");
	}
	std::cout<<"PASS "<<assertions<<" preset assertions; all policy positions and missing fields reject atomically.\n";
}
