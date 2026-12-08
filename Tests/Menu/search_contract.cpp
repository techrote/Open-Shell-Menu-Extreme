// UXUI-Extreme search differential tests. Compile directly with C++17 or later.
// On Windows the matcher calls the same NLS API as the product.
#include "../../Src/StartMenu/StartMenuDLL/ExtremeSearch.h"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <cwctype>
#include <iostream>
#include <random>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace
{
unsigned long assertions=0,tokenizerCalls=0;
void Check( bool pass, const char *description )
{
	++assertions;
	if (!pass)
	{
		std::cerr<<"FAIL: "<<description<<'\n';
		std::exit(1);
	}
}

// Oracle from upstream StringUtils.cpp GetToken, using wchar_t length instead
// of Win32's two-byte constant so the same fixture can also run on Linux.
const wchar_t *Tokenize( const wchar_t *text, wchar_t *token, int size, const wchar_t *separators )
{
	++tokenizerCalls;
	while (*text && std::wcschr(separators,*text)) ++text;
	const wchar_t *c1=text,*c2;
	if (*text==L'"')
	{
		++c1;
		c2=std::wcschr(c1,L'"');
	}
	else
	{
		c2=c1;
		while (*c2 && !std::wcschr(separators,*c2)) ++c2;
	}
	if (!c2) c2=text+std::wcslen(text);
	int length=static_cast<int>(c2-c1);
	if (length>size-1) length=size-1;
	std::wmemcpy(token,c1,length);
	token[length]=0;
	return *c2?c2+1:c2;
}

bool Match( const wchar_t *name, const wchar_t *token, bool startsWith )
{
#ifdef _WIN32
	DWORD flags=(startsWith?FIND_STARTSWITH:FIND_FROMSTART)|LINGUISTIC_IGNORECASE|LINGUISTIC_IGNOREDIACRITIC;
	return FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,flags,name,-1,token,startsWith?static_cast<int>(std::wcslen(token)):-1,NULL,NULL,NULL,0)>=0;
#else
	// Portable ASCII differential oracle, not Windows linguistic qualification.
	std::wstring haystack(name),needle(token);
	std::transform(haystack.begin(),haystack.end(),haystack.begin(),[](wchar_t c) { return std::towupper(c); });
	std::transform(needle.begin(),needle.end(),needle.begin(),[](wchar_t c) { return std::towupper(c); });
	return startsWith?haystack.compare(0,needle.size(),needle)==0:haystack.find(needle)!=std::wstring::npos;
#endif
}

// Independent legacy per-item loop from SearchManager.cpp at 729c3686.
bool LegacyMatch( const wchar_t *search, const wchar_t *text, bool subWord )
{
	if (!*text) return false;
	for (const wchar_t *pSearch=search;*pSearch;)
	{
		wchar_t token[100];
		pSearch=Tokenize(pSearch,token,100,L" ");
		if (subWord)
		{
			if (!Match(text,token,false)) return false;
		}
		else
		{
			bool found=false;
			for (const wchar_t *name=text;*name;)
			{
				while (*name && std::wcschr(L" \t.,$&[]{}();|",*name)) ++name;
				if (Match(name,token,true)) { found=true; break; }
				while (*name && !std::wcschr(L" \t.,$&[]{}();|",*name)) ++name;
			}
			if (!found) return false;
		}
	}
	return true;
}

void Compare( const std::wstring &query, const std::wstring &name )
{
	ExtremeSearch::Query compiled(query.c_str(),Tokenize);
	for (bool subWord:{false,true})
		Check(compiled.Matches(name.c_str(),subWord,Match)==LegacyMatch(query.c_str(),name.c_str(),subWord),"compiled query preserves legacy matches");
}
}

int main( void )
{
	Check(ExtremeSearch::ClampDelayMs(INT_MIN)==10,"negative delay bound");
	Check(ExtremeSearch::ClampDelayMs(0)==10,"zero delay bound");
	Check(ExtremeSearch::ClampDelayMs(10)==10,"minimum delay");
	Check(ExtremeSearch::ClampDelayMs(100)==100,"legacy delay");
	Check(ExtremeSearch::ClampDelayMs(1000)==1000,"maximum delay");
	Check(ExtremeSearch::ClampDelayMs(INT_MAX)==1000,"overflow delay bound");
	const std::vector<std::wstring> queries={L"",L" ",L"   ",L"cmd",L"cmd ",L"two words",L"\"two words\"",L"\"unterminated phrase",L"\"\"",L"\"a\"b",L"apps\tsettings",L"first  second",L"file.txt",L"C:\\Tools",L"%PATH%",std::wstring(98,L'a'),std::wstring(99,L'a'),std::wstring(100,L'a'),std::wstring(255,L'a')};
	const std::vector<std::wstring> names={L"",L"CMD",L"Command Prompt",L"two words",L"TWO WORDS editor",L"A B",L"first,second",L"[first] (second)",L"apps\tsettings",L"   ",L"C:\\Tools\\file.txt",std::wstring(256,L'a')};
	for (const auto &query:queries)
		for (const auto &name:names) Compare(query,name);
	std::mt19937 random(0xE17E001);
	const wchar_t alphabet[]=L"ABCDEabcde  \t.,$&[]{}();|\"/\\";
	for (int round=0;round<5000;++round)
	{
		std::wstring name,query;
		for (unsigned n=random()%80;n;--n) name+=alphabet[random()%(sizeof(alphabet)/sizeof(*alphabet)-1)];
		for (unsigned n=random()%45;n;--n) query+=alphabet[random()%(sizeof(alphabet)/sizeof(*alphabet)-1)];
		Compare(query,name);
		if (!name.empty()) Compare(name.substr(random()%name.size(),5),name);
	}
#ifdef _WIN32
	for (const auto &query:{L"cafe",L"resume",L"\u6771\u4eac",L"istanbul",L"\u00df",L"e"})
		for (const auto &name:{L"Caf\u00e9",L"r\u00e9sum\u00e9 settings",L"\u6771\u4eac editor",L"\u0130stanbul",L"Stra\u00dfe",L"e\u0301"}) Compare(query,name);
#endif
	// Count actual split work for a large catalogue; this makes no timing claim.
	tokenizerCalls=0;
	ExtremeSearch::Query query(L"CONTROL PANEL",Tokenize);
	for (int i=0;i<10000;++i) Check(query.Matches(L"CONTROL PANEL OPTIONS",true,Match),"large catalogue compiled match");
	Check(tokenizerCalls==2,"one tokenization per query");
	tokenizerCalls=0;
	for (int i=0;i<10000;++i) Check(LegacyMatch(L"CONTROL PANEL",L"CONTROL PANEL OPTIONS",true),"large catalogue legacy match");
	Check(tokenizerCalls==20000,"legacy per-item tokenization reference");
	std::cout<<"PASS "<<assertions<<" search assertions; 10000-item tokenizations 20000 -> 2; "
#ifdef _WIN32
		<<"Windows NLS";
#else
		<<"portable ASCII matcher (Windows NLS requires Windows run)";
#endif
	std::cout<<'\n';
}
