// UXUI-Extreme: reusable search work, independent of shell and settings state.
// SPDX-License-Identifier: MIT
#pragma once

#include <cwchar>
#include <string>
#include <vector>

namespace ExtremeSearch
{
inline unsigned int ClampDelayMs( int value )
{
	return value<10?10U:(value>1000?1000U:static_cast<unsigned int>(value));
}

// Production delegates tokenization to upstream GetToken, preserving quoted
// phrases and the existing 99-character token semantics.
class Query
{
public:
	template<class Tokenizer>
	Query( const wchar_t *search, Tokenizer tokenizer )
	{
		while (*search)
		{
			wchar_t token[100];
			search=tokenizer(search,token,100,L" ");
			m_Tokens.emplace_back(token);
		}
	}

	// Matcher receives (text, token, startsWith). Production uses Windows NLS.
	template<class Matcher>
	bool Matches( const wchar_t *text, bool subWord, Matcher matcher ) const
	{
		if (!*text) return false;
		for (const auto &token:m_Tokens)
		{
			if (subWord)
			{
				if (!matcher(text,token.c_str(),false))
					return false;
			}
			else
			{
				bool found=false;
				for (const wchar_t *word=text;*word;)
				{
					while (*word && std::wcschr(L" \t.,$&[]{}();|",*word))
						++word;
					if (matcher(word,token.c_str(),true))
					{
						found=true;
						break;
					}
					while (*word && !std::wcschr(L" \t.,$&[]{}();|",*word))
						++word;
				}
				if (!found) return false;
			}
		}
		return true;
	}

	std::size_t TokenCount( void ) const { return m_Tokens.size(); }

private:
	std::vector<std::wstring> m_Tokens;
};
}
